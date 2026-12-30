// Export d'un edifice roman pour l'impression 3D (cgarchi/romanesque_print.h).
//
//   la forme, son maillage affiche et son erreur ne changent pas ;
//   le STL porte la piece en mm a l'echelle, le GLB l'edifice en vraie grandeur ;
//   sans relief, la geometrie exportee est celle affichee ;
//   refus : reglages, echelle, detail minimal, aucun toit de tuiles.

#include <gtest/gtest.h>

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
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include <cgarchi/parameterized_romanesque_basilica.h>
#include <cgarchi/parameterized_romanesque_church.h>
#include <cgarchi/romanesque_print.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_roman.h>

#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_io.h"

namespace sg = cgarchi::shape_grammar;
using cgarchi::BuildPrintFile;
using cgarchi::PrintFormat;
using cgarchi::PrintOptions;
using Church = cgarchi::ParameterizedRomanesqueChurch;
using Basilica = cgarchi::ParameterizedRomanesqueBasilica;

namespace
{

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

TEST (TEST_cgarchi_romanesque_print, the_church_refuses_and_is_left_alone) { RefusesWithoutTouchingTheShape<Church> (5.9f); }
TEST (TEST_cgarchi_romanesque_print, the_basilica_refuses_and_is_left_alone) { RefusesWithoutTouchingTheShape<Basilica> (9.0f); }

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
	const std::string bytes = MeshIO::export_stl_bytes (m, "stl_bytes");
	ASSERT_EQ (bytes.size (), 184u);
	const float first[12] = {0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 3, 0};
	EXPECT_EQ (std::memcmp (bytes.data () + 84, first, sizeof first), 0);
	EXPECT_EQ (bytes.substr (132, 2), std::string (2, '\0'));
	ASSERT_EQ (MeshIO::export_stl_binary (m, "stl_bytes.stl"), 0);
	std::ifstream in ("stl_bytes.stl", std::ios::binary);
	EXPECT_TRUE (std::string (std::istreambuf_iterator<char> (in), {}) == bytes);
	in.close ();
	std::remove ("stl_bytes.stl");
	EXPECT_EQ (MeshIO::export_stl_bytes (m, std::string (200, 'a')).substr (0, 80), std::string (80, 'a'));
}
