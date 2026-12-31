// Eglise gothique : bibliotheque `gothique` (shape_grammar_gothic.h) et grammaire gothic-church/v2.

#include <gtest/gtest.h>

#include <algorithm>
#include <any>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/romanesque_print.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_gothic.h>
#include <cgarchi/shape_grammar_roman.h>

#include "gothic_church_checks.h"
#include "mesh.h"

namespace
{

namespace sg = cgarchi::shape_grammar;
namespace gc = gothic_checks;
using cgarchi::romanesque::Matter;
using gc::Facet;
using gc::Model;
using gc::Piece;
using gc::V3;

// Proportions de la nef type de Viollet-le-Duc (gothic_church_plan.md, par. 14).
const sg::GrammarParameters kSlender = {{"elancement", "2.5"}, {"travee", "0.583"}, {"basCote", "0.583"}, {"chapiteau", "0.25"},
                                        {"triforium", "0.42"}, {"teteArc", "0.31"}, {"teteRampant", "0.51"}};

Model ModelOf (const sg::GrammarParameters &params = {})
{
	return gc::ModelOf (sg::GothicChurchGrammar (), params);
}

sg::GrammarParameters With (sg::GrammarParameters params, const sg::GrammarParameters &more)
{
	for (const auto &[name, value] : more)
		params[name] = value;
	return params;
}

// Rang des pieces, ordre de la grammaire, pour `n` travees.
struct Ranks
{
	std::size_t n;

	std::size_t Nave (std::size_t side) const { return 1 + side; }
	std::size_t Ring (std::size_t bay, std::size_t side) const { return 3 + 2 * bay + side; }
	std::size_t Aisle (std::size_t side) const { return 3 + 2 * n + 2 * side; }
	std::size_t AisleEnd (std::size_t side) const { return Aisle (side) + 1; }
	std::size_t Front () const { return 7 + 2 * n; }
	std::size_t Apse (std::size_t i) const { return Front () + 1 + i; }
	std::size_t Pier (std::size_t line, std::size_t side) const { return Front () + 17 + 6 * line + 3 * side; }
	std::size_t Flyer (std::size_t line, std::size_t side) const { return Pier (line, side) + 1; }
	std::size_t LeanTo (std::size_t side) const { return Pier (n + 1, 0) + side; }
	std::size_t Roof () const { return LeanTo (2); }
	std::size_t Count () const { return Roof () + 1; }
};

using Keep = std::function<bool (const V3 &)>;

double Lowest (const Piece &p, std::size_t axis, const Keep &keep)
{
	double z = 1e9;
	for (const V3 &v : p.v)
		if (keep (v))
			z = std::min (z, v[axis]);
	return z;
}

double Highest (const Piece &p, std::size_t axis, const Keep &keep)
{
	double z = -1e9;
	for (const V3 &v : p.v)
		if (keep (v))
			z = std::max (z, v[axis]);
	return z;
}

bool Near (double a, double b) { return std::fabs (a - b) < 1e-3; }

// Niveaux de la source : `t0`, par. 0.6 du README de l'architecture gothique, recopie.
struct Source
{
	double W = 12.0, HW = 2.0, tW = 0.5, AW = 0.5, k = 2.0 / 3.0, chap = 0.29, trif = 0.48, appui = 0.66, arase = 1.09, ri = 0.5, rr = 0.85;
	int    travees = 7;
	double rampantSlope = std::tan (32.0 * 3.14159265358979323846 / 180.0), roofSlope = std::tan (58.0 * 3.14159265358979323846 / 180.0);

	std::map<std::string, double> Levels () const
	{
		const double H = HW * W, t = tW * W, A = AW * W, sd = 0.89 * W, sf = 0.89 * t, R = k * sd, c = R - sd / 2.0;
		const double hExt = std::sqrt (R * R - c * c), hInt = std::sqrt ((R - 0.4) * (R - 0.4) - c * c), S = H - hInt, p = t - (0.10 * W + 0.10);
		const double x0 = 0.9, xc = A - 0.4, L = xc - x0, Ra = 1.2 * L, cx = x0 - 0.2 * L, zi = S + ri * hInt, zr = S + rr * hInt;
		return {{"naissance de la voute", S},
		        {"naissance du formeret", S + hExt - std::sqrt (3.0) / 2.0 * sf},
		        {"chapiteau", chap * H},
		        {"sommet des arcades", chap * H + p * std::sqrt (k - 0.25)},
		        {"sol du triforium", trif * H},
		        {"appui", appui * H},
		        {"rayon de l'arc-boutant", Ra},
		        {"intrados au mur", zi},
		        {"rampant au mur", zr},
		        {"naissance de l'arc-boutant", zi - std::sqrt (Ra * Ra - (x0 - cx) * (x0 - cx))},
		        {"rampant a la culee", zr - rampantSlope * L},
		        {"dehors de la culee", A + 1.0 + 1.8},
		        {"arase", arase * H},
		        {"faite", arase * H + (W / 2.0 + 0.5) * roofSlope},
		        {"longueur", travees * t + 0.707 * W}};
	}
};

// Les memes, releves sur le maillage. Le solin de 0,30 m sous l'appui et l'appui de 0,35 m sont ceux de GE-2.
std::map<std::string, double> Measured (const Model &m, const Source &s)
{
	const Ranks at {static_cast<std::size_t> (s.travees)};
	const double t = s.tW * s.W, half = s.W / 2.0, xTete = half + 0.9, xCulee = half + s.AW * s.W - 0.4;
	const auto any = [] (const V3 &) { return true; };
	std::map<std::string, double> z;
	const Piece &front = m.pieces.at (at.Front ()), &ring = m.pieces.at (at.Ring (1, 1)), &nave = m.pieces.at (at.Nave (1));
	const double jamb = 2.6 / 12.0 * s.W;
	z["naissance de la voute"] = Highest (front, 2, [&] (const V3 &v) { return Near (v[1], jamb); });
	const double window = std::min (0.89 * t - 0.4, t - 1.02) / 2.0;
	const auto atWindow = [&] (const V3 &v) { return Near (v[0], 1.5 * t + window) && v[2] > s.appui * s.HW * s.W; };
	z["naissance du formeret"] = Highest (nave, 2, atWindow);
	z["appui"] = Lowest (nave, 2, atWindow) - 0.35;
	z["chapiteau"] = Lowest (ring, 2, [] (const V3 &v) { return v[2] > 0.0; });
	z["sommet des arcades"] = Lowest (ring, 2, [&] (const V3 &v) { return Near (v[0], 1.5 * t); });
	z["arase"] = Highest (nave, 2, any);
	const Piece &roof = m.pieces.at (at.Roof ());
	z["faite"] = Lowest (roof, 2, [] (const V3 &v) { return Near (v[1], 0.0); });
	// Dessous de l'appentis : la droite par ses deux bouts.
	const Piece &lean = m.pieces.at (at.LeanTo (1));
	const double y0 = Lowest (lean, 1, any), y1 = Highest (lean, 1, any);
	const double z0 = Lowest (lean, 2, [&] (const V3 &v) { return Near (v[1], y0); }), z1 = Lowest (lean, 2, [&] (const V3 &v) { return Near (v[1], y1); });
	z["sol du triforium"] = z0 + (z1 - z0) * (half + s.AW * s.W + 1.0 - y0) / (y1 - y0);
	EXPECT_NEAR (z0 + (z1 - z0) * (half + 0.5 - y0) / (y1 - y0), s.appui * s.HW * s.W - 0.30, 1e-3);
	const Piece &flyer = m.pieces.at (at.Flyer (2, 1));
	z["intrados au mur"] = Lowest (flyer, 2, [&] (const V3 &v) { return Near (v[1], xTete); });
	z["rampant au mur"] = Highest (flyer, 2, [&] (const V3 &v) { return Near (v[1], xTete); });
	z["naissance de l'arc-boutant"] = Lowest (flyer, 2, any);
	const double end = Highest (flyer, 1, any), top = Highest (flyer, 2, [&] (const V3 &v) { return Near (v[1], end); });
	z["rampant a la culee"] = top + (z["rampant au mur"] - top) * (end - xCulee) / (end - xTete);
	// Cercle tangent a la verticale a la culee, par la naissance et par l'intrados au mur : 2 R a = a^2 + b^2.
	const double a = xCulee - xTete, b = z["intrados au mur"] - z["naissance de l'arc-boutant"];
	z["rayon de l'arc-boutant"] = (a * a + b * b) / (2.0 * a);
	z["dehors de la culee"] = Highest (m.pieces.at (at.Pier (2, 1)), 1, any) - half;
	const Piece &east = m.pieces.at (at.Apse (1));
	z["longueur"] = Highest (east, 0, any) - 0.5;
	return z;
}

void ExpectLevels (const Model &m, const Source &s)
{
	const std::map<std::string, double> expected = s.Levels (), measured = Measured (m, s);
	EXPECT_EQ (expected.size (), measured.size ());
	for (const auto &[name, value] : expected)
		EXPECT_NEAR (measured.at (name), value, 0.01) << name;
}

Source Slender ()
{
	Source s;
	s.HW = 2.5;
	s.tW = s.AW = 0.583;
	s.chap = 0.25;
	s.trif = 0.42;
	s.ri = 0.31;
	s.rr = 0.51;
	return s;
}

struct Refusal
{
	sg::ErrorCategory category;
	std::string       subject, motif;
};

// Rien si la grammaire est admise.
std::optional<Refusal> RefusalOf (const std::shared_ptr<const sg::GrammarTree> &tree, const sg::GrammarParameters &params)
{
	try
	{
		const sg::Instance instance = sg::Instantiate (tree, params);
		sg::MeshSink sink;
		sg::Derive (instance, sink);
	}
	catch (const sg::GrammarError &e)
	{
		return Refusal {e.Category (), e.Subject (), e.what ()};
	}
	return std::nullopt;
}

std::shared_ptr<const sg::GrammarTree> LoadGothic (const std::string &text)
{
	auto registry = std::make_shared<sg::LibraryRegistry> ();
	registry->Add (sg::RomanLibrary ());
	registry->Add (sg::GothicLibrary ());
	return sg::LoadGrammar (text, "essai", registry);
}

void Move (Model &m, std::size_t piece, const V3 &by)
{
	std::size_t first = 0;
	for (std::size_t i = 0; i < piece; ++i)
		first += m.pieces[i].f.size ();
	for (V3 &v : m.pieces[piece].v)
		for (std::size_t k = 0; k < 3; ++k)
			v[k] += by[k];
	for (std::size_t f = first; f < first + m.pieces[piece].f.size (); ++f)
		for (V3 &v : m.facets[f].p)
			for (std::size_t k = 0; k < 3; ++k)
				v[k] += by[k];
}

} // namespace

TEST (TEST_cgarchi_gothic_church, the_levels_are_those_of_the_source)
{
	ExpectLevels (ModelOf (), Source {});
	ExpectLevels (ModelOf (kSlender), Slender ());
	EXPECT_NEAR (Slender ().Levels ().at ("naissance de la voute"), 23.2, 0.4);
	// L'instrument voit un reglage qui change.
	Source sharp;
	sharp.k = 0.8;
	const std::map<std::string, double> plain = Measured (ModelOf (), Source {}), changed = Measured (ModelOf ({{"brisure", "0.8"}}), Source {});
	std::size_t moved = 0;
	for (const auto &[name, value] : plain)
		moved += std::fabs (changed.at (name) - value) > 0.01 ? 1 : 0;
	EXPECT_EQ (moved, 7u);   // voute, formeret, arcades, et quatre cotes de l'arc-boutant
	ExpectLevels (ModelOf ({{"brisure", "0.8"}}), sharp);
}

TEST (TEST_cgarchi_gothic_church, every_piece_is_a_closed_and_oriented_volume)
{
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {}, kSlender, sg::GrammarParameters {{"travees", "3"}, {"segments", "16"}},
	                                            sg::GrammarParameters {{"travees", "9"}, {"segments", "64"}, {"largeur", "14.7"}}})
	{
		const Model m = ModelOf (params);
		const std::size_t n = params.count ("travees") ? std::stoul (params.at ("travees")) : 7;
		ASSERT_EQ (m.pieces.size (), Ranks {n}.Count ());
		for (const Piece &p : m.pieces)
			EXPECT_EQ (gc::Defect (p), "") << p.terminal;
	}
}

TEST (TEST_cgarchi_gothic_church, the_whole_is_one_body_without_closed_voids)
{
	const std::array<sg::GrammarParameters, 3> cases = {sg::GrammarParameters {}, kSlender, sg::GrammarParameters {{"travees", "3"}, {"comble", "2.15"}, {"largeur", "10"}}};
	for (const sg::GrammarParameters &params : cases)
	{
		const gc::Union u = gc::UnionOf (ModelOf (params).facets, 0.05);
		EXPECT_EQ (u.solids, 1u);
		EXPECT_EQ (u.negative, 0u);
		EXPECT_TRUE (u.voids.empty () || u.voids.front () <= 1e-3) << u.voids.front ();
	}
	// L'instrument voit un toit souleve, une piece retournee, et un vide clos.
	const Ranks at {3};
	Model lifted = ModelOf ({{"travees", "3"}});
	Move (lifted, at.Roof (), {0.0, 0.0, 1.0});
	EXPECT_EQ (gc::UnionOf (lifted.facets, 0.1).solids, 2u);
	Model turned = ModelOf ({{"travees", "3"}});
	for (std::size_t f = 0; f < turned.pieces[0].f.size (); ++f)
		std::swap (turned.facets[f].p[0], turned.facets[f].p[1]);
	EXPECT_GT (gc::UnionOf (turned.facets, 0.1).negative, 1000u);
	std::vector<Facet> hollow;
	for (const auto &[size, inward] : {std::pair (4.0, false), std::pair (1.0, true)})
	{
		const auto corner = [s = size / 2.0] (int i) { return V3 {i & 1 ? s : -s, i & 2 ? s : -s, i & 4 ? s : -s}; };
		for (const std::array<int, 4> &q : {std::array<int, 4> {0, 2, 3, 1}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 6, 7, 3}, {0, 4, 6, 2}, {1, 3, 7, 5}})
			for (const std::array<int, 3> &t : {std::array<int, 3> {q[0], q[1], q[2]}, std::array<int, 3> {q[0], q[2], q[3]}})
				hollow.push_back ({{corner (t[0]), corner (inward ? t[2] : t[1]), corner (inward ? t[1] : t[2])}, {}, 0.0, Matter::Rubble, ""});
	}
	const gc::Union u = gc::UnionOf (hollow, 0.05);
	EXPECT_EQ (u.solids, 1u);
	ASSERT_EQ (u.voids.size (), 1u);
	EXPECT_NEAR (u.voids[0], 1.0, 0.06);
}

TEST (TEST_cgarchi_gothic_church, no_visible_faces_share_a_plane)
{
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {{"travees", "3"}}, With (kSlender, {{"travees", "3"}})})
	{
		Model m = ModelOf (params);
		EXPECT_LT (gc::VisibleOverlap (m), 1e-4);
		// Deux murs de nef dans le meme plan, l'un glisse vers l'est.
		m.pieces.push_back (m.pieces[1]);
		const std::vector<Facet> wall (m.facets.begin () + static_cast<std::ptrdiff_t> (m.pieces[0].f.size ()),
		                               m.facets.begin () + static_cast<std::ptrdiff_t> (m.pieces[0].f.size () + m.pieces[1].f.size ()));
		m.facets.insert (m.facets.end (), wall.begin (), wall.end ());
		Move (m, m.pieces.size () - 1, {0.4, 0.0, 0.0});
		EXPECT_GT (gc::VisibleOverlap (m), 10.0);
	}
}

// Chaque baie se traverse, au milieu et pres de ses bords, et sa vue du dehors n'est pas masquee par une pile.
TEST (TEST_cgarchi_gothic_church, every_opening_is_free)
{
	for (const Source &s : {Source {}, Slender ()})
	{
		const Model m = ModelOf (s.HW == 2.0 ? sg::GrammarParameters {} : kSlender);
		const double W = s.W, H = s.HW * W, t = s.tW * W, A = s.AW * W, yExt = W / 2 + 0.5, yOut = W / 2 + A + 1.0, X = 7 * t;
		const double tangent = std::sqrt (2.0) - 1.0, centre = X + W / 2 * tangent;
		std::size_t openings = 0;
		// Baie : milieu du seuil a la hauteur z, demi-largeur, direction u le long du mur, n vers le dehors, epaisseur.
		const auto expectFree = [&] (const std::string &name, const V3 &at, double half, const V3 &u, const V3 &n, double thickness) {
			++openings;
			const auto ray = [&] (double shift) {
				V3 a, b;
				for (std::size_t k = 0; k < 3; ++k)
				{
					a[k] = at[k] + u[k] * shift + n[k] * 0.6;
					b[k] = at[k] + u[k] * shift - n[k] * (thickness + 0.05);
				}
				return gc::Free (m.facets, a, b);
			};
			EXPECT_TRUE (ray (0.0137)) << name;
			EXPECT_TRUE (ray (half - 0.03)) << name;
			EXPECT_TRUE (ray (0.03 - half)) << name;
			EXPECT_FALSE (ray (half + 0.03)) << name;   // le plein commence au bord
			EXPECT_FALSE (ray (-half - 0.03)) << name;
		};
		const double high = std::min (0.89 * t - 0.4, t - 1.02) / 2, low = std::min (3.0, 0.5 * t) / 2, end = std::min (2.8, 0.5 * A) / 2;
		const double zHigh = s.appui * H + 1.0, zLow = 0.15 * H + 0.5, opening = (t - 0.1 * W - 0.1) / 2;
		for (const double c : {-1.0, 1.0})
		{
			for (int k = 0; k < 7; ++k)
			{
				expectFree ("fenetre haute", {(k + 0.5) * t, c * yExt, zHigh}, high, {1, 0, 0}, {0, c, 0}, 1.0);
				expectFree ("grande arcade", {(k + 0.5) * t, c * yExt, 1.0}, opening, {1, 0, 0}, {0, c, 0}, 1.0);
				expectFree ("fenetre basse", {(k + 0.5) * t, c * yOut, zLow}, low, {1, 0, 0}, {0, c, 0}, 1.0);
			}
			expectFree ("bas-cote, est", {X + 0.48, c * (W / 2 + A / 2), zLow}, end, {0, 1, 0}, {1, 0, 0}, 0.98);
			expectFree ("bas-cote, ouest", {-1.0, c * (W / 2 + A / 2), zLow}, end, {0, 1, 0}, {-1, 0, 0}, 1.05);
		}
		const double pan = 0.89 * W * tangent;
		for (int i = 0; i < 5; ++i)
		{
			const double angle = (-90.0 + 45.0 * i) * 3.14159265358979323846 / 180.0;
			const V3 n = {std::cos (angle), std::sin (angle), 0.0}, u = {-n[1], n[0], 0.0};
			expectFree ("abside, haut", {centre + n[0] * yExt, n[1] * yExt, zHigh}, std::min (pan - 0.4, 2 * (W / 2 * tangent - 0.44)) / 2, u, n, 1.0);
			expectFree ("abside, bas", {centre + n[0] * yExt, n[1] * yExt, zLow}, std::min ({2 * low, 1.5 * (W / 2 - 0.5) * tangent, 2 * (W / 2 * tangent - 0.9)}) / 2, u, n, 1.0);
		}
		expectFree ("portail", {-1.0, 0.0, 1.0}, 1.6, {0, 1, 0}, {-1, 0, 0}, 1.05);
		expectFree ("fenetre de facade", {-1.0, 0.0, 0.4 * H + 1.0}, 2.6 / 12 * W, {0, 1, 0}, {-1, 0, 0}, 1.05);
		expectFree ("jour du comble", {-1.0, 0.0, s.arase * H + 3.0}, 0.5, {0, 1, 0}, {-1, 0, 0}, 1.05);
		EXPECT_EQ (openings, 2u * (21 + 2) + 10 + 3);
	}
}

// Petite eglise : le portail, de cote fixe, reste sous la fenetre de la facade, et les piles hautes hors des fenetres de bout.
TEST (TEST_cgarchi_gothic_church, a_small_church_keeps_its_west_openings_apart)
{
	const sg::GrammarParameters low = {{"largeur", "8.4"}, {"elancement", "2"}, {"chapiteau", "0.25"}, {"triforium", "0.472"}, {"appui", "0.68"},
	                                   {"travee", "0.42"}, {"basCote", "0.42"}, {"voutain", "0.1"}, {"arase", "1.12"}};
	const Model m = ModelOf (low);
	const double apex = 4.2 + 1.6 * std::sqrt (3.0);
	const auto across = [] (const Model &model, double y, double z, double end) { return gc::Free (model.facets, {-1.6, y, z}, {end, y, z}); };
	EXPECT_TRUE (across (m, 0.0137, apex - 0.05, 0.2));
	EXPECT_FALSE (across (m, 0.0137, apex + 0.05, 0.2));
	EXPECT_FALSE (across (m, 0.0137, apex + 0.55, 0.2));
	EXPECT_TRUE (across (m, 0.0137, apex + 0.65, 0.2));

	sg::GrammarParameters narrow = low;
	narrow["largeur"] = "8.8";
	narrow["elancement"] = "2.1";
	narrow["basCote"] = "0.37";
	const Model n = ModelOf (narrow);
	const double W = 8.8, zCapital = 0.25 * 2.1 * W;
	std::size_t open = 0;
	for (double s = 0.755; s < 0.37 * W - 0.4; s += 0.01)
		if (across (n, W / 2 + s, zCapital - 0.6, 0.6))   // sous le pied de la pile haute : le mur seul
		{
			++open;
			EXPECT_TRUE (across (n, W / 2 + s, zCapital, 0.6)) << s;
		}
	EXPECT_GT (open, 100u);
}

TEST (TEST_cgarchi_gothic_church, each_refusal_names_its_setting_and_has_an_admitted_neighbour)
{
	struct Case
	{
		sg::GrammarParameters refused;
		std::string           subject, motif;
		sg::GrammarParameters admitted;   // ce qui change
	};
	const std::vector<Case> cases = {
		{{{"triforium", "0.467"}}, "triforium", "voute du bas-cote plus haute que le sol du triforium", {{"triforium", "0.469"}}},
		{{{"largeur", "10.179"}, {"brisure", "0.98"}}, "chapiteau", "grandes arcades plus hautes que le sol du triforium", {{"brisure", "0.97"}}},
		{{{"appui", "0.62"}}, "appui", "triforium trop bas pour son arcature", {{"appui", "0.622"}}},
		{{{"largeur", "14.26"}, {"appui", "0.603"}}, "appui", "toit du bas-cote trop plat", {{"appui", "0.605"}}},
		{{{"elancement", "2.889"}, {"triforium", "0.456"}}, "appui", "toit du bas-cote trop raide", {{"triforium", "0.458"}}},
		{{{"teteRampant", "0.65"}}, "teteRampant", "dessus de l'arc-boutant trop bas pour son arc", {{"teteRampant", "0.68"}}},
		{{{"basCote", "0.576"}, {"brisure", "0.822"}, {"triforium", "0.495"}, {"teteArc", "0.395"}}, "teteArc", "arc-boutant qui entre dans le toit du bas-cote",
		 {{"teteArc", "0.405"}}},
		{{{"culee", "0.682"}}, "contrefort", "contreforts trop courts pour les culees", {{"culee", "0.68"}}},
		{{{"largeur", "9.25"}, {"chapiteau", "0.268"}, {"triforium", "0.464"}, {"arase", "1.061"}}, "arase", "voute de la nef qui touche la charpente",
		 {{"arase", "1.07"}}},
		{{{"largeur", "8.6"}, {"elancement", "2.5"}, {"travee", "0.4"}, {"appui", "0.65"}}, "travee", "travee trop etroite pour son arcature",
		 {{"travee", "0.41"}}},
	};
	const auto tree = sg::GothicChurchGrammar ();
	std::set<std::string> motifs;
	for (const Case &c : cases)
	{
		const std::optional<Refusal> refusal = RefusalOf (tree, c.refused);
		ASSERT_TRUE (refusal) << c.motif;
		EXPECT_EQ (refusal->category, sg::ErrorCategory::Contrainte) << refusal->motif;
		EXPECT_EQ (refusal->subject, c.subject);
		EXPECT_NE (refusal->motif.find (c.motif), std::string::npos) << refusal->motif;
		const std::optional<Refusal> neighbour = RefusalOf (tree, With (c.refused, c.admitted));
		EXPECT_FALSE (neighbour) << c.motif << " -> " << neighbour->motif;
		motifs.insert (c.motif);
	}
	// Deux conditions ne peuvent pas ceder dans les domaines des reglages : elles cedent dans une grammaire aux domaines elargis.
	const auto widened = [] (const std::string &from, const std::string &to) {
		std::string text (sg::GothicChurchGrammarText ());
		const std::size_t at = text.find (from);
		EXPECT_NE (at, std::string::npos) << from;
		return LoadGothic (text.replace (at, from.size (), to));
	};
	const auto sills = widened ("param appui real 0.59..0.68", "param appui real 0.59..0.9");
	const sg::GrammarParameters tall = {{"travee", "0.59"}, {"basCote", "0.59"}, {"triforium", "0.51"}};
	const std::optional<Refusal> blind = RefusalOf (sills, With (tall, {{"appui", "0.78"}}));
	ASSERT_TRUE (blind);
	EXPECT_NE (blind->motif.find ("fenetres hautes sans hauteur sous la voute"), std::string::npos) << blind->motif;
	EXPECT_EQ (blind->subject, "appui");
	EXPECT_FALSE (RefusalOf (sills, With (tall, {{"appui", "0.68"}})));
	const auto heads = widened ("param teteRampant real 0.5..0.88", "param teteRampant real 0.5..1.5");
	const std::optional<Refusal> high = RefusalOf (heads, {{"teteRampant", "1.25"}});
	ASSERT_TRUE (high);
	EXPECT_NE (high->motif.find ("arc-boutant plus haut que la corniche"), std::string::npos) << high->motif;
	EXPECT_EQ (high->subject, "teteRampant");
	EXPECT_FALSE (RefusalOf (heads, {{"teteRampant", "1.15"}}));
	// Aucune contrainte de la grammaire n'est sans jeu d'essai.
	const std::string text (sg::GothicChurchGrammarText ());
	std::size_t requires_ = 0;
	for (std::size_t at = text.find ("\nrequire "); at != std::string::npos; at = text.find ("\nrequire ", at + 1))
		++requires_;
	EXPECT_EQ (requires_, motifs.size () + 2);
}

// Tirage dans tout le domaine des reglages : un edifice clos, ou un refus de contrainte motive.
TEST (TEST_cgarchi_gothic_church, a_random_setting_builds_or_says_why_not)
{
	struct Range
	{
		const char *name;
		double      low, high, admittedLow, admittedHigh;   // la seconde plage laisse passer la plupart des tirages
	};
	const std::vector<Range> ranges = {
		{"largeur", 8.4, 14.7, 9.4, 14.7},      {"elancement", 1.95, 2.9, 1.95, 2.5}, {"travee", 0.39, 0.59, 0.42, 0.55},     {"basCote", 0.37, 0.59, 0.42, 0.55},
		{"brisure", 0.667, 1.0, 0.667, 0.9},    {"chapiteau", 0.25, 0.33, 0.25, 0.28}, {"triforium", 0.42, 0.51, 0.47, 0.5},  {"appui", 0.59, 0.68, 0.65, 0.68},
		{"arase", 1.06, 1.12, 1.08, 1.12},      {"murBasCote", 1.0, 1.3, 1.0, 1.3},   {"contrefort", 1.4, 2.0, 1.6, 2.0},     {"teteArc", 0.3, 0.55, 0.4, 0.55},
		{"teteRampant", 0.5, 0.88, 0.8, 0.88},  {"rampant", 0.51, 0.7, 0.51, 0.7},    {"culee", 0.45, 0.95, 0.45, 0.6},       {"comble", 1.19, 2.15, 1.19, 2.15},
		{"voutain", 0.1, 0.2, 0.1, 0.2}};
	std::mt19937 engine (20261230u);
	const auto draw = [&engine] (double low, double high) { return low + (high - low) * (static_cast<double> (engine ()) / 4294967296.0); };
	const auto tree = sg::GothicChurchGrammar ();
	std::map<std::string, std::size_t> refused;
	std::size_t built = 0;
	for (int i = 0; i < 400; ++i)
	{
		sg::GrammarParameters params = {{"segments", "16"}};
		params["travees"] = std::to_string (3 + i % 7);
		std::string text;
		for (const Range &r : ranges)
		{
			const double value = i % 2 == 0 ? draw (r.low, r.high) : draw (r.admittedLow, r.admittedHigh);
			params[r.name] = std::to_string (value);
			text += std::string (" ") + r.name + "=" + params[r.name];
		}
		try
		{
			const Model m = gc::ModelOf (tree, params);
			++built;
			for (const Piece &p : m.pieces)
				ASSERT_EQ (gc::Defect (p), "") << p.terminal << text;
		}
		catch (const sg::GrammarError &e)
		{
			ASSERT_EQ (e.Category (), sg::ErrorCategory::Contrainte) << e.what () << text;
			++refused[e.Subject ()];
		}
	}
	EXPECT_GT (built, 200u);
	EXPECT_GE (refused.size (), 4u);
}

TEST (TEST_cgarchi_gothic_church, each_piece_has_its_matter)
{
	const Model m = ModelOf ();
	std::map<std::string, std::set<Matter>> found;
	for (const Facet &f : m.facets)
		found[f.terminal].insert (f.matter);
	EXPECT_EQ (found["gothique.dalle"], (std::set<Matter> {Matter::Paving, Matter::Rubble, Matter::CutStone}));
	EXPECT_EQ (found["gothique.rouleau"], std::set<Matter> {Matter::CutStone});
	EXPECT_EQ (found["gothique.arcboutant"], std::set<Matter> {Matter::CutStone});
	EXPECT_EQ (found["roman.prisme"], std::set<Matter> {Matter::Slate});
	EXPECT_EQ (found["gothique.croupe"], std::set<Matter> {Matter::Slate});
	// Bords des baies de pierre taillee, parements de moellon.
	const Ranks at {7};
	std::size_t first = 0;
	for (std::size_t i = 0; i < at.Nave (1); ++i)
		first += m.pieces[i].f.size ();
	for (std::size_t f = first; f < first + m.pieces[at.Nave (1)].f.size (); ++f)
	{
		const Facet &facet = m.facets[f];
		const double x = (facet.p[0][0] + facet.p[1][0] + facet.p[2][0]) / 3.0, z = (facet.p[0][2] + facet.p[1][2] + facet.p[2][2]) / 3.0;
		if (std::fabs (facet.n[1]) > 0.99)
			EXPECT_EQ (facet.matter, Matter::Rubble);
		else if (x < 42.0 && z > 15.0 && z < 26.0 && x > 0.1)
			EXPECT_EQ (facet.matter, Matter::CutStone) << x << " " << z;
	}
	const cgarchi::RomanesqueDerivation plain = cgarchi::DeriveRomanesque (sg::GothicChurchGrammar (), {{"materiaux", "non"}});
	EXPECT_EQ (plain.mesh->GetNMaterials (), 0u);
	EXPECT_EQ (cgarchi::DeriveRomanesque (sg::GothicChurchGrammar (), {}).mesh->GetNMaterials (), 4u);
}

// Aucune face n'a son image en miroir, ni etiree.
TEST (TEST_cgarchi_gothic_church, the_images_are_neither_stretched_nor_mirrored)
{
	const sg::Instance instance = sg::Instantiate (sg::GothicChurchGrammar (), {{"travees", "3"}});
	sg::MeshSink sink;
	sg::Derive (instance, sink);
	std::size_t faces = 0;
	for (const sg::MeshPart &part : sink.Parts ())
	{
		const auto &piece = std::any_cast<const sg::RomanPiece &> (part.tag);
		ASSERT_EQ (piece.uv.ofFace.size (), part.faceCount) << part.terminal;
		for (unsigned f = 0; f < part.faceCount; ++f, ++faces)
		{
			std::array<cgarchi::romanesque::Point3, 3> p;
			for (std::size_t k = 0; k < 3; ++k)
				for (std::size_t c = 0; c < 3; ++c)
					p[k][c] = sink.Vertices ()[3 * static_cast<std::size_t> (sink.Faces ()[3 * static_cast<std::size_t> (part.firstFace + f) + k]) + c];
			const std::array<cgarchi::romanesque::Point2, 3> q = cgarchi::romanesque::DevelopUv (piece.uv.surfaces.at (piece.uv.ofFace[f]), p);
			for (std::size_t k = 0; k < 3; ++k)
				ASSERT_NEAR (std::hypot (q[(k + 1) % 3][0] - q[k][0], q[(k + 1) % 3][1] - q[k][1]), gc::Length (gc::Sub (p[(k + 1) % 3], p[k])), 1e-3) << part.terminal;
			ASSERT_LT ((q[1][0] - q[0][0]) * (q[2][1] - q[0][1]) - (q[1][1] - q[0][1]) * (q[2][0] - q[0][0]), 0.0) << part.terminal;
		}
	}
	EXPECT_GT (faces, 3000u);
}

TEST (TEST_cgarchi_gothic_church, the_print_reliefs_are_refused_and_the_3mf_has_one_object_by_matter)
{
	const auto refusal = [] (bool tiles, bool stones) -> std::string {
		cgarchi::PrintOptions print;
		print.relief = tiles;
		print.stones = stones;
		try
		{
			cgarchi::DeriveRomanesque (sg::GothicChurchGrammar (), {{"travees", "3"}}, &print);
		}
		catch (const std::invalid_argument &e)
		{
			return e.what ();
		}
		return "";
	};
	EXPECT_NE (refusal (true, false).find ("aucun toit de tuiles"), std::string::npos);
	EXPECT_NE (refusal (false, true).find ("non pose sur les murs gothiques"), std::string::npos);
	EXPECT_NE (refusal (true, true).find ("non pose sur les murs gothiques"), std::string::npos);
	EXPECT_EQ (refusal (false, false), "");
	const cgarchi::RomanesqueDerivation d = cgarchi::DeriveRomanesque (sg::GothicChurchGrammar (), {});
	const cgarchi::ThreeMfFile file = cgarchi::BuildThreeMf (*d.mesh, d.parts, "eglise");
	std::vector<std::string> names;
	std::size_t pieces = 0;
	for (const cgarchi::PrintMatter &m : file.matters)
	{
		names.push_back (m.name);
		pieces += m.pieces;
	}
	EXPECT_EQ (names, (std::vector<std::string> {"dallage", "moellon", "pierre_taillee", "ardoise"}));
	EXPECT_EQ (pieces, d.pieces);
	EXPECT_EQ (file.matters.back ().label, "Ardoise");
}

TEST (TEST_cgarchi_gothic_library, a_terminal_refuses_what_it_cannot_build)
{
	const std::string dalle = "position = 0 m\nepaisseur = 1 m\ncontour = polygone u [0, 9, 9, 0] h [0, 0, 8, 8] m\nsegments = 32 1\n";
	const std::string rouleau = "position = 0 m\nepaisseur = 1 m\naxe = 0 m\npied = 0 m\nnaissance = 3 m\nouverture = 4 m\nrayon = 4 m\nlargeur = 0.3 m\nsegments = 32 1\n";
	const std::string arc = "axe = 0 m\nepaisseur = 1 m\norigine = 0 m\ntete = 0.9 m\nculee = 5.6 m\ncentre = -0.04 m\nnaissance = 15.2 m\nrayon = 5.64 m\npente = 0.625 ratio\nprise = 0.1 m\nsegments = 32 1\n";
	const std::string toit = "centre = 9 m\ndemiLargeur = 6 m\negout = 20 m\npente = 1.6 ratio\nepaisseur = 0.25 m\n";
	const auto refusal = [] (const std::string &call, const std::string &arguments, const std::string &placement = "") -> std::string {
		const std::optional<Refusal> r = RefusalOf (LoadGothic ("grammar essai/v2\nuses gothique\naxiom A\nA --> gothique." + call + " {\n" + arguments + "}" + placement + "\n"), {});
		if (!r)
			return "";
		EXPECT_EQ (r->category, sg::ErrorCategory::Primitive) << r->motif;
		return r->motif;
	};
	struct Case
	{
		std::string call, arguments, motif, placement;
	};
	const std::vector<Case> cases = {
		{"dalle(\"sud\", \"moellon\")", dalle, "", ""},
		{"dalle(\"sud\", \"moellon\")", dalle, "placement non admis", " @ (1, 0, 0)"},
		{"dalle(\"haut\", \"moellon\")", dalle, "face \"haut\" inconnue", ""},
		{"dalle(\"sud\", \"marbre\")", dalle, "matiere \"marbre\" inconnue", ""},
		{"dalle(\"pan\", \"moellon\")", dalle, "centre et azimut", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "centre = 1 m\nazimut = 45 deg\n", "centre et azimut", ""},
		{"dalle(\"pan\", \"moellon\")", dalle + "centre = 1 m\n", "groupe incomplet", ""},
		{"dalle(\"pan\", \"moellon\")", dalle + "centre = 1 m\nazimut = 45 deg\n", "", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "baies = polygone u [3] h [1] m\n", "groupe incomplet", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "baies = polygone u [3, 6] h [1, 1] m\narcs = polygone u [1] h [3] m\nbrisure = 1 ratio\n", "nombres differents", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "baies = polygone u [3] h [1] m\narcs = polygone u [1] h [3] m\nbrisure = 0.4 ratio\n", "surbaisse", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "baies = polygone u [0.5] h [1] m\narcs = polygone u [1] h [3] m\nbrisure = 1 ratio\n", "hors du mur", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "arcades = polygone u [2, 5] h [3, 3] m\nouvertureArcade = 4 m\nrayonArcade = 4 m\n", "arcades qui se touchent", ""},
		{"rouleau(\"nord\", \"moellon\")", rouleau, "", ""},
		{"rouleau(\"est\", \"moellon\")", rouleau, "face \"est\" inconnue", ""},
		{"arcboutant(\"moellon\")", arc + "sens = 1 1\nrampant = 23 m\n", "", ""},
		{"arcboutant(\"moellon\")", arc + "sens = 2 1\nrampant = 23 m\n", "sens ni -1 ni 1", ""},
		{"arcboutant(\"moellon\")", arc + "sens = 1 1\nrampant = 20.8 m\n", "dessus sous l'intrados", ""},
		{"croupe(\"ardoise\")", toit + "ouest = 0 m\n", "", ""},
		{"croupe(\"ardoise\")", toit + "ouest = 9 m\n", "ouest >= centre", ""}};
	for (const Case &c : cases)
	{
		const std::string motif = refusal (c.call, c.arguments, c.placement);
		if (c.motif.empty ())
			EXPECT_EQ (motif, "") << c.call;
		else
			EXPECT_NE (motif.find (c.motif), std::string::npos) << c.call << " : " << motif;
	}
}
