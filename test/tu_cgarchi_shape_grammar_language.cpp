// Langage .grammar : lexique, syntaxe et verification statique au chargement
// (specification src/cgarchi/docs/temple_grammar_language.md), contre les
// bibliotheques de test (tu_cgarchi_shape_grammar_libraries.h). Chaque grammaire
// fautive est refusee avec sa categorie, son sujet et sa ligne.

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <cgarchi/shape_grammar_core_language.h>

#include "tu_cgarchi_shape_grammar_libraries.h"

using namespace cgarchi::shape_grammar;
using shape_grammar_test::TestLibraries;

namespace
{

// "categorie|sujet|ligne", "categorie|sujet|ligne|colonne", ou "accepte".
std::string Refusal (const std::string &text, bool withColumn = false)
{
	try
	{
		LoadGrammar (text, "essai.grammar", TestLibraries ());
	}
	catch (const GrammarError &e)
	{
		std::string out = std::string (CategoryId (e.Category ())) + "|" + e.Subject () + "|" + std::to_string (e.Line ());
		if (withColumn)
			out += "|" + std::to_string (e.Column ());
		return out;
	}
	return "accepte";
}

std::shared_ptr<const GrammarTree> Load (const std::string &text) { return LoadGrammar (text, "essai.grammar", TestLibraries ()); }

// what () de la GrammarError levee, ou "accepte".
std::string What (const std::string &text)
{
	try
	{
		LoadGrammar (text, "essai.grammar", TestLibraries ());
	}
	catch (const GrammarError &e)
	{
		return e.what ();
	}
	return "accepte";
}

std::string Repeat (const std::string &s, int n)
{
	std::string out;
	for (int i = 0; i < n; ++i)
		out += s;
	return out;
}

// `levels` paires de parentheses autour de `inner`.
std::string Parenthesized (const std::string &inner, int levels) { return Repeat ("(", levels) + inner + Repeat (")", levels); }

const std::string kHead = "grammar essai/v2\nuses boites\n";   // lignes 1 et 2

// Exemples de reference de la specification (paragraphe 10).
const std::string kE1 =
	"grammar essai/v2\n"
	"uses boites\n"
	"param n int 1..5 = 3 \"nombre de boites\"\n"
	"axiom A\n"
	"A --> for k in 0 .. n - 1 : B(k)\n"
	"B(k: num) --> boites.boite {\n"
	"    cote = 1 m\n"
	"} @ (2 * k, 0, 0)\n";

const std::string kE2 =
	"grammar essai/v2\n"
	"uses boites\n"
	"axiom A\n"
	"A --> B C B\n"
	"B --> boites.boite {\n"
	"    cote = 1 m\n"
	"}\n"
	"C --> boites.boite {\n"
	"    cote = 2 m\n"
	"}\n";

const std::string kE3 =
	"grammar essai/v2\n"
	"uses boites\n"
	"param forme enum { petit, grand, aucun } = petit\n"
	"axiom A\n"
	"A --> B\n"
	"B : forme == \"petit\" --> boites.boite {\n"
	"    cote = 1 m\n"
	"}\n"
	"B : forme == \"grand\" or forme == \"petit\" --> boites.boite {\n"
	"    cote = 2 m\n"
	"}\n";

const std::string kE4 =
	"grammar essai/v2\n"
	"uses boites\n"
	"axiom A\n"
	"A --> {\n"
	"    boites.boite {\n"
	"        cote = 0.1 m\n"
	"    } -> socle\n"
	"    boites.boite {\n"
	"        cote = 1 m\n"
	"    } @ (0, 0, socle.dessus)\n"
	"}\n";

const std::string kE4b =
	"grammar essai/v2\n"
	"uses boites\n"
	"axiom A\n"
	"A --> {\n"
	"    boites.boite {\n"
	"        cote = 1 m\n"
	"    } @ (0, 0, socle.dessus)\n"
	"    boites.boite {\n"
	"        cote = 0.1 m\n"
	"    } -> socle\n"
	"}\n";

const std::string kE5 =
	"grammar essai/v2\n"
	"uses boites\n"
	"param k int 0..3 = 1 \"k\"\n"
	"axiom A\n"
	"A --> for k in 0 .. 2 : B\n"
	"B --> boites.boite {\n"
	"    cote = 1 m\n"
	"}\n";

const std::string kE6 =
	"grammar essai/v2\n"
	"uses boites\n"
	"axiom A\n"
	"A --> B\n"
	"B --> A\n";

const std::string kE7 =
	"grammar essai/v2\n"
	"uses boites\n"
	"axiom A\n"
	"A : 1 == 0 --> C\n";

const std::string kE7b =
	"grammar essai/v2\n"
	"uses boites\n"
	"axiom A\n"
	"A : 1 == 0 --> boites.boite {\n"
	"    cote = 1 / 0 m\n"
	"}\n";

const std::string kE8 =
	"grammar essai/v2\n"
	"uses boites\n"
	"param n int 1..5 = 3 \"n\"\n"
	"require n % 2 == 1 : n \"n impair attendu\"\n"
	"axiom A\n"
	"A --> boites.boite {\n"
	"    cote = n m\n"
	"}\n";

const std::string kE10 =
	"grammar essai/v2\n"
	"uses boites\n"
	"axiom A\n"
	"A --> B @ (1, 0, 0)\n"
	"B --> boites.boite {\n"
	"    cote = 1 m\n"
	"} @ (0.1, 0, 0)\n";

const std::string kE11 =
	"grammar essai/v2\n"
	"uses boites\n"
	"axiom A\n"
	"A --> each p in boites.rangee(3, 2) : boites.boite {\n"
	"    cote = 1 m\n"
	"} @ p\n";

const std::string kE13 =
	"grammar essai/v2\n"
	"uses boites\n"
	"axiom A\n"
	"A --> for k in 0 .. 1 : B C\n"
	"B --> boites.boite {\n"
	"    cote = 1 m\n"
	"}\n"
	"C --> boites.boite {\n"
	"    cote = 2 m\n"
	"}\n";

// Une regle complete, a ajouter apres les declarations d'un cas.
const std::string kAxiomBox = "axiom A\nA --> boites.boite {\n    cote = 1 m\n}\n";

std::string Replace (std::string text, const std::string &from, const std::string &to)
{
	const std::size_t at = text.find (from);
	EXPECT_NE(at, std::string::npos) << from;
	if (at != std::string::npos)
		text.replace (at, from.size (), to);
	return text;
}

} // namespace

// ---------------------------------------------------------------------------
// Lexique
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_shape_grammar_language, every_token_carries_its_line_and_column)
{
	const std::vector<Token> t = TokenizeGrammar ("grammar essai/v2\nuses boites\nparam n int 4..12 = 6\n", "t");
	struct Expected { Tok kind; const char *text; int line, column; };
	const std::vector<Expected> expected = {
		{Tok::Ident, "grammar", 1, 1}, {Tok::GrammarId, "essai/v2", 1, 9}, {Tok::Newline, "", 1, 17},
		{Tok::Ident, "uses", 2, 1}, {Tok::Ident, "boites", 2, 6}, {Tok::Newline, "", 2, 12},
		{Tok::Ident, "param", 3, 1}, {Tok::Ident, "n", 3, 7}, {Tok::Ident, "int", 3, 9}, {Tok::Number, "4", 3, 13},
		{Tok::Op, "..", 3, 14}, {Tok::Number, "12", 3, 16}, {Tok::Op, "=", 3, 19}, {Tok::Number, "6", 3, 21},
		{Tok::Newline, "", 3, 22}, {Tok::End, "", 4, 1}};
	ASSERT_EQ(t.size (), expected.size ());
	for (std::size_t i = 0; i < t.size (); ++i)
	{
		EXPECT_EQ(t[i].kind, expected[i].kind) << i;
		EXPECT_EQ(t[i].text, expected[i].text) << i;
		EXPECT_EQ(t[i].line, expected[i].line) << i;
		EXPECT_EQ(t[i].column, expected[i].column) << i;
	}
	EXPECT_EQ(t[11].number, 12.0);
}

// Fin de ligne ignoree entre ( ) et entre [ ] ; CR LF compte pour une ligne ; la
// fin du texte vaut une fin de ligne.
TEST(TEST_cgarchi_shape_grammar_language, line_ends_are_ignored_inside_parentheses_and_brackets)
{
	const std::vector<Token> t = TokenizeGrammar ("a (b,\r\n c) [d,\n e]\r\nf", "t");
	std::string kinds;
	for (const Token &k : t)
		kinds += k.kind == Tok::Newline ? "N" : k.kind == Tok::End ? "E" : k.text;
	EXPECT_EQ(kinds, "a(b,c)[d,e]NfNE");
	EXPECT_EQ(t[4].text, "c");
	EXPECT_EQ(t[4].line, 2);
	EXPECT_EQ(t[9].text, "e");
	EXPECT_EQ(t[9].line, 3);
	EXPECT_EQ(t[12].text, "f");
	EXPECT_EQ(t[12].line, 4);
}

TEST(TEST_cgarchi_shape_grammar_language, the_longest_operator_wins_and_a_dot_is_decimal_before_a_digit_only)
{
	std::vector<std::string> words;
	for (const Token &k : TokenizeGrammar ("-->->- x.y 4..12 .5 1e3 2e", "t"))
		if (k.kind != Tok::Newline && k.kind != Tok::End)
			words.push_back (k.text);
	EXPECT_EQ(words, (std::vector<std::string> {"-->", "->", "-", "x.y", "4", "..", "12", ".5", "1e3", "2", "e"}));
}

TEST(TEST_cgarchi_shape_grammar_language, a_lexical_fault_names_its_line_and_column)
{
	EXPECT_EQ(Refusal (kHead + "param n int 1..5 = 3 $\n", true), "lexique||3|22");
	EXPECT_EQ(Refusal (kHead + "source S \"non fermee\nsource T \"t\"\n", true), "lexique||3|10");
}

// ---------------------------------------------------------------------------
// Exemples de reference (specification, paragraphe 10)
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_shape_grammar_language, the_admitted_reference_examples_load)
{
	for (const std::string *text : {&kE1, &kE2, &kE3, &kE4, &kE4b, &kE7b, &kE8, &kE10, &kE11, &kE13})
		EXPECT_EQ(Refusal (*text), "accepte") << *text;
}

TEST(TEST_cgarchi_shape_grammar_language, the_refused_reference_examples_are_refused_as_written)
{
	EXPECT_EQ(Refusal (kE5), "nom-duplique|k|5");
	EXPECT_EQ(Refusal (kE6), "recursion|A|5");
	EXPECT_EQ(Refusal (kE7), "nom-inconnu|C|4");
	EXPECT_EQ(Refusal (Replace (kE1, "} @ (2 * k, 0, 0)\n", "} @ (2 * k, 0, 0) -> b\n")), "ancre-dupliquee|b|8");
}

// E1 : parametre, regle a parametre formel, terminal a argument nomme et placement.
TEST(TEST_cgarchi_shape_grammar_language, e1_is_read_into_its_tree)
{
	const auto g = Load (kE1);
	EXPECT_EQ(g->id, "essai/v2");
	ASSERT_EQ(g->uses.size (), 1u);
	EXPECT_EQ(g->uses[0].name, "boites");
	ASSERT_EQ(g->parameters.size (), 1u);
	const ParameterDeclaration &n = g->parameters[0];
	EXPECT_EQ(n.domain.name, "n");
	EXPECT_EQ(n.domain.kind, ParameterDomain::Kind::Int);
	EXPECT_EQ(n.domain.min, 1.0);
	EXPECT_EQ(n.domain.max, 5.0);
	EXPECT_EQ(n.defaultText, "3");
	EXPECT_EQ(n.description, "nombre de boites");
	ASSERT_EQ(g->axioms.size (), 1u);
	EXPECT_EQ(g->axioms[0].name, "A");
	ASSERT_EQ(g->rules.size (), 2u);
	const Rule &a = g->rules[0];
	ASSERT_EQ(a.body.size (), 1u);
	EXPECT_EQ(a.body[0].kind, Step::Kind::For);
	EXPECT_EQ(a.body[0].variable.name, "k");
	ASSERT_EQ(a.body[0].body.size (), 1u);
	EXPECT_EQ(a.body[0].body[0].name.name, "B");
	const Rule &b = g->rules[1];
	ASSERT_EQ(b.formals.size (), 1u);
	EXPECT_EQ(b.formals[0].name.name, "k");
	EXPECT_EQ(b.formals[0].genre, Genre::Num);
	ASSERT_EQ(b.body.size (), 1u);
	const Step &box = b.body[0];
	EXPECT_EQ(box.kind, Step::Kind::Terminal);
	EXPECT_EQ(box.name.name, "boites.boite");
	ASSERT_EQ(box.namedArguments.size (), 1u);
	EXPECT_EQ(box.namedArguments[0].key.name, "cote");
	EXPECT_EQ(box.namedArguments[0].unit.name, "m");
	EXPECT_EQ(box.namedArguments[0].key.at.line, 7);
	EXPECT_EQ(box.placement.kind, Placement::Kind::Translation);
	EXPECT_EQ(box.placement.at.line, 8);
}

// E13 : le corps d'une boucle est UN appel ; C suit la boucle.
TEST(TEST_cgarchi_shape_grammar_language, a_loop_body_is_one_call_or_one_block)
{
	const auto g = Load (kE13);
	const std::vector<Step> &body = g->rules[0].body;
	ASSERT_EQ(body.size (), 2u);
	EXPECT_EQ(body[0].kind, Step::Kind::For);
	ASSERT_EQ(body[0].body.size (), 1u);
	EXPECT_EQ(body[0].body[0].name.name, "B");
	EXPECT_EQ(body[1].kind, Step::Kind::Symbol);
	EXPECT_EQ(body[1].name.name, "C");
}

// E4 et E11 : liaison d'ancre, lecture d'un champ, suite de reperes et placement par repere.
TEST(TEST_cgarchi_shape_grammar_language, anchors_and_sequences_are_read)
{
	const auto e4 = Load (kE4);
	const std::vector<Step> &steps = e4->rules[0].body;
	ASSERT_EQ(steps.size (), 2u);
	EXPECT_EQ(steps[0].anchor.name, "socle");
	EXPECT_EQ(steps[0].bindAt.line, 7);
	EXPECT_EQ(steps[1].placement.translation[2]->text, "socle.dessus");

	const auto e11 = Load (kE11);
	const Step &each = e11->rules[0].body[0];
	EXPECT_EQ(each.kind, Step::Kind::Each);
	EXPECT_EQ(each.name.name, "boites.rangee");
	EXPECT_EQ(each.arguments.size (), 2u);
	ASSERT_EQ(each.body.size (), 1u);
	EXPECT_EQ(each.body[0].placement.kind, Placement::Kind::Frame);
	EXPECT_EQ(each.body[0].placement.frame.name, "p");
}

// Fonctions let, arguments en serie et en polygone, sources, gardes a ancre.
TEST(TEST_cgarchi_shape_grammar_language, let_functions_series_polygons_and_sources_load)
{
	const std::string text = kHead +
		"uses essais\n"
		"source C \"canon\"\n"
		"param module real 0.1..3 m = 0.5\n"
		"param cote enum { avant, arriere } = avant\n"
		"let M = module\n"
		"let axe(i, n) = (i - 0.5 * (n - 1)) * M\n"
		"axiom A\n"
		"A --> {\n"
		"    essais.piece {\n"
		"        cote = axe(2, 6) m convention @C\n"
		"        divisions = serie [0.1 * M, each j in 0 .. 2 : j * M] kinds [\"a\", \"b\"] m\n"
		"        section = polygone u [0, M,\n"
		"                              M] h [0, 0, M] m\n"
		"        compte = 3 1\n"
		"        absent = manquant m\n"
		"    } -> socle\n"
		"    Cote(\"avant\", 6)\n"
		"}\n"
		"Cote(s: str, n: num) : s == cote and socle.dessus > 0 --> for k in 0 .. n - 2 : boites.boite {\n"
		"    cote = axe(k, n) m\n"
		"} @ (axe(k, n), 0, socle.dessus)\n";
	ASSERT_EQ(Refusal (text), "accepte");
	const auto g = Load (text);
	ASSERT_EQ(g->head.size (), 2u);
	EXPECT_EQ(g->head[1].parameters.size (), 2u);
	const std::vector<NamedArgument> &args = g->rules[0].body[0].namedArguments;
	ASSERT_EQ(args.size (), 5u);
	EXPECT_TRUE(args[0].convention);
	ASSERT_EQ(args[0].sources.size (), 1u);
	EXPECT_EQ(args[1].form, NamedArgument::Form::Series);
	EXPECT_EQ(args[1].kinds.size (), 2u);
	EXPECT_EQ(args[2].form, NamedArgument::Form::Polygon);
	EXPECT_EQ(args[2].values.size (), 3u);
	EXPECT_EQ(args[3].unit.name, "1");
	EXPECT_EQ(args[4].form, NamedArgument::Form::Missing);
	EXPECT_EQ(g->parameters[0].unit, "m");
}

// ---------------------------------------------------------------------------
// Grammaires fautives : categorie, sujet, ligne (specification, paragraphe 9)
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_shape_grammar_language, a_parameter_without_domain_is_a_syntax_fault)
{
	EXPECT_EQ(Refusal (kHead + "param n = 3\n" + kAxiomBox, true), "syntaxe||3|9");
}

TEST(TEST_cgarchi_shape_grammar_language, a_chained_comparison_is_a_syntax_fault)
{
	EXPECT_EQ(Refusal (kHead + "param n int 1..5 = 3\nrequire 1 < n < 4 : n\n" + kAxiomBox, true), "syntaxe||4|15");
}

TEST(TEST_cgarchi_shape_grammar_language, a_missing_grammar_line_is_a_header_fault)
{
	EXPECT_EQ(Refusal ("\nuses boites\n" + kAxiomBox, true), "en-tete||2|1");
}

TEST(TEST_cgarchi_shape_grammar_language, a_missing_uses_is_a_header_fault)
{
	EXPECT_EQ(Refusal ("grammar essai/v2\n" + kAxiomBox), "en-tete||2");
}

TEST(TEST_cgarchi_shape_grammar_language, an_identifier_of_another_language_version_is_a_header_fault)
{
	EXPECT_EQ(Refusal ("grammar essai/v1\nuses boites\n" + kAxiomBox), "en-tete||1");
	EXPECT_EQ(Refusal ("grammar v2\nuses boites\n" + kAxiomBox), "en-tete||1");
}

TEST(TEST_cgarchi_shape_grammar_language, a_repeated_grammar_line_is_a_header_fault)
{
	EXPECT_EQ(Refusal (kHead + "grammar essai/v2\n" + kAxiomBox), "en-tete||3");
}

TEST(TEST_cgarchi_shape_grammar_language, a_uses_after_the_header_is_a_syntax_fault)
{
	EXPECT_EQ(Refusal (kHead + "param n int 1..5 = 3\nuses autre\n" + kAxiomBox), "syntaxe||4");
}

TEST(TEST_cgarchi_shape_grammar_language, a_let_reading_a_name_written_after_it_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "let a = b\nlet b = 1\n" + kAxiomBox), "nom-inconnu|b|3");
}

TEST(TEST_cgarchi_shape_grammar_language, a_terminal_of_an_undeclared_library_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> autre.boite {\n    cote = 1 m\n}\n"), "nom-inconnu|autre.boite|4");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> each p in autre.rangee(2, 1) : B\nB --> boites.boite {\n    cote = 1 m\n}\n"),
	          "nom-inconnu|autre.rangee|4");
}

TEST(TEST_cgarchi_shape_grammar_language, an_anchor_without_binding_site_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite {\n    cote = 1 m\n} @ (0, 0, socle.dessus)\n"),
	          "nom-inconnu|socle|6");
}

TEST(TEST_cgarchi_shape_grammar_language, an_undeclared_source_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite {\n    cote = 1 m @Z\n}\n"), "nom-inconnu|Z|5");
}

TEST(TEST_cgarchi_shape_grammar_language, a_require_must_cite_a_parameter_declared_before_it)
{
	EXPECT_EQ(Refusal (kHead + "param n int 1..5 = 3\nlet d = 2 * n\nrequire d > 2 : d\n" + kAxiomBox), "nom-inconnu|d|5");
}

TEST(TEST_cgarchi_shape_grammar_language, a_let_declared_twice_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "let a = 1\nlet a = 2\n" + kAxiomBox), "nom-duplique|a|4");
}

TEST(TEST_cgarchi_shape_grammar_language, a_library_declared_twice_is_refused)
{
	EXPECT_EQ(Refusal ("grammar essai/v2\nuses boites\nuses boites\n" + kAxiomBox), "nom-duplique|boites|3");
}

TEST(TEST_cgarchi_shape_grammar_language, a_repeated_named_argument_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite {\n    cote = 1 m\n    cote = 2 m\n}\n"), "nom-duplique|cote|6");
}

TEST(TEST_cgarchi_shape_grammar_language, an_anchor_named_after_a_library_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite {\n    cote = 1 m\n} -> boites\n"), "nom-duplique|boites|6");
}

TEST(TEST_cgarchi_shape_grammar_language, operands_of_different_genres_are_refused)
{
	EXPECT_EQ(Refusal (kHead + "param f enum { a, b } = a\nlet x = f + 1\n" + kAxiomBox), "type||4");
}

TEST(TEST_cgarchi_shape_grammar_language, a_function_called_with_another_arity_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "let x = min(1)\n" + kAxiomBox), "type|min|3");
	EXPECT_EQ(Refusal (kHead + "let f(i) = 2 * i\nlet x = f(1, 2)\n" + kAxiomBox), "type|f|4");
}

TEST(TEST_cgarchi_shape_grammar_language, a_symbol_called_with_arguments_of_another_genre_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> B(\"x\")\nB(k: num) --> boites.boite {\n    cote = k m\n}\n"), "type|B|4");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> B\nB(k: num) --> boites.boite {\n    cote = k m\n}\n"), "type|B|4");
}

TEST(TEST_cgarchi_shape_grammar_language, a_placement_by_a_name_that_is_not_a_frame_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "param n int 1..5 = 3\naxiom A\nA --> boites.boite {\n    cote = 1 m\n} @ n\n"), "type|n|7");
}

TEST(TEST_cgarchi_shape_grammar_language, a_terminal_read_as_a_value_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite {\n    cote = boites.boite m\n}\n"), "type|boites.boite|5");
}

TEST(TEST_cgarchi_shape_grammar_language, a_count_unit_on_a_list_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "uses essais\naxiom A\nA --> essais.piece {\n    cote = 1 m\n    compte = serie [1, 2] kinds [\"a\", \"b\"] 1\n}\n"),
	          "type|compte|7");
}

TEST(TEST_cgarchi_shape_grammar_language, a_default_outside_its_domain_is_a_declaration_fault)
{
	EXPECT_EQ(Refusal (kHead + "param n int 1..5 = 9\n" + kAxiomBox), "declaration|n|3");
	EXPECT_EQ(Refusal (kHead + "param f enum { a, b } = c\n" + kAxiomBox), "declaration|f|3");
}

TEST(TEST_cgarchi_shape_grammar_language, inverted_bounds_are_a_declaration_fault)
{
	EXPECT_EQ(Refusal (kHead + "param n int 5..1 = 3\n" + kAxiomBox, true), "declaration|n|3|1");
}

TEST(TEST_cgarchi_shape_grammar_language, an_empty_enumeration_is_a_declaration_fault)
{
	EXPECT_EQ(Refusal (kHead + "param f enum { } = a\n" + kAxiomBox, true), "declaration|f|3|1");
}

TEST(TEST_cgarchi_shape_grammar_language, a_unit_on_a_parameter_other_than_a_real_in_metres_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "param n int 1..5 m = 3\n" + kAxiomBox), "declaration|n|3");
	EXPECT_EQ(Refusal (kHead + "param x real 0..1 deg = 0.5\n" + kAxiomBox), "declaration|x|3");
}

TEST(TEST_cgarchi_shape_grammar_language, an_axiom_with_formal_parameters_or_without_rule_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom B\nB(k: num) --> boites.boite {\n    cote = k m\n}\n"), "declaration|B|3");
	EXPECT_EQ(Refusal (kHead + "axiom Z\nA --> boites.boite {\n    cote = 1 m\n}\n"), "declaration|Z|3");
	EXPECT_EQ(Refusal (kHead + "A --> boites.boite {\n    cote = 1 m\n}\n"), "declaration||0");
}

TEST(TEST_cgarchi_shape_grammar_language, alternatives_with_different_formal_parameters_are_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> B(1)\nB(k: num) --> boites.boite {\n    cote = k m\n}\n"
	                           "B(s: str) --> boites.boite {\n    cote = 1 m\n}\n"),
	          "declaration|B|8");
}

TEST(TEST_cgarchi_shape_grammar_language, a_cycle_out_of_reach_of_the_axiom_is_refused)
{
	EXPECT_EQ(Refusal (kHead + kAxiomBox + "X --> Y\nY --> X\n"), "recursion|X|8");
}

TEST(TEST_cgarchi_shape_grammar_language, an_anchor_bound_in_a_rule_expanded_several_times_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> B B\nB --> boites.boite {\n    cote = 1 m\n} -> a\n"), "ancre-dupliquee|a|7");
}

TEST(TEST_cgarchi_shape_grammar_language, an_anchor_bound_inside_a_loop_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> for k in 0 .. 1 : boites.boite {\n    cote = 1 m\n} -> b\n"), "ancre-dupliquee|b|6");
}

TEST(TEST_cgarchi_shape_grammar_language, a_declaration_given_twice_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "source S \"a\"\nsource S \"b\"\n" + kAxiomBox), "nom-duplique|S|4");
	EXPECT_EQ(Refusal (kHead + "param n int 1..5 = 3\nparam n int 1..5 = 3\n" + kAxiomBox), "nom-duplique|n|4");
	EXPECT_EQ(Refusal (kHead + "param n int 1..5 = 3\nlet n = 2\n" + kAxiomBox), "nom-duplique|n|4");
	EXPECT_EQ(Refusal (kHead + "axiom A\n" + kAxiomBox), "nom-duplique|A|4");
}

TEST(TEST_cgarchi_shape_grammar_language, a_repeated_enumeration_value_is_a_declaration_fault)
{
	EXPECT_EQ(Refusal (kHead + "param f enum { a, a } = a\n" + kAxiomBox, true), "declaration|f|3|1");
}

TEST(TEST_cgarchi_shape_grammar_language, unknown_names_are_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite {\n    cote = x m\n}\n"), "nom-inconnu|x|5");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite {\n    cote = g(1) m\n}\n"), "nom-inconnu|g|5");
	EXPECT_EQ(Refusal (kHead + "let x = f(1)\nlet f(i) = i\n" + kAxiomBox), "nom-inconnu|f|3");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite {\n    cote = 1 m\n} @ q\n"), "nom-inconnu|q|6");
}

// Une ancre n'est liee qu'a la derivation : un let ou un require ne la voit pas.
TEST(TEST_cgarchi_shape_grammar_language, a_let_reading_an_anchor_field_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "let x = socle.dessus\naxiom A\nA --> boites.boite {\n    cote = 1 m\n} -> socle\n"),
	          "nom-inconnu|socle.dessus|3");
}

TEST(TEST_cgarchi_shape_grammar_language, every_kind_of_local_name_is_refused_when_it_masks_a_name)
{
	EXPECT_EQ(Refusal (kHead + "param k int 0..3 = 1\naxiom A\nA --> B(1)\nB(k: num) --> boites.boite {\n    cote = k m\n}\n"),
	          "nom-duplique|k|6");
	EXPECT_EQ(Refusal (kHead + "param j int 0..3 = 1\naxiom A\nA --> boites.boite {\n"
	                           "    cote = serie [each j in 0 .. 1 : j] kinds [\"a\", \"b\"] m\n}\n"),
	          "nom-duplique|j|6");
	EXPECT_EQ(Refusal (kHead + "param n int 1..5 = 3\nlet f(n) = 2 * n\n" + kAxiomBox), "nom-duplique|n|4");
	EXPECT_EQ(Refusal (kHead + "param p int 0..3 = 1\naxiom A\nA --> each p in boites.rangee(2, 1) : B\n"
	                           "B --> boites.boite {\n    cote = 1 m\n}\n"),
	          "nom-duplique|p|5");
}

TEST(TEST_cgarchi_shape_grammar_language, conditions_must_be_numbers)
{
	EXPECT_EQ(Refusal (kHead + "param f enum { a, b } = a\nrequire f : f\n" + kAxiomBox), "type||4");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA : \"a\" --> boites.boite {\n    cote = 1 m\n}\n"), "type||4");
	EXPECT_EQ(Refusal (kHead + "let x = if \"a\" then 1 else 2\n" + kAxiomBox), "type||3");
}

TEST(TEST_cgarchi_shape_grammar_language, functions_take_and_return_numbers_and_are_only_called)
{
	EXPECT_EQ(Refusal (kHead + "let f(i) = \"a\"\n" + kAxiomBox), "type|f|3");
	EXPECT_EQ(Refusal (kHead + "let x = min\n" + kAxiomBox), "type|min|3");
	EXPECT_EQ(Refusal (kHead + "let f(i) = i\nlet x = f\n" + kAxiomBox), "type|f|4");
	EXPECT_EQ(Refusal (kHead + "param n int 1..5 = 3\nlet x = n(1)\n" + kAxiomBox), "type|n|4");
	EXPECT_EQ(Refusal (kHead + "let x = sqrt(\"a\")\n" + kAxiomBox), "type|sqrt|3");
}

TEST(TEST_cgarchi_shape_grammar_language, unary_operators_and_branches_check_their_genres)
{
	EXPECT_EQ(Refusal (kHead + "let x = -\"a\"\n" + kAxiomBox), "type||3");
	EXPECT_EQ(Refusal (kHead + "let x = not \"a\"\n" + kAxiomBox), "type||3");
	EXPECT_EQ(Refusal (kHead + "let x = if 1 == 1 then \"a\" else 2\n" + kAxiomBox), "type||3");
}

TEST(TEST_cgarchi_shape_grammar_language, arguments_placements_and_bounds_are_numbers)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite {\n    cote = \"a\" m\n}\n"), "type|cote|5");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite {\n    cote = serie [\"a\"] kinds [\"a\"] m\n}\n"), "type|cote|5");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite {\n    cote = serie [each j in 0 .. \"a\" : j] kinds [\"a\"] m\n}\n"),
	          "type|j|5");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite {\n    cote = 1 m\n} @ (\"a\", 0, 0)\n"), "type||6");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> for k in 0 .. \"a\" : B\nB --> boites.boite {\n    cote = 1 m\n}\n"), "type|k|4");
}

TEST(TEST_cgarchi_shape_grammar_language, a_missing_value_has_neither_convention_nor_source)
{
	EXPECT_EQ(Refusal (kHead + "source C \"c\"\naxiom A\nA --> boites.boite {\n    cote = manquant m convention\n}\n"), "type|cote|6");
	EXPECT_EQ(Refusal (kHead + "source C \"c\"\naxiom A\nA --> boites.boite {\n    cote = manquant m @C\n}\n"), "type|cote|6");
}

// EBNF : un appel dans une expression a au moins un argument.
TEST(TEST_cgarchi_shape_grammar_language, a_call_without_argument_is_a_syntax_fault)
{
	EXPECT_EQ(Refusal (kHead + "let f(i) = i\nlet x = f()\n" + kAxiomBox, true), "syntaxe||4|11");
}

// ---------------------------------------------------------------------------
// Limites du chargement (specification, paragraphes 7 et 9) : 64 niveaux pour
// une expression, des blocs imbriques, une chaine d'appels de symboles, la
// profondeur d'evaluation. Les attentes sont ecrites en chiffres, non en
// kMaxDepth : une autre valeur de la borne les rend rouges.
// ---------------------------------------------------------------------------

namespace
{

// Grammaire dont la ligne 3 est "let x = <expr>" (premier jeton de l'expression
// en colonne 9).
std::string WithLet (const std::string &expr) { return kHead + "let x = " + expr + "\n" + kAxiomBox; }

// `blocks` blocs d'etapes imbriques : celui de la regle A (l. 4), puis un bloc de
// boucle par ligne ; le bloc le plus interne place une boite de cote `side`.
std::string NestedBlocks (int blocks, const std::string &side = "1")
{
	std::string text = kHead + "axiom A\nA --> {\n";
	for (int k = 1; k < blocks; ++k)
		text += "for v" + std::to_string (k) + " in 0 .. 1 : {\n";
	text += "boites.boite {\n    cote = " + side + " m\n}\n";
	return text + Repeat ("}\n", blocks);
}

// Regles <p>1 --> <p>2 ... <p>n --> boites.boite, une par ligne, dans cet ordre.
std::string ChainRules (const std::string &prefix, int symbols)
{
	std::string text;
	for (int k = 1; k < symbols; ++k)
		text += prefix + std::to_string (k) + " --> " + prefix + std::to_string (k + 1) + "\n";
	return text + prefix + std::to_string (symbols) + " --> boites.boite {\n    cote = 1 m\n}\n";
}

} // namespace

TEST(TEST_cgarchi_shape_grammar_language, nested_parentheses_are_bounded_at_load)
{
	EXPECT_EQ(Refusal (WithLet (Parenthesized ("1", 64))), "accepte");
	EXPECT_EQ(Refusal (WithLet (Parenthesized ("1", 65)), true), "limite||3|73");   // la 65e '('
	EXPECT_EQ(What (WithLet (Parenthesized ("1", 65))),
	          "essai.grammar, l. 3 : expression trop profonde : plus de 64 niveaux imbriques");
}

TEST(TEST_cgarchi_shape_grammar_language, nested_unary_operators_are_bounded_at_load)
{
	EXPECT_EQ(Refusal (WithLet (Repeat ("-", 64) + "1")), "accepte");
	EXPECT_EQ(Refusal (WithLet (Repeat ("-", 65) + "1"), true), "limite||3|73");
	EXPECT_EQ(Refusal (WithLet (Repeat ("not ", 64) + "1")), "accepte");
	EXPECT_EQ(Refusal (WithLet (Repeat ("not ", 65) + "1"), true), "limite||3|265");
}

// Les operateurs binaires gauches se construisent sans recursion : c'est la
// profondeur du noeud qui est bornee, a l'operateur qui la depasse.
TEST(TEST_cgarchi_shape_grammar_language, a_chain_of_binary_operators_is_bounded_at_load)
{
	EXPECT_EQ(Refusal (WithLet ("1" + Repeat ("+1", 64))), "accepte");
	EXPECT_EQ(Refusal (WithLet ("1" + Repeat ("+1", 65)), true), "limite||3|138");   // le 65e '+'
	EXPECT_EQ(Refusal (WithLet ("1" + Repeat (" and 1", 65)), true), "limite||3|395");
}

TEST(TEST_cgarchi_shape_grammar_language, nested_conditionals_calls_and_list_elements_are_bounded_at_load)
{
	EXPECT_EQ(Refusal (WithLet (Repeat ("if ", 64) + "1" + Repeat (" then 1 else 1", 64))), "accepte");
	EXPECT_EQ(Refusal (WithLet (Repeat ("if ", 65) + "1" + Repeat (" then 1 else 1", 65)), true), "limite||3|201");
	const std::string f = kHead + "let f(i) = i\nlet x = ";
	EXPECT_EQ(Refusal (f + Repeat ("f(", 64) + "1" + Repeat (")", 64) + "\n" + kAxiomBox), "accepte");
	EXPECT_EQ(Refusal (f + Repeat ("f(", 65) + "1" + Repeat (")", 65) + "\n" + kAxiomBox, true), "limite||4|137");
	// Un element each compte un niveau au-dessus de son corps.
	const auto serie = [] (int levels) {
		return kHead + "axiom A\nA --> boites.boite {\n    cote = serie [each i in 0 .. 1 : " + Parenthesized ("i", levels) +
		       "] kinds [\"a\"] m\n}\n";
	};
	EXPECT_EQ(Refusal (serie (63)), "accepte");
	EXPECT_EQ(Refusal (serie (64), true), "limite||5|19");
}

// Scenarios de la revue du lot T1 : sans borne, la pile debordait (0xC00000FD).
TEST(TEST_cgarchi_shape_grammar_language, deep_expressions_are_refused_without_exhausting_the_stack)
{
	EXPECT_EQ(Refusal (WithLet (Parenthesized ("1", 500))), "limite||3");
	EXPECT_EQ(Refusal (WithLet ("1" + Repeat ("+1", 2999))), "limite||3");
	EXPECT_EQ(Refusal (WithLet (Repeat ("-", 5000) + "1")), "limite||3");
}

TEST(TEST_cgarchi_shape_grammar_language, nested_blocks_are_bounded_at_load)
{
	EXPECT_EQ(Refusal (NestedBlocks (64)), "accepte");
	const int column = static_cast<int> (std::string ("for v64 in 0 .. 1 : {").size ());
	EXPECT_EQ(Refusal (NestedBlocks (65), true), "limite||68|" + std::to_string (column));   // le 65e '{'
}

TEST(TEST_cgarchi_shape_grammar_language, a_chain_of_symbol_calls_is_bounded_at_load)
{
	EXPECT_EQ(Refusal (kHead + "axiom S1\n" + ChainRules ("S", 64)), "accepte");
	// S64 --> S65 est a la l. 67 ; S65 en colonne 9.
	EXPECT_EQ(Refusal (kHead + "axiom S1\n" + ChainRules ("S", 65), true), "limite|S65|67|9");
	// A --> C1 ... C63 compte 64 symboles ; A --> D --> C1 ... C63 en compte 65,
	// trouves par le second chemin, quand C1 est deja parcouru.
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> C1\n" + ChainRules ("C", 63)), "accepte");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> C1 D\nD --> C1\n" + ChainRules ("C", 63), true), "limite|C1|5|7");
}

// Le parcours du graphe d'appel s'arrete au 65e symbole : une longue chaine est
// refusee sans empiler un cadre par symbole.
TEST(TEST_cgarchi_shape_grammar_language, a_long_chain_of_symbol_calls_is_refused_without_exhausting_the_stack)
{
	EXPECT_EQ(Refusal (kHead + "axiom S1\n" + ChainRules ("S", 20000)), "limite|S65|67");
}

// Le pire cas admis : 64 blocs imbriques, et au plus profond une expression de
// 64 niveaux ; il se charge et se detruit.
TEST(TEST_cgarchi_shape_grammar_language, the_deepest_admitted_grammar_loads)
{
	EXPECT_EQ(Refusal (NestedBlocks (64, Parenthesized (Repeat ("-", 32) + "1", 32))), "accepte");
	EXPECT_EQ(Refusal (NestedBlocks (64, Parenthesized ("1", 64))), "accepte");
}

// ---------------------------------------------------------------------------
// Correctifs de la revue du lot T1
// ---------------------------------------------------------------------------

// Specification, paragraphe 2 : min max floor round sqrt sont reserves, y compris
// comme variable d'un element each de liste (comme pour 'for').
TEST(TEST_cgarchi_shape_grammar_language, a_reserved_function_name_is_not_a_list_variable)
{
	const std::string each = kHead + "axiom A\nA --> boites.boite {\n    cote = serie [each min in 0 .. 2 : min] kinds [\"a\"] m\n}\n";
	EXPECT_EQ(Refusal (each, true), "syntaxe||5|19");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> for min in 0 .. 2 : B\nB --> boites.boite {\n    cote = 1 m\n}\n"), "syntaxe||4");
}

// Specification, paragraphe 9 : position du premier jeton de la construction
// fautive ; celle d'une expression entre parentheses est sa '('.
TEST(TEST_cgarchi_shape_grammar_language, a_parenthesized_operand_is_located_at_its_opening_parenthesis)
{
	EXPECT_EQ(Refusal (WithLet ("(\"a\") + 1"), true), "type||3|9");
	// L'operande fautif ouvre l. 3 et se poursuit l. 4 : la faute est a sa '('.
	EXPECT_EQ(Refusal (WithLet ("2 * (\n1 + \"a\")"), true), "type||3|13");
}

// La fin de ligne est ignoree dans ( ) et [ ] : la faute qui en resulte, lue plus
// loin, cite la ligne de l'ouverture.
TEST(TEST_cgarchi_shape_grammar_language, an_unclosed_parenthesis_or_bracket_cites_its_opening_line)
{
	EXPECT_EQ(What (kHead + "axiom A\nA --> B(1\n"), "essai.grammar, l. 5 : ')' attendu en fin de texte ('(' ouverte l. 4)");
	EXPECT_EQ(What (kHead + "axiom A\nA --> boites.boite {\n    cote = serie [1, 2\n}\n"),
	          "essai.grammar, l. 6 : ']' attendu pres de '}' ('[' ouvert l. 5)");
	EXPECT_EQ(What (kHead + "let x = (1\n" + kAxiomBox), "essai.grammar, l. 4 : ')' attendu pres de 'axiom' ('(' ouverte l. 3)");
	// Sur la ligne de l'ouverture, rien n'est ajoute.
	EXPECT_EQ(What (kHead + "let x = (1 2)\n" + kAxiomBox), "essai.grammar, l. 3 : ')' attendu pres de '2'");
}

TEST(TEST_cgarchi_shape_grammar_language, a_byte_order_mark_is_ignored_at_the_start_of_the_text_only)
{
	const std::string bom = "\xEF\xBB\xBF";
	EXPECT_EQ(Refusal (bom + kE1), "accepte");
	const std::vector<Token> t = TokenizeGrammar (bom + "grammar essai/v2\n", "t");
	ASSERT_FALSE(t.empty ());
	EXPECT_EQ(t[0].line, 1);
	EXPECT_EQ(t[0].column, 1);
	EXPECT_EQ(Refusal (kHead + bom + kAxiomBox, true), "lexique||3|1");
	EXPECT_EQ(Refusal ("\n" + bom + kE1, true), "lexique||2|1");
}

TEST(TEST_cgarchi_shape_grammar_language, a_number_that_is_not_finite_is_a_lexical_fault)
{
	EXPECT_EQ(Refusal (WithLet ("1e999"), true), "lexique||3|9");
	EXPECT_EQ(Refusal (kHead + "param r real 0..1e400 = 1\n" + kAxiomBox, true), "lexique||3|17");
	EXPECT_EQ(Refusal (WithLet ("1e-999")), "accepte");   // sous-depassement : 0, fini
}

// ---------------------------------------------------------------------------
// Declarations des bibliotheques, lues par le chargeur (decision U-7)
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_shape_grammar_language, a_library_absent_from_the_registry_is_a_header_fault)
{
	EXPECT_EQ(Refusal ("grammar essai/v2\nuses inconnue\n" + kAxiomBox, true), "en-tete||2|6");
	EXPECT_EQ(What ("grammar essai/v2\nuses boites\nuses inconnue\n" + kAxiomBox),
	          "essai.grammar, l. 3 : bibliotheque 'inconnue' inconnue : absente du registre");
}

TEST(TEST_cgarchi_shape_grammar_language, a_terminal_absent_from_its_library_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.sphere {\n    cote = 1 m\n}\n", true), "nom-inconnu|boites.sphere|4|7");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> each p in boites.colonne(1) : B\nB --> boites.boite {\n    cote = 1 m\n}\n"),
	          "nom-inconnu|boites.colonne|4");
}

TEST(TEST_cgarchi_shape_grammar_language, a_terminal_called_with_another_number_of_positional_arguments_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> each p in boites.rangee(3) : B\nB --> boites.boite {\n    cote = 1 m\n}\n", true),
	          "type|boites.rangee|4|17");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite(1) {\n    cote = 1 m\n}\n"), "type|boites.boite|4");
}

TEST(TEST_cgarchi_shape_grammar_language, a_positional_argument_of_another_genre_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> each p in boites.rangee(\"3\", 2) : B\nB --> boites.boite {\n    cote = 1 m\n}\n", true),
	          "type|boites.rangee|4|31");
	EXPECT_EQ(Refusal (kHead + "uses essais\naxiom A\nA --> essais.marque(1)\n", true), "type|essais.marque|5|21");
	EXPECT_EQ(Refusal (kHead + "uses essais\naxiom A\nA --> each p in boites.rangee(1, 1) : essais.texte(p, 1)\n", true),
	          "type|essais.texte|5|52");
}

TEST(TEST_cgarchi_shape_grammar_language, a_named_argument_unknown_to_the_library_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite {\n    cote = 1 m\n    hauteur = 2 m\n}\n", true), "type|hauteur|6|5");
}

TEST(TEST_cgarchi_shape_grammar_language, a_required_named_argument_left_out_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite {\n}\n", true), "type|cote|4|7");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite\n", true), "type|cote|4|7");
	// Un argument facultatif peut manquer ; une valeur 'manquant' est donnee.
	EXPECT_EQ(Refusal (kHead + "uses essais\naxiom A\nA --> essais.piece {\n    cote = manquant m\n}\n"), "accepte");
}

// Specification, exemple E9.
TEST(TEST_cgarchi_shape_grammar_language, e9_a_named_argument_in_another_unit_is_refused)
{
	EXPECT_EQ(Refusal (Replace (kE2, "    cote = 1 m\n", "    cote = 1 ratio\n"), true), "type|cote|6|14");
	EXPECT_EQ(Refusal (kHead + "uses essais\naxiom A\nA --> essais.piece {\n    cote = 1 m\n    compte = 2 m\n}\n", true),
	          "type|compte|7|16");
}

TEST(TEST_cgarchi_shape_grammar_language, an_anchor_field_absent_from_the_binding_terminal_is_refused)
{
	EXPECT_EQ(Refusal (Replace (kE4, "socle.dessus", "socle.hauteur"), true), "nom-inconnu|socle.hauteur|10|16");
	// Le champ est cherche dans le terminal de chaque site de liaison.
	EXPECT_EQ(Refusal (kHead + "uses essais\nparam f enum { a, b } = a\naxiom A\nA --> B C\n"
	                           "B : f == \"a\" --> boites.boite {\n    cote = 1 m\n} -> s\n"
	                           "B : f == \"b\" --> essais.piece {\n    cote = 1 m\n} -> s\n"
	                           "C --> boites.boite {\n    cote = 1 m\n} @ (0, 0, s.dessus)\n"),
	          "accepte");
	EXPECT_EQ(Refusal (kHead + "uses essais\nparam f enum { a, b } = a\naxiom A\nA --> B C\n"
	                           "B : f == \"a\" --> boites.boite {\n    cote = 1 m\n} -> s\n"
	                           "B : f == \"b\" --> essais.rien -> s\n"
	                           "C --> boites.boite {\n    cote = 1 m\n} @ (0, 0, s.dessus)\n"),
	          "nom-inconnu|s.dessus|13");
}

TEST(TEST_cgarchi_shape_grammar_language, a_terminal_used_against_its_kind_is_refused)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.rangee(2, 1)\n", true), "type|boites.rangee|4|7");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> each p in boites.boite() : B\nB --> boites.boite {\n    cote = 1 m\n}\n", true),
	          "type|boites.boite|4|17");
}

TEST(TEST_cgarchi_shape_grammar_language, the_loader_requires_a_registry)
{
	EXPECT_THROW(LoadGrammar (kE1, "essai.grammar", nullptr), std::invalid_argument);
}

TEST(TEST_cgarchi_shape_grammar_language, an_inconsistent_library_declaration_is_refused_by_the_registry)
{
	using namespace shape_grammar_test;
	const auto refused = [] (LibraryDeclaration l) {
		LibraryRegistry r;
		try
		{
			r.Add (std::move (l));
		}
		catch (const std::invalid_argument &)
		{
			return true;
		}
		return false;
	};
	LibraryDeclaration ok = Boxes (nullptr);
	EXPECT_FALSE(refused (ok));
	LibraryDeclaration l = ok;
	l.name = "for";
	EXPECT_TRUE(refused (l));
	l = ok;
	l.terminals.push_back (l.terminals[0]);
	EXPECT_TRUE(refused (l));
	l = ok;
	l.terminals[0].named[0].unit = "mm";
	EXPECT_TRUE(refused (l));
	l = ok;
	l.terminals[0].named.push_back (l.terminals[0].named[0]);
	EXPECT_TRUE(refused (l));
	l = ok;
	l.terminals[1].anchorFields = {"x"};
	EXPECT_TRUE(refused (l));
	l = ok;
	l.terminals[0].anchorFields.push_back ("dessus");
	EXPECT_TRUE(refused (l));
	LibraryRegistry twice;
	twice.Add (ok);
	EXPECT_THROW(twice.Add (ok), std::invalid_argument);
}

// ---------------------------------------------------------------------------
// Profondeur d'evaluation : l'appel d'une fonction let compte un niveau
// au-dessus de ses arguments et de son corps
// ---------------------------------------------------------------------------

namespace
{

// let f1(i) = i ; let f<k>(i) = f<k-1>(i) : l'appel f<k>(1) a une profondeur
// d'evaluation k. Lignes 3 a 2 + n ; "let x = f<n>(1)" a la ligne 3 + n.
std::string FunctionChain (int n)
{
	std::string text = kHead + "let f1(i) = i\n";
	for (int k = 2; k <= n; ++k)
		text += "let f" + std::to_string (k) + "(i) = f" + std::to_string (k - 1) + "(i)\n";
	return text + "let x = f" + std::to_string (n) + "(1)\n" + kAxiomBox;
}

} // namespace

TEST(TEST_cgarchi_shape_grammar_language, the_evaluation_depth_of_let_functions_is_bounded_at_load)
{
	EXPECT_EQ(Refusal (FunctionChain (64)), "accepte");
	EXPECT_EQ(Refusal (FunctionChain (65), true), "limite|f65|68|9");
	// Une fonction trop profonde qui n'est pas appelee est admise.
	EXPECT_EQ(Refusal (Replace (FunctionChain (65), "let x = f65(1)\n", "let x = f64(1)\n")), "accepte");
	// Un operateur au-dessus d'un appel ajoute un niveau ; la faute est au premier
	// noeud qui depasse, ici l'addition, situee a son operande gauche.
	EXPECT_EQ(Refusal (Replace (FunctionChain (64), "let x = f64(1)\n", "let x = 1 + f63(1)\n"), true), "accepte");
	EXPECT_EQ(Refusal (Replace (FunctionChain (64), "let x = f64(1)\n", "let x = 1 + f64(1)\n"), true), "limite||67|9");
	// Une longue chaine de fonctions se charge sans epuiser la pile.
	EXPECT_EQ(Refusal (FunctionChain (5000)), "limite|f5000|5003");
}

TEST(TEST_cgarchi_shape_grammar_language, the_evaluation_depth_is_checked_in_rules)
{
	const std::string chain = FunctionChain (65);
	const std::string rules = Replace (Replace (chain, "let x = f65(1)\n", ""), "    cote = 1 m\n", "    cote = f65(1) m\n");
	EXPECT_EQ(Refusal (rules, true), "limite|f65|70|12");
}

// ---------------------------------------------------------------------------
// Correctifs de la revue du lot T2
// ---------------------------------------------------------------------------

// H-1. Specification, paragraphe 4 : une regle voit toutes les valeurs globales.
// Une fonction let ecrite apres la regle ou la garde qui l'appelle se charge, et
// la profondeur d'evaluation y reste verifiee.
TEST(TEST_cgarchi_shape_grammar_language, a_let_function_written_after_the_rule_that_calls_it_loads)
{
	EXPECT_EQ(Refusal (kHead + "axiom A\nA --> boites.boite {\n    cote = f(1) m\n}\nlet f(i) = 2 * i\n"), "accepte");
	EXPECT_EQ(Refusal (kHead + "axiom A\nA : f(1) > 0 --> boites.boite {\n    cote = 1 m\n}\nlet f(i) = 2 * i\n"), "accepte");
	EXPECT_EQ(Refusal (kHead + "let g(i) = i + 1\naxiom A\nA --> boites.boite {\n    cote = f(1) m\n}\nlet f(i) = 2 * g(i)\n"),
	          "accepte");
	std::string late = kHead + "axiom A\nA --> boites.boite {\n    cote = f65(1) m\n}\nlet f1(i) = i\n";
	for (int k = 2; k <= 65; ++k)
		late += "let f" + std::to_string (k) + "(i) = f" + std::to_string (k - 1) + "(i)\n";
	EXPECT_EQ(Refusal (late, true), "limite|f65|5|12");
	EXPECT_EQ(Refusal (Replace (late, "cote = f65(1) m", "cote = f64(1) m")), "accepte");
}
