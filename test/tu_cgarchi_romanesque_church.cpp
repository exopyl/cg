// Petite eglise romane : grammaire romanesque-church/v2, bibliotheque `roman`,
// forme au catalogue (src/cgarchi/docs/romanesque_church_implementation.md).
//
//   chaque piece fermee, orientee, sans triangle degenere ; aucune face
//       coplanaire superposee ; symetrie nord-sud ; murs sous le toit ;
//   cotes mesurees sur le maillage, effet mesure de chaque reglage ;
//   refus nommes ; balayage : maillage ferme, ou contrainte de la grammaire ;
//   charpente : cotes, place des bois, pieces inchangees sans elle ;
//   decor de pierre : cotes, appui sur les murs, jour des baies libre, pieces omises ;
//   portail : cotes, appuis, passage libre sous le linteau, reglages independants ;
//   vantaux, vitrages, cloches : cotes, tenue, passage et baies ; ils n'ajoutent que leurs pieces ;
//   catalogue et enveloppe.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <vector>

#include <cgarchi/parameterized_romanesque_church.h>
#include <cgarchi/romanesque_parametric_catalog.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_roman.h>

#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/parametric_catalog.h"
#include "romanesque_church_forms.h"
#include "romanesque_decor_checks.h"
#include "romanesque_fitting_checks.h"
#include "romanesque_fitting_measures.h"
#include "romanesque_mesh_checks.h"
#include "romanesque_ridge_checks.h"
#include "romanesque_timber_checks.h"

namespace sg = cgarchi::shape_grammar;
namespace rc = romanesque_checks;
using cgarchi::romanesque::Matter;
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

// Tuiles faitieres, vantaux, vitrages et cloches s'ajoutent apres les autres pieces, sans en changer aucune
// (the_ridge_tiles_only_add_their_pieces, the_doors_glazing_and_bells_only_add_their_pieces) : un modele n'en porte ici que si ses
// reglages le disent.
const sg::GrammarParameters kUnfurnished = {{"faitieres", "non"}, {"vantaux", "non"}, {"vitrages", "non"}, {"cloches", "non"}};

// Les cotes de cette suite sont celles de RoundChurch ; les details du Beauvaisis ont leur suite, tu_cgarchi_romanesque_church_beauvaisis.cpp.
sg::GrammarParameters Unfurnished (sg::GrammarParameters params)
{
	params.insert (kUnfurnished.begin (), kUnfurnished.end ());
	return rc::RoundChurch (std::move (params));
}

// Les defauts de la grammaire pour ces quatre reglages.
sg::GrammarParameters Furnished (sg::GrammarParameters params)
{
	params.insert ({{"faitieres", "oui"}, {"vantaux", "ouverts"}, {"vitrages", "oui"}, {"cloches", "oui"}});
	return params;
}

std::vector<rc::Piece> Derive (const sg::GrammarParameters &params)
{
	sg::MeshSink sink;
	sg::Derive (sg::Instantiate (sg::RomanesqueChurchGrammar (), Unfurnished (params)), sink);
	return Pieces (sink);
}

const sg::GrammarParameters kBare = {{"corniche", "non"}, {"bandeaux", "non"}, {"encadrements", "non"}, {"chaines", "non"}, {"colonnettes", "non"}, {"tympan", "non"}};

// `params` sans decor de pierre.
sg::GrammarParameters Bare (sg::GrammarParameters params)
{
	params.insert (kBare.begin (), kBare.end ());
	return params;
}

const std::vector<std::string> kBelfries = {"mur", "tour", "aucun"};

rc::Model ModelOf (const sg::GrammarParameters &params)
{
	return rc::ModelOf (sg::RomanesqueChurchGrammar (), Unfurnished (params));
}

// Marge aux baies, 0,10 m : a 4 mm pres quand elle est tenue ; quand elle est refusee, 1,5 cm
// de plus pour les facettes d'un cintre.
constexpr double kKeptReach = 0.096, kRefusedReach = 0.115;

const std::shared_ptr<const sg::GrammarTree> &Unconstrained ()
{
	static const std::shared_ptr<const sg::GrammarTree> tree = rc::WithoutTimberConstraints (std::string (sg::RomanesqueChurchGrammarText ()));
	return tree;
}

rc::Shell ShellOf (const rc::Model &m)
{
	const auto v = [&] (const char *name) { return m.values.at (name); };
	const double e = v ("epaisseur"), yInt = v ("largeur") / 2.0, p = v ("pente"), ridge = v ("hauteur") + (yInt + e) * p;
	rc::Shell s;
	s.xInt = v ("longueur") / 2.0;
	s.thickness = e;
	s.slope = p;
	s.nave = {0.0, ridge, yInt + e + 0.4, yInt, yInt + e, rc::TieTop (ridge - yInt * p, p) - 0.25};
	s.walls = {{yInt, yInt + e}};
	return s;
}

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
		Derive (Furnished (params));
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
	// Sans la charpente, puis avec : trois fermes de 9 pieces, faitage, quatre pannes, 56 chevrons.
	const std::map<std::string, std::size_t> count = {{"mur", 19}, {"tour", 23}, {"aucun", 18}};
	for (const std::string &belfry : kBelfries)
		for (const char *framing : {"non", "oui"})
		{
			SCOPED_TRACE (belfry + ", charpente " + framing);
			const std::size_t timbers = std::string (framing) == "oui" ? 3u * 9 + 5 + 56 : 0u;
			// Corniches : trois tablettes, 2 x 22 modillons sur la nef et 16 sur l'abside ; chaperon.
			// Bandeaux : 2 x 17 pieces sur la nef, l'abside, puis facade et clocher.
			// Encadrements : 19 pierres par fenetre, 45 par rang de cloches, 41 dans la tour ; chaines du clocher.
			const std::size_t decor = 3u + 44 + 16 + 34 + 1 + (belfry == "mur" ? 2u + 1 + 4 : belfry == "tour" ? 3u + 4 : 1u) +
			                          12 * 19 + (belfry == "mur" ? 2u * 45 + 28 : belfry == "tour" ? 4u * 41 + 68 : 0u) +
			                          2u * 2 * 4 + 2 + 2 + 2;   // portail : quatre colonnettes de quatre pieces, impostes, archivoltes, linteau et tympan
			// Vantaux : 18 pieces chacun ; vitrages : deux pieces a chacune des 12 fenetres ; cloches : trois pieces
			// chacune, et dans la tour six solives, dix planches et un beffroi de seize bois.
			const std::size_t fittings = 2u * 18 + 24 + (belfry == "aucun" ? 0u : 6u) + (belfry == "tour" ? 6u + 10 + 16 : 0u);
			// Tuiles faitieres de la nef, et du clocher-mur ; huit tuiles par aretier de la tour et son chapeau.
			const std::size_t ridges = belfry == "mur" ? 22u + 2 : belfry == "tour" ? 23u + 4 * 8 + 1 : 23u;
			for (const bool bare : {true, false})
			{
				sg::GrammarParameters params = {{"clocher", belfry}, {"charpente", framing}};
				params = bare ? params : Furnished (params);
				const std::vector<rc::Piece> pieces = Derive (bare ? Bare (params) : params);
				EXPECT_EQ (pieces.size (), count.at (belfry) + timbers + (bare ? 0u : decor + fittings + ridges));
				for (std::size_t i = 0; i < pieces.size (); ++i)
					EXPECT_EQ (rc::Defect (pieces[i]), "") << i << " " << pieces[i].terminal;
			}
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
			const std::vector<rc::Piece> pieces = Derive (Furnished (params));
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
		for (const rc::Piece &p : Derive (Furnished ({{"clocher", belfry}})))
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

	// Contreforts de 0,6 x 0,3 m ; 5 par cote. Dessus sous la tablette de la corniche, ou a
	// 0,2 m sous le toit.
	EXPECT_EQ (CountOf (p, "roman.boite"), 10u);
	const Box buttress = BoxOf (p[kFirstButtress].v);
	EXPECT_NEAR (buttress.hi[0] - buttress.lo[0], 0.6, 1e-5);
	EXPECT_NEAR (buttress.lo[1], -4.2, 1e-5);
	EXPECT_NEAR (buttress.hi[1], -3.9, 1e-5);
	EXPECT_NEAR (buttress.hi[2], 6.0 - 0.12 * std::sqrt (1.16) - 0.2125 * 0.4 - 0.2125, 1e-5);
	EXPECT_NEAR (BoxOf (Derive (kBare)[kFirstButtress].v).hi[2], 6.0 - 0.12 - 0.2, 1e-5);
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

// --- charpente ---

// Cotes par defaut : equarrissages, contacts, hauteurs, comptes.
TEST (TEST_cgarchi_romanesque_church, the_default_roof_framing_is_measured_on_the_mesh)
{
	const std::vector<rc::Piece> t = rc::Timbers (Derive ({}));
	ASSERT_EQ (t.size (), 88u);
	const double s = std::sqrt (1.16), tie = 6.36 - 0.52 * s;
	const auto depth = [&] (const rc::V3 &v) { return (7.56 - 0.4 * std::fabs (v[1]) - v[2]) / s; };   // sous la tuile
	const auto depths = [&] (const rc::Piece &p) {
		double lo = 1e9, hi = -1e9;
		for (const rc::V3 &v : p.v)
		{
			lo = std::min (lo, depth (v));
			hi = std::max (hi, depth (v));
		}
		return std::array<double, 2> {lo, hi};
	};
	for (std::size_t truss = 0; truss < 3; ++truss)
	{
		// Entrait, arbaletriers sud et nord, poincon, entrait retrousse, quatre chantignoles.
		const std::size_t first = 9 * truss;
		const Box beam = BoxOf (t[first].v), rafter = BoxOf (t[first + 2].v), post = BoxOf (t[first + 3].v), collar = BoxOf (t[first + 4].v);
		EXPECT_NEAR ((beam.lo[0] + beam.hi[0]) / 2.0, 3.5 * (static_cast<double> (truss) - 1.0), 1e-5);
		EXPECT_NEAR (beam.hi[0] - beam.lo[0], 0.25, 1e-5);
		EXPECT_NEAR (beam.hi[1], 3.3, 1e-5);
		EXPECT_NEAR (beam.lo[1], -3.3, 1e-5);
		EXPECT_NEAR (beam.hi[2], tie, 1e-5);
		EXPECT_NEAR (beam.hi[2], 5.79994, 1e-5);
		EXPECT_NEAR (beam.lo[2], tie - 0.25, 1e-5);
		EXPECT_NEAR (depths (t[first + 1])[0], 0.32, 1e-5);
		EXPECT_NEAR (depths (t[first + 1])[1], 0.52, 1e-5);
		EXPECT_NEAR (rafter.lo[1], 0.0, 1e-9);
		EXPECT_NEAR (rafter.hi[1], 3.27, 1e-5);
		EXPECT_NEAR (post.hi[1] - post.lo[1], 0.22, 1e-5);
		EXPECT_NEAR (post.hi[2], 7.56 - 0.12 * s - 0.2, 1e-5);
		EXPECT_NEAR ((collar.lo[2] + collar.hi[2]) / 2.0, tie + 0.6, 1e-5);   // mi-hauteur de 3 x 0,4 m
		EXPECT_NEAR (collar.hi[2] - collar.lo[2], 0.16, 1e-5);
	}
	const Box ridge = BoxOf (t[27].v);
	EXPECT_NEAR (ridge.lo[0], -7.3, 1e-5);
	EXPECT_NEAR (ridge.hi[0], 7.3, 1e-5);
	EXPECT_NEAR (ridge.lo[2], 7.56 - 0.12 * s - 0.2, 1e-5);
	EXPECT_NEAR (ridge.hi[2] - ridge.lo[2], 0.2, 1e-5);
	for (std::size_t k = 0; k < 4; ++k)
	{
		const Box purlin = BoxOf (t[28 + k].v);
		EXPECT_NEAR (std::fabs (purlin.lo[1] + purlin.hi[1]) / 2.0, k < 2 ? 1.0 : 2.0, 1e-5);   // aux tiers de 3 m
		EXPECT_NEAR (depths (t[28 + k])[0], 0.12, 1e-5);
		EXPECT_NEAR (depths (t[28 + k])[1], 0.32, 1e-5);
		EXPECT_NEAR (rc::Volume (t[28 + k]), 0.2 * 0.2 * 14.6, 1e-4);
	}
	for (std::size_t i = 32; i < t.size (); ++i)
	{
		const Box rafter = BoxOf (t[i].v);
		EXPECT_NEAR (rafter.hi[0] - rafter.lo[0], 0.12, 1e-5);
		EXPECT_NEAR ((rafter.hi[0] + rafter.lo[0]) / 2.0, -6.75 + 0.5 * static_cast<double> ((i - 32) / 2), 1e-5);
		EXPECT_NEAR (std::max (rafter.hi[1], -rafter.lo[1]), 4.22, 1e-5);   // a 8 cm de l'egout
		EXPECT_NEAR (depths (t[i])[0], -0.03, 1e-5);
		EXPECT_NEAR (depths (t[i])[1], 0.12, 1e-5);
	}
}

// Une travee : ni ferme ni chantignole. Portee et pente faibles : pas d'entrait retrousse.
TEST (TEST_cgarchi_romanesque_church, the_roof_framing_follows_the_bays_and_the_headroom)
{
	EXPECT_EQ (rc::Timbers (Derive ({{"travees", "1"}})).size (), 5u + 56);
	EXPECT_EQ (rc::Timbers (Derive ({{"travees", "6"}})).size (), 5u * 9 + 5 + 56);
	EXPECT_EQ (rc::Timbers (Derive ({{"pente", "0.2"}})).size (), 3u * 9 + 5 + 56);    // 0,60 m sous les arbaletriers
}

// Aucun bois au-dessus du toit, dehors, ni dans une baie.
TEST (TEST_cgarchi_romanesque_church, the_timbers_stay_under_the_roof_and_out_of_the_bays)
{
	std::vector<sg::GrammarParameters> cases;
	for (const std::string &belfry : kBelfries)
		for (sg::GrammarParameters params : std::vector<sg::GrammarParameters> {
		         {}, {{"pente", "1.2"}}, {{"pente", "0.2"}}, {{"epaisseur", "0.5"}, {"ressauts", "1"}}, {{"travees", "1"}}, {{"travees", "10"}, {"appui", "4.2"}},
		         {{"longueur", "30"}, {"largeur", "10"}, {"saillie", "0"}}})
		{
			params["clocher"] = belfry;
			cases.push_back (params);
		}
	// Fenetre au ras des bois, a la limite de la contrainte : 5,55 m moins 0,1.
	cases.push_back ({{"travees", "10"}, {"fenetre", "0.6"}, {"appui", "3.79"}});
	cases.push_back ({{"travees", "10"}, {"fenetre", "0.6"}, {"appui", "3.9"}});   // cintre au-dessus du dessous des entraits, entre deux fermes
	cases.push_back ({{"portail", "2.36"}});   // fenetre de facade a 0,1 m du faitage
	cases.push_back ({{"portail", "3"}, {"fenetreFacade", "non"}});
	cases.push_back ({{"clocher", "tour"}, {"portail", "3"}, {"largeurClocher", "7.8"}, {"fenetreFacade", "non"}});
	for (const sg::GrammarParameters &params : cases)
	{
		std::string text;
		for (const auto &[name, value] : params)
			text += name + "=" + value + " ";
		const rc::Model m = ModelOf (params);
		const rc::TimberFaults faults = rc::FaultsOf (m, ShellOf (m));
		EXPECT_GT (faults.tested, 5000u) << text;
		EXPECT_EQ (faults.above, 0u) << text;
		EXPECT_EQ (faults.outside, 0u) << text;
		EXPECT_EQ (faults.bared, 0u) << text;
		EXPECT_EQ (faults.low, 0u) << text;
		EXPECT_EQ (rc::NearBays (m, ShellOf (m), kKeptReach, 0.1), 0u) << text;
		EXPECT_EQ (rc::Unsupported (m), std::vector<std::size_t> ()) << text;
	}

	// Le controle voit des bois releves de 5 cm, abaisses, allonges, et decales jusqu'aux fenetres.
	const rc::Model m = ModelOf ({});
	const rc::Shell shell = ShellOf (m);
	EXPECT_GT (rc::FaultsOf (rc::WithTimbers (m, [] (rc::V3 p) { p[2] += 0.05; return p; }), shell).above, 100u);
	EXPECT_GT (rc::FaultsOf (rc::WithTimbers (m, [] (rc::V3 p) { p[2] -= 0.05; return p; }), shell).low, 100u);
	EXPECT_GT (rc::FaultsOf (rc::WithTimbers (m, [] (rc::V3 p) { p[1] *= 1.3; return p; }), shell).outside, 100u);
	EXPECT_GT (rc::FaultsOf (rc::WithTimbers (m, [] (rc::V3 p) { p[0] += 1.75; p[2] -= 1.6; return p; }), shell).bared, 10u);
	EXPECT_GT (rc::NearBays (rc::WithTimbers (m, [] (rc::V3 p) { p[0] += 1.75; p[2] -= 1.12; return p; }), shell, kKeptReach, 0.1), 0u);   // entraits a 6 cm des fenetres
}

// Tirages dans tout le domaine, puis serres autour des limites (portail sous le faitage, fenetre
// de facade, fenetre de la nef contre une ferme) : un refus de la charpente a un bois a moins
// de 0,10 m d'une baie, et un modele admis n'en a pas.
TEST (TEST_cgarchi_romanesque_church, a_timber_refusal_means_a_timber_near_a_bay)
{
	std::mt19937 random (20261229u);
	const auto draw = [&] (double low, double high) { return low + (high - low) * static_cast<double> (random () % 100001u) / 100000.0; };
	std::map<std::string, std::size_t> kept, refused;
	for (int i = 0; i < 2400; ++i)
	{
		const int aim = i % 4;   // 0 : nulle part ; 1 : portail ; 2 : fenetre de facade ; 3 : fenetre de la nef
		const double e = draw (0.5, 1.6), p = draw (0.2, aim == 3 || aim == 1 ? 0.3 : 1.2), width = draw (3, 12), portal = aim == 1 ? draw (1.5, 2) : draw (0.8, 4), splay = draw (1, 2.5);
		const double ratio = draw (1, 1.5), window = aim == 3 ? draw (0.8, 1.6) : draw (0.3, aim == 1 ? 0.6 : 2), sill = draw (0.8, aim == 1 ? 1.2 : 5);
		const int orders = aim == 1 ? 0 : static_cast<int> (random () % 4u), bays = 2 + static_cast<int> (random () % 8u);
		const double grow = window / 2.0 * (splay - 1.0), under = 0.12 * std::sqrt (1.0 + p * p) + 0.3 - (width / 2.0 + e) * p;
		double height = draw (3, 7), length = draw (6, 20);
		if (aim == 1)
			height = 2.0 * portal + under + draw (-0.1, 0.1);
		if (aim == 2)
			height = 2.0 * portal + orders * 0.22 + 0.4 + 2.0 * grow + ratio * window + under + draw (-0.1, 0.1);
		if (aim == 3)
		{
			length = bays * (window + 2.0 * grow + 0.2 + draw (0.0, 0.1));
			height = sill + ratio * window + grow + 0.2 + draw (0.0, 0.1);
		}
		const sg::GrammarParameters params = {{"abside", "2"}, {"hauteurAbside", "1.5"}, {"fenetresAbside", "0"}, {"saillie", "0"}, {"segments", "64"},
		                                      {"largeur", std::to_string (width)}, {"hauteur", std::to_string (height)}, {"epaisseur", std::to_string (e)},
		                                      {"pente", std::to_string (p)}, {"portail", std::to_string (portal)}, {"ressauts", std::to_string (orders)},
		                                      {"fenetre", std::to_string (window)}, {"elancement", std::to_string (ratio)}, {"ebrasement", std::to_string (splay)},
		                                      {"appui", std::to_string (sill)}, {"longueur", std::to_string (length)}, {"travees", std::to_string (bays)},
		                                      {"fenetreFacade", aim == 2 || (aim == 0 && random () % 2u == 0) ? "oui" : "non"}, {"clocher", aim == 0 && random () % 2u == 0 ? "tour" : "aucun"}};
		std::string text;
		for (const auto &[name, value] : params)
			text += name + "=" + value + " ";
		const Refusal r = RefusalOf (params);
		const bool timber = r.message.find ("d'une ferme") != std::string::npos || r.message.find ("le faitage ou les pannes") != std::string::npos;
		if (!r.message.empty () && !timber)
			continue;
		const rc::Model m = rc::ModelOf (Unconstrained (), Unfurnished (params));
		if (timber)
		{
			++refused[r.subject];
			EXPECT_GT (rc::NearBays (m, ShellOf (m), kRefusedReach, 0.02, 1), 0u) << r.message << "\n" << text;
			continue;
		}
		++kept[std::to_string (aim)];
		EXPECT_EQ (rc::NearBays (m, ShellOf (m), kKeptReach, 0.05), 0u) << text;
	}
	for (const auto &[name, count] : kept)
		std::printf ("admis, tirages %s : %zu\n", name.c_str (), count);
	for (const char *subject : {"fenetre", "fenetreFacade", "portail"})
	{
		std::printf ("refus de la charpente, %s : %zu\n", subject, refused[subject]);
		EXPECT_GT (refused[subject], 5u) << subject;
	}
	EXPECT_EQ (kept.size (), 4u);
}

// Sans charpente : les memes pieces, dans le meme ordre, sans bois ; la corniche, posee sous
// la tuile et non sous les chevrons, monte avec les contreforts qui la portent.
TEST (TEST_cgarchi_romanesque_church, the_masonry_does_not_depend_on_the_roof_framing)
{
	for (const std::string &belfry : kBelfries)
	{
		const std::vector<rc::Piece> with = Derive (Bare ({{"clocher", belfry}})), without = Derive (Bare ({{"clocher", belfry}, {"charpente", "non"}}));
		ASSERT_EQ (with.size (), without.size () + 88);
		EXPECT_TRUE (rc::Timbers (without).empty ());
		for (std::size_t i = 0; i < without.size (); ++i)
		{
			EXPECT_EQ (with[i].v, without[i].v) << belfry << " " << i;
			EXPECT_EQ (with[i].f, without[i].f) << belfry << " " << i;
		}
	}
	const auto top = [] (const char *framing) {
		const std::vector<rc::Piece> p = Derive ({{"charpente", framing}});
		const auto slab = std::find_if (p.begin (), p.end (), [] (const rc::Piece &q) { return q.terminal == rc::kMoulding; });
		EXPECT_NEAR (BoxOf (slab->v).lo[2], BoxOf (p[kFirstButtress].v).hi[2], 1e-6);
		return BoxOf (slab->v).hi[2];
	};
	EXPECT_NEAR (top ("non"), 6.0, 1e-5);
	EXPECT_NEAR (top ("oui"), 6.0 - 0.12 * std::sqrt (1.16), 1e-5);
}

// --- decor de pierre ---

// Cotes par defaut : corniches, modillons, chaperon, bandeaux.
TEST (TEST_cgarchi_romanesque_church, the_default_decor_is_measured_on_the_mesh)
{
	const auto of = [] (const std::vector<rc::Piece> &pieces, const std::string &terminal) {
		std::vector<Box> boxes;
		for (const rc::Piece &p : pieces)
			if (p.terminal == terminal)
				boxes.push_back (BoxOf (p.v));
		return boxes;
	};
	const double secant = std::sqrt (1.16), under = 6.0 - 0.12 * secant - 0.2125 * 0.4 - 0.2125;
	const std::vector<rc::Piece> crowned = Derive ({{"bandeaux", "non"}}), banded = Derive ({{"corniche", "non"}});

	// Gouttereau sud : tablette d'un pignon a l'autre, puis ses 22 modillons.
	const std::vector<Box> cornice = of (crowned, rc::kMoulding);
	ASSERT_EQ (cornice.size (), 2u * 23);
	EXPECT_NEAR (cornice[0].lo[0], -7.9, 1e-5);
	EXPECT_NEAR (cornice[0].hi[0], 7.9, 1e-5);
	EXPECT_NEAR (cornice[0].hi[1], -3.9, 1e-6);
	EXPECT_NEAR (cornice[0].lo[1], -3.9 - 0.2125, 1e-5);
	EXPECT_NEAR (cornice[0].lo[2], under, 1e-5);
	EXPECT_NEAR (cornice[0].hi[2], 6.0 - 0.12 * secant, 1e-5);
	for (std::size_t i = 1; i < 23; ++i)
	{
		EXPECT_NEAR (cornice[i].hi[0] - cornice[i].lo[0], 0.15, 1e-5);
		EXPECT_NEAR (cornice[i].hi[1], -3.9, 1e-6);
		EXPECT_NEAR (cornice[i].lo[1], -4.07, 1e-5);
		EXPECT_NEAR (cornice[i].hi[2], under, 1e-6);
		EXPECT_NEAR (cornice[i].lo[2], under - 0.25, 1e-5);
		// Entre deux contreforts : pas egal, 0,60 m a 10 % pres, un demi-pas aux bords.
		for (int k = -2; k <= 2; ++k)
		{
			const double axis = k == -2 ? -7.6 : k == 2 ? 7.6 : 3.5 * k;
			EXPECT_GT (std::fabs ((cornice[i].lo[0] + cornice[i].hi[0]) / 2.0 - axis), 0.3 + 0.27) << i;
		}
		const double step = (cornice[i].lo[0] - cornice[i - 1].lo[0]);
		if (i > 1 && step < 0.9)
			EXPECT_NEAR (step, 0.6, 0.06) << i;
	}

	// Abside : 16 modillons sur le demi-tour, au contact du parement de 3,15 m de rayon.
	const std::vector<Box> corbels = of (crowned, rc::kCorbel), rings = of (crowned, rc::kRing);
	ASSERT_EQ (corbels.size (), 16u);
	ASSERT_EQ (rings.size (), 1u);
	const double eaves = 3.6 + 2.25 * secant + 0.3 - 3.15 * 0.4 - 0.2;
	EXPECT_NEAR (rings[0].hi[0], 7.895 + 3.15 + 0.22, 1e-5);
	EXPECT_NEAR (rings[0].hi[2], eaves, 1e-5);
	EXPECT_NEAR (rings[0].lo[2], eaves - 0.22 * 0.4 - 0.2, 1e-5);
	for (const Box &b : corbels)
	{
		EXPECT_NEAR (b.hi[2], rings[0].lo[2], 1e-6);
		EXPECT_NEAR (b.hi[2] - b.lo[2], 0.25, 1e-5);
	}

	// Chaperon : 0,15 m au-dessus de la tuile, 0,1 m de debord sur les deux parements et au pied.
	const std::vector<Box> prisms = of (crowned, "roman.prisme");
	ASSERT_EQ (prisms.size (), 4u);
	EXPECT_NEAR (prisms[2].lo[0], -8.0, 1e-5);
	EXPECT_NEAR (prisms[2].hi[0], -6.9, 1e-5);
	EXPECT_NEAR (prisms[2].lo[1], -4.0, 1e-5);
	EXPECT_NEAR (prisms[2].hi[1], -1.625, 1e-5);
	EXPECT_NEAR (prisms[2].lo[2], 6.0 + 0.2 + 0.15 - 0.04, 1e-5);
	EXPECT_NEAR (prisms[2].hi[2], 6.35 + (3.9 - 1.625) * 0.4 + 0.12, 1e-5);

	// Bandeaux : 0,15 x 0,09 m, dessus aux appuis des fenetres et des baies de cloches.
	std::map<long, std::size_t> levels;
	const std::vector<Box> bands = of (banded, rc::kMoulding);
	EXPECT_EQ (bands.size (), 39u);
	for (const Box &b : bands)
	{
		EXPECT_NEAR (b.hi[2] - b.lo[2], 0.15, 1e-5);
		++levels[std::lround (b.hi[2] * 1000.0)];
	}
	EXPECT_EQ (levels, (std::map<long, std::size_t> {{3000, 34}, {4015, 1}, {8110, 4}}));
	EXPECT_NEAR (bands[0].lo[1], -4.2 - 0.09, 1e-5);   // devant le contrefort
	// Onglets : la face d'un contrefort avance de la saillie du bandeau a chaque arete bordee, celle
	// d'un angle s'arrete au nu du pignon ; autour de la souche, les quatre faces avancent.
	std::map<double, double> fronts;
	for (const Box &b : bands)
	{
		if (Near (b.lo[1], -4.29) && b.hi[0] - b.lo[0] > 0.2)
			fronts[b.lo[0]] = b.hi[0];
		if (Near (b.hi[2], 8.11))
			EXPECT_NEAR (std::max (b.hi[0] - b.lo[0] - 0.9, b.hi[1] - b.lo[1] - 3.25), 0.18, 1e-5);
	}
	const std::vector<std::pair<double, double>> expected = {{-7.9, -7.21}, {-3.89, -3.11}, {-0.39, 0.39}, {3.11, 3.89}, {7.21, 7.9}};
	ASSERT_EQ (fronts.size (), expected.size ());
	std::size_t at = 0;
	for (const auto &[from, to] : fronts)
	{
		EXPECT_NEAR (from, expected[at].first, 1e-5);
		EXPECT_NEAR (to, expected[at++].second, 1e-5);
	}
	const std::vector<Box> ring = of (banded, rc::kRing);
	ASSERT_EQ (ring.size (), 1u);
	EXPECT_NEAR (ring[0].hi[2], 3.6 - 0.3 - 0.175 - 1.2 - 0.01, 1e-5);
	EXPECT_NEAR (ring[0].hi[0], 7.895 + 3.15 + 0.09, 1e-5);
}

// Chaque piece a le dos plaque a un parement plein, jamais devant une baie, et ne traverse ni
// tuile, ni bois, ni maconnerie, ni une autre piece du decor.
TEST (TEST_cgarchi_romanesque_church, the_decor_stands_on_the_walls_and_clear_of_the_bays)
{
	for (const std::string &belfry : kBelfries)
		for (sg::GrammarParameters params : std::vector<sg::GrammarParameters> {
		         {}, {{"charpente", "non"}}, {{"saillie", "0"}}, {{"saillie", "1"}, {"pente", "1.2"}, {"charpente", "non"}}, {{"saillie", "0.01"}},
		         {{"appui", "4.3"}, {"segments", "32"}}, {{"pente", "0.2"}, {"travees", "1"}}, {{"largeur", "12"}, {"hauteur", "7"}, {"abside", "10"}, {"segments", "32"}}})
		{
			params["clocher"] = belfry;
			std::string text;
			for (const auto &[name, value] : params)
				text += name + "=" + value + " ";
			const rc::DecorFaults faults = rc::DecorFaultsOf (ModelOf (params), true);
			EXPECT_GT (faults.pieces, 45u) << text;
			EXPECT_EQ (faults.Bad (), 0u) << faults.Text () << "\n" << text;
		}

	// Le controle voit un decor releve, abaisse devant les fenetres, ecarte, enfonce, double.
	const rc::Model m = ModelOf ({});
	const auto after = [&] (const std::function<rc::V3 (rc::V3)> &move) { return rc::DecorFaultsOf (rc::WithDecor (m, move), true); };
	EXPECT_GT (after ([] (rc::V3 p) { p[2] += 0.02; return p; }).inTimber, 10u);
	EXPECT_GT (after ([] (rc::V3 p) { p[2] += 0.02; return p; }).inTile, 10u);     // abside
	EXPECT_GT (after ([] (rc::V3 p) { p[2] += 0.05; return p; }).bared, 10u);      // bandeaux devant le pied des fenetres
	EXPECT_GT (after ([] (rc::V3 p) { p[2] -= 1.6; return p; }).bared, 10u);       // corniche devant les cintres
	EXPECT_GT (after ([] (rc::V3 p) { p[1] += p[1] < 0 ? -0.02 : 0.02; return p; }).loose, 50u);
	EXPECT_GT (after ([] (rc::V3 p) { p[1] -= p[1] < 0 ? -0.02 : 0.02; return p; }).buried, 50u);
	const rc::Model quoined = ModelOf ({{"colonnettes", "non"}, {"tympan", "non"}});   // la derniere piece est une chaine
	rc::Model twice = quoined;
	const std::size_t last = quoined.pieces.back ().f.size ();
	twice.pieces.push_back (quoined.pieces.back ());
	twice.facets.insert (twice.facets.end (), quoined.facets.end () - static_cast<std::ptrdiff_t> (last), quoined.facets.end ());
	EXPECT_GT (rc::DecorFaultsOf (twice, true).crossed, 10u);
}

// Une piece qui rencontrerait une baie, un toit ou une autre piece manque ; les autres restent.
TEST (TEST_cgarchi_romanesque_church, a_decor_piece_without_room_is_left_out)
{
	const auto count = [] (const sg::GrammarParameters &params, const std::string &terminal) { return CountOf (Derive (params), terminal); };
	// Cintre des fenetres a 5,40 m, entre les modillons ; puis a 5,60 m, contre la tablette a 5,57 m.
	const std::size_t near = count ({{"appui", "4.2"}, {"bandeaux", "non"}}, rc::kMoulding);
	EXPECT_LT (near, 46u);
	EXPECT_GE (near, 38u);
	EXPECT_EQ (count ({{"appui", "4.4"}, {"bandeaux", "non"}}, rc::kMoulding), 0u);
	EXPECT_EQ (count ({{"appui", "4.4"}, {"bandeaux", "non"}}, rc::kCorbel), 16u);
	// Un seul modillon par travee, au-dessus de la fenetre : deux le remplacent, tant que le cintre le permet.
	EXPECT_EQ (count ({{"travees", "10"}, {"bandeaux", "non"}}, rc::kMoulding), 2u + 24);
	EXPECT_EQ (count ({{"travees", "10"}, {"appui", "4.1"}, {"bandeaux", "non"}}, rc::kMoulding), 2u + 36);
	EXPECT_LT (count ({{"travees", "10"}, {"appui", "4.2"}, {"bandeaux", "non"}}, rc::kMoulding), 2u + 20);
	EXPECT_NEAR (BoxOf (Derive ({{"appui", "4.4"}})[kFirstButtress].v).hi[2], 5.68, 1e-5);
	// Pas de fenetre, pas de bandeau a son appui.
	EXPECT_EQ (count ({{"fenetresAbside", "0"}, {"corniche", "non"}}, rc::kRing), 0u);
	EXPECT_EQ (count ({{"fenetreFacade", "non"}, {"corniche", "non"}}, rc::kMoulding), 38u);
	// Souche etroite sous un toit peu pentu : le bandeau des cloches toucherait le chaperon.
	const sg::GrammarParameters narrow = {{"baies", "1"}, {"baie", "0.3"}, {"largeurClocher", "0.9"}, {"pente", "0.2"}};
	const auto belt = [&] (const char *cornice) {
		sg::GrammarParameters params = narrow;
		params["corniche"] = cornice;
		const std::vector<rc::Piece> p = Derive (params);
		const double sill = 6.0 + 3.9 * 0.2 + 0.2 + 0.35;
		return std::count_if (p.begin (), p.end (), [&] (const rc::Piece &q) { return q.terminal == rc::kMoulding && Near (BoxOf (q.v).hi[2], sill); });
	};
	EXPECT_EQ (belt ("oui"), 0);
	EXPECT_EQ (belt ("non"), 4);
}

// Contreforts trop bas pour etre contournes : le bandeau s'arrete contre leurs joues, ou passe
// au-dessus de leurs tetes. La corniche, qui les releve, ne decide pas de sa presence.
TEST (TEST_cgarchi_romanesque_church, a_string_course_does_not_depend_on_the_cornice)
{
	const sg::GrammarParameters low = {{"clocher", "aucun"}, {"fenetreFacade", "non"}, {"fenetresAbside", "0"}, {"saillie", "1"}, {"pente", "1.2"},
	                                   {"fenetre", "0.25"}, {"elancement", "2"}, {"ebrasement", "1"}, {"abside", "4"}, {"hauteurAbside", "3"}};
	const auto bands = [&] (const char *cornice, const char *sill) {
		sg::GrammarParameters params = low;
		params["corniche"] = cornice;
		params["appui"] = sill;
		const rc::DecorFaults faults = rc::DecorFaultsOf (ModelOf (params), true);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text () << " " << cornice << " " << sill;
		std::vector<Box> found;
		for (const rc::Piece &p : Derive (params))
			if (p.terminal == rc::kMoulding && Near (BoxOf (p.v).hi[2], std::stod (sill)))
				found.push_back (BoxOf (p.v));
		return found;
	};
	// Tetes a 4,60 m sans corniche, a 5,24 m avec elle.
	EXPECT_EQ (bands ("oui", "4.6").size (), 34u);
	EXPECT_EQ (bands ("non", "4.5").size (), 34u);
	const std::vector<Box> stopped = bands ("non", "4.6"), over = bands ("non", "4.81");
	ASSERT_EQ (stopped.size (), 8u);
	EXPECT_NEAR (stopped[0].lo[0], -7.3, 1e-5);
	EXPECT_NEAR (stopped[0].hi[0], -3.8, 1e-5);
	ASSERT_EQ (over.size (), 2u);
	EXPECT_NEAR (over[0].lo[0], -7.9, 1e-5);
	EXPECT_NEAR (over[0].hi[0], 7.9, 1e-5);
}

// Le decor s'ajoute apres les autres pieces, qui ne changent pas, hors du dessus des
// contreforts, porte sous la tablette.
TEST (TEST_cgarchi_romanesque_church, the_decor_leaves_the_other_pieces_alone)
{
	for (const std::string &belfry : kBelfries)
	{
		const std::vector<rc::Piece> bare = Derive (Bare ({{"clocher", belfry}}));
		for (const char *kept : {"corniche", "bandeaux", "encadrements", "chaines", "colonnettes", "tympan"})
		{
			const bool cornice = std::string (kept) == "corniche";
			sg::GrammarParameters params = kBare;
			params["clocher"] = belfry;
			params[kept] = "oui";
			const std::vector<rc::Piece> pieces = Derive (params);
			if (std::string (kept) == "chaines" && belfry == "aucun")
				ASSERT_EQ (pieces.size (), bare.size ());   // un contrefort a chaque angle
			else
				ASSERT_GE (pieces.size (), bare.size () + (std::string (kept) == "tympan" ? 2 : 20));
			for (std::size_t i = 0; i < bare.size (); ++i)
			{
				EXPECT_EQ (pieces[i].f, bare[i].f) << belfry << " " << kept << " " << i;
				EXPECT_EQ (pieces[i].v == bare[i].v, !(cornice && bare[i].terminal == "roman.boite")) << belfry << " " << kept << " " << i;
			}
		}
	}
}

// --- encadrements des baies et chaines d'angle ---

namespace
{

std::vector<rc::Piece> Of (const std::vector<rc::Piece> &pieces, const std::string &terminal)
{
	std::vector<rc::Piece> kept;
	std::copy_if (pieces.begin (), pieces.end (), std::back_inserter (kept), [&] (const rc::Piece &p) { return p.terminal == terminal; });
	return kept;
}

std::string TextOf (const sg::GrammarParameters &params)
{
	std::string text;
	for (const auto &[name, value] : params)
		text += name + "=" + value + " ";
	return text;
}

} // namespace

// Fenetre de 0,5 m : jambages de cinq pierres, longues et courtes en alternance, arc de neuf
// claveaux de 0,15 m ; pierres separees par 1,5 cm, a 2 cm du mur.
TEST (TEST_cgarchi_romanesque_church, the_default_surrounds_are_measured_on_the_mesh)
{
	const std::vector<rc::Piece> p = Derive ({});
	const auto near = [] (const Box &b) { return b.hi[1] < -3.5 && std::fabs ((b.lo[0] + b.hi[0]) / 2.0 + 5.25) < 1.0; };   // premiere fenetre sud
	std::vector<Box> left;
	for (const rc::Piece &q : Of (p, rc::kJambStone))
		if (const Box b = BoxOf (q.v); near (b) && b.hi[0] < -5.25)
			left.push_back (b);
	ASSERT_EQ (left.size (), 5u);
	std::sort (left.begin (), left.end (), [] (const Box &a, const Box &b) { return a.lo[2] < b.lo[2]; });
	EXPECT_NEAR (left.front ().lo[2], 3.0 + 0.0075, 1e-5);
	EXPECT_NEAR (left.back ().hi[2], 3.95 - 0.0075, 1e-5);
	for (std::size_t i = 0; i < left.size (); ++i)
	{
		EXPECT_NEAR (left[i].hi[0], -5.5, 1e-5);   // au bord du jour
		EXPECT_NEAR (left[i].hi[0] - left[i].lo[0], i % 2 == 0 ? 0.225 : 0.15, 1e-5) << i;
		EXPECT_NEAR (left[i].hi[1], -3.9, 1e-5);
		EXPECT_NEAR (left[i].lo[1], -3.92, 1e-5);
		EXPECT_EQ (i % 2 == 0, left[i].hi[2] - left[i].lo[2] < 0.2) << i;
		if (i > 0)
			EXPECT_NEAR (left[i].lo[2] - left[i - 1].hi[2], 0.015, 1e-5) << i;
	}
	std::size_t stones = 0;
	for (const rc::Piece &q : Of (p, rc::kVoussoir))
	{
		if (!near (BoxOf (q.v)))
			continue;
		++stones;
		double inner = 1e9, outer = 0.0;
		for (const rc::V3 &v : q.v)
		{
			const double r = std::hypot (v[0] + 5.25, v[2] - 3.95);
			inner = std::min (inner, r);
			outer = std::max (outer, r);
		}
		EXPECT_GT (inner, 0.25 * std::cos (3.14159265 / 48.0) - 1e-5);   // sur les facettes du cintre
		EXPECT_LT (inner, 0.25 + 1e-5);
		EXPECT_NEAR (outer, 0.40, 1e-5);
	}
	EXPECT_EQ (stones, 9u);

	// Cloches : jambages et trumeau de cinq assises, celles du trumeau d'une seule pierre ; quinze claveaux ;
	// treize dans la tour, ou le dessous de la pyramide les raccourcit.
	std::size_t shared = 0;
	for (const rc::Piece &q : Of (p, rc::kJambStone))
		if (const Box b = BoxOf (q.v); Near (b.lo[0], -7.92) && std::fabs (b.lo[1] + b.hi[1]) < 1e-5)
		{
			++shared;
			EXPECT_NEAR (b.hi[1] - b.lo[1], 0.45, 1e-5);
		}
	EXPECT_EQ (shared, 5u);

	const std::map<std::string, std::array<std::size_t, 3>> count = {{"mur", {99 + 9 + 2 * 30, 120 + 2 * 15, 28}}, {"tour", {99 + 9 + 4 * 26, 120 + 4 * 15, 68}}, {"aucun", {108, 120, 0}}};
	for (const auto &[belfry, n] : count)
	{
		const std::vector<rc::Piece> q = Derive ({{"clocher", belfry}});
		EXPECT_EQ (CountOf (q, rc::kVoussoir), n[0]) << belfry;
		EXPECT_EQ (CountOf (q, rc::kJambStone), n[1]) << belfry;
		EXPECT_EQ (CountOf (q, rc::kQuoin), n[2]) << belfry;
	}
}

// Chaines : a chaque assise, la longue queue change de face ; aucune la ou est un contrefort.
TEST (TEST_cgarchi_romanesque_church, quoins_bond_the_two_faces_of_every_free_angle)
{
	const sg::GrammarParameters plain = {{"saillie", "0"}, {"clocher", "aucun"}, {"encadrements", "non"}};
	EXPECT_EQ (CountOf (Derive ({{"clocher", "aucun"}}), rc::kQuoin), 0u);
	std::map<std::array<int, 2>, std::vector<Box>> angles;
	for (const rc::Piece &q : Of (Derive (plain), rc::kQuoin))
	{
		const Box b = BoxOf (q.v);
		angles[{b.lo[0] < 0 ? -1 : 1, b.lo[1] < 0 ? -1 : 1}].push_back (b);
	}
	ASSERT_EQ (angles.size (), 4u);
	for (auto &[at, stones] : angles)
	{
		std::sort (stones.begin (), stones.end (), [] (const Box &a, const Box &b) { return a.lo[2] < b.lo[2]; });
		EXPECT_GE (stones.size (), 11u);
		EXPECT_NEAR (stones[0].lo[2], 0.0075, 1e-5);
		std::size_t turned = 0;
		for (std::size_t i = 0; i < stones.size (); ++i)
		{
			const Box &b = stones[i];
			EXPECT_NEAR (at[0] < 0 ? -b.lo[0] : b.hi[0], 7.92, 1e-5);
			EXPECT_NEAR (at[1] < 0 ? -b.lo[1] : b.hi[1], 3.92, 1e-5);
			EXPECT_GT (b.hi[2] - b.lo[2], 0.25);
			EXPECT_LT (b.hi[2] - b.lo[2], 0.55);
			const bool alongX = b.hi[0] - b.lo[0] > 0.5;
			EXPECT_NEAR (b.hi[0] - b.lo[0], (alongX ? 0.6 : 0.348) + 0.02, 1e-5);
			EXPECT_NEAR (b.hi[1] - b.lo[1], (alongX ? 0.58 : 1.0) * (at[0] < 0 ? 0.6 : 0.4) + 0.02, 1e-5);   // a l'est, le toit de l'abside
			if (i > 0 && std::fabs (b.lo[2] - stones[i - 1].hi[2] - 0.015) < 1e-5)
			{
				++turned;
				EXPECT_NE (alongX, stones[i - 1].hi[0] - stones[i - 1].lo[0] > 0.5) << i;
			}
		}
		EXPECT_GE (turned, 9u);
	}
}

// Un rayon normal au mur traverse chaque baie, encadree ou non : fenetres de la nef, de la facade et de
// l'abside, baies de cloches.
TEST (TEST_cgarchi_romanesque_church, the_dressings_leave_every_bay_open)
{
	const std::map<std::string, std::size_t> bays = {{"mur", 8 + 1 + 3 + 2}, {"tour", 8 + 1 + 3 + 8}, {"aucun", 8 + 1 + 3}};
	for (const std::string &belfry : kBelfries)
	{
		const rc::ClearBays clear = rc::LookThroughBays (ModelOf ({{"clocher", belfry}}));
		EXPECT_EQ (clear.bays, bays.at (belfry));
		EXPECT_EQ (clear.stopped, 0u) << belfry;
		EXPECT_EQ (clear.portalStopped, 0u) << belfry;
		EXPECT_EQ (clear.portalRays + clear.tympanumRays, (61u + 13) * 25) << belfry;
		EXPECT_GE (clear.tympanumRays, 60u) << belfry;
		EXPECT_EQ (clear.tympanumLeaks, 0u) << belfry;
		EXPECT_EQ (clear.unframed, 0u) << belfry;
		EXPECT_EQ (rc::LookThroughBays (ModelOf ({{"clocher", belfry}, {"encadrements", "non"}})).unframed, bays.at (belfry));
		for (sg::GrammarParameters params : std::vector<sg::GrammarParameters> {
		         {{"segments", "32"}}, {{"segments", "160"}, {"fenetre", "0.8"}}, {{"baies", "3"}, {"baie", "0.6"}}, {{"baies", "1"}, {"baie", "1.6"}}, {{"saillie", "0"}, {"corniche", "non"}},
		         {{"abside", "2.6"}, {"fenetresAbside", "2"}, {"fenetre", "0.3"}, {"segments", "32"}},
		         {{"largeur", "12"}, {"hauteur", "9"}, {"abside", "10"}, {"hauteurAbside", "5"}, {"fenetre", "1.2"}, {"travees", "3"}, {"appui", "4"}}})
		{
			params["clocher"] = belfry;
			const rc::Model m = ModelOf (params);
			const rc::ClearBays look = rc::LookThroughBays (m);
			EXPECT_GE (look.bays, 8u) << TextOf (params);
			EXPECT_EQ (look.stopped, 0u) << TextOf (params);
			EXPECT_EQ (look.portalStopped, 0u) << TextOf (params);
			const rc::DecorFaults faults = rc::DecorFaultsOf (m, true);
			EXPECT_EQ (faults.Bad (), 0u) << faults.Text () << TextOf (params);
			EXPECT_LT (rc::CoplanarOverlap (m.pieces), 1e-3) << TextOf (params);
			for (const rc::Piece &p : m.pieces)
				EXPECT_EQ (rc::Defect (p), "") << p.terminal << " " << TextOf (params);
		}
	}
	// Les controles voient des pierres glissees de 1,5 cm vers le bas, puis le long du mur, et une chaine tiree de 3 cm.
	const rc::Model m = ModelOf ({});
	EXPECT_GT (rc::LookThroughBays (rc::WithDecor (m, [] (rc::V3 p) { p[2] -= 0.015; return p; })).stopped, 20u);
	const auto slid = [&] (double by) {
		return rc::WithDecor (m, [by] (rc::V3 p) { p[0] += std::fabs (p[1]) > 3.85 && p[2] > 3.001 && p[2] < 4.5 ? by : 0.0; return p; });
	};
	EXPECT_GT (rc::LookThroughBays (slid (0.015)).stopped, 100u);
	EXPECT_GT (rc::DecorFaultsOf (slid (0.06), true).bared, 20u);
	EXPECT_GT (rc::DecorFaultsOf (rc::WithDecor (m, [] (rc::V3 p) { p[0] += p[2] > 7.8 && p[2] < 8.0 ? -0.03 : 0.0; return p; }), true).loose, 2u);
}

// Nef ou tour etroite, grand portail : ni chaine, ni encadrement, ni bandeau devant ses ressauts.
TEST (TEST_cgarchi_romanesque_church, the_dressings_spare_the_portal)
{
	std::mt19937 random (20261229u);
	const auto between = [&random] (double a, double b) { return std::to_string (a + (b - a) * static_cast<double> (random () % 1001u) / 1000.0); };
	std::map<std::string, std::size_t> meshes;
	std::size_t refusals = 0, tight = 0;
	for (int i = 0; i < 120; ++i)
	{
		const std::string belfry = kBelfries[static_cast<std::size_t> (i) % kBelfries.size ()];
		const sg::GrammarParameters params = {{"clocher", belfry}, {"largeur", between (3.0, 4.4)}, {"abside", "2.2"}, {"hauteur", between (7.0, 10.0)}, {"portail", between (1.8, 3.0)}, {"epaisseur", between (0.68, 0.9)},
		                                      {"largeurClocher", between (3.6, 5.0)}, {"ressauts", std::to_string (random () % 4u)}, {"saillie", i % 4 == 0 ? "0.3" : "0"}, {"fenetre", "0.3"},
		                                      {"fenetresAbside", "1"}, {"fenetreFacade", i % 5 < 3 ? "non" : "oui"}, {"charpente", "non"}, {"segments", "32"}};
		rc::Model m;
		try
		{
			m = ModelOf (params);
		}
		catch (const sg::GrammarError &e)
		{
			EXPECT_EQ (std::string (sg::CategoryId (e.Category ())), "contrainte") << e.what ();
			++refusals;
			continue;
		}
		++meshes[belfry];
		const rc::ClearBays clear = rc::LookThroughBays (m);
		EXPECT_EQ (clear.portalStopped, 0u) << TextOf (params);
		EXPECT_EQ (clear.stopped, 0u) << TextOf (params);
		const rc::DecorFaults faults = rc::DecorFaultsOf (m, true);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text () << TextOf (params);
		tight += m.values.at ("largeur") / 2.0 + m.values.at ("epaisseur") - clear.portalWidth / 2.0 < 0.65 ? 1 : 0;
	}
	std::printf ("tirages : %zu, %zu et %zu maillages, %zu refus, %zu portails a moins de 0,65 m de l'angle\n", meshes["mur"], meshes["tour"], meshes["aucun"], refusals, tight);
	for (const std::string &belfry : kBelfries)
		EXPECT_GT (meshes[belfry], 4u) << belfry;
	EXPECT_GT (tight, 4u);
	const rc::Model m = ModelOf ({{"saillie", "0"}});
	EXPECT_GT (rc::LookThroughBays (rc::WithDecor (m, [] (rc::V3 p) { p[1] *= p[0] < -7.89 && p[2] < 2.0 ? 0.1 : 1.0; return p; })).portalStopped, 20u);
}

// Faute de place, une pierre raccourcit, puis l'encadrement ou la chaine manque, des deux cotes.
TEST (TEST_cgarchi_romanesque_church, a_dressing_without_room_is_left_out)
{
	const auto unframed = [] (const sg::GrammarParameters &params) { return rc::LookThroughBays (ModelOf (params)).unframed; };
	// Clef des fenetres de la nef, puis dessous des modillons a 5,32 m.
	EXPECT_EQ (unframed ({{"appui", "3.9"}}), 0u);
	EXPECT_EQ (unframed ({{"appui", "4"}}), 8u);
	EXPECT_EQ (unframed ({{"appui", "4"}, {"corniche", "non"}}), 0u);
	// Fenetre large entre deux contreforts proches ; seules celles de la nef sont a l'etroit.
	EXPECT_EQ (unframed ({{"travees", "7"}, {"fenetre", "1.1"}, {"ebrasement", "1.2"}, {"appui", "2.2"}, {"fenetresAbside", "0"}, {"elancement", "2"}}), 0u);
	EXPECT_EQ (unframed ({{"travees", "7"}, {"fenetre", "1.2"}, {"ebrasement", "1"}, {"appui", "2.2"}, {"fenetresAbside", "0"}, {"elancement", "2"}, {"fenetreFacade", "non"}}), 14u);
	// Longues queues ramenees a la place libre entre la baie et le contrefort.
	double longest = 0.0;
	for (const rc::Piece &q : Of (Derive ({{"travees", "7"}, {"fenetre", "1"}, {"ebrasement", "1.2"}, {"appui", "2.2"}, {"fenetresAbside", "0"}, {"elancement", "2"}, {"fenetreFacade", "non"}, {"clocher", "aucun"}}), rc::kJambStone))
		longest = std::max (longest, BoxOf (q.v).hi[0] - BoxOf (q.v).lo[0]);
	EXPECT_NEAR (longest, (2.0 - 0.6) / 2.0 - 0.5 - 0.05, 1e-5);
	// Fenetre de facade pres des rampants : ses claveaux restent a 0,05 m du toit, et raccourcissent.
	const auto facade = [] (const char *portal) {
		double height = 0.0, gap = 1e9;
		for (const rc::Piece &q : Of (Derive ({{"clocher", "aucun"}, {"fenetre", "1.1"}, {"ebrasement", "1"}, {"elancement", "2"}, {"pente", "0.2"}, {"charpente", "non"}, {"fenetresAbside", "0"}, {"appui", "2"}, {"travees", "3"}, {"portail", portal}}), rc::kVoussoir))
			if (const Box b = BoxOf (q.v); b.lo[0] < -7.91 && std::fabs (b.lo[1] + b.hi[1]) < 1e-5)
			{
				height = b.hi[2] - b.lo[2];
				for (const rc::V3 &v : q.v)
					gap = std::min (gap, (6.0 + (3.9 - std::fabs (v[1])) * 0.2 - v[2]) / std::sqrt (1.04));
			}
		return std::array<double, 2> {height, gap};
	};
	EXPECT_NEAR (facade ("1.5")[0], 0.33, 0.01);
	EXPECT_LT (facade ("1.7")[0], 0.28);
	EXPECT_GT (facade ("1.7")[0], 0.08);
	EXPECT_GT (facade ("1.7")[1], 0.049);
	// Fenetres larges d'une petite abside : les longues queues de deux voisines ne se touchent pas.
	const rc::Model apse = ModelOf ({{"clocher", "aucun"}, {"abside", "3.6"}, {"epaisseur", "0.5"}, {"ressauts", "1"}, {"fenetre", "1.1"}, {"ebrasement", "1"}, {"elancement", "1.2"}, {"appui", "2"}, {"travees", "3"}});
	EXPECT_EQ (rc::LookThroughBays (apse).unframed, 0u);
	const rc::DecorFaults faults = rc::DecorFaultsOf (apse, true);
	EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
	// Tour presque aussi large que la nef : pas de chaine a la facade de celle-ci.
	const auto quoins = [] (sg::GrammarParameters params, double x) {
		params["saillie"] = "0";
		params["clocher"] = "tour";
		const std::vector<rc::Piece> all = Of (Derive (params), rc::kQuoin);
		return std::count_if (all.begin (), all.end (), [x] (const rc::Piece &q) { return Near (std::fabs (BoxOf (q.v).lo[0]), x) && BoxOf (q.v).hi[2] < 5.5; });
	};
	EXPECT_GE (quoins ({}, 7.92), 22);
	EXPECT_EQ (quoins ({{"largeurClocher", "7.5"}}, 7.92), 0);
	EXPECT_EQ (quoins ({{"largeurClocher", "7.8"}}, 7.92), 0);
}

// --- portail ---

// Cotes lues sur le maillage, pour chaque nombre de ressauts et chaque clocher : colonnettes de 0,16 m
// au milieu des carres des ressauts, impostes sous la naissance, archivoltes dans les ressauts, linteau dessus.
TEST (TEST_cgarchi_romanesque_church, the_portal_is_measured_on_the_mesh)
{
	for (const std::string &belfry : kBelfries)
		for (int orders = 0; orders <= 3; ++orders)
		{
			SCOPED_TRACE (belfry + ", ressauts " + std::to_string (orders));
			const rc::Model m = ModelOf ({{"clocher", belfry}, {"ressauts", std::to_string (orders)}, {"portail", "1.4"}});
			const std::vector<rc::Piece> &p = m.pieces;
			const double front = rc::PortalOf (m).mouth.foot[0], half = 0.7, springing = 2.1, s = 0.22, outer = half + orders * s;
			const auto n = static_cast<std::size_t> (orders);
			ASSERT_EQ (Of (p, rc::kTurned).size (), 4 * n);
			ASSERT_EQ (Of (p, rc::kCapital).size (), 2 * n);
			ASSERT_EQ (Of (p, rc::kArchivolt).size (), n);
			ASSERT_EQ (Of (p, rc::kCourse).size (), n > 0 ? 2 * n + 2 : 0u);
			for (std::size_t i = 0; i < 2 * n; ++i)
			{
				const double k = static_cast<double> (i / 2 + 1), side = i % 2 == 0 ? -1.0 : 1.0;
				const double x = front + (orders - k + 0.5) * s, y = side * (half + (k - 0.5) * s);
				const Box base = BoxOf (Of (p, rc::kTurned)[2 * i].v), shaft = BoxOf (Of (p, rc::kTurned)[2 * i + 1].v), capital = BoxOf (Of (p, rc::kCapital)[i].v);
				for (const Box &b : {base, shaft, capital})
				{
					EXPECT_NEAR ((b.lo[0] + b.hi[0]) / 2.0, x, 1e-5) << i;
					EXPECT_NEAR ((b.lo[1] + b.hi[1]) / 2.0, y, 1e-5) << i;
				}
				EXPECT_NEAR (shaft.hi[1] - shaft.lo[1], 0.16, 1e-5);
				EXPECT_NEAR (base.hi[1] - base.lo[1], 0.21, 1e-5);
				EXPECT_NEAR (capital.hi[1] - capital.lo[1], s, 1e-5);
				EXPECT_NEAR (base.lo[2], 0.22, 1e-5);
				EXPECT_NEAR (base.hi[2], shaft.lo[2], 1e-6);
				EXPECT_NEAR (shaft.hi[2], capital.lo[2], 1e-6);
				EXPECT_NEAR (capital.hi[2] - capital.lo[2], 0.24, 1e-5);
				EXPECT_NEAR (capital.hi[2], springing - 0.13, 1e-5);
				EXPECT_NEAR (base.hi[2] - base.lo[2], 0.9 * 0.16, 1e-5);
				// Rayon le plus grand a chaque hauteur : deux tores et une scotie, puis l'astragale.
				const auto profile = [&] (const rc::Piece &piece, double foot, double head) {
					std::map<long, double> widest;
					for (const rc::V3 &v : piece.v)
						if (v[2] > foot - 1e-5 && v[2] < head + 1e-5)
						{
							double &w = widest[std::lround (1e4 * (v[2] - foot))];
							w = std::max (w, std::hypot (v[0] - x, v[1] - y));
						}
					return widest;
				};
				const auto expect = [&] (const std::map<long, double> &measured, const std::vector<std::array<double, 2>> &levels) {
					ASSERT_EQ (measured.size (), levels.size ()) << i;
					std::size_t at = 0;
					for (const auto &[z, w] : measured)
					{
						EXPECT_NEAR (1e-4 * static_cast<double> (z), levels[at][0], 1.1e-4) << i;
						EXPECT_NEAR (w, levels[at++][1], 1e-5) << i;
					}
				};
				const double h = 0.144;
				expect (profile (Of (p, rc::kTurned)[2 * i], 0.22, 0.22 + h),
				        {{0.0, 0.094}, {0.14 * h, 0.105}, {0.3 * h, 0.105}, {0.44 * h, 0.094}, {0.5 * h, 0.086}, {0.68 * h, 0.086}, {0.76 * h, 0.094}, {0.92 * h, 0.094}, {h, 0.084}});
				expect (profile (Of (p, rc::kCapital)[i], capital.lo[2], capital.lo[2] + 0.032), {{0.0, 0.082}, {0.01, 0.095}, {0.022, 0.095}, {0.032, 0.08}});
				std::set<std::array<long, 2>> sides;
				const rc::Piece column = Of (p, rc::kTurned)[2 * i + 1];
				for (const rc::V3 &v : column.v)
					if (std::hypot (v[0] - x, v[1] - y) > 0.01)
						sides.insert ({std::lround (1e4 * (v[0] - x)), std::lround (1e4 * (v[1] - y))});
				EXPECT_EQ (sides.size (), 16u);
				// De : le carre du ressaut, haut de 0,05 m, sous l'imposte.
				const Box die = BoxWhere (Of (p, rc::kCapital)[i], [&] (const rc::V3 &v) { return Near (std::fabs (v[0] - x), s / 2.0) && Near (std::fabs (v[1] - y), s / 2.0); });
				EXPECT_NEAR (die.lo[2], springing - 0.13 - 0.05, 1e-5);
				EXPECT_NEAR (die.hi[2], springing - 0.13, 1e-5);
			}
			std::size_t plinths = 0;
			for (const rc::Piece &course : Of (p, rc::kCourse))
			{
				const Box b = BoxOf (course.v);
				if (b.lo[2] < 1e-6)
				{
					// Socle : le carre du ressaut, haut de 0,22 m, au nu de la maconnerie.
					const double k = static_cast<double> (plinths / 2 + 1), side = plinths % 2 == 0 ? -1.0 : 1.0;
					const double near = half + (k - 1.0) * s, far = near + s;
					EXPECT_NEAR (b.lo[0], front + (orders - k) * s, 1e-5) << plinths;
					EXPECT_NEAR (b.hi[0], front + (orders - k + 1.0) * s, 1e-5) << plinths;
					EXPECT_NEAR (b.lo[1], side > 0.0 ? near : -far, 1e-5) << plinths;
					EXPECT_NEAR (b.hi[1], side > 0.0 ? far : -near, 1e-5) << plinths;
					EXPECT_NEAR (b.lo[2], 0.0, 1e-6);
					EXPECT_NEAR (b.hi[2], 0.22, 1e-5);
					++plinths;
					continue;
				}
				EXPECT_NEAR (b.lo[2], springing - 0.13, 1e-5);
				// Biseau de 0,06 m : le pied en saillie de 0,01 m, puis une face verticale de 0,07 m.
				const Box foot = BoxWhere (course, [&] (const rc::V3 &v) { return Near (v[2], springing - 0.13); });
				EXPECT_NEAR (foot.lo[0], front - 0.01, 1e-5);
				EXPECT_NEAR (std::max (-foot.lo[1], foot.hi[1]), outer + 0.01, 1e-5);
				const Box face = BoxWhere (course, [&] (const rc::V3 &v) { return Near (v[0], front - 0.04); });
				EXPECT_NEAR (face.lo[2], springing - 0.07, 1e-5);
				EXPECT_NEAR (face.hi[2], springing, 1e-5);
				EXPECT_NEAR (b.hi[2], springing, 1e-5);
				EXPECT_NEAR (b.lo[0], front - 0.04, 1e-5);   // seule saillie devant le mur
				EXPECT_NEAR (b.hi[0], front + orders * s, 1e-5);
				EXPECT_NEAR (std::max (-b.lo[1], b.hi[1]), outer + 0.04, 1e-5);
				EXPECT_NEAR (std::min (std::fabs (b.lo[1]), std::fabs (b.hi[1])), half, 1e-5);   // au nu du passage
			}
			EXPECT_EQ (plinths, 2 * n);
			for (std::size_t i = 0; i < n; ++i)
			{
				double inner = 1e9, reach = 0.0;
				const rc::Piece arch = Of (p, rc::kArchivolt)[i];
				for (const rc::V3 &v : arch.v)
				{
					const double r = std::hypot (v[1], v[2] - springing);
					inner = std::min (inner, r);
					reach = std::max (reach, r);
				}
				EXPECT_NEAR (inner, half + static_cast<double> (i) * s, 1e-5);
				EXPECT_NEAR (reach, half + static_cast<double> (i + 1) * s, 1e-5);
				EXPECT_NEAR (BoxOf (arch.v).lo[0], front + static_cast<double> (n - i - 1) * s, 1e-5);
				EXPECT_NEAR (BoxOf (arch.v).hi[0], front + static_cast<double> (n - i) * s, 1e-5);
				EXPECT_NEAR (BoxOf (arch.v).lo[2], springing, 1e-5);
				// Face vue, a la naissance : le boudin de 0,09 m, puis le nu au-dela de sa gorge.
				std::map<long, std::size_t> radii;
				for (const rc::V3 &v : arch.v)
					if (Near (v[0], BoxOf (arch.v).lo[0]) && Near (v[2], springing))
						++radii[std::lround (1e4 * (std::fabs (v[1]) - inner))];
				EXPECT_EQ (radii, (std::map<long, std::size_t> {{450, 2}, {1150, 2}, {2200, 2}}));
			}
			// Corbeille : les triangles ont les symetries du carre.
			for (const rc::Piece &capital : Of (p, rc::kCapital))
			{
				const Box b = BoxOf (capital.v);
				std::vector<std::array<long, 3>> here, mirrored, turned;
				for (const rc::Tri &t : capital.f)
				{
					std::array<double, 3> g {};
					for (const unsigned v : t)
						for (std::size_t k = 0; k < 3; ++k)
							g[k] += capital.v[v][k] - (k < 2 ? (b.lo[k] + b.hi[k]) / 2.0 : 0.0);
					if (g[2] / 3.0 < b.lo[2] + 0.04 || g[2] / 3.0 > b.hi[2] - 0.051)
						continue;
					const auto key = [&] (double x, double y) { return std::array<long, 3> {std::lround (1e3 * x), std::lround (1e3 * y), std::lround (1e3 * g[2])}; };
					here.push_back (key (g[0], g[1]));
					mirrored.push_back (key (-g[0], g[1]));
					turned.push_back (key (g[1], g[0]));
				}
				ASSERT_EQ (here.size (), 32u);
				const auto alone = [&] (const std::vector<std::array<long, 3>> &others) {
					return std::count_if (others.begin (), others.end (), [&] (const std::array<long, 3> &o) {
						return std::none_of (here.begin (), here.end (), [&] (const std::array<long, 3> &h) { return std::abs (h[0] - o[0]) < 2 && std::abs (h[1] - o[1]) < 2 && std::abs (h[2] - o[2]) < 2; });
					});
				};
				EXPECT_EQ (alone (mirrored), 0);
				EXPECT_EQ (alone (turned), 0);
				// Pas d'autre pli que celui des 16 pans de la colonnette, 22,5 degres.
				const rc::BellFolds folds = rc::BellFoldsOf (capital);
				EXPECT_EQ (folds.faces, 32u);
				EXPECT_EQ (folds.reentrant, 0u);
				EXPECT_LT (folds.worst, 22.5);
			}
			const std::vector<rc::Piece> lintel = Of (p, rc::kLintel), tympanum = Of (p, rc::kTympanum);
			ASSERT_EQ (lintel.size (), 1u);
			ASSERT_EQ (tympanum.size (), 1u);
			const Box beam = BoxOf (lintel[0].v), slab = BoxOf (tympanum[0].v);
			EXPECT_NEAR (beam.lo[2], springing, 1e-5);
			EXPECT_NEAR (beam.hi[2], springing + 0.2 * 1.4, 1e-5);
			EXPECT_NEAR (beam.hi[1], half + 0.1, 1e-5);
			// Dessus en deux pentes : 0,28 m dans l'axe, 0,7 fois autant au bord du jour.
			EXPECT_NEAR (BoxWhere (lintel[0], [&] (const rc::V3 &v) { return Near (v[1], beam.hi[1]); }).hi[2], springing + 0.28 - 0.3 * 0.28 * 0.8 / 0.7, 1e-5);
			EXPECT_NEAR (beam.lo[1], -half - 0.1, 1e-5);
			// Linteau de 0,30 m, a 0,05 m du ressaut ; tympan de 0,15 m, 0,04 m plus loin ; reduits dans les 0,24 m
			// que laissent trois ressauts : retrait de 0,048 m, puis de 0,0288 m.
			const double left = 0.9 - orders * s, set = std::min (0.05, left / 5.0), thick = std::min (0.3, left - 2.0 * set);
			EXPECT_NEAR (beam.lo[0], front + orders * s + set, 1e-5);
			EXPECT_NEAR (beam.hi[0] - beam.lo[0], thick, 1e-5);
			EXPECT_NEAR (slab.lo[0] - beam.lo[0], std::min (0.04, thick / 5.0), 1e-5);
			EXPECT_NEAR (slab.hi[0] - slab.lo[0], std::min (0.15, thick / 2.0), 1e-5);
			EXPECT_NEAR (slab.hi[2], springing + half + 0.05, 1e-5);
		}
	// Passage de 0,10 m sous le plus grand portail : les pierres les plus minces.
	const rc::Model least = ModelOf ({{"portail", "4"}, {"ressauts", "3"}, {"epaisseur", "0.76"}, {"largeur", "9"}, {"hauteur", "11"}});
	const Box beam = BoxOf (Of (least.pieces, rc::kLintel).at (0).v), slab = BoxOf (Of (least.pieces, rc::kTympanum).at (0).v);
	EXPECT_NEAR (beam.hi[0] - beam.lo[0], 0.06, 1e-5);
	EXPECT_NEAR (slab.hi[0] - slab.lo[0], 0.03, 1e-5);
}

// Bouts triangules des pieces du portail : la plus petite hauteur d'un triangle, en millimetres, et des
// triangles symetriques du nord au sud.
TEST (TEST_cgarchi_romanesque_church, the_portal_has_no_needle_shaped_triangle)
{
	struct Case
	{
		sg::GrammarParameters params;
		double                tympanum;   // hauteur exigee, mm
	};
	const std::vector<Case> cases = {
		{{}, 90.0},
		{{{"ressauts", "1"}}, 90.0},
		{{{"ressauts", "3"}}, 90.0},
		{{{"segments", "96"}, {"portail", "1.312"}}, 2.0},   // premiere facette de 2,3 mm ; l'arc n'en garde pas sous 2 mm
		{{{"segments", "512"}}, 5.5},
	};
	for (const Case &c : cases)
	{
		SCOPED_TRACE (TextOf (c.params));
		const rc::Model m = ModelOf (c.params);
		std::map<std::string, double> least;
		std::vector<std::array<long, 9>> here, mirrored;
		for (const rc::Piece &p : m.pieces)
		{
			if (p.terminal != rc::kCourse && p.terminal != rc::kLintel && p.terminal != rc::kTympanum && p.terminal != rc::kArchivolt)
				continue;
			const bool impost = p.terminal == rc::kCourse && BoxOf (p.v).lo[2] > 0.5;
			// Normale des bouts : verticale pour une assise ou une archivolte, celle du mur pour une dalle.
			const std::size_t axis = p.terminal == rc::kCourse || p.terminal == rc::kArchivolt ? 2 : 0;
			for (const rc::Tri &t : p.f)
			{
				const rc::V3 &a = p.v[t[0]], &b = p.v[t[1]], &d = p.v[t[2]];
				const rc::V3 cross = rc::Cross (rc::Sub (b, a), rc::Sub (d, a));
				const double twice = std::sqrt (rc::Dot (cross, cross));
				if (std::fabs (cross[axis]) < 0.999999 * twice || (p.terminal == rc::kArchivolt && std::max ({a[2], b[2], d[2]}) > BoxOf (p.v).lo[2] + 1e-6))
					continue;
				double longest = 0.0;
				for (const rc::V3 &side : {rc::Sub (b, a), rc::Sub (d, b), rc::Sub (a, d)})
					longest = std::max (longest, std::sqrt (rc::Dot (side, side)));
				double &low = least.try_emplace (impost ? "imposte" : p.terminal, 1e9).first->second;
				low = std::min (low, 1e3 * twice / longest);
				const auto key = [&] (double way) {
					std::array<std::array<long, 3>, 3> corners;
					for (std::size_t k = 0; k < 3; ++k)
						corners[k] = {std::lround (1e4 * p.v[t[k]][0]), std::lround (way * 1e4 * p.v[t[k]][1]), std::lround (1e4 * p.v[t[k]][2])};
					std::sort (corners.begin (), corners.end ());
					std::array<long, 9> flat {};
					for (std::size_t k = 0; k < 9; ++k)
						flat[k] = corners[k / 3][k % 3];
					return flat;
				};
				if (impost || p.terminal == rc::kTympanum || p.terminal == rc::kLintel)
				{
					here.push_back (key (1.0));
					mirrored.push_back (key (-1.0));
				}
			}
		}
		std::printf ("%s : tympan %.3f mm, linteau %.3f, imposte %.3f, archivolte %.3f\n", TextOf (c.params).c_str (), least[rc::kTympanum], least[rc::kLintel],
		             least["imposte"], least[rc::kArchivolt]);
		EXPECT_GT (least[rc::kTympanum], c.tympanum);
		EXPECT_GT (least["imposte"], 7.0);   // 0,01 m vu a 45 degres
		EXPECT_GT (least[rc::kArchivolt], 6.0);
		EXPECT_GT (least[rc::kLintel], 100.0);
		// Appariement a 0,1 mm pres : un arrondi peut tomber de part et d'autre.
		const auto unmatched = std::count_if (mirrored.begin (), mirrored.end (), [&] (const std::array<long, 9> &k) {
			return std::none_of (here.begin (), here.end (), [&] (const std::array<long, 9> &h) {
				for (std::size_t j = 0; j < 9; ++j)
					if (std::abs (h[j] - k[j]) > 1)
						return false;
				return true;
			});
		});
		EXPECT_GT (here.size (), 20u);
		EXPECT_EQ (unmatched, 0);
	}
}

// Tirages serres sur le portail : largeurs, ressauts, murs au plus mince, facade basse, trois clochers.
// Chaque piece porte sur la precedente et n'entre dans aucune autre ; le passage reste libre jusqu'au linteau.
TEST (TEST_cgarchi_romanesque_church, the_portal_pieces_stand_on_each_other_and_leave_the_passage_open)
{
	std::mt19937 random (20261230u);
	const auto between = [&random] (double a, double b) { return a + (b - a) * static_cast<double> (random () % 1001u) / 1000.0; };
	std::map<std::string, std::size_t> meshes;
	std::size_t refusals = 0, open = 0, thin = 0, low = 0;
	for (int i = 0; i < 156; ++i)
	{
		const std::string belfry = kBelfries[static_cast<std::size_t> (i) % kBelfries.size ()];
		const int orders = i / 3 % 4;
		const double portal = i % 5 == 0 ? between (0.8, 1.3) : i % 5 == 1 ? between (2.4, 4.0) : between (0.8, 3.0);
		const double least = std::max (0.5, orders * 0.22 + 0.1), e = i % 2 == 0 ? least + between (0.0, 0.01) : between (least, 1.6), slope = between (0.2, 0.6);
		const bool window = i % 7 < 3;
		// Hauteur au ras de la contrainte la plus forte, ou plus haut.
		const double height = 2.0 * portal + orders * 0.22 + (window ? 1.6 : 0.3) + (i % 3 == 0 ? between (0.0, 0.1) : between (0.0, 3.0));
		const sg::GrammarParameters params = {{"clocher", belfry}, {"portail", std::to_string (portal)}, {"ressauts", std::to_string (orders)}, {"epaisseur", std::to_string (e)},
		                                      {"pente", std::to_string (slope)}, {"hauteur", std::to_string (std::clamp (height, 3.0, 14.0))}, {"largeur", std::to_string (std::clamp (portal + 2.0 * orders * 0.22 + between (0.6, 4.0), 3.0, 12.0))},
		                                      {"fenetre", "0.3"}, {"appui", "1"}, {"abside", "2"}, {"hauteurAbside", "1.5"}, {"fenetresAbside", "0"}, {"fenetreFacade", window ? "oui" : "non"},
		                                      {"baies", "1"}, {"saillie", i % 4 == 0 ? "0" : "0.3"}, {"segments", i % 3 == 0 ? "32" : "96"}, {"travees", "3"}};
		rc::Model m;
		try
		{
			m = ModelOf (params);
		}
		catch (const sg::GrammarError &e2)
		{
			EXPECT_EQ (std::string (sg::CategoryId (e2.Category ())), "contrainte") << e2.what ();
			++refusals;
			continue;
		}
		++meshes[belfry + std::to_string (orders)];
		thin += i % 2 == 0 ? 1 : 0;
		low += portal < 1.9 / 1.5 ? 1 : 0;
		const rc::PortalFaults faults = rc::PortalFaultsOf (m);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text () << TextOf (params);
		const rc::ClearBays clear = rc::LookThroughBays (m);
		EXPECT_EQ (clear.portalStopped, 0u) << TextOf (params);
		EXPECT_EQ (clear.tympanumLeaks, 0u) << TextOf (params);
		// Linteau a la naissance, aux trois quarts de la hauteur, si le passage garde 1,9 m.
		const bool closed = 1.5 * portal >= 1.9;
		EXPECT_EQ (clear.tympanumRays > 0, closed) << TextOf (params);
		EXPECT_NEAR (clear.headroom, (closed ? 1.5 : 2.0) * portal, 1e-4) << TextOf (params);
		open += closed ? 0 : 1;
		if (closed)
		{
			// Le tympan est pose en entier sur le linteau, et tous deux dans l'epaisseur du passage.
			const Box beam = BoxOf (Of (m.pieces, rc::kLintel).at (0).v), slab = BoxOf (Of (m.pieces, rc::kTympanum).at (0).v);
			const double front = rc::PortalOf (m).mouth.foot[0];
			EXPECT_GT (beam.lo[0], front + orders * 0.22 + 0.015) << TextOf (params);
			EXPECT_LT (beam.hi[0], front + e - 0.015) << TextOf (params);
			EXPECT_GT (slab.lo[0], beam.lo[0] + 0.005) << TextOf (params);
			EXPECT_LT (slab.hi[0], beam.hi[0] - 0.005) << TextOf (params);
		}
		const rc::DecorFaults decor = rc::DecorFaultsOf (m, true);
		EXPECT_EQ (decor.Bad (), 0u) << decor.Text () << TextOf (params);
		EXPECT_LT (rc::CoplanarOverlap (m.pieces), 1e-3) << TextOf (params);
		for (const rc::Piece &p : m.pieces)
			EXPECT_EQ (rc::Defect (p), "") << p.terminal << " " << TextOf (params);
	}
	std::printf ("portails : %zu refus, %zu sans tympan, %zu en mur mince\n", refusals, open, thin);
	for (const std::string &belfry : kBelfries)
		for (int orders = 0; orders <= 3; ++orders)
			EXPECT_GT (meshes[belfry + std::to_string (orders)], 3u) << belfry << " " << orders;
	EXPECT_GT (thin, 30u);
	EXPECT_GT (low, 10u);
	EXPECT_EQ (refusals, 0u);

	// Les controles voient une colonnette de travers, un vide sous un chapiteau, un linteau trop bas, une imposte
	// ou une archivolte qui avance dans le passage, un tympan absent ou perce.
	const rc::Model m = ModelOf ({});
	const auto faults = [&] (const char *terminal, const std::function<rc::V3 (rc::V3)> &move) { return rc::PortalFaultsOf (rc::WithMoved (m, terminal, move)); };
	const auto look = [&] (const char *terminal, const std::function<rc::V3 (rc::V3)> &move) { return rc::LookThroughBays (rc::WithMoved (m, terminal, move)); };
	EXPECT_EQ (rc::PortalFaultsOf (m).pieces, 22u);
	EXPECT_GT (faults (rc::kTurned, [] (rc::V3 p) { p[0] += 0.05; return p; }).buried, 5u);
	EXPECT_GE (faults (rc::kTurned, [] (rc::V3 p) { p[2] -= 0.01; return p; }).loose, 4u);
	EXPECT_GT (faults (rc::kTurned, [] (rc::V3 p) { p[2] -= 0.03; return p; }).crossed, 5u);
	EXPECT_GE (faults (rc::kArchivolt, [] (rc::V3 p) { p[2] += 0.01; return p; }).loose, 2u);
	EXPECT_GT (faults (rc::kArchivolt, [] (rc::V3 p) { p[0] -= 0.01; return p; }).bared, 20u);
	EXPECT_GT (faults (rc::kLintel, [] (rc::V3 p) { p[1] *= 0.85; return p; }).bared, 1u);
	EXPECT_GT (faults (rc::kTympanum, [] (rc::V3 p) { p[1] *= 0.9; return p; }).bared, 5u);
	EXPECT_GT (look (rc::kCourse, [] (rc::V3 p) { p[1] *= 0.9; return p; }).portalStopped, 1u);
	EXPECT_GT (look (rc::kCourse, [] (rc::V3 p) { p[0] -= p[2] < 0.5 ? 0.04 : 0.0; return p; }).portalStopped, 5u);   // socles devant la facade
	EXPECT_GT (look (rc::kArchivolt, [] (rc::V3 p) { p[1] *= 0.95; return p; }).portalStopped + look (rc::kCapital, [] (rc::V3 p) { p[1] *= 0.95; return p; }).portalStopped, 3u);
	EXPECT_NEAR (look (rc::kLintel, [] (rc::V3 p) { p[2] -= 0.4; return p; }).headroom, 1.85, 1e-5);
	EXPECT_GT (look (rc::kTympanum, [] (rc::V3 p) { p[2] += 5.0; return p; }).tympanumLeaks, 20u);
	EXPECT_GT (look (rc::kTurned, [] (rc::V3 p) { p[0] -= 0.6; return p; }).portalStopped, 20u);
}

// Chacun des deux reglages n'ajoute que ses pieces, les memes que l'autre soit actif ou non ; sans ressaut,
// il ne reste que le tympan ; sous 1,9 m de passage, les colonnettes seules.
TEST (TEST_cgarchi_romanesque_church, the_two_portal_settings_are_independent)
{
	const auto portal = [] (sg::GrammarParameters params, const char *columns, const char *tympanum) {
		params["colonnettes"] = columns;
		params["tympan"] = tympanum;
		return Derive (params);
	};
	const auto closing = [] (const rc::Piece &p) { return p.terminal == rc::kLintel || p.terminal == rc::kTympanum; };
	for (const std::string &belfry : kBelfries)
	{
		const std::vector<rc::Piece> all = portal ({{"clocher", belfry}}, "oui", "oui");
		for (const char *columns : {"oui", "non"})
			for (const char *tympanum : {"oui", "non"})
			{
				std::vector<rc::Piece> expected;
				for (const rc::Piece &p : all)
					if (!rc::IsPortalPiece (p.terminal) || std::string (closing (p) ? tympanum : columns) == "oui")
						expected.push_back (p);
				const std::vector<rc::Piece> pieces = portal ({{"clocher", belfry}}, columns, tympanum);
				ASSERT_EQ (pieces.size (), expected.size ()) << belfry << " " << columns << " " << tympanum;
				for (std::size_t i = 0; i < pieces.size (); ++i)
					EXPECT_TRUE (pieces[i].terminal == expected[i].terminal && pieces[i].v == expected[i].v && pieces[i].f == expected[i].f) << i;
			}
	}
	const auto count = [] (const std::vector<rc::Piece> &pieces) {
		return static_cast<std::size_t> (std::count_if (pieces.begin (), pieces.end (), [] (const rc::Piece &p) { return rc::IsPortalPiece (p.terminal); }));
	};
	EXPECT_EQ (count (portal ({{"ressauts", "0"}}, "oui", "oui")), 2u);
	EXPECT_EQ (count (portal ({{"ressauts", "0"}}, "oui", "non")), 0u);
	EXPECT_EQ (count (portal ({{"portail", "1.27"}}, "oui", "oui")), 22u);
	EXPECT_EQ (count (portal ({{"portail", "1.26"}}, "oui", "oui")), 20u);
}

// --- vantaux, vitrages, cloches ---

namespace
{

// Cloches, moutons, plancher et beffroi (RM-60 a RM-63).
void ExpectBells (const rc::Model &m)
{
	const bool tower = m.choices.at ("clocher") == "tour";
	const double b = m.values.at ("baie"), e = m.values.at ("epaisseur"), sill = rc::FloorOf (m) + 0.05, d = 0.6 * b, c = std::clamp (0.22 * b, 0.1, 0.22), clear = 3e-5;
	const auto n = static_cast<std::size_t> (m.values.at ("baies"));
	const std::vector<rc::Fitting> kinds = rc::FittingsOf (m);
	std::vector<rc::Piece> bells, clappers, timbers;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		if (kinds[i] == rc::Fitting::Bells)
			(m.matters[i].front () == Matter::Bronze ? bells : m.matters[i].front () == Matter::Iron ? clappers : timbers).push_back (m.pieces[i]);
	ASSERT_EQ (bells.size (), n);
	ASSERT_EQ (clappers.size (), n);
	// Axe et demi-largeur de la tour, lus sur ses baies.
	double x = -m.values.at ("longueur") / 2.0 - e / 2.0, half = 0.0;
	if (tower)
	{
		double low = 0.0;
		for (const rc::Opening &o : rc::OpeningsOf (m))
			low = std::min (low, o.foot[0]);
		half = (-m.values.at ("longueur") / 2.0 - e - low) / 2.0;
		x = low + half;
	}
	const double hang = tower ? sill + 1.35 * b - 0.02 : sill + 2.7 * b - b / 2.0 - 0.02 - c, lip = hang - 0.98 * d;
	const auto axis = [&] (std::size_t k) { return (static_cast<double> (k) - (static_cast<double> (n) - 1.0) / 2.0) * (b + 0.45); };
	for (std::size_t k = 0; k < n; ++k)
	{
		const Box bell = BoxOf (bells[k].v), clapper = BoxOf (clappers[k].v);
		EXPECT_NEAR (bell.lo[0], x - d / 2.0, clear);
		EXPECT_NEAR (bell.hi[0], x + d / 2.0, clear);
		EXPECT_NEAR (bell.lo[1], axis (k) - d / 2.0, clear);
		EXPECT_NEAR (bell.hi[1], axis (k) + d / 2.0, clear);
		EXPECT_NEAR (bell.lo[2], lip, clear);
		EXPECT_NEAR (bell.hi[2], hang + 0.04, clear);
		// Profil, a la fraction du diametre : dehors de haut en bas, puis dedans (RM-63).
		const std::vector<std::array<double, 2>> profile = {{0.0, 0.815}, {0.16, 0.815}, {0.262, 0.71}, {0.27, 0.6}, {0.285, 0.38}, {0.325, 0.17}, {0.45, 0.01}, {0.5, 0.0},
		                                                    {0.376, 0.151}, {0.33, 0.38}, {0.315, 0.6}, {0.305, 0.733}, {0.193, 0.858}, {0.1, 0.858}, {0.1, 0.98 + 0.04 / d}, {0.0, 0.98 + 0.04 / d}};
		std::vector<char> met (profile.size (), 0);
		for (const rc::V3 &v : bells[k].v)
		{
			const double r = std::hypot (v[0] - x, v[1] - axis (k)), z = v[2] - lip;
			std::size_t at = 0;
			while (at < profile.size () && std::hypot (r - profile[at][0] * d, z - profile[at][1] * d) > clear)
				++at;
			ASSERT_LT (at, profile.size ()) << "point hors du profil, r / d " << r / d << ", z / d " << z / d;
			met[at] = 1;
		}
		EXPECT_EQ (std::count (met.begin (), met.end (), 0), 0);
		EXPECT_NEAR ((clapper.lo[0] + clapper.hi[0]) / 2.0, x, clear);
		EXPECT_NEAR ((clapper.lo[1] + clapper.hi[1]) / 2.0, axis (k), clear);
		EXPECT_NEAR (clapper.hi[0] - clapper.lo[0], 0.14 * d, clear);
		EXPECT_NEAR (clapper.lo[2], lip - 0.15 * d, clear);
		EXPECT_NEAR (clapper.hi[2], lip + 0.825 * d, clear);
	}
	const auto expect = [&] (const Box &got, const std::array<double, 6> &want, const char *what) {
		for (int a = 0; a < 3; ++a)
		{
			EXPECT_NEAR (got.lo[a], want[static_cast<std::size_t> (2 * a)], clear) << what << ", axe " << a;
			EXPECT_NEAR (got.hi[a], want[static_cast<std::size_t> (2 * a + 1)], clear) << what << ", axe " << a;
		}
	};
	if (!tower)
	{
		ASSERT_EQ (timbers.size (), n);
		for (std::size_t k = 0; k < n; ++k)
			expect (BoxOf (timbers[k].v), {x - c / 2.0, x + c / 2.0, axis (k) - b / 2.0 - 0.1, axis (k) + b / 2.0 + 0.1, hang, hang + c}, "mouton");
		return;
	}
	const double t = half - e, floor = sill - 0.05, s = std::clamp (0.2 * b, 0.08, 0.2);
	const auto beams = static_cast<std::size_t> (std::floor (2.0 * t / 4.5 + 1e-9)), joists = static_cast<std::size_t> (std::max (2.0, std::round (t / 0.2)));
	const auto planks = static_cast<std::size_t> (std::max (2.0, std::round (2.0 * t / 0.25)));
	ASSERT_EQ (timbers.size (), beams + joists + planks + 2 * 7 + 2 + n);
	std::size_t at = 0;
	const double joistTop = floor - 0.035;
	for (std::size_t j = 1; j <= beams; ++j)
	{
		const double px = x - t + 2.0 * t * static_cast<double> (j) / static_cast<double> (beams + 1);
		expect (BoxOf (timbers[at++].v), {px - 0.15, px + 0.15, -t - 0.25, t + 0.25, joistTop - 0.53, joistTop - 0.18}, "poutre");
	}
	for (std::size_t i = 0; i < joists; ++i)
	{
		const double py = (2.0 * static_cast<double> (i) + 1.0) * t / static_cast<double> (joists) - t;
		expect (BoxOf (timbers[at++].v), {x - t - 0.15, x + t + 0.15, py - 0.1, py + 0.1, joistTop - 0.2, joistTop}, "solive");
	}
	for (std::size_t i = 0; i < planks; ++i)
	{
		const double px = x - t + (2.0 * static_cast<double> (i) + 1.0) * t / static_cast<double> (planks), w = t / static_cast<double> (planks) - 0.0015;
		expect (BoxOf (timbers[at++].v), {px - w, px + w, 0.01 - t, t - 0.01, floor - 0.04, floor}, "planche");
	}
	// Deux pans de bois de part et d'autre des cloches, a 0,06 m d'elles : semelle, poteaux, poincon, arbaletriers, chapeau.
	const double pan = d / 2.0 + 0.06 + s / 2.0, post = axis (n - 1) + d / 2.0 + 0.06 + s / 2.0, cap = sill + 1.35 * b;
	for (const double side : {-1.0, 1.0})
	{
		const double px = x + side * pan, foot = floor - 0.01 + 0.7 * s, head = cap - 0.7 * s;
		expect (BoxOf (timbers[at++].v), {px - s / 2.0 - 0.01, px + s / 2.0 + 0.01, -post - s / 2.0 - 0.01, post + s / 2.0 + 0.01, floor - 0.01, floor - 0.01 + s}, "semelle");
		for (const double y : {-post, post, 0.0})
		{
			const double w = y == 0.0 ? 0.45 * s : 0.5 * s;
			expect (BoxOf (timbers[at++].v), {px - w, px + w, y - w, y + w, foot, head}, "poteau");
		}
		for (const double way : {-1.0, 1.0})
			expect (BoxOf (timbers[at++].v), {px - 0.4 * s, px + 0.4 * s, way < 0.0 ? -post : 0.1 * s, way < 0.0 ? -0.1 * s : post, floor - 0.01 + 1.1 * s, cap - 1.1 * s}, "arbaletrier");
		expect (BoxOf (timbers[at++].v), {px - s / 2.0 - 0.005, px + s / 2.0 + 0.005, -post - s / 2.0 - 0.005, post + s / 2.0 + 0.005, cap - s, cap}, "chapeau");
	}
	for (const double y : {-post, post})
		expect (BoxOf (timbers[at++].v), {x - pan, x + pan, y - 0.35 * s, y + 0.35 * s, cap - 2.6 * s, cap - 1.9 * s}, "traverse");
	for (std::size_t k = 0; k < n; ++k)
		expect (BoxOf (timbers[at++].v), {x - pan, x + pan, axis (k) - c / 2.0, axis (k) + c / 2.0, hang, hang + c}, "mouton");
	// Le dessous du plancher, poutres et solives comprises, est au-dessus du passage du porche, de la porte de la nef et des vantaux.
	double under = 1e9, passage = rc::PortalOf (m).passage.height;
	for (std::size_t i = 0; i < beams + joists + planks; ++i)
		under = std::min (under, BoxOf (timbers[i].v).lo[2]);
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		if (kinds[i] == rc::Fitting::Door)
			passage = std::max (passage, BoxOf (m.pieces[i].v).hi[2]);
	for (const rc::Piece &p : m.pieces)
		if (p.terminal == "roman.mur")
			for (const rc::V3 &v : p.v)
				if (std::fabs (v[1]) < 1e-3 && v[2] < sill - 0.4 && v[0] > x + half - 1e-3 && v[0] < x + half + e + 1e-3 && v[2] < m.values.at ("hauteur"))
					passage = std::max (passage, v[2]);
	EXPECT_GT (under, passage + 0.1);
	// Le beffroi ne touche pas les murs : il porte sur le plancher seul.
	EXPECT_LT (post + s / 2.0 + 0.01, t - 0.02);
	EXPECT_LT (pan + s / 2.0 + 0.01, t - 0.02);
}

sg::GrammarParameters With (sg::GrammarParameters params, const sg::GrammarParameters &more)
{
	for (const auto &[name, value] : more)
		params[name] = value;
	return params;
}

} // namespace

// Les trois reglages ajoutent leurs pieces apres toutes les autres, et n'en changent aucune ; chacun ajoute les siennes, que
// les autres soient actifs ou non.
TEST (TEST_cgarchi_romanesque_church, the_doors_glazing_and_bells_only_add_their_pieces)
{
	// Pieces : 18 par vantail et ses gonds, un verre et une barre par fenetre, deux moutons, cloches et battants.
	const std::map<std::string, std::array<std::size_t, 3>> counts = {{"mur", {36, 24, 6}}, {"tour", {36, 24, 38}}, {"aucun", {36, 24, 0}}};
	for (const std::string &belfry : kBelfries)
		for (const sg::GrammarParameters &extra : std::vector<sg::GrammarParameters> {{}, {{"charpente", "non"}, {"tympan", "non"}}, {{"materiaux", "non"}}})
		{
			SCOPED_TRACE (belfry + " " + TextOf (extra));
			const sg::GrammarParameters params = With (extra, {{"clocher", belfry}});
			const rc::Model bare = ModelOf (With (params, {{"faitieres", "oui"}})), full = ModelOf (Furnished (params)), cut = rc::StructureOf (full);
			ASSERT_EQ (cut.pieces.size (), bare.pieces.size ());
			for (std::size_t i = 0; i < bare.pieces.size (); ++i)
				EXPECT_TRUE (cut.pieces[i].terminal == bare.pieces[i].terminal && cut.pieces[i].v == bare.pieces[i].v && cut.pieces[i].f == bare.pieces[i].f && cut.matters[i] == bare.matters[i]) << i;
			if (extra.empty ())
			{
				EXPECT_EQ (rc::FittingCount (full, rc::Fitting::Door), counts.at (belfry)[0]);
				EXPECT_EQ (rc::FittingCount (full, rc::Fitting::Glazing), counts.at (belfry)[1]);
				EXPECT_EQ (rc::FittingCount (full, rc::Fitting::Bells), counts.at (belfry)[2]);
			}
			const std::vector<rc::Fitting> kinds = rc::FittingsOf (full);
			for (int choice = 0; choice < 8; ++choice)
			{
				const auto on = [&] (int bit) { return (choice >> bit & 1) != 0; };
				const std::vector<rc::Piece> some = Derive (With (params, {{"faitieres", "oui"}, {"vantaux", on (0) ? "ouverts" : "non"}, {"vitrages", on (1) ? "oui" : "non"}, {"cloches", on (2) ? "oui" : "non"}}));
				std::vector<rc::Piece> expected;
				for (std::size_t i = 0; i < full.pieces.size (); ++i)
					if (kinds[i] == rc::Fitting::Structure || on (static_cast<int> (kinds[i]) - 1))
						expected.push_back (full.pieces[i]);
				ASSERT_EQ (some.size (), expected.size ()) << choice;
				for (std::size_t i = 0; i < some.size (); ++i)
					EXPECT_TRUE (some[i].v == expected[i].v && some[i].f == expected[i].f) << choice << ", piece " << i;
			}
		}
}

// Vantaux : memes cotes dans leur repere, fermes, rabattus ou d'equerre, sous un linteau ou sous un cintre.
TEST (TEST_cgarchi_romanesque_church, the_door_leaves_are_measured_on_the_mesh)
{
	struct Case
	{
		sg::GrammarParameters params;
		rc::Pose              pose;
	};
	const std::vector<Case> cases = {
		{{{"vantaux", "ouverts"}}, rc::Pose::Folded},
		{{{"vantaux", "fermes"}}, rc::Pose::Closed},
		{{{"vantaux", "ouverts"}, {"tympan", "non"}}, rc::Pose::Folded},
		{{{"vantaux", "fermes"}, {"tympan", "non"}, {"portail", "2.4"}, {"hauteur", "8"}}, rc::Pose::Closed},
		{{{"vantaux", "ouverts"}, {"clocher", "tour"}}, rc::Pose::Square},
		{{{"vantaux", "ouverts"}, {"clocher", "tour"}, {"largeurClocher", "7"}}, rc::Pose::Folded},
		{{{"vantaux", "ouverts"}, {"largeur", "3"}, {"abside", "2"}, {"fenetresAbside", "0"}, {"portail", "1.6"}}, rc::Pose::Square},
		{{{"vantaux", "fermes"}, {"portail", "0.8"}}, rc::Pose::Closed},
	};
	for (const Case &c : cases)
	{
		SCOPED_TRACE (TextOf (c.params));
		const rc::Model m = ModelOf (c.params);
		EXPECT_EQ (static_cast<int> (rc::PoseOf (m)), static_cast<int> (c.pose));
		rc::ExpectDoors (m, rc::PortalOf (m), c.pose);
	}
}

// Refus de roman.panneau, nommes selon qu'un cintre est donne ou non ; borne et ecart de ses sommets.
TEST (TEST_cgarchi_romanesque_church, a_panel_names_its_refusals)
{
	rc::Model last;
	const auto message = [&last] (const std::string &width, const std::string &height, const std::string &arch) -> std::string {
		try
		{
			last = rc::ModelOf (sg::LoadRomanGrammar ("grammar essai/v2\nuses roman\naxiom A\nA --> roman.panneau(\"sud\", \"bois\") {\n position = 0 m\n u0 = 0 m\n u1 = " + width +
			                                      " m\n pied = 0 m\n tete = " + height + " m\n profondeur = 0 m\n epaisseur = 0.1 m\n" + arch + "}\n", "essai"), {});
		}
		catch (const sg::GrammarError &e)
		{
			return e.what ();
		}
		return "";
	};
	const auto under = [] (const char *axis, const char *segments) {
		return std::string (" axe = ") + axis + " m\n naissance = 1 m\n rayon = 1 m\n segments = " + segments + " 1\n";
	};
	const auto has = [] (const std::string &text, const char *motif) { return text.find (motif) != std::string::npos; };
	EXPECT_EQ (message ("2", "2", ""), "");
	EXPECT_EQ (message ("2", "2", under ("1", "96")), "");
	const std::string thin = message ("0.0005", "0.001", "");
	EXPECT_TRUE (has (thin, "panneau de moins de 1 mm2")) << thin;
	EXPECT_FALSE (has (thin, "cintre")) << thin;
	EXPECT_TRUE (has (message ("2", "2", under ("9", "96")), "panneau hors de son cintre"));
	EXPECT_NE (message ("2", "2", under ("1", "2048")), "");   // plus de 256 sommets
	// Sa rive passe a 1 mm d'un sommet du cintre, 1 + cos (30 deg) : les deux se confondent.
	EXPECT_EQ (message ("1.8665254", "2", under ("1", "96")), "");
	ASSERT_EQ (last.pieces.size (), 1u);
	const std::vector<rc::V3> &v = last.pieces[0].v;
	for (std::size_t i = 0; i < v.size (); ++i)
		for (std::size_t j = 0; j < i; ++j)
			EXPECT_GE (std::hypot (v[i][0] - v[j][0], v[i][1] - v[j][1], v[i][2] - v[j][2]), 2e-3) << i << " " << j;
}

// Course des vantaux : chaque pose rendue est libre de bout en bout, chaque pose ecartee rencontre un bois, un toit ou un mur. Un vantail
// tourne sans toucher l'autre, ferme.
TEST (TEST_cgarchi_romanesque_church, an_open_leaf_can_swing_all_the_way)
{
	const sg::GrammarParameters steep = {{"clocher", "aucun"}, {"portail", "4"}, {"ressauts", "0"}, {"epaisseur", "0.6"}, {"largeur", "8.4"}, {"longueur", "10"}, {"travees", "5"}, {"pente", "0.9"}, {"hauteur", "6"},
	                                     {"fenetreFacade", "non"}, {"fenetre", "0.3"}, {"elancement", "2"}, {"appui", "2"}, {"abside", "3"}, {"hauteurAbside", "3"}, {"fenetresAbside", "0"}, {"saillie", "0"}};
	struct Case
	{
		sg::GrammarParameters params;
		std::string           pose;
	};
	const std::vector<Case> cases = {
		{{}, "rabattu"},
		{{{"clocher", "tour"}}, "equerre"},
		{steep, "omis"},                                  // il finirait contre le mur, mais passe par le premier entrait
		{With (steep, {{"travees", "4"}}), "rabattu"},    // entrait hors de sa course
		{With (steep, {{"charpente", "non"}}), "rabattu"},
		{With (steep, {{"largeur", "8"}, {"hauteur", "6.4"}, {"travees", "4"}}), "equerre"},    // entre le mur et lui, moins de 0,05 m
		{With (steep, {{"travees", "4"}, {"tympan", "non"}}), "equerre"},   // plus haut : rabattu, il passerait par les pannes
	};
	for (const Case &c : cases)
	{
		SCOPED_TRACE (TextOf (c.params));
		const rc::Model m = ModelOf (With (c.params, {{"vantaux", "ouverts"}})), shut = ModelOf (With (c.params, {{"vantaux", "fermes"}}));
		const std::string pose = rc::FittingCount (m, rc::Fitting::Door) == 0 ? "omis" : rc::PoseOf (m) == rc::Pose::Folded ? "rabattu" : "equerre";
		EXPECT_EQ (pose, c.pose);
		rc::ExpectRoomForLeaves (m, shut);
	}
	EXPECT_TRUE (rc::LeafSweep (ModelOf (With (steep, {{"vantaux", "fermes"}}))).Clash (0.0, 90.0));
	for (const char *width : {"0.8", "1", "1.5", "2.4", "2.5", "4"})
	{
		const rc::Model shut = ModelOf ({{"portail", width}, {"hauteur", "10"}, {"largeur", "10"}, {"vantaux", "fermes"}});
		const rc::LeafSweep sweep (shut);
		EXPECT_FALSE (sweep.ClashWithOther ()) << width;
		// Sous 2,45 m, les deux ne s'ouvrent pas ensemble (RM-58).
		EXPECT_EQ (sweep.PastAxis () > 0.0, std::atof (width) < 2.45) << width << " " << sweep.PastAxis ();
	}
}

// Une fenetre, un vitrage ; aucune baie de cloches n'en a. Un panneau plan ne tient pas dans une abside trop courbe.
TEST (TEST_cgarchi_romanesque_church, the_glazing_is_measured_on_the_mesh)
{
	std::set<bool> apses;
	for (const std::string &belfry : kBelfries)
		for (const sg::GrammarParameters &extra : std::vector<sg::GrammarParameters> {
		         {}, {{"fenetre", "0.15"}, {"elancement", "4"}}, {{"fenetre", "1.2"}, {"elancement", "1.5"}, {"appui", "2"}, {"ebrasement", "1.2"}, {"fenetresAbside", "1"}, {"epaisseur", "1.2"}},
		         {{"fenetreFacade", "non"}, {"travees", "2"}}, {{"abside", "2"}, {"epaisseur", "0.5"}, {"ressauts", "1"}, {"fenetresAbside", "1"}, {"fenetre", "1"}, {"elancement", "1"}, {"ebrasement", "1.1"}}})
		{
			const sg::GrammarParameters params = With (extra, {{"clocher", belfry}, {"vitrages", "oui"}});
			SCOPED_TRACE (TextOf (params));
			const rc::Model m = ModelOf (params);
			rc::ExpectApseGlazing (m, rc::OpeningsOf (m));
			const bool apse = rc::ApseGlass (m) > 0;
			apses.insert (apse);
			const auto windows = static_cast<std::size_t> (2.0 * m.values.at ("travees") + (m.choices.at ("fenetreFacade") == "oui" ? 1.0 : 0.0) + (apse ? m.values.at ("fenetresAbside") : 0.0));
			EXPECT_EQ (rc::ExpectGlazing (m, rc::OpeningsOf (m)), windows);
			const rc::ClearBays clear = rc::LookThroughBays (m);
			EXPECT_EQ (clear.glazed, windows);
			EXPECT_EQ (clear.glassLeaks, 0u);
			EXPECT_EQ (clear.stopped, 0u);
		}
	EXPECT_EQ (apses.size (), 2u);
}

TEST (TEST_cgarchi_romanesque_church, the_bells_the_floor_and_the_belfry_are_measured_on_the_mesh)
{
	for (const char *belfry : {"mur", "tour"})
		for (const sg::GrammarParameters &extra : std::vector<sg::GrammarParameters> {
		         {}, {{"baies", "1"}}, {{"baies", "3"}, {"baie", "0.5"}}, {{"baie", "0.3"}}, {{"baies", "1"}, {"baie", "2"}}})
		{
			const sg::GrammarParameters params = With (extra, {{"clocher", belfry}, {"cloches", "oui"}});
			SCOPED_TRACE (TextOf (params));
			ExpectBells (ModelOf (params));
		}
	// Tour assez large pour une poutre sous les solives.
	ExpectBells (ModelOf ({{"clocher", "tour"}, {"cloches", "oui"}, {"largeur", "8"}, {"largeurClocher", "7"}, {"epaisseur", "0.7"}, {"ressauts", "1"}}));
}

// Tirages serres sur les vantaux, les vitrages et les cloches : portail de 0,8 a 4 m, ressauts, murs minces, tour etroite ou
// large, petites et grandes fenetres. Chaque piece est tenue, a sa place, et n'entre que dans ce qui la porte.
TEST (TEST_cgarchi_romanesque_church, the_doors_glazing_and_bells_hold_and_stay_clear)
{
	std::mt19937 random (20261231u);
	const auto between = [&random] (double a, double b) { return a + (b - a) * static_cast<double> (random () % 1001u) / 1000.0; };
	std::map<std::string, std::size_t> seen;
	std::size_t refusals = 0;
	for (int i = 0; i < 180; ++i)
	{
		const std::string belfry = kBelfries[static_cast<std::size_t> (i) % 3u];
		const int orders = i / 3 % 4, openings = 1 + i / 7 % 3;
		const bool cramped = i % 9 == 3 || i % 9 == 5;   // nef etroite, travees courtes : ni rabattus, ni d'equerre
		const double portal = cramped ? between (2.0, 3.0) : i % 5 == 0 ? between (0.8, 1.3) : i % 5 == 1 ? between (2.6, 4.0) : between (0.8, 3.0);
		const double e = i % 2 == 0 || i % 4 == 1 ? std::max (0.5, orders * 0.22 + 0.1) : between (std::max (0.5, orders * 0.22 + 0.1), 1.8), slope = between (0.2, cramped ? 0.3 : 0.7);
		const double window = cramped || i % 4 == 0 ? between (0.15, 0.3) : i % 4 == 1 ? between (0.9, 1.5) : between (0.3, 0.9), ratio = between (1.0, 3.0), bell = i % 6 < 2 ? between (0.3, 0.5) : between (0.5, 1.6);
		const double span = openings * bell + (openings - 1) * 0.45, width = std::clamp (std::max (portal + 2.0 * orders * 0.22 + (cramped ? 0.6 : between (0.6, 4.0)), belfry == "aucun" ? 3.0 : span + 0.8 - 2.0 * e), 3.0, 12.0);
		const double sill = between (1.0, 2.0), height = std::max ({2.0 * portal + orders * 0.22 + 0.3, sill + ratio * window + 0.6, 3.0}) + (cramped || i % 3 == 0 ? between (0.0, 0.1) : between (0.0, 3.0));
		const int bays = cramped ? 4 : 1 + i / 5 % 4;
		const double length = std::max (5.0, bays * (2.0 * window + 0.8)) + (cramped ? 0.0 : between (0.0, 4.0));
		const sg::GrammarParameters params = {
			{"clocher", belfry}, {"portail", std::to_string (portal)}, {"ressauts", std::to_string (orders)}, {"epaisseur", std::to_string (e)}, {"pente", std::to_string (slope)},
			{"hauteur", std::to_string (std::min (height, 14.0))}, {"largeur", std::to_string (width)}, {"longueur", std::to_string (length)}, {"travees", std::to_string (bays)},
			{"fenetre", std::to_string (window)}, {"elancement", std::to_string (ratio)}, {"ebrasement", std::to_string (between (1.0, 1.6))}, {"appui", std::to_string (sill)},
			{"abside", std::to_string (between (2.0, i % 4 == 1 ? 2.1 : std::max (2.0, width - 0.7)))}, {"hauteurAbside", std::to_string (std::min (height * 0.55, 10.0))}, {"fenetresAbside", i % 3 == 0 || i % 4 == 1 ? "1" : "0"},
			{"fenetreFacade", "non"}, {"baies", std::to_string (openings)}, {"baie", std::to_string (bell)}, {"saillie", i % 4 == 0 ? "0" : "0.3"},
			{"largeurClocher", belfry == "tour" && i % 4 < 2 ? std::to_string (std::min (width + 2.0 * e, 12.0)) : "0"}, {"tympan", !cramped && i % 7 < 4 ? "oui" : "non"},
			{"charpente", i % 9 == 8 ? "non" : "oui"}, {"segments", i % 2 == 0 ? "32" : "96"}, {"vantaux", cramped || i % 5 < 3 ? "ouverts" : "fermes"}, {"vitrages", "oui"}, {"cloches", "oui"}};
		rc::Model m;
		try
		{
			m = ModelOf (params);
		}
		catch (const sg::GrammarError &e2)
		{
			EXPECT_EQ (std::string (sg::CategoryId (e2.Category ())), "contrainte") << e2.what ();
			EXPECT_EQ (RefusalOf (With (params, kUnfurnished)).message, e2.what ());
			++refusals;
			continue;
		}
		SCOPED_TRACE (TextOf (params));
		++seen["clocher " + belfry];
		const rc::FittingFaults faults = rc::FittingFaultsOf (m);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
		const rc::ClearBays clear = rc::LookThroughBays (m);
		EXPECT_EQ (clear.stopped + clear.portalStopped + clear.glassLeaks + clear.leafLeaks + clear.wayStopped, 0u)
			<< clear.stopped << " " << clear.portalStopped << " " << clear.glassLeaks << " " << clear.leafLeaks << " " << clear.wayStopped;
		EXPECT_LT (rc::CoplanarOverlap (m.pieces) - rc::CoplanarOverlap (rc::StructureOf (m).pieces), 1e-5);
		for (const rc::Piece &p : m.pieces)
			EXPECT_EQ (rc::Defect (p, 1e-6), "") << p.terminal;
		rc::ExpectGlazing (m, rc::OpeningsOf (m));
		rc::ExpectApseGlazing (m, rc::OpeningsOf (m));
		if (rc::ApseGlass (m) > 0)
			++seen["abside vitree"];
		else if (m.values.at ("fenetresAbside") > 0.0)
			++seen["abside sans vitrage"];
		if (belfry != "aucun")
			ExpectBells (m);
		else
			EXPECT_EQ (rc::FittingCount (m, rc::Fitting::Bells), 0u);
		const bool shut = m.choices.at ("vantaux") == "fermes";
		if (!shut)
			rc::ExpectRoomForLeaves (m, ModelOf (With (params, {{"vantaux", "fermes"}})));
		if (!shut && rc::FittingCount (m, rc::Fitting::Door) == 0)
		{
			++seen["vantaux omis"];
			continue;
		}
		ASSERT_GT (rc::FittingCount (m, rc::Fitting::Door), 0u);
		const rc::Pose pose = rc::PoseOf (m);
		EXPECT_EQ (pose == rc::Pose::Closed, shut);
		++seen[pose == rc::Pose::Closed ? "vantaux fermes" : pose == rc::Pose::Folded ? "vantaux rabattus" : "vantaux d'equerre"];
		rc::ExpectDoors (m, rc::PortalOf (m), pose);
	}
	std::printf ("vantaux, vitrages, cloches : %zu refus", refusals);
	for (const auto &[what, count] : seen)
		std::printf (", %s %zu", what.c_str (), count);
	std::printf ("\n");
	for (const char *what : {"clocher mur", "clocher tour", "clocher aucun", "abside vitree", "abside sans vitrage", "vantaux fermes", "vantaux rabattus", "vantaux d'equerre", "vantaux omis"})
		EXPECT_GT (seen[what], 2u) << what;
}

// Les controles voient une piece deplacee, dans chaque groupe.
TEST (TEST_cgarchi_romanesque_church, the_checks_of_doors_glazing_and_bells_see_a_displaced_piece)
{
	using rc::Fitting;
	const rc::Model open = ModelOf (Furnished ({})), shut = ModelOf (Furnished ({{"vantaux", "fermes"}})), tower = ModelOf (Furnished ({{"clocher", "tour"}}));
	for (const rc::Model *m : {&open, &shut, &tower})
	{
		EXPECT_EQ (rc::FittingFaultsOf (*m).Bad (), 0u) << rc::FittingFaultsOf (*m).Text ();
		EXPECT_GT (rc::FittingFaultsOf (*m).tested, 3000u);
	}
	const auto moved = [] (const rc::Model &m, Fitting group, Matter matter, double x, double y, double z) {
		return rc::WithFittings (m, [=] (Fitting kind, Matter of, const rc::Piece &) { return kind == group && of == matter; },
		                         [=] (rc::V3 p) { return rc::V3 {p[0] + x, p[1] + (p[1] < 0.0 ? -y : y), p[2] + z}; });
	};
	const auto faults = [&] (const rc::Model &m, Fitting group, Matter matter, double x, double y, double z) { return rc::FittingFaultsOf (moved (m, group, matter, x, y, z)); };
	const auto look = [&] (const rc::Model &m, Fitting group, Matter matter, double x, double y, double z) { return rc::LookThroughBays (moved (m, group, matter, x, y, z)); };
	// Planches et traverses dans le jambage, dans les ferrures, ou decrochees.
	EXPECT_GT (faults (shut, Fitting::Door, Matter::Timber, 0.0, 0.03, 0.0).buried, 5u);
	EXPECT_GT (faults (open, Fitting::Door, Matter::Timber, -0.04, 0.0, 0.0).buried, 5u);
	EXPECT_GT (faults (open, Fitting::Door, Matter::Timber, 0.01, 0.0, 0.0).crossed, 5u);
	EXPECT_GT (faults (open, Fitting::Door, Matter::Timber, 0.3, 0.0, 0.0).loose, 5u);
	EXPECT_GT (faults (open, Fitting::Door, Matter::Iron, 0.2, 0.0, 0.0).bared, 1u);
	EXPECT_GT (faults (open, Fitting::Door, Matter::Iron, 0.0, -0.15, 0.0).bared, 1u);
	EXPECT_GT (look (open, Fitting::Door, Matter::Timber, 0.0, -0.4, 0.0).wayStopped, 5u);
	EXPECT_GT (look (open, Fitting::Door, Matter::Timber, -0.2, -0.05, 0.0).wayStopped, 5u);
	EXPECT_EQ (look (shut, Fitting::Door, Matter::Timber, 0.0, 0.0, 0.0).leafLeaks, 0u);
	EXPECT_GT (look (shut, Fitting::Door, Matter::Timber, 0.0, 0.0, -0.1).leafLeaks, 5u);
	EXPECT_GT (look (shut, Fitting::Door, Matter::Timber, 0.0, 0.02, 0.0).leafLeaks, 5u);
	// Verre hors de ses feuillures, devant une barre, ou a cote de la fenetre.
	EXPECT_GT (faults (open, Fitting::Glazing, Matter::Glass, 0.0, 0.0, 0.05).bared, 5u);
	EXPECT_GT (faults (open, Fitting::Glazing, Matter::Glass, -0.008, -0.008, 0.0).crossed, 5u);
	EXPECT_GT (faults (open, Fitting::Glazing, Matter::Iron, 0.05, 0.0, 0.0).bared, 5u);
	EXPECT_GT (faults (open, Fitting::Glazing, Matter::Iron, 0.0, -0.5, 0.0).loose, 5u);
	EXPECT_GT (look (open, Fitting::Glazing, Matter::Glass, 0.0, 0.0, 0.1).glassLeaks, 20u);
	// Cloche contre un jambage, contre le beffroi, sans mouton, ou hors de sa baie ; plancher decroche.
	EXPECT_GT (faults (open, Fitting::Bells, Matter::Bronze, 0.0, 0.14, 0.0).tight, 5u);
	EXPECT_GT (faults (tower, Fitting::Bells, Matter::Bronze, 0.25, 0.0, 0.0).tight, 5u);
	EXPECT_GT (faults (open, Fitting::Bells, Matter::Bronze, 0.0, 0.0, -0.06).loose, 1u);
	EXPECT_GT (faults (open, Fitting::Bells, Matter::Bronze, 0.0, 0.0, 0.1).crossed, 5u);
	EXPECT_GT (faults (open, Fitting::Bells, Matter::Iron, 0.13, 0.0, 0.0).crossed, 5u);
	EXPECT_GT (faults (open, Fitting::Bells, Matter::Timber, 0.0, 0.15, 0.0).bared, 0u);
	EXPECT_GT (faults (tower, Fitting::Bells, Matter::Timber, 0.3, 0.0, 0.0).bared, 5u);
	EXPECT_GT (faults (tower, Fitting::Bells, Matter::Timber, 0.3, 0.0, 0.0).buried, 5u);
	// Les cloches sont dans leurs baies, et n'en bouchent qu'une part.
	const rc::ClearBays bays = rc::LookThroughBays (open);
	EXPECT_EQ (bays.bellBays, 2u);
	EXPECT_GT (bays.bellStopped, bays.bellRays / 8);
	EXPECT_LT (bays.bellStopped, bays.bellRays / 3);
	EXPECT_GT (look (open, Fitting::Bells, Matter::Bronze, 0.0, -0.625, -4.6).stopped, 5u);   // devant la fenetre de facade
}

TEST (TEST_cgarchi_romanesque_church, the_belfry_openings_clear_the_nave_roof)
{
	// Tour : quatre faces percees, au-dessus du faite ; le toit de la nef s'arrete
	// dans l'epaisseur de son mur est.
	const std::vector<rc::Piece> p = Derive ({{"clocher", "tour"}});
	ASSERT_EQ (p.size (), 23u + 88 + 105 + 460 + 22);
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

// --- tuiles faitieres ---

namespace
{

// Reglages extremes pour les toits : pentes, longueurs, clochers etroits et larges, sans pierre ni charpente.
std::vector<sg::GrammarParameters> RidgeSettings ()
{
	std::vector<sg::GrammarParameters> all;
	const sg::GrammarParameters small = {{"longueur", "5"}, {"travees", "1"}, {"largeur", "3"}, {"abside", "2"}, {"portail", "0.8"}, {"ressauts", "0"}, {"epaisseur", "0.5"}, {"fenetreFacade", "non"}};
	for (const std::string &belfry : kBelfries)
	{
		for (const char *slope : {"0.2", "0.32", "0.7", "1.2"})
			for (const char *stone : {"oui", "non"})
				all.push_back ({{"clocher", belfry}, {"pente", slope}, {"corniche", stone}, {"bandeaux", stone}, {"chaines", stone}, {"charpente", stone}, {"hauteurAbside", "3"}});
		all.push_back ({{"clocher", belfry}, {"longueur", "40"}, {"travees", "10"}});
		all.push_back ({{"clocher", belfry}, {"saillie", "0"}, {"epaisseur", "2"}});
		for (const char *slope : {"0.2", "1.2"})
		{
			sg::GrammarParameters params = small;
			params.insert ({{"clocher", belfry}, {"pente", slope}, {"baies", "1"}, {"baie", "0.3"}, {"hauteurAbside", "1.6"}, {"fenetresAbside", "0"}});
			all.push_back (params);
		}
	}
	for (const char *slope : {"0.2", "1.2"})
	{
		all.push_back ({{"clocher", "tour"}, {"pente", slope}, {"largeurClocher", "7.8"}, {"hauteurAbside", "3"}});
		all.push_back ({{"clocher", "mur"}, {"pente", slope}, {"largeurClocher", "7.4"}, {"baies", "3"}, {"hauteurAbside", "3"}});
	}
	return all;
}

} // namespace

// Toute arete saillante d'un toit porte ses tuiles, d'un bout a l'autre, posees dans les pans.
TEST (TEST_cgarchi_romanesque_church, every_ridge_and_hip_is_covered)
{
	for (sg::GrammarParameters params : RidgeSettings ())
	{
		const std::string belfry = params.at ("clocher");
		const rc::Model m = ModelOf (Furnished (params));
		const rc::RidgeFaults faults = rc::RidgeFaultsOf (m);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text () << TextOf (params);
		EXPECT_EQ (faults.lines, belfry == "mur" ? 2u : belfry == "tour" ? 5u : 1u) << TextOf (params);
		EXPECT_EQ (faults.caps, belfry == "tour" ? 1u : 0u);
		EXPECT_EQ (faults.hips > 0, belfry == "tour");
		EXPECT_LT (rc::CoplanarOverlap (m.pieces), 1e-3) << TextOf (params);
		for (const rc::Piece &p : m.pieces)
			if (p.terminal == rc::kRidge || (p.terminal == rc::kTurned && BoxOf (p.v).lo[2] > 6.0 && p.f.size () == 128u))
				EXPECT_EQ (rc::Defect (p, 5e-3), "") << TextOf (params);
	}
	// Le controle voit des aretes nues, des tuiles soulevees, enfoncees, glissees, ecartees du faite ou tournees.
	const rc::Model bare = ModelOf ({{"clocher", "tour"}}), gable = ModelOf (Furnished ({})), tower = ModelOf (Furnished ({{"clocher", "tour"}}));
	EXPECT_GT (rc::RidgeFaultsOf (bare).bare, 3.0);
	const auto moved = [] (const rc::Model &m, const std::function<rc::V3 (rc::V3)> &move) { return rc::RidgeFaultsOf (rc::WithRidges (m, move)); };
	for (const rc::Model *m : {&gable, &tower})
	{
		EXPECT_GT (moved (*m, [] (rc::V3 p) { p[2] += 0.04; return p; }).floating, 50u);
		EXPECT_LT (moved (*m, [] (rc::V3 p) { p[2] -= 0.06; return p; }).least, 0.03);
		EXPECT_GT (moved (*m, [] (rc::V3 p) { p[2] -= 0.12; return p; }).bare, 0.5);
		EXPECT_GT (moved (*m, [] (rc::V3 p) { p[1] += 0.2; return p; }).bare, 0.5);
		EXPECT_GT (moved (*m, [] (rc::V3 p) { p[0] -= 0.1; return p; }).buried, 5u);
		EXPECT_GT (moved (*m, [] (rc::V3 p) { p[0] += 0.1; return p; }).bare, 0.09);
	}
	EXPECT_GT (moved (tower, [] (rc::V3 p) { p[0] += 0.3 * std::fabs (p[1]); return p; }).Bad (), 0u);
	// Sans son chapeau, les bouts hauts des quatre aretiers sont ouverts ; plus longues, les tuiles de la nef se traversent.
	rc::Model open = tower;
	std::size_t first = 0;
	for (std::size_t i = 0; i < open.pieces.size (); first += open.pieces[i].f.size (), ++i)
		if (rc::IsRidgeCap (open.pieces[i], open.matters[i].front ()))
		{
			open.facets.erase (open.facets.begin () + static_cast<std::ptrdiff_t> (first), open.facets.begin () + static_cast<std::ptrdiff_t> (first + open.pieces[i].f.size ()));
			open.pieces.erase (open.pieces.begin () + static_cast<std::ptrdiff_t> (i));
			open.matters.erase (open.matters.begin () + static_cast<std::ptrdiff_t> (i));
			break;
		}
	EXPECT_GE (rc::RidgeFaultsOf (open).open, 4u);
	rc::Model twice = gable;
	for (std::size_t i = 0, at = 0; i < gable.pieces.size (); at += gable.pieces[i].f.size (), ++i)
		if (gable.pieces[i].terminal == rc::kRidge)
		{
			twice.pieces.push_back (gable.pieces[i]);
			twice.matters.push_back (gable.matters[i]);
			twice.facets.insert (twice.facets.end (), gable.facets.begin () + static_cast<std::ptrdiff_t> (at), gable.facets.begin () + static_cast<std::ptrdiff_t> (at + gable.pieces[i].f.size ()));
			break;
		}
	EXPECT_GT (rc::RidgeFaultsOf (twice).crossed, 5u);
}

// Cotes RM-64 a RM-67 : nef et clocher-mur, puis aretiers et chapeau de la tour.
TEST (TEST_cgarchi_romanesque_church, the_ridge_tiles_are_measured_on_the_mesh)
{
	const auto row = [] (const std::vector<rc::Piece> &tiles, std::size_t from, std::size_t n, double x0, double x1, double ridge, double slope) {
		const double length = (x1 - x0 - 0.03 - 0.015 * static_cast<double> (n - 1)) / static_cast<double> (n);
		EXPECT_GT (length, 0.51);
		EXPECT_LT (length, 1.05);
		for (std::size_t k = 0; k < n; ++k)
		{
			const rc::Piece &p = tiles[from + k];
			const rc::RidgeTile tile = rc::RidgeTileOf (p);
			const rc::Bounds &b = tile.whole;
			EXPECT_NEAR (b.lo[0], x0 + 0.015 + static_cast<double> (k) * (length + 0.015), 1e-5) << k;
			EXPECT_NEAR (b.hi[0] - b.lo[0], length, 1e-5);
			EXPECT_NEAR (tile.Width (), 0.34, 1e-5);       // bords releves
			EXPECT_NEAR (tile.BodyWidth (), 0.30, 1e-5);
			const double crest = std::max (0.875 - slope, 0.35);
			EXPECT_NEAR (b.hi[2], ridge + 0.17 * crest, 1e-5);
			EXPECT_NEAR (tile.body.hi[2], ridge + 0.15 * crest, 1e-5);
			EXPECT_NEAR (tile.LowLip (), 0.05, 1e-5);
			EXPECT_NEAR (tile.HighLip (), 0.05, 1e-5);
			EXPECT_EQ (p.f.size (), 60u);
		}
	};
	for (const auto &[text, slope] : std::vector<std::pair<std::string, double>> {{"0.2", 0.2}, {"0.4", 0.4}, {"1.2", 1.2}})
	{
		SCOPED_TRACE (text);
		const sg::GrammarParameters base = {{"pente", text}, {"faitieres", "oui"}, {"hauteurAbside", "3"}};
		const double ridge = 6.2 + 3.9 * slope;
		const std::vector<rc::Piece> gable = Of (Derive (With (base, {{"clocher", "mur"}})), rc::kRidge);
		ASSERT_EQ (gable.size (), 24u);
		row (gable, 0, 22, -7.0, 8.15, ridge, slope);
		row (gable, 22, 2, -8.05, -6.85, ridge + 0.35 + 2.16 + 0.25 + 1.625 * slope + 0.12, slope);
		const std::vector<rc::Piece> bare = Of (Derive (With (base, {{"clocher", "aucun"}})), rc::kRidge);
		ASSERT_EQ (bare.size (), 23u);
		row (bare, 0, 23, -8.15, 8.15, ridge, slope);

		const std::vector<rc::Piece> all = Derive (With (base, {{"clocher", "tour"}})), tower = Of (all, rc::kRidge);
		// Demi-cote de la pyramide 2,425 m ; une tuile par rang de 1/3 m le long de la pente.
		const double half = 2.425, foot = std::sqrt (2.0) * half - 0.015, hip = slope / std::sqrt (2.0), apex = ridge + 0.35 + 2.16 + 0.25 + 0.15 + half * slope;
		const auto n = static_cast<std::size_t> (std::lround (3.0 * half * std::sqrt (1.0 + slope * slope)));
		ASSERT_EQ (tower.size (), 23u + 4 * n);
		row (tower, 0, 23, -7.9, 8.15, ridge, slope);
		const double pans = hip / std::sqrt (1.0 + hip * hip), secant = std::sqrt (1.0 + hip * hip);
		for (std::size_t k = 0; k < 4 * n; ++k)
		{
			const rc::Piece &p = tower[23 + k];
			EXPECT_EQ (p.f.size (), 28u);
			ASSERT_EQ (p.v.size (), 16u);
			const auto along = [&] (const rc::V3 &v) { return std::hypot (v[0] + 7.9 + 2.125, v[1]); };
			const double top = k % n == 0 ? 0.12 : foot * static_cast<double> (k % n) / static_cast<double> (n) - 0.06, end = foot * static_cast<double> (k % n + 1) / static_cast<double> (n);
			// Le dessous, au huitieme de la demi-largeur sous l'arete, compte d'equerre avec elle.
			EXPECT_NEAR (along (p.v[0]), top - 0.0125 * hip / secant, 1e-5) << k;
			EXPECT_NEAR (p.v[0][2], apex - hip * top - 0.0125 / secant, 1e-5) << k;
			EXPECT_NEAR (rc::Length (rc::Sub (p.v[1], p.v[7])), 0.20, 1e-5) << k;
			// Un bout coupe d'aplomb est dans les plans des deux egouts.
			const bool cut = k % n == n - 1;
			for (std::size_t i = 8; i < 16; ++i)
			{
				const double out = std::max (std::fabs (p.v[i][0] + 7.9 + 2.125), std::fabs (p.v[i][1]));
				if (cut)
					EXPECT_NEAR (out, half - 0.015 / std::sqrt (2.0), 1e-5) << k;
			}
			if (!cut)
			{
				EXPECT_NEAR (along (p.v[8]), end - 0.01625 * hip / secant, 1e-5) << k;
				EXPECT_NEAR (rc::Length (rc::Sub (p.v[9], p.v[15])), 0.26, 1e-5) << k;
			}
			// Hauteur du sommet au-dessus de l'arete, d'equerre avec elle.
			const double crest = std::max (0.875 - pans, 0.35);
			EXPECT_NEAR (rc::Length (rc::Sub (p.v[4], p.v[0])), 0.10 * (crest + 0.125), 1e-5) << k;
		}
		const std::vector<rc::Piece> turned = Of (all, rc::kTurned);
		const rc::Piece &cap = turned.back ();   // apres les colonnettes
		EXPECT_NEAR (BoxOf (cap.v).hi[0] + 7.9 + 2.125, 0.24, 1e-5);
		EXPECT_NEAR (BoxOf (cap.v).lo[2], apex - 0.24 * slope - 0.02, 1e-5);
		EXPECT_NEAR (BoxOf (cap.v).hi[2], apex + 0.10 * std::max (0.875 - pans, 0.35) + 0.08, 1e-5);
		// Bord du chapeau : 0,02 m au-dessus de la crete des aretiers, a son aplomb.
		const double crest = std::max (0.875 - pans, 0.35);
		EXPECT_NEAR (BoxWhere (cap, [&] (const rc::V3 &v) { return std::hypot (v[0] + 7.9 + 2.125, v[1]) > 0.2399; }).hi[2], apex - hip * 0.24 + 0.13 * crest + 0.02, 1e-5);
		EXPECT_EQ (cap.f.size (), 128u);
	}
}

// Les autres pieces sont les memes, a la meme place, avec et sans tuiles faitieres.
TEST (TEST_cgarchi_romanesque_church, the_ridge_tiles_only_add_their_pieces)
{
	for (const std::string &belfry : kBelfries)
		for (const sg::GrammarParameters &extra : std::vector<sg::GrammarParameters> {{}, kBare, {{"charpente", "non"}}, {{"materiaux", "non"}, {"pente", "0.8"}, {"hauteurAbside", "3"}}})
		{
			const sg::GrammarParameters params = With (extra, {{"clocher", belfry}});
			const rc::Model with = ModelOf (Furnished (params)), without = ModelOf (Furnished (With (params, {{"faitieres", "non"}})));
			std::vector<rc::Piece> others;
			for (std::size_t i = 0; i < with.pieces.size (); ++i)
				if (!rc::IsRidgePiece (with.pieces[i], with.matters[i].front ()))
					others.push_back (with.pieces[i]);
			EXPECT_EQ (with.pieces.size () - others.size (), rc::RidgeCount (with));
			EXPECT_GT (rc::RidgeCount (with), 0u);
			ASSERT_EQ (others.size (), without.pieces.size ()) << belfry << " " << TextOf (extra);
			for (std::size_t i = 0; i < others.size (); ++i)
				EXPECT_TRUE (others[i].terminal == without.pieces[i].terminal && others[i].v == without.pieces[i].v && others[i].f == without.pieces[i].f) << i;
		}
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
		{{}, "charpente", "non", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, rc::kTimber)); }, 88, 0},
		{{{"faitieres", "oui"}}, "faitieres", "non", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, rc::kRidge)); }, 24, 0},
		{{}, "corniche", "non", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, rc::kCorbel)); }, 16, 0},
		{{}, "bandeaux", "non", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, rc::kMoulding)); }, 46 + 39, 46},
		{{}, "encadrements", "non", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, rc::kVoussoir) + CountOf (p, rc::kJambStone)); }, 318, 0},
		{{}, "chaines", "non", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, rc::kQuoin)); }, 28, 0},
		{{}, "colonnettes", "non", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, rc::kCapital)); }, 4, 0},
		{{}, "tympan", "non", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, rc::kLintel) + CountOf (p, rc::kTympanum)); }, 2, 0},
		{{{"vantaux", "ouverts"}}, "vantaux", "fermes", [&] (const Pieces &p) { return BoxOf (Of (p, rc::kPanel).at (0).v).lo[0]; }, -7.0 + 0.084, -7.0 - 0.079},
		{{{"vitrages", "oui"}}, "vitrages", "non", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, rc::kPanel)); }, 24, 0},
		{{{"cloches", "oui"}}, "cloches", "non", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, rc::kTurned)); }, 8 + 4, 8},
		{{}, "chevet", "carre", [&] (const Pieces &p) { return hi (p[kApse], 0); }, 7.9 + 3.15, 7.9 + 4.5},
		{{}, "marches", "2", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, rc::kCourse)); }, 6, 6 + 2},
		{{{"clocher", "tour"}}, "fleche", "pierre", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, "roman.pyramide")); }, 1, 0},
		{{}, "contrefortsAngle", "oui", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, "roman.boite")); }, 10, 12},
		{{}, "pignonPortail", "oui", [&] (const Pieces &p) { return static_cast<double> (CountOf (p, rc::kArcading)); }, 0, 1},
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
		{{{"pignonPortail", "oui"}, {"portail", "1.2"}, {"ressauts", "3"}}, "pignonPortail", "trop petit pour ses ressauts"},
		{{{"pignonPortail", "oui"}, {"portail", "2.7"}, {"hauteur", "12"}, {"fenetreFacade", "non"}}, "pignonPortail", "plus large que la facade"},
		{{{"pignonPortail", "oui"}, {"portail", "2.45"}, {"fenetreFacade", "non"}}, "pignonPortail", "plus haut que la facade"},
		{{{"marches", "2"}, {"hauteurAbside", "2.2"}, {"fenetresAbside", "0"}}, "marches", "trop basse au-dessus de son sol"},
		{{{"marches", "3"}, {"hauteurAbside", "2.8"}, {"elancement", "3.4"}, {"fenetreFacade", "non"}}, "marches", "trop pres de son sol"},
		{{{"travees", "10"}, {"longueur", "20"}, {"saillie", "0"}, {"pente", "0.2"}, {"epaisseur", "0.5"}, {"ressauts", "1"}, {"fenetre", "1.2"}, {"elancement", "1"}, {"ebrasement", "1.5"}, {"appui", "4.3"}, {"fenetresAbside", "0"}}, "fenetre", "prise dans l'appui d'une ferme"},
		{{{"portail", "2.4"}}, "fenetreFacade", "prise dans le faitage ou les pannes"},
		{{{"largeur", "3"}, {"epaisseur", "0.5"}, {"hauteur", "3"}, {"pente", "0.2"}, {"ressauts", "0"}, {"fenetreFacade", "non"}, {"abside", "2"}, {"hauteurAbside", "1.5"}, {"fenetresAbside", "0"}, {"appui", "1"}, {"portail", "1.5"}}, "portail", "pris dans le faitage ou les pannes"},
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
		// Les refus dus a la charpente cessent avec elle.
		if (&c >= &cases[cases.size () - 3])
		{
			sg::GrammarParameters bare = c.params;
			bare["charpente"] = "non";
			EXPECT_EQ (RefusalOf (bare).message, "") << c.motif;
			const rc::Model free = rc::ModelOf (Unconstrained (), Unfurnished (c.params));
			EXPECT_GT (rc::NearBays (free, ShellOf (free), kRefusedReach, 0.02, 1), 0u) << c.motif << " : refus sans bois pres d'une baie";
		}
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
namespace
{

struct DomainCase
{
	Church::Settings settings;
	std::string what;
};

std::vector<DomainCase> DomainCases ()
{
	std::vector<DomainCase> cases;
	for (int belfry = 0; belfry < 3; ++belfry)
	{
		Church::Settings base;
		base.belfry = belfry;
		for (const Church::FloatRange &r : Church::FloatRanges ())
			for (const float value : {r.min, r.max})
			{
				Church::Settings s = base;
				s.*r.field = value;
				cases.push_back ({s, r.name});
			}
		for (const Church::IntRange &r : Church::IntRanges ())
			for (const int value : {r.min, r.max})
			{
				Church::Settings s = base;
				s.*r.field = value;
				cases.push_back ({s, r.name});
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
		s.roofFraming = i % 4 == 3 ? 1 : 0;
		s.cornices = i % 5 == 4 ? 1 : i % 5 == 3 ? 2 : 0;
		s.sanctuary = i % 2;
		s.spire = i / 2 % 3;
		s.cornerButtresses = i % 4 == 2 ? 1 : 0;
		s.gabledPortal = i / 4 % 3 == 0 ? 0 : 1;
		s.stringCourses = i % 7 == 6 ? 1 : 0;
		s.openingSurrounds = i % 6 == 5 ? 1 : 0;
		s.quoins = i % 11 == 10 ? 1 : 0;
		s.portalColumns = i % 9 == 8 ? 1 : 0;
		s.tympanum = i % 8 == 6 ? 1 : i % 8 == 3 ? 2 : 0;
		s.doorLeaves = i % 10 == 9 ? 2 : i % 3 == 1 ? 1 : 0;
		s.glazing = i % 13 == 12 ? 1 : 0;
		s.bells = i % 12 == 11 ? 1 : 0;
		s.ridgeTiles = i % 14 == 13 ? 1 : 0;
		cases.push_back ({s, "tirage " + std::to_string (i)});
	}
	return cases;
}

} // namespace

// Le balayage est partage en tests independants ; ensemble, ils jugent chaque cas une fois.
constexpr std::size_t kDomainParts = 4;

class RomanesqueChurchDomain : public testing::TestWithParam<std::size_t>
{
};

// Dessous du bout des chevrons de la nef, a 0,40 m du mur : l'egout.
double EavesOf (const Church::Settings &s) { return s.wallHeight - 0.4 * s.roofSlope - 0.12 * std::sqrt (1.0 + s.roofSlope * s.roofSlope); }

TEST_P (RomanesqueChurchDomain, every_setting_gives_a_closed_mesh_or_a_named_constraint)
{
	std::size_t meshes = 0, refusals = 0, framed = 0, decorated = 0, framings = 0, bonded = 0, columned = 0, closed = 0, open = 0, omitted = 0, glazed = 0, rung = 0, tiled = 0, sheltered = 0;
	// Sans contrefort, les angles de la nef portent des chaines.
	const auto judgeQuoins = [&] (Church::Settings s, const std::string &what) {
		s.buttressProjection = 0.f;
		s.quoins = 0;
		s.doorLeaves = 2;
		s.glazing = s.bells = s.ridgeTiles = 1;
		const rc::Model m = ModelOf (cgarchi::RomanesqueChurchGrammarParameters (s));
		bonded += CountOf (m.pieces, rc::kQuoin) > 0 ? 1 : 0;
		const rc::DecorFaults decor = rc::DecorFaultsOf (m, true);
		EXPECT_EQ (decor.Bad (), 0u) << decor.Text () << "\n" << what;
		EXPECT_EQ (rc::LookThroughBays (m, EavesOf (s)).stopped, 0u) << what;
		EXPECT_LT (rc::CoplanarOverlap (m.pieces), 1e-2) << what;
		for (const rc::Piece &p : m.pieces)
			EXPECT_EQ (rc::Defect (p, 1e-6), "") << p.terminal << "\n" << what;
	};
	const auto judge = [&] (const Church::Settings &s, const std::string &what) {
		const sg::GrammarParameters params = cgarchi::RomanesqueChurchGrammarParameters (s);
		std::string text = what;
		for (const auto &[name, value] : params)
			text += " " + name + "=" + value;
		rc::Model full;
		try
		{
			full = ModelOf (params);
		}
		catch (const sg::GrammarError &e)
		{
			EXPECT_STREQ (sg::CategoryId (e.Category ()), "contrainte") << e.what () << "\n" << text;
			++refusals;
			// Ni le decor, ni les tuiles faitieres, les vantaux, les vitrages ou les cloches ne sont la cause d'un refus.
			sg::GrammarParameters bare = params;
			for (const sg::GrammarParameters *off : {&kBare, &kUnfurnished})
				for (const auto &[name, value] : *off)
					bare[name] = value;
			EXPECT_EQ (RefusalOf (bare).message, e.what ()) << text;
			return;
		}
		++meshes;
		framed += s.roofFraming == 0 ? 1 : 0;
		for (const rc::Piece &p : full.pieces)
			EXPECT_EQ (rc::Defect (p, 1e-6), "") << p.terminal << "\n" << text;
		EXPECT_LT (rc::CoplanarOverlap (full.pieces), 1e-2) << text;
		const rc::FittingFaults fittings = rc::FittingFaultsOf (full);
		EXPECT_EQ (fittings.Bad (), 0u) << fittings.Text () << "\n" << text;
		if (s.ridgeTiles == 0)
		{
			rc::RidgeFaults ridges = rc::RidgeFaultsOf (full);
			// A moins de 0,25 m sous le faite du toit de la nef, celui du sanctuaire carre n'a pas de tuiles faitieres (RM-75).
			const double ridge = s.wallHeight + (s.width / 2.0 + s.wallThickness) * s.roofSlope, gable = s.length / 2.0 + s.wallThickness;
			const std::vector<std::array<rc::V3, 2>> lines = rc::RidgeLines (full);
			const auto covered = [&] (const std::array<rc::V3, 2> &l) { return s.sanctuary == 0 && std::min (l[0][0], l[1][0]) > gable - 1e-3 && l[0][2] + 0.25 > ridge; };
			const bool under = std::any_of (lines.begin (), lines.end (), covered);
			// Les autres aretes restent couvertes.
			ASSERT_EQ (lines.size (), ridges.bareOf.size ());
			ridges.bare = 0.0;
			for (std::size_t k = 0; k < lines.size (); ++k)
				if (!covered (lines[k]))
					ridges.bare = std::max (ridges.bare, ridges.bareOf[k]);
			sheltered += under ? 1 : 0;
			EXPECT_EQ (ridges.Bad (), 0u) << ridges.Text () << "\n" << text;
			EXPECT_EQ (ridges.lines, (s.belfry == 0 ? 2u : s.belfry == 1 ? std::array<unsigned, 3> {1, 5, 2}[static_cast<std::size_t> (s.spire)] : 1u) + (s.sanctuary == 0 ? 1u : 0u)) << text;
			++tiled;
		}
		else
			EXPECT_EQ (rc::RidgeCount (full), 0u) << text;
		const rc::Model m = rc::StructureOf (full);
		const rc::TimberFaults faults = rc::FaultsOf (m, ShellOf (m));
		EXPECT_EQ (faults.tested == 0, s.roofFraming == 1) << text;
		EXPECT_EQ (faults.Bad (), 0u) << faults.above << " " << faults.outside << " " << faults.bared << " " << faults.low << "\n" << text;
		if (s.roofFraming == 0)
		{
			EXPECT_EQ (rc::NearBays (m, ShellOf (m), kKeptReach, 0.1), 0u) << text;
			EXPECT_EQ (rc::Unsupported (m), std::vector<std::size_t> ()) << text;
		}
		// Sous un toit raide, l'egout descend devant le cintre des fenetres de la nef : les rayons qui partent au-dessus de lui, et eux seuls.
		const rc::ClearBays clear = rc::LookThroughBays (full, EavesOf (s));
		EXPECT_EQ (clear.stopped, 0u) << text;
		EXPECT_EQ (clear.portalStopped, 0u) << text;
		EXPECT_EQ (clear.wayStopped, 0u) << text;
		EXPECT_EQ (clear.leafLeaks, 0u) << text;
		EXPECT_EQ (clear.glassLeaks, 0u) << text;
		const bool belfry = s.belfry < 2, doors = rc::FittingCount (full, rc::Fitting::Door) > 0;
		EXPECT_EQ (clear.glazed, s.glazing == 1 ? 0u : clear.bays - clear.bellBays - (s.sanctuary == 0 || rc::ApseGlass (full) > 0 ? 0u : static_cast<unsigned> (s.apseWindows))) << text;
		EXPECT_EQ (clear.bellBays, s.belfry == 2 ? 0u : static_cast<unsigned> (s.bellOpenings) * (s.belfry == 1 ? 4u : 1u)) << text;
		EXPECT_EQ (clear.bellStopped > 0, s.belfry == 0 && s.bells == 0) << text;   // dans la tour, elles sont loin des baies
		EXPECT_EQ (rc::FittingCount (full, rc::Fitting::Bells) > 0, belfry && s.bells == 0) << text;
		if (s.glazing == 0)
			rc::ExpectApseGlazing (full, rc::OpeningsOf (full));
		EXPECT_TRUE (s.doorLeaves == 0 || doors == (s.doorLeaves == 1)) << text;
		if (s.doorLeaves == 0)
			rc::ExpectRoomForLeaves (full, ModelOf (With (params, {{"vantaux", "fermes"}})));
		open += s.doorLeaves == 0 && doors ? 1 : 0;
		omitted += s.doorLeaves == 0 && !doors ? 1 : 0;
		glazed += clear.glazed > 0 ? 1 : 0;
		rung += rc::FittingCount (full, rc::Fitting::Bells) > 0 ? 1 : 0;
		EXPECT_EQ (clear.tympanumLeaks, 0u) << text;
		const rc::PortalFaults portal = rc::PortalFaultsOf (m);
		EXPECT_EQ (portal.Bad (), 0u) << portal.Text () << "\n" << text;
		EXPECT_EQ (CountOf (m.pieces, rc::kCapital), s.portalColumns == 0 ? 2u * static_cast<unsigned> (s.portalOrders) : 0u) << text;
		EXPECT_GE (clear.headroom, std::min (1.9, 2.0 * s.portalWidth) - 1e-5) << text;
		columned += CountOf (m.pieces, rc::kCapital) > 0 ? 1 : 0;
		closed += CountOf (m.pieces, rc::kTympanum);
		framings += s.openingSurrounds == 0 && clear.unframed < clear.bays ? 1 : 0;
		if (s.cornices == 0 || s.stringCourses == 0 || s.openingSurrounds == 0 || s.quoins == 0)
		{
			const rc::DecorFaults decor = rc::DecorFaultsOf (m, true);
			decorated += decor.pieces > 0 ? 1 : 0;
			EXPECT_EQ (decor.Bad (), 0u) << decor.Text () << "\n" << text;
		}
		if (meshes % 3 == 1)
			judgeQuoins (s, "sans contrefort, " + text);
	};

	const std::vector<DomainCase> cases = DomainCases ();
	for (std::size_t i = 0; i < cases.size (); ++i)
		if (i / 4 % kDomainParts == GetParam ())
			judge (cases[i].settings, cases[i].what);
	RecordProperty ("meshes", static_cast<int> (meshes));
	RecordProperty ("refusals", static_cast<int> (refusals));
	std::printf ("balayage : %zu maillages, dont %zu avec charpente, %zu avec decor, %zu avec des encadrements, %zu avec des colonnettes et %zu avec un tympan, %zu refus\n", meshes, framed, decorated, framings, columned, closed, refusals);
	std::printf ("  vantaux ouverts %zu, omis %zu ; modeles vitres %zu ; avec cloches %zu ; avec faitieres %zu, dont %zu au sanctuaire abrite\n", open, omitted, glazed, rung, tiled, sheltered);
	EXPECT_GT (tiled, 37u);
	EXPECT_GT (open, 25u);
	EXPECT_GT (glazed, 37u);
	EXPECT_GT (rung, 25u);
	EXPECT_GT (meshes, 37u);
	EXPECT_GT (decorated, 37u);
	EXPECT_GT (framings, 37u);
	EXPECT_GT (bonded, 25u);
	EXPECT_GT (framed, 37u);
	EXPECT_GT (columned, 37u);
	EXPECT_GT (closed, 37u);
	EXPECT_GT (refusals, 37u);
}

INSTANTIATE_TEST_SUITE_P (TEST_cgarchi_romanesque_church, RomanesqueChurchDomain, testing::Range (std::size_t {0}, kDomainParts));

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
	// Bois : fil le long de X par defaut, ou une seule direction non nulle.
	const std::string timber = "roman.bois {\n section = polygone u [0, 1, 1, 0] h [0, 0, 1, 1] m\n debut = 0 m\n";
	EXPECT_EQ (refusal (timber + " fin = 1 m\n}"), "");
	EXPECT_EQ (refusal (timber + " fin = 1 m\n fil = polygone u [1] h [-2] ratio\n}"), "");
	EXPECT_NE (refusal (timber + " fin = 0 m\n}").find ("debut >= fin"), std::string::npos);
	EXPECT_NE (refusal (timber + " fin = 1 m\n fil = polygone u [0] h [0] ratio\n}").find ("une seule direction non nulle"), std::string::npos);
	EXPECT_NE (refusal (timber + " fin = 1 m\n fil = polygone u [1, 0] h [0, 1] ratio\n}").find ("une seule direction non nulle"), std::string::npos);
	// Dalle d'arcature : au moins 1 mm de saillie.
	const std::string slab = "roman.arcature(\"sud\", \"pierre_taillee\") {\n position = 0 m\n contour = polygone u [0, 1, 1, 0] h [0, 0, 1, 1] m\n saillie = ";
	EXPECT_EQ (refusal (slab + "0.001 m\n}"), "");
	EXPECT_NE (refusal (slab + "0.0009 m\n}").find ("saillie de moins de 1 mm"), std::string::npos);
	// Tuile faitiere : arete non verticale, pans en pente, profil croissant dans l'arete.
	const auto tile = [] (const std::string &end, const std::string &pans, const std::string &u, const std::string &h, const std::string &more = "") {
		return "roman.faitiere {\n x0 = 0 m\n y0 = 0 m\n z0 = 0 m\n" + end + " pans = " + pans + " ratio\n profil = polygone u [" + u + "] h [" + h + "] m\n" + more + "}";
	};
	const std::string flat = " x1 = 1 m\n y1 = 0 m\n z1 = 0 m\n";
	EXPECT_EQ (refusal (tile (flat, "0.4", "0, 1", "0.1, 0.2")), "");
	EXPECT_EQ (refusal (tile (" x1 = 1 m\n y1 = -1 m\n z1 = -0.5 m\n", "0.4", "0, 1.5", "0.1, 0.1", " onglet = 1 1\n")), "");
	EXPECT_NE (refusal (tile (" x1 = 0 m\n y1 = 0 m\n z1 = 1 m\n", "0.4", "0, 1", "0.1, 0.1")).find ("arete verticale ou nulle"), std::string::npos);
	EXPECT_NE (refusal (tile (flat, "0", "0, 1", "0.1, 0.1")).find ("pans = 0"), std::string::npos);
	EXPECT_NE (refusal (tile (flat, "0.4", "0", "0.1")).find ("au moins deux points"), std::string::npos);
	for (const auto &[u, h] : {std::pair {"0, 0", "0.1, 0.1"}, {"0, 1.1", "0.1, 0.1"}, {"-0.1, 1", "0.1, 0.1"}, {"0, 1", "0.1, 0"}})
		EXPECT_NE (refusal (tile (flat, "0.4", u, h)).find ("distances croissantes"), std::string::npos) << u;
	EXPECT_NE (refusal (tile (flat, "0.4", "0, 1", "0.1, 0.1", " onglet = 2 1\n")).find ("onglet = 2"), std::string::npos);
	// Moulure droite, modillon de l'abside, anneau.
	const std::string profile = " section = polygone u [0, 0.1, 0.1, 0] h [0, 0.1, 0.2, 0.2] m\n", run = profile + " position = 0 m\n debut = 0 m\n fin = ";
	for (const char *face : {"nord", "sud", "est", "ouest"})
		EXPECT_EQ (refusal ("roman.moulure(\"" + std::string (face) + "\", \"pierre_taillee\") {\n" + run + "1 m\n ongletDebut = 1 1\n ongletFin = -1 1\n}"), "") << face;
	EXPECT_NE (refusal ("roman.moulure(\"haut\", \"pierre_taillee\") {\n" + run + "1 m\n}").find ("face \"haut\" inconnue"), std::string::npos);
	EXPECT_NE (refusal ("roman.moulure(\"sud\", \"marbre\") {\n" + run + "1 m\n}").find ("matiere \"marbre\" inconnue"), std::string::npos);
	EXPECT_NE (refusal ("roman.moulure(\"sud\", \"pierre_taillee\") {\n" + run + "0 m\n}").find ("longueur nulle ou negative"), std::string::npos);
	EXPECT_NE (refusal ("roman.moulure(\"sud\", \"pierre_taillee\") {\n" + run + "0.15 m\n ongletDebut = -1 1\n ongletFin = -1 1\n}").find ("longueur nulle ou negative"), std::string::npos);
	EXPECT_NE (refusal ("roman.moulure(\"sud\", \"pierre_taillee\") {\n" + run + "1 m\n ongletFin = 2 1\n}").find ("ongletFin = 2"), std::string::npos);
	const std::string corbel = "roman.corbeau(\"pierre_taillee\") {\n section = polygone u [1, 1.2, 1] h [0, 1, 1] m\n centre = 0 m\n azimut = 30 deg\n largeur = ";
	EXPECT_EQ (refusal (corbel + "0.2 m\n}"), "");
	EXPECT_NE (refusal (corbel + "0 m\n}").find ("largeur = 0"), std::string::npos);
	const auto ring = [] (const std::string &u, const std::string &h) {
		return "roman.anneau(\"pierre_taillee\") {\n section = polygone u [" + u + "] h [" + h + "] m\n centre = 0 m\n segments = 32 1\n}";
	};
	EXPECT_EQ (refusal (ring ("1, 1.2, 1", "0, 1, 1")), "");
	EXPECT_EQ (refusal (ring ("1, 1.2, 1", "1, 1, 0")), "");   // section dans l'autre sens
	EXPECT_NE (refusal (ring ("0, 1.2, 1", "0, 1, 1")).find ("section qui touche l'axe"), std::string::npos);
	// Claveau, pierre de jambage, pierre d'angle.
	const auto stone = [] (const std::string &terminal, const std::string &face, const std::string &values) {
		return "roman." + terminal + "(" + (face.empty () ? "" : "\"" + face + "\", ") + "\"pierre_taillee\") {\n" + values + "}";
	};
	const std::string inApse = " centre = 1 m\n azimut = 30 deg\n prise = 0.05 m\n";
	const auto voussoir = [] (const std::string &rank, const std::string &joint) {
		return " position = 3 m\n axe = 0 m\n naissance = 1 m\n rayon = 0.5 m\n hauteur = 0.2 m\n rang = " + rank + " 1\n nombre = 9 1\n joint = " + joint +
		       " m\n saillie = 0.02 m\n segments = 32 1\n";
	};
	const auto jamb = [] (const std::string &length, const std::string &head) {
		return " position = 3 m\n bord = 0.5 m\n longueur = " + length + " m\n pied = 0 m\n tete = " + head + " m\n saillie = 0.02 m\n";
	};
	for (const char *face : {"nord", "sud", "est", "ouest"})
	{
		EXPECT_EQ (refusal (stone ("claveau", face, voussoir ("8", "0.015"))), "") << face;
		EXPECT_EQ (refusal (stone ("piedroit", face, jamb ("-0.2", "1"))), "") << face;
	}
	EXPECT_EQ (refusal (stone ("claveau", "abside", voussoir ("0", "0.015") + inApse)), "");
	EXPECT_EQ (refusal (stone ("piedroit", "abside", jamb ("0.2", "1") + inApse)), "");
	EXPECT_NE (refusal (stone ("claveau", "sud", voussoir ("9", "0.015"))).find ("rang = 9"), std::string::npos);
	EXPECT_NE (refusal (stone ("claveau", "sud", voussoir ("0", "0.4"))).find ("moins large que son joint"), std::string::npos);
	// Corde de l'extrados sous la clef de l'intrados ; claveau qui deborde du cylindre de l'abside.
	const auto shaped = [] (const std::string &count, const std::string &radius, const std::string &height) {
		return " position = 3 m\n axe = 0 m\n naissance = 1 m\n rayon = " + radius + " m\n hauteur = " + height + " m\n rang = 0 1\n nombre = " + count +
		       " 1\n joint = 0.015 m\n saillie = 0.02 m\n segments = 32 1\n";
	};
	EXPECT_EQ (refusal (stone ("claveau", "sud", shaped ("3", "0.5", "0.1"))), "");
	EXPECT_EQ (refusal (stone ("claveau", "sud", shaped ("5", "0.5", "0.05"))), "");
	for (const auto &[count, height] : {std::pair {"1", "0.2"}, {"3", "0.05"}, {"2", "0.15"}})
		EXPECT_NE (refusal (stone ("claveau", "sud", shaped (count, "0.5", height))).find ("claveau dont l'extrados coupe le jour"), std::string::npos) << count;
	EXPECT_EQ (refusal (stone ("claveau", "abside", shaped ("9", "2.6", "0.3") + inApse)), "");
	for (const char *radius : {"2.7", "3.5"})
		EXPECT_NE (refusal (stone ("claveau", "abside", shaped ("9", radius, "0.3") + inApse)).find ("plus large que l'abside"), std::string::npos) << radius;
	// Arc brise : nombre pair de claveaux, ecart positif.
	const auto pointed = [&] (const std::string &count, const std::string &offset) { return shaped (count, "0.5", "0.2") + " ecart = " + offset + " m\n"; };
	EXPECT_EQ (refusal (stone ("claveau", "sud", pointed ("8", "0.3"))), "");
	EXPECT_EQ (refusal (stone ("claveau", "abside", pointed ("8", "0.3") + inApse)), "");
	EXPECT_EQ (refusal (stone ("claveau", "sud", pointed ("9", "0"))), "");
	EXPECT_NE (refusal (stone ("claveau", "sud", pointed ("9", "0.3"))).find ("nombre impair de claveaux"), std::string::npos);
	EXPECT_NE (refusal (stone ("claveau", "sud", pointed ("8", "-0.3"))).find ("ecart = -0.3"), std::string::npos);
	EXPECT_NE (refusal (stone ("claveau", "haut", voussoir ("0", "0.015"))).find ("face \"haut\" inconnue"), std::string::npos);
	EXPECT_NE (refusal (stone ("claveau", "sud", voussoir ("0", "0.015") + inApse)).find ("ne valent que pour l'abside"), std::string::npos);
	EXPECT_NE (refusal (stone ("claveau", "abside", voussoir ("0", "0.015"))).find ("sans centre, azimut et prise"), std::string::npos);
	EXPECT_NE (refusal (stone ("piedroit", "abside", jamb ("3", "1") + inApse)).find ("plus large que l'abside"), std::string::npos);
	EXPECT_NE (refusal (stone ("piedroit", "abside", jamb ("0.2", "1") + " centre = 1 m\n azimut = 0 deg\n prise = 4 m\n")).find ("prise plus grande que le rayon"), std::string::npos);
	EXPECT_NE (refusal (stone ("piedroit", "sud", jamb ("0", "1"))).find ("pierre sans face"), std::string::npos);
	EXPECT_NE (refusal (stone ("piedroit", "sud", jamb ("0.2", "0"))).find ("pierre sans face"), std::string::npos);
	const auto quoin = [] (const std::string &way, const std::string &head) {
		return " x = 1 m\n y = 1 m\n sensX = " + way + " 1\n sensY = 1 1\n longueurX = 0.6 m\n longueurY = 0.3 m\n pied = 0 m\n tete = " + head + " m\n saillie = 0.02 m\n";
	};
	EXPECT_EQ (refusal (stone ("harpe", "", quoin ("-1", "0.4"))), "");
	EXPECT_NE (refusal (stone ("harpe", "", quoin ("0", "0.4"))).find ("sensX et sensY valent 1 ou -1"), std::string::npos);
	EXPECT_NE (refusal (stone ("harpe", "", quoin ("1", "0"))).find ("pied >= tete"), std::string::npos);
	// Portail : archivolte, linteau, tympan, assise, base ou fut, chapiteau.
	const std::string place = " position = 0 m\n axe = 0 m\n naissance = 2 m\n";
	const auto roll = [&] (const std::string &radii) {
		return place + " section = polygone u [" + radii + "] h [0, 0, 0.2, 0.2] m\n segments = 32 1\n";
	};
	const auto beam = [&] (const std::string &crown, const std::string &ends, const std::string &rest) {
		return place + " rayon = 1 m\n milieu = " + crown + " m\n about = " + ends + " m\n encastrement = 0.1 m\n profondeur = 0.1 m\n epaisseur = 0.2 m\n" + rest;
	};
	const std::string arc = " segments = 32 1\n";
	for (const char *face : {"nord", "sud", "est", "ouest"})
	{
		EXPECT_EQ (refusal (stone ("archivolte", face, roll ("1, 1.2, 1.2, 1"))), "") << face;
		EXPECT_EQ (refusal (stone ("linteau", face, beam ("0.4", "0.3", ""))), "") << face;
		EXPECT_EQ (refusal (stone ("tympan", face, beam ("0.4", "0.3", arc))), "") << face;
	}
	EXPECT_EQ (refusal (stone ("linteau", "sud", beam ("0.3", "0.3", ""))), "");   // dessus plat
	EXPECT_EQ (refusal (stone ("tympan", "sud", beam ("0.3", "0.3", arc))), "");
	EXPECT_EQ (refusal (stone ("archivolte", "sud", roll ("1, 1.2, 1.2, 1") + " ecart = 0.5 m\n")), "");
	EXPECT_NE (refusal (stone ("archivolte", "sud", roll ("1, 1.2, 1.2, 1") + " ecart = -0.5 m\n")).find ("ecart = -0.5"), std::string::npos);
	EXPECT_NE (refusal (stone ("archivolte", "sud", roll ("0, 1.2, 1.2, 0"))).find ("section qui touche l'axe"), std::string::npos);
	for (const char *terminal : {"archivolte", "linteau", "tympan"})
	{
		const std::string values = std::string (terminal) == "archivolte" ? roll ("1, 1.2, 1.2, 1") : beam ("0.4", "0.3", std::string (terminal) == "tympan" ? arc : "");
		EXPECT_NE (refusal (stone (terminal, "abside", values)), "") << terminal;
		EXPECT_NE (refusal (stone (terminal, "haut", values)).find ("face \"haut\" inconnue"), std::string::npos) << terminal;
	}
	EXPECT_NE (refusal (stone ("linteau", "sud", beam ("0.3", "0.4", ""))).find ("about <= milieu < rayon attendu"), std::string::npos);
	EXPECT_NE (refusal (stone ("tympan", "sud", beam ("1", "0.4", arc))).find ("about <= milieu < rayon attendu"), std::string::npos);
	EXPECT_NE (refusal (stone ("linteau", "sud", beam ("0.9", "0.05", ""))).find ("sans epaisseur a son about"), std::string::npos);
	const auto course = [] (const std::string &above, const std::string &levels) {
		return " dessous = polygone u [0, 1, 1, 0] h [0, 0, 1, 1] m\n dessus = polygone " + above + " m\n" + levels;
	};
	const std::string wider = "u [-0.1, 1.1, 1.1, -0.1] h [-0.1, -0.1, 1.1, 1.1]";
	EXPECT_EQ (refusal (stone ("assise", "", course (wider, " pied = 0 m\n arete = 0.1 m\n tete = 0.2 m\n"))), "");
	EXPECT_EQ (refusal (stone ("assise", "", course (wider, " pied = 0 m\n tete = 0.2 m\n"))), "");
	EXPECT_NE (refusal (stone ("assise", "", course (wider, " pied = 0 m\n arete = 0.3 m\n tete = 0.2 m\n"))).find ("pied < arete <= tete attendu"), std::string::npos);
	EXPECT_NE (refusal (stone ("assise", "", course ("u [0, 1, 1] h [0, 0, 1]", " pied = 0 m\n tete = 0.2 m\n"))).find ("nombres de sommets differents"), std::string::npos);
	EXPECT_NE (refusal (stone ("assise", "", course ("u [0, 0, 1, 1] h [0, 1, 1, 0]", " pied = 0 m\n tete = 0.2 m\n"))).find ("de sens contraires"), std::string::npos);
	// Le meme carre, decale d'un quart et d'un demi-tour.
	for (const char *turned : {"u [1, 1, 0, 0] h [0, 1, 1, 0]", "u [1, 0, 0, 1] h [1, 1, 0, 0]"})
		EXPECT_NE (refusal (stone ("assise", "", course (turned, " pied = 0 m\n tete = 0.2 m\n"))).find ("non parallele a celle de dessous"), std::string::npos) << turned;
	std::string many = "u [0", heights = "] h [0";
	for (int k = 1; k <= 256; ++k)
	{
		many += ", " + std::to_string (k);
		heights += ", " + std::to_string (k * k);
	}
	EXPECT_NE (refusal (stone ("assise", "", " dessous = polygone " + many + heights + "] m\n dessus = polygone " + many + heights + "] m\n pied = 0 m\n tete = 0.2 m\n"))
	               .find ("contour de plus de 256 sommets"), std::string::npos);
	EXPECT_EQ (refusal (stone ("tournee", "", " section = polygone u [0, 1, 1, 0] h [0, 0, 1, 1] m\n x = 2 m\n y = -3 m\n segments = 16 1\n")), "");
	EXPECT_NE (refusal (stone ("tournee", "", " section = polygone u [-1, 1, 1, -1] h [0, 0, 1, 1] m\n x = 2 m\n y = -3 m\n segments = 16 1\n")), "");
	const auto capital = [] (const std::string &radii, const std::string &heights, const std::string &die) {
		return " x = 2 m\n y = 3 m\n astragale = polygone u [" + radii + "] h [" + heights + "] m\n demiCote = 0.2 m\n de = " + die + " m\n tete = 0.5 m\n segments = 16 1\n";
	};
	EXPECT_EQ (refusal (stone ("chapiteau", "", capital ("0.1, 0.12, 0.1", "0, 0.01, 0.02", "0.4"))), "");
	EXPECT_NE (refusal (stone ("chapiteau", "", capital ("0.1, 0.12, 0.1", "0, 0.02, 0.02", "0.4"))).find ("cotes croissantes attendus"), std::string::npos);
	EXPECT_NE (refusal (stone ("chapiteau", "", capital ("0.1, 0.12, 0.1", "0, 0.01, 0.02", "0.5"))).find ("astragale < de < tete attendu"), std::string::npos);
	EXPECT_NE (refusal (stone ("chapiteau", "", capital ("0.1, 0.12, 0.2", "0, 0.01, 0.02", "0.4"))).find ("ne s'evase pas"), std::string::npos);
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
	ASSERT_EQ (shapes.size (), 4u);
	EXPECT_STREQ (shapes[0].id, "shape.romanesque.church");
	EXPECT_STREQ (shapes[0].name, "Romanesque Church");
	EXPECT_STREQ (shapes[0].category, "romanesque");
	std::unique_ptr<IParameterized> made = shapes[0].make ();
	auto *church = dynamic_cast<Church *> (made.get ());
	ASSERT_NE (church, nullptr);
	EXPECT_EQ (church->GetName (), "Romanesque Church");
	EXPECT_EQ (church->LastError (), "");
	EXPECT_EQ (church->PieceCount (), 738u);
	EXPECT_EQ (church->GetMesh ()->GetNFaces (), 26168u);

	// Comptes de l'eglise des cotes de cette suite.
	church->SetSettings (rc::RoundSettings (Church::Settings ()));
	church->Regenerate ();
	EXPECT_EQ (church->PieceCount (), 107u + 105 + 318 + 28 + 22 + 24 + 36 + 24 + 6);
	// Decor : 94 modillons et deux tablettes a cinq cotes, 41 prismes a quatre cotes, et deux anneaux de
	// cinq cotes sur les 48 facettes de l'abside. Encadrements et chaines : 28 equerres, 150 pierres de
	// jambage, et 168 claveaux dont l'intrados suit les facettes des cintres.
	std::size_t arches = 0;
	for (const rc::Piece &p : Derive ({}))
		arches += p.terminal == rc::kVoussoir ? p.f.size () : 0;
	EXPECT_EQ (arches, 3360u);
	// Portail, faces : quatre socles, bases, futs et chapiteaux, deux impostes, deux archivoltes, linteau et tympan.
	std::map<std::string, std::size_t> portal;
	std::size_t portalFaces = 0;
	for (const rc::Piece &p : Derive ({}))
		if (rc::IsPortalPiece (p.terminal))
		{
			portal[p.terminal] += p.f.size ();
			portalFaces += p.f.size ();
		}
	EXPECT_EQ (portal, (std::map<std::string, std::size_t> {{rc::kCourse, 4 * 12 + 2 * 56}, {rc::kTurned, 4 * (288 + 64)}, {rc::kCapital, 4 * 188},
	                                                    {rc::kArchivolt, 2 * (2 * 15 * 24 + 26)}, {rc::kLintel, 16}, {rc::kTympanum, 84}}));
	// Vantaux, vitrages, cloches, faces par groupe et par matiere : panneaux droits, yeux des pentures, verres dont le cintre
	// a 24 facettes, cloches et battants tournes en 32 et 16 cotes.
	const rc::Model furnished = ModelOf (Furnished ({}));
	const std::vector<rc::Fitting> kinds = rc::FittingsOf (furnished);
	std::map<std::string, std::size_t> fittings;
	std::size_t fittingFaces = 0;
	for (std::size_t i = 0; i < kinds.size (); ++i)
		if (kinds[i] != rc::Fitting::Structure)
		{
			fittings[std::to_string (static_cast<int> (kinds[i])) + " " + cgarchi::romanesque::MatterName (furnished.matters[i].front ())] += furnished.pieces[i].f.size ();
			fittingFaces += furnished.pieces[i].f.size ();
		}
	EXPECT_EQ (fittings, (std::map<std::string, std::size_t> {{"1 bois", 20 * 12}, {"1 fer", 12 * 12 + 4 * 64}, {"2 verre", 12 * 104}, {"2 fer", 12 * 12}, {"3 bois", 2 * 12}, {"3 bronze", 2 * 14 * 64}, {"3 fer", 2 * 6 * 32}}));
	EXPECT_EQ (church->GetMesh ()->GetNFaces (), 7222u + 88 * 12 + 62 * 16 + 41 * 12 + 2 * (5 * 96 + 6) + 28 * 20 + 150 * 12 + arches + portalFaces + 24 * 60 + fittingFaces);

	// Defauts de la forme : ceux de la grammaire, tous ecrits.
	church->SetSettings (Church::Settings ());
	church->Regenerate ();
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
		if (p.GetName () == "Spire")
			continue;   // sans tour, sans effet
		if (p.GetType () == Parameter::FLOAT)
			p.SetFloat (p.GetName () == "Belfry width" ? 4.f : p.GetFloat () * 0.95f);
		else
			p.SetInt (p.GetName () == "Gabled portal" ? 0 : p.GetInt () == 1 ? 2 : p.GetInt () == 0 ? 1 : p.GetInt () == 96 ? 64 : p.GetInt () - 1);
		changed.Regenerate ();
		EXPECT_EQ (changed.LastError (), "") << p.GetName ();
		EXPECT_NE (changed.GetMesh ()->GetVertices (), reference) << p.GetName ();
	}

	Church::Settings s;
	s.belfry = 1;
	std::set<std::vector<float>> spires;
	for (s.spire = 0; s.spire < 3; ++s.spire)
	{
		church.SetSettings (s);
		church.Regenerate ();
		EXPECT_EQ (church.LastError (), "") << s.spire;
		spires.insert (church.GetMesh ()->GetVertices ());
	}
	EXPECT_EQ (spires.size (), 3u);

	s = Church::Settings ();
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
		// Sans contrefort, plus d'arceaux a la corniche, moins de bandeaux, et des chaines aux angles de la nef.
		EXPECT_EQ (church.PieceCount (), step == 0 ? 756u : 738u) << step;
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
