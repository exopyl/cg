// Voutes gothiques : gothic_vault.h seul, puis dans l'eglise gothic-church/v2.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/gothic_vault.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_gothic.h>
#include <cgarchi/shape_grammar_roman.h>

#include "gothic_vault_checks.h"

namespace
{

namespace sg = cgarchi::shape_grammar;
namespace gc = gothic_checks;
using namespace cgarchi::gothic;
using gc::Model;
using gc::Piece;
using gc::V3;

const sg::GrammarParameters kSlender = {{"elancement", "2.5"}, {"travee", "0.583"}, {"basCote", "0.583"}, {"chapiteau", "0.25"},
                                        {"triforium", "0.42"}, {"teteArc", "0.31"}, {"teteRampant", "0.51"}};

Model ModelOf (sg::GrammarParameters params = {}, const std::string &segments = "32")
{
	params["travees"] = "3";
	params["segments"] = segments;
	return gc::ModelOf (sg::GothicChurchGrammar (), params);
}

// Eglise ou `from` devient `to` dans la grammaire : une faute dans le produit.
Model Altered (const std::string &from, const std::string &to, sg::GrammarParameters params = {})
{
	std::string text (sg::GothicChurchGrammarText ());
	const std::size_t at = text.find (from);
	EXPECT_NE (at, std::string::npos) << from;
	EXPECT_EQ (text.find (from, at + 1), std::string::npos) << from;
	auto registry = std::make_shared<sg::LibraryRegistry> ();
	registry->Add (sg::RomanLibrary ());
	registry->Add (sg::GothicLibrary ());
	params["travees"] = "3";
	return gc::ModelOf (sg::LoadGrammar (text.replace (at, from.size (), to), "essai", registry), params);
}

// Travee de 12 m sur 6 m, arcs en tiers-point sur les murs.
VaultBay Bay ()
{
	VaultBay b;
	b.feet = {{0.33, -5.34}, {5.67, -5.34}, {5.67, 5.34}, {0.33, 5.34}};
	b.key = {3.0, 0.0};
	const double high = 6.2, low = std::sqrt (3.0) / 2.0 * 5.34;
	b.sides = {{{0.33, -5.55}, {5.67, -5.55}, low, high - low, VaultSideKind::Wall},
	           {{6.0, -5.34}, {6.0, 5.34}, high, 0.0, VaultSideKind::Neighbour},
	           {{5.67, 5.55}, {0.33, 5.55}, low, high - low, VaultSideKind::Wall},
	           {{0.0, 5.34}, {0.0, -5.34}, high, 0.0, VaultSideKind::Transverse}};
	b.springing = 18.0;
	b.rise = high;
	b.diagonal = {0.23, 0.33};
	b.transverse = {0.4, 0.4};
	b.wall = {0.115, 0.165};
	b.doming = 0.5;
	b.thickness = 0.12;
	b.keyRadius = 0.3;
	b.embedment = 0.05;
	b.courses = 8;
	b.steps = 4;
	return b;
}

// Travee double d'une petite nef, 5 m sur 4,5 : deux coins plats, au milieu des murs.
VaultBay Sexpartite ()
{
	VaultBay b = Bay ();
	b.feet = {{0.2, -2.5}, {2.25, -2.5}, {4.3, -2.5}, {4.3, 2.5}, {2.25, 2.5}, {0.2, 2.5}};
	b.key = {2.25, 0.0};
	const VaultSideKind wall = VaultSideKind::Wall;
	b.sides = {{{0.22, -2.55}, {2.1, -2.55}, 1.6, 2.0, wall}, {{2.4, -2.55}, {4.28, -2.55}, 1.6, 2.0, wall}, {{4.5, -2.6}, {4.5, 2.6}, 3.6, 0.1, VaultSideKind::Neighbour},
	           {{4.28, 2.55}, {2.4, 2.55}, 1.6, 2.0, wall}, {{2.1, 2.55}, {0.22, 2.55}, 1.6, 2.0, wall}, {{0.0, 2.6}, {0.0, -2.6}, 3.6, 0.1, VaultSideKind::Transverse}};
	b.springing = 8.2;
	b.rise = 3.8;
	b.diagonal = {0.2, 0.26};
	b.transverse = {0.3, 0.3};
	b.wall = {0.1, 0.14};
	b.doming = 0.1;
	b.keyRadius = 0.24;
	return b;
}

std::string RefusalOf (const VaultBay &bay)
{
	try
	{
		BuildVault (bay);
	}
	catch (const std::invalid_argument &e)
	{
		return e.what ();
	}
	return "";
}

// Milieu de l'intrados d'une nervure au rang `s`.
V3 Soffit (const Piece &rib, std::size_t s)
{
	const V3 &a = rib.v[kRibSection * s], &b = rib.v[kRibSection * s + 1];
	return {(a[0] + b[0]) / 2.0, (a[1] + b[1]) / 2.0, (a[2] + b[2]) / 2.0};
}

// Niveau de l'extrados d'une branche d'ogive sur l'axe (x, y) de la clef : cercle par trois points de l'intrados, agrandi de `depth`.
double CrownOf (const Piece &rib, double x, double y, double depth)
{
	std::array<std::array<double, 2>, 3> p;
	const std::size_t last = rib.v.size () / kRibSection - 1;
	for (std::size_t i = 0; i < 3; ++i)
	{
		const V3 q = Soffit (rib, 2 + (last - 3) * i / 2);
		p[i] = {-std::hypot (x - q[0], y - q[1]), q[2]};
	}
	const double a = p[1][0] - p[0][0], b = p[1][1] - p[0][1], c = p[2][0] - p[0][0], d = p[2][1] - p[0][1], det = 2.0 * (a * d - b * c);
	const double e = a * a + b * b, f = c * c + d * d, u = (d * e - b * f) / det, v = (a * f - c * e) / det, r = std::hypot (u, v) + depth;
	return p[0][1] + v + std::sqrt (r * r - (p[0][0] + u) * (p[0][0] + u));
}

// Fleche des ogives de bas-cote : celle de la source, dont les pieds reculent de 0,10 m vers l'axe des piles (GE-50).
double AisleRise (double t, double A)
{
	return std::hypot (0.89 * A, 0.89 * t + 0.2) / 2.0;
}

// Clef des voutes de bas-cote : cette fleche, et surhaussement qui laisse 0,10 m au-dessus du rouleau de l'arcade.
double AisleCrown (const Model &m)
{
	const double W = m.values.at ("largeur"), t = m.values.at ("travee") * W, A = m.values.at ("basCote") * W, k = m.values.at ("brisureArcades");
	const double opening = t - 0.1 * W - 0.1, half = opening / 2.0 + 0.3, radius = k * opening + 0.3, rise = AisleRise (t, A);
	return m.values.at ("chapiteau") * m.values.at ("elancement") * W + rise + std::max (0.0, std::sqrt (half * (2.0 * radius - half)) + 0.1 - rise);
}

double Lowest (const Piece &p)
{
	double z = 1e9;
	for (const V3 &v : p.v)
		z = std::min (z, v[2]);
	return z;
}

} // namespace

TEST (TEST_cgarchi_gothic_vault, a_bay_is_made_of_closed_pieces)
{
	for (const int courses : {3, 4, 5, 8, 16})
		for (const int steps : {2, 4, 5})
		{
			VaultBay bay = Bay ();
			bay.courses = courses;
			bay.steps = steps;
			const std::vector<VaultPiece> pieces = BuildVault (bay);
			ASSERT_EQ (pieces.size (), 3u + 4u + 4u + 4u + 1u);
			for (const VaultPiece &p : pieces)
			{
				EXPECT_EQ (gc::Defect (Piece {"voute", p.solid.points, p.solid.triangles}), "") << courses << " " << steps;
				EXPECT_EQ (p.uv.ofFace.size (), p.role == VaultRole::Web ? p.solid.triangles.size () : 0u);
				EXPECT_EQ (p.intrados > 0, p.role == VaultRole::Web);
			}
		}
}

TEST (TEST_cgarchi_gothic_vault, each_refusal_says_why)
{
	EXPECT_EQ (RefusalOf (Bay ()), "");
	const std::vector<std::pair<std::string, std::function<void (VaultBay &)>>> cases = {
		{"nombre de cotes different", [] (VaultBay &b) { b.sides.pop_back (); }},
		{"moins de trois coins", [] (VaultBay &b) { b.sides.resize (2); b.feet.resize (2); }},
		{"moins de trois rangs", [] (VaultBay &b) { b.courses = 2; }},
		{"deux pas", [] (VaultBay &b) { b.steps = 1; }},
		{"non finie ou nulle", [] (VaultBay &b) { b.thickness = std::numeric_limits<double>::quiet_NaN (); }},
		{"bombement non fini ou negatif", [] (VaultBay &b) { b.doming = -0.1; }},
		{"bombement non fini ou negatif", [] (VaultBay &b) { b.doming = std::numeric_limits<double>::infinity (); }},
		{"cote non finie", [] (VaultBay &b) { b.springing = std::numeric_limits<double>::infinity (); }},
		{"voutain plus mince", [] (VaultBay &b) { b.thickness = 0.08; }},
		{"nervure trop etroite", [] (VaultBay &b) { b.diagonal.width = 0.05; }},
		{"clef plus etroite", [] (VaultBay &b) { b.keyRadius = 0.12; }},
		{"sens direct", [] (VaultBay &b) { std::reverse (b.feet.begin (), b.feet.end ()); std::reverse (b.sides.begin (), b.sides.end ()); for (VaultSide &s : b.sides) std::swap (s.from, s.to); }},
		{"clef hors de la travee", [] (VaultBay &b) { b.key = {3.0, 6.0}; }},
		{"cote sans longueur", [] (VaultBay &b) { b.sides[0].to = b.sides[0].from; }},
		{"relevement negatif", [] (VaultBay &b) { b.raise = -0.1; }},
		{"surbaisse", [] (VaultBay &b) { b.sides[0].rise = 2.0; }},
		{"trop de rangs ou de pas", [] (VaultBay &b) { b.steps = 65; }},
		{"non finie ou nulle", [] (VaultBay &b) { b.embedment = 0.0; }},
		{"arc trop haut", [] (VaultBay &b) { b.raise = 1e16; }},
		{"tailloir trop etroit", [] (VaultBay &b) { b.seat = 0.01; }},
		{"clef plus etroite", [] (VaultBay &b) { b.keyRadius = 0.137; }},   // dans le cercle, hors du cylindre a 12 cotes
		{"arc trop petit", [] (VaultBay &b) { b.diagonal.depth = 6.0; }},
		{"nervure plus haute", [] (VaultBay &b) { b.transverse.depth = 9.0; }},
		{"plus d'un demi-cercle", [] (VaultBay &b) { b.doming = 4.0; }},
		{"cote non finie", [] (VaultBay &b) { b.ridgeAside = -0.1; }},
		{"un tailloir par coin attendu", [] (VaultBay &b) { b.seats.assign (b.feet.size () - 1, 0.4); }},
		{"tailloir trop etroit", [] (VaultBay &b) { b.seats.assign (b.feet.size (), 0.4); b.seats.back () = 0.02; }},
		{"confondues jusqu'a leur sommet", [] (VaultBay &b) { b.diagonal.width = 5.5; b.keyRadius = 2.9; }}};
	for (const auto &[motif, spoil] : cases)
	{
		VaultBay bay = Bay ();
		spoil (bay);
		const std::string found = RefusalOf (bay);
		EXPECT_NE (found.find (motif), std::string::npos) << motif << " : \"" << found << "\"";
	}
}

// Un coin plat n'est admis qu'entre deux cotes de mur ; un pied decale n'y change rien.
TEST (TEST_cgarchi_gothic_vault, a_double_bay_has_two_flat_corners)
{
	for (const double aside : {0.0, 0.2})
		for (const double shift : {0.0, 0.005})
		{
			VaultBay bay = Sexpartite ();
			bay.ridgeAside = aside;
			bay.feet[1][1] -= shift;
			bay.feet[4][1] += shift;
			const std::vector<VaultPiece> pieces = BuildVault (bay);
			ASSERT_EQ (pieces.size (), 5u + 6u + 6u + 6u + 1u);
			for (const VaultPiece &p : pieces)
				EXPECT_EQ (gc::Defect (Piece {"voute", p.solid.points, p.solid.triangles}), "") << aside << " " << shift;
		}
	VaultBay open = Sexpartite ();
	open.sides[1].kind = VaultSideKind::Transverse;
	EXPECT_NE (RefusalOf (open).find ("sens direct"), std::string::npos) << RefusalOf (open);
	VaultBay dented = Sexpartite ();
	dented.sides[0].to[1] = dented.sides[1].from[1] = dented.feet[1][1] = -2.3;
	EXPECT_NE (RefusalOf (dented), "");
}

// Clef, naissance, formeret, ogive et clef du bas-cote : formules du README de l'architecture gothique, relevees sur le maillage.
TEST (TEST_cgarchi_gothic_vault, the_levels_are_those_of_the_source)
{
	for (const auto &[slender, k] : {std::pair (false, 0.667), std::pair (true, 0.667), std::pair (true, 0.71)})
	{
		const double W = 12.0, H = (slender ? 2.5 : 2.0) * W, t = (slender ? 0.583 : 0.5) * W, A = t, capital = (slender ? 0.25 : 0.29) * H;
		const double span = 0.89 * W, R = k * span, c = R - span / 2.0, outer = std::sqrt (R * R - c * c), S = H - std::sqrt ((R - 0.4) * (R - 0.4) - c * c);
		const double aisle = capital + AisleRise (t, A);
		if (k == 0.71)
		{
			EXPECT_NEAR (S, 23.2, 0.05);
			EXPECT_NEAR (capital + 0.89 * std::hypot (A, t) / 2.0, 11.9, 0.05);   // la clef de la source, avant le recul
		}
		sg::GrammarParameters params = slender ? kSlender : sg::GrammarParameters {};
		params["brisure"] = std::to_string (k);
		const Model m = ModelOf (params);
		const std::vector<gc::VaultRange> vaults = gc::VaultsOf (m);
		ASSERT_EQ (vaults.size (), 3u * 3u + 1u);
		// Nef : formeret sud, formeret nord, doubleau, quatre ogives. Le pied d'une nervure entre de 0,05 m dans le tailloir.
		const std::size_t first = vaults[1].first;
		const Piece &wall = m.pieces[first], &transverse = m.pieces[first + 2], &web = m.pieces[vaults[1].Web (0)];
		const auto middle = [] (const Piece &rib) { return rib.v.size () / kRibSection / 2; };
		EXPECT_NEAR (Soffit (transverse, middle (transverse))[2], H, 0.01);
		EXPECT_NEAR (Lowest (transverse) + 0.05, S, 0.01);
		EXPECT_NEAR (Lowest (wall) + 0.05, S, 0.01);
		double rive = 0.0;   // le plus haut point de la rive du voutain, sur l'extrados du formeret
		for (std::size_t i = 0; i < web.v.size () / 2; i += gc::WebSteps (m) + 3)
			rive = std::max (rive, web.v[i][2]);
		EXPECT_NEAR (rive, S + outer, 0.01);
		for (std::size_t i = 3; i < 7; ++i)
			EXPECT_NEAR (CrownOf (m.pieces[first + i], 1.5 * t, 0.0, 0.33), S + outer, 0.01);
		for (std::size_t side = 0; side < 2; ++side)
			for (std::size_t i = 3; i < 7; ++i)
				EXPECT_NEAR (CrownOf (m.pieces[vaults[3 + side].first + i], 0.5 * t, (side == 0 ? -1.0 : 1.0) * (W + A) / 2.0, 0.33), aisle, 0.01) << side << " " << i;
	}
}

// Dessus des voutains : sous le niveau que la grammaire leur reserve, dans la nef et dans les bas-cotes ; de 9 cm au plus :
// a trois pas par rang, aucun point n'est au milieu du rang.
TEST (TEST_cgarchi_gothic_vault, no_web_rises_above_its_reserved_level)
{
	const std::vector<sg::GrammarParameters> cases = {{}, kSlender, {{"basCote", "0.45"}}, {{"basCote", "0.38"}}, {{"brisure", "0.8"}}, {{"brisureArcades", "0.8"}}, {{"bombement", "0"}}, {{"bombement", "0.2"}},
	                                                {{"travee", "0.45"}, {"basCote", "0.52"}},
	                                                {{"charpente", "non"}}, {{"charpente", "non"}, {"brisureArcades", "0.8"}}, {{"charpente", "non"}, {"basCote", "0.38"}}};
	for (const sg::GrammarParameters &params : cases)
	{
		const Model m = ModelOf (params);
		const double slack = 0.09;
		const auto value = [&] (const char *name) { return m.values.at (name); };
		const double W = value ("largeur"), H = value ("elancement") * W, t = value ("travee") * W, A = value ("basCote") * W, k = value ("brisure");
		const double span = 0.89 * W, R = k * span, c = R - span / 2.0, nave = H - std::sqrt ((R - 0.4) * (R - 0.4) - c * c) + std::sqrt (R * R - c * c) + value ("bombement") + 0.12;
		const double aisle = AisleCrown (m) + value ("bombement") * (std::max (A, t) / 2.0) / (W / 2.0 - 0.45) + 0.12;
		for (const gc::VaultRange &v : gc::VaultsOf (m))
		{
			double top = 0.0, side = 0.0;
			for (std::size_t w = 0; w < v.Webs (); ++w)
				for (const V3 &p : m.pieces[v.Web (w)].v)
				{
					top = std::max (top, p[2]);
					side = std::max (side, std::fabs (p[1]));
				}
			const double reserved = side > W / 2.0 + 0.4 ? aisle : nave;
			EXPECT_LE (top, reserved + 1e-4) << W << " " << t << " " << A << " " << k;
			EXPECT_GE (top, reserved - slack) << W << " " << t << " " << A << " " << k;
		}
	}
}

// Bombement nul : chaque rang est droit, et sa travee reste faite de pieces closes.
TEST (TEST_cgarchi_gothic_vault, without_doming_every_course_is_straight)
{
	const auto sag = [] (double doming) {
		VaultBay bay = Bay ();
		bay.doming = doming;
		double worst = 0.0;
		std::size_t web = 0;
		for (const VaultPiece &p : BuildVault (bay))
		{
			EXPECT_EQ (gc::Defect (Piece {"voute", p.solid.points, p.solid.triangles}), "") << doming;
			if (p.role != VaultRole::Web)
				continue;
			const std::size_t borders = web++ % 2 == 0 ? 1 : 0;   // contre un formeret, une colonne de plus a chaque bout
			const std::size_t columns = static_cast<std::size_t> (bay.steps) + 1 + 2 * borders, start = borders, last = columns - 1 - borders;
			for (std::size_t row = 0; (row + 1) * columns <= p.solid.points.size () / 2; ++row)
			{
				const auto at = [&] (std::size_t i) { return p.solid.points[row * columns + i]; };
				for (std::size_t i = start + 1; i < last; ++i)
				{
					const double run = std::hypot (at (last)[0] - at (start)[0], at (last)[1] - at (start)[1]);
					const double here = std::hypot (at (i)[0] - at (start)[0], at (i)[1] - at (start)[1]);
					if (run > 1e-6)
						worst = std::max (worst, std::fabs (at (i)[2] - at (start)[2] - here / run * (at (last)[2] - at (start)[2])));
				}
			}
		}
		return worst;
	};
	for (const double flat : {0.0, 1e-300, 1e-12, 1e-7})
		EXPECT_LT (sag (flat), 1e-9) << flat;
	EXPECT_LT (sag (2e-6), 3e-6);
	EXPECT_GT (sag (0.5), 0.2);   // l'instrument voit un rang arque
}

// Arcade aigue : la voute du bas-cote monte jusqu'a passer 0,10 m au-dessus du rouleau (GE-43).
TEST (TEST_cgarchi_gothic_vault, a_pointed_arcade_raises_the_aisle_vault)
{
	const Model m = ModelOf ({{"brisureArcades", "0.8"}});
	const double t = 6.0, flat = 0.29 * 24.0 + AisleRise (t, 6.0);
	EXPECT_GT (AisleCrown (m), flat + 0.05);
	const gc::VaultRange north = gc::VaultsOf (m)[4];
	for (std::size_t i = 3; i < 7; ++i)
		EXPECT_NEAR (CrownOf (m.pieces[north.first + i], 0.5 * t, 9.0, 0.33), AisleCrown (m), 0.01);
	// Rouleau nord de la travee 0, dont 0,04 m sont pris dans le mur ; rive du voutain cote nef.
	const Piece &ring = m.pieces[4], &web = m.pieces[north.Web (0)];
	EXPECT_EQ (ring.terminal, "gothique.rouleau");
	double top = 0.0, rive = 0.0;
	for (const V3 &v : ring.v)
		top = std::max (top, v[2]);
	for (std::size_t i = 0; i < web.v.size () / 2; i += gc::WebSteps (m) + 3)
		rive = std::max (rive, web.v[i][2]);
	EXPECT_NEAR (rive - (top - 0.04), 0.10, 0.02);
}

// Vus du bas-cote, les sommiers et les ogives degagent la grande arcade des deux modeles ; un bas-cote etroit en masque les bords (Dt-329).
TEST (TEST_cgarchi_gothic_vault, the_springers_clear_the_arcade)
{
	EXPECT_LT (gc::ArcadeMask (ModelOf ()), 0.0);
	EXPECT_LT (gc::ArcadeMask (ModelOf (kSlender)), 0.0);
	const double narrow = gc::ArcadeMask (ModelOf ({{"basCote", "0.37"}}));
	EXPECT_LT (narrow, 0.14);
	EXPECT_GT (narrow, 0.10);   // l'instrument voit ce qui depasse
}

// Un voutain epais, sous une arcade aigue et a peu de rangs : son bout tres gauche ne passe pas sous l'extrados. Sans
// recul des pieds, ou il l'est le plus ; colonnes au pas de 1 cm.
TEST (TEST_cgarchi_gothic_vault, a_skewed_web_end_does_not_fold)
{
	const Model m = Altered ("let reculPied = 0.1 ", "let reculPied = 0.0 ",
	                         {{"largeur", "12.081122"}, {"elancement", "2.544114"}, {"travee", "0.584861"}, {"basCote", "0.497857"}, {"brisure", "0.933896"},
	                          {"chapiteau", "0.261428"}, {"triforium", "0.469667"}, {"appui", "0.593136"}, {"arase", "1.063143"}, {"contrefort", "1.54995"},
	                          {"teteArc", "0.43659"}, {"teteRampant", "0.616438"}, {"culee", "0.456938"}, {"voutain", "0.196750"}, {"murBasCote", "1.297861"}, {"rampant", "0.537506"},
	                          {"comble", "2.112876"}, {"segments", "16"}});
	EXPECT_EQ (gc::Folded (m, 0.01), "");
}

// Les controles de jour, de bout et de pli voient une piece deplacee.
TEST (TEST_cgarchi_gothic_vault, the_checks_see_a_spoiled_vault)
{
	const Model sound = ModelOf ();
	const gc::VaultRange vault = gc::VaultsOf (sound)[1];
	Model low = sound;   // une ogive descendue de 0,5 m
	gc::Move (low, vault.first + 3, {0.0, 0.0, -0.5});
	EXPECT_GT (gc::RibGaps (low, 0.05).open, 100u);
	Model high = sound;   // un voutain monte de 0,5 m
	gc::Move (high, vault.Web (1), {0.0, 0.0, 0.5});
	EXPECT_GT (gc::LooseEnds (high).open, 50u);
	Model folded = sound;   // un point d'intrados pousse a travers l'extrados
	const std::size_t web = vault.Web (0);
	gc::MovePoint (folded, web, 5 * (gc::WebSteps (folded) + 3) + 3, {0.0, 0.0, 0.6});
	EXPECT_NE (gc::Folded (folded, 0.02), "");
}

TEST (TEST_cgarchi_gothic_vault, no_gap_is_left_between_ribs_webs_and_walls)
{
	const std::array<std::pair<sg::GrammarParameters, std::string>, 7> cases = {{{{}, "16"}, {{}, "20"}, {{}, "24"}, {{}, "32"}, {{}, "64"}, {kSlender, "32"}, {{{"voutain", "0.2"}, {"largeur", "9.4"}, {"chapiteau", "0.28"}}, "48"}}};
	for (const auto &[params, segments] : cases)
	{
		const Model m = ModelOf (params, segments);
		const gc::Exposed backs = gc::RibGaps (m, 0.05), ends = gc::LooseEnds (m), rives = gc::RiveGaps (m, 0.05);
		EXPECT_GT (backs.tested, 50000u);
		EXPECT_EQ (backs.open, 0u) << segments << " en " << backs.where[0] << " " << backs.where[1] << " " << backs.where[2];
		EXPECT_GT (ends.tested, 1000u);
		EXPECT_EQ (ends.open, 0u) << segments << " en " << ends.where[0] << " " << ends.where[1] << " " << ends.where[2];
		EXPECT_GT (rives.tested, 10000u);
		EXPECT_EQ (rives.open, 0u) << segments << " en " << rives.where[0] << " " << rives.where[1] << " " << rives.where[2];
		EXPECT_EQ (gc::Folded (m, 0.02), "") << segments;
	}
	// Une rive devant le nu du mur se voit.
	EXPECT_GT (gc::RiveGaps (Altered ("VouteBasCote(k, -yBInt, -yAxe, -yBInt - priseRive,", "VouteBasCote(k, -yBInt, -yAxe, -yBInt + 0.02,"), 0.05).open, 1000u);
}

// Naissances des voutes : aucune poche close de plus de 0,2 l, au pas de 2 cm. Un pied d'ogive sans sommier derriere lui en laisse une de 0,5 l et plus.
TEST (TEST_cgarchi_gothic_vault, the_springings_have_no_closed_pocket)
{
	// Pieds d'ogive des bas-cotes pris dans le mur de la nef.
	const sg::GrammarParameters deep = {{"largeur", "8.657201"}, {"elancement", "2.664812"}, {"travee", "0.587310"}, {"basCote", "0.425029"}, {"brisure", "0.679327"},
	                                    {"chapiteau", "0.277883"}, {"triforium", "0.468472"}, {"appui", "0.638661"}, {"arase", "1.088750"}, {"murBasCote", "1.082269"},
	                                    {"contrefort", "1.711052"}, {"teteArc", "0.417733"}, {"teteRampant", "0.685319"}, {"rampant", "0.617160"}, {"culee", "0.552654"},
	                                    {"comble", "1.934565"}, {"voutain", "0.184756"}};
	for (const auto &[params, segments] : {std::pair (sg::GrammarParameters {}, "32"), std::pair (kSlender, "32"), std::pair (deep, "64")})
	{
		const Model m = ModelOf (params, segments);
		const double W = m.values.at ("largeur"), t = m.values.at ("travee") * W, A = m.values.at ("basCote") * W;
		for (const double x : {0.0, t, 3.0 * t})
			for (const std::array<double, 2> &y : {std::array<double, 2> {W / 2.0 - 1.6, W / 2.0 - 0.3}, {W / 2.0 + 0.3, W / 2.0 + 1.9}, {W / 2.0 + A - 1.5, W / 2.0 + A + 0.1}})
			{
				const gc::Union u = gc::UnionOf (m.facets, 0.02, std::array<double, 4> {x - 1.1, x + 1.1, y[0], y[1]});
				EXPECT_EQ (u.negative, 0u);
				EXPECT_LE (u.voids.empty () ? 0.0 : u.voids.front (), 2e-4) << segments << " " << x << " " << y[0];
			}
	}
}

// Jours des combles bouches : trois combles clos, celui de la nef et ceux des bas-cotes. Ouverts : aucun vide clos.
TEST (TEST_cgarchi_gothic_vault, the_vaults_close_the_lofts)
{
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {}, kSlender})
	{
		Model m = ModelOf (params);
		EXPECT_EQ (gc::LargeVoids (m, 0.05), 0u);
		gc::PlugLofts (m);
		EXPECT_EQ (gc::LargeVoids (m, 0.05), 3u);
	}
	// Une rive a 6 cm devant le mur du bas-cote sud laisse passer l'air dans son comble.
	Model open = Altered ("VouteBasCote(k, -yBInt, -yAxe, -yBInt - priseRive,", "VouteBasCote(k, -yBInt, -yAxe, -yBInt + 0.06,");
	gc::PlugLofts (open);
	EXPECT_EQ (gc::LargeVoids (open, 0.03), 2u);
}
