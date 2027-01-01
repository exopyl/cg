// Eglise romane de Provence a nef unique : grammaire romanesque-provence/v2 et forme parametrique
// (src/cgarchi/docs/romanesque_provence_implementation.md).
//
//   pieces fermees, sans recouvrement visible, toutes reliees au sol ;
//   cotes de Saint-Gabriel, des Saintes-Maries et de Montmajour lues par des rayons sur le maillage ;
//   facade a deux arcs, portail et oculus ; jours libres, vitres ou clos ; symetrie ; matieres ;
//   refus nommes, chacun necessaire ; balayage du domaine ; catalogue.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/parameterized_romanesque_provence.h>
#include <cgarchi/romanesque_parametric_catalog.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_roman.h>

#include "romanesque_fitting_checks.h"
#include "romanesque_matter_checks.h"
#include "romanesque_mesh_checks.h"
#include "romanesque_sanctuary_checks.h"

namespace sg = cgarchi::shape_grammar;
namespace rc = romanesque_checks;
using cgarchi::romanesque::Matter;
using Provence = cgarchi::ParameterizedRomanesqueProvence;
using rc::Model;
using rc::V3;
using Params = sg::GrammarParameters;
using Edits = std::vector<std::pair<std::string, std::string>>;

namespace
{

// Modeles de la page (regional_churches_plan.md, lot R2).
const Params kSaintesMaries = {{"largeur", "8.8"}, {"imposte", "8.8"}, {"clef", "13.9"}, {"faite", "15.2"}, {"travees", "6"}, {"travee", "6.3"}, {"niche", "0.55"}, {"murFond", "1.4"},
                               {"abside", "6.4"}, {"contrefort", "1.1"}, {"largeurContrefort", "1.6"}, {"facade", "nue"}};
const Params kMontmajour = {{"largeur", "11.5"}, {"imposte", "9.7"}, {"clef", "16.3"}, {"faite", "17.5"}, {"pente", "0.51"}, {"niche", "1.05"}, {"murFond", "1.5"}, {"contrefort", "1.25"},
                            {"abside", "9.2"}, {"hauteurAbside", "4.9"}, {"facade", "nue"}};
const Params kCannes = {{"largeur", "5.9"}, {"travees", "4"}, {"niche", "0"}, {"murFond", "1"}, {"contrefort", "0"}, {"pilastre", "0.12"}, {"abside", "4.4"}, {"imposte", "8.55"}, {"clef", "12.1"},
                        {"faite", "12.98"}, {"facade", "nue"}};

// Reglages juges ensemble : les modeles, puis des cas eloignes des defauts.
const std::vector<Params> kSettings = {
	{},
	kSaintesMaries,
	kMontmajour,
	kCannes,
	{{"vitrages", "oui"}, {"vantaux", "fermes"}},
	{{"vitrages", "oui"}, {"fenetre", "1.1"}, {"elancement", "2.5"}, {"vantaux", "non"}, {"travees", "2"}},
	{{"facade", "nue"}, {"vantaux", "ouverts"}, {"marches", "0"}, {"travees", "2"}},
	{{"marches", "1"}, {"pilastre", "0.3"}, {"segments", "32"}},
	{{"marches", "6"}, {"hauteurAbside", "5.5"}, {"pilastre", "0.9"}, {"demiDoubleau", "0.7"}},
	{{"clef", "11.55"}, {"segments", "40"}, {"travees", "2"}},
	{{"niche", "0.3"}, {"largeurNiche", "4.7"}, {"contrefort", "0.1"}, {"imposteNiche", "4.5"}},
	{{"niche", "1.6"}, {"murFond", "0.5"}, {"contrefort", "2.5"}, {"largeurContrefort", "2"}},
	{{"largeur", "4"}, {"abside", "2.4"}, {"fenetre", "0.3"}, {"travees", "2"}, {"clef", "11.5"}, {"segments", "64"}},
};

Model ModelOf (const Params &params) { return rc::ModelOf (sg::RomanesqueProvenceGrammar (), params); }

// La grammaire dont chaque texte, unique, est remplace.
std::shared_ptr<const sg::GrammarTree> Altered (const Edits &edits)
{
	std::string text (sg::RomanesqueProvenceGrammarText ());
	for (const auto &[from, to] : edits)
	{
		const std::size_t at = text.find (from);
		if (at == std::string::npos || text.find (from, at + 1) != std::string::npos)
		{
			ADD_FAILURE () << "texte absent ou multiple : " << from;
			continue;
		}
		text.replace (at, from.size (), to);
	}
	return sg::LoadRomanGrammar (text, "grammaire alteree");
}

Model AlteredModel (const Edits &edits, const Params &params = {}) { return rc::ModelOf (Altered (edits), params); }

std::string Text (const Params &params)
{
	std::string text;
	for (const auto &[name, value] : params)
		text += name + "=" + value + " ";
	return text;
}

struct Refusal
{
	std::string category, subject, message;
};

Refusal RefusalOf (const std::function<void ()> &f)
{
	try
	{
		f ();
	}
	catch (const sg::GrammarError &e)
	{
		return {sg::CategoryId (e.Category ()), e.Subject (), e.what ()};
	}
	return {};
}

// --- mesures ---

// Distance de `q` a la premiere face rencontree vers `d`, unitaire ; 1e9 s'il n'y en a pas. Le depart est decale de quelques
// micrometres : le rayon ne suit ni un axe, ni une arete.
double Reach (const Model &m, V3 q, const V3 &d)
{
	const double off[3] = {7.3e-6, 4.1e-6, 5.7e-6};
	for (int k = 0; k < 3; ++k)
		q[k] += off[k] * (1.0 - std::fabs (d[k]));
	double best = 1e9;
	for (const rc::Facet &f : m.facets)
	{
		const double slope = rc::Dot (f.n, d);
		if (std::fabs (slope) < 1e-9)
			continue;
		const double t = rc::Dot (f.n, rc::Sub (f.p[0], q)) / slope;
		if (t <= 0.0 || t >= best)
			continue;
		const V3 at = {q[0] + t * d[0], q[1] + t * d[1], q[2] + t * d[2]};
		bool in = true;
		for (int k = 0; k < 3 && in; ++k)
			in = rc::Dot (f.n, rc::Cross (rc::Sub (f.p[(k + 1) % 3], f.p[k]), rc::Sub (at, f.p[k]))) >= 0.0;
		if (in)
			best = t;
	}
	return best;
}

constexpr V3 kEast = {1, 0, 0}, kWest = {-1, 0, 0}, kNorth = {0, 1, 0}, kSouth = {0, -1, 0}, kUp = {0, 0, 1}, kDown = {0, 0, -1};

// Largeur libre de part et d'autre de `q`, le long de y.
double WidthAt (const Model &m, const V3 &q) { return Reach (m, q, kNorth) + Reach (m, q, kSouth); }

// Altitude de la premiere face au-dessus, ou au-dessous, de `q`.
double Above (const Model &m, const V3 &q) { return q[2] + Reach (m, q, kUp); }
double Below (const Model &m, const V3 &q) { return q[2] - Reach (m, q, kDown); }

// Jour vu le long d'un axe, au travers d'un mur : rayons d'un pas de `step`, pris dans la fenetre donnee.
struct Light
{
	double lo[2] = {1e9, 1e9}, hi[2] = {-1e9, -1e9}, area = 0.0;
};

Light LightOf (const Model &m, const V3 &corner, int across, double width, double height, const V3 &d, double length, double step)
{
	Light light;
	const double left = corner[static_cast<std::size_t> (across)], base = corner[2];
	for (double u = step / 2; u < width; u += step)
		for (double v = step / 2; v < height; v += step)
		{
			V3 q = corner;
			q[static_cast<std::size_t> (across)] += u;
			q[2] += v;
			if (Reach (m, q, d) < length)
				continue;
			light.area += step * step;
			light.lo[0] = std::min (light.lo[0], left + u - step / 2);
			light.hi[0] = std::max (light.hi[0], left + u + step / 2);
			light.lo[1] = std::min (light.lo[1], base + v - step / 2);
			light.hi[1] = std::max (light.hi[1], base + v + step / 2);
		}
	return light;
}

double Of (const Model &m, const char *name) { return m.values.at (name); }
double HalfLength (const Model &m) { return Of (m, "travee") * Of (m, "travees") / 2.0; }
double HalfWidth (const Model &m) { return Of (m, "largeur") / 2.0 + Of (m, "niche") + Of (m, "murFond"); }   // hors oeuvre

// Fenetre de la travee k au sud : du dehors, devant les contreforts, jusque dans la nef.
Light WindowLight (const Model &m, int k, double step)
{
	const double x = (k + 0.5) * Of (m, "travee") - HalfLength (m), w = Of (m, "fenetre"), h = w * Of (m, "elancement"), y = HalfWidth (m) + 3.0;
	return LightOf (m, {x - w, -y, Of (m, "imposteNiche") + w / 2 - h - w / 2}, 0, 2 * w, h + w, kNorth, y, step);
}

// Oculus : du parvis jusque dans la nef.
Light OculusLight (const Model &m, double level, double step)
{
	const double x = HalfLength (m) + 4.0;
	return LightOf (m, {-x, -0.8, level - 0.8}, 1, 1.6, 1.6, kEast, 4.5, step);
}

// Porte : du parvis au travers des vantaux, jusque dans la nef.
Light DoorLight (const Model &m, double step)
{
	const double x = HalfLength (m) + 4.0;
	return LightOf (m, {-x, -1.5, 0.02}, 1, 3.0, 4.0, kEast, 4.5, step);
}

// Jour au travers de vantaux fermes, hors de leurs jeux de pose, de 0,015 m au plus : un rectangle par vantail.
double LeafLight (const Model &m, double half, double head, double step)
{
	const double x = HalfLength (m) + 4.0, w = half - 0.05, h = head - 0.05;
	return LightOf (m, {-x, 0.02, 0.02}, 1, w, h, kEast, 4.5, step).area + LightOf (m, {-x, 0.03 - half, 0.02}, 1, w, h, kEast, 4.5, step).area;
}

// Recouvrement coplanaire que l'on peut voir, en m2 : celui qui n'a pas partout, a 1 mm devant lui, le plein d'une piece.
double SeenOverlap (const Model &m)
{
	const rc::UpRay solid (m.facets);
	return rc::CoplanarOverlap (m.pieces, 1e-4, [&] (const std::array<V3, 3> &p, const V3 &n) {
		rc::Facet part {};
		part.p = p;
		part.n = n;
		const std::vector<V3> points = rc::PointsBefore (part);
		return std::any_of (points.begin (), points.end (), [&] (const V3 &q) { return solid.From (q).winding <= 0; });
	});
}

// Pieces qu'aucune suite de contacts ne relie au sol : deux pieces se touchent si un point a 1 mm devant une face de l'une est dans l'autre.
std::vector<std::size_t> Detached (const Model &m)
{
	struct Solid
	{
		rc::Bounds box;
		std::vector<rc::Facet> facets;
		std::vector<V3> before;
		std::unique_ptr<rc::UpRay> ray;
	};
	std::vector<Solid> solids (m.pieces.size ());
	std::size_t first = 0;
	for (std::size_t i = 0; i < solids.size (); ++i)
	{
		Solid &s = solids[i];
		s.box = rc::BoundsOf (m.pieces[i]);
		s.facets.assign (m.facets.begin () + static_cast<std::ptrdiff_t> (first), m.facets.begin () + static_cast<std::ptrdiff_t> (first + m.pieces[i].f.size ()));
		first += m.pieces[i].f.size ();
		for (const rc::Facet &f : s.facets)
			for (const V3 &q : rc::PointsBefore (f))
				s.before.push_back (q);
	}
	const auto enters = [] (const Solid &a, Solid &b) {
		return std::any_of (a.before.begin (), a.before.end (), [&] (const V3 &q) {
			if (!b.box.Holds (q))
				return false;
			if (!b.ray)
				b.ray = std::make_unique<rc::UpRay> (b.facets);
			return b.ray->From (q).winding > 0;
		});
	};
	std::vector<char> held (solids.size (), 0);
	std::vector<std::size_t> queue = {0};
	held[0] = 1;
	while (!queue.empty ())
	{
		const std::size_t i = queue.back ();
		queue.pop_back ();
		for (std::size_t j = 0; j < solids.size (); ++j)
			if (held[j] == 0 && solids[i].box.Meets (solids[j].box, 2e-3) && (enters (solids[j], solids[i]) || enters (solids[i], solids[j])))
			{
				held[j] = 1;
				queue.push_back (j);
			}
	}
	std::vector<std::size_t> loose;
	for (std::size_t i = 0; i < held.size (); ++i)
		if (held[i] == 0)
			loose.push_back (i);
	return loose;
}

std::string LooseText (const Model &m)
{
	std::string text;
	for (const std::size_t i : Detached (m))
		text += std::to_string (i) + " " + m.pieces[i].terminal + " ; ";
	return text;
}

// Altitude de l'oculus, lue sur ses anneaux ou, sans eux, sur son jour.
double OculusLevel (const Model &m)
{
	const double corps = std::min ({2 * HalfWidth (m), (Of (m, "faite") + 0.4) / 1.32, Of (m, "clef") / 1.21});
	return 1.04 * corps;
}

// Ce qui ferme un jour qui devrait etre libre, ou l'inverse. Aires a 12 % pres, le pas des rayons.
std::string BlockedBays (const Model &m)
{
	std::string text;
	const double w = Of (m, "fenetre"), h = w * Of (m, "elancement"), round = (1.0 - 3.14159265 / 4.0) / 2.0;
	const bool glazed = m.choices.at ("vitrages") == "oui", shut = m.choices.at ("vantaux") == "fermes";
	const auto judge = [&] (const std::string &name, double seen, double expected) {
		if (std::fabs (seen - expected) > 0.12 * std::max (expected, 0.1))
			text += name + " : " + std::to_string (seen) + " pour " + std::to_string (expected) + " ; ";
	};
	for (int k = 0; k < static_cast<int> (Of (m, "travees")); ++k)
		judge ("fenetre " + std::to_string (k), WindowLight (m, k, w / 15).area, glazed ? 0.0 : w * h - w * w * round);
	const double level = OculusLevel (m), r = level / 26.0;
	judge ("oculus", OculusLight (m, level, r / 10).area, glazed ? 0.0 : 3.14159265 * r * r);
	const double corps = level / 1.04, half = std::max (0.6, 0.0875 * corps), head = std::max (1.95, 0.21 * corps);
	const Light door = DoorLight (m, 0.06);
	if (shut ? LeafLight (m, half, head, 0.03) > 0.0 : door.area < 0.8 * 2 * half * head)
		text += "porte : " + std::to_string (door.area) + ", de " + std::to_string (door.lo[0]) + " a " + std::to_string (door.hi[0]) + ", haut " + std::to_string (door.lo[1]) + " a " + std::to_string (door.hi[1]) + " ; ";
	return text;
}

} // namespace

TEST (TEST_cgarchi_romanesque_provence, every_piece_is_closed)
{
	EXPECT_EQ (ModelOf ({}).pieces.size (), 229u);
	for (const Params &params : kSettings)
		for (const rc::Piece &piece : ModelOf (params).pieces)
			EXPECT_EQ (rc::Defect (piece, 1e-6), "") << piece.terminal << " " << Text (params);
	rc::Piece open = ModelOf ({}).pieces[5];
	open.f.pop_back ();
	EXPECT_NE (rc::Defect (open), "");
}

TEST (TEST_cgarchi_romanesque_provence, no_overlapping_coplanar_faces_are_seen)
{
	for (const Params &params : kSettings)
		EXPECT_LT (SeenOverlap (ModelOf (params)), 1e-3) << Text (params);
	EXPECT_GT (SeenOverlap (AlteredModel ({{"    Toit\n", "    Toit\n    Toit\n"}})), 10.0);
}

TEST (TEST_cgarchi_romanesque_provence, every_piece_is_held)
{
	for (const Params &params : kSettings)
		EXPECT_EQ (LooseText (ModelOf (params)), "") << Text (params);
	// Des corbeaux devant leur abside ; des anneaux a 2 cm devant leur mur.
	EXPECT_NE (LooseText (AlteredModel ({{"centre = xExt m\n        azimut = (i + 0.5)", "centre = xExt + 0.5 m\n        azimut = (i + 0.5)"}})), "");
	EXPECT_NE (LooseText (AlteredModel ({{"roman.arcature(\"ouest\", \"pierre_taillee\") {\n    position = xPorte m", "roman.arcature(\"ouest\", \"pierre_taillee\") {\n    position = xPorte - 0.02 m"}})), "");
}

TEST (TEST_cgarchi_romanesque_provence, stays_under_the_triangle_budget)
{
	EXPECT_LT (ModelOf ({}).facets.size (), 40000u);
	EXPECT_LT (ModelOf (kSaintesMaries).facets.size (), 40000u);
}

namespace
{

// Cotes lues par des rayons, dans la deuxieme travee.
struct Measures
{
	double nave, niche, between, springing, crown, ridge, slope, rib, buttress, nicheCrown;
	double nicheWidth, apse, apseCrown;
	double buttressWidth, setBack, setBackLevel, weathering, buttressHead;   // glacis : sa pente, et sa tete au nu du mur
};

Measures MeasuresOf (const Model &m)
{
	const double bay = Of (m, "travee"), x = 1.5 * bay - HalfLength (m), pier = bay - HalfLength (m), imposte = Of (m, "imposte");
	Measures r;
	r.nave = WidthAt (m, {x, 0, imposte - 0.4});                         // entre les murs, sous le bandeau
	r.niche = WidthAt (m, {x, 0, 1.0});                                  // fonds des niches
	r.between = WidthAt (m, {pier, 0, 1.0});                             // pilastres
	r.crown = Above (m, {x, 0, 1.0});
	r.rib = Above (m, {pier, 0, 1.0});
	const double gauge = Reach (m, {x, 0, imposte - 0.01}, kNorth);      // bandeau, saillant de 0,12 m
	r.springing = Below (m, {x, gauge + 0.04, imposte + 0.15});
	const double y = HalfWidth (m) * 0.5;
	r.ridge = Below (m, {x, 0.3, 30.0}) + 0.3 * (Below (m, {x, 0.3, 30.0}) - Below (m, {x, 0.3 + y, 30.0})) / y;
	r.slope = (Below (m, {x, 0.3, 30.0}) - Below (m, {x, 0.3 + y, 30.0})) / y;
	r.buttress = 2 * (30.0 - Reach (m, {pier, -30.0, 1.0}, kNorth));     // hors oeuvre, contreforts compris
	r.nicheCrown = Above (m, {x, -gauge - 0.12 - Of (m, "niche") / 2, 1.0});
	const V3 inNiche = {x, -gauge - 0.12 - Of (m, "niche") / 2, 1.0};
	r.nicheWidth = Reach (m, inNiche, kEast) + Reach (m, inNiche, kWest);
	const double chord = HalfLength (m) + 1.2 + 0.01;                    // juste au-dela du diametre
	r.apse = WidthAt (m, {chord, 0, 4.0});
	r.apseCrown = Above (m, {chord, 0, 4.0});
	const double outer = HalfWidth (m), front = r.buttress / 2, back = front - outer, beside = 0.5 * bay;
	r.buttressWidth = 2 * beside - Reach (m, {pier - beside, -outer - back / 2, 1.0}, kEast) - Reach (m, {pier + beside, -outer - back / 2, 1.0}, kWest);
	r.setBack = Reach (m, {pier, -front - 1.0, 6.0}, kNorth) - 1.0;
	r.setBackLevel = Below (m, {pier, -front + r.setBack / 2, 30.0});
	const double a = 0.45 * back, b = 0.8 * back, za = Below (m, {pier, -outer - a, 30.0}), zb = Below (m, {pier, -outer - b, 30.0});
	r.weathering = (za - zb) / (b - a);
	r.buttressHead = za + a * r.weathering;
	return r;
}

} // namespace

// Cotes cherchees par des rayons ; tolerance du plan : 1 %.
TEST (TEST_cgarchi_romanesque_provence, the_dimensions_of_the_three_churches_are_read_on_the_mesh)
{
	struct Case
	{
		const char *name;
		Params params;
		double nave, springing, crown, ridge, slope, niche, wall, buttress, apse, apseCrown, buttressWidth;
	};
	for (const Case &c : std::vector<Case> {{"Saint-Gabriel", {}, 5.9, 8.6, 12.1, 12.8, 0.532, 0.75, 1.3, 1.5, 4.7, 7.6, 1.3},
	                                        {"Saintes-Maries", kSaintesMaries, 8.8, 8.8, 13.9, 15.2, 0.532, 0.55, 1.4, 1.1, 6.4, 8.45, 1.6},
	                                        {"Montmajour", kMontmajour, 11.5, 9.7, 16.3, 17.5, 0.51, 1.05, 1.5, 1.25, 9.2, 9.5, 1.3}})
	{
		SCOPED_TRACE (c.name);
		const Measures r = MeasuresOf (ModelOf (c.params));
		EXPECT_NEAR (r.nave, c.nave, 0.01 * c.nave);
		EXPECT_NEAR (r.springing, c.springing, 0.01 * c.springing);
		EXPECT_NEAR (r.crown, c.crown, 0.01 * c.crown);
		EXPECT_NEAR (r.ridge, c.ridge, 0.01 * c.ridge);
		EXPECT_NEAR (r.slope, c.slope, 0.01 * c.slope);
		EXPECT_NEAR (r.niche, c.nave + 2 * c.niche, 0.01 * c.nave);
		EXPECT_NEAR (r.between, c.nave - 1.3, 0.01 * c.nave);             // deux pilastres de 0,65 m
		EXPECT_NEAR (r.crown - r.rib, 0.65, 0.05);                       // rayons concentriques, clef brisee
		EXPECT_NEAR (r.buttress, c.nave + 2 * (c.niche + c.wall + c.buttress), 0.01 * c.nave);
		EXPECT_NEAR (r.nicheCrown, 5.6 + 1.9, 0.02);
		EXPECT_NEAR (r.nicheWidth, 3.8, 0.01);
		EXPECT_NEAR (r.apse, c.apse, 0.01 * c.apse);
		EXPECT_NEAR (r.apseCrown, c.apseCrown, 0.01 * c.apseCrown);
		EXPECT_NEAR (r.buttressWidth, c.buttressWidth, 0.01);
		EXPECT_NEAR (r.setBack, 0.1 * c.buttress, 0.005);
		EXPECT_NEAR (r.setBackLevel, 3.5, 0.01);
		EXPECT_NEAR (r.weathering, 0.8 / 1.35, 0.01);
		EXPECT_NEAR (r.buttressHead, c.springing + 0.9, 0.02);
	}
	const Measures lower = MeasuresOf (AlteredModel ({{"sousTuile(yExt + avantToit) + tuile, faite, ", "sousTuile(yExt + avantToit) + tuile, faite + 0.2, "}}));
	EXPECT_GT (std::fabs (lower.ridge - 12.8), 0.128);
}

// Facade de Saint-Gabriel, large de 10 m : fractions de sa largeur (Roman/README.md), a 2 % de la largeur pres.
TEST (TEST_cgarchi_romanesque_provence, the_front_of_saint_gabriel_is_read_on_the_mesh)
{
	const Model m = ModelOf ({});
	const double L = 10.0, tolerance = 0.02 * L, front = -9.75, before = -10.5;
	EXPECT_NEAR (before + Reach (m, {before, 3.5, 5.0}, kEast), front, 1e-3);
	// Arc bas, de naissance a 0,53 L et large de 0,53 L ; son fond a 0,6 m.
	const double inside = front + 0.3;
	EXPECT_NEAR (2 * (2.5 + Reach (m, {inside, 2.5, 5.2}, kNorth)), 0.53 * L, tolerance);
	EXPECT_NEAR (Above (m, {inside, 0, 7.5}), 0.795 * L, tolerance);
	EXPECT_NEAR (before + Reach (m, {before, 0.0, 7.5}, kEast), front + 0.6, 1e-3);
	// Corniche de dessus a 0,92 L ; arc haut, brise, de meme largeur.
	EXPECT_NEAR (Below (m, {front - 0.1, 0, 11.0}), 0.92 * L, tolerance);
	EXPECT_NEAR (WidthAt (m, {inside, 0, 9.25}), 0.53 * L, tolerance);
	const double top = Above (m, {inside, 0, 11.6}), flank = Above (m, {inside, 1.3, 9.3});
	EXPECT_NEAR (top, 1.234 * L, tolerance);
	EXPECT_LT (flank - 9.2, (top - 9.2) * 0.9);                            // plus aigu qu'un plateau
	EXPECT_NEAR (Below (m, {front + 0.3, 0.3, 14.0}), 1.32 * L - 0.3 * 0.532, tolerance);
	// Porte : 0,175 L de large, linteau a 0,21 L ; colonnes a 0,175 L de l'axe, hautes de 0,42 L ; fronton dans l'arc.
	const Light door = DoorLight (ModelOf ({{"vantaux", "non"}}), 0.02);
	EXPECT_NEAR (door.hi[0] - door.lo[0], 0.175 * L, 0.05);
	EXPECT_NEAR (door.hi[1], 0.21 * L, 0.05);
	const double wall = front + 0.6;
	const auto shaft = [&] (double y) { return before + Reach (m, {before, y, 2.0}, kEast); };
	EXPECT_LT (shaft (1.75), wall - 0.3);
	EXPECT_LT (shaft (-1.75), wall - 0.3);
	EXPECT_NEAR (shaft (1.75 + 0.3), wall, 1e-3);
	const double tip = Below (m, {wall - 0.2, 0.0, 7.5});
	EXPECT_GT (tip, 0.6 * L);
	EXPECT_LT (tip, 0.795 * L - 0.1);
	// Trois marches, du parvis au seuil.
	for (const auto &[x, z] : {std::pair {front - 0.25, 0.0}, {front - 0.66, -0.16}, {front - 0.98, -0.32}})
		EXPECT_NEAR (Below (m, {x, 0.0, 1.0}), z, 1e-3);
}

// Le fronton entier est dans le vide de l'arc bas, comme les anneaux de l'oculus dans celui de l'arc haut, au-dessus de la corniche.
TEST (TEST_cgarchi_romanesque_provence, the_pediment_and_the_rings_stand_clear_in_their_arches)
{
	const auto clash = [] (const Model &m) {
		const double front = -(HalfLength (m) + 1.2);
		std::size_t judged = 0, bad = 0;
		// La couche avant est le mur le plus a l'ouest ; un point d'un relief pris dans elle y est cache.
		std::vector<rc::Facet> layer;
		std::size_t first = 0;
		for (const rc::Piece &p : m.pieces)
		{
			const rc::Bounds b = rc::BoundsOf (p);
			if (p.terminal == "roman.mur" && std::fabs (b.lo[0] - front) < 1e-3 && b.hi[0] < front + 0.61)
				layer.assign (m.facets.begin () + static_cast<std::ptrdiff_t> (first), m.facets.begin () + static_cast<std::ptrdiff_t> (first + p.f.size ()));
			first += p.f.size ();
		}
		const rc::UpRay solid (layer);
		for (const rc::Piece &p : m.pieces)
		{
			const rc::Bounds b = rc::BoundsOf (p);
			const bool relief = b.hi[0] < front + 0.601 && b.lo[0] > front - 0.5 && b.lo[2] > 0.0 && p.terminal != "roman.mur" && p.terminal != "roman.moulure";
			for (std::size_t i = 0; relief && i < p.v.size (); ++i)
			{
				++judged;
				V3 at = p.v[i];
				at[0] = std::max (at[0], front) + 0.011;
				bad += solid.From ({at[0], at[1] + 4.1e-6, at[2]}).winding > 0 ? 1 : 0;
			}
			if (p.terminal == "roman.arcature")
				bad += b.lo[2] < 0.92 * OculusLevel (m) / 1.04 + 0.05 ? 1 : 0;
		}
		EXPECT_GT (judged, 500u);
		return bad;
	};
	for (const Params &params : std::vector<Params> {{}, {{"largeur", "4"}, {"abside", "2.4"}, {"fenetre", "0.3"}, {"clef", "11.5"}}, {{"largeur", "8.8"}, {"clef", "13.9"}, {"faite", "15.6"}}})
		EXPECT_EQ (clash (ModelOf (params)), 0u) << Text (params);
	EXPECT_GT (clash (AlteredModel ({{"let hColonne = 0.42 * corps", "let hColonne = 0.56 * corps"}})), 0u);
	EXPECT_GT (clash (AlteredModel ({{"let rAnneaux = 0.105 * corps", "let rAnneaux = 0.13 * corps"}})), 0u);
}

// Jours vus de part en part : fenetres au sud, oculus, porte ; aucune fenetre au nord.
TEST (TEST_cgarchi_romanesque_provence, the_bays_let_light_through)
{
	for (const Params &params : kSettings)
		EXPECT_EQ (BlockedBays (ModelOf (params)), "") << Text (params);
	const Model m = ModelOf ({});
	const Light window = WindowLight (m, 1, 0.01), oculus = OculusLight (m, 10.4, 0.01);
	EXPECT_NEAR (window.hi[0] - window.lo[0], 0.5, 0.02);
	EXPECT_NEAR (window.hi[1], 5.85, 0.02);
	EXPECT_NEAR (window.lo[1], 4.05, 0.02);
	EXPECT_NEAR (oculus.hi[0] - oculus.lo[0], 0.8, 0.02);
	EXPECT_NEAR (oculus.hi[1] - oculus.lo[1], 0.8, 0.02);
	EXPECT_NEAR (oculus.area, 3.14159265 * 0.16, 0.01);                   // rond, non carre
	for (int k = 0; k < 3; ++k)
		EXPECT_LT (Reach (m, {(k - 1) * 5.7, 8.0, 5.0}, kSouth), 4.0) << "fenetre au nord";
	// Fenetre du chevet, dans l'axe.
	EXPECT_GT (Reach (m, {20.0, 0.0, 4.5}, kWest), 20.0);
	// Fenetres au-dessus de leur niche, pilastres devant elles, oculus plus haut, joints ouverts entre les planches.
	EXPECT_NE (BlockedBays (AlteredModel ({{"h [each k in 0 .. travees - 1 : appui] m", "h [each k in 0 .. travees - 1 : appui + 2] m"}})), "");
	EXPECT_NE (BlockedBays (AlteredModel ({{"let axeDoubleau(k) = (k - travees / 2) * travee", "let axeDoubleau(k) = (k - 0.5 - travees / 2) * travee"}})), "");
	EXPECT_NE (BlockedBays (AlteredModel ({{"let zOculus = 1.04 * corps", "let zOculus = 1.16 * corps"}})), "");
	EXPECT_NE (BlockedBays (AlteredModel ({{"    for i in 1 .. nPlanches - 1 : Languette(face, position, u0, g, i * largeurVantail / nPlanches)\n", ""}, {"nPlanches + 0.001", "nPlanches + 0.02"}}, {{"vantaux", "fermes"}})), "");
}

// Dalle relevee dans l'abside, sous son arc compris ; une marche de 0,2 m apres l'autre devant elle.
TEST (TEST_cgarchi_romanesque_provence, the_apse_floor_is_raised_on_its_steps)
{
	for (const int steps : {0, 1, 5})
	{
		const Model m = ModelOf ({{"marches", std::to_string (steps)}});
		for (const double x : {8.7, 9.7, 11.5})
			EXPECT_NEAR (rc::PavingAt (m, x, 0.2), 0.2 * steps, 1e-4) << steps << " " << x;
		std::set<int> levels;
		for (double x = 5.5; x < 8.7; x += 0.05)
			levels.insert (static_cast<int> (std::lround (rc::PavingAt (m, x, 0.2) * 100.0)));
		EXPECT_EQ (levels.size (), static_cast<std::size_t> (steps) + 1);
		EXPECT_NEAR (rc::PavingAt (m, 0.0, 0.2), 0.0, 1e-4);
	}
}

// Ni charpente, ni colonne dans la nef : le bois n'est que dans les vantaux, et seules les colonnes du portail sont tournees.
TEST (TEST_cgarchi_romanesque_provence, the_nave_has_neither_timber_nor_columns)
{
	for (const char *leaves : {"ouverts", "fermes", "non"})
	{
		const Model m = ModelOf ({{"vantaux", leaves}});
		std::size_t wood = 0, far = 0, turned = 0, inner = 0;
		for (std::size_t i = 0; i < m.pieces.size (); ++i)
		{
			const rc::Bounds b = rc::BoundsOf (m.pieces[i]);
			const Matter matter = m.matters[i].front ();
			wood += matter == Matter::Timber ? 1 : 0;
			far += matter == Matter::Timber && b.hi[0] > -8.55 + 1.3 ? 1 : 0;
			const bool column = (m.pieces[i].terminal == "roman.tournee" || m.pieces[i].terminal == "roman.chapiteau") && matter == Matter::CutStone;
			turned += column ? 1 : 0;
			inner += column && b.hi[0] > -9.0 ? 1 : 0;
		}
		EXPECT_EQ (wood > 0, std::string (leaves) != "non") << leaves;
		EXPECT_EQ (far, 0u);
		EXPECT_EQ (turned, 6u);
		EXPECT_EQ (inner, 0u);
	}
}

// Les deux moities se repondent, aux fenetres du sud et a leurs vitrages pres.
TEST (TEST_cgarchi_romanesque_provence, the_halves_mirror_each_other_but_for_the_south_windows)
{
	const auto unmirrored = [] (const Model &m) {
		Model kept = m;
		kept.facets.clear ();
		for (const rc::Facet &f : m.facets)
		{
			const double y = (f.p[0][1] + f.p[1][1] + f.p[2][1]) / 3.0, x = (f.p[0][0] + f.p[1][0] + f.p[2][0]) / 3.0, half = Of (m, "largeur") / 2.0 + Of (m, "niche");
			// Les deux murs de fond, seuls perces d'un cote.
			if (std::fabs (y) > half - 1e-3 && std::fabs (y) < HalfWidth (m) + 1e-3 && std::fabs (x) < HalfLength (m) && f.terminal == "roman.mur")
				continue;
			kept.facets.push_back (f);
		}
		return rc::UnmirroredMatters (kept);
	};
	for (const Params &params : std::vector<Params> {{}, kCannes, {{"vantaux", "fermes"}, {"facade", "nue"}, {"travees", "2"}}})
	{
		const rc::Tally tally = unmirrored (ModelOf (params));
		EXPECT_GT (tally.tested, 2000u);
		EXPECT_EQ (tally.bad, 0u) << Text (params);
	}
	EXPECT_GT (unmirrored (AlteredModel ({{"    Colonne(1)\n", ""}})).bad, 0u);
}

// Corbeaux de la corniche du sud : a pas regulier, interrompus la seulement ou un contrefort monte jusqu'a eux.
TEST (TEST_cgarchi_romanesque_provence, the_corbels_stop_at_the_buttresses_that_reach_them)
{
	struct Row
	{
		std::size_t corbels = 0, hidden = 0;   // hidden : dans un contrefort
		double widest = 0.0;                   // d'axe en axe
	};
	const auto rowOf = [] (const Model &m) {
		Row row;
		std::vector<double> axes;
		std::vector<rc::Bounds> buttresses;
		for (const rc::Piece &p : m.pieces)
		{
			const rc::Bounds b = rc::BoundsOf (p);
			if (b.lo[1] < -HalfWidth (m) - 0.05 && b.hi[1] < -HalfWidth (m) + 1e-3 && (p.terminal == "roman.boite" || (p.terminal == "roman.moulure" && b.lo[1] < -HalfWidth (m) - 0.4)))
				buttresses.push_back (b);
		}
		for (const rc::Piece &p : m.pieces)
		{
			const rc::Bounds b = rc::BoundsOf (p);
			if (p.terminal != "roman.moulure" || std::fabs (b.hi[1] + HalfWidth (m)) > 1e-3 || std::fabs (b.hi[0] - b.lo[0] - 0.2) > 1e-3)
				continue;
			axes.push_back ((b.lo[0] + b.hi[0]) / 2.0);
			row.hidden += std::any_of (buttresses.begin (), buttresses.end (), [&] (const rc::Bounds &a) { return a.lo[0] < b.hi[0] - 1e-3 && a.hi[0] > b.lo[0] + 1e-3 && a.hi[2] > b.lo[2]; }) ? 1 : 0;
		}
		std::sort (axes.begin (), axes.end ());
		row.corbels = axes.size ();
		for (std::size_t i = 1; i < axes.size (); ++i)
			row.widest = std::max (row.widest, axes[i] - axes[i - 1]);
		return row;
	};
	const Row low = rowOf (ModelOf (kMontmajour)), high = rowOf (ModelOf ({})), none = rowOf (ModelOf (kCannes));
	EXPECT_GT (std::min ({low.corbels, high.corbels, none.corbels}), 20u);
	EXPECT_EQ (low.hidden + high.hidden + none.hidden, 0u);
	EXPECT_LT (std::max (low.widest, none.widest), 0.6);
	EXPECT_GT (high.widest, 1.3);
}

// Vantaux ouverts : hors de la maconnerie, et la voie libre entre eux.
TEST (TEST_cgarchi_romanesque_provence, the_leaves_turn_clear_of_the_masonry)
{
	const auto stuck = [] (const Model &m) {
		std::vector<rc::Facet> built;
		std::size_t first = 0;
		for (std::size_t i = 0; i < m.pieces.size (); first += m.pieces[i].f.size (), ++i)
			if (m.pieces[i].terminal != "roman.panneau" && m.matters[i].front () != Matter::Iron)
				built.insert (built.end (), m.facets.begin () + static_cast<std::ptrdiff_t> (first), m.facets.begin () + static_cast<std::ptrdiff_t> (first + m.pieces[i].f.size ()));
		const rc::UpRay solid (built);
		std::size_t bad = 0, judged = 0;
		for (const rc::Facet &f : m.facets)
			if (f.matter == Matter::Timber)
				for (const V3 &q : rc::PointsBefore (f))
				{
					++judged;
					bad += solid.From (q).winding > 0 ? 1 : 0;
				}
		EXPECT_GT (judged, 100u);
		return bad;
	};
	for (const char *leaves : {"ouverts", "fermes"})
		for (const Params &base : std::vector<Params> {{}, {{"largeur", "4"}, {"abside", "2.4"}, {"fenetre", "0.3"}, {"clef", "11.5"}}, kMontmajour})
		{
			Params params = base;
			params["vantaux"] = leaves;
			EXPECT_EQ (stuck (ModelOf (params)), 0u) << Text (params);
		}
	EXPECT_GT (stuck (AlteredModel ({{"let axeRabattu = 0.03", "let axeRabattu = 1.8"}})), 0u);

	// Rabattus contre la facade, a plat ; d'equerre dans une nef trop etroite pour qu'ils y tournent.
	const auto reach = [] (const Model &m) {
		double x = -1e9;
		for (const rc::Facet &f : m.facets)
			for (const V3 &p : f.p)
				x = f.matter == Matter::Timber ? std::max (x, p[0]) : x;
		return x + HalfLength (m);
	};
	EXPECT_LT (reach (ModelOf ({})), 0.2);
	const Model narrow = ModelOf ({{"largeur", "4"}, {"niche", "1.6"}, {"murFond", "2"}, {"clef", "13.5"}, {"faite", "14.3"}, {"abside", "2.4"}, {"fenetre", "0.3"}});
	EXPECT_GT (reach (narrow), 0.8);
	EXPECT_EQ (stuck (narrow), 0u);
}

// --- refus ---

namespace
{

std::string RequireLine (const std::string &motif)
{
	const std::string text (sg::RomanesqueProvenceGrammarText ());
	const std::size_t at = text.find (motif);
	if (at == std::string::npos)
	{
		ADD_FAILURE () << "aucune contrainte : " << motif;
		return "";
	}
	const std::size_t from = text.rfind ("\nrequire ", at) + 1;
	return text.substr (from, text.find ('\n', at) + 1 - from);
}

Refusal Judge (const Params &params)
{
	return RefusalOf ([&] { sg::Instantiate (sg::RomanesqueProvenceGrammar (), params); });
}

} // namespace

// Un cas par contrainte : elle seule le refuse, et son message nomme au moins un reglage a changer.
TEST (TEST_cgarchi_romanesque_provence, impossible_settings_are_refused_by_name)
{
	struct Case
	{
		Params params;
		const char *subject, *motif;
	};
	const std::vector<Case> cases = {
		{{{"niche", "0.29"}}, "niche", "niches trop peu profondes"},
		{{{"contrefort", "0.09"}}, "contrefort", "contreforts trop minces"},
		{{{"clef", "11.54"}}, "clef", "plus basse que le plein cintre"},
		{{{"faite", "12.3"}}, "faite", "moins de 0,20 m de maconnerie"},
		{{{"largeurNiche", "4.8"}}, "largeurNiche", "niches trop larges entre les pilastres"},
		{{{"imposteNiche", "6.4"}}, "imposteNiche", "niches prises dans le bandeau"},
		{{{"largeurNiche", "1.5"}, {"fenetre", "0.8"}, {"elancement", "2"}}, "fenetre", "trop larges pour la niche"},
		{{{"niche", "0"}, {"imposteNiche", "7.9"}}, "imposteNiche", "prises dans le bandeau ou la corniche"},
		{{{"imposteNiche", "2"}, {"elancement", "4.5"}}, "elancement", "trop pres du sol"},
		{{{"abside", "5.75"}}, "abside", "aussi large que la nef"},
		{{{"abside", "5.6"}, {"niche", "0.3"}, {"murFond", "0.5"}}, "abside", "plus large que le mur est"},
		{{{"hauteurAbside", "6.2"}}, "hauteurAbside", "plus haut que la naissance du berceau"},
		{{{"abside", "2"}, {"fenetre", "0.8"}, {"elancement", "2"}}, "fenetre", "trop large pour l'abside"},
		{{{"hauteurAbside", "2.8"}, {"elancement", "1.5"}, {"fenetre", "0.2"}}, "marches", "cul-de-four trop bas"},
		{{{"hauteurAbside", "3.3"}}, "marches", "trop pres de son sol"},
		{{{"largeur", "4"}, {"niche", "0"}, {"murFond", "0.9"}, {"abside", "2.2"}, {"fenetre", "0.3"}}, "facade", "facade = nue"},
	};
	const std::string text (sg::RomanesqueProvenceGrammarText ());
	std::size_t constraints = 0;
	for (std::size_t at = text.find ("\nrequire "); at != std::string::npos; at = text.find ("\nrequire ", at + 1))
		++constraints;
	EXPECT_EQ (cases.size (), constraints) << "un cas par contrainte de la grammaire";
	const Params names = sg::Instantiate (sg::RomanesqueProvenceGrammar (), {}).parameters;
	for (const Case &c : cases)
	{
		const Refusal r = Judge (c.params);
		EXPECT_EQ (r.category, "contrainte") << c.motif;
		EXPECT_EQ (r.subject, c.subject) << c.motif << " : " << r.message;
		EXPECT_NE (r.message.find (c.motif), std::string::npos) << c.motif << " / " << r.message;
		EXPECT_EQ (RefusalOf ([&] { sg::Instantiate (Altered ({{RequireLine (c.motif), ""}}), c.params); }).message, "") << "une autre contrainte refuse le cas de : " << c.motif;
		const std::string line = RequireLine (c.motif);
		EXPECT_TRUE (std::any_of (names.begin (), names.end (), [&] (const auto &p) {
			return line.find ("(" + p.first + ")") != std::string::npos || line.find ("(" + p.first + " = ") != std::string::npos || line.find ("(" + p.first + ",") != std::string::npos;
		})) << line;
	}
}

// Une limite atteinte exactement est admise ; 1 mm au-dela, refusee.
TEST (TEST_cgarchi_romanesque_provence, limits_met_exactly_are_accepted)
{
	for (const auto &[name, at, beyond] : std::vector<std::array<std::string, 3>> {
	         {"niche", "0.3", "0.299"}, {"contrefort", "0.1", "0.099"}, {"clef", "11.55", "11.549"}, {"largeurNiche", "4.7", "4.701"}, {"abside", "5.7", "5.701"}})
	{
		Params params = {{name, at}};
		if (name == "abside")
			params["hauteurAbside"] = "5";
		EXPECT_EQ (Judge (params).message, "") << name;
		params[name] = beyond;
		EXPECT_NE (Judge (params).message, "") << name;
	}
}

// --- balayage ---

namespace
{

constexpr std::size_t kParts = 8, kDraws = 320;

std::string Decimal (double v, int digits)
{
	char text[32];
	std::snprintf (text, sizeof text, "%.*f", digits, v);
	return text;
}

// Tirages autour des modeles : chaque cote garde celle d'un modele, ou en prend une de son domaine, arrondie au dixieme ou non.
std::vector<Params> DomainCases ()
{
	std::mt19937 random (20270101u);
	const auto draw = [&] { return static_cast<double> (random ()) / 4294967296.0; };
	std::vector<Params> cases;
	for (std::size_t i = 0; i < kDraws; ++i)
	{
		const std::array<Params, 4> models = {Params {}, kSaintesMaries, kMontmajour, kCannes};
		Params p = models[i % 4];
		const int digits = i / 4 % 2 == 0 ? 1 : 3;
		for (const Provence::FloatRange &r : Provence::FloatRanges ())
			if (draw () < 0.3)
				p[r.grammar] = Decimal (r.min + draw () * (r.max - r.min), digits);
		p["travees"] = std::to_string (2 + static_cast<int> (draw () * 3));
		p["marches"] = std::to_string (static_cast<int> (draw () * 7));
		p["segments"] = std::to_string (32 + static_cast<int> (draw () * 65));
		p["facade"] = draw () < 0.6 ? "saintGabriel" : "nue";
		p["vantaux"] = draw () < 0.6 ? "ouverts" : "fermes";
		p["vitrages"] = draw () < 0.4 ? "oui" : "non";
		// La voute et le toit suivent la largeur et la naissance, ou presque tout serait refuse.
		const Params full = sg::Instantiate (sg::RomanesqueProvenceGrammar (), {}).parameters;
		const auto value = [&] (const char *name) { return std::stod (p.count (name) != 0 ? p.at (name) : full.at (name)); };
		const double crown = value ("imposte") + value ("largeur") / 2.0 * (1.0 + draw () * 0.9);
		p["clef"] = Decimal (std::min (18.0, crown), digits);
		p["faite"] = Decimal (std::min (20.0, crown + 0.45 + draw () * 1.6), digits);
		cases.push_back (p);
	}
	return cases;
}

} // namespace

class RomanesqueProvenceDomain : public testing::TestWithParam<std::size_t>
{
};

TEST_P (RomanesqueProvenceDomain, every_setting_gives_a_sound_church_or_a_named_constraint)
{
	std::size_t meshes = 0, refusals = 0;
	std::map<std::string, std::size_t> motifs;
	const std::vector<Params> cases = DomainCases ();
	for (std::size_t i = 0; i < cases.size (); ++i)
	{
		if (i / 4 % kParts != GetParam ())
			continue;
		SCOPED_TRACE (Text (cases[i]));
		Model m;
		const Refusal r = RefusalOf ([&] { m = ModelOf (cases[i]); });
		if (!r.message.empty ())
		{
			EXPECT_EQ (r.category, "contrainte") << r.message;
			++refusals;
			++motifs[r.subject];
			continue;
		}
		++meshes;
		for (const rc::Piece &p : m.pieces)
			EXPECT_EQ (rc::Defect (p, 1e-6), "") << p.terminal;
		EXPECT_LT (SeenOverlap (m), 1e-3);
		EXPECT_EQ (LooseText (m), "");
		EXPECT_EQ (BlockedBays (m), "");
	}
	std::printf ("balayage : %zu maillages, %zu refus\n", meshes, refusals);
	for (const auto &[subject, count] : motifs)
		std::printf ("  %s : %zu\n", subject.c_str (), count);
	EXPECT_GT (meshes, 8u);
	EXPECT_GT (refusals, 4u);
}

INSTANTIATE_TEST_SUITE_P (TEST_cgarchi_romanesque_provence, RomanesqueProvenceDomain, testing::Range (std::size_t {0}, kParts));

// --- forme et catalogue ---

TEST (TEST_cgarchi_romanesque_provence, the_catalogue_entry_mirrors_the_grammar)
{
	const ParametricShapeEntry &entry = cgarchi::RomanesqueParametricShapes ().back ();
	EXPECT_STREQ (entry.id, "shape.romanesque.provence");
	EXPECT_STREQ (entry.name, "Romanesque Provencal Church");
	EXPECT_STREQ (entry.category, "romanesque");
	std::unique_ptr<IParameterized> made = entry.make ();
	auto *shape = dynamic_cast<Provence *> (made.get ());
	ASSERT_NE (shape, nullptr);
	EXPECT_EQ (shape->GetName (), "Romanesque Provencal Church");
	EXPECT_EQ (shape->LastError (), "");
	EXPECT_EQ (shape->PieceCount (), 229u);
	const sg::Instance byDefault = sg::Instantiate (sg::RomanesqueProvenceGrammar (), {});
	EXPECT_EQ (cgarchi::RomanesqueProvenceGrammarParameters (Provence::Settings ()), byDefault.parameters);
	EXPECT_EQ (shape->GetParameters ().size (), byDefault.parameters.size ());
	sg::MeshSink sink;
	sg::Derive (byDefault, sink);
	EXPECT_EQ (shape->GetMesh ()->GetVertices (), sink.Vertices ());
	EXPECT_EQ (shape->GetMesh ()->GetNFaces (), sink.FaceCount ());

	// Bornes de la forme : admises par la grammaire, refusees juste au-dela.
	const auto domain = [] (const char *name, const std::string &value) { return Judge ({{name, value}}).category != "parametre-domaine"; };
	for (const Provence::FloatRange &r : Provence::FloatRanges ())
	{
		EXPECT_TRUE (domain (r.grammar, std::to_string (r.min)) && domain (r.grammar, std::to_string (r.max))) << r.name;
		EXPECT_FALSE (domain (r.grammar, std::to_string (r.min - 0.01f)) || domain (r.grammar, std::to_string (r.max + 0.01f))) << r.name;
	}
	for (const Provence::IntRange &r : Provence::IntRanges ())
	{
		EXPECT_TRUE (domain (r.grammar, std::to_string (r.min)) && domain (r.grammar, std::to_string (r.max))) << r.name;
		EXPECT_FALSE (domain (r.grammar, std::to_string (r.min - 1)) || domain (r.grammar, std::to_string (r.max + 1))) << r.name;
	}
}

// Chaque parametre expose change le maillage ; un refus le vide et se nomme ; les valeurs hors domaine sont ramenees dedans.
TEST (TEST_cgarchi_romanesque_provence, the_shape_applies_its_parameters_and_reports_refusals)
{
	Provence shape;
	const std::vector<float> reference = shape.GetMesh ()->GetVertices ();
	const std::size_t count = shape.GetParameters ().size ();
	EXPECT_EQ (count, 25u);
	for (std::size_t i = 0; i < count; ++i)
	{
		Provence changed;
		std::vector<Parameter> parameters = changed.GetParameters ();
		Parameter &p = parameters[i];
		if (p.GetName () == "Materials")
			continue;   // matieres : the_shape_carries_the_matters_of_the_pieces
		if (p.GetType () == Parameter::FLOAT)
			p.SetFloat (p.GetFloat () * (p.GetName () == "Ridge height" ? 1.01f : 0.99f));   // plus bas, le faite serait refuse
		else
			p.SetInt (p.GetInt () == 0 ? 1 : p.GetInt () == 96 ? 64 : p.GetInt () - 1);
		changed.Regenerate ();
		EXPECT_EQ (changed.LastError (), "") << p.GetName ();
		EXPECT_NE (changed.GetMesh ()->GetVertices (), reference) << p.GetName ();
	}

	Provence::Settings s;
	s.vaultCrown = 11.0f;
	shape.SetSettings (s);
	shape.Regenerate ();
	EXPECT_EQ (shape.GetMesh ()->GetNFaces (), 0u);
	EXPECT_EQ (shape.PieceCount (), 0u);
	EXPECT_EQ (shape.LastError ().find ("contrainte (clef) : "), 0u) << shape.LastError ();

	s = Provence::Settings ();
	s.nicheDepth = s.buttressProjection = 0.001f;
	s.apseDiameter = std::numeric_limits<float>::quiet_NaN ();
	s.segments = 1 << 20;
	s.facade = s.doorLeaves = s.materials = 9;
	s.glazing = -1;
	shape.SetSettings (s);
	shape.Regenerate ();
	EXPECT_EQ (shape.LastError (), "");
	const Provence::Settings &kept = shape.GetSettings ();
	EXPECT_EQ (kept.nicheDepth, 0.3f);
	EXPECT_EQ (kept.buttressProjection, 0.1f);
	EXPECT_EQ (kept.apseDiameter, 4.7f);
	EXPECT_EQ (kept.segments, 512);
	EXPECT_EQ (kept.facade, 1);
	EXPECT_EQ (kept.doorLeaves, 2);
	EXPECT_EQ (kept.materials, 2);
	EXPECT_EQ (kept.glazing, 0);
}

TEST (TEST_cgarchi_romanesque_provence, the_shape_carries_the_matters_of_the_pieces)
{
	Provence shape;
	const Mesh &mesh = *shape.GetMesh ();
	const Model m = ModelOf ({});
	ASSERT_EQ (mesh.GetNFaces (), m.facets.size ());
	std::size_t wrong = 0;
	for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
	{
		const Material *material = mesh.GetMaterial (static_cast<unsigned> (mesh.GetFaceMaterialId (f)));
		wrong += material && material->GetName () == cgarchi::romanesque::MatterName (m.facets[f].matter) ? 0 : 1;
	}
	EXPECT_EQ (wrong, 0u);
	Provence::Settings s;
	s.materials = 1;
	shape.SetSettings (s);
	shape.Regenerate ();
	EXPECT_GT (shape.GetMesh ()->GetNFaces (), 0u);
	EXPECT_EQ (shape.GetMesh ()->GetNMaterials (), 0u);
}
