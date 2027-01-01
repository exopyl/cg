// Export d'un edifice roman pour l'impression 3D (cgarchi/romanesque_print.h).
//
//   la forme, son maillage affiche et son erreur ne changent pas ;
//   le STL porte la piece en mm a l'echelle, le GLB l'edifice en vraie grandeur, le 3MF la piece et ses matieres ;
//   sans relief, la geometrie exportee est celle affichee ;
//   refus : reglages, echelle, detail minimal, aucun toit de tuiles.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include <cgarchi/parameterized_romanesque_basilica.h>
#include <cgarchi/parameterized_romanesque_church.h>
#include <cgarchi/parameterized_romanesque_provence.h>
#include <cgarchi/parameterized_romanesque_vaulted.h>
#include <cgarchi/romanesque_print.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_roman.h>

#include "romanesque_church_forms.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_io.h"
#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"
#include "../src/cgmesh/zip_manager.h"

namespace sg = cgarchi::shape_grammar;
using cgarchi::BuildPrintFile;
using cgarchi::PrintFormat;
using cgarchi::PrintOptions;
using Church = cgarchi::ParameterizedRomanesqueChurch;
using Basilica = cgarchi::ParameterizedRomanesqueBasilica;
using Provence = cgarchi::ParameterizedRomanesqueProvence;
using Vaulted = cgarchi::ParameterizedRomanesqueVaulted;

namespace
{

// Partie de nom propre au processus : plusieurs peuvent tourner dans le meme repertoire.
std::string Distinct ()
{
	static const std::string tag = '_' + std::to_string (std::random_device {} ());
	return tag;
}

struct Stl
{
	std::vector<std::array<float, 9>> triangles;
	std::array<double, 3> extent {};
	std::size_t openEdges = 0;   // aretes orientees sans leur opposee en nombre egal
};

Stl ReadStl (const std::string &bytes)
{
	Stl stl;
	std::uint32_t n = 0;
	if (bytes.size () < 84)
		return stl;
	std::memcpy (&n, bytes.data () + 80, 4);
	if (bytes.size () != 84 + 50 * std::size_t (n))
		return stl;
	std::array<double, 3> lo {1e30, 1e30, 1e30}, hi {-1e30, -1e30, -1e30};
	using P = std::array<float, 3>;
	std::map<std::pair<P, P>, int> edges;
	for (std::uint32_t t = 0; t < n; ++t)
	{
		std::array<float, 9> v;
		std::memcpy (v.data (), bytes.data () + 84 + 50 * std::size_t (t) + 12, sizeof v);
		stl.triangles.push_back (v);
		std::array<P, 3> p;
		for (int i = 0; i < 9; ++i)
		{
			p[i / 3][i % 3] = v[i] + 0.0f;
			lo[i % 3] = std::min (lo[i % 3], double (v[i]));
			hi[i % 3] = std::max (hi[i % 3], double (v[i]));
		}
		for (int i = 0; i < 3; ++i)
		{
			const P &a = p[i], &b = p[(i + 1) % 3];
			if (a < b)
				++edges[{a, b}];
			else
				--edges[{b, a}];
		}
	}
	for (const auto &e : edges)
		stl.openEdges += e.second != 0;
	for (int k = 0; k < 3; ++k)
		stl.extent[k] = hi[k] - lo[k];
	return stl;
}

// Etat visible d'une forme.
template <class Shape>
auto StateOf (Shape &shape)
{
	const Mesh *mesh = shape.GetMesh ();
	std::vector<int> faces;
	for (unsigned int i = 0; i < mesh->GetNFaces (); ++i)
		for (unsigned int k = 0; k < mesh->FaceAt (i)->GetNVertices (); ++k)
			faces.push_back (mesh->FaceAt (i)->GetVertex (k));
	return std::make_tuple (mesh, mesh->GetRevision (), mesh->GetVertices (), faces, shape.LastError (), shape.PieceCount ());
}

template <class Shape>
void ExportsWithoutTouchingTheShape ()
{
	Shape shape;
	shape.Regenerate ();
	ASSERT_EQ (shape.LastError (), "");
	const auto before = StateOf (shape);
	const std::vector<float> shown = shape.GetMesh ()->GetVertices ();
	const std::size_t shownFaces = shape.GetMesh ()->GetNFaces ();

	PrintOptions plain;
	plain.relief = false;
	plain.sizes.scale = 200.0;
	const cgarchi::PrintFile flat = BuildPrintFile (shape, PrintFormat::Stl, plain, "piece");
	EXPECT_FALSE (flat.relief.has_value ());
	EXPECT_EQ (flat.triangles, shownFaces);
	EXPECT_EQ (flat.bytes.substr (0, 6), std::string ("piece\0", 6));
	const Stl flatStl = ReadStl (flat.bytes);
	ASSERT_EQ (flatStl.triangles.size (), shownFaces);
	for (std::size_t t = 0; t < shownFaces; ++t)
		for (int k = 0; k < 9; ++k)
			ASSERT_NEAR (flatStl.triangles[t][k], shown[3 * shape.GetMesh ()->FaceAt (static_cast<unsigned int> (t))->GetVertex (k / 3) + k % 3] * 5.0f, 1e-3f);

	PrintOptions tiled;
	const cgarchi::PrintFile stl = BuildPrintFile (shape, PrintFormat::Stl, tiled, "piece");
	ASSERT_TRUE (stl.relief.has_value ());
	EXPECT_GT (stl.relief->panels, 0u);
	EXPECT_EQ (stl.triangles, shownFaces + stl.relief->triangles);
	const Stl solid = ReadStl (stl.bytes);
	EXPECT_EQ (solid.triangles.size (), stl.triangles);
	EXPECT_EQ (solid.openEdges, 0u);
	for (int k = 0; k < 3; ++k)
	{
		EXPECT_DOUBLE_EQ (solid.extent[k], stl.extentMm[k]);
		EXPECT_NEAR (flat.extentMm[k] * 2.0, stl.extentMm[k], 1e-3);
	}

	const cgarchi::PrintFile glb = BuildPrintFile (shape, PrintFormat::Glb, tiled, "piece");
	EXPECT_EQ (glb.bytes.substr (0, 4), "glTF");
	EXPECT_EQ (glb.triangles, stl.triangles);
	for (int k = 0; k < 3; ++k)
		EXPECT_NEAR (glb.extentMm[k], stl.extentMm[k], 1e-3);

	EXPECT_TRUE (before == StateOf (shape));
}

template <class Shape>
void RefusesWithoutTouchingTheShape (float tooWideApse)
{
	Shape shape;
	shape.Regenerate ();
	const auto before = StateOf (shape);
	const double nan = std::numeric_limits<double>::quiet_NaN ();
	for (const bool relief : {true, false})
		for (const double scale : {0.0, 0.5, 1001.0, -100.0, nan})
		{
			PrintOptions o;
			o.relief = relief;
			o.sizes.scale = scale;
			EXPECT_THROW (BuildPrintFile (shape, PrintFormat::Stl, o, "x"), std::invalid_argument) << scale;
			EXPECT_THROW (BuildPrintFile (shape, PrintFormat::Glb, o, "x"), std::invalid_argument) << scale;
			EXPECT_THROW (BuildPrintFile (shape, PrintFormat::ThreeMf, o, "x"), std::invalid_argument) << scale;
		}
	for (const double detail : {0.0, 0.009, 2.1, 1.0, nan})   // 1 mm au 1/100 : plus que la demi-largeur d'un couvrant
	{
		PrintOptions o;
		o.sizes.minDetail = detail;
		EXPECT_THROW (BuildPrintFile (shape, PrintFormat::Stl, o, "x"), std::invalid_argument) << detail;
	}
	EXPECT_TRUE (before == StateOf (shape));

	// Une abside trop large pour la nef : la forme affiche un maillage vide, l'export leve.
	typename Shape::Settings s = shape.GetSettings ();
	s.apseDiameter = tooWideApse;
	shape.SetSettings (s);
	shape.Regenerate ();
	ASSERT_NE (shape.LastError (), "");
	const auto refused = StateOf (shape);
	for (const bool relief : {true, false})
	{
		PrintOptions o;
		o.relief = relief;
		EXPECT_THROW (BuildPrintFile (shape, PrintFormat::Stl, o, "x"), sg::GrammarError);
	}
	EXPECT_TRUE (refused == StateOf (shape));
}

} // namespace

TEST (TEST_cgarchi_romanesque_print, the_church_is_exported_and_left_alone) { ExportsWithoutTouchingTheShape<Church> (); }
TEST (TEST_cgarchi_romanesque_print, the_basilica_is_exported_and_left_alone) { ExportsWithoutTouchingTheShape<Basilica> (); }
TEST (TEST_cgarchi_romanesque_print, the_vaulted_church_is_exported_and_left_alone) { ExportsWithoutTouchingTheShape<Vaulted> (); }
TEST (TEST_cgarchi_romanesque_print, the_provencal_church_is_exported_and_left_alone) { ExportsWithoutTouchingTheShape<Provence> (); }

// Les pierres s'ajoutent aux tuiles ou s'en passent ; la forme n'est pas touchee.
TEST (TEST_cgarchi_romanesque_print, stones_are_exported_with_or_without_tiles)
{
	Church shape;
	shape.Regenerate ();
	const auto before = StateOf (shape);
	const std::size_t shown = shape.GetMesh ()->GetNFaces ();
	std::array<double, 3> extent {};
	for (const bool tiles : {false, true})
	{
		PrintOptions o;
		o.relief = tiles;
		o.stones = true;
		const cgarchi::PrintFile file = BuildPrintFile (shape, PrintFormat::Stl, o, "x");
		ASSERT_TRUE (file.stones.has_value ());
		EXPECT_EQ (file.relief.has_value (), tiles);
		EXPECT_EQ (file.triangles, shown + file.stones->triangles + (tiles ? file.relief->triangles : 0));
		EXPECT_EQ (ReadStl (file.bytes).openEdges, 0u);
		// Ni les pierres ni les tuiles ne changent l'emprise hors tout.
		if (tiles)
			for (int k = 0; k < 2; ++k)
				EXPECT_DOUBLE_EQ (file.extentMm[k], extent[k]);
		extent = file.extentMm;
		// 50 mm au 1/250 : les tuiles l'admettent, pas les pierres.
		o.sizes = {250.0, 0.2};
		EXPECT_THROW (BuildPrintFile (shape, PrintFormat::Stl, o, "x"), std::invalid_argument);
	}
	EXPECT_TRUE (before == StateOf (shape));
}

namespace
{

using Labels = std::vector<std::string>;

// Le 3MF de `shape` : meme piece que le STL, une matiere par couleur, un objet par matiere principale.
template <class Shape>
void ExportsItsMatters (const Labels &objects, const Labels &painted, typename Shape::Settings settings = {})
{
	Shape shape;
	settings.materials = 2;   // textures : les couleurs unies les remplacent
	shape.SetSettings (settings);
	shape.Regenerate ();
	const auto before = StateOf (shape);
	PrintOptions o;
	o.stones = true;
	const cgarchi::PrintFile stl = BuildPrintFile (shape, PrintFormat::Stl, o, "piece");
	const cgarchi::PrintFile file = BuildPrintFile (shape, PrintFormat::ThreeMf, o, "piece");
	EXPECT_TRUE (before == StateOf (shape));
	EXPECT_TRUE (stl.matters.empty ());
	EXPECT_EQ (file.triangles, stl.triangles);
	EXPECT_EQ (file.extentMm, stl.extentMm);
	EXPECT_EQ (file.bytes.substr (0, 4), std::string ("PK\x03\x04"));
	EXPECT_LT (file.bytes.size () * 5, stl.bytes.size ());
	Labels withObject, without;
	std::size_t triangles = 0, inObjects = 0;
	for (const cgarchi::PrintMatter &m : file.matters)
	{
		EXPECT_GT (m.triangles, 0u) << m.label;
		EXPECT_EQ (m.pieces == 0, m.objectTriangles == 0) << m.label;
		(m.pieces > 0 ? withObject : without).push_back (m.label);
		triangles += m.triangles;
		inObjects += m.objectTriangles;
	}
	EXPECT_EQ (withObject, objects);
	EXPECT_EQ (without, painted);
	EXPECT_EQ (triangles, stl.triangles);
	EXPECT_EQ (inObjects, stl.triangles);

#ifdef CG_HAS_LIB3MF
	const std::string path = std::string ("tu_print_") + testing::UnitTest::GetInstance ()->current_test_info ()->name () + Distinct () + ".3mf";
	{
		std::ofstream out (path, std::ios::binary);
		out.write (file.bytes.data (), static_cast<std::streamsize> (file.bytes.size ()));
	}
	VMeshes read;
	ASSERT_TRUE (VMeshesIO::load (read, path.c_str ()));
	std::remove (path.c_str ());
	ASSERT_EQ (read.GetMeshes ().size (), objects.size ());
	std::size_t i = 0;
	std::array<double, 3> lo {1e30, 1e30, 1e30}, hi {-1e30, -1e30, -1e30};
	for (const cgarchi::PrintMatter &m : file.matters)
		if (m.pieces > 0)
		{
			const Mesh &mesh = *read.GetMeshes ()[i++];
			EXPECT_EQ (mesh.GetNFaces (), m.objectTriangles) << m.label;
			for (std::size_t k = 0; k < mesh.GetVertices ().size (); ++k)
			{
				lo[k % 3] = std::min (lo[k % 3], double (mesh.GetVertices ()[k]));
				hi[k % 3] = std::max (hi[k % 3], double (mesh.GetVertices ()[k]));
			}
		}
	for (int k = 0; k < 3; ++k)
	{
		EXPECT_EQ (lo[k], 0.0);
		EXPECT_NEAR (hi[k], stl.extentMm[k], 1e-4);
	}
#endif
}

} // namespace

TEST (TEST_cgarchi_romanesque_print, the_church_3mf_has_an_object_per_matter)
{
	// La voute du sanctuaire carre est un volume d'enduit ; sans elle, l'enduit n'est qu'un parement.
	ExportsItsMatters<Church> ({"Dallage", "Moellon", "Enduit", "Bois", "Tuile", "Pierre taill\xC3\xA9" "e", "Verre", "Fer", "Bronze"}, {});
	ExportsItsMatters<Church> ({"Dallage", "Moellon", "Bois", "Tuile", "Pierre taill\xC3\xA9" "e", "Verre", "Fer", "Bronze"}, {"Enduit"}, romanesque_checks::RoundSettings (Church::Settings ()));
}
TEST (TEST_cgarchi_romanesque_print, the_basilica_3mf_has_an_object_per_matter)
{
	ExportsItsMatters<Basilica> ({"Dallage", "Moellon", "Bois", "Tuile", "Pierre taill\xC3\xA9" "e"}, {"Enduit"});
}

TEST (TEST_cgarchi_romanesque_print, the_vaulted_church_3mf_has_an_object_per_matter)
{
	ExportsItsMatters<Vaulted> ({"Dallage", "Moellon", "Enduit", "Bois", "Tuile", "Pierre taill\xC3\xA9" "e", "Verre", "Fer"}, {});
}

// Aucun enduit dans la nef : il n'est qu'un parement de l'abside, sans objet a lui.
TEST (TEST_cgarchi_romanesque_print, the_provencal_church_3mf_has_an_object_per_matter)
{
	for (const int facade : {0, 1})
	{
		Provence::Settings s;
		s.facade = facade;
		s.glazing = 1 - facade;
		std::vector<std::string> matters = {"Dallage", "Bois", "Tuile", "Pierre taill\xC3\xA9" "e", "Fer"};
		if (s.glazing == 0)
			matters.insert (matters.end () - 1, "Verre");
		ExportsItsMatters<Provence> (matters, {"Enduit"}, s);
		Provence shape;
		shape.SetSettings (s);
		shape.Regenerate ();
		PrintOptions o;
		o.stones = true;
		EXPECT_EQ (ReadStl (BuildPrintFile (shape, PrintFormat::Stl, o, "piece").bytes).openEdges, 0u);
	}
}

TEST (TEST_cgarchi_romanesque_print, the_vaulted_church_with_a_tower_is_closed_and_has_its_bronze)
{
	for (const int spire : {0, 1})
	{
		Vaulted::Settings s;
		s.bays = 2;
		s.belfry = 1;
		s.spire = spire;
		ExportsItsMatters<Vaulted> ({"Dallage", "Moellon", "Enduit", "Bois", "Tuile", "Pierre taill\xC3\xA9" "e", "Verre", "Fer", "Bronze"}, {}, s);
		Vaulted shape;
		shape.SetSettings (s);
		shape.Regenerate ();
		PrintOptions o;
		o.stones = true;
		EXPECT_EQ (ReadStl (BuildPrintFile (shape, PrintFormat::Stl, o, "piece").bytes).openEdges, 0u);
	}
}

TEST (TEST_cgarchi_romanesque_print, the_vaulted_church_with_pointed_bays_is_closed)
{
	for (const float pointed : {0.71f, 1.f})
	{
		Vaulted::Settings s;
		s.bays = 2;
		s.arcadeSpringing = 9.4f;
		s.arcadePointedness = s.windowPointedness = s.portalPointedness = pointed;
		ExportsItsMatters<Vaulted> ({"Dallage", "Moellon", "Enduit", "Bois", "Tuile", "Pierre taill\xC3\xA9" "e", "Verre", "Fer"}, {}, s);
		Vaulted shape;
		shape.SetSettings (s);
		shape.Regenerate ();
		for (const bool relief : {false, true})
		{
			PrintOptions o;
			o.stones = o.relief = relief;
			EXPECT_EQ (ReadStl (BuildPrintFile (shape, PrintFormat::Stl, o, "piece").bytes).openEdges, 0u) << pointed << ", relief " << relief;
		}
	}
}

TEST (TEST_cgarchi_romanesque_print, the_vaulted_church_with_an_arcaded_front_is_closed)
{
	for (const int belfry : {0, 1})
	{
		Vaulted::Settings s;
		s.bays = 2;
		s.facade = 1;
		s.belfry = belfry;
		Labels matters = {"Dallage", "Moellon", "Enduit", "Bois", "Tuile", "Pierre taill\xC3\xA9" "e", "Verre", "Fer"};
		if (belfry == 1)
			matters.push_back ("Bronze");
		ExportsItsMatters<Vaulted> (matters, {}, s);
		Vaulted shape;
		shape.SetSettings (s);
		shape.Regenerate ();
		for (const bool relief : {false, true})
		{
			PrintOptions o;
			o.stones = o.relief = relief;
			EXPECT_EQ (ReadStl (BuildPrintFile (shape, PrintFormat::Stl, o, "piece").bytes).openEdges, 0u) << belfry << ", relief " << relief;
		}
	}
}

TEST (TEST_cgarchi_romanesque_print, the_vaulted_church_with_groin_vaults_is_closed)
{
	for (const int vaults : {1, 2})
		for (const int belfry : {0, 1})
		{
			Vaulted::Settings s;
			s.bays = 2;
			s.aisleVaults = vaults;
			s.belfry = s.facade = belfry;
			s.aisleApses = 1 - belfry;
			s.windowPointedness = belfry == 1 ? 0.71f : 0.5f;
			Labels matters = {"Dallage", "Moellon", "Enduit", "Bois", "Tuile", "Pierre taill\xC3\xA9" "e", "Verre", "Fer"};
			if (belfry == 1)
				matters.push_back ("Bronze");
			ExportsItsMatters<Vaulted> (matters, {}, s);
			Vaulted shape;
			shape.SetSettings (s);
			shape.Regenerate ();
			for (const bool relief : {false, true})
			{
				PrintOptions o;
				o.stones = o.relief = relief;
				EXPECT_EQ (ReadStl (BuildPrintFile (shape, PrintFormat::Stl, o, "piece").bytes).openEdges, 0u) << vaults << ", tour " << belfry << ", relief " << relief;
			}
		}
}

TEST (TEST_cgarchi_romanesque_print, the_vaulted_church_with_aisle_apses_is_closed)
{
	for (const int belfry : {0, 1})
	{
		Vaulted::Settings s;
		s.bays = 2;
		s.aisleApses = 0;
		s.belfry = s.facade = belfry;
		s.windowPointedness = belfry == 1 ? 0.71f : 0.5f;
		Labels matters = {"Dallage", "Moellon", "Enduit", "Bois", "Tuile", "Pierre taill\xC3\xA9" "e", "Verre", "Fer"};
		if (belfry == 1)
			matters.push_back ("Bronze");
		ExportsItsMatters<Vaulted> (matters, {}, s);
		Vaulted shape;
		shape.SetSettings (s);
		shape.Regenerate ();
		for (const bool relief : {false, true})
		{
			PrintOptions o;
			o.stones = o.relief = relief;
			EXPECT_EQ (ReadStl (BuildPrintFile (shape, PrintFormat::Stl, o, "piece").bytes).openEdges, 0u) << belfry << ", relief " << relief;
		}
	}
}

// Sans matieres : un seul objet, et la meme piece que le STL.
TEST (TEST_cgarchi_romanesque_print, a_3mf_without_matters_has_one_object)
{
	Church shape;
	Church::Settings s = shape.GetSettings ();
	s.materials = 1;
	shape.SetSettings (s);
	const cgarchi::PrintFile file = BuildPrintFile (shape, PrintFormat::ThreeMf, {}, "x");
	ASSERT_EQ (file.matters.size (), 1u);
	EXPECT_EQ (file.matters[0].name, "");
	EXPECT_EQ (file.matters[0].label, "Sans mati\xC3\xA8re");
	EXPECT_EQ (file.matters[0].triangles, file.triangles);
	EXPECT_EQ (file.matters[0].objectTriangles, file.triangles);
	EXPECT_TRUE (file.bytes == BuildPrintFile (shape, PrintFormat::ThreeMf, {}, "x").bytes);
}

// Au-dela de 4 Go, le motif nomme la limite du format, et non la memoire.
TEST (TEST_cgarchi_romanesque_print, a_3mf_beyond_the_format_says_so)
{
	struct Endless : cgarchi::RomanesquePrintable
	{
		cgarchi::RomanesqueDerivation DeriveForPrint (const PrintOptions &) const override { throw ZipManager::TooLarge ("archive"); }
	};
	PrintOptions o;
	const std::string limit = "3MF de plus de 4 Go une fois decompresse, limite de ce format : ", remedy = "augmenter le detail minimal ou reduire les segments";
	for (const bool stones : {false, true})
	{
		o.stones = stones;
		try { BuildPrintFile (Endless (), PrintFormat::ThreeMf, o, "x"); ADD_FAILURE (); }
		catch (const cgarchi::PrintTooLarge &e) { EXPECT_EQ (e.what (), limit + (stones ? "retirer le relief des pierres, " : "") + remedy); }
	}
}

// PR-28 : la tuile l'emporte, puis la plus grande aire, l'enduit en dernier.
TEST (TEST_cgarchi_romanesque_print, the_main_matter_of_a_piece)
{
	// Une boite de 1 x 1 x 10 m : deux bouts de 1 m2, quatre flancs de 10.
	const auto tree = sg::LoadRomanGrammar ("grammar essai/v2\nuses roman\naxiom A\nA --> roman.boite(\"moellon\") {\nx0 = 0 m\nx1 = 1 m\ny0 = 0 m\ny1 = 1 m\nz0 = 0 m\nz1 = 10 m\n}\n", "essai");
	const cgarchi::RomanesqueDerivation d = cgarchi::DeriveRomanesque (tree, {});
	ASSERT_EQ (d.parts.size (), 1u);
	Mesh &mesh = *d.mesh;
	const std::map<std::string, std::pair<const char *, const char *>> cases = {
		// objet attendu : (matiere des flancs, matiere des bouts)
		{"Moellon", {"moellon", "bois"}}, {"Bois", {"enduit", "bois"}}, {"Tuile", {"moellon", "tuile"}}, {"Enduit", {"enduit", "enduit"}}};
	const cgarchi::classical::MaterialPalette palette = cgarchi::romanesque::MatterPalette ();
	unsigned id = 100;
	for (const auto &[expected, matters] : cases)
	{
		std::map<std::string, unsigned> ids;
		for (const std::string name : {matters.first, matters.second})
			if (ids.count (name) == 0)
			{
				ids[name] = mesh.GetMaterialId (name) >= 0 ? static_cast<unsigned> (mesh.GetMaterialId (name)) : id++;
				if (mesh.GetMaterialId (name) < 0)
				{
					std::unique_ptr<Material> material = palette.at (name) ();
					material->SetName (name);
					mesh.SetMaterial (ids[name], material.release ());
				}
			}
		for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
		{
			const auto z = [&] (unsigned k) { return mesh.GetVertices ()[3 * static_cast<std::size_t> (mesh.FaceAt (f)->GetVertex (k)) + 2]; };
			mesh.SetFaceMaterialId (f, ids[z (0) == z (1) && z (1) == z (2) ? matters.second : matters.first]);
		}
		const cgarchi::ThreeMfFile file = cgarchi::BuildThreeMf (mesh, d.parts, "x");
		Labels objects;
		for (const cgarchi::PrintMatter &m : file.matters)
			if (m.pieces > 0)
				objects.push_back (m.label);
		EXPECT_EQ (objects, Labels {expected}) << matters.first << ", bouts : " << matters.second;
	}
}

TEST (TEST_cgarchi_romanesque_print, the_church_refuses_and_is_left_alone) { RefusesWithoutTouchingTheShape<Church> (5.9f); }
TEST (TEST_cgarchi_romanesque_print, the_basilica_refuses_and_is_left_alone) { RefusesWithoutTouchingTheShape<Basilica> (9.0f); }
TEST (TEST_cgarchi_romanesque_print, the_vaulted_church_refuses_and_is_left_alone) { RefusesWithoutTouchingTheShape<Vaulted> (5.5f); }
TEST (TEST_cgarchi_romanesque_print, the_provencal_church_refuses_and_is_left_alone) { RefusesWithoutTouchingTheShape<Provence> (6.0f); }

// Les reglages exportes sont ceux que Regenerate bornerait, sans que la forme soit bornee.
TEST (TEST_cgarchi_romanesque_print, settings_are_clamped_in_the_export_only)
{
	Church shape;
	Church::Settings s = shape.GetSettings ();
	s.buttressProjection = -5.0f;
	shape.SetSettings (s);
	PrintOptions plain;
	plain.relief = false;
	const std::string bytes = BuildPrintFile (shape, PrintFormat::Stl, plain, "x").bytes;
	EXPECT_EQ (shape.GetSettings ().buttressProjection, -5.0f);
	shape.Regenerate ();
	EXPECT_NE (shape.GetSettings ().buttressProjection, -5.0f);
	EXPECT_TRUE (bytes == BuildPrintFile (shape, PrintFormat::Stl, plain, "x").bytes);
}

TEST (TEST_cgarchi_romanesque_print, a_building_without_tiled_roof_is_refused_with_relief_only)
{
	const auto tree = sg::LoadRomanGrammar ("grammar essai/v2\nuses roman\naxiom A\nA --> roman.boite(\"moellon\") {\nx0 = 0 m\nx1 = 1 m\ny0 = 0 m\ny1 = 1 m\nz0 = 0 m\nz1 = 1 m\n}\n", "essai");
	const PrintOptions tiles, stones {false, true, {}}, none {false, false, {}};
	EXPECT_THROW (cgarchi::DeriveRomanesque (tree, {}, &tiles), std::invalid_argument);
	EXPECT_THROW (cgarchi::DeriveRomanesque (tree, {}, &stones), std::invalid_argument);
	EXPECT_EQ (cgarchi::DeriveRomanesque (tree, {}, &none).pieces, 1u);
	EXPECT_EQ (cgarchi::DeriveRomanesque (tree, {}).pieces, 1u);
}

// Une ecriture refusee pour une autre raison que la place n'accuse pas la memoire.
TEST (TEST_cgarchi_romanesque_print, another_failure_is_not_blamed_on_memory)
{
	struct Segment : cgarchi::RomanesquePrintable
	{
		cgarchi::RomanesqueDerivation DeriveForPrint (const PrintOptions &) const override
		{
			cgarchi::RomanesqueDerivation d;
			d.mesh = std::make_unique<Mesh> ();
			d.mesh->SetVertices (3, std::vector<float> {0, 0, 0, 1, 0, 0, 0, 1, 0}.data ());
			d.mesh->SetFaces (1, 2, std::vector<unsigned int> {0, 1}.data ());
			return d;
		}
	};
	try
	{
		BuildPrintFile (Segment (), PrintFormat::Glb, {}, "x");
		FAIL () << "un GLB sans triangle est refuse";
	}
	catch (const cgarchi::PrintTooLarge &e) { FAIL () << e.what (); }
	catch (const std::runtime_error &e) { EXPECT_STREQ (e.what (), "ecriture du GLB impossible : aucun triangle a ecrire"); }
}

// Le fichier STL et ses octets en memoire sont les memes ; seules les faces triangulaires valides y sont.
TEST (TEST_cgmesh_stl_bytes, the_file_holds_the_bytes)
{
	Mesh m;
	m.SetVertices (4, std::vector<float> {0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 4}.data ());
	m.SetFaces (2, 3, std::vector<unsigned int> {0, 1, 2, 0, 2, 1}.data ());
	const std::string bytes = MeshIO::export_stl_bytes (m, "stl_bytes" + Distinct ());
	ASSERT_EQ (bytes.size (), 184u);
	const float first[12] = {0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 3, 0};
	EXPECT_EQ (std::memcmp (bytes.data () + 84, first, sizeof first), 0);
	EXPECT_EQ (bytes.substr (132, 2), std::string (2, '\0'));
	const std::string path = "stl_bytes" + Distinct () + ".stl";
	ASSERT_EQ (MeshIO::export_stl_binary (m, path.c_str ()), 0);
	std::ifstream in (path, std::ios::binary);
	EXPECT_TRUE (std::string (std::istreambuf_iterator<char> (in), {}) == bytes);
	in.close ();
	std::remove (path.c_str ());
	EXPECT_EQ (MeshIO::export_stl_bytes (m, std::string (200, 'a')).substr (0, 80), std::string (80, 'a'));
}
