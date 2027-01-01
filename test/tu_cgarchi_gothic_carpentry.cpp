// Charpentes de l'eglise gothique : combles de la nef, de l'abside et des bas-cotes.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_gothic.h>
#include <cgarchi/shape_grammar_roman.h>

#include "gothic_carpentry_checks.h"

namespace
{

namespace sg = cgarchi::shape_grammar;
namespace gc = gothic_checks;
using gc::Model;
using gc::Piece;
using gc::V3;

const sg::GrammarParameters kSlender = {{"elancement", "2.5"}, {"travee", "0.583"}, {"basCote", "0.583"}, {"chapiteau", "0.25"},
                                        {"triforium", "0.42"}, {"teteArc", "0.31"}, {"teteRampant", "0.51"}, {"travees", "3"}};
// Bas-cotes les plus etroits, petite nef.
const sg::GrammarParameters kNarrow = {{"largeur", "8.8"}, {"elancement", "2.1"}, {"chapiteau", "0.25"}, {"triforium", "0.472"}, {"appui", "0.68"}, {"travee", "0.42"},
                                       {"basCote", "0.37"}, {"voutain", "0.1"}, {"arase", "1.12"}, {"travees", "3"}};
// Voute haute au plus pres de l'arase.
const sg::GrammarParameters kLow = {{"largeur", "9.25"}, {"chapiteau", "0.268"}, {"triforium", "0.464"}, {"arase", "1.07"}, {"travees", "3"}};

Model ModelOf (const sg::GrammarParameters &params = {})
{
	return gc::ModelOf (sg::GothicChurchGrammar (), params);
}

// Edifice de la grammaire ou `from` devient `to` ; trois travees par defaut.
Model Altered (const std::string &from, const std::string &to, const sg::GrammarParameters &params = {{"travees", "3"}})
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

// Etendue d'une piece le long d'un axe.
std::array<double, 2> Extent (const Piece &p, std::size_t axis)
{
	std::array<double, 2> e = {1e9, -1e9};
	for (const V3 &v : p.v)
		e = {std::min (e[0], v[axis]), std::max (e[1], v[axis])};
	return e;
}

std::size_t Count (const Model &m, const std::function<bool (const std::array<double, 2> &, const std::array<double, 2> &, const std::array<double, 2> &)> &is)
{
	return static_cast<std::size_t> (std::count_if (m.pieces.begin (), m.pieces.end (), [&is] (const Piece &p) { return gc::IsTimber (p) && is (Extent (p, 0), Extent (p, 1), Extent (p, 2)); }));
}

// Bois vu dans son plan vertical, le long de la nef : epaisseur en travers de sa plus longue arete, largeur le long de la nef.
struct Section
{
	double depth = 0.0, width = 0.0;
	V3     axis {};         // unitaire, vers le haut
	V3     middle {};       // milieu des quatre aretes longues
};

Section SectionOf (const gc::Timber &t, const Piece &p)
{
	Section s;
	s.axis = t.axis[2] < 0.0 ? V3 {-t.axis[0], -t.axis[1], -t.axis[2]} : t.axis;
	double low = 1e9, high = -1e9;
	for (const V3 &v : p.v)
	{
		const double across = -s.axis[2] * v[1] + s.axis[1] * v[2];
		low = std::min (low, across);
		high = std::max (high, across);
	}
	s.depth = high - low;
	s.width = t.high[0] - t.low[0];
	const double middle = (low + high) / 2.0;
	s.middle = {(t.low[0] + t.high[0]) / 2.0, -s.axis[2] * middle, s.axis[1] * middle};
	return s;
}

bool Close (double a, double b) { return std::fabs (a - b) < 1e-3; }

} // namespace

// Chaque bois est porte jusqu'a un mur sans le secours du toit, tient des deux cotes de son milieu, reste sous le toit, hors des voutes et des
// jours, et n'entre dans un mur que de son scellement. Les entraits passent a 0,10 m au moins des voutains.
TEST (TEST_cgarchi_gothic_carpentry, every_timber_is_carried_covered_and_clear)
{
	const std::array<sg::GrammarParameters, 7> cases = {sg::GrammarParameters {}, kSlender, kNarrow, kLow, sg::GrammarParameters {{"travees", "3"}, {"largeur", "14"}},
	                                                    sg::GrammarParameters {{"travees", "3"}, {"largeur", "9.5"}, {"comble", "1.19"}},
	                                                    sg::GrammarParameters {{"travees", "3"}, {"largeur", "14.7"}, {"comble", "2.15"}, {"segments", "16"}}};
	for (const sg::GrammarParameters &params : cases)
	{
		const gc::CarpentryFaults faults = gc::CarpentryOf (ModelOf (params), 0.1);
		EXPECT_TRUE (faults.None ()) << faults.Text ();
		EXPECT_GT (faults.timbers, 400u);
		EXPECT_GE (faults.clearance, 0.1) << faults.Text ();
		EXPECT_GE (faults.keyClearance, 0.1) << faults.Text ();
	}
}

TEST (TEST_cgarchi_gothic_carpentry, the_checks_see_a_spoiled_carpentry)
{
	// Sablieres a 5 cm au-dessus de l'arase : le toit seul retient le comble.
	EXPECT_GT (gc::CarpentryOf (Altered ("let priseSabliere = 0.03", "let priseSabliere = -0.05"), 0.1).loose, 300u);
	// Poteaux des demi-fermes arretes sous la panne et sous leurs contre-fiches.
	EXPECT_GE (gc::CarpentryOf (Altered ("hautEntraitBas - tenon, basPanne + tenon, 0, 1", "hautEntraitBas - tenon, basPanne - 1, 0, 1"), 0.1).leaning, 6u);
	EXPECT_GT (gc::CarpentryOf (Altered ("let dansToit = 0.03", "let dansToit = 0.4"), 0.1).bare, 1000u);
	const gc::CarpentryFaults low = gc::CarpentryOf (Altered ("let basEntraitBas = zTriforium + 0.1", "let basEntraitBas = zTriforium - 0.4"), 0.1);
	EXPECT_GT (low.inVault, 10u);
	EXPECT_LT (low.clearance, 0.1);
	EXPECT_LT (low.keyClearance, 0.1);
	EXPECT_GT (gc::CarpentryOf (Altered ("let scellement = 0.15", "let scellement = 0.4"), 0.1).buried, 50u);
	// Panne dans l'axe du jour de la facade.
	EXPECT_GT (gc::CarpentryOf (Altered ("sPanne - demiPanne, sPanne + demiPanne, basPanne, ouestCombles - scellement", "sJour - demiPanne, sJour + demiPanne, basPanne, ouestCombles - scellement"), 0.1).inOpening, 3u);
}

// Deux sablieres paralleles sur chaque mur ; trois faux entraits au lieu de deux quand le vide entre les murs depasse 12 m.
TEST (TEST_cgarchi_gothic_carpentry, the_trusses_are_those_of_the_source)
{
	for (const auto &[width, collars] : {std::pair ("12", std::size_t {2}), std::pair ("13", std::size_t {2}), std::pair ("13.1", std::size_t {3}), std::pair ("14", std::size_t {3})})
	{
		const Model m = ModelOf ({{"travees", "3"}, {"largeur", width}});
		const double W = m.values.at ("largeur"), top = m.values.at ("arase") * m.values.at ("elancement") * W, t = m.values.at ("travee") * W;
		const auto high = [&] (const std::array<double, 2> &y, double height, const std::array<double, 2> &z) {
			return std::fabs (y[0] + y[1]) < 1e-3 && y[1] - y[0] > 1.0 && std::fabs (z[1] - z[0] - height) < 1e-3 && z[0] > top;
		};
		const std::size_t trusses = Count (m, [&] (const auto &, const auto &y, const auto &z) { return high (y, 0.27, z); });
		EXPECT_EQ (trusses, 3u * static_cast<std::size_t> (std::ceil (t / 3.6)) + 1u) << width;
		EXPECT_EQ (Count (m, [&] (const auto &x, const auto &y, const auto &z) { return x[1] - x[0] < 0.3 && high (y, 0.22, z); }), collars * trusses) << width;
		std::set<long> courses;
		const std::size_t plates = Count (m, [&] (const auto &x, const auto &y, const auto &z) {
			const bool plate = std::fabs (z[0] - (top - 0.03)) < 1e-3 && std::fabs (z[1] - (top + 0.26)) < 1e-3;
			if (plate && x[0] < 1.0)
				courses.insert (std::lround (y[0] * 1000.0));
			return plate;
		});
		EXPECT_EQ (plates, 10u) << width;
		EXPECT_EQ (courses.size (), 4u) << width;
		// Chevrons a 0,72 m au plus.
		std::set<long> rafters;
		Count (m, [&] (const auto &x, const auto &y, const auto &z) {
			if (y[0] > -1e-3 && y[0] < 1e-3 && z[1] - z[0] > 3.0 && x[1] - x[0] < 0.25 && x[1] < 3.0 * t + 2.0)
				rafters.insert (std::lround ((x[0] + x[1]) * 500.0));
			return false;
		});
		ASSERT_GT (rafters.size (), 20u) << width;
		for (auto a = rafters.begin (), b = std::next (a); b != rafters.end (); ++a, ++b)
			EXPECT_LE (*b - *a, 721) << width;
	}
}

// Fermes et chevrons-fermes de la nef : sections (GE-62), niveaux des faux entraits, 0,50 et 0,77 du comble, ou 0,26, 0,50 et 0,73 (GE-60), pied de
// l'esselier aux deux tiers du premier (GE-63). Un chevron, ou un arbaletrier, a 3 cm de plus, pris dans le toit.
TEST (TEST_cgarchi_gothic_carpentry, the_trusses_have_the_sections_and_levels_of_the_register)
{
	for (const auto &[width, levels] : {std::pair (12.0, std::vector<double> {0.5, 0.77}), std::pair (14.0, std::vector<double> {0.26, 0.5, 0.73})})
	{
		const Model m = ModelOf ({{"travees", "3"}, {"largeur", std::to_string (width)}});
		const double top = m.values.at ("arase") * m.values.at ("elancement") * width, outer = width / 2.0 + 0.5, slope = m.values.at ("comble"), loft = outer * slope;
		const double secant = std::sqrt (1.0 + slope * slope), end = 3.0 * m.values.at ("travee") * width + 0.2;
		const auto level = [&] (double z) {
			for (std::size_t k = 0; k < levels.size (); ++k)
				if (Close (z, top + levels[k] * loft))
					return static_cast<int> (k) + 1;
			return 0;
		};
		std::map<std::string, std::size_t> seen;
		std::size_t unknown = 0;
		for (const gc::Timber &t : gc::TimbersOf (m))
		{
			// Fermes en travers de la nef, a l'ouest de la croupe.
			if (t.low[2] < top - 0.1 || t.high[0] > end || t.high[0] - t.low[0] > 0.3)
				continue;
			const Section s = SectionOf (t, m.pieces[t.piece]);
			const bool level0 = std::fabs (s.axis[2]) < 1e-6, plumb = s.axis[2] > 1.0 - 1e-6, middle = t.low[1] * t.high[1] < 0.0;
			const auto is = [&s] (double depth, double wide) { return Close (s.depth, depth) && Close (s.width, wide); };
			std::string kind;
			if (level0 && middle && is (0.27, 0.27))
				kind = "entrait";
			else if (level0 && middle && is (0.22, 0.22) && level ((t.low[2] + t.high[2]) / 2.0))
				kind = "faux entrait " + std::to_string (level ((t.low[2] + t.high[2]) / 2.0));
			else if (level0 && middle && is (0.15, 0.13) && level ((t.low[2] + t.high[2]) / 2.0))
				kind = "faux entrait de chevron " + std::to_string (level ((t.low[2] + t.high[2]) / 2.0));
			else if (level0 && is (0.20, 0.16))
				kind = "blochet";
			else if (plumb && is (0.23, 0.23))
				kind = "poincon";
			else if (plumb && (is (0.15, 0.15) || is (0.13, 0.11)))
				kind = "jambette";
			else if (std::fabs (std::fabs (s.axis[2] / s.axis[1]) - slope) < 1e-3 && is (0.19 + 0.03, 0.19))
				kind = "arbaletrier";
			else if (std::fabs (std::fabs (s.axis[2] / s.axis[1]) - slope) < 1e-3 && is (0.145 + 0.03, 0.145))
				kind = "chevron";
			else if (is (0.16, 0.16) || is (0.13, 0.12))
			{
				// L'axe de l'esselier rencontre le dessous du chevron, de profondeur d sous le toit.
				const double d = Close (s.width, 0.16) ? 0.19 : 0.145, side = t.low[1] < 0.0 ? -1.0 : 1.0;
				const double u = (top + slope * (outer - side * s.middle[1]) - d * secant - s.middle[2]) / (s.axis[2] + slope * side * s.axis[1]);
				if (std::fabs ((s.middle[2] + u * s.axis[2] - top) / (levels[0] * loft) - 0.66) < 2e-3)
					kind = d > 0.15 ? "esselier" : "esselier de chevron";
			}
			unknown += kind.empty () ? 1 : 0;
			++seen[kind];
		}
		EXPECT_EQ (unknown, 0u) << width;
		const std::size_t trusses = seen["entrait"], rafters = seen["chevron"] / 2;
		EXPECT_GE (trusses, 6u) << width;
		EXPECT_GE (rafters, 4 * trusses) << width;
		EXPECT_EQ (seen["poincon"], trusses) << width;
		EXPECT_EQ (seen["arbaletrier"], 2 * trusses) << width;
		EXPECT_EQ (seen["esselier"], 2 * trusses) << width;
		EXPECT_EQ (seen["esselier de chevron"], 2 * rafters) << width;
		EXPECT_EQ (seen["blochet"], 2 * rafters) << width;
		EXPECT_EQ (seen["jambette"], 2 * (trusses + rafters)) << width;
		for (std::size_t k = 1; k <= levels.size (); ++k)
		{
			EXPECT_EQ (seen["faux entrait " + std::to_string (k)], trusses) << width;
			EXPECT_EQ (seen["faux entrait de chevron " + std::to_string (k)], rafters) << width;
		}
	}
}

// Appentis : le poteau est a 0,45 de la portee, ou s'ecarte avec la panne du jour de la facade, a 1,6 m du mur : d'un cote ou de l'autre de lui selon que
// la portee atteint 3,5 m (GE-66).
TEST (TEST_cgarchi_gothic_carpentry, the_aisle_post_stands_under_its_purlin)
{
	for (const auto &[params, share] : {std::pair (sg::GrammarParameters {{"travees", "3"}}, 0.45), std::pair (sg::GrammarParameters {{"travees", "3"}, {"basCote", "0.4"}}, 0.0), std::pair (kNarrow, 0.0)})
	{
		const Model m = ModelOf (params);
		const double W = m.values.at ("largeur"), outer = W / 2.0 + 0.5, reach = m.values.at ("basCote") * W - 0.5, clear = 0.35 + 0.13 + 0.1;
		const double expected = 0.45 * reach >= 1.6 + clear ? 0.45 * reach : reach >= 3.5 ? 1.6 + clear : 1.6 - clear;
		if (share > 0.0)
			EXPECT_NEAR (expected, share * reach, 1e-9);
		else
			EXPECT_GT (std::fabs (expected / reach - 0.45), 0.05);
		std::size_t posts = 0, purlins = 0;
		for (const gc::Timber &t : gc::TimbersOf (m))
		{
			const double low = std::fabs (t.low[1]) - outer, high = std::fabs (t.high[1]) - outer, centre = (low + high) / 2.0;
			posts += Close (t.high[0] - t.low[0], 0.21) && Close (std::fabs (high - low), 0.2) && std::fabs (centre - expected) < 1e-3 ? 1 : 0;
			purlins += t.high[0] - t.low[0] > 10.0 && Close (std::fabs (high - low), 0.26) && std::fabs (centre - expected) < 1e-3 ? 1 : 0;
		}
		EXPECT_EQ (posts, 6u) << expected;
		EXPECT_EQ (purlins, 2u) << expected;
	}
}

// Sans charpente : aucun bois, et les pierres sont celles de l'edifice charpente, au bit pres.
TEST (TEST_cgarchi_gothic_carpentry, the_setting_removes_the_timbers_alone)
{
	const Model with = ModelOf ({{"travees", "3"}}), without = ModelOf ({{"travees", "3"}, {"charpente", "non"}});
	EXPECT_EQ (gc::TimberCount (without), 0u);
	ASSERT_EQ (with.pieces.size (), without.pieces.size () + gc::TimberCount (with));
	for (std::size_t i = 0; i < without.pieces.size (); ++i)
	{
		const Piece &a = with.pieces[i], &b = without.pieces[i];
		ASSERT_EQ (a.terminal, b.terminal) << i;
		EXPECT_TRUE (a.v == b.v && a.f == b.f) << i;
	}
	EXPECT_LE (ModelOf ().facets.size (), 110000u);   // budget, aux defauts
	EXPECT_EQ (ModelOf ({{"charpente", "non"}}).facets.size (), 96264u);
}

// Bas-cote dont le premier chevron passe a 0,5 mm du plan d'une joue de culee.
TEST (TEST_cgarchi_gothic_carpentry, no_aisle_rafter_lies_in_the_plane_of_a_buttress)
{
	const sg::GrammarParameters close = {{"segments", "20"}, {"largeur", "9.964606"}, {"elancement", "2.128491"}, {"travee", "0.420257"}, {"basCote", "0.433316"}, {"brisure", "0.858094"}, {"chapiteau", "0.276798"}, {"triforium", "0.487346"}, {"appui", "0.668398"}, {"arase", "1.090239"}, {"murBasCote", "1.106489"}, {"contrefort", "1.933420"}, {"teteArc", "0.447801"}, {"teteRampant", "0.869330"}, {"rampant", "0.590911"}, {"culee", "0.476003"}, {"comble", "1.380987"}, {"voutain", "0.104349"}, {"lancettes", "4"}, {"vitrages", "non"}, {"travees", "3"}};
	EXPECT_LT (gc::OverlapsOf (ModelOf (close)).visible, 1e-3);
	EXPECT_GT (gc::OverlapsOf (Altered ("then demiChevron + 0.004 else", "then demiChevron else", close)).visible, 0.01);
}
