// Eglise gothique, traits regionaux : facade a pignon et lancettes simples de Braisne (Laonnais), deux batteries d'arcs-boutants et piles de Soissons
// et de Longpont (Soissonnais).
// Cotes des sources : README de l'architecture gothique, par. 13 ; planches 365, 383 et 418 de Dehio.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/gothic_tracery.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_gothic.h>
#include <cgarchi/shape_grammar_roman.h>

#include "gothic_carpentry_checks.h"
#include "gothic_vault_checks.h"
#include "mesh.h"

namespace
{

namespace sg = cgarchi::shape_grammar;
namespace gc = gothic_checks;
using gc::Model;
using gc::Piece;
using gc::V3;

// Modeles de la page (gothic_church_plan.md, par. 4).
const sg::GrammarParameters kSoissons = {{"largeur", "12.5"}, {"elancement", "2.368"}, {"basCote", "0.455"}, {"brisureArcades", "0.78"}, {"chapiteau", "0.3"}, {"triforium", "0.455"},
                                         {"appui", "0.605"}, {"glacis", "1.7"}, {"arase", "1.065"}, {"piles", "colonnette"}, {"lancettes", "2"}, {"contrefort", "2.3"},
                                         {"teteArc", "0.59"}, {"teteRampant", "0.94"}, {"batteries", "2"}, {"rampant", "0.7"}, {"culee", "0.82"}};
const sg::GrammarParameters kLongpont = {{"largeur", "13.4"}, {"elancement", "2.0075"}, {"travee", "0.445"}, {"brisureArcades", "0.93"}, {"chapiteau", "0.32"}, {"triforium", "0.485"},
                                         {"arase", "1.035"}, {"piles", "ronde"}, {"lancettes", "2"}, {"contrefort", "3"}, {"teteArc", "0.77"}, {"teteRampant", "1.01"},
                                         {"batteries", "2"}, {"teteArcBas", "0.29"}, {"teteRampantBas", "0.55"}, {"rampant", "0.51"}, {"culee", "0.648"}, {"bombement", "0"}};
const sg::GrammarParameters kBraisne = {{"largeur", "10"}, {"elancement", "1.78"}, {"travee", "0.55"}, {"basCote", "0.55"}, {"brisureArcades", "0.77"}, {"chapiteau", "0.26"}, {"triforium", "0.485"},
                                        {"appui", "0.68"}, {"arase", "1.04"}, {"piles", "ronde"}, {"facade", "pignon"}, {"lancettes", "1"}, {"teteArc", "0.6"}, {"teteRampant", "0.9"},
                                        {"rampant", "0.68"}, {"comble", "1.43"}, {"bombement", "0.03"}};

sg::GrammarParameters With (sg::GrammarParameters params, const sg::GrammarParameters &more)
{
	for (const auto &[name, value] : more)
		params[name] = value;
	return params;
}

Model ModelOf (const sg::GrammarParameters &params)
{
	return gc::ModelOf (sg::GothicChurchGrammar (), params);
}

// Grammaire de l'eglise ou `from` devient `to`.
Model Altered (const std::string &from, const std::string &to, const sg::GrammarParameters &params)
{
	std::string text (sg::GothicChurchGrammarText ());
	const std::size_t at = text.find (from);
	EXPECT_NE (at, std::string::npos) << from;
	EXPECT_EQ (text.find (from, at + 1), std::string::npos) << from;
	auto registry = std::make_shared<sg::LibraryRegistry> ();
	registry->Add (sg::RomanLibrary ());
	registry->Add (sg::GothicLibrary ());
	return gc::ModelOf (sg::LoadGrammar (text.replace (at, from.size (), to), "essai", registry), params);
}

std::vector<const Piece *> Named (const Model &m, const std::string &terminal)
{
	std::vector<const Piece *> found;
	for (const Piece &p : m.pieces)
		if (p.terminal == terminal)
			found.push_back (&p);
	return found;
}

std::array<double, 2> Extent (const Piece &p, std::size_t axis)
{
	std::array<double, 2> e = {1e9, -1e9};
	for (const V3 &v : p.v)
		e = {std::min (e[0], v[axis]), std::max (e[1], v[axis])};
	return e;
}

// Pieces closes, un seul corps, sans vide clos ni faces superposees ; le premier defaut, ou rien.
std::string Unsound (const Model &m, double step = 0.05)
{
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		if (const std::string defect = gc::Defect (m.pieces[i]); !defect.empty ())
			return m.pieces[i].terminal + " " + std::to_string (i) + " : " + defect;
	const gc::Overlaps planes = gc::OverlapsOf (m);
	if (!(planes.visible < 1e-4))
		return "faces superposees, " + std::to_string (planes.visible) + " m2, " + planes.terminals + " en " + std::to_string (planes.where[0]) + " " + std::to_string (planes.where[1]) + " " +
		       std::to_string (planes.where[2]);
	const gc::Union u = gc::UnionOf (m.facets, step);
	if (u.solids != 1 || u.negative != 0)
		return std::to_string (u.solids) + " corps, un en " + std::to_string (u.apart[0]) + " " + std::to_string (u.apart[1]) + " " + std::to_string (u.apart[2]) + ", repli " + std::to_string (u.negative);
	if (!u.voids.empty () && u.voids.front () > 1e-3)
		return "vide clos de " + std::to_string (u.voids.front ()) + " m3 en " + std::to_string (u.hollow[0]) + " " + std::to_string (u.hollow[1]) + " " + std::to_string (u.hollow[2]);
	return "";
}

// La rose vue de l'ouest : le rayon horizontal a (y, z) traverse-t-il l'epaisseur du mur ?
bool Through (const Model &m, double y, double z) { return gc::Free (m.facets, {-1.3, y + 1.3e-4, z + 0.7e-4}, {0.3, y + 1.3e-4, z + 0.7e-4}); }

} // namespace

TEST (TEST_cgarchi_gothic_regional, the_regional_models_are_sound)
{
	const std::vector<std::pair<const char *, sg::GrammarParameters>> cases = {
		{"defauts a pignon", {{"facade", "pignon"}}}, {"Braisne", kBraisne}, {"Soissons", kSoissons}, {"Longpont", kLongpont},
		{"Soissons a pignon", With (kSoissons, {{"facade", "pignon"}})}, {"Longpont a pignon", With (kLongpont, {{"facade", "pignon"}})},
		{"etroite", {{"facade", "pignon"}, {"largeur", "8.4"}, {"basCote", "0.37"}, {"elancement", "2.3"}, {"appui", "0.68"}}},
		{"lancettes simples", {{"lancettes", "1"}}}, {"rose basse", {{"facade", "pignon"}, {"bombement", "0"}, {"largeur", "14.1"}, {"brisure", "0.9"}, {"triforium", "0.47"}, {"appui", "0.63"}, {"arase", "1.07"}, {"basCote", "0.41"}, {"travee", "0.39"}, {"chapiteau", "0.25"}, {"teteArc", "0.6"}, {"teteRampant", "0.95"}, {"elancement", "1.8"}}}, {"large", {{"facade", "pignon"}, {"largeur", "14.7"}, {"comble", "2.15"}, {"batteries", "2"}}}};
	for (const auto &[name, params] : cases)
	{
		const Model m = ModelOf (With (params, {{"travees", "3"}}));
		EXPECT_EQ (Unsound (m), "") << name;
		const gc::CarpentryFaults carpentry = gc::CarpentryOf (m, 0.1);
		EXPECT_TRUE (carpentry.None ()) << name << " : " << carpentry.Text ();
	}
	// L'instrument voit un versant detache et deux assises de meme prise dans le mur.
	const sg::GrammarParameters three = {{"facade", "pignon"}, {"travees", "3"}};
	EXPECT_NE (Unsound (Altered ("    position = x m\n    epaisseur = demiComble + debordComble m\n", "    position = x - 200 m\n    epaisseur = demiComble + debordComble m\n", three), 0.2), "");
	EXPECT_NE (Unsound (Altered ("CorniceOuest(saillieFriseOuest, 0.12,", "CorniceOuest(saillieFriseOuest, 0.1,", three)), "");
}

// Facade de Braisne, aux cotes du tableau des facades mesurees (README, par. 13.5) : N = 10 m. Ecarts du modele : par. 4 du plan, GE-82.
TEST (TEST_cgarchi_gothic_regional, the_gabled_front_has_the_measures_of_braisne)
{
	const Model m = ModelOf (With (kBraisne, {{"travees", "3"}}));
	const double W = 10.0;
	const Piece *front = nullptr;
	for (const Piece *p : Named (m, "gothique.dalle"))
		if (!front && std::fabs (Extent (*p, 0)[0] + 1.0) < 1e-3 && Extent (*p, 0)[1] < 0.06 && Extent (*p, 2)[1] > 20.0)
			front = p;
	ASSERT_NE (front, nullptr);
	const auto across = Extent (*front, 1), up = Extent (*front, 2);
	EXPECT_NEAR (across[1] - across[0], 23.2, 0.1);                 // largeur du corps
	EXPECT_NEAR (up[1], 25.4 + 1.28, 0.05);                         // pointe du pignon, sans sa tablette
	double shoulder = 0.0, base = 0.0;
	for (const V3 &v : front->v)
		if (std::fabs (v[1]) > 8.0)
			shoulder = std::max (shoulder, v[2]);
	EXPECT_NEAR (shoulder, 18.2 + 0.31, 0.05);                      // arase
	for (const V3 &v : front->v)
		if (std::fabs (v[1]) < 8.0 && std::fabs (v[2] - shoulder) < 1e-3)
			base = std::max (base, 2.0 * v[1]);
	EXPECT_NEAR (base, 10.3 + 1.12, 0.05);                          // pied du pignon
	const std::vector<const Piece *> rose = Named (m, "gothique.rose");
	ASSERT_EQ (rose.size (), 1u);
	const auto wheel = Extent (*rose[0], 2);
	EXPECT_NEAR ((wheel[0] + wheel[1]) / 2.0, 13.5 + 0.18, 0.05);   // axe de la rose
	const std::vector<const Piece *> rim = Named (m, "gothique.disque");
	ASSERT_EQ (rim.size (), 1u);
	EXPECT_NEAR (Extent (*rim[0], 1)[1] - Extent (*rim[0], 1)[0], 8.0, 0.05);   // son diametre hors tout
	double west = 0.0;
	for (const Piece *p : Named (m, "gothique.dalle"))
		if (Extent (*p, 2)[1] > 11.0 && Extent (*p, 2)[1] < 12.3 && Extent (*p, 2)[0] < 0.0)
			west = std::min (west, Extent (*p, 0)[0]);
	EXPECT_NEAR (-1.0 - west, 0.54 * W, 0.05);                      // saillie totale du porche
	// Portes : passage, linteau, entraxe ; celle du milieu a un trumeau.
	const auto open = [&] (double y, double z) { return gc::Free (m.facets, {-1.0 - 0.6 * W, y, z}, {0.2, y, z}); };
	const auto half = [&] (double axis, double way) {
		double d = 0.25;
		while (d < 4.0 && open (axis + way * d, 2.0))
			d += 0.01;
		return d;
	};
	EXPECT_NEAR (2.0 * half (0.0, 1.0), 3.8, 0.05);
	EXPECT_FALSE (open (0.0, 2.0));
	EXPECT_TRUE (open (1.0, 4.05));
	EXPECT_FALSE (open (1.0, 4.15));
	for (const double c : {-1.0, 1.0})
	{
		const double axis = c * 7.75, left = half (axis, -1.0), right = half (axis, 1.0);
		EXPECT_NEAR (left, right, 0.03);
		EXPECT_GT (left + right, 1.8);
		EXPECT_LT (left + right, 2.9);
	}
}

// Sous les combles lateraux, la premiere travee de la nef n'a ni fenetre haute, ni appui : un mur plein, libre sur ses deux nus ; la deuxieme
// travee voit le dehors.
TEST (TEST_cgarchi_gothic_regional, the_bay_between_the_side_roofs_has_no_window)
{
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {{"facade", "pignon"}}, kBraisne, With (kSoissons, {{"facade", "pignon"}})})
	{
		const Model m = ModelOf (With (params, {{"travees", "3"}})), glazed = ModelOf (With (params, {{"travees", "3"}, {"vitrages", "oui"}}));
		const double W = m.values.at ("largeur"), H = m.values.at ("elancement") * W, t = m.values.at ("travee") * W, sill = m.values.at ("appui") * H, glass = sill + m.values.at ("glacis");
		const double width = m.values.at ("lancettes") == 1.0 ? 0.14 * W : std::min (0.89 * t - 0.4, t - 1.02);
		for (const double side : {-1.0, 1.0})
		{
			const auto ray = [&] (double x, double z, double from, double to) { return gc::Free (m.facets, {x, side * from, z}, {x, side * to, z + 1e-4}); };
			for (const double part : {-0.375, -0.125, 0.125, 0.375})
				for (const double z : {sill + 0.3, glass + 0.2, glass + 1.0, glass + 2.0})
				{
					const double x = 0.5 * t + part * width;
					EXPECT_TRUE (ray (x, z, W / 2.0 - 0.9, W / 2.0 - 0.51)) << x << " " << z;    // rien devant
					EXPECT_FALSE (ray (x, z, W / 2.0 - 0.51, W / 2.0 - 0.49)) << x << " " << z;  // nu interieur
					EXPECT_FALSE (ray (x, z, W / 2.0 + 0.49, W / 2.0 + 0.51)) << x << " " << z;  // nu exterieur
					EXPECT_TRUE (ray (x, z, W / 2.0 + 0.51, W / 2.0 + 0.9)) << x << " " << z;
				}
			for (const double part : {-0.125, 0.125})
				EXPECT_TRUE (ray (1.5 * t + part * width, glass + 1.5, 0.0, 60.0)) << part;
		}
		for (const Piece &p : glazed.pieces)
			if (p.terminal == "gothique.remplage" || p.terminal == "gothique.vitrage" || p.terminal == "roman.prisme")
				EXPECT_FALSE (Extent (p, 0)[0] > 0.1 && Extent (p, 0)[1] < t - 0.1 && Extent (p, 2)[0] > sill) << p.terminal;
	}
}

// Une lancette simple : large de 0,14 W, sans meneau ; le mur la borde.
TEST (TEST_cgarchi_gothic_regional, a_single_lancet_is_narrow_and_bare)
{
	const Model m = ModelOf (With (kBraisne, {{"travees", "3"}}));
	EXPECT_TRUE (Named (m, "gothique.remplage").empty ());
	const double W = 10.0, H = 17.8, x = 1.5 * 5.5;
	for (const double side : {-1.0, 1.0})
		for (const auto &[z, y] : {std::array<double, 2> {0.68 * H + 2.5, W / 2.0}, {0.15 * H + 1.5, W / 2.0 + 5.5 + 0.5}})
		{
			const auto open = [&, z = z, y = y] (double dx) { return gc::Free (m.facets, {x + dx, side * (y - 0.6), z}, {x + dx, side * (y + 0.7), z + 1e-4}); };
			for (const double dx : {-0.65, -0.3, 0.01, 0.3, 0.65})
				EXPECT_TRUE (open (dx)) << z << " " << dx;
			for (const double dx : {-0.75, 0.75})
				EXPECT_FALSE (open (dx)) << z << " " << dx;
		}
	// Son sommet, sous la voute : 0,76 m sous la clef de Braisne, a 0,15 m pres.
	double top = 14.0;
	while (top < H && gc::Free (m.facets, {x + 0.01, W / 2.0 - 0.6, top}, {x + 0.01, W / 2.0 + 0.7, top + 1e-4}))
		top += 0.01;
	EXPECT_NEAR (H - top, 0.76, 0.15);
}

// Le massif du porche s'abaisse derriere son gable : contre la facade, il ne bouche presque aucun jour de la rose.
TEST (TEST_cgarchi_gothic_regional, the_porch_leaves_the_rose_clear)
{
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {{"facade", "pignon"}}, kBraisne})
	{
		const Model m = ModelOf (With (params, {{"travees", "3"}, {"charpente", "non"}}));
		const double W = m.values.at ("largeur"), radius = 0.355 * W;
		const auto z = Extent (*Named (m, "gothique.rose").at (0), 2);
		std::size_t lights = 0, blocked = 0;
		for (int i = -30; i <= 30; ++i)
			for (int j = -30; j <= 30; ++j)
			{
				const double y = radius * i / 30.0 + 0.0031, h = (z[0] + z[1]) / 2.0 + radius * j / 30.0 + 0.0017;
				// Depart du cote de la rose au-dela des 5 cm dont le porche entre dans le mur.
				if (std::hypot (y, h - (z[0] + z[1]) / 2.0) > 0.965 * radius || !gc::Free (m.facets, {-0.94, y, h}, {0.1, y, h + 1e-4}))
					continue;
				++lights;
				blocked += gc::Free (m.facets, {-0.94, y, h}, {-3.0, y, h + 1e-4}) ? 0 : 1;
			}
		EXPECT_GT (lights, 1000u);
		EXPECT_LT (static_cast<double> (blocked), 0.01 * static_cast<double> (lights)) << blocked << " / " << lights;
	}
}

// Rose a douze divisions, jours sur les axes ; l'instrument voit un rayon a leur place.
TEST (TEST_cgarchi_gothic_regional, the_rose_has_twelve_lights_on_its_axes)
{
	const auto count = [] (const Model &m, double part, double shift) {
		const std::vector<const Piece *> rose = Named (m, "gothique.rose");
		const auto z = Extent (*rose.at (0), 2);
		const double centre = (z[0] + z[1]) / 2.0, radius = (z[1] - z[0]) / 2.0 - 0.06;
		std::size_t free = 0;
		for (int k = 0; k < 12; ++k)
		{
			const double a = (shift + 30.0 * k) * 3.14159265358979323846 / 180.0;
			free += Through (m, part * radius * std::sin (a), centre + part * radius * std::cos (a)) ? 1 : 0;
		}
		return free;
	};
	const Model m = ModelOf ({{"facade", "pignon"}, {"travees", "3"}, {"charpente", "non"}});
	EXPECT_EQ (count (m, 0.6, 0.0), 12u);    // grands jours
	EXPECT_EQ (count (m, 0.6, 15.0), 0u);    // rayons
	EXPECT_EQ (count (m, 0.9, 15.0), 12u);   // petits jours
	EXPECT_EQ (count (m, 0.33, 0.0), 0u);    // anneau
	EXPECT_EQ (count (m, 0.27, 0.0), 12u);   // lobes
	EXPECT_EQ (count (m, 0.27, 15.0), 0u);   // leurs pointes
	EXPECT_EQ (count (ModelOf ({{"facade", "pignon"}, {"travees", "3"}, {"charpente", "non"}, {"vitrages", "oui"}}), 0.6, 0.0), 0u);
}

// Les cotes de deux rayons opposes sont alignes : a aucune taille ils ne passent pour des baies qui se touchent.
TEST (TEST_cgarchi_gothic_regional, the_rose_is_built_at_every_size)
{
	for (int i = 0; i < 1500; ++i)
	{
		const double radius = 2.9 + 0.00157 * i;
		const cgarchi::gothic::PiercedPlate rose = cgarchi::gothic::RoseTracery ({0.0, 9.1 + 0.0137 * (i % 700)}, radius, 0.06, 0.36, 32);
		EXPECT_EQ (rose.holes.size (), 25u);
		EXPECT_NO_THROW (cgarchi::gothic::PiercedPlateMesh (rose, [] (double u, double z, double w) { return cgarchi::gothic::Point3 {w, u, z}; }, nullptr, nullptr)) << radius;
	}
}

// Le premier comble lateral prend la place des premiers arcs-boutants ; les autres ont deux arcs, jamais l'un dans l'autre.
TEST (TEST_cgarchi_gothic_regional, the_flyers_are_two_deep)
{
	const auto lines = [] (const Model &m) {
		std::map<long, std::vector<const Piece *>> byLine;
		const double t = m.values.at ("travee") * m.values.at ("largeur");
		for (const Piece *p : Named (m, "gothique.arcboutant"))
			if (Extent (*p, 1)[0] > 0.0)
				byLine[std::lround ((Extent (*p, 0)[0] + Extent (*p, 0)[1]) / 2.0 / t)].push_back (p);
		return byLine;
	};
	EXPECT_EQ (lines (ModelOf ({{"travees", "3"}})).size (), 4u);
	const auto gabled = lines (ModelOf ({{"travees", "3"}, {"facade", "pignon"}}));
	EXPECT_EQ (gabled.size (), 3u);
	EXPECT_EQ (gabled.count (0), 0u);
	for (const sg::GrammarParameters &params : {kSoissons, kLongpont})
	{
		const Model m = ModelOf (With (params, {{"travees", "3"}}));
		const double W = m.values.at ("largeur"), head = W / 2.0 + 0.9, culee = W / 2.0 + W * m.values.at ("basCote") - 0.4, span = culee - head;
		const auto byLine = lines (m);
		ASSERT_EQ (byLine.size (), 4u);
		for (const auto &[line, flyers] : byLine)
		{
			ASSERT_EQ (flyers.size (), 2u) << line;
			// Intrados : de niveau a la tete ; rayon 1,1 fois la portee.
			const auto soffit = [&] (const Piece &p, double y) {
				double z = 1e9;
				for (const V3 &v : p.v)
					if (std::fabs (v[1] - y) < 1e-3)
						z = std::min (z, v[2]);
				return z;
			};
			const auto top = [&] (const Piece &p, double y) { return Extent (p, 2)[1] - (y - Extent (p, 1)[0]) * m.values.at ("rampant"); };
			for (const Piece *p : flyers)
			{
				const double rise = soffit (*p, head) - soffit (*p, culee);
				EXPECT_NEAR ((span * span + rise * rise) / (2.0 * rise), 1.1 * span, 0.02);
			}
			for (const double y : {head, culee})
				EXPECT_GT (soffit (*flyers[0], y) - top (*flyers[1], y), 0.29) << line;
		}
	}
}

// Soissons : un fut et une colonnette du cote de la nef ; Longpont : un fut nu de 1,10 m.
TEST (TEST_cgarchi_gothic_regional, the_piers_are_those_of_their_church)
{
	// Rayon de la pile a mi-hauteur, de son axe vers la nef, le bas-cote et l'est.
	const auto reach = [] (const Model &m, double side) {
		const double W = m.values.at ("largeur"), x = m.values.at ("travee") * W, y = side * W / 2.0, z = 3.0;
		std::array<double, 3> r {};
		const std::array<std::array<double, 2>, 3> ways = {std::array<double, 2> {0.0, -side}, {0.0, side}, {1.0, 0.0}};
		for (std::size_t k = 0; k < 3; ++k)
			for (double d = 2.0; d > 0.0; d -= 0.005)
			{
				const auto at = [&] (double e) { return V3 {x + ways[k][0] * e + 1.1e-4, y + ways[k][1] * e + 1.7e-4, z}; };
				if (!gc::Free (m.facets, at (2.0), at (d)))
				{
					r[k] = d;
					break;
				}
			}
		return r;
	};
	for (const double side : {-1.0, 1.0})
	{
		const auto plain = reach (ModelOf ({{"travees", "3"}}), side), soissons = reach (ModelOf (With (kSoissons, {{"travees", "3"}})), side),
		           longpont = reach (ModelOf (With (kLongpont, {{"travees", "3"}})), side);
		EXPECT_NEAR (plain[0], plain[1], 0.01);
		EXPECT_NEAR (plain[0], plain[2], 0.02);
		EXPECT_NEAR (2.0 * soissons[1], 1.23, 0.05);
		EXPECT_NEAR (2.0 * soissons[2], 1.23, 0.05);
		EXPECT_GT (soissons[0], soissons[1] + 0.1);
		for (const double r : longpont)
			EXPECT_NEAR (2.0 * r, 1.10, 0.04);
	}
}

// Tirage des reglages neufs : un edifice sain, ou un refus motive.
TEST (TEST_cgarchi_gothic_regional, a_random_regional_setting_builds_or_says_why_not)
{
	struct Range
	{
		const char *name;
		double      low, high;
	};
	const std::vector<Range> ranges = {{"largeur", 8.4, 14.7}, {"elancement", 1.85, 2.6}, {"travee", 0.42, 0.57}, {"basCote", 0.38, 0.59}, {"brisure", 0.667, 0.95}, {"chapiteau", 0.24, 0.28},
	                                   {"triforium", 0.47, 0.5}, {"appui", 0.65, 0.68}, {"arase", 1.07, 1.12}, {"murBasCote", 1.0, 1.3}, {"contrefort", 1.8, 3.0}, {"teteArc", 0.45, 0.7},
	                                   {"teteRampant", 0.85, 1.0}, {"teteArcBas", -0.2, 0.2}, {"teteRampantBas", 0.2, 0.5}, {"rampant", 0.5, 0.71}, {"culee", 0.45, 0.6},
	                                   {"comble", 1.19, 2.15}, {"bombement", 0.0, 0.5}, {"voutain", 0.1, 0.2}};
	std::mt19937 engine (20270101u);
	std::map<std::string, std::size_t> refused;
	std::size_t built = 0;
	for (int i = 0; i < 300; ++i)
	{
		sg::GrammarParameters params = {{"segments", "16"}, {"travees", "3"}, {"facade", i % 4 == 3 ? "nue" : "pignon"}, {"batteries", i % 2 == 0 ? "2" : "1"},
		                                {"piles", i % 3 == 0 ? "ronde" : i % 3 == 1 ? "colonnette" : "cantonnee"}, {"lancettes", i % 5 == 0 ? "1" : "0"}};
		std::string text;
		for (const Range &r : ranges)
			params[r.name] = std::to_string (r.low + (r.high - r.low) * (static_cast<double> (engine ()) / 4294967296.0));
		for (const auto &[name, value] : params)
			text += " " + name + "=" + value;
		try
		{
			const Model m = ModelOf (params);
			++built;
			for (const Piece &p : m.pieces)
				ASSERT_EQ (gc::Defect (p), "") << p.terminal << text;
			if (built % 5 == 0)
			{
				ASSERT_EQ (Unsound (m), "") << text;
				const gc::CarpentryFaults carpentry = gc::CarpentryOf (m, 0.15);
				ASSERT_TRUE (carpentry.None ()) << carpentry.Text () << text;
			}
		}
		catch (const sg::GrammarError &e)
		{
			ASSERT_EQ (e.Category (), sg::ErrorCategory::Contrainte) << e.what () << text;
			++refused[e.Subject ()];
		}
	}
	EXPECT_GT (built, 60u);
	EXPECT_GE (refused.size (), 3u);
}
