// Noyau des grammaires de formes : objets de bibliotheque [A-8] et formes
// declarees des arguments nommes [A-9] (specification
// src/cgarchi/docs/temple_grammar_language.md, paragraphes 5, 8.3, 9, exemple
// E14), sur la bibliotheque de test `objets` (tu_cgarchi_shape_grammar_libraries.h).

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/shape_grammar_core.h>

#include "tu_cgarchi_shape_grammar_libraries.h"

using namespace cgarchi::shape_grammar;

namespace
{

// "categorie|sujet|ligne" de la faute de chargement, d'instanciation ou de
// derivation, "logic_error" pour une faute de bibliotheque, ou "derive" ; sur
// les bibliotheques de test, sauf `registry` donne.
std::string Outcome (const std::string &text, MeshSink *sink = nullptr, std::shared_ptr<const LibraryRegistry> registry = nullptr)
{
	MeshSink local;
	try
	{
		Derive (Instantiate (LoadGrammar (text, "essai.grammar", registry ? registry : shape_grammar_test::TestLibraries ()), {}),
		        sink ? *sink : local);
	}
	catch (const GrammarError &e)
	{
		return std::string (CategoryId (e.Category ())) + "|" + e.Subject () + "|" + std::to_string (e.Line ());
	}
	catch (const std::invalid_argument &)
	{
		return "invalid_argument";
	}
	catch (const std::logic_error &)
	{
		return "logic_error";
	}
	return "derive";
}

const std::string kHead = "grammar essai/v2\nuses objets\nuses boites\nuses essais\naxiom A\n";   // lignes 1 a 5

// E14 : socle l. 7 a 9, pile l. 10 ; `pile` remplace l'appel de la l. 10.
std::string E14 (const std::string &pile)
{
	return kHead +
	       "A --> {\n"
	       "    objets.socle {\n"
	       "        cote = 2 m\n"
	       "    } -> s\n"
	       "    " + pile + "\n"
	       "}\n";
}

bool Refused (LibraryDeclaration l)
{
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
}

} // namespace

// ---------------------------------------------------------------------------
// [A-8] : derivation
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_shape_grammar_objects, an_object_bound_by_an_anchor_reaches_a_terminal)
{
	MeshSink sink;
	ASSERT_EQ(Outcome (E14 ("objets.pile(s, 2)"), &sink), "derive");
	ASSERT_EQ(sink.Parts ().size (), 2u);
	const std::vector<float> lower = shape_grammar_test::BoxVertices (2.0f);
	ASSERT_EQ(sink.Vertices ().size (), 2 * lower.size ());
	for (std::size_t i = 0; i < lower.size (); ++i)
	{
		EXPECT_EQ(sink.Vertices ()[i], lower[i]) << i;
		EXPECT_EQ(sink.Vertices ()[lower.size () + i], lower[i] + (i % 3 == 2 ? 2.0f : 0.0f)) << i;
	}
}

TEST(TEST_cgarchi_shape_grammar_objects, a_sequence_element_carries_an_object_in_its_payload)
{
	MeshSink sink;
	ASSERT_EQ(Outcome (E14 ("each p in objets.rangs(s) : objets.poser(p) @ p"), &sink), "derive");
	ASSERT_EQ(sink.Parts ().size (), 2u);
	EXPECT_EQ(sink.Vertices ()[3], 2.0f);    // premiere boite, sommet (c, 0, 0)
	EXPECT_EQ(sink.Vertices ()[24 + 0], 2.0f);   // seconde boite placee en (2, 0, 0)
	EXPECT_EQ(sink.Vertices ()[24 + 3], 4.0f);
}

TEST(TEST_cgarchi_shape_grammar_objects, an_object_read_before_its_binding_is_an_absent_anchor)
{
	const std::string swapped = kHead +
	                            "A --> {\n"
	                            "    objets.pile(s, 2)\n"
	                            "    objets.socle {\n"
	                            "        cote = 2 m\n"
	                            "    } -> s\n"
	                            "}\n";
	EXPECT_EQ(Outcome (swapped), "ancre-absente|s|7");
}

// ---------------------------------------------------------------------------
// [A-8] : chargement
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_shape_grammar_objects, an_object_operand_is_a_type_fault)
{
	// Argument objet : un nom d'ancre nu, rien d'autre.
	EXPECT_EQ(Outcome (E14 ("objets.pile(s + 1, 2)")), "type|objets.pile|10");
	// Ailleurs, l'operateur refuse le genre objet.
	EXPECT_EQ(Outcome (E14 ("boites.boite {\n        cote = s + 1 m\n    }")), "type||11");
}

TEST(TEST_cgarchi_shape_grammar_objects, a_number_where_an_object_is_expected_is_a_type_fault)
{
	EXPECT_EQ(Outcome (E14 ("objets.pile(2, 2)")), "type|objets.pile|10");
}

TEST(TEST_cgarchi_shape_grammar_objects, an_object_of_another_type_is_a_type_fault)
{
	const std::string text = kHead +
	                         "A --> {\n"
	                         "    objets.marque -> mq\n"
	                         "    objets.pile(mq, 2)\n"
	                         "}\n";
	EXPECT_EQ(Outcome (text), "type|objets.pile|8");
}

// Les types d'objet sont locaux a une bibliotheque : `autres` est une copie de
// `objets` sous un autre prefixe, son `socle` n'est pas celui d'`objets`.
TEST(TEST_cgarchi_shape_grammar_objects, an_object_of_another_library_is_a_type_fault)
{
	auto registry = std::make_shared<LibraryRegistry> ();
	registry->Add (shape_grammar_test::Objects (nullptr));
	LibraryDeclaration other = shape_grammar_test::Objects (nullptr);
	other.name = "autres";
	registry->Add (std::move (other));
	const auto text = [] (const std::string &pile) {
		return "grammar essai/v2\n"
		       "uses objets\n"
		       "uses autres\n"
		       "axiom A\n"
		       "A --> {\n"
		       "    autres.socle {\n"
		       "        cote = 2 m\n"
		       "    } -> s\n"
		       "    " + pile + "(s, 2)\n"
		       "}\n";
	};
	EXPECT_EQ(Outcome (text ("objets.pile"), nullptr, registry), "type|objets.pile|9");
	EXPECT_EQ(Outcome (text ("autres.pile"), nullptr, registry), "derive");
}

TEST(TEST_cgarchi_shape_grammar_objects, an_object_as_a_frame_argument_is_a_type_fault)
{
	EXPECT_EQ(Outcome (E14 ("objets.poser(s)")), "type|objets.poser|10");
}

namespace
{

// what () d'une faute de chargement ou de derivation, vide sans faute.
std::string Motif (const std::string &text)
{
	MeshSink sink;
	try
	{
		Derive (Instantiate (LoadGrammar (text, "essai.grammar", shape_grammar_test::TestLibraries ()), {}), sink);
	}
	catch (const GrammarError &e)
	{
		return e.what ();
	}
	return "";
}

} // namespace

// Un objet n'est pas un repere : refus de genre (C-56, C-69), comme hors
// d'un argument positionnel de terminal.
TEST(TEST_cgarchi_shape_grammar_objects, an_object_as_a_placement_frame_is_refused)
{
	const std::string text = E14 ("objets.pile(s, 1) @ s");
	EXPECT_EQ(Outcome (text), "type|s|10");
	EXPECT_NE(Motif (text).find ("'@ s' : repere de genre frame attendu (lu objet)"), std::string::npos) << Motif (text);
}

// Une ancre sans objet n'est ni un repere ni un objet : nom inconnu.
TEST(TEST_cgarchi_shape_grammar_objects, an_anchor_without_object_as_a_placement_frame_is_unknown)
{
	const std::string text = kHead +
	                         "A --> {\n"
	                         "    boites.boite {\n"
	                         "        cote = 1 m\n"
	                         "    } -> b\n"
	                         "    boites.boite {\n"
	                         "        cote = 1 m\n"
	                         "    } @ b\n"
	                         "}\n";
	EXPECT_EQ(Outcome (text), "nom-inconnu|b|12");
	EXPECT_NE(Motif (text).find ("repere inconnu 'b'"), std::string::npos) << Motif (text);
}

// Une expression de genre objet qui n'est pas un nom d'ancre nu : l'objet
// argument est toujours designe par son ancre.
TEST(TEST_cgarchi_shape_grammar_objects, a_conditional_object_argument_is_a_type_fault)
{
	EXPECT_EQ(Outcome (E14 ("objets.pile(if 1 then s else s, 2)")), "type|objets.pile|10");
}

TEST(TEST_cgarchi_shape_grammar_objects, binding_sites_of_different_object_types_are_a_type_fault)
{
	const std::string text = kHead +
	                         "A --> B C\n"
	                         "B --> objets.socle {\n"
	                         "    cote = 2 m\n"
	                         "} -> s\n"
	                         "C : 0 --> objets.marque -> s\n";
	EXPECT_EQ(Outcome (text), "type|s|10");
	const std::string withoutObject = kHead +
	                                  "A --> B C\n"
	                                  "B --> objets.socle {\n"
	                                  "    cote = 2 m\n"
	                                  "} -> s\n"
	                                  "C : 0 --> essais.rien -> s\n";
	EXPECT_EQ(Outcome (withoutObject), "type|s|10");
}

TEST(TEST_cgarchi_shape_grammar_objects, an_anchor_without_object_read_as_an_object_is_unknown)
{
	const std::string text = kHead +
	                         "A --> {\n"
	                         "    boites.boite {\n"
	                         "        cote = 1 m\n"
	                         "    } -> b\n"
	                         "    objets.pile(b, 1)\n"
	                         "}\n";
	EXPECT_EQ(Outcome (text), "nom-inconnu|b|10");
}

TEST(TEST_cgarchi_shape_grammar_objects, an_object_in_a_named_argument_is_a_type_fault)
{
	EXPECT_EQ(Outcome (E14 ("boites.boite {\n        cote = s m\n    }")), "type|cote|11");
}

TEST(TEST_cgarchi_shape_grammar_objects, objects_are_not_compared)
{
	const std::string text = kHead +
	                         "A --> {\n"
	                         "    objets.socle {\n"
	                         "        cote = 2 m\n"
	                         "    } -> s\n"
	                         "    B\n"
	                         "}\n"
	                         "B : s == s --> objets.pile(s, 1)\n";
	EXPECT_EQ(Outcome (text), "type||12");
}

// ---------------------------------------------------------------------------
// [A-8] : fautes de bibliotheque (C-55)
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_shape_grammar_objects, a_declared_object_that_is_not_given_is_a_library_fault)
{
	EXPECT_EQ(Outcome (kHead + "A --> objets.fantome\n"), "logic_error");
}

TEST(TEST_cgarchi_shape_grammar_objects, an_object_given_without_a_declared_type_is_a_library_fault)
{
	EXPECT_EQ(Outcome (kHead + "A --> objets.bavard\n"), "logic_error");
}

TEST(TEST_cgarchi_shape_grammar_objects, an_object_given_twice_is_a_library_fault)
{
	EXPECT_EQ(Outcome (kHead + "A --> objets.double\n"), "logic_error");
}

TEST(TEST_cgarchi_shape_grammar_objects, an_empty_object_is_a_library_fault)
{
	EXPECT_EQ(Outcome (kHead + "A --> objets.vide\n"), "logic_error");
}

// ---------------------------------------------------------------------------
// [A-8], [A-9] : declarations refusees par le registre (C-54, C-57)
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_shape_grammar_objects, the_registry_admits_the_object_library)
{
	EXPECT_FALSE(Refused (shape_grammar_test::Objects (nullptr)));
}

TEST(TEST_cgarchi_shape_grammar_objects, the_registry_refuses_an_object_on_a_sequence_terminal)
{
	LibraryDeclaration l = shape_grammar_test::Objects (nullptr);
	for (TerminalDeclaration &t : l.terminals)
		if (t.name == "rangs") t.object = "socle";
	EXPECT_TRUE(Refused (l));
}

TEST(TEST_cgarchi_shape_grammar_objects, the_registry_refuses_an_invalid_object_type_name)
{
	LibraryDeclaration l = shape_grammar_test::Objects (nullptr);
	for (TerminalDeclaration &t : l.terminals)
		if (t.name == "marque") t.object = "for";
	EXPECT_TRUE(Refused (l));
}

TEST(TEST_cgarchi_shape_grammar_objects, the_registry_refuses_an_object_argument_of_a_type_no_terminal_gives)
{
	LibraryDeclaration l = shape_grammar_test::Objects (nullptr);
	for (TerminalDeclaration &t : l.terminals)
		if (t.name == "pile") t.positional[0] = ObjectParameter ("colonne");
	EXPECT_TRUE(Refused (l));
	for (TerminalDeclaration &t : l.terminals)
		if (t.name == "pile") t.positional[0] = PositionalParameter (Genre::Object);
	EXPECT_TRUE(Refused (l));
}

TEST(TEST_cgarchi_shape_grammar_objects, the_registry_refuses_a_type_on_an_argument_that_is_not_an_object)
{
	LibraryDeclaration l = shape_grammar_test::Objects (nullptr);
	for (TerminalDeclaration &t : l.terminals)
		if (t.name == "pile") t.positional[1] = PositionalParameter (Genre::Num, "socle");
	EXPECT_TRUE(Refused (l));
}

TEST(TEST_cgarchi_shape_grammar_objects, the_registry_refuses_a_key_without_form_or_with_a_repeated_form)
{
	LibraryDeclaration l = shape_grammar_test::Objects (nullptr);
	for (TerminalDeclaration &t : l.terminals)
		if (t.name == "socle") t.named[0].forms = {};
	EXPECT_TRUE(Refused (l));
	for (TerminalDeclaration &t : l.terminals)
		if (t.name == "socle") t.named[0].forms = {ArgumentForm::Expr, ArgumentForm::Expr};
	EXPECT_TRUE(Refused (l));
}

// ---------------------------------------------------------------------------
// [A-9] : forme non admise, au chargement
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_shape_grammar_objects, a_form_that_the_key_does_not_admit_is_a_type_fault)
{
	const std::string head = kHead + "A --> essais.piece {\n    cote = 1 m\n";   // cle suivante l. 8
	EXPECT_EQ(Outcome (head + "    divisions = 1 m\n}\n"), "type|divisions|8");
	EXPECT_EQ(Outcome (head + "    section = manquant m\n}\n"), "type|section|8");
	EXPECT_EQ(Outcome (head + "    absent = serie [1] kinds [\"a\"] m\n}\n"), "type|absent|8");
	EXPECT_EQ(Outcome (head + "    divisions = polygone u [0, 1, 1] h [0, 0, 1] m\n}\n"), "type|divisions|8");
	EXPECT_EQ(Outcome (kHead + "A --> objets.socle {\n    cote = manquant m\n}\n"), "type|cote|7");
}

TEST(TEST_cgarchi_shape_grammar_objects, every_admitted_form_loads)
{
	const std::string text = kHead +
	                         "A --> essais.piece {\n"
	                         "    cote = manquant m\n"
	                         "    divisions = serie [1] kinds [\"a\"] m\n"
	                         "    section = polygone u [0, 1, 1] h [0, 0, 1] m\n"
	                         "    compte = 2 1\n"
	                         "    absent = manquant m\n"
	                         "}\n";
	EXPECT_EQ(Outcome (text), "primitive|essais.piece|6");   // cote manquant : refus de la primitive, apres le chargement
}
