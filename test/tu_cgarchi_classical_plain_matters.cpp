// Matieres en couleurs unies des edifices antiques (classical_plain_matters.h),
// au temple grec (MonumentMatterView ; registre MT-25 a MT-29 de
// classical_orders_implementation.md, par. 10.26) et a la tholos
// (ApplyTholosMaterials ; TH-34 a TH-36 de
// src/cgarchi/docs/tholos_grammar_implementation.md).
//
//   table : noms et teintes distincts, communs avec l'eglise romane ;
//   temple : matiere de chaque element, par monument ;
//   tholos : matiere de chaque face, controlee par sa position et sa normale ;
//   `Materials` = No : aucun materiau ; Yes : meme geometrie, GLB nomme.

#include <gtest/gtest.h>

#include <algorithm>
#include <any>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_monument_data.h>
#include <cgarchi/classical_monument_matters.h>
#include <cgarchi/classical_plain_matters.h>
#include <cgarchi/classical_revolve.h>
#include <cgarchi/parameterized_greek_temple.h>
#include <cgarchi/parameterized_tholos.h>
#include <cgarchi/romanesque_materials.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_tholos.h>

#include "../src/cgmesh/material.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_crease_normals.h"
#include "../src/cgmesh/mesh_io.h"

namespace sg = cgarchi::shape_grammar;
using namespace cgarchi::classical;
using E = TempleElement;
using Temple = cgarchi::ParameterizedGreekTemple;
using Tholos = cgarchi::ParameterizedTholos;
using Names = std::set<std::string>;

namespace
{

using V3 = std::array<double, 3>;

struct Facet
{
	V3     centre {}, normal {};   // normale unitaire
	double area = 0.0;
};

Facet FacetOf (const std::vector<float> &v, const unsigned *f)
{
	std::array<V3, 3> p;
	for (std::size_t k = 0; k < 3; ++k)
		for (std::size_t c = 0; c < 3; ++c)
			p[k][c] = v[3 * f[k] + c];
	Facet r;
	V3 a {}, b {};
	for (std::size_t c = 0; c < 3; ++c)
	{
		r.centre[c] = (p[0][c] + p[1][c] + p[2][c]) / 3.0;
		a[c] = p[1][c] - p[0][c];
		b[c] = p[2][c] - p[0][c];
	}
	r.normal = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
	const double l = std::sqrt (r.normal[0] * r.normal[0] + r.normal[1] * r.normal[1] + r.normal[2] * r.normal[2]);
	for (double &c : r.normal)
		c /= l;
	r.area = l / 2.0;
	return r;
}

// Composante de la normale qui s'eloigne de l'axe.
double Outward (const Facet &f)
{
	return (f.centre[0] * f.normal[0] + f.centre[1] * f.normal[1]) / std::hypot (f.centre[0], f.centre[1]);
}

// Nom du materiau de chaque face ; "" : aucun.
std::vector<std::string> FaceNames (const Mesh &mesh)
{
	std::vector<std::string> names;
	names.reserve (mesh.GetNFaces ());
	for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
	{
		const int id = mesh.GetFaceMaterialId (f);
		const Material *material = id >= 0 && static_cast<unsigned> (id) < mesh.GetNMaterials () ? mesh.GetMaterial (static_cast<unsigned> (id)) : nullptr;
		names.push_back (material ? material->GetName () : "");
	}
	return names;
}

std::map<std::string, double> AreasByName (Mesh &mesh)
{
	const std::vector<std::string> names = FaceNames (mesh);
	const std::vector<float> v = mesh.GetVertices ();
	const std::vector<unsigned> t = mesh.GetTriangles ();
	std::map<std::string, double> areas;
	for (std::size_t f = 0; f < names.size (); ++f)
		areas[names[f]] += FacetOf (v, &t[3 * f]).area;
	return areas;
}

Names NamesOf (const std::map<std::string, double> &areas)
{
	Names names;
	for (const auto &[name, area] : areas)
	{
		EXPECT_GT (area, 0.0) << name;
		names.insert (name);
	}
	return names;
}

std::string Message (const std::function<void ()> &call)
{
	try
	{
		call ();
	}
	catch (const std::invalid_argument &e)
	{
		return e.what ();
	}
	return "aucun refus";
}

struct Piece
{
	std::string                      terminal;
	std::vector<Facet>               facets;
	std::vector<PlainMatter>         matters;
};

std::vector<Piece> TholosPieces (const Tholos::Settings &s)
{
	sg::MeshSink sink;
	sg::Derive (sg::Instantiate (sg::TholosGrammar (), cgarchi::TholosGrammarParameters (s)), sink);
	std::vector<Piece> pieces;
	for (const sg::MeshPart &part : sink.Parts ())
	{
		Piece piece {part.terminal, {}, {}};
		if (const auto *matters = std::any_cast<sg::TholosFaceMatters> (&part.tag))
			piece.matters = *matters;
		EXPECT_EQ (piece.matters.size (), part.faceCount) << part.terminal;
		piece.matters.resize (part.faceCount, PlainMatter::Poros);
		for (unsigned f = 0; f < part.faceCount; ++f)
			piece.facets.push_back (FacetOf (sink.Vertices (), &sink.Faces ()[3 * (part.firstFace + f)]));
		pieces.push_back (std::move (piece));
	}
	return pieces;
}

// Tous les cas : types, toitures, piedestaux.
std::vector<Tholos::Settings> TholosCases ()
{
	std::vector<Tholos::Settings> cases;
	for (int type = 0; type < 2; ++type)
		for (int roof = 0; roof < 2; ++roof)
			for (int pedestals = 0; pedestals < 2; ++pedestals)
			{
				Tholos::Settings s;
				s.type = type;
				s.roof = roof;
				s.pedestals = pedestals;
				s.materials = 0;
				cases.push_back (s);
			}
	return cases;
}

std::string Label (const Tholos::Settings &s)
{
	return "type " + std::to_string (s.type) + ", toiture " + std::to_string (s.roof) + ", piedestaux " + std::to_string (s.pedestals);
}

} // namespace

// --- table ---

TEST (TEST_cgarchi_classical_plain_matters, names_and_tints_are_distinct_and_shared_with_the_church)
{
	const MaterialPalette palette = PlainMatterPalette ();
	EXPECT_EQ (palette.size (), kPlainMatters.size ());
	std::vector<std::array<int, 3>> tints;
	const auto tintOf = [] (const MaterialPalette &p, const std::string &name) {
		const std::unique_ptr<Material> material = p.at (name) ();
		const auto *colour = dynamic_cast<const MaterialColor *> (material.get ());
		EXPECT_NE (colour, nullptr) << name;
		EXPECT_TRUE (colour == nullptr || colour->GetFloatAlpha () == 1.f) << name;
		const auto byte = [] (float c) { return static_cast<int> (std::lround (255.f * c)); };
		return colour ? std::array<int, 3> {byte (colour->GetFloatRed ()), byte (colour->GetFloatGreen ()), byte (colour->GetFloatBlue ())} : std::array<int, 3> {};
	};
	for (const PlainMatter matter : kPlainMatters)
	{
		const std::string name = PlainMatterName (matter);
		EXPECT_EQ (name.find_first_not_of ("abcdefghijklmnopqrstuvwxyz_"), std::string::npos) << name;
		ASSERT_EQ (palette.count (name), 1u) << name;
		tints.push_back (tintOf (palette, name));
	}
	for (std::size_t i = 0; i < tints.size (); ++i)
		for (std::size_t j = 0; j < i; ++j)
		{
			int gap = 0;
			for (std::size_t c = 0; c < 3; ++c)
				gap += std::abs (tints[i][c] - tints[j][c]);
			// Matieres d'un meme edifice : les quatre des temples, ou les cinq de la tholos.
			const bool together = (i < 4) == (j < 4);
			EXPECT_GE (gap, together ? 30 : 1) << PlainMatterName (kPlainMatters[i]) << " et " << PlainMatterName (kPlainMatters[j]);
		}

	const MaterialPalette church = cgarchi::romanesque::MatterPalette ();
	Names common;
	for (const auto &entry : church)
		if (palette.count (entry.first) != 0)
		{
			common.insert (entry.first);
			EXPECT_EQ (tintOf (church, entry.first), tintOf (palette, entry.first)) << entry.first;
		}
	EXPECT_EQ (common, (Names {"pierre_taillee", "enduit", "tuile", "dallage"}));
	EXPECT_THROW (PlainMatterName (static_cast<PlainMatter> (kPlainMatters.size ())), std::invalid_argument);
}

// --- temple ---

// Euthynteria et degre inferieur en poros, frises des porches en Paros.
TEST (TEST_cgarchi_classical_plain_matters, every_part_of_the_hephaisteion_has_its_matter)
{
	const MonumentData data = ParseMonument (cgarchi::TempleHephaistosJson ());
	const MonumentMatterView view (data);
	const KrepisLayout layout = LayoutKrepis (MonumentKrepisSettings (data));
	ASSERT_EQ (layout.steps.size (), 4u);
	std::vector<std::pair<double, int>> byHeight;
	for (int i = 0; i < 4; ++i)
		byHeight.push_back ({layout.steps[static_cast<std::size_t> (i)].zBottom, i});
	std::sort (byHeight.begin (), byHeight.end ());
	for (std::size_t k = 0; k < byHeight.size (); ++k)
		EXPECT_EQ (view.ClassOf ({E::KrepisStep, PeristyleSide::Front, byHeight[k].second}), k < 2 ? "poros" : "marbre_pentelique") << k;

	const MonumentBuild build = BuildMonumentMesh (data);
	std::map<std::string, std::set<E>> elements;
	for (const TempleMeshPart &part : build.parts)
		elements[view.ClassOf (part.address)].insert (part.address.element);
	EXPECT_EQ (elements["poros"], std::set<E> {E::KrepisStep});
	EXPECT_EQ (elements["marbre_paros"], (std::set<E> {E::PorchFrieze, E::ExtensionFrieze}));
	EXPECT_EQ (elements.size (), 3u);
	EXPECT_EQ (view.Classes (), (std::vector<std::string> {"marbre_pentelique", "marbre_paros", "poros"}));
	for (const E foreign : {E::CellaStep, E::CellaFrieze, E::RoofLayer, E::CoverTile, E::Sima, E::Antefix})
		EXPECT_EQ (Message ([&] { view.ClassOf ({foreign, PeristyleSide::Front, 0}); }),
		           "Matiere : element " + std::to_string (static_cast<int> (foreign)) + " sans matiere a l'Hephaisteion");
}

TEST (TEST_cgarchi_classical_plain_matters, the_temple_of_ares_is_of_pentelic_marble)
{
	const MonumentData data = ParseMonument (cgarchi::TempleAresJson ());
	const MonumentMatterView view (data);
	for (const TempleMeshPart &part : BuildMonumentMesh (data).parts)
		EXPECT_EQ (view.ClassOf (part.address), "marbre_pentelique");
	EXPECT_EQ (view.Classes (), std::vector<std::string> {"marbre_pentelique"});
	EXPECT_EQ (Message ([&] { view.ClassOf ({E::Column, PeristyleSide::Front, 0}); }),
	           "Matiere : element " + std::to_string (static_cast<int> (E::Column)) + " sans matiere au temple d'Ares");
}

// L'attribution du Parthenon est celle de MatterView, sous les noms unis.
TEST (TEST_cgarchi_classical_plain_matters, the_parthenon_keeps_its_stones)
{
	const std::map<std::string, std::string> names = {{kPentelicMarble, "marbre_pentelique"}, {kParianMarble, "marbre_paros"}, {kPiraeusStone, "pierre_piree"}};
	const MonumentData data = ParseMonument (cgarchi::TempleParthenonJson ());
	const MonumentMatterView view (data);
	const MatterView textured (data);
	Names met;
	for (const TempleMeshPart &part : BuildMonumentMesh (data).parts)
	{
		const std::string name = view.ClassOf (part.address);
		EXPECT_EQ (name, names.at (textured.ClassOf (part.address)));
		met.insert (name);
	}
	EXPECT_EQ (met.size (), 3u);
	EXPECT_EQ (view.Classes (), (std::vector<std::string> {"marbre_pentelique", "marbre_paros", "pierre_piree"}));
	EXPECT_NE (Message ([&] { view.ClassOf ({E::PorchFrieze, PeristyleSide::Front, 0}); }), "aucun refus");
}

TEST (TEST_cgarchi_classical_plain_matters, another_monument_is_refused_by_name)
{
	MonumentData data = ParseMonument (cgarchi::TempleAresJson ());
	data.monument = "temple-inconnu";
	EXPECT_EQ (Message ([&] { MonumentMatterView view (data); }), "Matiere : aucune matiere pour 'temple-inconnu'");
}

// Meme geometrie avec et sans matieres ; toute face en a une, ou aucune.
TEST (TEST_cgarchi_classical_plain_matters, the_temple_setting_only_adds_materials)
{
	const std::array<std::array<Names, 2>, 3> expected = {{
		{Names {"marbre_pentelique", "poros"}, Names {"marbre_pentelique", "marbre_paros", "poros"}},
		{Names {"marbre_pentelique"}, Names {"marbre_pentelique"}},
		{Names {"marbre_pentelique", "marbre_paros", "pierre_piree"}, Names {"marbre_pentelique", "marbre_paros", "pierre_piree"}},
	}};
	for (int monument = 0; monument < 3; ++monument)
		for (int interior = 0; interior < 2; ++interior)
		{
			SCOPED_TRACE ("monument " + std::to_string (monument) + ", interieur " + std::to_string (interior));
			Temple plain, dressed;
			for (Temple *temple : {&plain, &dressed})
			{
				temple->SetMonument (monument);
				temple->SetInterior (interior != 0);
				temple->SetMaterials (temple == &dressed);
				temple->Regenerate ();
				ASSERT_EQ (temple->LastError (), "");
			}
			EXPECT_EQ (plain.GetMesh ()->GetNMaterials (), 0u);
			EXPECT_TRUE (plain.GetMesh ()->GetVertices () == dressed.GetMesh ()->GetVertices ());
			EXPECT_TRUE (plain.GetMesh ()->GetTriangles () == dressed.GetMesh ()->GetTriangles ());
			EXPECT_EQ (plain.Warnings (), dressed.Warnings ());
			EXPECT_EQ (NamesOf (AreasByName (*dressed.GetMesh ())), expected[static_cast<std::size_t> (monument)][static_cast<std::size_t> (interior)]);
		}
}

// --- revolution et mur ---

// L'arete rendue est celle de l'appelant, que la section soit donnee dans un sens
// ou dans l'autre ; le secteur ajoute ses deux faces radiales.
TEST (TEST_cgarchi_classical_plain_matters, a_revolved_face_knows_its_section_edge)
{
	RevolveOptions full;
	full.segments = 8;
	RevolveOptions sector = full;
	sector.sector = RevolveSector {0.0, 1.5};
	const std::vector<SectionPoint> section = {{0.0, 0.0}, {2.0, 0.0}, {2.0, 1.0}, {0.0, 1.0}};
	const std::vector<SectionPoint> reversed (section.rbegin (), section.rend ());
	for (const std::vector<SectionPoint> &s : {section, reversed})
		for (const RevolveOptions &options : {full, sector})   // l'arete de l'axe n'a pas de face
		{
			std::vector<unsigned> edges;
			const std::unique_ptr<Mesh> mesh = RevolveSection (s, options, &edges);
			ASSERT_EQ (edges.size (), mesh->GetNFaces ());
			const std::vector<float> v = mesh->GetVertices ();
			const std::vector<unsigned> t = mesh->GetTriangles ();
			std::set<unsigned> met;
			for (std::size_t f = 0; f < edges.size (); ++f)
			{
				const Facet facet = FacetOf (v, &t[3 * f]);
				met.insert (edges[f]);
				if (edges[f] == s.size ())
				{
					EXPECT_NEAR (facet.normal[2], 0.0, 1e-6);
					continue;
				}
				const SectionPoint &a = s[edges[f]], &b = s[(edges[f] + 1) % s.size ()];
				const double z = facet.normal[2] > 0.5 ? 1.0 : facet.normal[2] < -0.5 ? 0.0 : -1.0;
				if (z >= 0.0)
					EXPECT_TRUE (a[1] == z && b[1] == z) << f;
				else
					EXPECT_TRUE (a[0] == 2.0 && b[0] == 2.0) << f;
			}
			EXPECT_EQ (met.size (), options.sector ? 4u : 3u);
			// Memes faces sans la sortie.
			EXPECT_TRUE (RevolveSection (s, options)->GetTriangles () == t);
		}
}

// --- tholos ---

namespace
{

// Pieces tournees, dans l'ordre des regles de tholos/v2.
enum class Turned { Step, Stylobate, AltarStep, Altar, PorticoCeiling, Cone, PorticoRoof, Socle, Finial };

std::vector<Turned> TurnedPieces (const Tholos::Settings &s)
{
	std::vector<Turned> pieces (static_cast<std::size_t> (s.steps), Turned::Step);
	pieces.push_back (Turned::Stylobate);
	if (s.type == 0)
		pieces.insert (pieces.end (), {Turned::AltarStep, Turned::AltarStep, Turned::AltarStep, Turned::Altar});
	else
		pieces.push_back (Turned::PorticoCeiling);
	if (s.roof == 1)
		pieces.push_back (Turned::Cone);
	else if (s.type == 1)
		pieces.push_back (Turned::PorticoRoof);
	pieces.insert (pieces.end (), {Turned::Socle, Turned::Finial});
	return pieces;
}

// `up` : composante verticale de la normale de la face.
PlainMatter TurnedMatter (Turned piece, double up)
{
	switch (piece)
	{
	case Turned::Step:
	case Turned::AltarStep:
		return PlainMatter::CutStone;
	case Turned::Stylobate:
		return up > 0.5 ? PlainMatter::Paving : PlainMatter::CutStone;
	case Turned::PorticoCeiling:
		return PlainMatter::Plaster;
	case Turned::Cone:   // dessous plan, pan
		return up < 0.0 ? PlainMatter::Plaster : PlainMatter::Tile;
	case Turned::PorticoRoof:
		return PlainMatter::Tile;
	case Turned::Altar:
	case Turned::Socle:
	case Turned::Finial:
		return PlainMatter::Marble;
	}
	throw std::logic_error ("piece tournee inconnue");
}

} // namespace

// Chaque face : matiere attendue de sa piece, de sa position et de sa normale.
TEST (TEST_cgarchi_classical_plain_matters, every_face_of_the_tholos_has_its_matter)
{
	for (const Tholos::Settings &s : TholosCases ())
	{
		SCOPED_TRACE (Label (s));
		std::map<std::string, std::map<PlainMatter, double>> areas;
		std::size_t wrong = 0;
		double floorArea = 0.0, stylobateArea = 0.0;
		const std::vector<Turned> turned = TurnedPieces (s);
		std::size_t rank = 0;   // de la piece tournee en cours
		for (const Piece &piece : TholosPieces (s))
		{
			if (piece.terminal == "tholos.revolution")
				ASSERT_LE (++rank, turned.size ());
			for (std::size_t f = 0; f < piece.facets.size (); ++f)
			{
				const Facet &facet = piece.facets[f];
				const PlainMatter matter = piece.matters[f];
				const double up = facet.normal[2], out = Outward (facet);
				areas[piece.terminal][matter] += facet.area;
				if (piece.terminal == "tholos.pose" || piece.terminal == "tholos.entablement")
					wrong += matter != PlainMatter::Marble;
				else if (piece.terminal == "tholos.piedestal")
					wrong += matter != PlainMatter::CutStone;
				else if (piece.terminal == "tholos.mur" || piece.terminal == "tholos.tambour")
				{
					// Parements : normale radiale a l'angle d'une facette pres.
					const bool inside = std::fabs (up) < 1e-3 && out < -0.99;
					wrong += matter != (inside ? PlainMatter::Plaster : PlainMatter::CutStone);
				}
				else if (piece.terminal == "tholos.coupole")
				{
					const bool inside = up < 0.999 && up > -0.999 ? out < 0.0 : up < 0.0 && std::hypot (facet.centre[0], facet.centre[1]) < 0.05 * facet.centre[2];
					const bool base = up < -0.999 && !inside;
					wrong += matter != (inside && !base ? PlainMatter::Plaster : PlainMatter::Tile);
				}
				else
				{
					ASSERT_EQ (piece.terminal, "tholos.revolution");
					wrong += matter != TurnedMatter (turned[rank - 1], up);
					// Le dallage est a z = 0, et rien d'autre n'y est tourne vers le haut.
					if (std::fabs (facet.centre[2]) < 1e-6 && up > 0.5)
						floorArea += facet.area;
					if (matter == PlainMatter::Paving)
						stylobateArea += facet.area;
				}
			}
		}
		EXPECT_EQ (rank, turned.size ());
		EXPECT_EQ (wrong, 0u);
		EXPECT_GT (floorArea, 0.0);
		EXPECT_NEAR (floorArea, stylobateArea, 1e-9);
		if (s.type == 1)
		{
			EXPECT_GT (areas["tholos.mur"][PlainMatter::Plaster], 0.0);
			EXPECT_GT (areas["tholos.mur"][PlainMatter::CutStone], areas["tholos.mur"][PlainMatter::Plaster]);
		}
		if (s.roof == 0)
		{
			EXPECT_GT (areas["tholos.coupole"][PlainMatter::Plaster], 0.0);
			EXPECT_GT (areas["tholos.coupole"][PlainMatter::Tile], areas["tholos.coupole"][PlainMatter::Plaster]);
		}
		else
			EXPECT_GT (areas["tholos.revolution"][PlainMatter::Tile], 0.0);   // pan du cone
	}
}

TEST (TEST_cgarchi_classical_plain_matters, the_tholos_setting_only_adds_materials)
{
	for (const Tholos::Settings &s : TholosCases ())
	{
		SCOPED_TRACE (Label (s));
		Tholos::Settings none = s;
		none.materials = 1;
		Tholos plain, dressed;
		plain.SetSettings (none);
		dressed.SetSettings (s);
		plain.Regenerate ();
		dressed.Regenerate ();
		ASSERT_EQ (dressed.LastError (), "");
		EXPECT_EQ (plain.GetMesh ()->GetNMaterials (), 0u);
		EXPECT_TRUE (plain.GetMesh ()->GetVertices () == dressed.GetMesh ()->GetVertices ());
		EXPECT_TRUE (plain.GetMesh ()->GetTriangles () == dressed.GetMesh ()->GetTriangles ());
		EXPECT_EQ (plain.PieceCount (), dressed.PieceCount ());
		EXPECT_EQ (NamesOf (AreasByName (*dressed.GetMesh ())), (Names {"marbre", "pierre_taillee", "enduit", "tuile", "dallage"}));

		// Les materiaux du maillage sont ceux des pieces, dans l'ordre des faces.
		std::vector<std::string> names;
		for (const Piece &piece : TholosPieces (s))
			for (const PlainMatter matter : piece.matters)
				names.push_back (PlainMatterName (matter));
		EXPECT_TRUE (names == FaceNames (*dressed.GetMesh ()));
	}
}

// Un GLB des deux formes : un materiau et une primitive par matiere.
TEST (TEST_cgarchi_classical_plain_matters, a_glb_names_the_matters)
{
	const auto jsonOf = [] (const Mesh &mesh) {
		const std::string bytes = MeshIO::export_glb_bytes (BuildCreaseSplitMesh (mesh, 22.f));
		std::uint32_t length = 0;
		for (int k = 3; k >= 0; --k)
			length = length << 8 | static_cast<unsigned char> (bytes.at (12 + static_cast<std::size_t> (k)));
		return bytes.substr (20, length);
	};
	const auto count = [] (const std::string &text, const std::string &what) {
		std::size_t n = 0;
		for (std::size_t at = text.find (what); at != std::string::npos; at = text.find (what, at + 1))
			++n;
		return n;
	};
	Tholos tholos;
	Tholos::Settings s;
	s.materials = 0;
	tholos.SetSettings (s);
	tholos.Regenerate ();
	Temple temple;
	temple.SetInterior (false);
	temple.SetMonument (2);
	temple.SetMaterials (true);
	temple.Regenerate ();
	const std::vector<std::pair<const Mesh *, Names>> cases = {
		{tholos.GetMesh (), {"marbre", "pierre_taillee", "enduit", "tuile", "dallage"}},
		{temple.GetMesh (), {"marbre_pentelique", "marbre_paros", "pierre_piree"}}};
	for (const auto &[mesh, names] : cases)
	{
		const std::string json = jsonOf (*mesh);
		for (const std::string &name : names)
			EXPECT_EQ (count (json, "\"name\":\"" + name + "\""), 1u) << name;
		EXPECT_EQ (count (json, "\"indices\":"), names.size ());
	}
}

// Une matiere inconnue, ou un nombre de matieres qui n'est pas celui des aretes,
// est un refus du terminal.
TEST (TEST_cgarchi_classical_plain_matters, a_wrong_matter_list_is_refused)
{
	const auto refusal = [] (const std::string &matters) -> std::string {
		const std::string text =
			"grammar essai/v2\nuses tholos\naxiom A\nA --> {\n"
			"  tholos.colonne(\"ionique\") {\n    module = 0.5 m\n    elancement = 1 ratio\n  } -> co\n"
			"  tholos.anneau(co) {\n    rayon = 4.3 m\n    colonnes = 12 1\n    phase = 285 deg\n  } -> an\n"
			"  tholos.revolution(an, \"" + matters + "\") {\n"
			"    section = polygone u [0, 1, 1, 0] h [0, 0, 1, 1] m\n    segments = 32 1\n  }\n}\n";
		auto registry = std::make_shared<sg::LibraryRegistry> ();
		registry->Add (sg::TholosLibrary ());
		try
		{
			sg::MeshSink sink;
			sg::Derive (sg::Instantiate (sg::LoadGrammar (text, "essai", registry), {}), sink);
		}
		catch (const std::exception &e)
		{
			return e.what ();
		}
		return "aucun refus";
	};
	EXPECT_EQ (refusal ("marbre"), "aucun refus");
	EXPECT_EQ (refusal ("marbre tuile tuile enduit"), "aucun refus");
	EXPECT_NE (refusal ("granit").find ("matiere \"granit\" inconnue"), std::string::npos) << refusal ("granit");
	EXPECT_NE (refusal ("marbre tuile").find ("2 matieres pour une section de 4 aretes"), std::string::npos) << refusal ("marbre tuile");
	EXPECT_NE (refusal ("").find ("0 matieres"), std::string::npos) << refusal ("");
}
