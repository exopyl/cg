// Petite eglise rurale du Beauvaisis : les defauts de la grammaire romanesque-church/v2
// (src/cgarchi/docs/regional_churches_plan.md, lot R1b).
//
//   sanctuaire carre voute, sol releve, corniche beauvaisine, contreforts de facade, corbeaux du linteau,
//   fleche de pierre ou batiere, portail sous pignon : cotes lues sur le maillage ;
//   chaque variante : pieces fermees, aucun recouvrement visible, baies libres, decor et portail tenus ;
//   cle `profondeur` de roman.sol.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <string>
#include <vector>

#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_roman.h>

#include "romanesque_decor_checks.h"
#include "romanesque_fitting_checks.h"
#include "romanesque_mesh_checks.h"
#include "romanesque_ridge_checks.h"
#include "romanesque_sanctuary_checks.h"
#include "romanesque_timber_checks.h"

namespace sg = cgarchi::shape_grammar;
namespace rc = romanesque_checks;
using cgarchi::romanesque::Matter;

namespace
{

rc::Model Church (const sg::GrammarParameters &params = {}) { return rc::ModelOf (sg::RomanesqueChurchGrammar (), params); }

// Variantes jugees ensemble.
const std::vector<sg::GrammarParameters> &Variants ()
{
	static const std::vector<sg::GrammarParameters> all = {
	    {},
	    {{"chevet", "rond"}},
	    {{"corniche", "modillons"}},
	    {{"corniche", "non"}, {"chaines", "non"}, {"bandeaux", "non"}},
	    {{"saillie", "0"}},
	    {{"fenetresAbside", "0"}, {"marches", "3"}},
	    {{"fenetresAbside", "1"}, {"marches", "1"}},
	    {{"fenetresAbside", "2"}, {"marches", "0"}},
	    {{"pignonPortail", "oui"}},
	    {{"pignonPortail", "oui"}, {"saillie", "0"}, {"ressauts", "1"}},
	    {{"clocher", "tour"}},
	    {{"clocher", "tour"}, {"fleche", "batiere"}},
	    {{"clocher", "tour"}, {"fleche", "pavillon"}},
	    {{"clocher", "tour"}, {"pignonPortail", "oui"}},
	    {{"clocher", "tour"}, {"pignonPortail", "oui"}, {"fleche", "batiere"}},
	    {{"clocher", "aucun"}, {"tympan", "nu"}},
	    {{"abside", "5"}, {"hauteurAbside", "3.2"}, {"pente", "0.49"}, {"travees", "3"}},
	    {{"segments", "32"}, {"vantaux", "fermes"}}};
	return all;
}

std::string Text (const sg::GrammarParameters &params)
{
	std::string text = "reglages";
	for (const auto &[name, value] : params)
		text += " " + name + "=" + value;
	return text;
}

// Boites des pieces retenues par `keep`.
template <class Keep>
std::vector<rc::Bounds> Boxes (const rc::Model &m, Keep keep)
{
	std::vector<rc::Bounds> boxes;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		if (keep (m.pieces[i], m.matters[i].front ()))
			boxes.push_back (rc::BoundsOf (m.pieces[i]));
	return boxes;
}

std::size_t Count (const rc::Model &m, const std::string &terminal)
{
	return Boxes (m, [&] (const rc::Piece &p, Matter) { return p.terminal == terminal; }).size ();
}

std::size_t Faces (const rc::Model &m)
{
	std::size_t faces = 0;
	for (const rc::Piece &p : m.pieces)
		faces += p.f.size ();
	return faces;
}

double Value (const rc::Model &m, const char *name) { return m.values.at (name); }

// Nu exterieur de la facade de la nef.
double Front (const rc::Model &m) { return -Value (m, "longueur") / 2.0 - Value (m, "epaisseur"); }

// Corniche du mur sud de la nef, lue au-dessus de 4,8 m : saillie hors du mur ; corbeaux de chaque travee, d'ouest en est ; dalles
// d'arcature ; tablette, avec le bas et le haut de sa face verticale.
struct Cornice
{
	double                               projection = 0.0;
	std::vector<std::vector<rc::Bounds>> bays;
	std::vector<rc::Bounds>              slabs, tablets;
	double                               faceLow = 1e9, faceHigh = -1e9;

	static double Axis (const rc::Bounds &b) { return (b.lo[0] + b.hi[0]) / 2.0; }
};

Cornice CorniceOf (const rc::Model &m)
{
	const double wall = -Value (m, "largeur") / 2.0 - Value (m, "epaisseur"), end = -Front (m);
	const double count = Value (m, "travees"), bay = Value (m, "longueur") / count;
	Cornice cornice;
	cornice.bays.resize (static_cast<std::size_t> (count));
	for (const rc::Piece &p : m.pieces)
	{
		const rc::Bounds b = rc::BoundsOf (p);
		if ((p.terminal != rc::kMoulding && p.terminal != rc::kArcading) || b.hi[2] < 4.8 || b.hi[2] > Value (m, "hauteur") || b.hi[1] > wall + 1e-3 || b.hi[0] > end + 1e-3)
			continue;
		cornice.projection = std::max (cornice.projection, wall - b.lo[1]);
		if (p.terminal == rc::kArcading)
			cornice.slabs.push_back (b);
		else if (b.hi[0] - b.lo[0] < 0.3)
			cornice.bays[static_cast<std::size_t> (std::clamp (std::floor (Cornice::Axis (b) / bay + count / 2.0), 0.0, count - 1.0))].push_back (b);
		else
		{
			cornice.tablets.push_back (b);
			for (const rc::V3 &v : p.v)
				if (v[1] < b.lo[1] + 1e-4)
				{
					cornice.faceLow = std::min (cornice.faceLow, v[2]);
					cornice.faceHigh = std::max (cornice.faceHigh, v[2]);
				}
		}
	}
	for (std::vector<rc::Bounds> &corbels : cornice.bays)
		std::sort (corbels.begin (), corbels.end (), [] (const rc::Bounds &a, const rc::Bounds &b) { return a.lo[0] < b.lo[0]; });
	return cornice;
}

// Couronnement de la tour : hauteur au-dessus du dernier lit de ses murs, cote, matieres au-dessus de ce lit.
struct Crown
{
	double           height = 0.0, side = 0.0;
	std::set<Matter> matters;
};

Crown CrownOf (const rc::Model &m)
{
	double foot = -1e9;
	Crown  crown;
	// Murs nord et sud de la tour : dessus horizontal, aussi longs que son cote.
	for (const rc::Bounds &b : Boxes (m, [] (const rc::Piece &p, Matter) { return p.terminal == "roman.mur"; }))
		if (b.hi[0] < Front (m) + 1e-3 && b.hi[0] - b.lo[0] > Value (m, "epaisseur") + 0.1)
		{
			foot = std::max (foot, b.hi[2]);
			crown.side = std::max (crown.side, 2.0 * std::max (std::fabs (b.lo[1]), std::fabs (b.hi[1])));
		}
	double top = foot;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		if (const rc::Bounds b = rc::BoundsOf (m.pieces[i]); b.hi[2] > foot + 0.05)
		{
			top = std::max (top, b.hi[2]);
			crown.matters.insert (m.matters[i].begin (), m.matters[i].end ());
		}
	crown.height = top - foot;
	return crown;
}

// Corbeaux sous les bouts du linteau : moulures logees dans le passage du portail.
std::vector<rc::Bounds> LintelCorbels (const rc::Model &m)
{
	const double front = Front (m), half = Value (m, "portail") / 2.0;
	return Boxes (m, [&] (const rc::Piece &p, Matter) {
		const rc::Bounds b = rc::BoundsOf (p);
		return p.terminal == rc::kMoulding && b.lo[0] > front && b.hi[0] < front + Value (m, "epaisseur") && b.lo[1] > -half - 1e-3 && b.hi[1] < half + 1e-3 && b.hi[2] < 2.0 * Value (m, "portail");
	});
}

// Une dalle seule ; `east` : cles ajoutees.
rc::Piece Ground (const std::string &east, const std::string &end = "5")
{
	const auto grammar = sg::LoadRomanGrammar ("grammar essai/v2\nuses roman\naxiom A\nA --> roman.sol {\n ouest = -5 m\n est = " + end + " m\n demiLargeur = 3 m\n rayon = 2 m\n centre = 4 m\n" + east +
	                                           " tourOuest = -5 m\n demiTour = 3 m\n epaisseur = 0.2 m\n segments = 64 1\n}\n", "essai.grammar");
	sg::MeshSink sink;
	sg::Derive (sg::Instantiate (grammar, {}), sink);
	const sg::MeshPart &p = sink.Parts ().at (0);
	return rc::PieceOf (p.terminal, sink.Vertices (), p.firstVertex, p.vertexCount, sink.Faces (), p.firstFace, p.faceCount);
}

} // namespace

TEST (TEST_cgarchi_romanesque_church_beauvaisis, every_variant_is_closed_and_open_where_it_should_be)
{
	for (const sg::GrammarParameters &params : Variants ())
	{
		SCOPED_TRACE (Text (params));
		const rc::Model m = Church (params);
		for (const rc::Piece &p : m.pieces)
			EXPECT_EQ (rc::Defect (p), "") << p.terminal;
		EXPECT_LT (rc::CoplanarOverlap (m.pieces), 1e-2);
		const rc::Model bare = rc::StructureOf (m);
		const rc::DecorFaults decor = rc::DecorFaultsOf (bare, true);
		EXPECT_EQ (decor.Bad (), 0u) << decor.Text ();
		const rc::PortalFaults portal = rc::PortalFaultsOf (bare);
		EXPECT_EQ (portal.Bad (), 0u) << portal.Text ();
		const rc::RidgeFaults ridges = rc::RidgeFaultsOf (m);
		EXPECT_EQ (ridges.Bad (), 0u) << ridges.Text ();
		const rc::ClearBays clear = rc::LookThroughBays (m);
		EXPECT_EQ (clear.stopped + clear.portalStopped + clear.wayStopped + clear.leafLeaks + clear.glassLeaks + clear.tympanumLeaks, 0u);
		EXPECT_EQ (clear.unframed, 0u);
		EXPECT_GE (clear.headroom, 1.9 - 1e-5);
		EXPECT_LE (Faces (m), 45000u);
	}
	const rc::Model byDefault = Church ();
	EXPECT_EQ (byDefault.pieces.size (), 738u);
	EXPECT_EQ (Faces (byDefault), 26168u);
}

// Salle de 4,5 m de cote, sous un berceau de meme largeur ; une fenetre par mur ; rien de l'abside.
TEST (TEST_cgarchi_romanesque_church_beauvaisis, the_square_sanctuary_is_measured_on_the_mesh)
{
	const rc::Model m = Church ();
	const double side = Value (m, "abside"), wall = Value (m, "epaisseur"), gable = -Front (m);
	double east = -1e9, half = 0.0;
	for (const rc::Bounds &b : Boxes (m, [] (const rc::Piece &p, Matter) { return p.terminal == "roman.mur"; }))
		if (b.hi[0] > east)
		{
			east = b.hi[0];
			half = b.hi[1];
		}
	EXPECT_NEAR (east - gable, side + wall, 0.01);
	EXPECT_NEAR (half, side / 2.0 + wall, 0.01);
	EXPECT_EQ (Count (m, "roman.abside") + Count (m, "roman.couronnement") + Count (m, rc::kRing) + Count (m, rc::kCorbel), 0u);
	EXPECT_EQ (Count (Church ({{"chevet", "rond"}}), "roman.abside"), 1u);

	// Le berceau, seul prisme d'enduit : longueur, et hauteur de sa clef dans l'axe.
	std::size_t vaults = 0;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		if (m.pieces[i].terminal != "roman.prisme" || m.matters[i].front () != Matter::Plaster)
			continue;
		++vaults;
		const rc::Bounds b = rc::BoundsOf (m.pieces[i]);
		double crown = 1e9;
		for (const rc::V3 &v : m.pieces[i].v)
			crown = std::fabs (v[1]) < 1e-3 ? std::min (crown, v[2]) : crown;
		EXPECT_NEAR (b.hi[0] - b.lo[0], side, 1e-5);
		EXPECT_NEAR (crown, Value (m, "hauteurAbside") + side / 2.0, 1e-5);
	}
	EXPECT_EQ (vaults, 1u);

	for (int count = 0; count <= 3; ++count)
	{
		const rc::Model windowed = Church ({{"fenetresAbside", std::to_string (count)}});
		int behind = 0;
		for (const rc::Opening &o : rc::OpeningsOf (windowed))
			behind += o.foot[0] > gable + 0.1 ? 1 : 0;
		EXPECT_EQ (behind, count);
	}
}

TEST (TEST_cgarchi_romanesque_church_beauvaisis, the_sanctuary_floor_is_measured_on_the_mesh)
{
	for (const bool square : {true, false})
		for (int steps = 1; steps <= 3; ++steps)
		{
			const sg::GrammarParameters params = {{"marches", std::to_string (steps)}, {"chevet", square ? "carre" : "rond"}};
			SCOPED_TRACE (Text (params));
			const rc::Model m = Church (params);
			const double gable = -Front (m), half = Value (m, "abside") / 2.0;
			const rc::SanctuaryFloor f = rc::SanctuaryFloorOf (m, Value (m, "longueur") / 2.0 - 2.0, gable, gable + half * (square ? 2.0 : 1.0), half,
			                                                   [=] (double x, double y) { return square || std::hypot (x - gable, y) < half * 0.99; });
			ASSERT_EQ (f.rises.size (), static_cast<std::size_t> (steps));
			for (const double rise : f.rises)
				EXPECT_NEAR (rise, 0.16, 1e-5);
			for (const double tread : f.treads)
				EXPECT_NEAR (tread, 0.32, 3e-3);
			EXPECT_NEAR (f.level, 0.16 * steps, 1e-5);
			EXPECT_GT (f.tested, 1000u);
			EXPECT_EQ (f.low, 0u);
			EXPECT_EQ (rc::PavingPieces (m), static_cast<std::size_t> (steps));
		}
	EXPECT_EQ (rc::PavingPieces (Church ({{"marches", "0"}})), 0u);
}

// Rapports de Francastel, la hauteur d'un corbeau, 0,25 m, pour unite : arcature 1,45, tablette et saillie totale 0,85, entraxe 3,2, ajuste
// a la travee : de 0,70 a 0,90 m. Dans chaque travee, des corbeaux d'un contrefort a l'autre, sans lacune, et une dalle par intervalle.
TEST (TEST_cgarchi_romanesque_church_beauvaisis, the_cornice_is_measured_on_the_mesh)
{
	const rc::Model m = Church ();
	const Cornice cornice = CorniceOf (m);
	const double  wall = -Value (m, "largeur") / 2.0 - Value (m, "epaisseur");
	constexpr double k = 0.25, buttress = 0.6;
	EXPECT_NEAR (cornice.projection, 0.85 * k, 1e-4);
	ASSERT_EQ (cornice.tablets.size (), 1u);
	const double shelf = cornice.tablets[0].lo[2];
	EXPECT_NEAR (cornice.faceHigh - shelf, 0.85 * k, 1e-4);
	EXPECT_NEAR (cornice.faceLow - shelf, 0.04, 1e-4);            // chanfrein
	EXPECT_NEAR (wall - cornice.tablets[0].lo[1], 0.85 * k, 1e-4);
	std::size_t intervals = 0;
	for (std::size_t i = 0; i < cornice.bays.size (); ++i)
	{
		const std::vector<rc::Bounds> &corbels = cornice.bays[i];
		SCOPED_TRACE (i);
		const double bay = Value (m, "longueur") / Value (m, "travees"), from = i == 0 ? Front (m) + buttress : (i - Value (m, "travees") / 2.0) * bay + buttress / 2.0,
		             to = i + 1 == cornice.bays.size () ? -Front (m) - buttress : (i + 1.0 - Value (m, "travees") / 2.0) * bay - buttress / 2.0;
		ASSERT_GE (corbels.size (), 2u);
		EXPECT_NEAR (corbels.front ().lo[0], from, 1e-4);
		EXPECT_NEAR (corbels.back ().hi[0], to, 1e-4);
		for (std::size_t j = 0; j < corbels.size (); ++j)
		{
			EXPECT_NEAR (corbels[j].hi[2] - corbels[j].lo[2], k, 1e-4);
			EXPECT_NEAR (wall - corbels[j].lo[1], 0.17, 1e-4);
			EXPECT_NEAR (corbels[j].hi[2], shelf - 1.45 * k, 1e-4);
			if (j == 0)
				continue;
			++intervals;
			EXPECT_GE (Cornice::Axis (corbels[j]) - Cornice::Axis (corbels[j - 1]), 0.70);
			EXPECT_LE (Cornice::Axis (corbels[j]) - Cornice::Axis (corbels[j - 1]), 0.90);
		}
	}
	EXPECT_EQ (cornice.slabs.size (), intervals);
	for (const rc::Bounds &slab : cornice.slabs)
	{
		EXPECT_NEAR (slab.hi[2], shelf, 1e-4);
		EXPECT_NEAR (slab.hi[2] - slab.lo[2], 1.45 * k, 1e-4);
		EXPECT_NEAR (wall - slab.lo[1], 0.14, 1e-4);
	}

	// Modillons seuls : plus serres, et aucune arcature.
	const rc::Model corbels = Church ({{"corniche", "modillons"}});
	EXPECT_EQ (Count (corbels, rc::kArcading), 0u);
	const Cornice plain = CorniceOf (corbels);
	EXPECT_NEAR (plain.projection, 0.2125, 1e-4);
	for (std::size_t i = 0; i < plain.bays.size (); ++i)
	{
		ASSERT_GT (plain.bays[i].size (), 2u) << i;
		for (std::size_t j = 1; j < plain.bays[i].size (); ++j)
			EXPECT_NEAR (Cornice::Axis (plain.bays[i][j]) - Cornice::Axis (plain.bays[i][j - 1]), 0.6, 0.06) << i;
	}
}

TEST (TEST_cgarchi_romanesque_church_beauvaisis, the_tower_crowns_are_measured_on_the_mesh)
{
	const Crown stone = CrownOf (Church ({{"clocher", "tour"}}));
	EXPECT_EQ (stone.matters, std::set<Matter> {Matter::CutStone});
	EXPECT_NEAR (stone.height / stone.side, 0.9, 1e-4);

	const Crown pavilion = CrownOf (Church ({{"clocher", "tour"}, {"fleche", "pavillon"}}));
	EXPECT_EQ (pavilion.matters.count (Matter::Tile), 1u);
	EXPECT_LT (pavilion.height / pavilion.side, 0.5);

	// Batiere : le faite va d'un pignon a l'autre, d'ouest en est.
	const rc::Model saddle = Church ({{"clocher", "tour"}, {"fleche", "batiere"}});
	const double side = CrownOf (saddle).side;
	EXPECT_EQ (CrownOf (saddle).matters.count (Matter::Tile), 1u);
	rc::Bounds roof;
	double highest = -1e9;
	for (const rc::Bounds &b : Boxes (saddle, [] (const rc::Piece &p, Matter matter) { return p.terminal == "roman.prisme" && matter == Matter::Tile; }))
		if (b.hi[2] > highest)
		{
			highest = b.hi[2];
			roof = b;
		}
	EXPECT_NEAR (roof.hi[0] - roof.lo[0], side + 0.5, 1e-4);
	EXPECT_NEAR (roof.hi[1] - roof.lo[1], side + 0.6, 1e-4);

	// Sans tour, le reglage ne change rien.
	const rc::Model plain = Church (), other = Church ({{"fleche", "batiere"}});
	ASSERT_EQ (plain.pieces.size (), other.pieces.size ());
	for (std::size_t i = 0; i < other.pieces.size (); ++i)
		EXPECT_EQ (plain.pieces[i].v, other.pieces[i].v) << i;
}

// Deux sur la facade, aux angles, de la saillie des autres ; aucun contre une tour.
TEST (TEST_cgarchi_romanesque_church_beauvaisis, the_corner_buttresses_stand_in_right_angles)
{
	const auto front = [] (const sg::GrammarParameters &params) {
		const rc::Model m = Church (params);
		return Boxes (m, [&] (const rc::Piece &p, Matter) { return p.terminal == "roman.boite" && std::fabs (rc::BoundsOf (p).hi[0] - Front (m)) < 1e-5; });
	};
	const std::vector<rc::Bounds> corners = front ({});
	ASSERT_EQ (corners.size (), 2u);
	for (const rc::Bounds &b : corners)
	{
		EXPECT_NEAR (b.hi[0] - b.lo[0], 0.3, 1e-5);
		EXPECT_NEAR (std::max (std::fabs (b.lo[1]), std::fabs (b.hi[1])), 3.9, 1e-5);
		EXPECT_NEAR (b.hi[1] - b.lo[1], 0.6, 1e-5);
	}
	EXPECT_EQ (front ({{"contrefortsAngle", "non"}}).size (), 0u);
	EXPECT_EQ (front ({{"saillie", "0"}}).size (), 0u);
	EXPECT_EQ (front ({{"clocher", "tour"}, {"largeurClocher", "7.8"}}).size (), 0u);
	// Un avant-corps qui les atteindrait les fait omettre ; plus etroit, il les laisse.
	const sg::GrammarParameters gabled = {{"pignonPortail", "oui"}, {"fenetreFacade", "non"}, {"hauteur", "8"}};
	sg::GrammarParameters narrow = gabled, wide = gabled;
	narrow["portail"] = "2.1";
	wide["portail"] = "2.3";
	EXPECT_EQ (front (narrow).size (), 2u);
	EXPECT_EQ (front (wide).size (), 0u);
	EXPECT_LT (rc::CoplanarOverlap (Church (wide).pieces), 1e-2);
}

// Deux corbeaux sous les bouts du linteau, au-dessus de 1,90 m de passage libre ; plus bas, ils manquent avant lui.
TEST (TEST_cgarchi_romanesque_church_beauvaisis, the_lintel_rests_on_two_corbels)
{
	const rc::Model m = Church ();
	const std::vector<rc::Bounds> corbels = LintelCorbels (m), lintels = Boxes (m, [] (const rc::Piece &p, Matter) { return p.terminal == rc::kLintel; });
	ASSERT_EQ (corbels.size (), 2u);
	ASSERT_EQ (lintels.size (), 1u);
	for (const rc::Bounds &b : corbels)
	{
		EXPECT_NEAR (b.hi[2], lintels[0].lo[2], 1e-5);
		EXPECT_NEAR (b.hi[2] - b.lo[2], 0.2, 1e-5);
		EXPECT_NEAR (b.hi[1] - b.lo[1], 0.1, 1e-5);
		EXPECT_GE (b.lo[2], 1.9 - 1e-5);
	}
	EXPECT_EQ (LintelCorbels (Church ({{"tympan", "nu"}})).size (), 0u);
	EXPECT_EQ (Count (Church ({{"tympan", "nu"}}), rc::kLintel), 1u);
	const rc::Model low = Church ({{"portail", "1.35"}});   // linteau a 2,025 m
	EXPECT_EQ (Count (low, rc::kLintel), 1u);
	EXPECT_EQ (LintelCorbels (low).size (), 0u);
	EXPECT_GE (rc::LookThroughBays (low).headroom, 1.9);
}

// Rapports de Villers-Saint-Paul : trois passages de large, 3,08 de haut ; la fenetre de facade est au-dessus.
TEST (TEST_cgarchi_romanesque_church_beauvaisis, the_gabled_portal_keeps_its_ratios)
{
	const auto slabs = [] (const rc::Model &m) {
		return Boxes (m, [&] (const rc::Piece &p, Matter) { return p.terminal == rc::kArcading && rc::BoundsOf (p).hi[0] < Front (m) + 1e-3; });
	};
	for (const char *portal : {"1.3", "1.5", "1.7"})
	{
		const rc::Model m = Church ({{"pignonPortail", "oui"}, {"portail", portal}, {"hauteur", "7"}});
		const double way = Value (m, "portail");
		const std::vector<rc::Bounds> gable = slabs (m);
		ASSERT_EQ (gable.size (), 1u) << portal;
		EXPECT_NEAR ((gable[0].hi[1] - gable[0].lo[1]) / way, 3.0, 0.02);
		EXPECT_NEAR (gable[0].hi[2] / way, 3.08, 0.02);
		EXPECT_NEAR (gable[0].lo[2], 0.0, 1e-5);
		// Rampants a 42 degres, du haut des bords au sommet.
		double shoulder = 0.0;
		for (const rc::Piece &p : m.pieces)
			if (p.terminal == rc::kArcading && rc::BoundsOf (p).hi[0] < Front (m) + 1e-3)
				for (const rc::V3 &v : p.v)
					shoulder = v[1] > gable[0].hi[1] - 1e-4 ? std::max (shoulder, v[2]) : shoulder;
		EXPECT_NEAR ((gable[0].hi[2] - shoulder) / gable[0].hi[1], 0.9, 0.01);
		std::size_t above = 0;
		for (const rc::Opening &o : rc::OpeningsOf (m))
			if (o.out[0] < -0.5 && o.foot[2] < Value (m, "hauteur"))
			{
				++above;
				EXPECT_GT (o.foot[2], gable[0].hi[2] + 0.2);
			}
		EXPECT_EQ (above, 1u);
	}
	EXPECT_EQ (slabs (Church ()).size (), 0u);
}

// `profondeur` : le chevet de la dalle est un rectangle, de demi-largeur `rayon`, jusqu'a `centre` + `profondeur`.
TEST (TEST_cgarchi_romanesque_church_beauvaisis, a_slab_may_end_in_a_rectangle)
{
	const rc::Piece round = Ground (""), square = Ground (" profondeur = 6 m\n");
	EXPECT_EQ (rc::Defect (round), "");
	EXPECT_EQ (rc::Defect (square), "");
	EXPECT_NEAR (rc::BoundsOf (square).hi[0], 10.0, 1e-5);
	EXPECT_NEAR (rc::BoundsOf (round).hi[0], 6.0, 1e-2);
	double edge = 0.0;
	for (const rc::V3 &v : square.v)
		edge = v[0] > 9.9 ? std::max (edge, v[1]) : edge;
	EXPECT_NEAR (edge, 2.0, 1e-5);
	EXPECT_THROW (Ground (" profondeur = 0.5 m\n"), sg::GrammarError);   // en deca de la dalle
	// Le bout de la dalle au-dela de `rayon` : admis pour un rectangle, qui le deborde encore, refuse pour un demi-disque.
	EXPECT_EQ (rc::Defect (Ground (" profondeur = 6 m\n", "6.5")), "");
	EXPECT_NEAR (rc::BoundsOf (Ground (" profondeur = 6 m\n", "6.5")).hi[0], 10.0, 1e-5);
	EXPECT_THROW (Ground ("", "6.5"), sg::GrammarError);
}
