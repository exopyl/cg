// Noyau des grammaires de formes : instanciation et derivation
// (specification src/cgarchi/docs/temple_grammar_language.md, paragraphes 6 a 10),
// sur les bibliotheques de test (tu_cgarchi_shape_grammar_libraries.h).

#include <gtest/gtest.h>

#include <any>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_expr.h>

#include "tu_cgarchi_shape_grammar_libraries.h"

using namespace cgarchi::shape_grammar;
using shape_grammar_test::BoxTriangles;
using shape_grammar_test::BoxVertices;
using shape_grammar_test::CallLog;
using shape_grammar_test::FrameOfCall;
using shape_grammar_test::NamedNumber;
using shape_grammar_test::TestLibraries;
using shape_grammar_test::TriangleMesh;

// La sorte de forme est une variante a une seule alternative, Volume : une sorte
// nouvelle s'y ajoute sans changer le type des formes.
template <typename T> struct IsVariant : std::false_type {};
template <typename... A> struct IsVariant<std::variant<A...>> : std::true_type {};
static_assert (IsVariant<Shape>::value, "la sorte de forme est une variante");
static_assert (std::variant_size_v<Shape> == 1, "une seule sorte en T2");
static_assert (std::is_same_v<std::variant_alternative_t<0, Shape>, Volume>, "la sorte de T2 est Volume");

namespace
{

std::shared_ptr<const GrammarTree> Load (const std::string &text, CallLog log = nullptr)
{
	return LoadGrammar (text, "essai.grammar", TestLibraries (log));
}

// "categorie|sujet|ligne" de la faute d'instanciation ou de derivation, ou "derive".
std::string Outcome (const std::string &text, const GrammarParameters &given = {}, const DerivationLimits &limits = {},
                     MeshSink *sink = nullptr, CallLog log = nullptr)
{
	MeshSink local;
	try
	{
		Derive (Instantiate (Load (text, log), given), sink ? *sink : local, limits);
	}
	catch (const GrammarError &e)
	{
		return std::string (CategoryId (e.Category ())) + "|" + e.Subject () + "|" + std::to_string (e.Line ());
	}
	return "derive";
}

// Appels consignes d'une derivation sans faute.
std::vector<TerminalCall> Calls (const std::string &text, const GrammarParameters &given = {})
{
	CallLog log = std::make_shared<std::vector<TerminalCall>> ();
	MeshSink sink;
	Derive (Instantiate (Load (text, log), given), sink);
	return *log;
}

std::vector<double> Sides (const std::vector<TerminalCall> &calls)
{
	std::vector<double> out;
	for (const TerminalCall &c : calls)
		out.push_back (NamedNumber (c, "cote"));
	return out;
}

const std::string kHead = "grammar essai/v2\nuses boites\n";
const std::string kTrials = "grammar essai/v2\nuses boites\nuses essais\n";   // lignes 1 a 3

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

std::string Replace (std::string text, const std::string &from, const std::string &to)
{
	const std::size_t at = text.find (from);
	EXPECT_NE(at, std::string::npos) << from;
	if (at != std::string::npos)
		text.replace (at, from.size (), to);
	return text;
}

bool SameTranslation (const Translation &a, double x, double y, double z)
{
	return std::memcmp (&a.x, &x, sizeof x) == 0 && std::memcmp (&a.y, &y, sizeof y) == 0 && std::memcmp (&a.z, &z, sizeof z) == 0;
}

} // namespace

// ---------------------------------------------------------------------------
// Exemples de reference (specification, paragraphe 10)
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_shape_grammar_core, e1_places_each_box_at_its_exact_translation)
{
	const std::vector<TerminalCall> calls = Calls (kE1);
	ASSERT_EQ(calls.size (), 3u);
	for (int k = 0; k < 3; ++k)
	{
		EXPECT_TRUE(SameTranslation (FrameOfCall (calls[k]).t, 2.0 * k, 0.0, 0.0)) << k;
		EXPECT_FALSE(FrameOfCall (calls[k]).identity) << k;
	}
	MeshSink sink;
	Derive (Instantiate (Load (kE1), {}), sink);
	EXPECT_EQ(sink.VertexCount (), 24u);
	EXPECT_EQ(sink.FaceCount (), 36u);
	ASSERT_EQ(sink.Parts ().size (), 3u);
	EXPECT_EQ(sink.Parts ()[2].terminal, "boites.boite");
	EXPECT_EQ(std::any_cast<std::string> (sink.Parts ()[2].tag), "boite");
	EXPECT_EQ(sink.Parts ()[2].firstVertex, 16u);
	EXPECT_EQ(sink.Parts ()[2].firstFace, 24u);
}

TEST(TEST_cgarchi_shape_grammar_core, e2_emits_in_derivation_order)
{
	EXPECT_EQ(Sides (Calls (kE2)), (std::vector<double> {1, 2, 1}));
	for (const TerminalCall &c : Calls (kE2))
		EXPECT_TRUE(FrameOfCall (c).identity);
}

TEST(TEST_cgarchi_shape_grammar_core, e3_takes_the_first_true_alternative_or_nothing)
{
	EXPECT_EQ(Sides (Calls (kE3)), (std::vector<double> {1}));
	EXPECT_EQ(Sides (Calls (kE3, {{"forme", "grand"}})), (std::vector<double> {2}));
	EXPECT_TRUE(Calls (kE3, {{"forme", "aucun"}}).empty ());
}

TEST(TEST_cgarchi_shape_grammar_core, e4_an_anchor_carries_the_rounding_of_its_producer)
{
	const std::vector<TerminalCall> calls = Calls (kE4);
	ASSERT_EQ(calls.size (), 2u);
	EXPECT_TRUE(SameTranslation (FrameOfCall (calls[1]).t, 0.0, 0.0, 0.100000001490116119384765625));
	EXPECT_NE(FrameOfCall (calls[1]).t.z, 0.1);
}

TEST(TEST_cgarchi_shape_grammar_core, e4b_reading_an_anchor_before_its_binding_is_refused_before_any_piece)
{
	MeshSink sink;
	EXPECT_EQ(Outcome (kE4b, {}, {}, &sink), "ancre-absente|socle|7");
	EXPECT_EQ(sink.Parts ().size (), 0u);
}

TEST(TEST_cgarchi_shape_grammar_core, e7b_a_branch_never_taken_runs_no_terminal)
{
	MeshSink sink;
	EXPECT_EQ(Outcome (kE7b, {}, {}, &sink), "derive");
	EXPECT_EQ(sink.Parts ().size (), 0u);
}

TEST(TEST_cgarchi_shape_grammar_core, e8_parameter_faults_and_constraints)
{
	EXPECT_EQ(Outcome (kE8), "derive");
	EXPECT_EQ(Outcome (kE8, {{"n", "4"}}), "contrainte|n|4");
	EXPECT_EQ(Outcome (kE8, {{"n", "2.5"}}), "parametre-type|n|3");
	EXPECT_EQ(Outcome (kE8, {{"n", "9"}}), "parametre-domaine|n|3");
	EXPECT_EQ(Outcome (kE8, {{"x", "1"}}), "parametre-inconnu|x|0");
	EXPECT_EQ(Outcome (kE8, {{"n", "nan"}}), "parametre-type|n|3");
	// Noms inconnus dans l'ordre lexicographique, avant les parametres.
	EXPECT_EQ(Outcome (kE8, {{"z", "1"}, {"b", "1"}, {"n", "9"}}), "parametre-inconnu|b|0");
}

TEST(TEST_cgarchi_shape_grammar_core, e10_frames_compose_by_one_double_addition)
{
	const std::vector<TerminalCall> calls = Calls (kE10);
	ASSERT_EQ(calls.size (), 1u);
	const double x = 1.0 + 0.1;
	EXPECT_TRUE(SameTranslation (FrameOfCall (calls[0]).t, x, 0.0, 0.0));
	EXPECT_EQ(x, 1.100000000000000088817841970012523);
	MeshSink sink;
	Derive (Instantiate (Load (kE10), {}), sink);
	ASSERT_EQ(sink.Vertices ().size (), 24u);
	EXPECT_EQ(sink.Vertices ()[3], static_cast<float> (1.0 + x));   // sommet (1, 0, 0) de la boite
}

TEST(TEST_cgarchi_shape_grammar_core, e11_a_sequence_is_walked_in_its_order)
{
	const std::vector<TerminalCall> calls = Calls (kE11);
	ASSERT_EQ(calls.size (), 4u);   // la suite, puis trois boites
	EXPECT_EQ(calls[0].terminal, "boites.rangee");
	for (int k = 0; k < 3; ++k)
		EXPECT_TRUE(SameTranslation (FrameOfCall (calls[k + 1]).t, 2.0 * k, 0.0, 0.0)) << k;
}

TEST(TEST_cgarchi_shape_grammar_core, e13_only_the_first_call_is_in_the_loop)
{
	EXPECT_EQ(Sides (Calls (kE13)), (std::vector<double> {1, 1, 2}));
}

// ---------------------------------------------------------------------------
// Grammaire jouet : 3 x 4 boites sur un socle, et un toit
// ---------------------------------------------------------------------------

namespace
{

const std::string kToy =
	"grammar jouet/v2\n"
	"uses boites\n"
	"param lignes int 1..5 = 3 \"rangees\"\n"
	"param pas real 0.5..4 m = 1.5 \"pas des boites\"\n"
	"axiom Plan\n"
	"Plan --> Socle Grille Toit\n"
	"Socle --> boites.boite {\n"
	"    cote = 0.25 m\n"
	"} -> socle\n"
	"Grille --> for i in 0 .. lignes - 1 : Ligne(i) @ (0, i * pas, socle.dessus)\n"
	"Ligne(i: num) --> each p in boites.rangee(4, pas) : Case(p)\n"
	"Case(p: frame) --> boites.boite {\n"
	"    cote = 0.37 m\n"
	"} @ p\n"
	"Toit --> boites.boite {\n"
	"    cote = 2 m\n"
	"} @ (0.1, 0.2, 3 * pas)\n";

struct Assembly
{
	std::vector<float>    vertices;
	std::vector<unsigned> faces;
	std::vector<unsigned> firstVertex;
};

// Assemblage ecrit a la main, dans l'ordre de la grammaire : chaque sommet
// float(double(local) + T), les faces decalees.
Assembly HandAssembly (int rows, double pas)
{
	Assembly a;
	const auto box = [&] (float side, double tx, double ty, double tz) {
		const unsigned base = static_cast<unsigned> (a.vertices.size () / 3);
		a.firstVertex.push_back (base);
		const std::vector<float> v = BoxVertices (side);
		for (std::size_t i = 0; i < v.size (); i += 3)
		{
			a.vertices.push_back (static_cast<float> (static_cast<double> (v[i]) + tx));
			a.vertices.push_back (static_cast<float> (static_cast<double> (v[i + 1]) + ty));
			a.vertices.push_back (static_cast<float> (static_cast<double> (v[i + 2]) + tz));
		}
		for (unsigned f : BoxTriangles ())
			a.faces.push_back (base + f);
	};
	box (0.25f, 0.0, 0.0, 0.0);
	const double top = static_cast<double> (0.25f) + 0.0;
	for (int i = 0; i < rows; ++i)
		for (int j = 0; j < 4; ++j)
			box (0.37f, 0.0 + j * pas, i * pas + 0.0, top + 0.0);
	box (2.0f, 0.1, 0.2, 3 * pas);
	return a;
}

bool SameMesh (const MeshSink &sink, const Assembly &a)
{
	if (sink.Vertices ().size () != a.vertices.size () || sink.Faces () != a.faces || sink.Parts ().size () != a.firstVertex.size ())
		return false;
	for (std::size_t i = 0; i < a.firstVertex.size (); ++i)
		if (sink.Parts ()[i].firstVertex != a.firstVertex[i])
			return false;
	return std::memcmp (sink.Vertices ().data (), a.vertices.data (), a.vertices.size () * sizeof (float)) == 0;
}

MeshSink DeriveToy (const std::string &text, const GrammarParameters &given)
{
	MeshSink sink;
	Derive (Instantiate (Load (text), given), sink);
	return sink;
}

} // namespace

TEST(TEST_cgarchi_shape_grammar_core, the_toy_grammar_equals_the_hand_written_assembly_to_the_byte)
{
	EXPECT_TRUE(SameMesh (DeriveToy (kToy, {}), HandAssembly (3, 1.5)));
	EXPECT_TRUE(SameMesh (DeriveToy (kToy, {{"pas", "1.3"}, {"lignes", "2"}}), HandAssembly (2, 1.3)));
	const MeshSink sink = DeriveToy (kToy, {});
	EXPECT_EQ(sink.Parts ().size (), 14u);
	EXPECT_EQ(sink.FaceCount (), 14u * 12u);
}

// Instrument : le comparateur voit l'echange de deux symboles d'une regle, et
// une cote multipliee par 1 + 2^-23 (un ulp float relatif, C-6 : un decalage de
// 1 a 2 ulps selon la mantisse ; ici, float(cote) monte d'un ulp).
TEST(TEST_cgarchi_shape_grammar_core, instrument_the_toy_comparison_sees_a_swap_of_two_symbols)
{
	const std::string swapped = Replace (kToy, "Plan --> Socle Grille Toit\n", "Plan --> Socle Toit Grille\n");
	const MeshSink sink = DeriveToy (swapped, {});
	EXPECT_EQ(sink.FaceCount (), 14u * 12u);
	EXPECT_FALSE(SameMesh (sink, HandAssembly (3, 1.5)));
	const std::string shifted = Replace (kToy, "    cote = 0.37 m\n", "    cote = 0.37 * (1 + 1 / 8388608) m\n");
	EXPECT_FALSE(SameMesh (DeriveToy (shifted, {}), HandAssembly (3, 1.5)));
}

// Prediction du plan (T2) : la grammaire jouet s'evalue en moins de 1 ms.
TEST(TEST_cgarchi_shape_grammar_core, DISABLED_time_the_toy_grammar)
{
	const auto start = std::chrono::steady_clock::now ();
	const int runs = 1000;
	const auto grammar = Load (kToy);
	const auto loaded = std::chrono::steady_clock::now ();
	for (int i = 0; i < runs; ++i)
	{
		MeshSink sink;
		Derive (Instantiate (grammar, {}), sink);
	}
	const auto end = std::chrono::steady_clock::now ();
	const double load = std::chrono::duration<double, std::micro> (loaded - start).count ();
	const double derive = std::chrono::duration<double, std::micro> (end - loaded).count () / runs;
	std::printf ("chargement : %.1f us ; instanciation + derivation : %.1f us (moyenne de %d)\n", load, derive, runs);
}

// ---------------------------------------------------------------------------
// Reperes, placements, suites, arguments
// ---------------------------------------------------------------------------

// Specification, paragraphe 8.1 [O-4] : depuis l'identite, la translation est
// prise telle quelle ; -0.0 garde son signe.
TEST(TEST_cgarchi_shape_grammar_core, a_placement_from_the_identity_keeps_a_negative_zero)
{
	const std::vector<TerminalCall> calls = Calls (kHead + "axiom A\nA --> boites.boite {\n    cote = 1 m\n} @ (-0, 0, 0)\n");
	ASSERT_EQ(calls.size (), 1u);
	EXPECT_TRUE(std::signbit (FrameOfCall (calls[0]).t.x));
	// Composee depuis un repere qui n'est pas l'identite, l'addition l'efface.
	const std::vector<TerminalCall> composed =
		Calls (kHead + "axiom A\nA --> B @ (0, 0, 0)\nB --> boites.boite {\n    cote = 1 m\n} @ (-0, 0, 0)\n");
	ASSERT_EQ(composed.size (), 1u);
	EXPECT_FALSE(std::signbit (FrameOfCall (composed[0]).t.x));
}

TEST(TEST_cgarchi_shape_grammar_core, an_element_of_a_sequence_carries_its_payload_to_a_frame_argument)
{
	MeshSink sink;
	Derive (Instantiate (Load (kTrials + "axiom A\nA --> each p in boites.rangee(3, 2) : essais.marque(p)\n"), {}), sink);
	ASSERT_EQ(sink.Parts ().size (), 3u);
	for (int i = 0; i < 3; ++i)
		EXPECT_EQ(std::any_cast<int> (sink.Parts ()[i].tag), i);
	// Un repere passe par un parametre formel garde sa charge.
	MeshSink relayed;
	Derive (Instantiate (Load (kTrials + "axiom A\nA --> each p in boites.rangee(2, 1) : B(p)\nB(q: frame) --> essais.marque(q)\n"), {}),
	        relayed);
	ASSERT_EQ(relayed.Parts ().size (), 2u);
	EXPECT_EQ(std::any_cast<int> (relayed.Parts ()[1].tag), 1);
}

TEST(TEST_cgarchi_shape_grammar_core, named_arguments_reach_the_terminal_in_every_form)
{
	const std::string text = kTrials +
		"source C \"canon\"\n"
		"let f(i) = 2 * i\n"
		"axiom A\n"
		"A --> essais.piece {\n"
		"    cote = f(1.5) m convention @C\n"
		"    divisions = serie [0.5, each j in 1 .. 2 : j] kinds [\"a\", \"b\", \"c\"] m\n"
		"    section = polygone u [0, 1] h [2, 3] m\n"
		"    compte = 3.0000000001 1\n"
		"    absent = manquant m\n"
		"}\n";
	const std::vector<TerminalCall> calls = Calls (text);
	ASSERT_EQ(calls.size (), 1u);
	const auto &named = calls[0].named;
	ASSERT_EQ(named.size (), 5u);
	EXPECT_EQ(named.at ("cote").values, (std::vector<double> {3.0}));
	EXPECT_TRUE(named.at ("cote").convention);
	EXPECT_EQ(named.at ("cote").sources, (std::vector<std::string> {"C"}));
	EXPECT_EQ(named.at ("cote").unit, "m");
	EXPECT_EQ(named.at ("divisions").values, (std::vector<double> {0.5, 1, 2}));
	EXPECT_EQ(named.at ("divisions").kinds.size (), 3u);
	EXPECT_EQ(named.at ("section").h, (std::vector<double> {2, 3}));
	EXPECT_EQ(named.at ("compte").values, (std::vector<double> {3.0}));   // compte arrondi a 1e-9 pres
	EXPECT_EQ(named.at ("absent").form, ArgumentForm::Missing);
	EXPECT_TRUE(named.at ("absent").values.empty ());
	EXPECT_EQ(named.at ("compte").line, 11);
}

TEST(TEST_cgarchi_shape_grammar_core, positional_arguments_of_genre_str_and_frame_reach_the_terminal)
{
	const std::vector<TerminalCall> calls =
		Calls (kTrials + "param c enum { avant, arriere } = arriere\naxiom A\nA --> essais.texte(c, 2 + 1)\n");
	ASSERT_EQ(calls.size (), 1u);
	ASSERT_EQ(calls[0].positional.size (), 2u);
	EXPECT_EQ(calls[0].positional[0].string, "arriere");
	EXPECT_EQ(calls[0].positional[1].number, 3.0);
	// Un repere choisi par une conditionnelle.
	const std::vector<TerminalCall> chosen = Calls (
		kTrials + "axiom A\nA --> each p in boites.rangee(2, 5) : B(p, p)\nB(p: frame, q: frame) --> essais.marque(if 1 == 1 then q else p)\n");
	ASSERT_EQ(chosen.size (), 3u);
	EXPECT_TRUE(SameTranslation (chosen[2].positional[0].frame.t, 5.0, 0.0, 0.0));
}

TEST(TEST_cgarchi_shape_grammar_core, let_functions_and_guards_are_evaluated_at_each_call)
{
	const std::string text = kHead +
		"param n int 1..9 = 4\n"
		"let axe(i, q) = (i - 0.5 * (q - 1)) * 2\n"
		"axiom A\n"
		"A --> for k in 0 .. n - 1 : B(k)\n"
		"B(k: num) : k % 2 == 0 --> boites.boite {\n"
		"    cote = 1 m\n"
		"} @ (axe(k, n), 0, 0)\n";
	const std::vector<TerminalCall> calls = Calls (text);
	ASSERT_EQ(calls.size (), 2u);
	EXPECT_EQ(FrameOfCall (calls[0]).t.x, (0 - 0.5 * (4 - 1)) * 2);
	EXPECT_EQ(FrameOfCall (calls[1]).t.x, (2 - 0.5 * (4 - 1)) * 2);
}

// ---------------------------------------------------------------------------
// Fautes de la derivation (specification, paragraphe 9)
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_shape_grammar_core, evaluation_faults_are_located)
{
	EXPECT_EQ(Outcome (kHead + "param n int 0..3 = 0\nlet x = 1 / n\n" + "axiom A\nA --> boites.boite {\n    cote = 1 m\n}\n"),
	          "evaluation||4");
	EXPECT_EQ(Outcome (kHead + "axiom A\nA --> boites.boite {\n    cote = 1 / 0 m\n}\n"), "evaluation||5");
	EXPECT_EQ(Outcome (kHead + "axiom A\nA --> for k in 0 .. 1.5 : boites.boite {\n    cote = 1 m\n}\n"), "evaluation||4");
	EXPECT_EQ(Outcome (kTrials + "axiom A\nA --> essais.piece {\n    cote = 1 m\n    compte = 2.5 1\n}\n"), "evaluation||7");
	EXPECT_EQ(Outcome (kTrials + "axiom A\nA --> essais.piece {\n    cote = 1 m\n    divisions = serie [1, 2] kinds [\"a\"] m\n}\n"),
	          "evaluation||7");
	EXPECT_EQ(Outcome (kTrials + "axiom A\nA --> essais.piece {\n    cote = 1 m\n    section = polygone u [1, 2] h [1] m\n}\n"),
	          "evaluation||7");
	EXPECT_EQ(Outcome (kHead + "axiom A\nA : sqrt(0 - 1) > 0 --> boites.boite {\n    cote = 1 m\n}\n"), "evaluation||4");
}

TEST(TEST_cgarchi_shape_grammar_core, a_guard_reading_an_unbound_anchor_is_refused)
{
	EXPECT_EQ(Outcome (kHead + "axiom A\nA --> B C\nB : s.dessus > 0 --> boites.boite {\n    cote = 1 m\n}\n"
	                           "C --> boites.boite {\n    cote = 1 m\n} -> s\n"),
	          "ancre-absente|s|5");
}

// Deux alternatives qui lient la meme ancre, toutes deux prises.
TEST(TEST_cgarchi_shape_grammar_core, a_second_effective_binding_is_refused_at_derivation)
{
	const std::string text = kHead + "axiom A\nA --> B C\nB --> boites.boite {\n    cote = 1 m\n} -> a\n"
	                                 "C --> boites.boite {\n    cote = 2 m\n} -> a\n";
	MeshSink sink;
	EXPECT_EQ(Outcome (text, {}, {}, &sink), "ancre-dupliquee|a|10");
	EXPECT_EQ(sink.Parts ().size (), 1u);   // la seconde liaison est refusee avant l'execution
}

TEST(TEST_cgarchi_shape_grammar_core, a_loop_is_bounded_at_one_hundred_thousand_iterations)
{
	const std::string loop = kTrials + "axiom A\nA --> for k in 1 .. 100000 : essais.rien\n";
	EXPECT_EQ(Outcome (loop), "derive");
	EXPECT_EQ(Outcome (Replace (loop, "100000", "100001")), "limite||5");
	EXPECT_EQ(Outcome (kTrials + "axiom A\nA --> each p in boites.rangee(100000, 1) : essais.rien\n"), "derive");
	EXPECT_EQ(Outcome (kTrials + "axiom A\nA --> each p in boites.rangee(100001, 1) : essais.rien\n"), "limite||5");
}

TEST(TEST_cgarchi_shape_grammar_core, terminal_runs_faces_and_vertices_are_bounded)
{
	DerivationLimits runs;
	runs.terminalRuns = 3;
	const std::string three = kTrials + "axiom A\nA --> for k in 1 .. 3 : essais.rien\n";
	EXPECT_EQ(Outcome (three, {}, runs), "derive");
	EXPECT_EQ(Outcome (Replace (three, "1 .. 3", "1 .. 4"), {}, runs), "limite||5");
	// Un terminal de suite est une execution.
	EXPECT_EQ(Outcome (kTrials + "axiom A\nA --> each p in boites.rangee(2, 1) : essais.rien\n", {}, runs), "derive");
	EXPECT_EQ(Outcome (kTrials + "axiom A\nA --> each p in boites.rangee(3, 1) : essais.rien\n", {}, runs), "limite||5");

	DerivationLimits faces;
	faces.faces = 24;   // deux boites
	MeshSink sink;
	EXPECT_EQ(Outcome (kHead + "axiom A\nA --> for k in 1 .. 2 : boites.boite {\n    cote = 1 m\n}\n", {}, faces), "derive");
	EXPECT_EQ(Outcome (kHead + "axiom A\nA --> for k in 1 .. 3 : boites.boite {\n    cote = 1 m\n}\n", {}, faces, &sink), "limite||4");
	EXPECT_EQ(sink.FaceCount (), 24u);   // la piece de trop n'est pas ajoutee

	DerivationLimits vertices;
	vertices.faces = 10;   // 30 sommets
	EXPECT_EQ(Outcome (kTrials + "axiom A\nA --> essais.nuage {\n    points = 30 1\n}\n", {}, vertices), "derive");
	EXPECT_EQ(Outcome (kTrials + "axiom A\nA --> essais.nuage {\n    points = 31 1\n}\n", {}, vertices), "limite||5");

	const DerivationLimits defaults;
	EXPECT_EQ(defaults.iterations, 100000u);
	EXPECT_EQ(defaults.terminalRuns, 1000000u);
	EXPECT_EQ(defaults.faces, std::size_t (1) << 24);
	EXPECT_EQ(defaults.developments, 10000000u);
}

TEST(TEST_cgarchi_shape_grammar_core, a_refusal_of_a_primitive_keeps_its_motive)
{
	const std::string text = kTrials + "axiom A\nA --> {\n    boites.boite {\n        cote = 1 m\n    }\n    essais.refus\n}\n";
	EXPECT_EQ(Outcome (text), "primitive|essais.refus|9");
	try
	{
		MeshSink sink;
		Derive (Instantiate (Load (text), {}), sink);
		ADD_FAILURE () << "refus de la primitive attendu";
	}
	catch (const GrammarError &e)
	{
		EXPECT_EQ(std::string (e.what ()), "essai.grammar, l. 9 : essais.refus : refus d'essai");
	}
	EXPECT_EQ(Outcome (kHead + "axiom A\nA --> boites.boite {\n    cote = manquant m\n}\n"), "primitive|boites.boite|4");
	EXPECT_EQ(Outcome (kTrials + "axiom A\nA --> each p in boites.rangee(1.5, 1) : essais.rien\n"), "primitive|boites.rangee|5");
}

TEST(TEST_cgarchi_shape_grammar_core, a_piece_that_is_not_triangulated_is_refused)
{
	MeshSink sink;
	EXPECT_EQ(Outcome (kTrials + "axiom A\nA --> essais.carre\n", {}, {}, &sink), "primitive|essais.carre|5");
	EXPECT_EQ(sink.Parts ().size (), 0u);
}

// La derivation n'est pas recursive : 64 symboles en chaine, chacun sous 63
// boucles imbriquees, se derivent.
TEST(TEST_cgarchi_shape_grammar_core, the_deepest_admitted_nesting_derives)
{
	std::string text = kTrials + "axiom S1\n";
	for (int s = 1; s <= 64; ++s)
	{
		text += "S" + std::to_string (s) + " --> {\n";
		for (int k = 1; k < 64; ++k)
			text += "for v" + std::to_string (k) + " in 0 .. 0 : {\n";
		text += s < 64 ? "S" + std::to_string (s + 1) + "\n" : std::string ("essais.rien\n");
		for (int k = 0; k < 64; ++k)
			text += "}\n";
	}
	EXPECT_EQ(Outcome (text), "derive");
}

// ---------------------------------------------------------------------------
// Correctifs de la revue du lot T2
// ---------------------------------------------------------------------------

namespace
{

// "categorie|sujet|ligne|colonne" de la faute, ou "derive".
std::string OutcomeAt (const std::string &text, const GrammarParameters &given = {}, const DerivationLimits &limits = {},
                       MeshSink *sink = nullptr)
{
	MeshSink local;
	try
	{
		Derive (Instantiate (Load (text), given), sink ? *sink : local, limits);
	}
	catch (const GrammarError &e)
	{
		return std::string (CategoryId (e.Category ())) + "|" + e.Subject () + "|" + std::to_string (e.Line ()) + "|" +
		       std::to_string (e.Column ());
	}
	return "derive";
}

// Sorte de l'exception levee par `run`, ou "aucune".
std::string Thrown (const std::function<void ()> &run)
{
	try
	{
		run ();
	}
	catch (const GrammarError &e)
	{
		return std::string ("GrammarError|") + CategoryId (e.Category ());
	}
	catch (const std::invalid_argument &)
	{
		return "invalid_argument";
	}
	catch (const std::out_of_range &)
	{
		return "out_of_range";
	}
	catch (const std::length_error &)
	{
		return "length_error";
	}
	catch (const std::logic_error &)
	{
		return "logic_error";
	}
	catch (const std::exception &e)
	{
		return std::string ("exception|") + e.what ();
	}
	return "aucune";
}

std::string ThrownByDerivation (const std::string &text, const DerivationLimits &limits = {})
{
	return Thrown ([&] {
		MeshSink sink;
		Derive (Instantiate (Load (text), {}), sink, limits);
	});
}

// Symbole jamais developpe : sa garde est fausse.
const std::string kNeverB = "B : 1 == 0 --> essais.rien\n";

} // namespace

// H-1. Specification, paragraphe 4 : une regle voit toutes les valeurs globales,
// y compris une fonction let ecrite apres elle, dans son corps et dans sa garde.
TEST(TEST_cgarchi_shape_grammar_core, a_let_function_written_after_its_caller_derives)
{
	const std::vector<TerminalCall> calls = Calls (kTrials + "axiom A\nA --> essais.texte(\"a\", f(1))\nlet f(i) = 2 * i\n");
	ASSERT_EQ(calls.size (), 1u);
	EXPECT_EQ(calls[0].positional[1].number, 2.0);
	const std::vector<TerminalCall> guarded = Calls (kTrials + "axiom A\nA : f(1) > 2 --> essais.texte(\"a\", 1)\n"
	                                                           "A : f(1) > 0 --> essais.texte(\"b\", 2)\nlet f(i) = 2 * i\n");
	ASSERT_EQ(guarded.size (), 1u);
	EXPECT_EQ(guarded[0].positional[0].string, "b");
}

// H-2. Une borne de for de valeur absolue superieure a 2^53 est refusee, a la
// borne, sans boucler (2^53 + 1 n'est pas un double : x + 1 y stagnerait).
TEST(TEST_cgarchi_shape_grammar_core, a_for_bound_beyond_two_to_the_53_is_refused_without_looping)
{
	EXPECT_EQ(OutcomeAt (kTrials + "axiom A\nA --> for i in -9007199254740994 .. 0 : B\n" + kNeverB), "evaluation||5|16");
	EXPECT_EQ(OutcomeAt (kTrials + "axiom A\nA --> for i in 9007199254740992 .. 9007199254740994 : B\n" + kNeverB),
	          "evaluation||5|36");
}

// H-2. 2^53 est admis ; la variable prend chaque entier exactement.
TEST(TEST_cgarchi_shape_grammar_core, a_for_bound_at_two_to_the_53_is_admitted_with_exact_values)
{
	const std::string high = kTrials + "axiom A\nA --> for i in 9007199254740990 .. 9007199254740992 : essais.texte(\"a\", i)\n";
	ASSERT_EQ(Outcome (high), "derive");
	const std::vector<TerminalCall> up = Calls (high);
	ASSERT_EQ(up.size (), 3u);
	EXPECT_EQ(up[0].positional[1].number, 9007199254740990.0);
	EXPECT_EQ(up[1].positional[1].number, 9007199254740991.0);
	EXPECT_EQ(up[2].positional[1].number, 9007199254740992.0);
	const std::vector<TerminalCall> down =
		Calls (kTrials + "axiom A\nA --> for i in -9007199254740992 .. -9007199254740990 : essais.texte(\"a\", i)\n");
	ASSERT_EQ(down.size (), 3u);
	EXPECT_EQ(down[0].positional[1].number, -9007199254740992.0);
	EXPECT_EQ(down[2].positional[1].number, -9007199254740990.0);
}

namespace
{

std::string ListOf (const std::string &list, const std::string &kinds)
{
	return kTrials + "axiom A\nA --> essais.piece {\n    cote = 1 m\n    divisions = serie [" + list + "] kinds [" + kinds + "] m\n}\n";
}

} // namespace

// H-3. Meme regle pour un element each de liste (evaluateur partage avec le
// txt) : refus au mot each, sans croissance de la liste.
TEST(TEST_cgarchi_shape_grammar_core, a_list_bound_beyond_two_to_the_53_is_refused_without_growing)
{
	EXPECT_EQ(OutcomeAt (ListOf ("each j in 9007199254740994 .. 9007199254740994 : j", "\"a\"")), "evaluation||7|24");
	EXPECT_EQ(OutcomeAt (ListOf ("each j in -9007199254740994 .. -9007199254740994 : j", "\"a\"")), "evaluation||7|24");
	EXPECT_EQ(OutcomeAt (ListOf ("each j in 9007199254740992 .. 9007199254740996 : j", "\"a\", \"b\", \"c\"")), "evaluation||7|24");
}

TEST(TEST_cgarchi_shape_grammar_core, a_list_bound_at_two_to_the_53_is_admitted_with_exact_values)
{
	const std::vector<TerminalCall> down = Calls (ListOf ("each j in -9007199254740992 .. -9007199254740990 : j", "\"a\", \"b\", \"c\""));
	ASSERT_EQ(down.size (), 1u);
	EXPECT_EQ(down[0].named.at ("divisions").values, (std::vector<double> {-9007199254740992.0, -9007199254740991.0, -9007199254740990.0}));
	const std::vector<TerminalCall> up = Calls (ListOf ("each j in 9007199254740990 .. 9007199254740992 : j", "\"a\", \"b\", \"c\""));
	ASSERT_EQ(up.size (), 1u);
	EXPECT_EQ(up[0].named.at ("divisions").values, (std::vector<double> {9007199254740990.0, 9007199254740991.0, 9007199254740992.0}));
}

// M-1, specification paragraphe 8.1 [A-4] : une translation composee non finie
// est refusee au '@', avant le developpement ou l'execution.
TEST(TEST_cgarchi_shape_grammar_core, a_non_finite_composed_translation_is_refused)
{
	MeshSink sink;
	EXPECT_EQ(OutcomeAt (kHead + "axiom A\nA --> B @ (1e308, 0, 0)\nB --> boites.boite {\n    cote = 1 m\n} @ (1e308, 0, 0)\n", {}, {}, &sink),
	          "evaluation||7|3");
	EXPECT_EQ(sink.Parts ().size (), 0u);
	EXPECT_EQ(OutcomeAt (kHead + "axiom A\nA --> C @ (0, -1e308, 0)\nC --> B @ (0, -1e308, 0)\nB --> boites.boite {\n    cote = 1 m\n}\n"),
	          "evaluation||5|9");
}

// M-1, specification paragraphe 8.2 [A-4] : un sommet hors de la plage float est
// refuse avant la conversion, sans rien ajouter ; FLT_MAX est admis.
TEST(TEST_cgarchi_shape_grammar_core, a_vertex_beyond_the_float_range_is_refused_before_conversion)
{
	const auto placed = [] (const std::string &x) { return kHead + "axiom A\nA --> boites.boite {\n    cote = 1 m\n} @ (" + x + ", 0, 0)\n"; };
	MeshSink sink;
	EXPECT_EQ(OutcomeAt (placed ("1e39"), {}, {}, &sink), "evaluation||4|7");
	EXPECT_EQ(sink.Parts ().size (), 0u);
	EXPECT_EQ(sink.VertexCount (), 0u);
	EXPECT_EQ(OutcomeAt (placed ("-1e39")), "evaluation||4|7");
	// FLT_MAX en %.17g, puis le double suivant.
	MeshSink edge;
	EXPECT_EQ(OutcomeAt (placed ("3.4028234663852886e38"), {}, {}, &edge), "derive");
	ASSERT_EQ(edge.VertexCount (), 8u);
	EXPECT_EQ(edge.Vertices ()[0], std::numeric_limits<float>::max ());
	EXPECT_EQ(OutcomeAt (placed ("3.402823466385289e38")), "evaluation||4|7");
	// Appel direct du puits.
	MeshSink direct;
	EXPECT_EQ(Thrown ([&] { direct.Append (*TriangleMesh (BoxVertices (1.0f), BoxTriangles ()), {1e39, 0.0, 0.0}, "essai", {}); }),
	          "out_of_range");
	EXPECT_EQ(direct.VertexCount (), 0u);
	EXPECT_EQ(direct.Parts ().size (), 0u);
}

// M-2 : les limites de faces et de sommets portent sur ce que la derivation
// ajoute, quel que soit le contenu prealable du puits.
TEST(TEST_cgarchi_shape_grammar_core, the_face_and_vertex_limits_count_what_the_derivation_adds)
{
	MeshSink sink;
	Derive (Instantiate (Load (kToy), {}), sink);
	ASSERT_EQ(sink.FaceCount (), 168u);
	DerivationLimits hundred;
	hundred.faces = 100;
	EXPECT_EQ(Outcome (kToy, {}, hundred, &sink), "limite||12");
	EXPECT_EQ(sink.FaceCount (), 168u + 96u);   // le socle et sept cases, la neuvieme piece refusee

	DerivationLimits forty;
	forty.faces = 40;
	MeshSink prefilled;
	Derive (Instantiate (Load (kE1), {}), prefilled);
	ASSERT_EQ(prefilled.FaceCount (), 36u);
	EXPECT_EQ(Outcome (kE1, {}, forty, &prefilled), "derive");
	EXPECT_EQ(prefilled.FaceCount (), 72u);

	DerivationLimits ten;
	ten.faces = 10;   // 30 sommets
	MeshSink cloud;
	Derive (Instantiate (Load (kE1), {}), cloud);
	ASSERT_EQ(cloud.VertexCount (), 24u);
	EXPECT_EQ(Outcome (kTrials + "axiom A\nA --> essais.nuage {\n    points = 30 1\n}\n", {}, ten, &cloud), "derive");
	EXPECT_EQ(Outcome (kTrials + "axiom A\nA --> essais.nuage {\n    points = 31 1\n}\n", {}, ten, &cloud), "limite||5");
}

// M-3, specification paragraphe 7 [A-5] : deux boucles de 100 000 iterations
// sous une garde fausse n'emettent rien, et s'arretent a 10^7 developpements.
TEST(TEST_cgarchi_shape_grammar_core, the_developments_of_a_derivation_are_bounded)
{
	const std::string loops = kTrials + "axiom A\nA --> for i in 1 .. 100000 : {\n    for j in 1 .. 100000 : B\n}\n" + kNeverB;
	EXPECT_EQ(OutcomeAt (loops), "limite||6|28");
}

// M-3 : ce qui compte un developpement (C-49).
TEST(TEST_cgarchi_shape_grammar_core, what_counts_as_a_development)
{
	DerivationLimits limits;
	// L'axiome, trois iterations, trois appels de B dont la garde est fausse : 7.
	const std::string loop = kTrials + "axiom A\nA --> for k in 1 .. 3 : B\n" + kNeverB;
	limits.developments = 7;
	EXPECT_EQ(OutcomeAt (loop, {}, limits), "derive");
	limits.developments = 6;
	EXPECT_EQ(OutcomeAt (loop, {}, limits), "limite||5|25");
	// L'axiome et trois elements ; l'execution de la suite ne compte pas : 4.
	const std::string each = kTrials + "axiom A\nA --> each p in boites.rangee(3, 1) : essais.rien\n";
	limits.developments = 4;
	EXPECT_EQ(OutcomeAt (each, {}, limits), "derive");
	limits.developments = 3;
	EXPECT_EQ(OutcomeAt (each, {}, limits), "limite||5|7");
	// L'axiome et les trois valeurs d'une serie : 4 ; celles d'un polygone, u et h : 5.
	const std::string serie = ListOf ("1, 2, 3", "\"a\", \"b\", \"c\"");
	limits.developments = 4;
	EXPECT_EQ(OutcomeAt (serie, {}, limits), "derive");
	limits.developments = 3;
	EXPECT_EQ(OutcomeAt (serie, {}, limits), "limite||7|5");
	const std::string polygon = kTrials + "axiom A\nA --> essais.piece {\n    cote = 1 m\n    section = polygone u [0, 1] h [2, 3] m\n}\n";
	limits.developments = 5;
	EXPECT_EQ(OutcomeAt (polygon, {}, limits), "derive");
	limits.developments = 4;
	EXPECT_EQ(OutcomeAt (polygon, {}, limits), "limite||7|5");
	// L'axiome seul.
	limits.developments = 0;
	EXPECT_EQ(OutcomeAt (kTrials + "axiom A\nA --> essais.rien\n", {}, limits), "limite||4|7");
}

// L-1 : des limites que les indices 32 bits du puits ne representent pas sont
// une faute de l'appelant, avant toute derivation.
TEST(TEST_cgarchi_shape_grammar_core, invalid_derivation_limits_are_refused)
{
	DerivationLimits limits;
	limits.faces = 1431655765;   // (2^32 - 1) / 3
	EXPECT_EQ(ThrownByDerivation (kE1, limits), "aucune");
	limits.faces = 1431655766;
	EXPECT_EQ(ThrownByDerivation (kE1, limits), "invalid_argument");
	limits.faces = std::numeric_limits<std::size_t>::max () / 2;   // 3 * faces deborde
	EXPECT_EQ(ThrownByDerivation (kE1, limits), "invalid_argument");
}

// L-2 : une grammaire sans registre est refusee par Derive.
TEST(TEST_cgarchi_shape_grammar_core, derive_refuses_a_grammar_without_registry)
{
	auto tree = std::make_shared<GrammarTree> (*Load (kE1));
	tree->libraries = nullptr;
	const Instance instance = Instantiate (tree, {});
	MeshSink sink;
	EXPECT_EQ(Thrown ([&] { Derive (instance, sink); }), "invalid_argument");
	EXPECT_EQ(sink.VertexCount (), 0u);
}

// L-3 : une faute de bibliotheque est une faute du programme (C-42), pas une
// faute de la grammaire.
TEST(TEST_cgarchi_shape_grammar_core, library_faults_are_logic_errors)
{
	EXPECT_EQ(ThrownByDerivation (kTrials + "axiom A\nA --> essais.muet\n"), "logic_error");
	EXPECT_EQ(ThrownByDerivation (kTrials + "axiom A\nA --> each p in essais.muette() : essais.rien\n"), "logic_error");
	EXPECT_EQ(ThrownByDerivation (kTrials + "axiom A\nA --> essais.intrus\n"), "logic_error");
	EXPECT_EQ(ThrownByDerivation (kTrials + "axiom A\nA --> essais.oublieux -> a\n"), "logic_error");
	// Sans liaison, un champ non donne n'est pas lu.
	EXPECT_EQ(ThrownByDerivation (kTrials + "axiom A\nA --> essais.oublieux\n"), "aucune");
}

// ---------------------------------------------------------------------------
// Amendement A-6 : appels de fonctions let comptes dans le travail borne
// ---------------------------------------------------------------------------

namespace
{

// Lignes 4 a 36 : "let f0(x) = x", puis fk appelle deux fois f(k-1). La
// profondeur d'evaluation de fk vaut 2k : un appel f31(1) est a 63, admis.
std::vector<std::string> DoublingChain ()
{
	std::vector<std::string> lines {"let f0(x) = x"};
	for (int k = 1; k <= 32; ++k)
	{
		const std::string previous = "f" + std::to_string (k - 1) + "(x)";
		lines.push_back ("let f" + std::to_string (k) + "(x) = " + previous + " + " + previous);
	}
	return lines;
}

std::string Joined (const std::vector<std::string> &lines)
{
	std::string out;
	for (const std::string &l : lines)
		out += l + "\n";
	return out;
}

struct CallSite
{
	int line = 0, column = 0;
};

// Modele de la specification (paragraphe 7, [A-6]) pour la chaine : les appels
// sont comptes dans l'ordre ou l'evaluation les atteint (prefixe, gauche puis
// droite), chacun avant ses arguments. `left` appels restent permis ; rend vrai
// et la position du premier appel au-dela, ou faux si l'appel de fk a `at` et
// tous ceux qu'il engendre tiennent dans le budget.
bool FirstCallBeyond (const std::vector<std::string> &chain, int k, CallSite at, std::size_t &left, CallSite &beyond)
{
	if (left == 0)
	{
		beyond = at;
		return true;
	}
	--left;
	if (k == 0)
		return false;
	const std::string &body = chain[static_cast<std::size_t> (k)];
	const std::string callee = "f" + std::to_string (k - 1) + "(";
	const int line = 4 + k;
	const CallSite first {line, static_cast<int> (body.find (callee)) + 1};
	const CallSite second {line, static_cast<int> (body.rfind (callee)) + 1};
	return FirstCallBeyond (chain, k - 1, first, left, beyond) || FirstCallBeyond (chain, k - 1, second, left, beyond);
}

std::string LimitAt (CallSite at)
{
	return "limite||" + std::to_string (at.line) + "|" + std::to_string (at.column);
}

// "categorie|sujet|ligne|colonne" de la faute, ou "derive".
std::string OutcomeUnder (const std::string &text, const InstantiationLimits &instantiation, const DerivationLimits &derivation = {})
{
	MeshSink sink;
	try
	{
		Derive (Instantiate (Load (text), {}, instantiation), sink, derivation);
	}
	catch (const GrammarError &e)
	{
		return std::string (CategoryId (e.Category ())) + "|" + e.Subject () + "|" + std::to_string (e.Line ()) + "|" +
		       std::to_string (e.Column ());
	}
	return "derive";
}

// f en ligne 4, g en ligne 5 : un appel g(1) vaut 3 appels.
const std::string kTwoCalls = "let f(i) = i\nlet g(i) = f(i) + f(i)\n";

} // namespace

// A-6 (Dt-20) : la plus longue chaine de fonctions qui doublent, admise au
// chargement (f31, 2^32 - 1 appels ; f32 est refusee), est refusee a la
// derivation au premier appel au-dela de 10^7 developpements, axiome compris.
TEST(TEST_cgarchi_shape_grammar_core, a_doubling_chain_of_let_functions_is_refused_at_derivation)
{
	const std::vector<std::string> chain = DoublingChain ();
	const std::string rule = "A --> essais.texte(\"a\", f31(1))";
	EXPECT_EQ(OutcomeAt (kTrials + Joined (chain) + "axiom A\n" + "A --> essais.texte(\"a\", f32(1))\n"),
	          "limite|f32|38|" + std::to_string (rule.find ("f31(") + 1));
	std::size_t left = DerivationLimits ().developments - 1;
	CallSite beyond;
	ASSERT_TRUE(FirstCallBeyond (chain, 31, {38, static_cast<int> (rule.find ("f31(")) + 1}, left, beyond));
	EXPECT_EQ(OutcomeAt (kTrials + Joined (chain) + "axiom A\n" + rule + "\n"), LimitAt (beyond));
}

// A-6 (Dt-20), [O-10] : la meme chaine, appelee par un let sans parametre, est
// refusee a l'instanciation au premier appel au-dela de 10^7.
TEST(TEST_cgarchi_shape_grammar_core, a_doubling_chain_of_let_functions_is_refused_at_instantiation)
{
	const std::vector<std::string> chain = DoublingChain ();
	const std::string let = "let y = f31(1)";
	std::size_t left = InstantiationLimits ().functionCalls;
	CallSite beyond;
	ASSERT_TRUE(FirstCallBeyond (chain, 31, {37, static_cast<int> (let.find ("f31(")) + 1}, left, beyond));
	EXPECT_EQ(OutcomeAt (kTrials + Joined (chain) + let + "\naxiom A\nA --> essais.rien\n"), LimitAt (beyond));
}

// A-6, C-52 : un appel de fonction let compte un developpement, ou qu'il soit
// evalue, avant ses arguments ; les fonctions integrees ne comptent pas.
TEST(TEST_cgarchi_shape_grammar_core, each_let_function_call_counts_one_development)
{
	DerivationLimits limits;
	// Argument : l'axiome, g, puis les deux f du corps de g : 4.
	const std::string argument = kTrials + kTwoCalls + "axiom A\nA --> essais.texte(\"a\", g(1))\n";
	limits.developments = 4;
	EXPECT_EQ(OutcomeAt (argument, {}, limits), "derive");
	limits.developments = 3;
	EXPECT_EQ(OutcomeAt (argument, {}, limits), "limite||5|19");
	limits.developments = 2;
	EXPECT_EQ(OutcomeAt (argument, {}, limits), "limite||5|12");
	limits.developments = 1;
	EXPECT_EQ(OutcomeAt (argument, {}, limits), "limite||7|25");
	// Garde fausse : l'axiome, l'appel de B, f : 3.
	const std::string guard = kTrials + kTwoCalls + "axiom A\nA --> B\nB : f(1) == 0 --> essais.rien\n";
	limits.developments = 3;
	EXPECT_EQ(OutcomeAt (guard, {}, limits), "derive");
	limits.developments = 2;
	EXPECT_EQ(OutcomeAt (guard, {}, limits), "limite||8|5");
	// Placement : l'axiome, f : 2.
	const std::string placed = kTrials + kTwoCalls + "axiom A\nA --> essais.rien @ (f(1), 0, 0)\n";
	limits.developments = 2;
	EXPECT_EQ(OutcomeAt (placed, {}, limits), "derive");
	limits.developments = 1;
	EXPECT_EQ(OutcomeAt (placed, {}, limits), "limite||7|22");
	// Fonctions integrees : l'axiome seul.
	EXPECT_EQ(OutcomeAt (kTrials + "axiom A\nA --> essais.texte(\"a\", min(1, max(2, sqrt(9))))\n", {}, limits), "derive");
}

// A-6, C-53, [O-10] : a l'instanciation, les appels evalues par les let et les
// require ont leur propre budget, qui ne s'impute pas sur la derivation.
TEST(TEST_cgarchi_shape_grammar_core, let_function_calls_at_instantiation_have_their_own_budget)
{
	EXPECT_EQ(InstantiationLimits ().functionCalls, 10000000u);
	// y = g(1) : 3 appels ; le require : 1 ; total 4.
	const std::string text = kTrials + "param n int 1..5 = 2 \"n\"\n" + kTwoCalls +
	                         "let y = g(1)\nrequire f(y) == 2 : n \"deux\"\naxiom A\nA --> essais.rien\n";
	InstantiationLimits limits;
	DerivationLimits axiomOnly;
	axiomOnly.developments = 1;
	limits.functionCalls = 4;
	EXPECT_EQ(OutcomeUnder (text, limits, axiomOnly), "derive");
	limits.functionCalls = 3;
	EXPECT_EQ(OutcomeUnder (text, limits), "limite||8|9");
	limits.functionCalls = 2;
	EXPECT_EQ(OutcomeUnder (text, limits), "limite||6|19");
	limits.functionCalls = 0;
	EXPECT_EQ(OutcomeUnder (text, limits), "limite||7|9");
}

// ---------------------------------------------------------------------------
// Noyau des expressions, sans chargeur : un appel que ni les fonctions du noyau
// ni le resolveur `Evaluator::call` ne reconnaissent, ou une fonction du noyau
// appelee avec une autre arite que la sienne (min, max : 2 ; floor, round,
// sqrt : 1), est une faute d'evaluation, quel que soit l'arbre recu.
// ---------------------------------------------------------------------------

static_assert (!std::is_default_constructible_v<ExprSyntax>, "la syntaxe des expressions est toujours fournie");
static_assert (!std::is_convertible_v<ExprSyntax::Reserved, ExprSyntax>, "la syntaxe se construit explicitement");
static_assert (std::is_copy_constructible_v<ExprSyntax>, "l'analyseur garde une copie de sa syntaxe");

namespace
{

bool ExpressionWordsOnly (const std::string &s)
{
	return s == "if" || s == "then" || s == "else" || s == "and" || s == "or" || s == "not" || s == "each" ||
	       s == "in";
}

// Initialisee de facon constante, comme la syntaxe du chargeur.
constexpr ExprSyntax kExpressionWordsOnly {&ExpressionWordsOnly};

// Jetons de `name(a0, a1, ...)`, sur la ligne 1.
std::vector<Token> CallTokens (const std::string &name, const std::vector<double> &args)
{
	std::vector<Token> t;
	int column = 1;
	const auto push = [&] (Tok kind, const std::string &text, double number = 0.0) {
		t.push_back (Token {kind, text, number, 1, column});
		column += static_cast<int> (text.size ()) + 1;
	};
	push (Tok::Ident, name);
	push (Tok::Op, "(");
	for (std::size_t i = 0; i < args.size (); ++i)
	{
		if (i != 0)
			push (Tok::Op, ",");
		push (Tok::Number, std::to_string (args[i]), args[i]);
	}
	push (Tok::Op, ")");
	return t;
}

// "valeur" et le nombre rendu, ou "faute <genre>" de l'ExprFault levee.
std::string Evaluated (const Evaluator &ev, const Expr &e)
{
	try
	{
		return "valeur " + std::to_string (ev.Eval (e).number);
	}
	catch (const ExprFault &f)
	{
		return f.GetKind () == ExprFault::Kind::Evaluation ? "faute evaluation" : "faute autre";
	}
}

std::string EvaluatedCall (const std::string &name, const std::vector<double> &args, bool withResolver = false)
{
	const std::vector<Token> tokens = CallTokens (name, args);
	TokenCursor cursor (tokens, 0, tokens.size (), 1);
	const ExprPtr e = ExprParser (cursor, kExpressionWordsOnly).Parse ();
	Evaluator ev;
	if (withResolver)
		ev.call = [] (const Expr &, const Evaluator &) { Value v; v.number = -1.0; return v; };
	return Evaluated (ev, *e);
}

} // namespace

TEST(TEST_cgarchi_shape_grammar_core, the_expression_core_refuses_a_call_it_cannot_resolve)
{
	EXPECT_EQ(EvaluatedCall ("foo", {2.0, 3.0}), "faute evaluation");
	// Le resolveur recoit les appels qui ne sont pas des fonctions du noyau.
	EXPECT_EQ(EvaluatedCall ("foo", {2.0, 3.0}, true), "valeur -1.000000");
	EXPECT_EQ(EvaluatedCall ("max", {2.0, 3.0}, true), "valeur 3.000000");
}

TEST(TEST_cgarchi_shape_grammar_core, the_expression_core_refuses_a_builtin_of_the_wrong_arity)
{
	EXPECT_EQ(EvaluatedCall ("floor", {1.5, 2.0}), "faute evaluation");
	EXPECT_EQ(EvaluatedCall ("round", {1.5, 2.0}), "faute evaluation");
	EXPECT_EQ(EvaluatedCall ("sqrt", {4.0, 9.0}), "faute evaluation");
	EXPECT_EQ(EvaluatedCall ("max", {1.0, 2.0, 3.0}), "faute evaluation");
	EXPECT_EQ(EvaluatedCall ("min", {1.0, 2.0, 3.0}, true), "faute evaluation");
	// Arites admises.
	EXPECT_EQ(EvaluatedCall ("floor", {1.5}), "valeur 1.000000");
	EXPECT_EQ(EvaluatedCall ("round", {1.5}), "valeur 2.000000");
	EXPECT_EQ(EvaluatedCall ("sqrt", {9.0}), "valeur 3.000000");
	EXPECT_EQ(EvaluatedCall ("min", {1.0, 2.0}), "valeur 1.000000");
	EXPECT_EQ(EvaluatedCall ("max", {1.0, 2.0}), "valeur 2.000000");
}

// Un appel a un seul argument de min, de max ou d'un nom inconnu, ou un arbre
// d'appel sans argument : l'evaluation ne lit que les arguments presents.
TEST(TEST_cgarchi_shape_grammar_core, the_expression_core_reads_only_the_arguments_present)
{
	EXPECT_EQ(EvaluatedCall ("foo", {2.0}), "faute evaluation");
	EXPECT_EQ(EvaluatedCall ("min", {1.0}), "faute evaluation");
	EXPECT_EQ(EvaluatedCall ("max", {1.0}, true), "faute evaluation");
	// Un arbre sans argument, que l'analyseur ne produit pas.
	Expr bare;
	bare.kind = Expr::Kind::Call;
	bare.text = "floor";
	bare.line = 1;
	EXPECT_EQ(Evaluated (Evaluator (), bare), "faute evaluation");
}

// Chaque fonction de kCoreFunctions, appelee avec son arite et sans resolveur,
// rend une valeur.
TEST(TEST_cgarchi_shape_grammar_core, every_core_function_has_an_evaluation)
{
	for (const CoreFunction &f : kCoreFunctions)
	{
		EXPECT_EQ(CoreFunctionArity (f.name), f.arity) << f.name;
		EXPECT_EQ(EvaluatedCall (f.name, std::vector<double> (f.arity, 1.0)).rfind ("valeur ", 0), 0u) << f.name;
	}
	EXPECT_EQ(CoreFunctionArity ("foo"), 0u);
}

TEST(TEST_cgarchi_shape_grammar_core, an_expression_syntax_without_reserved_words_is_refused)
{
	EXPECT_THROW(ExprSyntax (nullptr), std::invalid_argument);
}

// Puits : une piece dont une face n'est pas un triangle est refusee sans rien
// ecrire, que ses faces aient toutes la meme arite (coins lus en bloc,
// Mesh::UniformFaceCorners) ou non (face par face) ; MoveInto cede sommets et
// faces au maillage et vide le puits.
TEST(TEST_cgarchi_shape_grammar_core, the_sink_refuses_a_non_triangle_and_moves_its_arrays_into_a_mesh)
{
	const std::vector<float> square {0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 1.f, 1.f, 0.f, 0.f, 1.f, 0.f, 0.5f, 2.f, 0.f};
	unsigned arity = 0;

	Mesh quads;
	ASSERT_EQ(quads.SetVertices (square), 0);
	unsigned quad[4] = {0, 1, 2, 3};
	quads.SetFaces (1, 4, quad);
	ASSERT_EQ(quads.GetNFaces (), 1u);
	ASSERT_NE(quads.UniformFaceCorners (arity), nullptr);
	ASSERT_EQ(arity, 4u);

	Mesh mixed;
	ASSERT_EQ(mixed.SetVertices (square), 0);
	ASSERT_GE(mixed.SetTriangleFaces ({0, 1, 4, 0, 1, 2}), 0);
	ASSERT_GE(mixed.SetFace (1, 0, 1, 2, 3), 0);
	ASSERT_EQ(mixed.UniformFaceCorners (arity), nullptr);
	ASSERT_EQ(mixed.GetFaceNVertices (0), 3);
	ASSERT_EQ(mixed.GetFaceNVertices (1), 4);

	const std::unique_ptr<Mesh> triangles = TriangleMesh (square, {0, 1, 2, 0, 2, 3, 3, 2, 4});
	ASSERT_NE(triangles->UniformFaceCorners (arity), nullptr);
	ASSERT_EQ(arity, 3u);

	MeshSink sink;
	sink.Append (*triangles, {}, "essai.triangles", {});
	EXPECT_THROW(sink.Append (quads, {}, "essai.quads", {}), std::logic_error);
	EXPECT_THROW(sink.Append (mixed, {}, "essai.mixte", {}), std::logic_error);
	sink.Append (*triangles, {1.0, 0.0, 0.0}, "essai.triangles", {});
	ASSERT_EQ(sink.Parts ().size (), 2u);
	ASSERT_EQ(sink.VertexCount (), 10u);
	const std::vector<unsigned> expectedFaces {0, 1, 2, 0, 2, 3, 3, 2, 4, 5, 6, 7, 5, 7, 8, 8, 7, 9};
	EXPECT_EQ(sink.Faces (), expectedFaces);

	const std::vector<float> vertices = sink.Vertices ();
	Mesh moved;
	sink.MoveInto (moved);
	EXPECT_EQ(moved.GetVertices (), vertices);
	ASSERT_EQ(moved.GetNFaces (), 6u);
	for (unsigned f = 0; f < 6; ++f)
		for (unsigned k = 0; k < 3; ++k)
			EXPECT_EQ(static_cast<unsigned> (moved.GetFaceVertex (f, k)), expectedFaces[3 * f + k]) << f << " " << k;
	EXPECT_EQ(sink.VertexCount (), 0u);
	EXPECT_EQ(sink.FaceCount (), 0u);
	EXPECT_TRUE(sink.Parts ().empty ());
}

// Puits, voie face par face : une piece toute en triangles, mais stockee en
// arite mixte (Mesh::SetFace apres un quadrilatere : UniformFaceCorners rend
// nullptr), est acceptee, et ecrit les memes sommets et faces que la meme
// piece stockee en arite uniforme (coins lus en bloc).
TEST(TEST_cgarchi_shape_grammar_core, the_sink_accepts_triangles_stored_with_mixed_arity_like_uniform_ones)
{
	const std::vector<float> square {0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 1.f, 1.f, 0.f, 0.f, 1.f, 0.f, 0.5f, 2.f, 0.f};
	const std::vector<unsigned> corners {0, 1, 2, 0, 2, 3, 3, 2, 4};
	unsigned arity = 0;

	const std::unique_ptr<Mesh> uniform = TriangleMesh (square, corners);
	ASSERT_NE(uniform->UniformFaceCorners (arity), nullptr);
	ASSERT_EQ(arity, 3u);

	Mesh mixed;
	ASSERT_EQ(mixed.SetVertices (square), 0);
	ASSERT_GE(mixed.SetTriangleFaces ({0, 1, 2, 4, 4, 4, 3, 2, 4}), 0);
	ASSERT_GE(mixed.SetFace (1, 0, 1, 2, 3), 0);
	ASSERT_GE(mixed.SetFace (1, 0, 2, 3), 0);
	ASSERT_EQ(mixed.UniformFaceCorners (arity), nullptr);
	ASSERT_EQ(mixed.GetNFaces (), 3u);
	for (unsigned f = 0; f < 3; ++f)
	{
		ASSERT_EQ(mixed.GetFaceNVertices (f), 3) << f;
		for (unsigned k = 0; k < 3; ++k)
			ASSERT_EQ(static_cast<unsigned> (mixed.GetFaceVertex (f, k)), corners[3 * f + k]) << f << " " << k;
	}

	const Translation t {0.25, -1.0, 3.0};
	MeshSink fast, slow;
	fast.Append (*uniform, {}, "essai.uniforme", {});
	slow.Append (*uniform, {}, "essai.uniforme", {});
	fast.Append (*uniform, t, "essai.uniforme", {});
	ASSERT_NO_THROW(slow.Append (mixed, t, "essai.mixte", {}));
	EXPECT_EQ(slow.Vertices (), fast.Vertices ());
	EXPECT_EQ(slow.Faces (), fast.Faces ());
	ASSERT_EQ(slow.Parts ().size (), 2u);
	EXPECT_EQ(slow.Parts ()[1].firstVertex, 5u);
	EXPECT_EQ(slow.Parts ()[1].faceCount, 3u);
}

// MoveInto exige un maillage sans sommet ni face : sur un maillage qui a des
// sommets, ou des faces, il leve std::logic_error sans rien changer ni au
// maillage ni au puits ; le puits se cede ensuite a un maillage neuf.
TEST(TEST_cgarchi_shape_grammar_core, the_sink_moves_into_an_empty_mesh_only)
{
	const std::vector<float> square {0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 1.f, 1.f, 0.f, 0.f, 1.f, 0.f};
	MeshSink sink;
	sink.Append (*TriangleMesh (square, {0, 1, 2, 0, 2, 3}), {}, "essai.triangles", {});
	const std::vector<float> vertices = sink.Vertices ();
	const std::vector<unsigned> faces = sink.Faces ();

	Mesh withVertices;
	ASSERT_EQ(withVertices.SetVertices (std::vector<float> {5.f, 6.f, 7.f}), 0);
	ASSERT_EQ(withVertices.GetNFaces (), 0u);
	EXPECT_THROW(sink.MoveInto (withVertices), std::logic_error);
	EXPECT_EQ(withVertices.GetVertices (), (std::vector<float> {5.f, 6.f, 7.f}));

	Mesh withFaces;
	withFaces.SetNFaces (1);
	ASSERT_EQ(withFaces.GetNVertices (), 0u);
	ASSERT_EQ(withFaces.GetNFaces (), 1u);
	EXPECT_THROW(sink.MoveInto (withFaces), std::logic_error);
	EXPECT_EQ(withFaces.GetNFaces (), 1u);

	EXPECT_EQ(sink.Vertices (), vertices);
	EXPECT_EQ(sink.Faces (), faces);
	EXPECT_EQ(sink.Parts ().size (), 1u);

	Mesh fresh;
	sink.MoveInto (fresh);
	EXPECT_EQ(fresh.GetVertices (), vertices);
	EXPECT_EQ(fresh.GetNFaces (), 2u);
	EXPECT_EQ(sink.VertexCount (), 0u);
	EXPECT_TRUE(sink.Parts ().empty ());
}
