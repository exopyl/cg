// Petite eglise gothique d'Ile-de-France : grammaire gothic-small-church/v2 et forme « Gothic Small Church ».
// Cotes de Nesles-la-Vallee et ecarts annonces : src/cgarchi/docs/gothic_small_church_implementation.md.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/gothic_parametric_catalog.h>
#include <cgarchi/parameterized_gothic_small_church.h>
#include <cgarchi/romanesque_print.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_gothic.h>
#include <cgarchi/shape_grammar_roman.h>

#include "gothic_vault_checks.h"
#include "mesh.h"

namespace
{

namespace sg = cgarchi::shape_grammar;
namespace gc = gothic_checks;
using cgarchi::romanesque::Matter;
using Church = cgarchi::ParameterizedGothicSmallChurch;
using gc::Facet;
using gc::Model;
using gc::Piece;
using gc::V3;

const sg::GrammarParameters kShort = {{"travees", "2"}};
// Contrefort de l'est et mur du bout des bas-cotes : des faces paralleles, proches de celles de l'autre.
const sg::GrammarParameters kThin = {{"travees", "2"}, {"epaisseur", "0.82"}};
const sg::GrammarParameters kPlain = {{"travees", "2"}, {"triforium", "non"}, {"vantaux", "fermes"}, {"vitrages", "oui"}};
const sg::GrammarParameters kWide = {{"travees", "2"}, {"largeur", "8"}, {"basCote", "4.5"}, {"travee", "6"}, {"choeur", "7"}, {"hauteur", "15.5"}, {"naissance", "11"},
                                     {"tailloir", "4"}, {"solTriforium", "7.4"}, {"fut", "0.9"}, {"epaisseur", "1.1"}, {"contrefort", "1.3"}, {"comble", "1"}, {"vitrages", "oui"}};
const sg::GrammarParameters kSmall = {{"travees", "3"}, {"largeur", "5"}, {"basCote", "2.6"}, {"travee", "3.6"}, {"choeur", "4"}, {"hauteur", "10.2"}, {"naissance", "7.6"},
                                      {"tailloir", "2.8"}, {"solTriforium", "4.9"}, {"fut", "0.5"}, {"epaisseur", "0.7"}, {"contrefort", "0.4"}, {"segments", "16"}};

// Travees hautes et courtes, a peu de rangs : la ligne de clef est une crete aigue.
const sg::GrammarParameters kTall = {{"travees", "2"}, {"largeur", "8.6"}, {"travee", "3.5"}, {"hauteur", "15"}, {"naissance", "9"}, {"basCote", "4.2"}, {"tailloir", "2.8"}, {"segments", "16"}};
// Le tailloir de l'est et le rouleau de l'arcade du choeur : leurs bords dans un meme plan, a 1 mm pres.
const sg::GrammarParameters kFlush = {{"basCote", "4.092"}, {"choeur", "5.214"}, {"comble", "1.064"}, {"contrefort", "1.039"}, {"epaisseur", "1.095"}, {"fut", "0.5495"}, {"hauteur", "11.81"},
                                      {"largeur", "5.826"}, {"naissance", "9.345"}, {"segments", "32"}, {"solTriforium", "5.92"}, {"tailloir", "2.535"}, {"travee", "5.548"}, {"travees", "3"},
                                      {"triforium", "non"}, {"vantaux", "non"}, {"vitrages", "oui"}};

Model ModelOf (const sg::GrammarParameters &params = {})
{
	return gc::ModelOf (sg::GothicSmallChurchGrammar (), params);
}

// Grammaire ou `from` devient `to` : une faute dans le produit, vue par le controle.
Model Altered (const std::string &from, const std::string &to, const sg::GrammarParameters &params = kShort)
{
	std::string text (sg::GothicSmallChurchGrammarText ());
	const std::size_t at = text.find (from);
	EXPECT_NE (at, std::string::npos) << from;
	EXPECT_EQ (text.find (from, at + 1), std::string::npos) << from;
	auto registry = std::make_shared<sg::LibraryRegistry> ();
	registry->Add (sg::RomanLibrary ());
	registry->Add (sg::GothicLibrary ());
	return gc::ModelOf (sg::LoadGrammar (text.replace (at, from.size (), to), "essai", registry), params);
}

std::string At (const V3 &q)
{
	return " en " + std::to_string (q[0]) + " " + std::to_string (q[1]) + " " + std::to_string (q[2]);
}

// Vides clos : trois combles ; une a quatre cellules isolees sont dans l'angle de deux pieces. Vide si c'est le compte.
std::string Attics (const gc::Union &u)
{
	std::size_t attics = 0;
	std::string odd;
	for (const double v : u.voids)
	{
		attics += v > 5.0 ? 1 : 0;
		if (!(v > 5.0 || v < 4.5 * 0.05 * 0.05 * 0.05))
			odd += " " + std::to_string (v) + " m3";
	}
	return (attics == 3 ? "" : std::to_string (attics) + " combles") + (odd.empty () ? "" : " ; vides" + odd);
}

std::vector<std::pair<const char *, gc::Exposed>> Exposures (const Model &m)
{
	return {{"dos des nervures", gc::RibGaps (m, 0.05)}, {"bouts des voutains", gc::LooseEnds (m)}, {"rives", gc::RiveGaps (m, 0.05)}, {"pieds des nervures", gc::FootGaps (m, 0.02)}};
}

// Distance de `o` a la premiere face rencontree dans la direction unitaire `d` ; 1e9 : aucune.
double Reach (const std::vector<Facet> &facets, const V3 &o, const V3 &d)
{
	double nearest = 1e9;
	for (const Facet &f : facets)
	{
		const double slope = gc::Dot (f.n, d);
		if (std::fabs (slope) < 1e-9)
			continue;
		const double t = gc::Dot (f.n, gc::Sub (f.p[0], o)) / slope;
		if (t <= 1e-9 || t >= nearest)
			continue;
		const V3 q {o[0] + t * d[0], o[1] + t * d[1], o[2] + t * d[2]};
		bool in = true;
		for (std::size_t e = 0; e < 3 && in; ++e)
			in = gc::Dot (f.n, gc::Cross (gc::Sub (f.p[(e + 1) % 3], f.p[e]), gc::Sub (q, f.p[e]))) >= -1e-12;
		if (in)
			nearest = t;
	}
	return nearest;
}

const V3 kUp {0, 0, 1}, kDown {0, 0, -1}, kEast {1, 0, 0}, kWest {-1, 0, 0}, kNorth {0, 1, 0}, kSouth {0, -1, 0};

// Du bas-cote, entre la rive et le nu exterieur du mur haut : le voutain se voit, et non le mur qui porte le passage.
gc::Exposed BaredWalls (const Model &m)
{
	const auto v = [&] (const char *name) { return m.values.at (name); };
	const double t = v ("travee"), e = v ("epaisseur"), yRive = v ("largeur") / 2 + 0.335 * e, yExt = v ("largeur") / 2 + 0.665 * e, z = v ("tailloir") + 0.5;
	const std::vector<std::size_t> first = gc::FirstFacets (m);
	std::vector<Facet> vault, wall;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		for (std::size_t f = first[i]; f < (i + 1 < first.size () ? first[i + 1] : m.facets.size ()); ++f)
			if (const Facet &facet = m.facets[f]; std::max ({facet.p[0][2], facet.p[1][2], facet.p[2][2]}) > z)
				(m.pieces[i].terminal == "gothique.voute" ? vault : wall).push_back (facet);
	gc::Exposed bare;
	for (int k = 0; k < static_cast<int> (std::lround (v ("travees"))); ++k)
		for (const int c : {-1, 1})
			for (double x = 0.3; x < 0.71; x += 0.05)
				for (const double y : {yRive + 0.6 * (yExt - yRive), yExt - 0.02})
				{
					const V3 from {(k + x) * t + 1.3e-5, c * y, z};
					++bare.tested;
					if (Reach (wall, from, kUp) < Reach (vault, from, kUp) && bare.open++ == 0)
						bare.where = from;
				}
	return bare;
}

struct Box
{
	V3 lo {1e9, 1e9, 1e9}, hi {-1e9, -1e9, -1e9};
};

Box BoxOf (const Piece &p)
{
	Box b;
	for (const V3 &v : p.v)
		for (std::size_t k = 0; k < 3; ++k)
		{
			b.lo[k] = std::min (b.lo[k], v[k]);
			b.hi[k] = std::max (b.hi[k], v[k]);
		}
	return b;
}

// Sommets des nervures, clefs et toits hors de leur place, d'apres les seuls reglages ; vide si tout y est.
std::string Misplaced (const Model &m)
{
	const auto v = [&] (const char *name) { return m.values.at (name); };
	const double W = v ("largeur"), A = v ("basCote"), t = v ("travee"), T = v ("choeur"), e = v ("epaisseur"), S = v ("naissance"), z = v ("tailloir"), comble = v ("comble");
	const int n = static_cast<int> (std::lround (v ("travees")));
	const double yInt = W / 2 - 0.335 * e, yRive = W / 2 + 0.335 * e, yExt = yInt + e, yBInt = W / 2 + A, yBExt = yBInt + e, xEst = n * t + T;
	const double tan = std::sqrt (2.0) - 1.0, xCentre = xEst + W / 2 * tan, xCoin = xCentre + yExt * tan;
	std::string faults;
	const auto check = [&] (const std::string &what, double model, double expected, double tolerance) {
		if (!(std::fabs (model - expected) <= tolerance) && faults.size () < 600)
			faults += what + " : " + std::to_string (model) + " pour " + std::to_string (expected) + "\n";
	};
	const auto line = [&] (int i) { return i <= n ? i * t : xEst; };
	// Fleche d'un arc brise de demi-portee `half` et de rayon `radius`.
	const auto rise = [] (double half, double radius) { return std::sqrt (half * (2.0 * radius - half)); };
	const std::vector<gc::VaultRange> vaults = gc::VaultsOf (m);
	const std::vector<std::size_t> first = gc::FirstFacets (m);
	const auto box = [&] (const gc::VaultRange &r, std::size_t i) { return BoxOf (m.pieces[r.first + i]); };
	const auto middle = [] (const Box &b, std::size_t k) { return (b.lo[k] + b.hi[k]) / 2; };
	// Du sommet d'une nervure, dos compris, a son extrados ; d'un formeret a sa face devant le mur.
	constexpr double kBack = 0.09, kFront = 0.1;
	// Extremite d'une branche d'ogive sur la clef, et clef, `top` : extrados des ogives a leur sommet.
	const auto key = [&] (const gc::VaultRange &r, std::size_t from, double x, double y, double top, const std::string &name) {
		const Box boss = box (r, r.Size () - 1);
		check (name + ", clef, dessus", boss.hi[2], top + 0.27, 0.02);
		check (name + ", clef, x", middle (boss, 0), x, 0.02);
		check (name + ", clef, y", middle (boss, 1), y, 0.02);
		for (std::size_t i = from; i < r.Ribs (); ++i)
		{
			const std::vector<V3> &p = m.pieces[r.first + i].v;
			check (name + ", ogive " + std::to_string (i) + ", bout", std::hypot (p.back ()[0] - x, p.back ()[1] - y), 0.15, 0.15);
			check (name + ", ogive " + std::to_string (i) + ", sommet", box (r, i).hi[2], top - 0.04, 0.15);
		}
	};
	const double span = yInt + 0.1, up = v ("hauteur") - S, crown = S + rise (span, (up * up + span * span - 0.09) / (2 * (span - 0.3)));
	const auto transverse = [&] (const Box &b, double x, const std::string &name) {
		check (name + ", doubleau, x", middle (b, 0), x, 0.03);
		check (name + ", doubleau, sommet", b.hi[2], crown + kBack, 0.02);
		check (name + ", doubleau, retombees", std::max (std::fabs (b.lo[1] + b.hi[1]), std::fabs (b.hi[1] - yInt - 0.1)), 0.0, 0.1);
	};
	for (int k = 0; k <= n; ++k)
	{
		const gc::VaultRange &r = vaults[static_cast<std::size_t> (k)];
		const std::string name = "nef " + std::to_string (k);
		const double x0 = line (k), length = line (k + 1) - x0;
		for (std::size_t i = 0; i < 4; ++i)
		{
			const Box b = box (r, i);
			const double side = i < 2 ? -1.0 : 1.0;
			check (name + ", formeret " + std::to_string (i) + ", x", middle (b, 0), x0 + length * (i == 0 || i == 3 ? 0.25 : 0.75), 0.06);
			check (name + ", formeret " + std::to_string (i) + ", sommet", b.hi[2], crown - 0.26 + kBack, 0.02);
			check (name + ", formeret " + std::to_string (i) + ", nu", side > 0.0 ? b.lo[1] : -b.hi[1], yInt - kFront, 0.05);
		}
		transverse (box (r, 4), x0, name);
		key (r, 5, x0 + length / 2, 0.0, std::max (crown + 0.25, S + 1.001 * std::hypot (length / 2 - 0.2, yInt + 0.04)), name);
	}
	{
		const gc::VaultRange &r = vaults[static_cast<std::size_t> (n) + 1];
		for (std::size_t i = 0; i < 5; ++i)
		{
			const double a = (-90.0 + 45.0 * static_cast<double> (i)) * 3.14159265358979323846 / 180.0;
			double nearest = 1e9, top = -1e9, aside = 0.0;
			for (const V3 &p : m.pieces[r.first + i].v)
			{
				nearest = std::min (nearest, (p[0] - xCentre) * std::cos (a) + p[1] * std::sin (a));
				aside += (p[1] * std::cos (a) - (p[0] - xCentre) * std::sin (a)) / static_cast<double> (m.pieces[r.first + i].v.size ());
				top = std::max (top, p[2]);
			}
			check ("abside, formeret " + std::to_string (i) + ", nu", nearest, yInt - kFront, 0.05);
			check ("abside, formeret " + std::to_string (i) + ", milieu", aside, 0.0, 0.02);
			check ("abside, formeret " + std::to_string (i) + ", sommet", top, crown - 0.26 + kBack, 0.02);
		}
		transverse (box (r, 5), xEst, "abside");
		key (r, 6, xCentre, 0.0, std::max (crown + 0.25, S + 1.001 * yInt / std::cos (3.14159265358979323846 / 8)), "abside");
	}
	const double opening = t - 2 * (std::max (v ("fut") / 2 + 0.17, 0.335 * e + 0.21) - 0.11), free = yBInt - yRive + 0.1, low = rise (free / 2, 0.675 * free);
	for (int s = 0; s < 2; ++s)
		for (int k = 0; k <= n; ++k)
		{
			const gc::VaultRange &r = vaults[static_cast<std::size_t> (n + 2 + s * (n + 1) + k)];
			const double c = s == 0 ? -1.0 : 1.0, x0 = line (k), length = line (k + 1) - x0, nave = k < n ? yRive : yExt;
			const std::string name = (s == 0 ? "bas-cote sud " : "bas-cote nord ") + std::to_string (k);
			const double half = length / 2 - (k < n ? 0.12 : 0.35), top = std::max (1.02 * half, k < n ? rise (opening / 2, 0.535 * opening) + 0.25 : 0.0);
			// Rives dans l'ordre sud, nord ; doubleau de l'ouest.
			for (std::size_t i = 0; i < 2; ++i)
			{
				const Box b = box (r, i);
				const double y = i == 0 ? -(s == 0 ? yBInt : -nave) : s == 0 ? -nave : yBInt;
				check (name + ", formeret " + std::to_string (i) + ", x", middle (b, 0), x0 + length / 2, 0.03);
				check (name + ", formeret " + std::to_string (i) + ", sommet", b.hi[2], z + top + kBack, 0.02);
				check (name + ", formeret " + std::to_string (i) + ", nu", i == 0 ? b.hi[1] - kFront : b.lo[1] + kFront, y, 0.05);
			}
			check (name + ", doubleau, x", middle (box (r, 2), 0), x0, 0.03);
			check (name + ", doubleau, sommet", box (r, 2).hi[2], z + low + kBack, 0.02);
			key (r, 3, x0 + length / 2, c * (nave + yBInt) / 2, z + std::max ({1.001 * std::hypot (length / 2 - 0.2, (yBInt - nave) / 2 + 0.03), low + 0.15, top + 0.1}), name);
		}

	// Toits : leur sous-face pose sur le haut des murs, et leurs bords sont a leur place.
	std::vector<Facet> tiles, walls;
	for (const Facet &f : m.facets)
		if (f.matter == Matter::Tile)
			tiles.push_back (f);
		else if (f.matter == Matter::Rubble && f.terminal != "gothique.voute" && f.terminal != "gothique.voute_abside")
			walls.push_back (f);
	for (const double c : {-1.0, 1.0})
		for (int i = 0; i <= 12; ++i)
		{
			const std::string at = (c < 0.0 ? " sud, x = " : " nord, x = ") + std::to_string (i) + "/12";
			const auto bearing = [&] (const std::string &what, double x, double y, double from, double to) {
				const double under = from + Reach (tiles, {x, y, from}, kUp), top = to - Reach (walls, {x, y, to}, kDown);
				check (what + at, under, top, 0.045);
			};
			bearing ("toit de la nef", 0.1037 + (xCoin - 0.3) * i / 12, c * (yExt - 0.012), S + 0.3, S + 30.0);
			bearing ("appentis", 0.1037 + (xCoin - e - 0.4) * i / 12, c * (yBExt - 0.012), z, S - 0.01);
		}
	std::size_t leans = 0;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		if (m.facets[first[i]].matter != Matter::Tile)
			continue;
		const Box b = BoxOf (m.pieces[i]);
		const bool hip = m.pieces[i].terminal == "gothique.croupe";
		const std::string name = hip ? "croupe" : "appentis";
		leans += hip ? 0 : 1;
		check (name + ", bord de l'ouest", b.lo[0], -0.25, 0.01);
		check (name + ", bord de l'est", b.hi[0], hip ? xCentre + yExt + 0.35 : xCoin, 0.01);
		if (hip)
		{
			check (name + ", bord du sud", b.lo[1], -yExt - 0.35, 0.01);
			check (name + ", bord du nord", b.hi[1], yExt + 0.35, 0.01);
			check (name + ", faite sur egout", b.hi[2] - b.lo[2], (yExt + 0.35) * comble + 0.2, 0.01);
		}
		else
			check (name + ", tete sur le mur de la nef", std::min (std::fabs (b.lo[1]), std::fabs (b.hi[1])), yExt, 0.05);
	}
	check ("appentis", static_cast<double> (leans), 2.0, 0.0);
	return faults;
}

// Le modele, des pieces deplacees.
Model Shifted (Model m, const std::vector<std::size_t> &pieces, const V3 &by)
{
	for (const std::size_t i : pieces)
		gc::Move (m, i, by);
	return m;
}

} // namespace

TEST (TEST_cgarchi_gothic_small_church, every_piece_is_a_closed_and_oriented_volume)
{
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {}, kPlain, kWide, kSmall, sg::GrammarParameters {{"segments", "64"}, {"travees", "6"}}})
		for (const Piece &p : ModelOf (params).pieces)
			EXPECT_EQ (gc::Defect (p), "") << p.terminal;
}

TEST (TEST_cgarchi_gothic_small_church, no_visible_faces_share_a_plane)
{
	for (const sg::GrammarParameters &params : {kShort, kPlain, kWide, kSmall, kTall, kFlush, kThin})
	{
		const gc::Overlaps clean = gc::OverlapsOf (ModelOf (params));
		EXPECT_LT (clean.visible, 1e-4) << clean.terminals << At (clean.where);
	}
}

TEST (TEST_cgarchi_gothic_small_church, the_whole_is_one_body)
{
	for (const sg::GrammarParameters &params : {kShort, kPlain, kWide, kSmall, kTall})
	{
		const gc::Union u = gc::UnionOf (ModelOf (params).facets, 0.05);
		EXPECT_EQ (u.solids, 1u) << At (u.apart);
		EXPECT_EQ (u.negative, 0u) << At (u.folded);
		EXPECT_EQ (Attics (u), "") << params.size ();
	}
}

TEST (TEST_cgarchi_gothic_small_church, the_vaults_hold_together)
{
	sg::GrammarParameters lower = kTall, wider = kTall;
	lower["travee"] = "3.8";
	wider["largeur"] = "9";
	for (const sg::GrammarParameters &params : {kShort, kPlain, kWide, kSmall, kTall, lower, wider})
	{
		const Model m = ModelOf (params);
		EXPECT_EQ (gc::Folded (m, 0.02), "");
		const gc::Exposed bare = BaredWalls (m);
		EXPECT_EQ (bare.open, 0u) << At (bare.where);
		for (const auto &[name, e] : Exposures (m))
		{
			EXPECT_GT (e.tested, 1000u) << name;
			EXPECT_EQ (e.open, 0u) << name << At (e.where);
		}
	}
}

TEST (TEST_cgarchi_gothic_small_church, ribs_and_roofs_are_in_their_place)
{
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {}, kShort, kPlain, kWide, kSmall, kTall})
		EXPECT_EQ (Misplaced (ModelOf (params)), "");
}

// ------------------------------------------------------------------ cotes de Nesles

namespace
{

std::vector<V3> CentresOf (const Model &m, const std::string &terminal)
{
	std::vector<V3> centres;
	for (const Piece &p : m.pieces)
		if (p.terminal == terminal)
		{
			V3 lo {1e9, 1e9, 1e9}, hi {-1e9, -1e9, -1e9};
			for (const V3 &v : p.v)
				for (std::size_t k = 0; k < 3; ++k)
				{
					lo[k] = std::min (lo[k], v[k]);
					hi[k] = std::max (hi[k], v[k]);
				}
			centres.push_back ({(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2});
		}
	return centres;
}

} // namespace

// `model` : cote lue sur le maillage ; `source` : cote relevee ou mesuree sur planche ; `gap` : ecart annonce.
TEST (TEST_cgarchi_gothic_small_church, the_dimensions_of_nesles_are_read_on_the_mesh)
{
	const Model m = ModelOf ();
	const std::vector<Facet> &f = m.facets;
	const auto up = [&] (double x, double y, double z) { return z + Reach (f, {x, y, z}, kUp); };
	const auto down = [&] (double x, double y, double z) { return z - Reach (f, {x, y, z}, kDown); };
	const auto north = [&] (double x, double y, double z) { return y + Reach (f, {x, y, z}, kNorth); };
	const auto south = [&] (double x, double y, double z) { return y - Reach (f, {x, y, z}, kSouth); };
	const auto east = [&] (double x, double y, double z) { return x + Reach (f, {x, y, z}, kEast); };
	const auto west = [&] (double x, double y, double z) { return x - Reach (f, {x, y, z}, kWest); };
	const double x1 = 4.5, xMid = 6.75, xWin = 5.625, xChoir = 18.0 + 0.6 * 6.4;
	struct Cote
	{
		const char *name;
		double model, source, gap, tolerance;
	};
	const double shaftWest = west (5.9, 2.95, 2.0), shaftEast = east (3.1, 2.95, 2.0);
	const std::vector<Cote> cotes = {
		{"nef, d'axe en axe", 2.0 * (north (5.1, 0, 5.3) + 0.335 * 0.85), 5.87, 0.03, 0.02},
		{"diametre des piles", shaftWest - shaftEast, 0.67, -0.02, 0.02},
		{"dessus des tailloirs", down (4.5, 2.95 + 0.44, 3.4), 3.2, 0.0, 0.02},
		{"largeur des bas-cotes, de l'axe de la pile au mur", north (xMid + 1.5, 4.5, 2.0) - 2.95, 3.5, 0.0, 0.02},
		{"mur des arcades", 2.0 * (2.95 - north (5.1, 0, 5.3)), 0.57, 0.0, 0.02},
		{"mur haut", south (4.87, 5.0, 9.6) - north (4.87, 0, 8.05), 0.83, 0.02, 0.03},
		{"sommet du doubleau de la nef", up (x1, 0, 9), 11.6, 0.0, 0.02},
		{"dessous des clefs d'ogives", up (xMid + 0.12, 0, 9), 11.9, 0.0, 0.1},
		{"sol du triforium", down (xMid + 0.2, 2.95 + 0.17, 6.5), 5.71, -0.11, 0.03},
		{"naissance de la voute du choeur", m.values.at ("naissance"), 8.24, -0.04, 0.01},
		{"sommet des grandes arcades", up (xMid, 2.95, 4), 5.19, 0.0, 0.05},
		{"jour des grandes arcades", east (xMid, 2.95, 3.25) - west (xMid, 2.95, 3.25), 3.7, 0.0, 0.05},
		{"hauteur libre du passage", up (xMid, 2.95 + 0.17, 6.5), 7.95, 0.0, 0.05},
		{"jour de l'arcade du choeur", east (xChoir, 3.0, 2.0) - west (xChoir, 3.0, 2.0), 3.25, 0.0, 0.03},
		{"longueur du choeur, entre doubleaux", 24.4 - 18.0, 6.43, -0.03, 0.01},
		{"jour des fenetres hautes", east (xWin, 3.45, 9.5) - west (xWin, 3.45, 9.5), 0.81, 0.0, 0.02},
		{"sommet des fenetres hautes", up (xWin, 3.45, 9.5), 10.79, 0.0, 0.05},
		{"jour des fenetres basses", east (xMid, 7.25, 3.0) - west (xMid, 7.25, 3.0), 0.9, 0.0, 0.02},
		{"appui des fenetres basses", down (xMid, 7.25, 3.0), 2.575, -0.015, 0.03},
		{"sommet du doubleau des bas-cotes", up (x1, 4.95, 4), 5.12, 0.0, 0.1},
		{"passage des murs boutants, hauteur", up (x1, 4.285, 6.3) - down (x1, 4.285, 6.3), 1.2, 0.0, 0.03},
		{"passage des murs boutants, largeur", north (x1, 4.285, 6.2) - south (x1, 4.285, 6.2), 0.52, 0.0, 0.02},
		{"mur des bas-cotes", south (xMid + 1.5, 9, 2) - north (xMid + 1.5, 4.5, 2), 0.93, -0.08, 0.02},
		{"mur de facade", west (0.5, 2.0, 7.0) - east (-9, 2.0, 7.0), 1.67, 0.0, 0.02},
		{"portail, largeur entre tableaux", north (-0.6, 0.6, 1.5) - south (-0.6, -0.6, 1.5), 2.30, 0.0, 0.03},
		{"largeur hors oeuvre", south (xMid + 1.5, 9, 2) - north (xMid + 1.5, -9, 2), 14.6, 0.0, 0.05},
		{"longueur dans oeuvre", east (1, 0, 1.5) - west (1, 1.0, 9.0), 29.05, -0.81, 0.05},
	};
	for (const Cote &c : cotes)
		EXPECT_NEAR (c.model, c.source + c.gap, c.tolerance) << c.name;
}

TEST (TEST_cgarchi_gothic_small_church, every_opening_is_free)
{
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {}, sg::GrammarParameters {{"travees", "3"}, {"vantaux", "non"}, {"largeur", "8"}, {"hauteur", "13.5"}}, kSmall})
	{
		const Model m = ModelOf (params);
		const std::vector<Facet> &f = m.facets;
		const auto v = [&] (const char *name) { return m.values.at (name); };
		const double W = v ("largeur"), A = v ("basCote"), t = v ("travee"), T = v ("choeur"), e = v ("epaisseur"), S = v ("naissance"), z = v ("tailloir"), sol = v ("solTriforium");
		const int n = static_cast<int> (std::lround (v ("travees")));
		const double yIn = W / 2 - 0.335 * e, yOut = yIn + e, yWall = W / 2 + A, xEst = n * t + T;
		for (const double c : {-1.0, 1.0})
		{
			for (int d = 0; d < 2 * n + 2; ++d)
			{
				const double x = d < 2 * n ? (d + 0.5) * t / 2 : n * t + (d - 2 * n + 0.5) * T / 2;
				EXPECT_TRUE (gc::Free (f, {x, 0.3 * c, S + 0.9}, {x, c * (yWall + 9), S + 0.95})) << "fenetre haute " << x << " " << c;
				const double high = (sol + S - 0.25) / 2;
				if (d < 2 * n)
					EXPECT_NEAR (Reach (f, {x + 0.25, 0.3 * c, high}, {0, c, 0}), yOut - 0.19 - 0.3, 0.02) << "arc du triforium " << x << " " << c;
			}
			for (int k = 0; k < n; ++k)
			{
				const double x = (k + 0.5) * t;
				EXPECT_TRUE (gc::Free (f, {x, 0, 1.5}, {x, c * (yWall - 0.05), 1.5})) << "grande arcade " << x;
				EXPECT_TRUE (gc::Free (f, {x + 0.11, c * (W / 2 + 0.5), z + 0.3}, {x + 0.11, c * (yWall + 9), z + 0.35})) << "fenetre basse " << x;
			}
			EXPECT_TRUE (gc::Free (f, {n * t + 0.6 * T, 0, 1.5}, {n * t + 0.6 * T, c * (yWall - 0.05), 1.5})) << "arcade du choeur";
			EXPECT_TRUE (gc::Free (f, {xEst - T / 2 + 0.11, c * (yOut + 0.5), z + 0.3}, {xEst - T / 2 + 0.11, c * (yWall + 9), z + 0.35})) << "fenetre du choeur";
			const double yEast = (yOut + yWall) / 2;
			EXPECT_TRUE (gc::Free (f, {0.6, c * yEast, z + 0.4}, {xEst + 20, c * yEast, z + 0.42})) << "bas-cote, de la facade a sa fenetre de l'est";
			EXPECT_TRUE (gc::Free (f, {0.4, c * (yIn + 0.26 + (yOut - 0.19 - yIn - 0.26) / 2), sol + 0.9}, {xEst - 0.1, c * (yIn + 0.26 + (yOut - 0.19 - yIn - 0.26) / 2), sol + 0.9})) << "passage du triforium";
			EXPECT_TRUE (gc::Free (f, {0.4, c * (yOut + 0.77), std::max (sol + 0.19, z + 0.0) + 0.9}, {xEst - 0.4, c * (yOut + 0.77), std::max (sol + 0.19, z + 0.0) + 0.9})) << "passage des murs boutants";
			EXPECT_TRUE (gc::Free (f, {-9, c * 0.6, 1.5}, {xEst, c * 0.6, 1.5})) << "porte et nef";
		}
		EXPECT_TRUE (gc::Free (f, {-9, -W / 2 - A / 2, z + 0.4}, {2, -W / 2 - A / 2, z + 0.4})) << "fenetre de la facade";
	}
}

TEST (TEST_cgarchi_gothic_small_church, the_halves_mirror_each_other_but_for_the_west_window)
{
	const Model m = ModelOf (kShort);
	const auto cells = [&] (double side) {
		std::set<std::array<long, 3>> keys;
		for (const Piece &p : m.pieces)
			if (p.terminal != "gothique.dalle" || p.v[0][0] > 0.2)
				for (const V3 &v : p.v)
					keys.insert ({std::lround (v[0] * 1e4), std::lround (side * v[1] * 1e4), std::lround (v[2] * 1e4)});
		return keys;
	};
	const std::set<std::array<long, 3>> north = cells (1), south = cells (-1);
	std::size_t alone = 0;
	V3 where {};
	for (const std::array<long, 3> &k : north)
	{
		bool found = false;
		for (long a = -1; a <= 1 && !found; ++a)
			for (long b = -1; b <= 1 && !found; ++b)
				for (long c = -1; c <= 1 && !found; ++c)
					found = south.count ({k[0] + a, k[1] + b, k[2] + c}) != 0;
		if (!found && ++alone == 1)
			where = {k[0] * 1e-4, k[1] * 1e-4, k[2] * 1e-4};
	}
	EXPECT_GT (north.size (), 5000u);
	EXPECT_EQ (alone, 0u) << At (where);
}

// Angle entre deux faces voisines d'une surface courbe, hors de la ligne de clef d'un voutain, qui est une arete vive.
TEST (TEST_cgarchi_gothic_small_church, curved_faces_stay_under_the_smoothing_angle)
{
	const Model m = ModelOf (kShort);
	const gc::UpRay inside (m.facets);
	const auto degrees = [] (const Facet &g, const Facet &h) { return std::acos (std::clamp (gc::Dot (g.n, h.n), -1.0, 1.0)) * 180.0 / 3.14159265358979323846; };
	std::vector<std::size_t> first = {0};
	for (const Piece &p : m.pieces)
		first.push_back (first.back () + p.f.size ());
	const auto pairs = [&] (std::size_t piece, const auto &visit) {
		const Piece &p = m.pieces[piece];
		std::map<std::pair<std::size_t, std::size_t>, std::size_t> edges;
		for (std::size_t i = 0; i < p.f.size (); ++i)
			for (std::size_t k = 0; k < 3; ++k)
			{
				const std::size_t a = p.f[i][k], b = p.f[i][(k + 1) % 3];
				if (const auto other = edges.find ({b, a}); other != edges.end ())
					visit (a, b, m.facets[first[piece] + i], m.facets[first[piece] + other->second]);
				else
					edges[{a, b}] = i;
			}
	};
	std::size_t webs = 0, near = 0, ridges = 0, shafts = 0;
	for (const gc::VaultRange &v : gc::VaultsOf (m))
		for (std::size_t w = 0; w < v.Webs (); ++w)
		{
			const Piece &p = m.pieces[v.Web (w)];
			const std::size_t columns = gc::WebSteps (m) + (v.AgainstWall (w) ? 3 : 1), rows = p.v.size () / 2 / columns;
			std::size_t ridge = 0;
			for (std::size_t r = 1; r < rows; ++r)
				ridge = p.v[r * columns][2] > p.v[ridge * columns][2] ? r : ridge;
			pairs (v.Web (w), [&] (std::size_t a, std::size_t b, const Facet &g, const Facet &h) {
				if (g.matter != Matter::Plaster || h.matter != Matter::Plaster)
					return;
				// Les rangs pris dans une nervure ou dans le mur ne se voient pas.
				const V3 middle {(p.v[a][0] + p.v[b][0]) / 2 + 3.1e-6, (p.v[a][1] + p.v[b][1]) / 2 + 1.7e-6, (p.v[a][2] + p.v[b][2]) / 2 - 2e-3};
				if (inside.From (middle).winding > 0)
					return;
				if (a / columns == ridge && b / columns == ridge)
				{
					++ridges;
					return;
				}
				// Le long de la ligne de clef, ou le voutain se vrille, quelques coupes plient jusqu'a 36 degres.
				const V3 &from = p.v[ridge * columns], along = gc::Sub (p.v[ridge * columns + columns - 1], from), off = gc::Sub (middle, from);
				const bool close = std::fabs (along[0] * off[1] - along[1] * off[0]) / std::hypot (along[0], along[1]) < 0.45;
				++webs;
				near += close && degrees (g, h) >= 22.0 ? 1 : 0;
				EXPECT_LT (degrees (g, h), close ? 36.0 : 22.0) << "voutain" << At (middle);
			});
		}
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		if (const Piece &p = m.pieces[i]; p.terminal == "roman.tournee" || (p.terminal == "gothique.pile" && p.v[0][0] > 1.0))
			pairs (i, [&] (std::size_t a, std::size_t b, const Facet &g, const Facet &h) {
				if (std::fabs (p.v[a][2] - p.v[b][2]) < 1.0 || std::fabs (g.n[2]) > 1e-6 || std::fabs (h.n[2]) > 1e-6)
					return;
				++shafts;
				EXPECT_LT (degrees (g, h), 22.0) << p.terminal << At (p.v[a]);
			});
	EXPECT_GT (webs, 2000u);
	EXPECT_LT (near, webs / 50);
	EXPECT_GT (ridges, 100u);
	EXPECT_GT (shafts, 500u);
}

// ------------------------------------------------------------------ refus

namespace
{

struct Refusal
{
	std::string subject, message;
};

std::optional<Refusal> RefusalOf (const sg::GrammarParameters &params)
{
	try
	{
		sg::MeshSink sink;
		sg::Derive (sg::Instantiate (sg::GothicSmallChurchGrammar (), params), sink);
	}
	catch (const sg::GrammarError &e)
	{
		return Refusal {e.Subject (), e.what ()};
	}
	return std::nullopt;
}

} // namespace

// Un reglage refuse : le sujet, et pour chaque conseil du message, un reglage qui le suit et qui est admis.
TEST (TEST_cgarchi_gothic_small_church, each_refusal_names_its_subject_and_its_advice_leads_to_a_church)
{
	struct Case
	{
		sg::GrammarParameters params;
		const char *subject, *excerpt;
		std::vector<sg::GrammarParameters> cures;
	};
	const std::vector<Case> cases = {
		{{{"basCote", "4.5"}, {"hauteur", "14.5"}, {"largeur", "7"}, {"naissance", "11.4"}, {"solTriforium", "5.7"}, {"travees", "2"}}, "basCote", "appentis de plus de 45 degres", {{{"basCote", "5"}}, {{"naissance", "10.9"}}}},
		{{{"basCote", "4.3"}, {"choeur", "7.1"}, {"largeur", "5.9"}, {"travee", "4.2"}, {"travees", "2"}, {"triforium", "non"}}, "naissance", "appentis trop plat", {{{"naissance", "8.5"}}, {{"choeur", "3.8"}}, {{"basCote", "3.8"}}}},
		{{{"basCote", "4"}, {"epaisseur", "0.9"}, {"travees", "2"}}, "basCote", "berceau du bout des bas-cotes qui touche l'appentis", {{{"basCote", "3.7"}}, {{"tailloir", "3"}}, {{"naissance", "8.6"}}}},
		{{{"basCote", "4.5"}, {"choeur", "3.5"}, {"hauteur", "14.5"}, {"largeur", "7"}, {"naissance", "10.5"}, {"solTriforium", "7"}, {"travees", "2"}}, "choeur", "choeur trop court pour la largeur des bas-cotes", {{{"choeur", "3.7"}}, {{"basCote", "4.2"}}}},
		{{{"basCote", "4.5"}, {"choeur", "8.9"}, {"hauteur", "13"}, {"largeur", "5.4"}, {"naissance", "10.5"}, {"solTriforium", "7"}, {"travees", "2"}}, "choeur", "choeur trop long pour la hauteur de la voute", {{{"choeur", "8.7"}}, {{"hauteur", "13.1"}}}},
		{{{"basCote", "2.9"}, {"epaisseur", "0.8"}, {"hauteur", "14.5"}, {"largeur", "7"}, {"naissance", "10.5"}, {"solTriforium", "7"}, {"travees", "2"}, {"triforium", "non"}}, "choeur", "choeur trop long pour la largeur des bas-cotes", {{{"choeur", "5.2"}}, {{"basCote", "3.4"}}}},
		{{{"basCote", "3.8"}, {"largeur", "5.1"}, {"naissance", "9.3"}, {"travees", "2"}, {"triforium", "non"}}, "hauteur", "fenetres hautes sans hauteur sous la voute", {{{"hauteur", "11.7"}}, {{"naissance", "9.2"}}}},
		{{{"epaisseur", "0.7"}, {"fut", "0.5"}, {"travees", "2"}, {"triforium", "non"}}, "solTriforium", "grandes arcades plus hautes que le sol du triforium", {{{"solTriforium", "5.7"}}, {{"tailloir", "3.1"}}, {{"travee", "4.4"}}}},
		{{{"epaisseur", "1.2"}, {"solTriforium", "6"}, {"travee", "4.7"}, {"travees", "2"}}, "naissance", "passage des murs boutants plus haut que l'appentis", {{{"naissance", "8.3"}}, {{"solTriforium", "5.9"}}, {{"basCote", "3.7"}}}},
		{{{"choeur", "5.2"}, {"epaisseur", "0.9"}, {"naissance", "8.6"}, {"solTriforium", "8.7"}, {"travees", "2"}, {"triforium", "non"}}, "solTriforium", "sol du triforium trop haut sous la voute", {{{"solTriforium", "6.3"}}, {{"naissance", "11"}, {"hauteur", "14.2"}}}},
		{{{"basCote", "3.5"}, {"hauteur", "14.5"}, {"largeur", "6.4"}, {"naissance", "10.5"}, {"solTriforium", "7"}, {"tailloir", "2.3"}, {"travee", "8"}, {"travees", "2"}, {"triforium", "non"}}, "travee", "travee trop longue pour la largeur des bas-cotes", {{{"travee", "6.5"}}, {{"basCote", "4"}}}},
		{{{"basCote", "3.6"}, {"largeur", "6"}, {"solTriforium", "6.5"}, {"travees", "2"}}, "solTriforium", "triforium trop bas sous la voute", {{{"solTriforium", "5.9"}}, {{"naissance", "8.8"}}}},
		{{{"basCote", "3.7"}, {"choeur", "7.4"}, {"travees", "2"}}, "choeur", "voute du bas-cote du choeur qui touche l'appentis", {{{"choeur", "7.2"}}, {{"tailloir", "3.1"}}, {{"naissance", "8.3"}}}},
		{{{"epaisseur", "0.8"}, {"fut", "1.1"}, {"travee", "4.9"}, {"travees", "2"}}, "solTriforium", "voute du bas-cote plus haute que le sol du triforium", {{{"solTriforium", "5.7"}}, {{"tailloir", "3.1"}}}},
		{{{"basCote", "4.8"}, {"choeur", "4.5"}, {"epaisseur", "0.8"}, {"fut", "1"}, {"hauteur", "13.5"}, {"largeur", "7.2"}, {"naissance", "8.6"}, {"solTriforium", "6.3"}, {"tailloir", "4.1"}, {"travee", "3.5"}, {"travees", "2"}}, "naissance", "voute du bas-cote qui touche l'appentis", {{{"naissance", "10.3"}}, {{"tailloir", "3.3"}}}},
		{{{"choeur", "3.9"}, {"hauteur", "10.7"}, {"travees", "2"}}, "hauteur", "voute plus basse que le plein cintre", {{{"hauteur", "10.8"}}, {{"naissance", "8.1"}}, {{"largeur", "5.8"}}}},
		{{{"hauteur", "14.1"}, {"largeur", "6.4"}, {"travee", "4"}, {"travees", "2"}}, "hauteur", "voute trop haute pour sa largeur", {{{"hauteur", "12.7"}}, {{"naissance", "9.6"}}, {{"largeur", "8.3"}}}},
		{{{"basCote", "4.8"}, {"choeur", "6"}, {"hauteur", "13"}, {"largeur", "5.4"}, {"naissance", "10.5"}, {"solTriforium", "8"}, {"tailloir", "2"}, {"travee", "8.9"}, {"travees", "2"}, {"triforium", "non"}}, "travee", "travee trop longue pour la hauteur de la voute", {{{"travee", "8.7"}}, {{"hauteur", "13.1"}}}},
	};
	// Une contrainte de plus dans la grammaire veut son cas ici.
	const std::string text (sg::GothicSmallChurchGrammarText ());
	std::size_t required = 0;
	for (std::size_t at = text.find ("\nrequire "); at != std::string::npos; at = text.find ("\nrequire ", at + 1))
		++required;
	EXPECT_EQ (cases.size (), required);
	for (const Case &c : cases)
	{
		const std::optional<Refusal> refusal = RefusalOf (c.params);
		ASSERT_TRUE (refusal) << c.excerpt;
		EXPECT_EQ (refusal->subject, c.subject) << c.excerpt;
		EXPECT_NE (refusal->message.find (c.excerpt), std::string::npos) << refusal->message;
		for (const sg::GrammarParameters &cure : c.cures)
		{
			sg::GrammarParameters params = c.params;
			for (const auto &[key, value] : cure)
				params[key] = value;
			const std::optional<Refusal> still = RefusalOf (params);
			EXPECT_FALSE (still) << c.excerpt << ", " << cure.begin ()->first << " : " << (still ? still->message : "");
		}
	}
}

// ------------------------------------------------------------------ domaine

// Au hasard dans tout le domaine : un refus est une contrainte de la grammaire, qui nomme un reglage, jamais l'echec d'une piece.
TEST (TEST_cgarchi_gothic_small_church, no_setting_fails_inside_a_piece)
{
	std::mt19937 generator (11);
	const auto u = [&] { return generator () / 4294967296.0; };
	const auto real = [&] (double a, double b) { return a + (b - a) * u (); };
	std::size_t admitted = 0;
	for (int i = 0; i < 8000; ++i)
	{
		const double W = real (5, 9), A = real (2.5, 5), S = real (5, 12), z = real (2, 5), t = real (3.5, std::min (9.0, 2.0 * A)), T = real (3.5, std::min (9.0, 2.0 * A));
		const std::vector<std::pair<std::string, double>> reals = {{"largeur", W}, {"basCote", A}, {"travee", t}, {"choeur", T}, {"hauteur", std::clamp (S + W / 2 + real (-0.4, 2), 9.0, 16.0)},
			{"naissance", S}, {"tailloir", z}, {"solTriforium", std::clamp (z + 0.6 * t + real (-0.5, 1.5), 4.5, 9.0)}, {"fut", real (0.5, 1.1)}, {"epaisseur", real (0.7, 1.2)}};
		sg::GrammarParameters params = {{"travees", "2"}, {"segments", "16"}, {"charpente", "non"}, {"triforium", u () < 0.5 ? "non" : "jumele"}};
		std::string text;
		for (const auto &[key, value] : reals)
		{
			params[key] = std::to_string (value);
			text += " " + key + "=" + params[key];
		}
		try
		{
			sg::MeshSink sink;
			sg::Derive (sg::Instantiate (sg::GothicSmallChurchGrammar (), params), sink);
			++admitted;
		}
		catch (const sg::GrammarError &error)
		{
			EXPECT_TRUE (error.Category () == sg::ErrorCategory::Contrainte && params.count (error.Subject ()) != 0) << error.what () << "\n" << text;
		}
	}
	EXPECT_GT (admitted, 400u);
}

class GothicSmallChurchDomain : public ::testing::TestWithParam<unsigned>
{
};

TEST_P (GothicSmallChurchDomain, every_setting_gives_a_sound_church_or_a_named_constraint)
{
	std::mt19937 generator (GetParam ());
	const auto real = [&] (double a, double b) { return std::to_string (a + (b - a) * (generator () / 4294967296.0)); };
	const auto pick = [&] (std::initializer_list<const char *> values) { return std::string (*(values.begin () + generator () % values.size ())); };
	std::size_t admitted = 0;
	for (int attempt = 0; attempt < 400 && admitted < 2; ++attempt)
	{
		const sg::GrammarParameters params = {
			{"largeur", real (5, 9)}, {"basCote", real (2.5, 5)}, {"travee", real (3.5, 9)}, {"travees", "2"}, {"choeur", real (3.5, 9)}, {"hauteur", real (9, 16)},
			{"naissance", real (5, 12)}, {"tailloir", real (2, 5)}, {"solTriforium", real (4.5, 9)}, {"triforium", pick ({"jumele", "jumele", "non"})}, {"fut", real (0.5, 1.1)},
			{"epaisseur", real (0.7, 1.2)}, {"contrefort", real (0.4, 1.5)}, {"comble", real (0.4, 1.2)}, {"vantaux", pick ({"ouverts", "fermes", "non"})},
			{"vitrages", pick ({"oui", "non"})}, {"charpente", pick ({"oui", "oui", "non"})}, {"segments", pick ({"16", "24", "32"})}};
		std::string text;
		for (const auto &[key, value] : params)
			text += key + "=" + value + " ";
		Model m;
		try
		{
			m = ModelOf (params);
		}
		catch (const sg::GrammarError &e)
		{
			EXPECT_EQ (e.Category (), sg::ErrorCategory::Contrainte) << e.what () << "\n" << text;
			continue;
		}
		++admitted;
		for (const Piece &p : m.pieces)
			EXPECT_EQ (gc::Defect (p), "") << p.terminal << "\n" << text;
		const gc::Overlaps clean = gc::OverlapsOf (m);
		EXPECT_LT (clean.visible, 1e-4) << clean.terminals << At (clean.where) << "\n" << text;
		const gc::Union u = gc::UnionOf (m.facets, 0.05);
		EXPECT_EQ (u.solids, 1u) << At (u.apart) << "\n" << text;
		EXPECT_EQ (u.negative, 0u) << At (u.folded) << "\n" << text;
		EXPECT_EQ (gc::Folded (m, 0.02), "") << text;
		EXPECT_EQ (Attics (u), "") << text;
		EXPECT_EQ (Misplaced (m), "") << text;
		EXPECT_EQ (BaredWalls (m).open, 0u) << text;
		for (const auto &[name, e] : Exposures (m))
			EXPECT_EQ (e.open, 0u) << name << At (e.where) << "\n" << text;
	}
	EXPECT_GT (admitted, 0u);
}

INSTANTIATE_TEST_SUITE_P (TEST_cgarchi_gothic_small_church, GothicSmallChurchDomain, ::testing::Range (0u, 24u));

// ------------------------------------------------------------------ fautes vues

TEST (TEST_cgarchi_gothic_small_church, the_checks_see_a_spoiled_church)
{
	// Bandeau au nu du mur : deux faces dans un plan.
	EXPECT_GT (gc::OverlapsOf (Altered ("let saillieBandeau = 0.09", "let saillieBandeau = 0")).visible, 1.0);
	const Model sound = ModelOf (kShort);
	const std::vector<std::size_t> first = gc::FirstFacets (sound);
	std::size_t hip = 0, lean = 0;
	for (std::size_t i = 0; i < sound.pieces.size (); ++i)
		if (sound.facets[first[i]].matter == Matter::Tile)
			(sound.pieces[i].terminal == "gothique.croupe" ? hip : lean) = i;
	const std::vector<gc::VaultRange> vaults = gc::VaultsOf (sound);
	// Croupe levee de 0,5 m : elle flotte.
	EXPECT_EQ (gc::UnionOf (Shifted (sound, {hip}, {0, 0, 0.5}).facets, 0.05).solids, 2u);
	// Pieces deplacees de 0,5 m sans se detacher du reste.
	EXPECT_EQ (Misplaced (sound), "");
	struct Move
	{
		const char *what;
		std::size_t piece;
		V3          by;
	};
	const std::size_t naveWallRib = vaults[0].first, apseWallRib = vaults[3].first + 2, aisleWallRib = vaults[4].first;
	for (const Move &move : {Move {"croupe a l'ouest", hip, {-0.5, 0, 0}}, Move {"croupe en bas", hip, {0, 0, -0.5}}, Move {"appentis a l'ouest", lean, {-0.5, 0, 0}},
	                         Move {"appentis en bas", lean, {0, 0, -0.5}}, Move {"formeret en haut", naveWallRib, {0, 0, 0.5}}, Move {"formeret dans le mur", naveWallRib, {0, -0.5, 0}},
	                         Move {"formeret de l'abside dans le mur", apseWallRib, {0.5, 0, 0}}, Move {"formeret du bas-cote en haut", aisleWallRib, {0, 0, 0.5}},
	                         Move {"doubleau a l'est", vaults[1].first + 4, {0.5, 0, 0}}, Move {"ogive en haut", vaults[0].first + 5, {0, 0, 0.5}}})
		EXPECT_NE (Misplaced (Shifted (sound, {move.piece}, move.by)), "") << move.what;
	// Une voute entiere, ou ses pieds larges comme ceux d'un mur sans tailloir.
	std::vector<std::size_t> whole (vaults[0].Size ());
	for (std::size_t i = 0; i < whole.size (); ++i)
		whole[i] = vaults[0].first + i;
	EXPECT_NE (Misplaced (Shifted (sound, whole, {0, 0, -0.5})), "");
	EXPECT_EQ (gc::FootGaps (sound, 0.02).open, 0u);
	for (const auto &[from, to] : {std::pair {"let demiTableMilieu = 0.21", "let demiTableMilieu = 0.12"}, std::pair {"let demiTableBasse = 0.25", "let demiTableBasse = 0.12"}})
		EXPECT_EQ (gc::FootGaps (Altered (from, to), 0.02).open, 0u) << to;   // les pieds suivent le tailloir
	EXPECT_GT (gc::FootGaps (Altered ("let tableBasse(i, dehors) = if i >= travees then demiTableChoeur else if dehors > 0 then demiTableBasse", "let tableBasse(i, dehors) = if i >= travees then demiTableChoeur else if dehors > 0 then 0.5"), 0.02).open, 0u);
	EXPECT_GT (gc::FootGaps (Altered ("    demiTables = serie [demiTable, demiTableMilieu, demiTable, demiTable, demiTableMilieu, demiTable]", "    demiTables = serie [demiTable, 0.5, demiTable, demiTable, 0.5, demiTable]"), 0.02).open, 0u);
	EXPECT_GT (gc::FootGaps (Altered ("    demiTables = serie [demiTable, demiTableMilieu, demiTableMilieu, demiTableMilieu, demiTableMilieu, demiTable]", "    demiTables = serie [demiTable, 0.5, 0.5, 0.5, 0.5, demiTable]"), 0.02).open, 0u);
	EXPECT_EQ (BaredWalls (sound).open, 0u);
	EXPECT_GT (BaredWalls (Altered ("max(voutain / 2, 1.5 * avanceMur", "max(0, 0 * avanceMur")).open, 0u);
	// Contrefort de l'est de largeur fixe, 0,8 m : a 0,82 m d'epaisseur, sa face est dans le plan du mur du bout.
	EXPECT_GT (gc::OverlapsOf (Altered ("position = c * (yBInt + e / 2) + e / 2 - retraitEst m\n    epaisseur = e - 2 * retraitEst m", "position = c * (yBInt + e / 2) + 0.4 m\n    epaisseur = 0.8 m", kThin)).visible, 0.1);
	// Bords du tailloir et du rouleau dans un plan.
	EXPECT_GT (gc::OverlapsOf (Altered ("if ecartTailloir > -0.015", "if ecartTailloir > 1", kFlush)).visible, 1e-3);
	// Comble ouvert : la croupe de 0,5 m a l'est laisse un jour au pignon.
	EXPECT_NE (Attics (gc::UnionOf (Shifted (sound, {hip}, {0.5, 0, 0}).facets, 0.05)), "");
	// Un appui plus haut bouche le bas des fenetres hautes.
	const auto sill = [] (const Model &m) { return gc::Free (m.facets, {1.125, 0.3, 9.0}, {1.125, 12, 9.05}); };
	EXPECT_TRUE (sill (ModelOf (kShort)));
	EXPECT_FALSE (sill (Altered ("let appuiHaut = S + 0.59", "let appuiHaut = S + 0.95")));
}

// ------------------------------------------------------------------ matieres

TEST (TEST_cgarchi_gothic_small_church, each_piece_has_its_matter)
{
	std::map<std::string, std::set<Matter>> found;
	for (const Facet &f : ModelOf (kPlain).facets)
		found[f.terminal].insert (f.matter);
	EXPECT_EQ (found["gothique.voute"], (std::set<Matter> {Matter::CutStone, Matter::Plaster, Matter::Rubble}));
	EXPECT_EQ (found["gothique.voute_abside"], (std::set<Matter> {Matter::CutStone, Matter::Plaster, Matter::Rubble}));
	EXPECT_EQ (found["gothique.rouleau"], std::set<Matter> {Matter::CutStone});
	EXPECT_EQ (found["gothique.croupe"], std::set<Matter> {Matter::Tile});
	EXPECT_EQ (found["roman.panneau"], (std::set<Matter> {Matter::Glass, Matter::Iron}));
	EXPECT_EQ (found["roman.bois"], std::set<Matter> {Matter::Timber});
	const auto materials = [] (const sg::GrammarParameters &p) { return cgarchi::DeriveRomanesque (sg::GothicSmallChurchGrammar (), p).mesh->GetNMaterials (); };
	EXPECT_EQ (materials ({{"materiaux", "non"}}), 0u);
	EXPECT_EQ (materials ({}), 7u);                       // sans verre
	EXPECT_EQ (materials ({{"vitrages", "oui"}}), 8u);
}

TEST (TEST_cgarchi_gothic_small_church, the_images_are_neither_stretched_nor_mirrored)
{
	sg::MeshSink sink;
	sg::Derive (sg::Instantiate (sg::GothicSmallChurchGrammar (), kPlain), sink);
	std::size_t faces = 0;
	for (const sg::MeshPart &part : sink.Parts ())
	{
		if (part.terminal.rfind ("gothique.", 0) != 0)
			continue;   // les autres : tu_cgarchi_romanesque_uv.cpp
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
			ASSERT_LT ((q[1][0] - q[0][0]) * (q[2][1] - q[0][1]) - (q[1][1] - q[0][1]) * (q[2][0] - q[0][0]), 1e-12) << part.terminal;
		}
	}
	EXPECT_GT (faces, 30000u);
}

// ------------------------------------------------------------------ forme et impression

TEST (TEST_cgarchi_gothic_small_church, the_catalogue_entry_mirrors_the_grammar)
{
	const std::vector<ParametricShapeEntry> shapes = cgarchi::GothicParametricShapes ();
	const auto entry = std::find_if (shapes.begin (), shapes.end (), [] (const ParametricShapeEntry &e) { return std::string (e.id) == "shape.gothic.small_church"; });
	ASSERT_NE (entry, shapes.end ());
	EXPECT_STREQ (entry->name, "Gothic Small Church");
	EXPECT_STREQ (entry->category, "gothic");
	std::unique_ptr<IParameterized> made = entry->make ();
	auto *shape = dynamic_cast<Church *> (made.get ());
	ASSERT_NE (shape, nullptr);
	EXPECT_EQ (shape->LastError (), "");
	const sg::Instance byDefault = sg::Instantiate (sg::GothicSmallChurchGrammar (), {});
	EXPECT_EQ (cgarchi::GothicSmallChurchGrammarParameters (Church::Settings ()), byDefault.parameters);
	EXPECT_EQ (shape->GetParameters ().size (), byDefault.parameters.size ());
	sg::MeshSink sink;
	sg::Derive (byDefault, sink);
	EXPECT_EQ (shape->GetMesh ()->GetVertices (), sink.Vertices ());
	EXPECT_EQ (shape->GetMesh ()->GetNFaces (), sink.FaceCount ());
	EXPECT_LT (sink.FaceCount (), 110000u);

	// Bornes de la forme : admises par la grammaire, refusees juste au-dela.
	const auto domain = [] (const char *name, const std::string &value) {
		try { sg::Instantiate (sg::GothicSmallChurchGrammar (), {{name, value}}); }
		catch (const sg::GrammarError &e) { return e.Category () == sg::ErrorCategory::Contrainte; }
		return true;
	};
	for (const Church::FloatRange &r : Church::FloatRanges ())
	{
		EXPECT_TRUE (domain (r.grammar, std::to_string (r.min)) && domain (r.grammar, std::to_string (r.max))) << r.name;
		EXPECT_FALSE (domain (r.grammar, std::to_string (r.min - 0.01f)) || domain (r.grammar, std::to_string (r.max + 0.01f))) << r.name;
	}
	for (const Church::IntRange &r : Church::IntRanges ())
	{
		EXPECT_TRUE (domain (r.grammar, std::to_string (r.min)) && domain (r.grammar, std::to_string (r.max))) << r.name;
		EXPECT_FALSE (domain (r.grammar, std::to_string (r.min - 1)) || domain (r.grammar, std::to_string (r.max + 1))) << r.name;
	}
}

TEST (TEST_cgarchi_gothic_small_church, the_shape_applies_its_parameters_and_reports_refusals)
{
	Church shape;
	const std::vector<float> reference = shape.GetMesh ()->GetVertices ();
	const std::size_t count = shape.GetParameters ().size ();
	EXPECT_EQ (count, 19u);
	for (std::size_t i = 0; i < count; ++i)
	{
		Church changed;
		std::vector<Parameter> parameters = changed.GetParameters ();
		Parameter &p = parameters[i];
		if (p.GetName () == "Materials")
			continue;
		if (p.GetType () == Parameter::FLOAT)
			p.SetFloat (p.GetFloat () * (p.GetName () == "Triforium floor" ? 1.005f : 0.995f));   // plus bas, son sol toucherait les arcades
		else
			p.SetInt (p.GetInt () == 0 ? 1 : p.GetInt () == 32 ? 24 : p.GetInt () - 1);
		changed.Regenerate ();
		EXPECT_EQ (changed.LastError (), "") << p.GetName ();
		EXPECT_NE (changed.GetMesh ()->GetVertices (), reference) << p.GetName ();
	}

	Church::Settings s;
	s.vaultCrown = 10.0f;
	shape.SetSettings (s);
	shape.Regenerate ();
	EXPECT_EQ (shape.GetMesh ()->GetNFaces (), 0u);
	EXPECT_EQ (shape.PieceCount (), 0u);
	EXPECT_EQ (shape.LastError ().find ("contrainte (hauteur) : "), 0u) << shape.LastError ();

	s = Church::Settings ();
	s.aisleWidth = std::numeric_limits<float>::quiet_NaN ();
	s.segments = 1 << 20;
	s.bays = -3;
	s.triforium = s.doorLeaves = s.materials = s.timbers = 9;
	s.glazing = -1;
	shape.SetSettings (s);
	shape.Regenerate ();
	EXPECT_EQ (shape.LastError (), "");
	const Church::Settings &kept = shape.GetSettings ();
	EXPECT_EQ (kept.aisleWidth, 3.5f);
	EXPECT_EQ (kept.segments, 64);
	EXPECT_EQ (kept.bays, 2);
	EXPECT_EQ (kept.triforium, 1);
	EXPECT_EQ (kept.doorLeaves, 2);
	EXPECT_EQ (kept.materials, 2);
	EXPECT_EQ (kept.timbers, 1);
	EXPECT_EQ (kept.glazing, 0);
}

TEST (TEST_cgarchi_gothic_small_church, the_printed_church_takes_tiles_and_refuses_stones)
{
	Church shape;
	Church::Settings s;
	s.bays = 2;
	s.glazing = 0;
	shape.SetSettings (s);
	shape.Regenerate ();
	const std::vector<float> shown = shape.GetMesh ()->GetVertices ();
	cgarchi::PrintOptions tiled, plain, stones;
	plain.relief = false;
	stones.stones = true;
	for (const cgarchi::PrintFormat format : {cgarchi::PrintFormat::Stl, cgarchi::PrintFormat::Glb, cgarchi::PrintFormat::ThreeMf})
	{
		const cgarchi::PrintFile file = cgarchi::BuildPrintFile (shape, format, tiled, "piece"), flat = cgarchi::BuildPrintFile (shape, format, plain, "piece");
		ASSERT_TRUE (file.relief.has_value ());
		EXPECT_GT (file.relief->panels, 0u);
		EXPECT_EQ (file.triangles, flat.triangles + file.relief->triangles);
		EXPECT_EQ (file.notes, (std::vector<std::string> {"vitrages omis", "charpente omise"}));
		EXPECT_THROW (cgarchi::BuildPrintFile (shape, format, stones, "piece"), std::invalid_argument);
	}
	EXPECT_EQ (shape.GetMesh ()->GetVertices (), shown);

	const cgarchi::RomanesqueDerivation d = shape.DeriveForPrint (tiled);
	std::vector<std::string> names;
	for (const cgarchi::PrintMatter &m : cgarchi::BuildThreeMf (*d.mesh, d.parts, "eglise").matters)
		names.push_back (m.name);
	EXPECT_EQ (names, (std::vector<std::string> {"dallage", "moellon", "enduit", "bois", "tuile", "pierre_taillee", "fer"}));
}
