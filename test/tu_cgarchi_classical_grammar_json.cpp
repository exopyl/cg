#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>

#include "classical_grammar_test_support.h"

// Lecteur grammar/v1 (plan_implementation_orders.md, G1b) : chargement de la grammaire
// embarquée, export canonique, refus du §4.5. Chaque refus est attendu une seule fois,
// avec son code, son chemin JSON et son message ; le texte non muté correspondant est
// chargé dans le même test et doit donner 0 diagnostic : le refus tient à la mutation seule.

using namespace grammar_test;
using cgarchi::GothicBuildError;

namespace
{

// `text` où l'occurrence unique de `from` est remplacée par `to`.
std::string Replaced (std::string text, const std::string &from, const std::string &to)
{
	const std::size_t at = text.find (from);
	if (at == std::string::npos)
		throw std::invalid_argument ("motif absent du texte : " + from);
	if (text.find (from, at + 1) != std::string::npos)
		throw std::invalid_argument ("motif non unique : " + from);
	return text.replace (at, from.size (), to);
}

// --- Validateur de schéma de test --------------------------------------------
//
// Mots-clés connus : type, const, enum, properties, required,
// additionalProperties (booléen), $defs, $ref ("#/$defs/<nom>"), items,
// prefixItems, minItems, maxItems, uniqueItems, minLength, minimum, maximum,
// oneOf (exactement une branche) ; annotations : $schema, $id, title,
// description. Tout autre mot-clé est un écart : le schéma ne serait pas vérifié
// en entier.

const json &ResolveRef (const json &schema, const json &root)
{
	const std::string ref = schema["$ref"].get<std::string> ();
	const std::string prefix = "#/$defs/";
	if (ref.compare (0, prefix.size (), prefix) != 0 || !root["$defs"].contains (ref.substr (prefix.size ())))
		throw std::invalid_argument ("$ref non résolu : " + ref);
	return root["$defs"][ref.substr (prefix.size ())];
}

bool HasJsonType (const json &v, const std::string &type)
{
	if (type == "object") return v.is_object ();
	if (type == "array") return v.is_array ();
	if (type == "string") return v.is_string ();
	if (type == "boolean") return v.is_boolean ();
	if (type == "integer")
		return v.is_number () && std::isfinite (v.get<double> ()) && std::floor (v.get<double> ()) == v.get<double> ();
	if (type == "number") return v.is_number ();
	throw std::invalid_argument ("type inconnu : " + type);
}

// Vide si `v` respecte `s` ; sinon le premier écart, chemin nommé.
std::string Violation (const json &v, const json &s, const json &root, const std::string &path)
{
	static const std::set<std::string> kKeywords = {
		"type", "const", "enum", "properties", "required", "additionalProperties", "$defs", "$ref", "items",
		"prefixItems", "minItems", "maxItems", "uniqueItems", "minLength", "minimum", "maximum", "oneOf",
		"$schema", "$id", "title", "description"};
	for (auto it = s.begin (); it != s.end (); ++it)
		if (kKeywords.count (it.key ()) == 0)
			return path + " : mot-clé inconnu du validateur : " + it.key ();
	if (s.contains ("$ref"))
	{
		const std::string inner = Violation (v, ResolveRef (s, root), root, path);
		if (!inner.empty ()) return inner;
	}
	if (s.contains ("type") && !HasJsonType (v, s["type"].get<std::string> ()))
		return path + " : type " + s["type"].get<std::string> () + " attendu";
	if (s.contains ("const") && v != s["const"])
		return path + " : valeur différente de const";
	if (s.contains ("enum") && std::find (s["enum"].begin (), s["enum"].end (), v) == s["enum"].end ())
		return path + " : valeur hors enum";
	if (s.contains ("minLength") && v.is_string () && v.get<std::string> ().size () < s["minLength"].get<std::size_t> ())
		return path + " : chaîne plus courte que minLength";
	if (s.contains ("minimum") && v.is_number () && v.get<double> () < s["minimum"].get<double> ())
		return path + " : valeur < minimum";
	if (s.contains ("maximum") && v.is_number () && v.get<double> () > s["maximum"].get<double> ())
		return path + " : valeur > maximum";
	if (s.contains ("oneOf"))
	{
		std::size_t matched = 0;
		std::string violations;
		for (const json &branch : s["oneOf"])
		{
			const std::string inner = Violation (v, branch, root, path);
			if (inner.empty ()) ++matched;
			else violations += (violations.empty () ? "" : " ; ") + inner;
		}
		if (matched == 0) return path + " : aucune branche de oneOf (" + violations + ")";
		if (matched > 1) return path + " : plusieurs branches de oneOf";
	}
	if (s.contains ("required") && v.is_object ())
		for (const json &name : s["required"])
			if (!v.contains (name.get<std::string> ()))
				return path + "." + name.get<std::string> () + " : requis absent";
	if (v.is_object () && (s.contains ("properties") || s.contains ("additionalProperties")))
		for (auto it = v.begin (); it != v.end (); ++it)
		{
			const std::string sub = path.empty () ? it.key () : path + "." + it.key ();
			std::string inner;
			if (s.contains ("properties") && s["properties"].contains (it.key ()))
				inner = Violation (it.value (), s["properties"][it.key ()], root, sub);
			else if (s.contains ("additionalProperties") && !s["additionalProperties"].get<bool> ())
				inner = sub + " : champ hors schéma";
			if (!inner.empty ()) return inner;
		}
	if (v.is_array ())
	{
		if (s.contains ("minItems") && v.size () < s["minItems"].get<std::size_t> ())
			return path + " : moins de minItems éléments";
		if (s.contains ("maxItems") && v.size () > s["maxItems"].get<std::size_t> ())
			return path + " : plus de maxItems éléments";
		if (s.contains ("uniqueItems") && s["uniqueItems"].get<bool> ())
			for (std::size_t i = 0; i < v.size (); ++i)
				for (std::size_t j = i + 1; j < v.size (); ++j)
					if (v[i] == v[j]) return path + " : éléments en double";
		const std::size_t prefix = s.contains ("prefixItems") ? s["prefixItems"].size () : 0;
		for (std::size_t i = 0; i < v.size () && i < prefix; ++i)
		{
			const std::string inner = Violation (v[i], s["prefixItems"][i], root, path + "[" + std::to_string (i) + "]");
			if (!inner.empty ()) return inner;
		}
		if (s.contains ("items"))
			for (std::size_t i = 0; i < v.size (); ++i)
			{
				const std::string inner = Violation (v[i], s["items"], root, path + "[" + std::to_string (i) + "]");
				if (!inner.empty ()) return inner;
			}
	}
	return std::string ();
}

json GrammarSchema (const char *file = "grammar-v2.schema")
{
	const std::filesystem::path path = std::filesystem::path ("src") / "cgarchi" / "schemas" / file;
	std::ifstream in (path, std::ios::binary);
	if (!in) return json ();
	std::ostringstream text;
	text << in.rdbuf ();
	return json::parse (text.str ());
}

// La grammaire embarquée récrite en grammar/v1 : `data` unique, garde de CLO-3 sans
// `has_data acanthus` (clé inconnue en v1).
json EmbeddedGrammarV1 ()
{
	json document = EmbeddedGrammar ();
	document["schema"] = "grammar/v1";
	document["data"] = "embedded:cinq_ordres";
	json &order = document["close"][2]["when"]["all"][0];
	order = json (order["all"][0]);
	return document;
}

// Grammaire embarquée enrichie de toutes les formes d'écriture du lecteur : gardes
// `any`, `not`, `eq` sur un paramètre de profil non booléen, `has_data flutes`,
// enfant `insert` en ligne, argument de bloc hérité.
json EveryWrittenForm ()
{
	json document = EmbeddedGrammar ();
	json &column = document["rules"][RuleIndex (document, "COL-1")]["children"];
	column[1]["when"] = json {{"all", json::array ({json {{"param", "pedestal"}},
	                                                json {{"any", json::array ({json {{"param", "envelope"}},
	                                                                            json {{"eq", json::array ({"doricFlutes", "semicircle"})}}})}}})}};
	column[6]["when"] = json {{"any", json::array ({json {{"param", "flutes"}}, json {{"not", json {{"has_data", "flutes"}}}}})}};
	document["rules"][RuleIndex (document, "MEM-1")] =
	    json {{"id", "MEM-1"}, {"lhs", "Member"}, {"op", "stack_z"}, {"children", json::array ({json {{"insert", "profile.member"}}})}};
	return document;
}

// Chaîne de `links` stack_z S0..S(links-1), un split_from_data sur `block`, sa règle
// membre ; profondeurs (kAxiomDepth = 1) : S_k à k+1, le split à links+1, la règle
// membre à links+2.
json DepthChain (int links, const std::string &block, int maxDepth)
{
	json rules = json::array ();
	for (int k = 0; k < links; ++k)
		rules.push_back (StackZ ("S" + std::to_string (k), json::array ({Symbol ("S" + std::to_string (k + 1))})));
	json split = SplitBase ("S" + std::to_string (links));
	split["block"] = block;
	rules.push_back (std::move (split));
	rules.push_back (MemberRule ());
	json document = Synthetic (std::move (rules), "S0");
	document["limits"]["maxDepth"] = maxDepth;
	return document;
}

// Message de l'interprète sur le toscan, vide si la dérivation aboutit.
std::string DerivationFailure (const g::Grammar &grammar, const cl::ColumnOptions &options = {})
{
	try
	{
		g::DeriveColumnProfile (grammar, OrderOf (0), options);
	}
	catch (const std::invalid_argument &e)
	{
		return e.what ();
	}
	return std::string ();
}

} // namespace

// ===========================================================================
//  Chargement et export
// ===========================================================================

TEST (TEST_cgarchi_classical_grammar_json, the_embedded_column_grammar_loads_without_diagnostic)
{
	const Loaded loaded = LoadText (std::string (cgarchi::VignoleColumnGrammarJson ()));
	ASSERT_TRUE (loaded.grammar.has_value ()) << cgarchi::GothicBuildReportToJson (loaded.report);
	EXPECT_TRUE (loaded.report.entries.empty ());
	EXPECT_FALSE (loaded.report.HasErrors ());
	for (std::size_t count : loaded.report.counts) EXPECT_EQ (count, 0u);
	for (std::size_t count : loaded.report.errorCounts) EXPECT_EQ (count, 0u);

	const g::Grammar &grammar = *loaded.grammar;
	EXPECT_EQ (grammar.name, "vignole-column");
	ASSERT_EQ (grammar.covers.size (), 5u);
	for (int o = 0; o < cl::kOrderCount; ++o)
		EXPECT_EQ (grammar.covers[static_cast<std::size_t> (o)], static_cast<cl::Order> (o));
	ASSERT_EQ (grammar.rules.size (), 8u);
	ASSERT_GE (grammar.axiom, 0);
	EXPECT_EQ (grammar.rules[static_cast<std::size_t> (grammar.axiom)].lhs, "Column");
	ASSERT_EQ (grammar.close.size (), 3u);
	EXPECT_EQ (grammar.close[0].terminal, g::Terminal::Lathe);
	EXPECT_EQ (grammar.close[1].terminal, g::Terminal::IonicVolutes);
	EXPECT_EQ (grammar.close[2].terminal, g::Terminal::CorinthianOrnament);
	EXPECT_EQ (grammar.limits.maxDepth, 16);
	EXPECT_EQ (grammar.limits.maxShapes, 4096);
	// Symboles résolus en indices au chargement.
	for (const g::Rule &rule : grammar.rules)
	{
		for (const g::Child &child : rule.children)
			if (child.kind == g::Child::Kind::Symbol) EXPECT_EQ (grammar.rules[static_cast<std::size_t> (child.rule)].lhs, child.symbol);
		if (rule.op == g::Op::SplitFromData) EXPECT_EQ (grammar.rules[static_cast<std::size_t> (rule.childRule)].lhs, rule.childSymbol);
	}
	EXPECT_EQ (g::ExportGrammarJson (grammar), g::ExportGrammarJson (g::VignoleColumnGrammar ()));
}

// Export canonique : relu, il redonne le même texte à l'octet, et il décrit le même
// document que la source (aucune forme perdue ni ajoutée à l'écriture).
TEST (TEST_cgarchi_classical_grammar_json, the_canonical_export_reads_back_identically)
{
	for (const json &source : {EmbeddedGrammar (), EveryWrittenForm ()})
	{
		const g::Grammar grammar = MustLoad (source);
		const std::string exported = g::ExportGrammarJson (grammar);
		EXPECT_EQ (json::parse (exported), source) << exported;

		const Loaded reread = LoadText (exported);
		ASSERT_TRUE (reread.grammar.has_value ()) << cgarchi::GothicBuildReportToJson (reread.report);
		EXPECT_TRUE (reread.report.entries.empty ());
		const std::string again = g::ExportGrammarJson (*reread.grammar);
		EXPECT_EQ (again.size (), exported.size ());
		EXPECT_TRUE (again == exported);
	}
}

// I5. La grammaire embarquée, son export et les deux terminaux de profil, à la
// règle comme en ligne, respectent grammar-v2.schema ; un terminal de clôture en
// ligne et une 1025e règle ne le respectent pas. Sa forme v1 respecte
// grammar-v1.schema et non grammar-v2.schema.
TEST (TEST_cgarchi_classical_grammar_json, the_embedded_grammar_and_the_accepted_variants_follow_the_schema)
{
	const json schema = GrammarSchema ();
	ASSERT_FALSE (schema.is_null ()) << "src/cgarchi/schemas/grammar-v2.schema introuvable";
	const json schemaV1 = GrammarSchema ("grammar-v1.schema");
	ASSERT_FALSE (schemaV1.is_null ()) << "src/cgarchi/schemas/grammar-v1.schema introuvable";
	EXPECT_EQ (Violation (EmbeddedGrammarV1 (), schemaV1, schemaV1, std::string ()), "");
	EXPECT_NE (Violation (EmbeddedGrammarV1 (), schema, schema, std::string ()), "");
	EXPECT_NE (Violation (EmbeddedGrammar (), schemaV1, schemaV1, std::string ()), "");
	const json embedded = EmbeddedGrammar ();
	EXPECT_EQ (Violation (embedded, schema, schema, std::string ()), "");
	EXPECT_EQ (Violation (json::parse (g::ExportGrammarJson (g::VignoleColumnGrammar ())), schema, schema, std::string ()), "");
	EXPECT_EQ (Violation (EveryWrittenForm (), schema, schema, std::string ()), "");

	json inlineMember = embedded;
	inlineMember["rules"][2]["children"][1] = json {{"insert", "profile.member"}};
	EXPECT_EQ (Violation (inlineMember, schema, schema, std::string ()), "");
	json ruleShaft = embedded;
	ruleShaft["rules"][7]["terminal"] = "profile.shaft";
	EXPECT_EQ (Violation (ruleShaft, schema, schema, std::string ()), "");

	json closeTerminalInline = embedded;
	closeTerminalInline["rules"][2]["children"][1] = json {{"insert", "lathe"}};
	EXPECT_NE (Violation (closeTerminalInline, schema, schema, std::string ()), "");
	EXPECT_FALSE (Load (closeTerminalInline).grammar.has_value ());
	json tooManyRules = embedded;
	while (tooManyRules["rules"].size () <= g::kMaxRules)
		tooManyRules["rules"].push_back (MemberRule ());
	EXPECT_NE (Violation (tooManyRules, schema, schema, std::string ()), "");
}

// ===========================================================================
//  Refus du §4.5
// ===========================================================================

TEST (TEST_cgarchi_classical_grammar_json, unreadable_text_is_refused_as_a_parse_error)
{
	const std::string text (cgarchi::VignoleColumnGrammarJson ());
	ExpectTextAccepted (text);
	ExpectTextRefused (text.substr (0, text.size () / 2), GothicBuildError::JsonParse, "", "");
	ExpectTextRefused (Replaced (text, "\"covers\": [", "\"covers\": [,"), GothicBuildError::JsonParse, "", "");
	ExpectTextRefused ("[]", GothicBuildError::JsonType, "", "document root must be an object");
}

TEST (TEST_cgarchi_classical_grammar_json, an_unknown_field_or_duplicate_key_is_refused_by_its_path)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);

	json root = embedded;
	root["comment"] = "x";
	ExpectRefused (root, GothicBuildError::JsonSchema, "comment", "unknown field");
	json rule = embedded;
	rule["rules"][1]["note"] = "x";
	ExpectRefused (rule, GothicBuildError::JsonSchema, "rules[1].note", "unknown field");
	json fieldOfAnotherOperator = embedded;
	fieldOfAnotherOperator["rules"][0]["block"] = "base";
	ExpectRefused (fieldOfAnotherOperator, GothicBuildError::JsonSchema, "rules[0].block", "unknown field");
	json child = embedded;
	child["rules"][0]["children"][2]["foo"] = 1;
	ExpectRefused (child, GothicBuildError::JsonSchema, "rules[0].children[2].foo", "unknown field");
	json limits = embedded;
	limits["limits"]["maxRules"] = 8;
	ExpectRefused (limits, GothicBuildError::JsonSchema, "limits.maxRules", "unknown field");
	json close = embedded;
	close["close"][0]["detail"] = "heavy";
	ExpectRefused (close, GothicBuildError::JsonSchema, "close[0].detail", "unknown field");

	const std::string text (cgarchi::VignoleColumnGrammarJson ());
	ExpectTextAccepted (text);
	ExpectTextRefused (Replaced (text, "\"name\": \"vignole-column\",", "\"name\": \"vignole-column\", \"name\": \"autre\","),
	                   GothicBuildError::JsonSchema, "name", "duplicate key");
	ExpectTextRefused (Replaced (text, "\"members\": \"in_module\",", "\"members\": \"in_module\", \"members\": \"all\","),
	                   GothicBuildError::JsonSchema, "rules[1].members", "duplicate key");
}

TEST (TEST_cgarchi_classical_grammar_json, another_schema_version_is_refused)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	ExpectAccepted (EmbeddedGrammarV1 ());
	json v3 = embedded;
	v3["schema"] = "grammar/v3";
	ExpectRefused (v3, GothicBuildError::JsonSchema, "schema", "unsupported schema \"grammar/v3\" (expected grammar/v2)");
	json other = embedded;
	other["schema"] = "classical-column/v1";
	ExpectRefused (other, GothicBuildError::JsonSchema, "schema",
	               "unsupported schema \"classical-column/v1\" (expected grammar/v2)");
	json absent = embedded;
	absent.erase ("schema");
	ExpectRefused (absent, GothicBuildError::JsonMissing, "schema", "required field is missing");
	json number = embedded;
	number["schema"] = 1;
	ExpectRefused (number, GothicBuildError::JsonType, "schema", "");
}

TEST (TEST_cgarchi_classical_grammar_json, units_data_or_parameters_outside_their_single_value_are_refused)
{
	const json embedded = EmbeddedGrammarV1 ();
	ExpectAccepted (embedded);
	json units = embedded;
	units["units"] = "metre";
	ExpectRefused (units, "units", "grammar/v1 only supports module-parts");
	json data = embedded;
	data["data"] = "embedded:monument:hephaistos";
	ExpectRefused (data, "data", "grammar/v1 only supports embedded:cinq_ordres");
	json parameters = embedded;
	parameters["parameters"] = "classical-column/v2";
	ExpectRefused (parameters, "parameters", "grammar/v1 only supports classical-column/v1");
}

TEST (TEST_cgarchi_classical_grammar_json, an_unknown_operator_terminal_or_filter_is_refused)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	json op = embedded;
	op["rules"][0]["op"] = "repeat";
	ExpectRefused (op, "rules[0].op", "unknown operator 'repeat'");
	json terminal = embedded;
	terminal["rules"][7]["terminal"] = "profile.cornice";
	ExpectRefused (terminal, "rules[7].terminal", "unknown terminal 'profile.cornice'");
	json closeInProfile = embedded;
	closeInProfile["rules"][7]["terminal"] = "lathe";
	ExpectRefused (closeInProfile, "rules[7].terminal", "unknown terminal 'lathe'");
	json inlineClose = embedded;
	inlineClose["rules"][2]["children"][1] = json {{"insert", "ionic.volutes"}};
	ExpectRefused (inlineClose, "rules[2].children[1].insert", "unknown terminal 'ionic.volutes'");
	json closeTerminal = embedded;
	closeTerminal["close"][1]["terminal"] = "doric.triglyphs";
	ExpectRefused (closeTerminal, "close[1].terminal", "unknown terminal 'doric.triglyphs'");
	json profileInClose = embedded;
	profileInClose["close"][1]["terminal"] = "profile.member";
	ExpectRefused (profileInClose, "close[1].terminal", "unknown terminal 'profile.member'");
	json members = embedded;
	members["rules"][1]["members"] = "some";
	ExpectRefused (members, "rules[1].members", "unknown member filter");
	json order = embedded;
	order["rules"][4]["order"] = "forward";
	ExpectRefused (order, "rules[4].order", "only reverse order is supported");
	json anchor = embedded;
	anchor["rules"][0]["children"][3]["mark"] = "abacusTop";
	ExpectRefused (anchor, "rules[0].children[3].mark", "unknown anchor 'abacusTop'");
}

TEST (TEST_cgarchi_classical_grammar_json, a_symbol_without_rule_or_a_second_rule_for_a_symbol_is_refused)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	json child = embedded;
	child["rules"][0]["children"][2]["symbol"] = "BasePlinth";
	ExpectRefused (child, "rules[0].children[2].symbol", "symbol has no rule: 'BasePlinth'");
	json split = embedded;
	split["rules"][1]["child"] = "Moulding";
	ExpectRefused (split, "rules[1].child", "symbol has no rule: 'Moulding'");
	json select = embedded;
	select["rules"][6]["cases"][2]["symbol"] = "Corona";
	ExpectRefused (select, "rules[6].cases[2].symbol", "symbol has no rule: 'Corona'");
	json second = embedded;
	second["rules"][7]["lhs"] = "Block";
	ExpectRefused (second, "rules[7].lhs", "duplicate rule for symbol 'Block'");
	json axiom = embedded;
	axiom["axiom"] = "Temple";
	ExpectRefused (axiom, "axiom", "symbol has no rule: 'Temple'");
	json id = embedded;
	id["rules"][7]["id"] = "COL-1";
	ExpectRefused (id, "rules[7].id", "duplicate rule id");
}

TEST (TEST_cgarchi_classical_grammar_json, a_cyclic_rule_set_is_refused)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	json cycle = embedded;
	cycle["rules"][7] = json {{"id", "MEM-1"}, {"lhs", "Member"}, {"op", "stack_z"}, {"children", json::array ({Symbol ("Column")})}};
	ExpectRefused (cycle, "rules[0]", "cycle in symbol graph");

	const json acyclic = Synthetic (json::array ({StackZ ("A", json::array ({Symbol ("B")})), SplitBase ("B"), MemberRule ()}), "A");
	ExpectAccepted (acyclic);
	ExpectRefused (Synthetic (json::array ({StackZ ("A", json::array ({Symbol ("A")}))}), "A"), "rules[0]", "cycle in symbol graph");
	json selectCycle = acyclic;
	selectCycle["rules"][1] = json {{"id", "R-B"}, {"lhs", "B"}, {"op", "select"}, {"cases", json::array ({Symbol ("A")})}};
	ExpectRefused (selectCycle, "rules[0]", "cycle in symbol graph");
}

TEST (TEST_cgarchi_classical_grammar_json, covers_outside_the_five_orders_or_empty_is_refused)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	json empty = embedded;
	empty["covers"] = json::array ();
	ExpectRefused (empty, "covers", "must cover at least one order");
	json unknown = embedded;
	unknown["covers"] = json::array ({"toscan", "gothique"});
	ExpectRefused (unknown, "covers[1]", "unknown order 'gothique'");
	json twice = embedded;
	twice["covers"] = json::array ({"toscan", "toscan"});
	ExpectRefused (twice, "covers[1]", "duplicate covered order");
	json one = embedded;
	one["covers"] = json::array ({"composite"});
	ExpectAccepted (one);
}

// Un bloc lié absent d'un ordre couvert est refusé s'il est atteignable pour cet ordre ;
// les gardes has_block, has_data et eq order sont évaluées par ordre.
TEST (TEST_cgarchi_classical_grammar_json, a_block_absent_from_a_covered_order_is_refused)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	// COR-1 réduit à son cas par défaut : `corniche` devient atteignable pour le dorique.
	json corniche = embedded;
	json &cases = corniche["rules"][6]["cases"];
	cases.erase (0);
	cases.erase (0);
	ExpectRefused (corniche, "rules[4].block", "block 'corniche' is absent from covered order 'dorique'");
	json doricOnly = corniche;
	doricOnly["covers"] = json::array ({"toscan", "ionique", "corinthien", "composite"});
	ExpectAccepted (doricOnly);

	json absentEverywhere = embedded;
	absentEverywhere["rules"][0]["children"][6]["args"]["block"] = "astragale";
	ExpectRefused (absentEverywhere, "rules[4].block", "block 'astragale' is absent from covered order 'toscan'");
	json splitBlock = embedded;
	splitBlock["rules"][1]["block"] = "socle";
	ExpectRefused (splitBlock, "rules[1].block", "block 'socle' is absent from covered order 'toscan'");

	// Gardé par has_block, ou par eq order, le même bloc n'est atteignable que là où il existe.
	json guarded = embedded;
	guarded["rules"][0]["children"].push_back (
	    json {{"symbol", "Block"}, {"args", {{"block", "corniche_mutules"}}}, {"when", {{"has_block", "corniche_mutules"}}}});
	ExpectAccepted (guarded);
	json byOrder = embedded;
	byOrder["rules"][0]["children"].push_back (
	    json {{"symbol", "Block"}, {"args", {{"block", "corniche_mutules"}}}, {"when", {{"eq", json::array ({"order", "dorique"})}}}});
	ExpectAccepted (byOrder);
	json byParameter = embedded;
	byParameter["rules"][0]["children"].push_back (
	    json {{"symbol", "Block"}, {"args", {{"block", "corniche_mutules"}}}, {"when", {{"param", "entablature"}}}});
	ExpectRefused (byParameter, "rules[4].block", "block 'corniche_mutules' is absent from covered order 'toscan'");
}

// Le chargement compte la profondeur comme l'interprète : un bloc absent est refusé
// à toute profondeur que l'interprète atteint, au-delà de maxDepth/2 compris.
TEST (TEST_cgarchi_classical_grammar_json, a_block_absent_deeper_than_half_the_depth_limit_is_refused)
{
	constexpr int kMaxDepth = 16;
	constexpr int kLinks = 9; // split à la profondeur 10, dans ]maxDepth/2, maxDepth]
	ExpectRefused (DepthChain (kLinks, "inexistant", kMaxDepth), "rules[9].block",
	               "block 'inexistant' is absent from covered order 'toscan'");
	const json present = DepthChain (kLinks, "base", kMaxDepth);
	ExpectAccepted (present);
	g::Grammar grammar = MustLoad (present);
	EXPECT_EQ (DerivationFailure (grammar), "");
	// L'interprète atteint ce split et y échoue sur le bloc absent.
	grammar.rules[kLinks].block = "inexistant";
	const std::string failure = DerivationFailure (grammar);
	EXPECT_NE (failure.find ("bloc absent : toscan/inexistant"), std::string::npos) << failure;
}

// Frontière de limits.maxDepth : la chaîne la plus profonde que l'interprète dérive
// est acceptée, la suivante est refusée au chargement, et l'interprète y échoue.
TEST (TEST_cgarchi_classical_grammar_json, the_loader_and_the_interpreter_agree_on_the_depth_limit)
{
	constexpr int kMaxDepth = 16;
	constexpr int kDeepest = kMaxDepth - 2; // règle membre à la profondeur maxDepth
	const json atLimit = DepthChain (kDeepest, "base", kMaxDepth);
	ExpectAccepted (atLimit);
	EXPECT_EQ (DerivationFailure (MustLoad (atLimit)), "");

	ExpectRefused (DepthChain (kDeepest + 1, "base", kMaxDepth), "rules[16]",
	               "rule is reachable at depth 17, beyond limits.maxDepth 16");
	g::Grammar beyond = MustLoad (DepthChain (kDeepest + 1, "base", g::kMaxDepthLimit));
	EXPECT_EQ (DerivationFailure (beyond), "");
	beyond.limits.maxDepth = kMaxDepth;
	const std::string failure = DerivationFailure (beyond);
	EXPECT_NE (failure.find ("synthetic/R-Member @ "), std::string::npos) << failure;
	EXPECT_NE (failure.find ("limite maxDepth atteinte"), std::string::npos) << failure;

	// Bloc absent : un split à la profondeur maxDepth est atteint, donc vérifié ; un
	// split à maxDepth + 1 est refusé par la profondeur, comme l'interprète l'arrête.
	ExpectRefused (DepthChain (kMaxDepth - 1, "inexistant", kMaxDepth), "rules[15].block",
	               "block 'inexistant' is absent from covered order 'toscan'");
	ExpectRefused (DepthChain (kMaxDepth, "inexistant", kMaxDepth), "rules[16]",
	               "rule is reachable at depth 17, beyond limits.maxDepth 16");

	// Grammaire embarquée : profondeur 5 (Column, Entablature, Cornice, Block, Member).
	const json embedded = EmbeddedGrammar ();
	json depth5 = embedded;
	depth5["limits"]["maxDepth"] = 5;
	cl::ColumnOptions withEntablature;
	withEntablature.entablature = true;
	g::Grammar vignole = MustLoad (depth5);
	EXPECT_EQ (DerivationFailure (vignole, withEntablature), "");
	vignole.limits.maxDepth = 4;
	EXPECT_NE (DerivationFailure (vignole, withEntablature).find ("limite maxDepth atteinte"), std::string::npos);
}

// Un split_from_data dont le bloc ne retient aucun membre ne développe pas sa règle
// membre : ni la profondeur ni les blocs n'y sont vérifiés, comme l'interprète.
TEST (TEST_cgarchi_classical_grammar_json, a_split_retaining_no_member_does_not_expand_its_child)
{
	const cl::OrderData &tuscan = OrderOf (0);
	const auto empty = std::find_if (tuscan.blocks.begin (), tuscan.blocks.end (), [] (const cl::Block &block) {
		return !block.members.empty () && std::none_of (block.members.begin (), block.members.end (), [&] (const cl::Member &m) {
			return g::RetainsMember (g::MemberFilter::OutsideModule, block, m);
		});
	});
	ASSERT_NE (empty, tuscan.blocks.end ()) << "aucun bloc toscan sans membre hors module";
	json rules = json::array ({StackZ ("S", json::array ({Symbol ("Empty")})), SplitBase ("Empty"),
	                           json {{"id", "R-Member"}, {"lhs", "Member"}, {"op", "split_from_data"}, {"block", "inexistant"},
	                                 {"members", "all"}, {"order", "reverse"}, {"child", "Leaf"}},
	                           json {{"id", "R-Leaf"}, {"lhs", "Leaf"}, {"op", "insert"}, {"terminal", "profile.member"}}});
	rules[1]["block"] = empty->key;
	rules[1]["members"] = "outside_module";
	const json document = Synthetic (rules, "S");
	ExpectAccepted (document);
	EXPECT_EQ (DerivationFailure (MustLoad (document)), "");
	// Le même split sur tous les membres développe sa règle membre et atteint le bloc absent.
	rules[1]["members"] = "all";
	ExpectRefused (Synthetic (rules, "S"), "rules[2].block", "block 'inexistant' is absent from covered order 'toscan'");
}

TEST (TEST_cgarchi_classical_grammar_json, a_guard_on_an_unknown_parameter_or_value_is_refused)
{
	const json embedded = EmbeddedGrammarV1 ();
	ExpectAccepted (embedded);
	json parameter = embedded;
	parameter["rules"][0]["children"][0]["when"] = json {{"param", "colour"}};
	ExpectRefused (parameter, "rules[0].children[0].when.param", "unknown parameter 'colour'");
	json notBoolean = embedded;
	notBoolean["rules"][0]["children"][0]["when"] = json {{"param", "order"}};
	ExpectRefused (notBoolean, "rules[0].children[0].when.param", "parameter is not boolean");
	json equalParameter = embedded;
	equalParameter["rules"][0]["children"][0]["when"] = json {{"eq", json::array ({"colour", "red"})}};
	ExpectRefused (equalParameter, "rules[0].children[0].when.eq[0]", "unknown parameter 'colour'");
	json cornice = embedded;
	cornice["rules"][6]["cases"][0]["when"]["all"][1] = json {{"eq", json::array ({"doricCornice", "corbels"})}};
	ExpectRefused (cornice, "rules[6].cases[0].when.all[1].eq[1]", "value is outside the parameter domain");
	json order = embedded;
	order["close"][2]["when"]["all"][0] = json {{"eq", json::array ({"order", "gothique"})}};
	ExpectRefused (order, "close[2].when.all[0].eq[1]", "value is outside the parameter domain");
	json ornaments = embedded;
	ornaments["close"][2]["when"]["all"][2]["not"] = json {{"eq", json::array ({"capitalOrnaments", "baroque"})}};
	ExpectRefused (ornaments, "close[2].when.all[2].not.eq[1]", "value is outside the parameter domain");
	json data = embedded;
	data["close"][1]["when"]["all"][1] = json {{"has_data", "acanthus"}};
	ExpectRefused (data, "close[1].when.all[1].has_data", "unknown data key");
	json twoOperators = embedded;
	twoOperators["rules"][0]["children"][0]["when"] = json {{"param", "pedestal"}, {"has_block", "piedestal"}};
	ExpectRefused (twoOperators, "rules[0].children[0].when", "guard must contain exactly one operator");
	json emptyAll = embedded;
	emptyAll["rules"][0]["children"][0]["when"] = json {{"all", json::array ()}};
	ExpectRefused (emptyAll, "rules[0].children[0].when.all", "must not be empty");
}

TEST (TEST_cgarchi_classical_grammar_json, a_profile_rule_guarded_by_a_close_parameter_is_refused)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	json volutes = embedded;
	volutes["rules"][0]["children"][10]["when"] = json {{"all", json::array ({json {{"param", "entablature"}}, json {{"param", "volutes"}}})}};
	ExpectRefused (volutes, "rules[0].children[10].when", "profile rules cannot depend on close-phase parameters");
	json ornaments = embedded;
	ornaments["rules"][6]["cases"][1]["when"] = json {{"not", json {{"eq", json::array ({"capitalOrnaments", "none"})}}}};
	ExpectRefused (ornaments, "rules[6].cases[1].when", "profile rules cannot depend on close-phase parameters");
	json mark = embedded;
	mark["rules"][0]["children"][1]["when"] = json {{"param", "volutes"}};
	ExpectRefused (mark, "rules[0].children[1].when", "profile rules cannot depend on close-phase parameters");
}

TEST (TEST_cgarchi_classical_grammar_json, a_terminal_before_its_required_mark_is_refused)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	ASSERT_EQ (embedded["rules"][0]["children"][3]["mark"], "shaftFoot");
	json moved = embedded;
	json &children = moved["rules"][0]["children"];
	const json foot = children[3];
	children.erase (3);
	children.insert (children.begin () + 4, foot);
	ASSERT_EQ (children[4]["mark"], "shaftFoot");
	ExpectRefused (moved, "rules[2].children[1].insert", "profile.shaft requires an earlier unguarded mark shaftFoot");
	json guarded = embedded;
	guarded["rules"][0]["children"][3]["when"] = json {{"param", "pedestal"}};
	ExpectRefused (guarded, "rules[2].children[1].insert", "profile.shaft requires an earlier unguarded mark shaftFoot");
	json removed = embedded;
	removed["rules"][0]["children"].erase (3);
	ExpectRefused (removed, "rules[2].children[1].insert", "profile.shaft requires an earlier unguarded mark shaftFoot");
}

// Le fût s'arrête sous fut_haut : un second profile.shaft sur le même shaftFoot a une
// hauteur non positive. Seul un mark shaftFoot non gardé entre les deux l'admet.
TEST (TEST_cgarchi_classical_grammar_json, a_second_shaft_on_the_same_shaft_foot_is_refused)
{
	const char *message = "profile.shaft follows a profile.shaft without an intervening unguarded mark shaftFoot";
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	ASSERT_EQ (embedded["rules"][0]["children"][4]["symbol"], "ShaftZone");
	ASSERT_EQ (embedded["rules"][2]["children"][1]["insert"], "profile.shaft");
	const auto with = [&] (std::initializer_list<json> inserted) {
		json document = embedded;
		json &children = document["rules"][0]["children"];
		std::ptrdiff_t at = 5;
		for (const json &child : inserted) children.insert (children.begin () + at++, child);
		return document;
	};
	ExpectRefused (with ({json {{"insert", "profile.shaft"}}}), "rules[0].children[5].insert", message);
	ExpectRefused (with ({Symbol ("ShaftZone")}), "rules[2].children[1].insert", message);
	ExpectRefused (with ({json {{"symbol", "ShaftZone"}, {"when", {{"param", "flutes"}}}}}), "rules[2].children[1].insert", message);
	ExpectRefused (with ({json {{"mark", "shaftFoot"}, {"when", {{"param", "flutes"}}}}, Symbol ("ShaftZone")}),
	               "rules[2].children[1].insert", message);
	// Premier fût gardé : supposé posé, le second est refusé.
	json guardedFirst = with ({Symbol ("ShaftZone")});
	guardedFirst["rules"][0]["children"][4]["when"] = json {{"param", "flutes"}};
	ExpectRefused (guardedFirst, "rules[2].children[1].insert", message);

	// Sans congés : ceux d'un fût reposé dépendent des données, pas de la construction.
	cl::ColumnOptions noFillets;
	noFillets.shaftFillets = false;
	const json remarked = with ({json {{"mark", "shaftFoot"}}, Symbol ("ShaftZone")});
	ExpectAccepted (remarked);
	g::Grammar grammar = MustLoad (remarked);
	EXPECT_EQ (DerivationFailure (grammar, noFillets), "");
	// Sans le second mark shaftFoot, l'interprète échoue sur le second fût.
	grammar.rules[0].children.erase (grammar.rules[0].children.begin () + 5);
	const std::string failure = DerivationFailure (grammar, noFillets);
	EXPECT_NE (failure.find ("fut de hauteur non positive"), std::string::npos) << failure;

	// Un split_from_data répète sa règle membre : un fût par membre sur le même shaftFoot.
	const auto perMember = [] (json shaftChildren) {
		return Synthetic (json::array ({StackZ ("S", json::array ({json {{"mark", "shaftFoot"}}, Symbol ("Split")})),
		                                json {{"id", "R-Split"}, {"lhs", "Split"}, {"op", "split_from_data"}, {"block", "base"},
		                                      {"members", "all"}, {"order", "reverse"}, {"child", "Shaft"}},
		                                StackZ ("Shaft", std::move (shaftChildren))}),
		                  "S");
	};
	ExpectRefused (perMember (json::array ({json {{"insert", "profile.shaft"}}})), "rules[2].children[0].insert", message);
	const json perMemberRemarked = perMember (json::array ({json {{"mark", "shaftFoot"}}, json {{"insert", "profile.shaft"}}}));
	ExpectAccepted (perMemberRemarked);
	EXPECT_EQ (DerivationFailure (MustLoad (perMemberRemarked), noFillets), "");
}

TEST (TEST_cgarchi_classical_grammar_json, a_profile_member_outside_a_split_is_refused)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	json inlineMember = embedded;
	inlineMember["rules"][0]["children"].insert (inlineMember["rules"][0]["children"].begin (), json {{"insert", "profile.member"}});
	ExpectRefused (inlineMember, "rules[0].children[0].insert", "profile.member requires an enclosing split_from_data");
	json symbol = embedded;
	symbol["rules"][0]["children"].push_back (Symbol ("Member"));
	ExpectRefused (symbol, "rules[7].terminal", "profile.member requires an enclosing split_from_data");
	json select = embedded;
	select["rules"][6]["cases"][2] = Symbol ("Member");
	ExpectRefused (select, "rules[7].terminal", "profile.member requires an enclosing split_from_data");
	json axiom = Synthetic (json::array ({MemberRule ()}), "Member");
	ExpectRefused (axiom, "rules[0].terminal", "profile.member requires an enclosing split_from_data");
	ExpectAccepted (Synthetic (json::array ({SplitBase ("S"), MemberRule ()}), "S"));
}

TEST (TEST_cgarchi_classical_grammar_json, a_select_without_default_or_a_close_without_leading_unguarded_lathe_is_refused)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	json select = embedded;
	select["rules"][6]["cases"][2]["when"] = json {{"param", "entablature"}};
	ExpectRefused (select, "rules[6].cases", "select requires a final unguarded case");
	json noCase = embedded;
	noCase["rules"][6]["cases"] = json::array ();
	ExpectRefused (noCase, "rules[6].cases", "select requires a final unguarded case");

	json swapped = embedded;
	std::swap (swapped["close"][0], swapped["close"][1]);
	ExpectRefused (swapped, "close", "lathe must be the first and only lathe close step");
	json twice = embedded;
	twice["close"].push_back (json {{"id", "CLO-4"}, {"terminal", "lathe"}});
	ExpectRefused (twice, "close", "lathe must be the first and only lathe close step");
	json none = embedded;
	none["close"] = json::array ();
	ExpectRefused (none, "close", "lathe must be the first and only lathe close step");
	json guarded = embedded;
	guarded["close"][0]["when"] = json {{"param", "pedestal"}};
	ExpectRefused (guarded, "close[0].when", "the lathe close step must not be guarded");
	json closeId = embedded;
	closeId["close"][2]["id"] = "CLO-1";
	ExpectRefused (closeId, "close[2].id", "duplicate close id");
}

// Une étape de clôture atteignable pour un ordre couvert sans ses données est refusée ;
// la garde est évaluée statiquement par ordre couvert.
TEST (TEST_cgarchi_classical_grammar_json, a_close_step_reachable_without_its_data_is_refused)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	json volutes = embedded;
	volutes["close"][1]["when"] = json {{"param", "volutes"}};
	ExpectRefused (volutes, "close[1]", "ionic.volutes is reachable for covered order 'toscan' without volute data");
	json ionicOnly = volutes;
	ionicOnly["covers"] = json::array ({"ionique"});
	ExpectAccepted (ionicOnly);

	json order = embedded;
	order["close"][2]["when"]["all"].erase (0);
	ExpectRefused (order, "close[2]", "corinthian.ornament is reachable for covered order 'toscan'");
	json corinthianOnly = order;
	corinthianOnly["covers"] = json::array ({"corinthien"});
	ExpectAccepted (corinthianOnly);

	json ornaments = embedded;
	ornaments["close"][2]["when"]["all"].erase (2);
	ExpectRefused (ornaments, "close[2]", "corinthian.ornament is reachable with capitalOrnaments none");
	json unguarded = embedded;
	unguarded["close"][2].erase ("when");
	ExpectRefused (unguarded, "close[2]", "corinthian.ornament is reachable for covered order 'toscan'");
	json lightOnly = embedded;
	lightOnly["close"][2]["when"]["all"][2] = json {{"eq", json::array ({"capitalOrnaments", "light"})}};
	ExpectAccepted (lightOnly);
}

TEST (TEST_cgarchi_classical_grammar_json, limits_out_of_bounds_are_refused)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	const auto withLimits = [&] (int depth, int shapes) {
		json document = embedded;
		document["limits"] = json {{"maxDepth", depth}, {"maxShapes", shapes}};
		return document;
	};
	json flat = Synthetic (json::array ({StackZ ("S", json::array ({json {{"mark", "shaftFoot"}}}))}), "S");
	flat["limits"] = json {{"maxDepth", 1}, {"maxShapes", 1}};
	ExpectAccepted (flat);
	// La grammaire embarquée descend à la profondeur 5 (Column, Entablature, Cornice, Block, Member).
	ExpectAccepted (withLimits (5, 1));
	ExpectRefused (withLimits (4, 1), "rules[7]", "rule is reachable at depth 5, beyond limits.maxDepth 4");
	ExpectAccepted (withLimits (g::kMaxDepthLimit, g::kMaxShapesLimit));
	ExpectRefused (withLimits (0, 4096), "limits.maxDepth", "0 outside [1, 64]");
	ExpectRefused (withLimits (65, 4096), "limits.maxDepth", "65 outside [1, 64]");
	ExpectRefused (withLimits (16, 0), "limits.maxShapes", "0 outside [1, 100000]");
	ExpectRefused (withLimits (16, 100001), "limits.maxShapes", "100001 outside [1, 100000]");
	json fractional = embedded;
	fractional["limits"]["maxDepth"] = 2.5;
	ExpectRefused (fractional, GothicBuildError::JsonType, "limits.maxDepth", "");
}

TEST (TEST_cgarchi_classical_grammar_json, a_missing_required_field_is_refused)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	for (const char *field : {"name", "units", "data", "parameters", "covers", "axiom", "rules", "close", "limits"})
	{
		SCOPED_TRACE (field);
		json document = embedded;
		document.erase (field);
		ExpectRefused (document, GothicBuildError::JsonMissing, field, "required field is missing");
	}
	json lhs = embedded;
	lhs["rules"][0].erase ("lhs");
	ExpectRefused (lhs, GothicBuildError::JsonMissing, "rules[0].lhs", "required field is missing");
	json child = embedded;
	child["rules"][1].erase ("child");
	ExpectRefused (child, GothicBuildError::JsonMissing, "rules[1].child", "required field is missing");
	json terminal = embedded;
	terminal["close"][1].erase ("terminal");
	ExpectRefused (terminal, GothicBuildError::JsonMissing, "close[1].terminal", "required field is missing");
	json shapes = embedded;
	shapes["limits"].erase ("maxShapes");
	ExpectRefused (shapes, GothicBuildError::JsonMissing, "limits.maxShapes", "required field is missing");
}

TEST (TEST_cgarchi_classical_grammar_json, a_field_of_the_wrong_type_is_refused)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	json covers = embedded;
	covers["covers"] = "toscan";
	ExpectRefused (covers, GothicBuildError::JsonType, "covers", "expected array");
	json rules = embedded;
	rules["rules"] = json::object ();
	ExpectRefused (rules, GothicBuildError::JsonType, "rules", "expected array");
	json children = embedded;
	children["rules"][0]["children"] = json::object ();
	ExpectRefused (children, GothicBuildError::JsonType, "rules[0].children", "expected array");
	json guard = embedded;
	guard["rules"][0]["children"][0]["when"] = "pedestal";
	ExpectRefused (guard, GothicBuildError::JsonType, "rules[0].children[0].when", "expected guard object");
	json depth = embedded;
	depth["limits"]["maxDepth"] = "16";
	ExpectRefused (depth, GothicBuildError::JsonType, "limits.maxDepth", "");
	json name = embedded;
	name["name"] = 3;
	ExpectRefused (name, GothicBuildError::JsonType, "name", "");
}

// I3. Validation des ancrages linéaire en taille de grammaire : 64 règles
// Sk = stack_z [Sk+1, Sk+1] (2^64 chemins) se valident, acceptées ou refusées,
// en une passe par règle.
TEST (TEST_cgarchi_classical_grammar_json, a_doubling_rule_chain_is_validated_in_linear_time)
{
	// S0..S61 aux profondeurs 1..62, le split à 63, la règle membre à 64 = limits.maxDepth.
	static constexpr int kChain = 62;
	const auto doubling = [] (json tail, json extra) {
		json rules = json::array ();
		for (int k = 0; k < kChain; ++k)
			rules.push_back (StackZ ("S" + std::to_string (k),
			                         json::array ({Symbol ("S" + std::to_string (k + 1)), Symbol ("S" + std::to_string (k + 1))})));
		rules.push_back (std::move (tail));
		for (json &rule : extra) rules.push_back (std::move (rule));
		return Synthetic (std::move (rules), "S0");
	};
	const json accepted = doubling (SplitBase ("S" + std::to_string (kChain)), json::array ({MemberRule ()}));
	const json refused = doubling (StackZ ("S" + std::to_string (kChain), json::array ({json {{"insert", "profile.shaft"}}})),
	                               json::array ());

	const auto start = std::chrono::steady_clock::now ();
	ExpectAccepted (accepted);
	ExpectRefused (refused, "rules[" + std::to_string (kChain) + "].children[0].insert",
	               "profile.shaft requires an earlier unguarded mark shaftFoot");
	const double seconds = std::chrono::duration<double> (std::chrono::steady_clock::now () - start).count ();
	// Majorant large : la passe linéaire prend de l'ordre de la milliseconde,
	// le parcours de chaque chemin ne se terminerait pas.
	EXPECT_LT (seconds, 2.0);
}

// I4. Détection de cycle à pile explicite, plafond de règles (kMaxRules) appliqué avant.
TEST (TEST_cgarchi_classical_grammar_json, a_long_rule_chain_is_checked_without_recursion_and_the_rule_count_is_capped)
{
	const auto chain = [] (std::size_t count, bool cyclic) {
		json rules = json::array ();
		for (std::size_t k = 0; k + 2 < count; ++k)
			rules.push_back (StackZ ("S" + std::to_string (k), json::array ({Symbol ("S" + std::to_string (k + 1))})));
		if (cyclic)
			rules.push_back (StackZ ("S" + std::to_string (count - 2), json::array ({Symbol ("S0")})));
		else
			rules.push_back (SplitBase ("S" + std::to_string (count - 2)));
		rules.push_back (MemberRule ());
		return Synthetic (std::move (rules), "S0");
	};
	// Acyclique, la chaîne passe les validations sans récursion puis dépasse limits.maxDepth (64) en S64.
	ExpectRefused (chain (g::kMaxRules, false), "rules[64]", "rule is reachable at depth 65, beyond limits.maxDepth 64");
	ExpectAccepted (chain (64, false));
	ExpectRefused (chain (g::kMaxRules, true), "rules[0]", "cycle in symbol graph");
	ExpectRefused (chain (g::kMaxRules + 1, false), "rules", "more than " + std::to_string (g::kMaxRules) + " rules");
	// Le plafond vaut aussi pour la grammaire embarquée complétée de règles inertes.
	json padded = EmbeddedGrammar ();
	while (padded["rules"].size () < g::kMaxRules)
		padded["rules"].push_back (json {{"id", "PAD-" + std::to_string (padded["rules"].size ())},
		                                 {"lhs", "Pad" + std::to_string (padded["rules"].size ())},
		                                 {"op", "insert"}, {"terminal", "profile.member"}});
	ExpectAccepted (padded);
	padded["rules"].push_back (json {{"id", "PAD-X"}, {"lhs", "PadX"}, {"op", "insert"}, {"terminal", "profile.member"}});
	ExpectRefused (padded, "rules", "more than " + std::to_string (g::kMaxRules) + " rules");
}
