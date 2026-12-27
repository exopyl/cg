// Petite eglise romane : grammaire romanesque-church/v2, bibliotheque `roman`,
// forme au catalogue (src/cgarchi/docs/romanesque_church_implementation.md).
//
//   chaque piece fermee, orientee, sans triangle degenere ; aucune face
//       coplanaire superposee ; symetrie nord-sud ; murs sous le toit ;
//   cotes mesurees sur le maillage, effet mesure de chaque reglage ;
//   refus nommes ; balayage : maillage ferme, ou contrainte de la grammaire ;
//   catalogue et enveloppe.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include <cgarchi/parameterized_romanesque_church.h>
#include <cgarchi/romanesque_parametric_catalog.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_roman.h>

#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/parametric_catalog.h"
#include "romanesque_mesh_checks.h"

namespace sg = cgarchi::shape_grammar;
namespace rc = romanesque_checks;
using Church = cgarchi::ParameterizedRomanesqueChurch;

namespace
{

std::vector<rc::Piece> Pieces (const sg::MeshSink &sink)
{
	std::vector<rc::Piece> pieces;
	for (const sg::MeshPart &p : sink.Parts ())
		pieces.push_back (rc::PieceOf (p.terminal, sink.Vertices (), p.firstVertex, p.vertexCount, sink.Faces (), p.firstFace, p.faceCount));
	return pieces;
}

std::vector<rc::Piece> Derive (const sg::GrammarParameters &params)
{
	sg::MeshSink sink;
	sg::Derive (sg::Instantiate (sg::RomanesqueChurchGrammar (), params), sink);
	return Pieces (sink);
}

const std::vector<std::string> kBelfries = {"mur", "tour", "aucun"};

// Indices des pieces, ordre de la grammaire.
enum { kGround, kSouth, kNorth, kWest, kEast, kApse, kCrown, kFirstButtress };

struct Box
{
	double lo[3] = {1e9, 1e9, 1e9}, hi[3] = {-1e9, -1e9, -1e9};
};

Box BoxOf (const std::vector<rc::V3> &v)
{
	Box b;
	for (const rc::V3 &p : v)
		for (int k = 0; k < 3; ++k)
		{
			b.lo[k] = std::min (b.lo[k], p[k]);
			b.hi[k] = std::max (b.hi[k], p[k]);
		}
	return b;
}

// Sommets d'une piece retenus par `keep`.
Box BoxWhere (const rc::Piece &p, const std::function<bool (const rc::V3 &)> &keep)
{
	std::vector<rc::V3> v;
	std::copy_if (p.v.begin (), p.v.end (), std::back_inserter (v), keep);
	return BoxOf (v);
}

bool Near (double a, double b) { return std::fabs (a - b) < 1e-5; }

std::size_t CountOf (const std::vector<rc::Piece> &pieces, const std::string &terminal)
{
	return static_cast<std::size_t> (std::count_if (pieces.begin (), pieces.end (), [&] (const rc::Piece &p) { return p.terminal == terminal; }));
}

const rc::Piece &NaveRoof (const std::vector<rc::Piece> &pieces)
{
	return *std::find_if (pieces.begin (), pieces.end (), [] (const rc::Piece &p) { return p.terminal == "roman.prisme"; });
}

struct Refusal
{
	std::string category, subject, message;
};

Refusal RefusalOf (const sg::GrammarParameters &params)
{
	try
	{
		Derive (params);
	}
	catch (const sg::GrammarError &e)
	{
		return {sg::CategoryId (e.Category ()), e.Subject (), e.what ()};
	}
	return {};
}

} // namespace

TEST (TEST_cgarchi_romanesque_church, every_piece_is_closed_for_the_three_belfries)
{
	const std::map<std::string, std::size_t> count = {{"mur", 19}, {"tour", 23}, {"aucun", 18}};
	for (const std::string &belfry : kBelfries)
	{
		SCOPED_TRACE (belfry);
		const std::vector<rc::Piece> pieces = Derive ({{"clocher", belfry}});
		EXPECT_EQ (pieces.size (), count.at (belfry));
		for (std::size_t i = 0; i < pieces.size (); ++i)
			EXPECT_EQ (rc::Defect (pieces[i]), "") << i << " " << pieces[i].terminal;
	}
}

// Le controle de fermeture voit un triangle ote, retourne ou aplati.
TEST (TEST_cgarchi_romanesque_church, the_closure_check_fails_on_broken_pieces)
{
	const rc::Piece good = Derive ({})[kWest];
	rc::Piece open = good, flipped = good, inverted = good, flat = good;
	open.f.pop_back ();
	EXPECT_NE (rc::Defect (open), "");
	std::swap (flipped.f[0][1], flipped.f[0][2]);
	EXPECT_NE (rc::Defect (flipped), "");
	for (rc::Tri &t : inverted.f)
		std::swap (t[1], t[2]);
	EXPECT_EQ (rc::Defect (inverted), "volume <= 0");
	flat.v[flat.f[0][0]] = flat.v[flat.f[0][1]];
	EXPECT_EQ (rc::Defect (flat), "triangle degenere");
}

TEST (TEST_cgarchi_romanesque_church, no_two_pieces_show_overlapping_coplanar_faces)
{
	for (const std::string &belfry : kBelfries)
		for (const sg::GrammarParameters &extra :
		     std::vector<sg::GrammarParameters> {{}, {{"saillie", "0"}}, {{"saillie", "1"}, {"travees", "2"}}, {{"abside", "5.4"}, {"hauteurAbside", "3.4"}},
		                                         {{"epaisseur", "0.6"}, {"ressauts", "1"}}, {{"pente", "1"}}})
		{
			sg::GrammarParameters params = extra;
			params["clocher"] = belfry;
			const std::vector<rc::Piece> pieces = Derive (params);
			EXPECT_LT (rc::CoplanarOverlap (pieces), 1e-3) << belfry << " " << (extra.empty () ? "" : extra.begin ()->first);
		}
	const std::vector<rc::Piece> pieces = Derive ({{"clocher", "tour"}, {"largeurClocher", "7.8"}});
	EXPECT_LT (rc::CoplanarOverlap (pieces), 1e-3) << "tour de la largeur de la facade";

	// Le controle voit une piece posee en double.
	std::vector<rc::Piece> twice = pieces;
	twice.push_back (twice[kApse]);
	EXPECT_GT (rc::CoplanarOverlap (twice), 1.0);
}

TEST (TEST_cgarchi_romanesque_church, the_church_is_symmetric_north_to_south)
{
	for (const std::string &belfry : kBelfries)
	{
		std::vector<rc::V3> v;
		for (const rc::Piece &p : Derive ({{"clocher", belfry}}))
			v.insert (v.end (), p.v.begin (), p.v.end ());
		std::sort (v.begin (), v.end ());
		std::size_t alone = 0;
		for (const rc::V3 &p : v)
		{
			bool found = false;
			for (auto it = std::lower_bound (v.begin (), v.end (), rc::V3 {p[0] - 1e-5, -1e9, -1e9}); !found && it != v.end () && (*it)[0] <= p[0] + 1e-5; ++it)
				found = std::fabs ((*it)[1] + p[1]) < 1e-5 && std::fabs ((*it)[2] - p[2]) < 1e-5;
			alone += found ? 0 : 1;
		}
		EXPECT_EQ (alone, 0u) << belfry << ", " << v.size () << " sommets";
	}
}

// Cotes par defaut, lues sur les sommets.
TEST (TEST_cgarchi_romanesque_church, the_default_dimensions_are_measured_on_the_mesh)
{
	const std::vector<rc::Piece> p = Derive ({});
	const Box south = BoxOf (p[kSouth].v), west = BoxOf (p[kWest].v), east = BoxOf (p[kEast].v), crown = BoxOf (p[kCrown].v), apse = BoxOf (p[kApse].v),
	          roof = BoxOf (NaveRoof (p).v), ground = BoxOf (p[kGround].v);
	// Nef de 6 x 14 m dans oeuvre, murs de 0,9 m, hauts de 6 m au nu exterieur.
	EXPECT_NEAR (south.lo[0], -7.0, 1e-5);
	EXPECT_NEAR (south.hi[0], 7.0, 1e-5);
	EXPECT_NEAR (south.lo[1], -3.9, 1e-5);
	EXPECT_NEAR (south.hi[1], -3.0, 1e-5);
	EXPECT_NEAR (BoxWhere (p[kSouth], [] (const rc::V3 &v) { return Near (v[1], -3.9); }).hi[2], 6.0, 1e-5);
	EXPECT_NEAR (south.hi[2], 6.36, 1e-5);
	EXPECT_NEAR (west.lo[0], -7.9, 1e-5);
	EXPECT_NEAR (west.hi[0], -7.0, 1e-5);
	EXPECT_NEAR (east.hi[0], 7.9, 1e-5);
	EXPECT_NEAR (east.hi[2], 7.56, 1e-5);
	EXPECT_NEAR (ground.hi[2], 0.0, 0.0);
	EXPECT_NEAR (ground.lo[2], -0.2, 1e-6);

	// Toit : arrete au revers du clocher-mur, 0,2 m d'epaisseur, pente 0,4.
	EXPECT_NEAR (roof.lo[0], -7.0, 1e-5);
	EXPECT_NEAR (roof.hi[0], 8.15, 1e-5);
	EXPECT_NEAR (roof.hi[1], 4.3, 1e-5);
	EXPECT_NEAR (roof.hi[2], 7.76, 1e-5);
	EXPECT_NEAR (roof.lo[2], 7.56 - 4.3 * 0.4, 1e-5);

	// Abside : rayons 2,25 et 3,15 m ; cul-de-four de 3,6 a 5,85 m sur l'axe.
	EXPECT_NEAR (apse.hi[0], 7.9 + 3.15, 1e-5);
	EXPECT_NEAR (apse.hi[1], 3.15, 1e-5);
	EXPECT_NEAR (apse.hi[2], 3.6, 1e-5);
	EXPECT_NEAR (crown.lo[2], 3.6, 1e-5);
	EXPECT_NEAR (crown.hi[2], 3.6 + 2.25 * std::sqrt (1.16) + 0.3, 1e-5);
	bool vaultTop = false;
	for (const rc::V3 &v : p[kCrown].v)
		vaultTop = vaultTop || (Near (v[0], 7.9) && Near (v[1], 0.0) && Near (v[2], 5.85));
	EXPECT_TRUE (vaultTop);
	// Arc triomphal : 4 m de large, 5,6 m sous clef.
	const Box arch = BoxWhere (p[kEast], [] (const rc::V3 &v) { return Near (v[0], 7.0) && std::fabs (v[1]) < 2.5 && v[2] < 6.0; });
	EXPECT_NEAR (arch.hi[1] - arch.lo[1], 4.0, 1e-5);
	EXPECT_NEAR (arch.hi[2], 5.6, 1e-5);

	// Portail : passage de 1,5 x 3 m dedans, 2,38 x 3,44 m dehors ; clocher-mur.
	const auto door = [&] (double x) { return BoxWhere (p[kWest], [&] (const rc::V3 &v) { return Near (v[0], x) && std::fabs (v[1]) < 1.5 && v[2] < 3.5; }); };
	EXPECT_NEAR (door (-7.0).hi[1] - door (-7.0).lo[1], 1.5, 1e-5);
	EXPECT_NEAR (door (-7.0).hi[2], 3.0, 1e-5);
	EXPECT_NEAR (door (-7.9).hi[1] - door (-7.9).lo[1], 2.38, 1e-5);
	EXPECT_NEAR (door (-7.9).hi[2], 3.44, 1e-5);
	const Box belfry = BoxWhere (p[kWest], [] (const rc::V3 &v) { return v[2] > 8.0; });
	EXPECT_NEAR (belfry.hi[1] - belfry.lo[1], 2 * 0.8 + 0.45 + 1.2, 1e-5);
	EXPECT_NEAR (belfry.lo[2], 7.76 + 0.35, 1e-5);

	// Contreforts de 0,6 x 0,3 m, dessus a 0,2 m sous le toit ; 5 par cote.
	EXPECT_EQ (CountOf (p, "roman.boite"), 10u);
	const Box buttress = BoxOf (p[kFirstButtress].v);
	EXPECT_NEAR (buttress.hi[0] - buttress.lo[0], 0.6, 1e-5);
	EXPECT_NEAR (buttress.lo[1], -4.2, 1e-5);
	EXPECT_NEAR (buttress.hi[1], -3.9, 1e-5);
	EXPECT_NEAR (buttress.hi[2], 6.0 - 0.12 - 0.2, 1e-5);
}

// Fenetres de la nef : une par travee, jour de 0,5 x 1,2 m a 3 m du sol,
// ebrasement de 0,85 m, au milieu des travees.
TEST (TEST_cgarchi_romanesque_church, one_splayed_window_per_bay)
{
	for (const int bays : {1, 3, 6})
	{
		const std::vector<rc::Piece> p = Derive ({{"travees", std::to_string (bays)}});
		for (const std::size_t side : {kSouth, kNorth})
			for (int k = 0; k < bays; ++k)
			{
				const double axis = -7.0 + 14.0 * (k + 0.5) / bays;
				const auto at = [&] (double y) {
					return BoxWhere (p[side], [&] (const rc::V3 &v) { return Near (std::fabs (v[1]), y) && std::fabs (v[0] - axis) < 1.0 && v[2] > 1.0 && v[2] < 5.0; });
				};
				EXPECT_NEAR (at (3.9).lo[0], axis - 0.25, 1e-5);
				EXPECT_NEAR (at (3.9).hi[0], axis + 0.25, 1e-5);
				EXPECT_NEAR (at (3.9).lo[2], 3.0, 1e-5);
				EXPECT_NEAR (at (3.9).hi[2], 4.2, 1e-5);
				EXPECT_NEAR (at (3.0).hi[0] - at (3.0).lo[0], 0.85, 1e-5);
			}
		EXPECT_EQ (CountOf (p, "roman.boite"), 2u * (static_cast<unsigned> (bays) + 1));
	}
}

// Aucun mur ne depasse du toit de la nef, hors facade du clocher-mur et tour ;
// le toit du chevet reste sous le pignon.
TEST (TEST_cgarchi_romanesque_church, walls_stay_under_the_nave_roof)
{
	for (const std::string &belfry : kBelfries)
		for (const double slope : {0.2, 0.4, 1.0})
		{
			const std::vector<rc::Piece> p = Derive ({{"clocher", belfry}, {"pente", std::to_string (slope)}});
			for (std::size_t i = kSouth; i < p.size () && (i < kFirstButtress || p[i].terminal == "roman.boite"); ++i)
			{
				if (i == kWest && belfry == "mur")
					continue;
				double over = -1e9;
				for (const rc::V3 &v : p[i].v)
					over = std::max (over, v[2] - (6.0 + (3.9 - std::fabs (v[1])) * slope));
				EXPECT_LT (over, i <= kEast ? 1e-5 : -0.05) << belfry << " " << slope << " piece " << i;
				if (i <= kEast)
					EXPECT_GT (over, -1e-5) << "jour sous le toit, piece " << i;
			}
		}
}

TEST (TEST_cgarchi_romanesque_church, the_belfry_openings_clear_the_nave_roof)
{
	// Tour : quatre faces percees, au-dessus du faite ; le toit de la nef s'arrete
	// dans l'epaisseur de son mur est.
	const std::vector<rc::Piece> p = Derive ({{"clocher", "tour"}});
	ASSERT_EQ (p.size (), 23u);
	EXPECT_NEAR (BoxOf (NaveRoof (p).v).lo[0], -8.15, 1e-5);
	Box tower;
	for (std::size_t i = 18; i < 22; ++i)
	{
		EXPECT_EQ (p[i].terminal, "roman.mur");
		const Box bells = BoxWhere (p[i], [] (const rc::V3 &v) { return v[2] > 7.8 && v[2] < 10.4; });
		EXPECT_NEAR (bells.lo[2], 7.76 + 0.35, 1e-5);
		EXPECT_NEAR (bells.hi[2], 7.76 + 0.35 + 2.7 * 0.8, 1e-5);
		std::vector<rc::V3> all = p[i].v;
		all.push_back ({tower.lo[0], tower.lo[1], tower.lo[2]});
		all.push_back ({tower.hi[0], tower.hi[1], tower.hi[2]});
		tower = i == 18 ? BoxOf (p[i].v) : BoxOf (all);
	}
	EXPECT_NEAR (tower.hi[0] - tower.lo[0], 4.25, 1e-5);
	EXPECT_NEAR (tower.hi[1] - tower.lo[1], 4.25, 1e-5);
	EXPECT_NEAR (tower.hi[0], -7.9, 1e-5);
	EXPECT_EQ (p[22].terminal, "roman.pyramide");
	EXPECT_NEAR (BoxOf (p[22].v).lo[2], tower.hi[2], 1e-5);
}

// Chaque parametre de la grammaire, deplace seul, change une cote ou un compte.
TEST (TEST_cgarchi_romanesque_church, each_parameter_has_a_measured_effect)
{
	using Pieces = std::vector<rc::Piece>;
	const auto hi = [] (const rc::Piece &p, int k) { return BoxOf (p.v).hi[k]; };
	const auto lo = [] (const rc::Piece &p, int k) { return BoxOf (p.v).lo[k]; };
	const auto window = [] (const rc::Piece &p, double y, int k, bool top) {   // premiere fenetre sud
		const Box b = BoxWhere (p, [&] (const rc::V3 &v) { return Near (v[1], y) && v[0] > -6.9 && v[0] < -3.6 && v[2] > 0.5 && v[2] < 5.9; });
		return top ? b.hi[k] : b.lo[k];
	};
	struct Effect
	{
		sg::GrammarParameters base;
		std::string name, value;
		std::function<double (const Pieces &)> measure;
		double before, after;
	};
	const std::vector<Effect> effects = {
		{{}, "largeur", "7", [&] (const Pieces &p) { return lo (p[kNorth], 1); }, 3.0, 3.5},
		{{}, "longueur", "16", [&] (const Pieces &p) { return hi (p[kSouth], 0); }, 7.0, 8.0},
		{{}, "hauteur", "7", [&] (const Pieces &p) { return hi (p[kEast], 2); }, 7.56, 8.56},
		{{}, "travees", "5", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, "roman.boite")); }, 10, 12},
		{{}, "epaisseur", "1", [&] (const Pieces &p) { return hi (p[kNorth], 1); }, 3.9, 4.0},
		{{}, "pente", "0.5", [&] (const Pieces &p) { return hi (p[kEast], 2); }, 7.56, 7.95},
		{{}, "abside", "5", [&] (const Pieces &p) { return hi (p[kApse], 1); }, 3.15, 3.4},
		{{}, "hauteurAbside", "3.8", [&] (const Pieces &p) { return hi (p[kApse], 2); }, 3.6, 3.8},
		{{}, "fenetresAbside", "1", [&] (const Pieces &p) { return BoxWhere (p[kApse], [] (const rc::V3 &v) { return v[2] > 0.1 && v[2] < 3.5; }).hi[1] > 1.0 ? 1.0 : 0.0; }, 1, 0},
		{{}, "fenetre", "0.6", [&] (const Pieces &p) { return window (p[kSouth], -3.9, 0, true) - window (p[kSouth], -3.9, 0, false); }, 0.5, 0.6},
		{{}, "elancement", "2", [&] (const Pieces &p) { return window (p[kSouth], -3.9, 2, true); }, 4.2, 4.0},
		{{}, "appui", "2.5", [&] (const Pieces &p) { return window (p[kSouth], -3.9, 2, false); }, 3.0, 2.5},
		{{}, "ebrasement", "1.5", [&] (const Pieces &p) { return window (p[kSouth], -3.0, 0, true) - window (p[kSouth], -3.0, 0, false); }, 0.85, 0.75},
		{{}, "fenetreFacade", "non", [&] (const Pieces &p) { return BoxWhere (p[kWest], [] (const rc::V3 &v) { return v[2] > 3.5 && v[2] < 5.5; }).hi[2] > 0 ? 1.0 : 0.0; }, 1, 0},
		{{}, "portail", "1.6", [&] (const Pieces &p) { return BoxWhere (p[kWest], [] (const rc::V3 &v) { return Near (v[0], -7.0) && v[2] < 3.5 && std::fabs (v[1]) < 2; }).hi[2]; }, 3.0, 3.2},
		{{}, "ressauts", "1", [&] (const Pieces &p) { return BoxWhere (p[kWest], [] (const rc::V3 &v) { return v[2] < 3.5 && std::fabs (v[1]) < 2; }).hi[1]; }, 1.19, 0.97},
		{{}, "saillie", "0.5", [&] (const Pieces &p) { return lo (p[kFirstButtress], 1); }, -4.2, -4.4},
		{{}, "saillie", "0", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, "roman.boite")); }, 10, 0},
		{{}, "clocher", "aucun", [&] (const Pieces &p) { return hi (p[kWest], 2); }, 7.76 + 0.35 + 2.16 + 0.25 + 0.65, 7.56},
		{{}, "baies", "1", [&] (const Pieces &p) { return BoxWhere (p[kWest], [] (const rc::V3 &v) { return v[2] > 8; }).hi[1]; }, 1.625, 1.0},
		{{}, "baie", "1", [&] (const Pieces &p) { return BoxWhere (p[kWest], [] (const rc::V3 &v) { return v[2] > 8; }).hi[1]; }, 1.625, 1.825},
		{{}, "largeurClocher", "4", [&] (const Pieces &p) { return BoxWhere (p[kWest], [] (const rc::V3 &v) { return v[2] > 8; }).hi[1]; }, 1.625, 2.0},
		{{{"clocher", "tour"}}, "largeurClocher", "5", [&] (const Pieces &p) { return lo (p[18], 0); }, -12.15, -12.9},
		{{{"clocher", "tour"}}, "baies", "1", [&] (const Pieces &p) { return BoxWhere (p[18], [] (const rc::V3 &v) { return v[2] > 8 && v[2] < 10.3; }).hi[1]; }, 1.025, 0.4},
		{{}, "materiaux", "non", [&] (const Pieces &p) { return static_cast<double> (p[kEast].f.size ()); }, 226, 124},
		{{}, "segments", "160", [&] (const Pieces &p) { return static_cast<double> (p[kCrown].f.size () > 5000 ? 1 : 0); }, 0, 1},
	};
	std::map<std::string, int> seen;
	for (const Effect &e : effects)
	{
		sg::GrammarParameters changed = e.base;
		changed[e.name] = e.value;
		EXPECT_NEAR (e.measure (Derive (e.base)), e.before, 1e-5) << e.name << " avant";
		EXPECT_NEAR (e.measure (Derive (changed)), e.after, 1e-5) << e.name << " = " << e.value;
		++seen[e.name];
	}
	for (const auto &[name, value] : sg::Instantiate (sg::RomanesqueChurchGrammar (), {}).parameters)
		EXPECT_EQ (seen.count (name), 1u) << "parametre sans effet mesure : " << name;
}

TEST (TEST_cgarchi_romanesque_church, impossible_settings_are_refused_by_name)
{
	struct Case
	{
		sg::GrammarParameters params;
		const char *subject, *motif;
	};
	const std::vector<Case> cases = {
		{{{"fenetre", "1.4"}, {"travees", "7"}, {"appui", "2"}}, "fenetre", "trop large pour la travee (ebrasement compris)"},
		{{{"saillie", "0.0099"}}, "saillie", "saillie des contreforts trop faible"},
		{{{"fenetre", "1.3"}, {"travees", "7"}, {"ebrasement", "1"}}, "fenetre", "entre deux contreforts"},
		{{{"appui", "0.5"}, {"ebrasement", "2.5"}, {"fenetre", "0.8"}}, "appui", "trop bas"},
		{{{"appui", "4.6"}}, "fenetre", "trop haute pour le mur"},
		{{{"abside", "5.5"}}, "abside", "plus large que la nef"},
		{{{"hauteurAbside", "4.8"}}, "hauteurAbside", "plus haute que le pignon"},
		{{{"abside", "2"}, {"fenetre", "0.4"}}, "fenetre", "trop larges pour l'abside"},
		{{{"hauteurAbside", "1.8"}}, "fenetre", "trop haute pour l'abside"},
		{{{"epaisseur", "0.5"}}, "ressauts", "plus profonds que le mur"},
		{{{"portail", "3"}, {"largeur", "3"}, {"abside", "2"}, {"fenetresAbside", "0"}}, "portail", "plus large que la nef"},
		{{{"largeur", "3"}, {"epaisseur", "0.8"}, {"portail", "2.8"}, {"ressauts", "3"}, {"abside", "2"}, {"fenetresAbside", "0"}}, "portail", "trop large pour la facade"},
		{{{"portail", "3.2"}}, "portail", "trop haut pour la facade"},
		{{{"largeur", "3"}, {"abside", "2"}, {"fenetresAbside", "0"}, {"fenetre", "1.2"}, {"ebrasement", "2.5"}, {"elancement", "1"}}, "fenetre", "plus large que la nef"},
		{{{"portail", "2.6"}}, "fenetreFacade", "trop haute pour le pignon"},
		{{{"largeurClocher", "2.5"}}, "baie", "trop larges pour le clocher-mur"},
		{{{"baies", "3"}, {"baie", "2"}}, "largeurClocher", "clocher-mur plus large que la facade"},
		{{{"clocher", "tour"}, {"largeurClocher", "4"}}, "baie", "trop larges pour la tour"},
		{{{"clocher", "tour"}, {"largeurClocher", "8"}}, "largeurClocher", "tour plus large que la facade"},
		{{{"clocher", "tour"}, {"largeurClocher", "2.9"}, {"baies", "1"}, {"baie", "0.3"}}, "portail", "trop large pour la tour"},
		{{{"clocher", "tour"}, {"largeurClocher", "3.2"}, {"baies", "1"}}, "largeurClocher", "trop etroite"},
	};
	std::size_t requires_ = 0;
	const std::string text (sg::RomanesqueChurchGrammarText ());
	for (std::size_t at = text.find ("\nrequire "); at != std::string::npos; at = text.find ("\nrequire ", at + 1))
		++requires_;
	EXPECT_EQ (cases.size (), requires_) << "un cas par contrainte de la grammaire";
	for (const Case &c : cases)
	{
		const Refusal r = RefusalOf (c.params);
		EXPECT_EQ (r.category, "contrainte") << c.motif;
		EXPECT_EQ (r.subject, c.subject) << c.motif << " : " << r.message;
		EXPECT_NE (r.message.find (c.motif), std::string::npos) << c.motif << " / " << r.message;
	}
}

// Cotes au dixieme : une egalite exacte sur le papier est admise quel que soit
// l'arrondi, et la dalle n'a pas de ressaut nul.
TEST (TEST_cgarchi_romanesque_church, a_tower_as_wide_as_the_front_is_accepted_and_closed)
{
	const auto tenths = [] (int n) { return std::to_string (n / 10) + "." + std::to_string (n % 10); };
	std::size_t couples = 0;
	for (int width = 30; width <= 120; ++width)
		for (int thickness = 5; thickness <= 20 && width + 2 * thickness <= 120; ++thickness)
		{
			const sg::GrammarParameters params = {
			    {"clocher", "tour"}, {"largeur", tenths (width)}, {"epaisseur", tenths (thickness)},
			    {"largeurClocher", tenths (width + 2 * thickness)}, {"abside", "2"}, {"fenetresAbside", "0"}, {"ressauts", "0"},
			    {"baies", "1"}, {"portail", "1"}, {"segments", "32"}};
			SCOPED_TRACE (tenths (width) + " / " + tenths (thickness));
			++couples;
			std::vector<rc::Piece> pieces;
			try
			{
				pieces = Derive (params);
			}
			catch (const sg::GrammarError &e)
			{
				ADD_FAILURE () << e.what ();
				continue;
			}
			for (const rc::Piece &p : pieces)
				EXPECT_EQ (rc::Defect (p), "") << p.terminal;
			EXPECT_NEAR (BoxOf (pieces[18].v).hi[1], BoxOf (pieces[kNorth].v).hi[1], 1e-6);
		}
	EXPECT_GT (couples, 1000u);

	// De part et d'autre de la tolerance d'affleurement, 1 mm sur la demi-largeur.
	for (const char *flush : {"7.7981", "7.7999", "7.8001", "7.8019"})
	{
		const std::vector<rc::Piece> pieces = Derive ({{"clocher", "tour"}, {"largeurClocher", flush}});
		for (const rc::Piece &p : pieces)
			EXPECT_EQ (rc::Defect (p), "") << flush << " " << p.terminal;
		EXPECT_NEAR (BoxOf (pieces[18].v).hi[1], 3.9, 1e-6) << flush;
	}
	EXPECT_NEAR (BoxOf (Derive ({{"clocher", "tour"}, {"largeurClocher", "7.79"}})[18].v).hi[1], 3.895, 1e-5);
	EXPECT_EQ (RefusalOf ({{"clocher", "tour"}, {"largeurClocher", "7.803"}}).subject, "largeurClocher");
}

// Une combinaison a la limite exacte d'une contrainte est admise : abside et
// clocher-mur, cotes au dixieme.
TEST (TEST_cgarchi_romanesque_church, limits_met_exactly_are_accepted)
{
	const auto tenths = [] (int n) { return std::to_string (n / 10) + "." + std::to_string (n % 10); };
	for (int width = 40; width <= 100; ++width)
		for (int thickness = 5; thickness <= 12; ++thickness)
		{
			const Refusal apse = RefusalOf ({{"clocher", "aucun"}, {"largeur", tenths (width)}, {"epaisseur", tenths (thickness)},
			                                 {"abside", tenths (width - 6)}, {"hauteur", "12"}, {"fenetresAbside", "0"}, {"ressauts", "0"},
			                                 {"segments", "32"}});
			EXPECT_EQ (apse.message, "") << width << " " << thickness;
			const Refusal gable = RefusalOf ({{"largeur", tenths (width)}, {"epaisseur", tenths (thickness)}, {"abside", "2"},
			                                  {"largeurClocher", tenths (width + 2 * thickness - 4)}, {"fenetresAbside", "0"}, {"ressauts", "0"},
			                                  {"segments", "32"}});
			EXPECT_EQ (gable.message, "") << width << " " << thickness;
		}
}

// Reglages a peine au-dela d'une valeur qui supprime un element.
TEST (TEST_cgarchi_romanesque_church, nearly_null_values_give_a_closed_mesh)
{
	for (const sg::GrammarParameters &params :
	     std::vector<sg::GrammarParameters> {{{"saillie", "0.01"}}, {{"ebrasement", "1.0000001"}}, {{"ebrasement", "1.00001"}}, {{"saillie", "0.3000001"}}})
	{
		const std::vector<rc::Piece> pieces = Derive (params);
		for (const rc::Piece &p : pieces)
			EXPECT_EQ (rc::Defect (p), "") << params.begin ()->first << " " << p.terminal;
		EXPECT_LT (rc::CoplanarOverlap (pieces), 1e-3) << params.begin ()->first;
	}
	EXPECT_EQ (RefusalOf ({{"saillie", "0.0000001"}}).subject, "saillie");
	EXPECT_EQ (RefusalOf ({{"clocher", "tour"}, {"largeurClocher", "0.0000001"}}).subject, "baie");
}

// Bornes de chaque reglage, puis tirages : un maillage ferme, ou une contrainte
// de la grammaire. Un refus d'un terminal (primitive) serait une contrainte
// manquante.
TEST (TEST_cgarchi_romanesque_church, the_whole_domain_gives_a_closed_mesh_or_a_named_constraint)
{
	std::size_t meshes = 0, refusals = 0;
	const auto judge = [&] (const Church::Settings &s, const std::string &what) {
		const sg::GrammarParameters params = cgarchi::RomanesqueChurchGrammarParameters (s);
		std::string text = what;
		for (const auto &[name, value] : params)
			text += " " + name + "=" + value;
		std::vector<rc::Piece> pieces;
		try
		{
			pieces = Derive (params);
		}
		catch (const sg::GrammarError &e)
		{
			EXPECT_STREQ (sg::CategoryId (e.Category ()), "contrainte") << e.what () << "\n" << text;
			++refusals;
			return;
		}
		++meshes;
		for (const rc::Piece &p : pieces)
			EXPECT_EQ (rc::Defect (p, 1e-6), "") << p.terminal << "\n" << text;
		EXPECT_LT (rc::CoplanarOverlap (pieces), 1e-2) << text;
	};

	for (int belfry = 0; belfry < 3; ++belfry)
	{
		Church::Settings base;
		base.belfry = belfry;
		for (const Church::FloatRange &r : Church::FloatRanges ())
			for (const float value : {r.min, r.max})
			{
				Church::Settings s = base;
				s.*r.field = value;
				judge (s, r.name);
			}
		for (const Church::IntRange &r : Church::IntRanges ())
			for (const int value : {r.min, r.max})
			{
				Church::Settings s = base;
				s.*r.field = value;
				judge (s, r.name);
			}
	}

	// mt19937 est le meme partout ; les distributions de la bibliotheque standard
	// ne le sont pas.
	std::mt19937 random (20261227u);
	const auto unit = [&] { return static_cast<float> (random () % 100001u) / 100000.f; };
	for (int i = 0; i < 1500; ++i)
	{
		const bool wide = i % 3 == 0;
		Church::Settings s;
		for (const Church::FloatRange &r : Church::FloatRanges ())
		{
			const float u = unit (), d = s.*r.field;
			s.*r.field = std::clamp (wide ? r.min + u * (r.max - r.min) : d * (0.6f + 0.8f * u), r.min, r.max);
		}
		for (const Church::IntRange &r : Church::IntRanges ())
			s.*r.field = r.min + static_cast<int> (random () % static_cast<unsigned> (r.max - r.min + 1));
		s.segments = 32 + static_cast<int> (random () % 4u) * 23;
		s.belfry = static_cast<int> (random () % 3u);
		s.facadeWindow = static_cast<int> (random () % 2u);
		if (random () % 2u == 0)
			s.belfryWidth = 2.5f + 6.f * unit ();
		judge (s, "tirage " + std::to_string (i));
	}
	RecordProperty ("meshes", static_cast<int> (meshes));
	RecordProperty ("refusals", static_cast<int> (refusals));
	std::printf ("balayage : %zu maillages, %zu refus\n", meshes, refusals);
	EXPECT_GT (meshes, 150u);
	EXPECT_GT (refusals, 150u);
}

TEST (TEST_cgarchi_romanesque_church, a_terminal_names_its_refusals)
{
	const auto refusal = [] (const std::string &body) -> std::string {
		const std::string text = "grammar essai/v2\nuses roman\naxiom A\nA --> " + body + "\n";
		try
		{
			sg::MeshSink sink;
			sg::Derive (sg::Instantiate (sg::LoadRomanGrammar (text, "essai"), {}), sink);
		}
		catch (const sg::GrammarError &e)
		{
			return std::string (sg::CategoryId (e.Category ())) + " " + e.what ();
		}
		return "";
	};
	const std::string box = "roman.boite(\"tuile\") {\n x0 = 0 m\n x1 = 1 m\n y0 = 0 m\n y1 = 1 m\n z0 = 0 m\n z1 = 1 m\n}";
	const std::string wall = "{\n contour = polygone u [0, 4, 4, 0] h [0, 0, 5, 5] m\n position = 0 m\n epaisseur = 1 m\n segments = 32 1\n";
	EXPECT_EQ (refusal (box), "");
	EXPECT_NE (refusal (box + " @ (1, 0, 0)").find ("placement non admis"), std::string::npos);
	EXPECT_NE (refusal ("roman.boite(\"marbre\") " + box.substr (box.find ('{'))).find ("matiere \"marbre\" inconnue"), std::string::npos);
	EXPECT_EQ (refusal ("roman.mur(\"sud\", \"enduit\") " + wall + "}"), "");
	EXPECT_NE (refusal ("roman.mur(\"sud\", \"platre\") " + wall + "}").find ("matiere \"platre\" inconnue"), std::string::npos);
	EXPECT_NE (refusal ("roman.mur(\"sud\", \"enduit\") " + wall + " abside = 0.1 m\n}").find ("donnee sans portail"), std::string::npos);
	const std::string line = " horsToit = polygone u [0, 2, 4] h [3, 4, 3] m\n";
	EXPECT_EQ (refusal ("roman.mur(\"sud\", \"enduit\") " + wall + line + "}"), "");
	for (const char *count : {"0", "3"})
		EXPECT_EQ (refusal ("roman.mur(\"sud\", \"enduit\") " + wall + line + " nombreHorsToit = " + count + " 1\n}"), "") << count;
	for (const char *count : {"1", "2", "4"})
		EXPECT_NE (refusal ("roman.mur(\"sud\", \"enduit\") " + wall + line + " nombreHorsToit = " + count + " 1\n}").find ("nombreHorsToit"), std::string::npos)
			<< count;
	EXPECT_NE (refusal ("roman.mur(\"sud\", \"enduit\") " + wall + " horsToit = polygone u [3, 5, 4] h [5, 6, 4] m\n}").find ("sort du contour"),
	           std::string::npos);
	EXPECT_NE (refusal ("roman.mur(\"haut\", \"enduit\") " + wall + "}").find ("face \"haut\" inconnue"), std::string::npos);
	EXPECT_NE (refusal ("roman.mur(\"sud\", \"enduit\") " + wall + " largeurPortail = 1 m\n}").find ("groupe de baies incomplet"), std::string::npos);
	EXPECT_NE (refusal ("roman.mur(\"sud\", \"enduit\") " + wall + " cloches = polygone u [0] h [2] m\n largeurCloche = 1 m\n hauteurCloche = 2 m\n}")
	               .find ("primitive"), std::string::npos);
}

TEST (TEST_cgarchi_romanesque_church, the_catalogue_entry_mirrors_the_grammar)
{
	const std::vector<ParametricShapeEntry> &shapes = cgarchi::RomanesqueParametricShapes ();
	ASSERT_EQ (shapes.size (), 1u);
	EXPECT_STREQ (shapes[0].id, "shape.romanesque.church");
	EXPECT_STREQ (shapes[0].name, "Romanesque Church");
	EXPECT_STREQ (shapes[0].category, "romanesque");
	std::unique_ptr<IParameterized> made = shapes[0].make ();
	auto *church = dynamic_cast<Church *> (made.get ());
	ASSERT_NE (church, nullptr);
	EXPECT_EQ (church->GetName (), "Romanesque Church");
	EXPECT_EQ (church->LastError (), "");
	EXPECT_EQ (church->PieceCount (), 19u);
	EXPECT_EQ (church->GetMesh ()->GetNFaces (), 7222u);

	// Defauts de la forme : ceux de la grammaire, tous ecrits.
	const sg::Instance byDefault = sg::Instantiate (sg::RomanesqueChurchGrammar (), {});
	EXPECT_EQ (cgarchi::RomanesqueChurchGrammarParameters (Church::Settings ()), byDefault.parameters);
	EXPECT_EQ (church->GetParameters ().size (), byDefault.parameters.size ());
	sg::MeshSink sink;
	sg::Derive (byDefault, sink);
	EXPECT_EQ (church->GetMesh ()->GetVertices (), sink.Vertices ());

	// Bornes de la forme : admises par la grammaire, refusees juste au-dela.
	const auto domain = [] (const char *name, const std::string &value) {
		try
		{
			sg::Instantiate (sg::RomanesqueChurchGrammar (), {{name, value}});
		}
		catch (const sg::GrammarError &e)
		{
			return std::string (sg::CategoryId (e.Category ())) != "parametre-domaine";
		}
		return true;
	};
	for (const Church::FloatRange &r : Church::FloatRanges ())
	{
		EXPECT_TRUE (domain (r.grammar, std::to_string (r.min))) << r.name;
		EXPECT_TRUE (domain (r.grammar, std::to_string (r.max))) << r.name;
		EXPECT_FALSE (domain (r.grammar, std::to_string (r.min - 0.01f))) << r.name;
		EXPECT_FALSE (domain (r.grammar, std::to_string (r.max + 0.01f))) << r.name;
	}
	for (const Church::IntRange &r : Church::IntRanges ())
	{
		EXPECT_TRUE (domain (r.grammar, std::to_string (r.min)) && domain (r.grammar, std::to_string (r.max))) << r.name;
		EXPECT_FALSE (domain (r.grammar, std::to_string (r.min - 1)) || domain (r.grammar, std::to_string (r.max + 1))) << r.name;
	}
}

// Chaque parametre expose atteint la derivation ; un refus vide le maillage et se
// nomme ; un reglage repare rend le maillage.
TEST (TEST_cgarchi_romanesque_church, the_shape_applies_its_parameters_and_reports_refusals)
{
	Church church;
	const std::vector<float> reference = church.GetMesh ()->GetVertices ();
	const std::size_t count = church.GetParameters ().size ();
	for (std::size_t i = 0; i < count; ++i)
	{
		Church changed;
		std::vector<Parameter> parameters = changed.GetParameters ();
		Parameter &p = parameters[i];
		if (p.GetType () == Parameter::FLOAT)
			p.SetFloat (p.GetName () == "Belfry width" ? 4.f : p.GetFloat () * 0.95f);
		else
			p.SetInt (p.GetInt () == 1 ? 2 : p.GetInt () == 0 ? 1 : p.GetInt () == 96 ? 64 : p.GetInt () - 1);
		changed.Regenerate ();
		EXPECT_EQ (changed.LastError (), "") << p.GetName ();
		EXPECT_NE (changed.GetMesh ()->GetVertices (), reference) << p.GetName ();
	}

	Church::Settings s;
	s.apseDiameter = 5.9f;
	church.SetSettings (s);
	church.Regenerate ();
	EXPECT_EQ (church.GetMesh ()->GetNFaces (), 0u);
	EXPECT_EQ (church.PieceCount (), 0u);
	EXPECT_EQ (church.LastError ().find ("contrainte (abside) : "), 0u) << church.LastError ();

	// Curseur de la page : 200 pas sur l'etendue du reglage, soit 5 mm. Une saillie non
	// nulle est portee au minimum de la grammaire, jamais refusee.
	s = Church::Settings ();
	for (int step = 0; step <= 200; ++step)
	{
		s.buttressProjection = static_cast<float> (step * (1.0 / 200));
		church.SetSettings (s);
		church.Regenerate ();
		EXPECT_EQ (church.LastError (), "") << step;
		EXPECT_EQ (church.PieceCount (), step == 0 ? 9u : 19u) << step;
	}

	s.apseDiameter = std::numeric_limits<float>::quiet_NaN ();
	s.segments = 1 << 20;
	s.belfry = -4;
	church.SetSettings (s);
	church.Regenerate ();
	EXPECT_EQ (church.LastError (), "");
	EXPECT_EQ (church.GetSettings ().apseDiameter, 4.5f);
	EXPECT_EQ (church.GetSettings ().segments, 512);
	EXPECT_EQ (church.GetSettings ().belfry, 0);
}
