// Matieres de la petite eglise romane (romanesque_materials.h,
// ApplyRomanMaterials ; registre RM-16 a RM-21, RM-34 et RM-55 de
// src/cgarchi/docs/romanesque_church_implementation.md).
//
//   une matiere par face, posee par le constructeur, gardee par la fusion, le
//       dedoublement des sommets et l'export GLB ;
//   dehors et dedans : lancer d'un rayon vertical depuis des points des faces ;
//   symetrie nord-sud ; `materiaux = non` : ni materiau, ni parement partage.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include <cgarchi/parameterized_romanesque_church.h>
#include <cgarchi/romanesque_materials.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_roman.h>

#include "../src/cgmesh/material.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_crease_normals.h"
#include "../src/cgmesh/mesh_io.h"
#include "romanesque_church_forms.h"
#include "romanesque_matter_checks.h"

namespace sg = cgarchi::shape_grammar;
namespace rc = romanesque_checks;
using cgarchi::romanesque::Matter;
using Church = cgarchi::ParameterizedRomanesqueChurch;

namespace
{

const std::vector<std::string> kBelfries = {"mur", "tour", "aucun"};

using rc::Facet;
using rc::Model;
using rc::PointsBefore;
using rc::UpRay;

Model ModelOf (const sg::GrammarParameters &params)
{
	return rc::ModelOf (sg::RomanesqueChurchGrammar (), rc::RoundChurch (params));
}

// Dans oeuvre : la nef sous son toit, l'abside sous le cul-de-four, ou le sanctuaire carre sous son berceau.
bool InsideChurch (const Model &m, const rc::V3 &q)
{
	const auto v = [&] (const char *name) { return m.values.at (name); };
	const double xInt = v ("longueur") / 2.0, yInt = v ("largeur") / 2.0, e = v ("epaisseur");
	if (std::fabs (q[0]) < xInt && std::fabs (q[1]) < yInt)
		return q[2] < v ("hauteur") + (yInt + e - std::fabs (q[1])) * v ("pente");
	const double dx = q[0] - xInt - e, up = std::max (0.0, q[2] - v ("hauteurAbside")), r = v ("abside") / 2.0;
	if (m.choices.at ("chevet") == "carre")
		return dx > 0.0 && dx < 2.0 * r && std::fabs (q[1]) < r && q[1] * q[1] + up * up < r * r;
	return dx > 0.0 && dx * dx + q[1] * q[1] + up * up < r * r;
}

std::map<Matter, double> Areas (const Model &m)
{
	std::map<Matter, double> areas;
	for (const Facet &f : m.facets)
		areas[f.matter] += f.area;
	return areas;
}

const std::vector<sg::GrammarParameters> kSettings = {
	{},
	{{"saillie", "0"}, {"fenetreFacade", "non"}, {"segments", "32"}},
	{{"pente", "1"}, {"baies", "1"}, {"ressauts", "0"}, {"elancement", "2"}},
	{{"epaisseur", "0.6"}, {"ressauts", "1"}, {"abside", "5"}, {"hauteurAbside", "3.4"}, {"ebrasement", "1"}},
	{{"largeur", "12"}, {"hauteur", "7"}, {"abside", "10"}, {"segments", "32"}},
	{{"largeur", "8"}, {"hauteur", "9"}, {"abside", "6"}, {"hauteurAbside", "4.5"}, {"travees", "3"}, {"pente", "0.2"}},
};

std::vector<sg::GrammarParameters> Cases ()
{
	std::vector<sg::GrammarParameters> cases;
	for (const std::string &belfry : kBelfries)
		for (sg::GrammarParameters params : kSettings)
		{
			params["clocher"] = belfry;
			cases.push_back (params);
		}
	return cases;
}

std::string Text (const sg::GrammarParameters &params)
{
	std::string text;
	for (const auto &[name, value] : params)
		text += name + "=" + value + " ";
	return text;
}

double MeshArea (const Mesh &mesh, unsigned face)
{
	rc::V3 p[3];
	for (int k = 0; k < 3; ++k)
	{
		const std::size_t v = 3 * static_cast<std::size_t> (mesh.GetFaceVertex (face, static_cast<unsigned> (k)));
		p[k] = {mesh.GetVertices ()[v], mesh.GetVertices ()[v + 1], mesh.GetVertices ()[v + 2]};
	}
	return rc::Length (rc::Cross (rc::Sub (p[1], p[0]), rc::Sub (p[2], p[0]))) / 2.0;
}

// Aire par nom de materiau ; "" pour une face sans materiau.
std::map<std::string, double> AreasByName (const Mesh &mesh)
{
	std::map<std::string, double> areas;
	for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
	{
		const Material *material = mesh.GetMaterial (static_cast<unsigned> (mesh.GetFaceMaterialId (f)));
		areas[material ? material->GetName () : std::string ()] += MeshArea (mesh, f);
	}
	return areas;
}

// Celles qu'un edifice roman peut porter : toutes, sauf l'ardoise de l'eglise gothique.
const std::vector<Matter> kRomanesque = [] {
	std::vector<Matter> matters;
	for (const Matter matter : cgarchi::romanesque::kMatters)
		if (matter != Matter::Slate)
			matters.push_back (matter);
	return matters;
}();

} // namespace

TEST (TEST_cgarchi_romanesque_materials, each_matter_has_a_name_and_a_colour_of_its_own)
{
	const cgarchi::classical::MaterialPalette palette = cgarchi::romanesque::MatterPalette ();
	EXPECT_EQ (palette.size (), cgarchi::romanesque::kMatters.size ());
	std::set<std::array<float, 3>> colours;
	for (const Matter matter : cgarchi::romanesque::kMatters)
	{
		const std::string name = cgarchi::romanesque::MatterName (matter);
		EXPECT_EQ (cgarchi::romanesque::MatterNamed (name), matter) << name;
		EXPECT_EQ (name.find_first_not_of ("abcdefghijklmnopqrstuvwxyz_"), std::string::npos) << name;
		ASSERT_EQ (palette.count (name), 1u) << name;
		const std::unique_ptr<Material> material = palette.at (name) ();
		const auto *colour = dynamic_cast<const MaterialColor *> (material.get ());
		ASSERT_NE (colour, nullptr) << name;
		EXPECT_FLOAT_EQ (colour->GetFloatAlpha (), matter == Matter::Glass ? 0.4f : 1.0f) << name;
		colours.insert ({colour->GetFloatRed (), colour->GetFloatGreen (), colour->GetFloatBlue ()});
		// Teintes du registre des matieres sans image, que rien d'autre ne montre.
		const std::map<Matter, std::array<float, 3>> plain = {{Matter::Glass, {186, 205, 196}}, {Matter::Iron, {62, 60, 60}}, {Matter::Bronze, {134, 108, 58}},
		                                                     {Matter::Slate, {88, 98, 112}}};
		ASSERT_EQ (plain.count (matter) == 0, cgarchi::romanesque::MatterHasImage (matter)) << name;
		if (const auto tint = plain.find (matter); tint != plain.end ())
		{
			EXPECT_NEAR (colour->GetFloatRed () * 255.0f, tint->second[0], 0.6f) << name;
			EXPECT_NEAR (colour->GetFloatGreen () * 255.0f, tint->second[1], 0.6f) << name;
			EXPECT_NEAR (colour->GetFloatBlue () * 255.0f, tint->second[2], 0.6f) << name;
		}
	}
	EXPECT_EQ (colours.size (), cgarchi::romanesque::kMatters.size ());
	EXPECT_FALSE (cgarchi::romanesque::MatterNamed ("marbre").has_value ());
}

// Matiere des pieces d'une seule matiere, et de chaque type de face des autres,
// reconnu par sa position.
TEST (TEST_cgarchi_romanesque_materials, each_kind_of_face_has_the_matter_of_the_register)
{
	const Model m = ModelOf ({});
	const auto near = [] (double a, double b) { return std::fabs (a - b) < 1e-4; };
	const auto all = [&] (const Facet &f, int k, double at) { return near (f.p[0][k], at) && near (f.p[1][k], at) && near (f.p[2][k], at); };
	const auto matterOf = [&] (const std::string &terminal, const std::function<bool (const Facet &)> &which) {
		std::set<Matter> found;
		for (const Facet &f : m.facets)
			if (f.terminal == terminal && which (f))
				found.insert (f.matter);
		return found;
	};
	const auto any = [] (const Facet &) { return true; };
	const std::set<Matter> stone {Matter::CutStone}, rubble {Matter::Rubble}, plaster {Matter::Plaster}, tile {Matter::Tile};
	EXPECT_EQ (matterOf ("roman.sol", any), std::set<Matter> {Matter::Paving});
	EXPECT_EQ (matterOf ("roman.boite", any), stone);
	EXPECT_EQ (matterOf ("roman.prisme", any), (std::set<Matter> {Matter::CutStone, Matter::Tile}));
	EXPECT_EQ (matterOf ("roman.prisme", [&] (const Facet &f) { return all (f, 0, 8.15); }), tile);
	EXPECT_EQ (matterOf ("roman.prisme", [&] (const Facet &f) { return all (f, 0, -8.0); }), stone);   // chaperon
	for (const char *terminal : {"roman.moulure", "roman.corbeau", "roman.anneau", "roman.claveau", "roman.piedroit", "roman.harpe", "roman.assise",
	                             "roman.chapiteau", "roman.archivolte", "roman.linteau", "roman.tympan"})
		EXPECT_EQ (matterOf (terminal, any), stone) << terminal;
	// Pieces tournees : bases et futs devant la facade, yeux des pentures dedans, cloches et battants au-dessus du toit.
	const auto turned = [&] (double low, double high, double x0, double x1) {
		return matterOf ("roman.tournee", [=] (const Facet &f) { return f.p[0][2] > low && f.p[0][2] < high && f.p[0][0] > x0 && f.p[0][0] < x1; });
	};
	EXPECT_EQ (turned (0.0, 7.0, -8.0, -7.3), stone);
	EXPECT_EQ (turned (0.0, 7.0, -7.1, 7.0), std::set<Matter> {Matter::Iron});
	EXPECT_EQ (turned (7.0, 12.0, -8.0, 7.0), (std::set<Matter> {Matter::Iron, Matter::Bronze}));
	// Panneaux : vantaux de bois et leurs pentures a l'ouest, contre la facade ; verre et barlotieres ailleurs.
	const auto panels = [&] (bool door) {
		return matterOf ("roman.panneau", [=] (const Facet &f) { return (f.p[0][2] < 2.5 && f.p[0][0] < -6.8 && std::fabs (f.p[0][1]) < 2.0) == door; });
	};
	EXPECT_EQ (panels (true), (std::set<Matter> {Matter::Timber, Matter::Iron}));
	EXPECT_EQ (panels (false), (std::set<Matter> {Matter::Glass, Matter::Iron}));
	EXPECT_EQ (matterOf ("roman.bois", any), std::set<Matter> {Matter::Timber});
	EXPECT_EQ (matterOf ("roman.mur", [&] (const Facet &f) { return all (f, 1, -3.9) || all (f, 1, 3.9); }), rubble);
	EXPECT_EQ (matterOf ("roman.mur", [&] (const Facet &f) { return all (f, 1, -3.0) || all (f, 1, 3.0); }), plaster);
	EXPECT_EQ (matterOf ("roman.mur", [&] (const Facet &f) { return all (f, 0, -7.9); }), rubble);
	EXPECT_EQ (matterOf ("roman.mur", [&] (const Facet &f) { return all (f, 0, 7.0) && f.n[0] < 0.0; }), plaster);
	// Faces annulaires des ressauts, a 0,22 et 0,44 m dans la facade.
	EXPECT_EQ (matterOf ("roman.mur", [&] (const Facet &f) { return all (f, 0, -7.68) || all (f, 0, -7.46); }), stone);
	// Joues des fenetres de la nef : tableau et ebrasement.
	const auto windows = [&] (const Facet &f) { return std::fabs (f.p[0][0]) < 6.9 && f.p[0][2] > 1.0 && f.p[0][2] < 5.0 && std::fabs (f.n[1]) < 0.9; };
	EXPECT_EQ (matterOf ("roman.mur", windows), stone);
	// Revers de la facade : enduit sous le toit de la nef, moellon au-dessus.
	const auto back = [&] (bool above) {
		return matterOf ("roman.mur", [&] (const Facet &f) {
			const double z = (f.p[0][2] + f.p[1][2] + f.p[2][2]) / 3.0, y = (f.p[0][1] + f.p[1][1] + f.p[2][1]) / 3.0;
			return all (f, 0, -7.0) && f.n[0] > 0.0 && (z > 6.1 + (3.9 - std::fabs (y)) * 0.4) == above;
		});
	};
	EXPECT_EQ (back (false), plaster);
	EXPECT_EQ (back (true), rubble);
	// Pignon est, parement exterieur : enduit autour de l'arc, moellon au-dela.
	EXPECT_EQ (matterOf ("roman.mur", [&] (const Facet &f) { return all (f, 0, 7.9); }), (std::set<Matter> {Matter::Rubble, Matter::Plaster}));

	const auto radius = [] (const rc::V3 &p) { return std::hypot (p[0] - 7.9, p[1]); };
	const auto onRadius = [&] (const Facet &f, double r) { return near (radius (f.p[0]), r) && near (radius (f.p[1]), r) && near (radius (f.p[2]), r); };
	EXPECT_EQ (matterOf ("roman.abside", [&] (const Facet &f) { return onRadius (f, 3.15); }), rubble);
	EXPECT_EQ (matterOf ("roman.abside", [&] (const Facet &f) { return onRadius (f, 2.25); }), plaster);
	// Couronnement : parement, cul-de-four, couverture, egout et dessous du debord.
	const auto crown = [&] (const std::function<bool (const Facet &)> &which) {
		return matterOf ("roman.couronnement", [&] (const Facet &f) { return !all (f, 0, 7.9) && which (f); });
	};
	EXPECT_EQ (crown ([&] (const Facet &f) { return onRadius (f, 3.15); }), rubble);
	EXPECT_EQ (crown ([&] (const Facet &f) { return onRadius (f, 3.45); }), tile);
	EXPECT_EQ (crown ([&] (const Facet &f) { return f.n[2] > 0.5; }), tile);
	EXPECT_EQ (crown ([&] (const Facet &f) { return f.n[2] < -0.5 && radius (f.p[0]) > 3.0 && f.p[0][2] > 3.7; }), tile);
	EXPECT_EQ (crown ([&] (const Facet &f) {
		           const auto on = [&] (const rc::V3 &p) { return near (std::hypot (radius (p), p[2] - 3.6), 2.25); };
		           return on (f.p[0]) && on (f.p[1]) && on (f.p[2]);
	           }), plaster);
	EXPECT_EQ (matterOf ("roman.couronnement", [&] (const Facet &f) { return all (f, 0, 7.9) || all (f, 2, 3.6); }), rubble);
}

TEST (TEST_cgarchi_romanesque_materials, every_matter_covers_some_area)
{
	for (const sg::GrammarParameters &params : Cases ())
	{
		const std::map<Matter, double> areas = Areas (ModelOf (params));
		for (const Matter matter : kRomanesque)
		{
			const double area = areas.count (matter) ? areas.at (matter) : 0.0;
			if (matter == Matter::Bronze && params.at ("clocher") == "aucun")
				EXPECT_EQ (area, 0.0) << Text (params);
			else
				EXPECT_GT (area, matter == Matter::Iron || matter == Matter::Bronze ? 0.5 : 1.0) << cgarchi::romanesque::MatterName (matter) << " " << Text (params);
		}
	}
}

// Une face non enfouie dans une autre piece est vue de dedans ou de dehors :
// dedans, un mur est enduit ou en pierre taillee ; dehors, jamais d'enduit, et un
// enduit n'a jamais le ciel au-dessus de lui.
TEST (TEST_cgarchi_romanesque_materials, no_plaster_is_seen_outside_and_no_rubble_inside)
{
	std::vector<sg::GrammarParameters> cases = Cases ();
	for (const sg::GrammarParameters &square : std::vector<sg::GrammarParameters> {{}, {{"clocher", "tour"}}, {{"clocher", "tour"}, {"fleche", "batiere"}}, {{"pignonPortail", "oui"}}, {{"fenetresAbside", "0"}, {"marches", "0"}, {"corniche", "non"}}})
	{
		cases.push_back (square);
		cases.back ()["chevet"] = "carre";
	}
	for (const sg::GrammarParameters &params : cases)
	{
		const Model m = ModelOf (params);
		const UpRay ray (m.facets);
		std::size_t plaster = 0, rubble = 0, plasterOutside = 0, plasterUnderSky = 0, rubbleInside = 0;
		for (const Facet &f : m.facets)
		{
			if (f.matter != Matter::Plaster && f.matter != Matter::Rubble)
				continue;
			for (const rc::V3 &q : PointsBefore (f))
			{
				const UpRay::Result up = ray.From (q);
				if (up.winding > 0)
					continue;
				const bool inside = InsideChurch (m, q);
				if (f.matter == Matter::Plaster)
				{
					++plaster;
					plasterOutside += inside ? 0 : 1;
					plasterUnderSky += up.sky ? 1 : 0;
				}
				else
				{
					++rubble;
					rubbleInside += inside ? 1 : 0;
				}
			}
		}
		EXPECT_GT (plaster, 1000u) << Text (params);
		EXPECT_GT (rubble, 1000u) << Text (params);
		EXPECT_EQ (plasterOutside, 0u) << "enduit dehors, sur " << plaster << " points ; " << Text (params);
		EXPECT_EQ (plasterUnderSky, 0u) << "enduit sous le ciel, sur " << plaster << " points ; " << Text (params);
		EXPECT_EQ (rubbleInside, 0u) << "moellon dedans, sur " << rubble << " points ; " << Text (params);
	}
}

// Dans un meme plan, enduit et moellon ne se rencontrent que sous une autre piece :
// aucune limite visible, meme etroite, au milieu d'un parement.
TEST (TEST_cgarchi_romanesque_materials, plaster_meets_rubble_in_a_plane_only_where_it_is_hidden)
{
	for (const sg::GrammarParameters &params : Cases ())
	{
		const rc::Tally seams = rc::VisibleSeams (ModelOf (params));
		EXPECT_GT (seams.tested, 50u) << Text (params);
		EXPECT_EQ (seams.bad, 0u) << "sur " << seams.tested << " points ; " << Text (params);
	}
}

// Pignon est : la ligne de partage reste a 0,099 m au moins du cul-de-four, sous le
// dessus du toit de l'abside et dans l'epaisseur de son mur, cotes prises sur le
// couronnement tel que maille.
TEST (TEST_cgarchi_romanesque_materials, the_line_of_the_east_gable_keeps_its_margin)
{
	std::vector<sg::GrammarParameters> cases = kSettings;
	for (const char *slope : {"0.4", "1", "1.085", "1.2"})
		for (const char *segments : {"32", "40", "96"})
			cases.push_back ({{"largeur", "12"}, {"hauteur", "7"}, {"abside", "10"}, {"epaisseur", "0.5"}, {"ressauts", "1"}, {"pente", slope}, {"segments", segments}});
	for (const sg::GrammarParameters &params : cases)
	{
		SCOPED_TRACE (Text (params));
		const Model m = ModelOf (params);
		const auto v = [&] (const char *name) { return m.values.at (name); };
		const double x = v ("longueur") / 2.0 + v ("epaisseur"), r = v ("abside") / 2.0, foot = v ("hauteurAbside"), slope = v ("pente");
		// Cul-de-four et faite du couronnement, dans le plan du pignon.
		std::vector<rc::V3> vault;
		double ridge = 0.0;
		for (const rc::Piece &piece : m.pieces)
			if (piece.terminal == "roman.couronnement")
				for (const rc::V3 &p : piece.v)
					if (std::fabs (p[0] - x) < 1e-4)
					{
						ridge = std::max (ridge, p[2]);
						if (std::fabs (std::hypot (p[1], p[2] - foot) - r) < 1e-4)
							vault.push_back (p);
					}
		std::sort (vault.begin (), vault.end (), [] (const rc::V3 &a, const rc::V3 &b) { return a[1] < b[1]; });
		ASSERT_GT (vault.size (), 16u);
		std::set<rc::V3> line, rest;
		for (const Facet &f : m.facets)
			if (f.terminal == "roman.mur" && f.n[0] > 0.999)
				for (const rc::V3 &p : f.p)
					if (std::fabs (p[0] - x) < 1e-4)
						(f.matter == Matter::Plaster ? line : rest).insert (p);
		// De pied a pied, du sud au nord.
		std::vector<rc::V3> shared;
		std::set_intersection (line.begin (), line.end (), rest.begin (), rest.end (), std::back_inserter (shared));
		std::sort (shared.begin (), shared.end (), [] (const rc::V3 &a, const rc::V3 &b) { return a[1] != b[1] ? a[1] < b[1] : (a[1] < 0.0) == (a[2] < b[2]); });
		ASSERT_GT (shared.size (), 8u);
		double toVault = 1e9, toRoof = 1e9, toWall = 1e9;
		for (std::size_t i = 0; i + 1 < shared.size (); ++i)
			for (int k = 0; k <= 20; ++k)
			{
				const double t = k / 20.0;
				const rc::V3 q = {x, shared[i][1] + t * (shared[i + 1][1] - shared[i][1]), shared[i][2] + t * (shared[i + 1][2] - shared[i][2])};
				toRoof = std::min (toRoof, ridge - slope * std::fabs (q[1]) - q[2]);
				toWall = std::min (toWall, r + v ("epaisseur") - std::fabs (q[1]));
				if (q[2] < foot)
				{
					toVault = std::min (toVault, std::fabs (q[1]) - r);
					continue;
				}
				for (std::size_t j = 0; j + 1 < vault.size (); ++j)
				{
					const rc::V3 d = rc::Sub (vault[j + 1], vault[j]), e = rc::Sub (q, vault[j]);
					const double s = std::clamp (rc::Dot (e, d) / rc::Dot (d, d), 0.0, 1.0);
					toVault = std::min (toVault, std::hypot (e[1] - s * d[1], e[2] - s * d[2]));
				}
			}
		EXPECT_GE (toVault, 0.099);
		EXPECT_GE (toRoof, 0.1);
		EXPECT_GE (toWall, 0.1);
	}
}

TEST (TEST_cgarchi_romanesque_materials, matters_are_symmetric_north_to_south)
{
	for (const std::string &belfry : kBelfries)
	{
		const rc::Tally mirror = rc::UnmirroredMatters (ModelOf ({{"clocher", belfry}}));
		EXPECT_GT (mirror.tested, 2000u) << belfry;
		EXPECT_EQ (mirror.bad, 0u) << belfry << ", sur " << mirror.tested;
	}
}

// Sans materiaux, les pieces sont les memes, a l'exception des deux parements
// partages (RM-20) : meme volume, memes sommets, plus ceux des lignes.
TEST (TEST_cgarchi_romanesque_materials, only_the_two_shared_faces_are_cut_otherwise)
{
	enum { kWest = 3, kEast = 4 };
	for (sg::GrammarParameters params : Cases ())
	{
		const Model with = ModelOf (params);
		params["materiaux"] = "non";
		const Model without = ModelOf (params);
		ASSERT_EQ (with.pieces.size (), without.pieces.size ());
		for (std::size_t i = 0; i < with.pieces.size (); ++i)
		{
			SCOPED_TRACE (Text (params) + "piece " + std::to_string (i));
			const rc::Piece &a = with.pieces[i], &b = without.pieces[i];
			if (i != kEast && !(i == kWest && params["clocher"] == "mur"))
			{
				EXPECT_EQ (a.v, b.v);
				EXPECT_EQ (a.f, b.f);
				EXPECT_EQ (with.matters[i], without.matters[i]);
				continue;
			}
			EXPECT_EQ (rc::Defect (a), "");
			EXPECT_NEAR (rc::Volume (a), rc::Volume (b), 2e-5);
			const std::set<rc::V3> cut (a.v.begin (), a.v.end ()), plain (b.v.begin (), b.v.end ());
			EXPECT_TRUE (std::includes (cut.begin (), cut.end (), plain.begin (), plain.end ()));
			for (const rc::V3 &v : cut)
				if (plain.count (v) == 0)
					EXPECT_NEAR (v[0], (i == kEast ? 1.0 : -1.0) * (with.values.at ("longueur") / 2.0 + (i == kEast ? with.values.at ("epaisseur") : 0.0)), 1e-5);
			EXPECT_EQ (cut.size () - plain.size (), i == kWest ? 3u : static_cast<std::size_t> (with.values.at ("segments")) / 2 + 3);
		}
	}
}

// Les materiaux de la forme sont ceux des pieces, dans le maillage fusionne, puis
// une fois ses sommets dedoubles aux aretes vives.
TEST (TEST_cgarchi_romanesque_materials, the_shape_and_its_creased_copy_carry_the_matters_of_the_pieces)
{
	for (int belfry = 0; belfry < 3; ++belfry)
	{
		Church church;
		Church::Settings s;
		s.belfry = belfry;
		church.SetSettings (s);
		church.Regenerate ();
		ASSERT_EQ (church.LastError (), "");
		const Mesh &mesh = *church.GetMesh ();
		const Mesh creased = BuildCreaseSplitMesh (mesh, 22.f);
		const Model m = ModelOf (cgarchi::RomanesqueChurchGrammarParameters (s));
		ASSERT_EQ (mesh.GetNFaces (), m.facets.size ());
		ASSERT_EQ (creased.GetNFaces (), m.facets.size ());
		for (const Mesh *copy : {&mesh, &creased})
		{
			EXPECT_EQ (copy->GetNMaterials (), kRomanesque.size () - (belfry == 2 ? 1 : 0));   // sans cloche, pas de bronze
			std::size_t wrong = 0;
			for (unsigned f = 0; f < copy->GetNFaces (); ++f)
			{
				const Material *material = copy->GetMaterial (static_cast<unsigned> (copy->GetFaceMaterialId (f)));
				wrong += material && material->GetName () == cgarchi::romanesque::MatterName (m.facets[f].matter) ? 0 : 1;
			}
			EXPECT_EQ (wrong, 0u) << (copy == &mesh ? "maillage" : "copie") << ", clocher " << belfry;
		}
	}
}

TEST (TEST_cgarchi_romanesque_materials, the_setting_gives_back_the_plain_model)
{
	Church church;
	EXPECT_EQ (AreasByName (*church.GetMesh ()).count (""), 0u);
	Church::Settings s = rc::RoundSettings (Church::Settings ());
	s.materials = 1;
	church.SetSettings (s);
	church.Regenerate ();
	EXPECT_EQ (church.LastError (), "");
	EXPECT_EQ (church.GetMesh ()->GetNMaterials (), 0u);
	const std::map<std::string, double> plain = AreasByName (*church.GetMesh ());
	EXPECT_EQ (plain.size (), 1u);
	EXPECT_EQ (plain.count (""), 1u);
	// Nombre de faces du modele uni, par clocher.
	const std::array<unsigned, 3> faces = {7114, 8044, 6854};   // sans parement partage, charpente, tuiles faitieres, decor, vantaux, vitrages ni cloches
	s.doorLeaves = 2;
	s.ridgeTiles = s.glazing = s.bells = s.cornices = s.stringCourses = s.openingSurrounds = s.quoins = s.portalColumns = s.tympanum = 1;
	for (int belfry = 0; belfry < 3; ++belfry)
		for (const int framing : {0, 1})
		{
			s.belfry = belfry;
			s.roofFraming = framing;
			church.SetSettings (s);
			church.Regenerate ();
			EXPECT_EQ (church.GetMesh ()->GetNFaces (), faces[static_cast<std::size_t> (belfry)] + (framing == 0 ? 88u * 12 : 0u));
			EXPECT_EQ (church.GetMesh ()->GetNMaterials (), 0u);
		}
	// Sans charpente, vantaux, vitrages ni cloches, la table des materiaux ne porte ni bois, ni verre, ni fer, ni bronze.
	s = rc::RoundSettings (Church::Settings ());
	s.doorLeaves = 2;
	s.ridgeTiles = s.glazing = s.bells = s.roofFraming = s.cornices = s.stringCourses = s.openingSurrounds = s.quoins = s.portalColumns = s.tympanum = 1;
	church.SetSettings (s);
	church.Regenerate ();
	EXPECT_EQ (church.GetMesh ()->GetNFaces (), 7222u);
	const std::map<std::string, double> bare = AreasByName (*church.GetMesh ());
	EXPECT_EQ (bare.size (), kRomanesque.size () - 4);
	EXPECT_EQ (bare.count ("bois") + bare.count ("verre") + bare.count ("fer") + bare.count ("bronze"), 0u);
	EXPECT_EQ (church.GetMesh ()->GetNMaterials (), kRomanesque.size () - 4);
}

// Un GLB porte un materiau et une primitive par matiere, sous son nom.
TEST (TEST_cgarchi_romanesque_materials, a_glb_names_every_matter)
{
	const auto jsonOf = [] (const Mesh &mesh) {
		const std::string bytes = MeshIO::export_glb_bytes (mesh);
		EXPECT_GT (bytes.size (), 20u);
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
	Church church;
	const std::string json = jsonOf (*church.GetMesh ());
	for (const Matter matter : kRomanesque)
		EXPECT_EQ (count (json, std::string ("\"name\":\"") + cgarchi::romanesque::MatterName (matter) + "\""), 1u);
	EXPECT_EQ (count (json, "\"indices\":"), kRomanesque.size ());

	Church::Settings s;
	s.materials = 1;
	church.SetSettings (s);
	church.Regenerate ();
	EXPECT_EQ (count (jsonOf (*church.GetMesh ()), "\"indices\":"), 1u);
}
