// Tholos, jalon H7 : forme au catalogue (ParameterizedTholos, shape.classical.tholos)
// (src/cgarchi/docs/tholos_grammar_feasibility.md, paragraphe 5 ;
// tholos_grammar_implementation.md, par. 12 ; conventions TH-31 a TH-33).
//
//   entree du catalogue classique, surface des parametres (noms, types,
//       bornes, defauts, choix) ;
//   derivation aux defauts : sommets et faces de `cgarchi-cli grammar
//       tholos/v2` au bit pres, pour les deux types et les deux ordres ;
//   traduction des reglages : plus court texte "%.<p>g" qui redonne le float
//       (TH-32), bornes dans le domaine de la grammaire ;
//   chaque parametre atteint la derivation (pieces, faces, cotes predites) ;
//   refus de la grammaire et exceptions : maillage vide et LastError nomme ;
//   reglages hors bornes ramenes en place, reels non finis a leur defaut.
//
// Le test DISABLED_ ecrit, dans le repertoire courant, le GLB de la chaine de
// la CLI (x1000, BuildCreaseSplitMesh, export_glb_bytes) pour l'enveloppe aux
// defauts : instrument de la comparaison des md5 avec `cgarchi-cli`.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_parametric_catalog.h>
#include <cgarchi/parameterized_tholos.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_tholos.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_crease_normals.h"
#include "../src/cgmesh/mesh_io.h"
#include "../src/cgmesh/parametric_catalog.h"

namespace sg = cgarchi::shape_grammar;
using Tholos = cgarchi::ParameterizedTholos;

namespace
{

constexpr double kD = 0.444;   // d par defaut, metres

struct Arrays
{
	std::vector<float> vertices;
	std::vector<unsigned> faces;
	std::size_t pieces = 0;
};

// Derivation de la CLI : `cgarchi-cli grammar tholos/v2 --param ...`
// (cgarchi-cli/main.cpp, CmdGrammar), parametres donnes seuls.
Arrays CliDerivation (const sg::GrammarParameters &params)
{
	sg::MeshSink sink;
	sg::Derive (sg::Instantiate (sg::TholosGrammar (), params), sink);
	return {sink.Vertices (), sink.Faces (), sink.Parts ().size ()};
}

Arrays ArraysOf (const Tholos &tholos)
{
	Mesh *mesh = const_cast<Tholos &> (tholos).GetMesh ();
	if (!mesh)
		return {};
	return {mesh->GetVertices (), mesh->GetTriangles (), tholos.PieceCount ()};
}

double MaxCoordinate (const Tholos &tholos, int axis)
{
	const std::vector<float> &v = const_cast<Tholos &> (tholos).GetMesh ()->GetVertices ();
	double m = -std::numeric_limits<double>::infinity ();
	for (std::size_t i = static_cast<std::size_t> (axis); i < v.size (); i += 3)
		m = std::max (m, static_cast<double> (v[i]));
	return m;
}

double MinCoordinate (const Tholos &tholos, int axis)
{
	const std::vector<float> &v = const_cast<Tholos &> (tholos).GetMesh ()->GetVertices ();
	double m = std::numeric_limits<double>::infinity ();
	for (std::size_t i = static_cast<std::size_t> (axis); i < v.size (); i += 3)
		m = std::min (m, static_cast<double> (v[i]));
	return m;
}

Tholos::Settings Configuration (int type, int order)
{
	Tholos::Settings s;
	s.type = type;
	s.order = order;
	return s;
}

void Derive (Tholos &tholos, const Tholos::Settings &s)
{
	tholos.SetSettings (s);
	tholos.Regenerate ();
}

std::size_t FaceCount (Tholos &tholos)
{
	return tholos.GetMesh () ? tholos.GetMesh ()->GetNFaces () : 0u;
}

// GLB de la chaine de la CLI : maillage neuf (sommets, faces), x1000, aretes
// vives dedoublees, export_glb_bytes.
std::string CliGlb (const Arrays &a)
{
	Mesh mesh;
	std::vector<unsigned> faces = a.faces;
	mesh.SetVertices (static_cast<unsigned> (a.vertices.size () / 3), a.vertices.data ());
	mesh.SetFaces (static_cast<unsigned> (faces.size () / 3), 3, faces.data ());
	mesh.scale (1000.0f);
	return MeshIO::export_glb_bytes (BuildCreaseSplitMesh (mesh, kDefaultCreaseAngleDeg));
}

} // namespace

// Derniere entree du catalogue classique ; douze parametres, ceux de tholos/v2,
// de memes domaines et de memes defauts.
TEST (TEST_cgarchi_tholos_catalog, the_catalogue_entry_and_its_parameter_surface)
{
	const std::vector<ParametricShapeEntry> &classic = cgarchi::ClassicalParametricShapes ();
	ASSERT_FALSE (classic.empty ());
	const ParametricShapeEntry &entry = classic.back ();
	EXPECT_STREQ (entry.id, "shape.classical.tholos");
	EXPECT_STREQ (entry.name, "Tholos");
	EXPECT_STREQ (entry.category, "classical");
	std::unique_ptr<IParameterized> made = entry.make ();
	ASSERT_NE (made, nullptr);
	auto *tholos = dynamic_cast<Tholos *> (made.get ());
	ASSERT_NE (tholos, nullptr);
	EXPECT_EQ (tholos->GetName (), "Tholos");
	EXPECT_TRUE (tholos->LastError ().empty ()) << tholos->LastError ();
	EXPECT_EQ (FaceCount (*tholos), 422304u);
	EXPECT_EQ (tholos->PieceCount (), 23u);

	struct Pinned
	{
		const char *name;
		Parameter::Type type;
		std::vector<std::string> choices;
		double min, max, value;
	};
	const std::vector<Pinned> pinned = {
		{"Type", Parameter::ENUM, {"Monopteros", "Peripteros"}, 0, 0, 0},
		{"Order", Parameter::ENUM, {"Ionic", "Corinthian"}, 0, 0, 0},
		{"Diameter", Parameter::FLOAT, {}, 0.1f, 3.f, 0.444f},
		{"Columns", Parameter::INT, {}, 0, 64, 0},
		{"Steps", Parameter::INT, {}, 0, 6, 2},
		{"Tread", Parameter::FLOAT, {}, 0.f, 3.f, 0.f},
		{"Segments", Parameter::INT, {}, 64, 4096, 384},
		{"Frieze", Parameter::ENUM, {"Plain", "Sculpted"}, 0, 0, 0},
		{"Roof", Parameter::ENUM, {"Dome", "Conical"}, 0, 0, 0},
		{"Dome reference", Parameter::ENUM, {"Stylobate", "Steps included"}, 0, 0, 0},
		{"Pedestals", Parameter::ENUM, {"None", "Separate"}, 0, 0, 0},
		{"Materials", Parameter::ENUM, {"Yes", "No"}, 0, 0, 1},
	};
	const std::vector<Parameter> parameters = tholos->GetParameters ();
	ASSERT_EQ (parameters.size (), pinned.size ());
	for (std::size_t i = 0; i < pinned.size (); ++i)
	{
		SCOPED_TRACE (pinned[i].name);
		const Parameter &p = parameters[i];
		EXPECT_EQ (p.GetName (), pinned[i].name);
		EXPECT_EQ (p.Id (), pinned[i].name);
		ASSERT_EQ (p.GetType (), pinned[i].type);
		switch (p.GetType ())
		{
		case Parameter::ENUM:
			EXPECT_EQ (p.GetChoices (), pinned[i].choices);
			EXPECT_EQ (p.GetInt (), static_cast<int> (pinned[i].value));
			break;
		case Parameter::INT:
			EXPECT_EQ (p.GetMinInt (), static_cast<int> (pinned[i].min));
			EXPECT_EQ (p.GetMaxInt (), static_cast<int> (pinned[i].max));
			EXPECT_EQ (p.GetInt (), static_cast<int> (pinned[i].value));
			break;
		case Parameter::FLOAT:
			EXPECT_EQ (p.GetMinFloat (), static_cast<float> (pinned[i].min));
			EXPECT_EQ (p.GetMaxFloat (), static_cast<float> (pinned[i].max));
			EXPECT_EQ (p.GetFloat (), static_cast<float> (pinned[i].value));
			break;
		default:
			ADD_FAILURE () << "type inattendu";
		}
	}
}

// Aux reglages par defaut, pour chaque type et chaque ordre : sommets et faces
// de la derivation de la CLI (type et ordre donnes seuls), au bit pres ; d'ou
// le meme GLB par la meme chaine (DISABLED_ ci-dessous, md5).
TEST (TEST_cgarchi_tholos_catalog, defaults_derive_the_mesh_of_the_cli_bit_for_bit)
{
	struct Case
	{
		int type, order;
		const char *typeText, *orderText;
		std::size_t pieces, faces;
	};
	const Case cases[] = {
		{0, 0, "monoptere", "ionique", 23, 422304},
		{0, 1, "monoptere", "corinthien", 23, 414240},
		{1, 0, "periptere", "ionique", 31, 554264},
		{1, 1, "periptere", "corinthien", 31, 540824},
	};
	Tholos tholos;
	for (const Case &c : cases)
	{
		SCOPED_TRACE (std::string (c.typeText) + " " + c.orderText);
		Derive (tholos, Configuration (c.type, c.order));
		ASSERT_TRUE (tholos.LastError ().empty ()) << tholos.LastError ();
		const Arrays wrapped = ArraysOf (tholos);
		const Arrays cli = CliDerivation ({{"type", c.typeText}, {"ordre", c.orderText}});
		EXPECT_EQ (wrapped.pieces, c.pieces);
		EXPECT_EQ (cli.pieces, c.pieces);
		EXPECT_EQ (wrapped.faces.size (), 3 * c.faces);
		ASSERT_EQ (wrapped.vertices.size (), cli.vertices.size ());
		ASSERT_EQ (wrapped.faces.size (), cli.faces.size ());
		EXPECT_EQ (std::memcmp (wrapped.vertices.data (), cli.vertices.data (), wrapped.vertices.size () * sizeof (float)), 0);
		EXPECT_EQ (wrapped.faces, cli.faces);
	}
}

// Chaque reel est ecrit par le plus court texte "%.<p>g" qui redonne son
// float : le defaut de d est le texte de la grammaire, "0.444" (TH-32).
TEST (TEST_cgarchi_tholos_catalog, settings_are_written_as_the_shortest_text_of_their_float)
{
	const sg::GrammarParameters expected = {
		{"type", "monoptere"}, {"ordre", "ionique"}, {"d", "0.444"}, {"colonnes", "0"},
		{"marches", "2"}, {"giron", "0"}, {"segments", "384"}, {"frise", "lisse"},
		{"toiture", "coupole"}, {"referenceCoupole", "stylobate"}, {"piedestaux", "aucun"},
		{"materiaux", "non"},
	};
	EXPECT_EQ (cgarchi::TholosGrammarParameters (Tholos::Settings {}), expected);

	Tholos::Settings other;
	other.type = 1;
	other.order = 1;
	other.diameter = 1.f;
	other.columns = 8;
	other.steps = 0;
	other.tread = 0.5f;
	other.segments = 64;
	other.frieze = 1;
	other.roof = 1;
	other.domeReference = 1;
	other.pedestals = 1;
	other.materials = 0;
	const sg::GrammarParameters written = {
		{"type", "periptere"}, {"ordre", "corinthien"}, {"d", "1"}, {"colonnes", "8"},
		{"marches", "0"}, {"giron", "0.5"}, {"segments", "64"}, {"frise", "sculptee"},
		{"toiture", "conique"}, {"referenceCoupole", "marches"}, {"piedestaux", "separes"},
		{"materiaux", "oui"},
	};
	EXPECT_EQ (cgarchi::TholosGrammarParameters (other), written);

	EXPECT_EQ (cgarchi::ShortestFloatText (0.444f), "0.444");
	EXPECT_EQ (cgarchi::ShortestFloatText (0.1f), "0.1");
	EXPECT_EQ (cgarchi::ShortestFloatText (3.f), "3");
	EXPECT_EQ (cgarchi::ShortestFloatText (0.f), "0");

	// Relu en float : la meme valeur ; avec un chiffre de moins : une autre.
	const float samples[] = {0.444f, 0.1f, 3.f, 1.f / 3.f, 10.f / 9.f, 5.f / 3.f, 2.9999998f,
	                         std::nextafter (0.1f, 1.f), 0.123456789f, 1e-5f};
	for (float f : samples)
	{
		const std::string text = cgarchi::ShortestFloatText (f);
		SCOPED_TRACE (text);
		EXPECT_EQ (std::strtof (text.c_str (), nullptr), f);
		EXPECT_EQ (static_cast<float> (std::strtod (text.c_str (), nullptr)), f);
		int digits = 0;
		for (char ch : text.substr (0, text.find ('e')))
			digits += (ch >= '0' && ch <= '9') ? 1 : 0;
		ASSERT_GE (digits, 1);
		char shorter[32];
		int precision = 1;
		for (; precision <= 9; ++precision)
		{
			std::snprintf (shorter, sizeof shorter, "%.*g", precision, static_cast<double> (f));
			if (text == shorter)
				break;
		}
		ASSERT_LE (precision, 9);
		if (precision > 1)
		{
			std::snprintf (shorter, sizeof shorter, "%.*g", precision - 1, static_cast<double> (f));
			EXPECT_NE (std::strtof (shorter, nullptr), f) << shorter;
		}
	}

	// Plus court "%.<p>g", pas toujours plus court decimal : pour ces puissances
	// de 2, ecart aux voisins dissymetrique, le texte a 8 chiffres arrondi au
	// plus proche ne relit pas le float, un autre decimal a 8 chiffres le relit
	// (TH-32).
	const struct
	{
		int exponent;
		const char *nine;
		const char *eight;
	} powers[] = {
		{-96, "1.26217745e-29", "1.2621775e-29"},
		{87, "1.54742505e+26", "1.5474251e+26"},
		{90, "1.23794004e+27", "1.2379401e+27"},
	};
	for (const auto &p : powers)
	{
		const float f = std::ldexp (1.f, p.exponent);
		SCOPED_TRACE (p.nine);
		EXPECT_EQ (cgarchi::ShortestFloatText (f), p.nine);
		EXPECT_EQ (std::strtof (p.eight, nullptr), f);
	}
}

// Les bornes de chaque reglage, les autres au defaut, sont dans le domaine de
// la grammaire et passent ses contraintes : Instantiate ne leve pas.
TEST (TEST_cgarchi_tholos_catalog, every_bound_is_in_the_domain_of_the_grammar)
{
	std::vector<Tholos::Settings> bounds;
	const auto with = [&bounds] (auto edit) {
		Tholos::Settings s;
		edit (s);
		bounds.push_back (s);
	};
	for (int v : {0, 1})
	{
		with ([v] (Tholos::Settings &s) { s.type = v; });
		with ([v] (Tholos::Settings &s) { s.order = v; });
		with ([v] (Tholos::Settings &s) { s.frieze = v; });
		with ([v] (Tholos::Settings &s) { s.roof = v; });
		with ([v] (Tholos::Settings &s) { s.domeReference = v; });
		with ([v] (Tholos::Settings &s) { s.pedestals = v; });
	}
	with ([] (Tholos::Settings &s) { s.diameter = Tholos::kDiameterMin; });
	with ([] (Tholos::Settings &s) { s.diameter = Tholos::kDiameterMax; });
	with ([] (Tholos::Settings &s) { s.columns = Tholos::kColumnsMin; });
	with ([] (Tholos::Settings &s) { s.columns = Tholos::kColumnsMax; });
	with ([] (Tholos::Settings &s) { s.steps = Tholos::kStepsMin; });
	with ([] (Tholos::Settings &s) { s.steps = Tholos::kStepsMax; });
	with ([] (Tholos::Settings &s) { s.tread = Tholos::kTreadMin; });
	with ([] (Tholos::Settings &s) { s.tread = Tholos::kTreadMax; });
	with ([] (Tholos::Settings &s) { s.segments = Tholos::kSegmentsMin; });
	with ([] (Tholos::Settings &s) { s.segments = Tholos::kSegmentsMax; });
	for (const Tholos::Settings &s : bounds)
	{
		const sg::GrammarParameters params = cgarchi::TholosGrammarParameters (s);
		std::string text;
		for (const auto &kv : params)
			text += kv.first + "=" + kv.second + " ";
		SCOPED_TRACE (text);
		EXPECT_NO_THROW (sg::Instantiate (sg::TholosGrammar (), params));
	}
}

// Chaque reglage atteint la derivation : pieces, faces ou cotes predites
// (segments 64 sauf mention ; pieces : marches + n + 9, + n avec les piedestaux,
// TH-19, TH-24, TH-30).
TEST (TEST_cgarchi_tholos_catalog, each_setting_reaches_the_derivation)
{
	Tholos tholos;
	Tholos::Settings base;
	base.segments = 64;
	Derive (tholos, base);
	ASSERT_TRUE (tholos.LastError ().empty ()) << tholos.LastError ();
	ASSERT_EQ (tholos.PieceCount (), 23u);
	const std::size_t baseFaces = FaceCount (tholos);
	const double baseTop = MaxCoordinate (tholos, 2);
	const double baseReach = MaxCoordinate (tholos, 0);
	const double baseFloor = MinCoordinate (tholos, 2);
	EXPECT_NEAR (baseReach, kD * (5.0 + 2.0 * 5.0 / 3.0), 1e-6);   // bord de la derniere marche

	const auto vary = [&] (auto edit) {
		Tholos::Settings s = base;
		edit (s);
		Derive (tholos, s);
		EXPECT_TRUE (tholos.LastError ().empty ()) << tholos.LastError ();
	};

	vary ([] (Tholos::Settings &s) { s.type = 1; });
	EXPECT_EQ (tholos.PieceCount (), 31u);

	// Colonne corinthienne de Vignole : 672 faces de moins que l'ionique, x 12.
	vary ([] (Tholos::Settings &s) { s.order = 1; });
	EXPECT_EQ (tholos.PieceCount (), 23u);
	EXPECT_EQ (FaceCount (tholos), baseFaces - 12u * 672u);

	vary ([] (Tholos::Settings &s) { s.diameter = 1.f; });
	EXPECT_NEAR (MaxCoordinate (tholos, 2) / baseTop, 1.0 / kD, 1e-5 / kD);

	vary ([] (Tholos::Settings &s) { s.columns = 8; });
	EXPECT_EQ (tholos.PieceCount (), 19u);

	// Sol a -(marches + 1) d/2 (TH-7). Le rayon n'est pas une cote de controle
	// sans marches : la corniche deborde le stylobate.
	vary ([] (Tholos::Settings &s) { s.steps = 0; });
	EXPECT_EQ (tholos.PieceCount (), 21u);
	EXPECT_NEAR (MinCoordinate (tholos, 2), -0.5 * kD, 1e-6);
	EXPECT_NEAR (baseFloor, -1.5 * kD, 1e-6);

	vary ([] (Tholos::Settings &s) { s.tread = 10.f / 9.f; });
	EXPECT_EQ (tholos.PieceCount (), 23u);
	EXPECT_NEAR (MaxCoordinate (tholos, 0), kD * (5.0 + 2.0 * static_cast<double> (10.f / 9.f)), 1e-6);

	vary ([] (Tholos::Settings &s) { s.segments = 384; });
	EXPECT_EQ (FaceCount (tholos), 422304u);
	EXPECT_LT (baseFaces, 422304u);

	// Frise sculptee : tout ce qui est au-dessus de la frise monte de d/4 (TH-27).
	vary ([] (Tholos::Settings &s) { s.frieze = 1; });
	EXPECT_NEAR (MaxCoordinate (tholos, 2) - baseTop, kD / 4.0, 3e-6);

	// Toit conique (TH-33) : le cone prend la place de la coupole au monoptere,
	// et celle du toit de portique, du tambour et de la coupole au periptere. Le
	// sommet descend de 5 d a rt 2/9, rt rayon du bord de la corniche, au-dela du
	// stylobate de moins de d/2.
	vary ([] (Tholos::Settings &s) { s.roof = 1; });
	EXPECT_EQ (tholos.PieceCount (), 23u);
	const double drop = (baseTop - MaxCoordinate (tholos, 2)) / kD;
	EXPECT_LT (drop, 5.0 - 5.0 * 2.0 / 9.0);
	EXPECT_GT (drop, 5.0 - 5.5 * 2.0 / 9.0);
	vary ([] (Tholos::Settings &s) { s.type = 1; s.roof = 1; });
	EXPECT_EQ (tholos.PieceCount (), 29u);

	// Coupole haute de 25/3 d au lieu de 5 d (TH-25, TH-26) ; socle et fleuron
	// au-dessus, de hauteurs fixes.
	vary ([] (Tholos::Settings &s) { s.domeReference = 1; });
	EXPECT_NEAR (MaxCoordinate (tholos, 2) - baseTop, kD * (25.0 / 3.0 - 5.0), 1e-5);

	// Piedestaux : n pieces de plus, tout ce qui est au-dessus monte de 2 d (TH-30).
	vary ([] (Tholos::Settings &s) { s.pedestals = 1; });
	EXPECT_EQ (tholos.PieceCount (), 35u);
	EXPECT_NEAR (MaxCoordinate (tholos, 2) - baseTop, 2.0 * kD, 3e-6);
}

// Un refus de la grammaire ne sort pas de Regenerate : maillage vide, aucune
// piece, LastError « <categorie> (<sujet>) : <message> » ; la generation
// suivante, valide, efface l'erreur.
TEST (TEST_cgarchi_tholos_catalog, refusals_of_the_grammar_are_named_errors_with_an_empty_mesh)
{
	struct Case
	{
		const char *what;
		Tholos::Settings settings;
		const char *prefix;
		const char *motif;
	};
	std::vector<Case> cases;
	Tholos::Settings s;
	s.columns = 2;
	cases.push_back ({"colonnes = 2", s, "contrainte (colonnes) : ", "au moins 4 colonnes"});
	s = {};
	s.tread = 0.05f;
	cases.push_back ({"giron = 0,05", s, "contrainte (giron) : ", "giron d'au moins 0,1 d"});
	s = {};
	s.columns = 40;
	cases.push_back ({"colonnes = 40", s, "primitive (tholos.anneau) : ", "plinthes qui se recouvriraient"});
	s = {};
	s.segments = 4096;
	cases.push_back ({"segments = 4096", s, "primitive (tholos.coupole) : ", "N = 4128"});

	Tholos tholos;
	for (const Case &c : cases)
	{
		SCOPED_TRACE (c.what);
		EXPECT_NO_THROW (Derive (tholos, c.settings));
		EXPECT_EQ (tholos.LastError ().rfind (c.prefix, 0), 0u) << tholos.LastError ();
		EXPECT_NE (tholos.LastError ().find (c.motif), std::string::npos) << tholos.LastError ();
		ASSERT_NE (tholos.GetMesh (), nullptr);
		EXPECT_EQ (FaceCount (tholos), 0u);
		EXPECT_EQ (tholos.PieceCount (), 0u);

		Tholos::Settings valid;
		valid.segments = 64;
		Derive (tholos, valid);
		EXPECT_TRUE (tholos.LastError ().empty ()) << tholos.LastError ();
		EXPECT_GT (FaceCount (tholos), 0u);
		EXPECT_EQ (tholos.PieceCount (), 23u);
	}
}

// La limite de faces d'une derivation porte sur la coupole : le meme reglage se
// derive avec le toit conique, pour les deux types (TH-33).
TEST (TEST_cgarchi_tholos_catalog, the_conical_roof_is_not_bound_by_the_face_limit_of_the_dome)
{
	Tholos tholos;
	for (int type : {0, 1})
	{
		SCOPED_TRACE (type);
		Tholos::Settings s;
		s.type = type;
		s.segments = 4096;
		Derive (tholos, s);
		EXPECT_EQ (tholos.LastError ().rfind ("primitive (tholos.coupole) : ", 0), 0u) << tholos.LastError ();
		s.roof = 1;
		Derive (tholos, s);
		EXPECT_TRUE (tholos.LastError ().empty ()) << tholos.LastError ();
		EXPECT_EQ (tholos.PieceCount (), type == 0 ? 23u : 29u);
	}
}

namespace
{
// Derivation qui leve une exception hors GrammarError, choisie par `kind`, tant
// que `fail` est vrai ; sinon celle de la classe de base.
class ThrowingTholos : public Tholos
{
public:
	enum class Kind { Logic, Length, OutOfRange, BadAlloc };
	Kind kind = Kind::Logic;
	bool fail = false;

protected:
	Derivation Derive (const sg::GrammarParameters &params) const override
	{
		if (!fail)
			return Tholos::Derive (params);
		switch (kind)
		{
		case Kind::Logic: throw std::logic_error ("puits incoherent");
		case Kind::Length: throw std::length_error ("puits trop long");
		case Kind::OutOfRange: throw std::out_of_range ("coordonnee hors des float");
		case Kind::BadAlloc: throw std::bad_alloc ();
		}
		return Tholos::Derive (params);
	}
};
} // namespace

// Une exception de la derivation, hors GrammarError, ne sort pas de Regenerate :
// maillage vide, aucune piece, LastError « exception : ... ».
TEST (TEST_cgarchi_tholos_catalog, an_exception_of_the_derivation_is_a_named_error)
{
	for (ThrowingTholos::Kind kind : {ThrowingTholos::Kind::Logic, ThrowingTholos::Kind::Length,
	                                  ThrowingTholos::Kind::OutOfRange, ThrowingTholos::Kind::BadAlloc})
	{
		SCOPED_TRACE (static_cast<int> (kind));
		ThrowingTholos tholos;   // le constructeur derive par la classe de base
		Tholos::Settings s;
		s.segments = 64;
		tholos.SetSettings (s);
		tholos.Regenerate ();
		ASSERT_TRUE (tholos.LastError ().empty ()) << tholos.LastError ();
		ASSERT_GT (FaceCount (tholos), 0u);

		tholos.kind = kind;
		tholos.fail = true;
		EXPECT_NO_THROW (tholos.Regenerate ());
		EXPECT_EQ (tholos.LastError ().rfind ("exception : ", 0), 0u) << tholos.LastError ();
		ASSERT_NE (tholos.GetMesh (), nullptr);
		EXPECT_EQ (FaceCount (tholos), 0u);
		EXPECT_EQ (tholos.PieceCount (), 0u);
	}
}

// Regenerate borne les reglages en place (choix a leurs listes) avant de
// deriver ; 64 colonnes au monoptere : plinthes recouvertes, refus nomme.
TEST (TEST_cgarchi_tholos_catalog, out_of_range_settings_are_brought_back_in_place)
{
	Tholos::Settings s;
	s.type = 5;
	s.order = -1;
	s.diameter = 10.f;
	s.columns = 100;
	s.steps = 9;
	s.tread = 7.f;
	s.segments = 10;
	s.frieze = 3;
	s.roof = 7;
	s.domeReference = -2;
	s.pedestals = 9;
	Tholos tholos;
	Derive (tholos, s);
	const Tholos::Settings &b = tholos.GetSettings ();
	EXPECT_EQ (b.type, 1);
	EXPECT_EQ (b.order, 0);
	EXPECT_EQ (b.diameter, 3.f);
	EXPECT_EQ (b.columns, 64);
	EXPECT_EQ (b.steps, 6);
	EXPECT_EQ (b.tread, 3.f);
	EXPECT_EQ (b.segments, 64);
	EXPECT_EQ (b.frieze, 1);
	EXPECT_EQ (b.roof, 1);
	EXPECT_EQ (b.domeReference, 0);
	EXPECT_EQ (b.pedestals, 1);
	EXPECT_EQ (tholos.LastError ().rfind ("primitive (tholos.anneau) : ", 0), 0u) << tholos.LastError ();
	EXPECT_EQ (FaceCount (tholos), 0u);
}

// Un reel non fini (NaN, infini) est remis a son defaut en place : la
// derivation est celle du defaut et GetParameters n'expose aucun non fini.
TEST (TEST_cgarchi_tholos_catalog, non_finite_reals_are_brought_back_to_their_default)
{
	constexpr float kNaN = std::numeric_limits<float>::quiet_NaN ();
	constexpr float kInf = std::numeric_limits<float>::infinity ();
	const Tholos::Settings defaults;
	const struct
	{
		const char *what;
		float diameter;
		float tread;
	} cases[] = {
		{"d NaN, giron +inf", kNaN, kInf},
		{"d -inf, giron NaN", -kInf, kNaN},
		{"d +inf, giron -inf", kInf, -kInf},
	};
	Tholos tholos;
	for (const auto &c : cases)
	{
		SCOPED_TRACE (c.what);
		Tholos::Settings s;
		s.diameter = c.diameter;
		s.tread = c.tread;
		s.segments = 64;
		EXPECT_NO_THROW (Derive (tholos, s));
		EXPECT_EQ (tholos.GetSettings ().diameter, defaults.diameter);
		EXPECT_EQ (tholos.GetSettings ().tread, defaults.tread);
		EXPECT_TRUE (tholos.LastError ().empty ()) << tholos.LastError ();
		EXPECT_EQ (tholos.PieceCount (), 23u);
		for (const Parameter &p : tholos.GetParameters ())
			if (p.GetType () == Parameter::FLOAT)
				EXPECT_TRUE (std::isfinite (p.GetFloat ())) << p.GetName ();
	}
}

// Instrument : GLB de la chaine de la CLI pour l'enveloppe aux defauts, ecrits
// dans le repertoire courant (tholos_catalog_<type>_<ordre>.glb), a comparer
// par md5 a ceux de `cgarchi-cli grammar tholos/v2 --param type=... --param
// ordre=... --glb ...`.
TEST (TEST_cgarchi_tholos_catalog, DISABLED_writes_the_glb_of_the_cli_pipeline)
{
	const char *types[] = {"monoptere", "periptere"};
	const char *orders[] = {"ionique", "corinthien"};
	Tholos tholos;
	for (int type = 0; type < 2; ++type)
		for (int order = 0; order < 2; ++order)
		{
			Derive (tholos, Configuration (type, order));
			ASSERT_TRUE (tholos.LastError ().empty ()) << tholos.LastError ();
			const std::string bytes = CliGlb (ArraysOf (tholos));
			ASSERT_FALSE (bytes.empty ());
			const std::string path = std::string ("tholos_catalog_") + types[type] + "_" + orders[order] + ".glb";
			std::ofstream out (path, std::ios::binary);
			out.write (bytes.data (), static_cast<std::streamsize> (bytes.size ()));
			ASSERT_TRUE (out.good ()) << path;
			std::cout << "[ H7 ] " << path << " : " << bytes.size () << " octets\n";
		}
}
