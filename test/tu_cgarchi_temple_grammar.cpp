#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <regex>
#include <string>

#include <nlohmann/json.hpp>

#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_temple_grammar.h>
#include "../src/cgmesh/mesh.h"

using namespace cgarchi::classical;

namespace
{

// Leve TempleGrammarError ; rend son message, ou "" si rien n'est leve.
template <class F>
std::string ErrorOf (F &&f)
{
	try
	{
		f ();
	}
	catch (const TempleGrammarError &e)
	{
		return e.what ();
	}
	return {};
}

const char *kMinimal =
	"grammar doric-temple/v1\n"
	"monument \"essai\"\n"
	"source S \"source d'essai\"\n"
	"param n : int 1..5 = 2 \"un entier\"\n"
	"let double = 2 * n\n"
	"axiom A\n"
	"A --> B\n"
	"B => krepis {\n"
	"    stepCount = double 1 @S\n"
	"    stylobateWidth = manquant m\n"
	"}\n";

std::array<MonumentPartState, kMonumentPartCount> States (const MonumentBuild &b)
{
	std::array<MonumentPartState, kMonumentPartCount> s {};
	for (const MonumentPartReport &r : b.report)
		s[static_cast<int> (r.part)] = r.state;
	return s;
}

} // namespace

TEST(TEST_cgarchi_temple_grammar, the_embedded_grammar_declares_the_five_parameters)
{
	const TempleGrammar &g = DoricTempleGrammar ();
	EXPECT_EQ(g.Id (), kTempleGrammarSchema);
	EXPECT_EQ(g.Monument (), "temple-dorique");
	ASSERT_EQ(g.Parameters ().size (), 5u);
	const TempleGrammarParameters d = g.Defaults ();
	EXPECT_EQ(d.at ("ordre"), "dorique");
	EXPECT_EQ(d.at ("colonnes"), "6");
	EXPECT_EQ(d.at ("module"), "0.5");
	EXPECT_EQ(d.at ("entrecolonnement"), "monotriglyphe");
	EXPECT_EQ(d.at ("cella"), "in_antis");
}

TEST(TEST_cgarchi_temple_grammar, the_default_temple_is_read_strictly_and_built_whole)
{
	const TempleDerivation d = DoricTempleGrammar ().Derive ({});
	const std::vector<std::string> blocks = {"krepis", "peristyle", "controls", "columns", "entablature", "pediment", "cella"};
	EXPECT_EQ(d.blocks, blocks);
	EXPECT_EQ(d.symbols.front (), "Temple");
	EXPECT_EQ(d.symbols.back (), "CellaInAntis");

	const MonumentData data = ParseMonument (d.documentJson);
	EXPECT_EQ(data.monument, "temple-dorique");
	EXPECT_EQ(data.source.sha256, TempleGrammarSha256 (DoricTempleGrammarText ()));
	EXPECT_EQ(data.source.bytes, DoricTempleGrammarText ().size ());

	const MonumentBuild b = BuildMonumentMesh (data);
	const auto s = States (b);
	for (MonumentPart p : {MonumentPart::Krepis, MonumentPart::Peristyle, MonumentPart::Columns, MonumentPart::Entablature,
	                       MonumentPart::Pediment, MonumentPart::Cella, MonumentPart::Porches})
		EXPECT_EQ(s[static_cast<int> (p)], MonumentPartState::Built) << static_cast<int> (p);
	for (MonumentPart p : {MonumentPart::Interior, MonumentPart::Epicranitis, MonumentPart::Roof, MonumentPart::Ceilings})
		EXPECT_EQ(s[static_cast<int> (p)], MonumentPartState::Absent) << static_cast<int> (p);
	EXPECT_GT(b.mesh->GetNFaces (), 0u);
}

// Vitruve : triglyphe 1 M, metope 1,5 M, entraxe 5 M au monotriglyphe ; contraction
// d'angle = nu de la frise - triglyphe / 2 ; axes de l'angle a l'angle.
TEST(TEST_cgarchi_temple_grammar, the_peristyle_follows_the_triglyph_rhythm)
{
	const MonumentData data = DeriveTempleMonument (DoricTempleGrammar (), {{"module", "0.4"}, {"colonnes", "8"}});
	const double M = 0.4;
	EXPECT_EQ(*data.peristyle.frontColumns.value, 8.0);
	EXPECT_EQ(*data.peristyle.flankColumns.value, 17.0);
	EXPECT_NEAR(*data.peristyle.frontSpacing.value, 5.0 * M, 1e-12);
	const double contraction = 0.956 * M - 0.5 * M;
	EXPECT_NEAR(*data.peristyle.frontCornerSpacing.value, 5.0 * M - contraction, 1e-12);
	ASSERT_EQ(data.controls.frontAxesY.size (), 8u);
	ASSERT_EQ(data.controls.flankAxesX.size (), 17u);
	EXPECT_NEAR(data.controls.frontAxesY.front (), -data.controls.frontAxesY.back (), 1e-12);
	EXPECT_NEAR(data.controls.frontAxesY[1] - data.controls.frontAxesY[0], 5.0 * M - contraction, 1e-12);
	EXPECT_NEAR(data.controls.frontAxesY[2] - data.controls.frontAxesY[1], 5.0 * M, 1e-12);
	EXPECT_NEAR(data.controls.flankAxesX[8], 0.0, 1e-12);
}

// Le module est une echelle : memes comptes, dimensions proportionnelles.
TEST(TEST_cgarchi_temple_grammar, the_module_scales_the_temple)
{
	const MonumentBuild a = BuildMonumentMesh (DeriveTempleMonument (DoricTempleGrammar (), {{"module", "0.25"}}));
	const MonumentBuild b = BuildMonumentMesh (DeriveTempleMonument (DoricTempleGrammar (), {{"module", "0.5"}}));
	EXPECT_EQ(a.mesh->GetNFaces (), b.mesh->GetNFaces ());
	EXPECT_EQ(a.parts.size (), b.parts.size ());
	auto extent = [] (const Mesh &m) {
		const std::vector<float> &v = m.GetVertices ();
		float lo = v[2], hi = v[2];
		for (std::size_t i = 2; i < v.size (); i += 3)
		{
			lo = std::min (lo, v[i]);
			hi = std::max (hi, v[i]);
		}
		return double (hi - lo);
	};
	EXPECT_NEAR(extent (*b.mesh) / extent (*a.mesh), 2.0, 1e-5);
}

TEST(TEST_cgarchi_temple_grammar, without_cella_only_the_peristyle_is_built)
{
	const TempleDerivation d = DoricTempleGrammar ().Derive ({{"cella", "aucune"}});
	EXPECT_EQ(std::count (d.blocks.begin (), d.blocks.end (), "cella"), 0);
	const MonumentBuild b = BuildMonumentMesh (ParseMonument (d.documentJson));
	const auto s = States (b);
	EXPECT_EQ(s[static_cast<int> (MonumentPart::Cella)], MonumentPartState::Absent);
	EXPECT_EQ(s[static_cast<int> (MonumentPart::Porches)], MonumentPartState::Absent);
	EXPECT_EQ(s[static_cast<int> (MonumentPart::Pediment)], MonumentPartState::Built);
}

TEST(TEST_cgarchi_temple_grammar, every_column_count_of_the_domain_builds)
{
	for (const char *n : {"4", "6", "8", "10", "12"})
	{
		const MonumentBuild b = BuildMonumentMesh (DeriveTempleMonument (DoricTempleGrammar (), {{"colonnes", n}}));
		EXPECT_EQ(States (b)[static_cast<int> (MonumentPart::Porches)], MonumentPartState::Built) << n;
	}
}

// Chaque valeur cite sa regle ; les statuts sont ceux du lecteur.
TEST(TEST_cgarchi_temple_grammar, every_value_cites_its_rule)
{
	const nlohmann::json doc = nlohmann::json::parse (DoricTempleGrammar ().Derive ({}).documentJson);
	const std::regex place (R"(grammaire, l\. [1-9][0-9]* \([A-Za-z]+\))");
	std::size_t values = 0;
	for (const auto &[block, content] : doc.items ())
	{
		if (!content.is_object () || block == "source" || block == "sources")
			continue;
		for (const auto &[key, v] : content.items ())
		{
			ASSERT_TRUE(v.contains ("readme")) << block << "." << key;
			EXPECT_TRUE(std::regex_match (v["readme"].get<std::string> (), place)) << v["readme"];
			++values;
		}
	}
	EXPECT_GT(values, 100u);
	EXPECT_EQ(doc["peristyle"]["frontSpacing"]["status"], "d\303\251duit");
	EXPECT_EQ(doc["peristyle"]["frontSpacing"]["sources"], nlohmann::json::array ({"V"}));
	EXPECT_EQ(doc["columns"]["height"]["status"], "convention");
	EXPECT_EQ(doc["pediment"]["sima"]["status"], "manquant");
	EXPECT_FALSE(doc["pediment"]["sima"].contains ("value"));
}

TEST(TEST_cgarchi_temple_grammar, parameters_outside_their_domain_are_refused)
{
	const TempleGrammar &g = DoricTempleGrammar ();
	EXPECT_NE(ErrorOf ([&] { g.Derive ({{"hauteur", "3"}}); }).find ("parametre inconnu 'hauteur'"), std::string::npos);
	EXPECT_NE(ErrorOf ([&] { g.Derive ({{"colonnes", "14"}}); }).find ("hors de [4, 12]"), std::string::npos);
	EXPECT_NE(ErrorOf ([&] { g.Derive ({{"colonnes", "6.5"}}); }).find ("entier attendu"), std::string::npos);
	EXPECT_NE(ErrorOf ([&] { g.Derive ({{"module", "abc"}}); }).find ("nombre attendu"), std::string::npos);
	EXPECT_NE(ErrorOf ([&] { g.Derive ({{"ordre", "ionique"}}); }).find ("hors de {dorique}"), std::string::npos);
	// Contraintes `require` : message de la grammaire, ligne de la contrainte.
	EXPECT_NE(ErrorOf ([&] { g.Derive ({{"colonnes", "7"}}); }).find ("nombre pair attendu"), std::string::npos);
	const std::string ditriglyph = ErrorOf ([&] { g.Derive ({{"entrecolonnement", "ditriglyphe"}}); });
	EXPECT_NE(ditriglyph.find ("ditriglyphe : non pris en charge"), std::string::npos) << ditriglyph;
	EXPECT_EQ(ditriglyph.rfind ("grammaire, l. ", 0), 0u);
}

TEST(TEST_cgarchi_temple_grammar, a_minimal_grammar_derives_its_block)
{
	const TempleGrammar g = TempleGrammar::Parse (kMinimal, "essai.txt");
	const nlohmann::json doc = nlohmann::json::parse (g.Derive ({{"n", "3"}}).documentJson);
	EXPECT_EQ(doc["schema"], "monument/v25");
	EXPECT_EQ(doc["source"]["document"], "essai.txt");
	EXPECT_EQ(doc["krepis"]["stepCount"]["value"], 6);
	EXPECT_EQ(doc["krepis"]["stepCount"]["unit"], "1");
	EXPECT_EQ(doc["krepis"]["stepCount"]["readme"], "grammaire, l. 9 (B)");
	EXPECT_EQ(doc["krepis"]["stylobateWidth"]["status"], "manquant");
}

// Guardes : premiere alternative vraie ; aucune vraie, le symbole ne produit rien.
TEST(TEST_cgarchi_temple_grammar, guards_choose_the_first_true_alternative)
{
	const std::string text =
		"grammar doric-temple/v1\nmonument \"g\"\n"
		"param c : enum a b z = a \"choix\"\n"
		"axiom T\n"
		"T --> X\n"
		"X : c == \"a\" => krepis {\n    stepCount = 1 1\n}\n"
		"X : c == \"b\" => krepis {\n    stepCount = 2 1\n}\n";
	const TempleGrammar g = TempleGrammar::Parse (text, "g");
	EXPECT_EQ(nlohmann::json::parse (g.Derive ({{"c", "b"}}).documentJson)["krepis"]["stepCount"]["value"], 2);
	EXPECT_EQ(g.Derive ({{"c", "z"}}).blocks.size (), 0u);
}

TEST(TEST_cgarchi_temple_grammar, each_expands_a_list)
{
	const std::string text =
		"grammar doric-temple/v1\nmonument \"e\"\nparam n : int 1..9 = 3 \"n\"\naxiom T\n"
		"T => controls {\n    frontAxesY = controle [each i in 0 .. n - 1 : 2 * i, 100]\n}\n";
	const nlohmann::json doc = nlohmann::json::parse (TempleGrammar::Parse (text, "e").Derive ({{"n", "4"}}).documentJson);
	EXPECT_EQ(doc["controls"]["frontAxesY"]["values"], nlohmann::json::array ({0.0, 2.0, 4.0, 6.0, 100.0}));
	EXPECT_FALSE(doc["controls"]["frontAxesY"].contains ("unit"));
}

TEST(TEST_cgarchi_temple_grammar, parse_errors_name_their_line)
{
	auto parseError = [] (const std::string &text) { return ErrorOf ([&] { TempleGrammar::Parse (text, "t"); }); };
	const std::string head = "grammar doric-temple/v1\nmonument \"t\"\naxiom A\n";
	EXPECT_EQ(parseError (head + "A --> B\n").rfind ("grammaire, l. 4 : symbole 'B' sans regle", 0), 0u);
	EXPECT_EQ(parseError (head + "A => krepis {\n  stepCount = 1 1\n").rfind ("grammaire, l. 4 : bloc 'krepis' non ferme", 0), 0u);
	EXPECT_EQ(parseError (head + "A => krepis {\n  stepCount = 1 1\n  stepCount = 2 1\n}\n")
	              .rfind ("grammaire, l. 6 : cle 'stepCount' deja donnee", 0), 0u);
	EXPECT_EQ(parseError (head + "A => krepis {\n  stepCount = 1 pieds\n}\n").rfind ("grammaire, l. 5 : unite inconnue", 0), 0u);
	EXPECT_EQ(parseError (head + "A => krepis {\n  stepCount = 1 1 @Z\n}\n").rfind ("grammaire, l. 5 : source 'Z' non declaree", 0), 0u);
	EXPECT_EQ(parseError (head + "bonjour\n").rfind ("grammaire, l. 4 : instruction inconnue 'bonjour'", 0), 0u);
	EXPECT_EQ(parseError (head + "A => krepis {\n  stepCount = (1 + 1 1\n}\n").rfind ("grammaire, l. 5 : ')' attendu", 0), 0u);
	EXPECT_EQ(parseError ("grammar autre/v9\n").rfind ("grammaire, l. 1 : grammaire 'autre/v9' inconnue", 0), 0u);
	EXPECT_EQ(parseError ("grammar doric-temple/v1\nmonument \"t\"\n").rfind ("grammaire, l. 0 : 'axiom' absent", 0), 0u);
	EXPECT_EQ(parseError (head + "param p : int 1..3 = 9 \"p\"\nA --> A\n").rfind ("grammaire, l. 4 : parametre 'p'", 0), 0u);
}

TEST(TEST_cgarchi_temple_grammar, derivation_errors_name_their_line)
{
	const std::string head = "grammar doric-temple/v1\nmonument \"t\"\naxiom A\n";
	auto deriveError = [] (const std::string &text) {
		return ErrorOf ([&] { TempleGrammar::Parse (text, "t").Derive ({}); });
	};
	EXPECT_EQ(deriveError (head + "A --> B\nB --> A\n").rfind ("grammaire, l. 5 : symbole recursif 'A'", 0), 0u);
	EXPECT_EQ(deriveError (head + "A => krepis {\n  stepCount = 1 / 0 1\n}\n").rfind ("grammaire, l. 5 : division par zero", 0), 0u);
	EXPECT_EQ(deriveError (head + "A => krepis {\n  stepCount = inconnu 1\n}\n").rfind ("grammaire, l. 5 : nom inconnu 'inconnu'", 0), 0u);
	EXPECT_EQ(deriveError (head + "A => krepis {\n  stepCount = 1.5 1\n}\n").rfind ("grammaire, l. 5 : compte non entier", 0), 0u);
	EXPECT_EQ(deriveError (head + "A --> B B\nB => krepis {\n  stepCount = 1 1\n}\n").rfind ("grammaire, l. 5 : bloc 'krepis' deja produit", 0), 0u);
}

// FIPS 180-4, exemples "abc" et message vide.
TEST(TEST_cgarchi_temple_grammar, sha256_matches_the_reference_vectors)
{
	EXPECT_EQ(TempleGrammarSha256 ("abc"), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
	EXPECT_EQ(TempleGrammarSha256 (""), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
	EXPECT_EQ(TempleGrammarSha256 ("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"),
	          "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
}
