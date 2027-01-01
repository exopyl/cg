#pragma once

// Controles des fenetres de l'eglise gothique : jours et pleins du remplage sur une grille de rayons, largeur des meneaux,
// prise dans les murs, verre et barlotieres. Les fenetres et l'epure sont recalculees ici depuis les reglages de l'edifice.
// Longueurs en metres.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "gothic_vault_checks.h"

namespace gothic_checks
{

constexpr double kMain = 0.25, kSecondary = 0.16, kLeastLight = 0.5;

struct Bay
{
	std::string name;
	V3          sill {};       // milieu de l'appui, dans le plan milieu du mur
	V3          along {}, out {};
	double      width = 0.0, height = 0.0, thickness = 0.0;   // height : de l'appui a la naissance
	bool        high = false;
	int         lights = 0;

	V3 At (double u, double z, double w) const
	{
		return {sill[0] + u * along[0] + w * out[0], sill[1] + u * along[1] + w * out[1], sill[2] + height + z};
	}
	// (u, z au-dessus de la naissance, w vers le dehors)
	V3 Local (const V3 &p) const
	{
		const V3 d = Sub (p, sill);
		return {Dot (d, along), d[2] - height, Dot (d, out)};
	}
	double Apex () const { return width * std::sqrt (3.0) / 2.0; }
};

// Regle des lancettes : `asked`, 0, 2 ou 4 ; aucun jour de moins de kLeastLight.
inline int LightsOf (double width, int asked)
{
	const bool four = asked == 4 || (asked == 0 && width >= 3.5 - 1e-6);
	if (four && width / 4.0 - (kMain + kSecondary) / 2.0 >= kLeastLight - 1e-6)
		return 4;
	return width / 2.0 - kMain >= kLeastLight - 1e-6 ? 2 : 1;
}

inline std::vector<Bay> WindowsOf (const Model &m)
{
	const auto v = [&m] (const char *name) { return m.values.at (name); };
	const double W = v ("largeur"), H = v ("elancement") * W, t = v ("travee") * W, A = v ("basCote") * W, wall = v ("murBasCote");
	const int bays = static_cast<int> (v ("travees")), asked = static_cast<int> (v ("lancettes"));
	const double equilateral = std::sqrt (3.0) / 2.0, tangent = std::sqrt (2.0) - 1.0, pan = 0.89 * W * tangent, X = bays * t, centre = X + W / 2.0 * tangent;
	const double sd = 0.89 * W, R = v ("brisure") * sd, c = R - sd / 2.0, hExt = std::sqrt (R * R - c * c), S = H - std::sqrt ((R - 0.4) * (R - 0.4) - c * c);
	const double upper = v ("appui") * H + v ("glacis"), lower = 0.15 * H, spring = v ("chapiteau") * H + 0.35;
	const double high = std::min (0.89 * t - 0.4, t - 1.02), low = std::min ({3.0, 0.5 * t, t - 1.7}), end = std::min ({2.8, 0.5 * A, A - 2.0});
	std::vector<Bay> windows;
	const auto add = [&] (const std::string &name, const V3 &at, const V3 &out, double width, double springing, double thickness, bool isHigh) {
		windows.push_back ({name, at, {-out[1], out[0], 0.0}, out, width, springing - at[2], thickness, isHigh, LightsOf (width, asked)});
	};
	for (const double side : {-1.0, 1.0})
		for (int k = 0; k < bays; ++k)
		{
			add ("nef", {(k + 0.5) * t, side * W / 2.0, upper}, {0.0, side, 0.0}, high, S + hExt - equilateral * 0.89 * t, 1.0, true);
			add ("bas-cote", {(k + 0.5) * t, side * (W / 2.0 + A + wall / 2.0), lower}, {0.0, side, 0.0}, low, spring, wall, false);
		}
	for (int i = 0; i < 5; ++i)
	{
		const double a = (-90.0 + 45.0 * i) * 3.14159265358979323846 / 180.0;
		const V3 out = {std::cos (a), std::sin (a), 0.0};
		const V3 at = {centre + W / 2.0 * out[0], W / 2.0 * out[1], 0.0};
		add ("abside, haut", {at[0], at[1], upper}, out, std::min (pan - 0.4, 2.0 * (W / 2.0 * tangent - 0.44)), S + hExt - equilateral * pan, 1.0, true);
		add ("abside, bas", {at[0], at[1], lower}, out, std::min ({low, 1.5 * (W / 2.0 - 0.5) * tangent, 2.0 * (W / 2.0 * tangent - 0.9)}), spring, 1.0, false);
	}
	add ("facade", {-0.475, 0.0, std::max (0.4 * H, 4.2 + 3.2 * equilateral + 0.6)}, {-1.0, 0.0, 0.0}, 5.2 / 12.0 * W, S, 1.05, true);
	for (const double side : {-1.0, 1.0})
	{
		add ("bas-cote, ouest", {-0.475, side * (W + A) / 2.0, lower}, {-1.0, 0.0, 0.0}, end, spring, 1.05, false);
		add ("bas-cote, est", {X - 0.01, side * (W + A) / 2.0, lower}, {1.0, 0.0, 0.0}, end, spring, 0.98, false);
	}
	return windows;
}

// Distance de (u, z) au bord d'une baie equilaterale d'axe `axis`, de portee `span` et retrecie de `inset` ; positive dedans.
inline double ArchDepth (double u, double z, double axis, double span, double inset, double height)
{
	const double half = span / 2.0;
	if (z <= 0.0)
		return std::min (half - inset - std::fabs (u - axis), z + height);
	return span - inset - std::hypot (std::fabs (u - axis) + half, z);
}

// Profondeur de (u, z) dans le jour qui le contient ; negative dans la pierre.
inline double LightDepth (const Bay &b, double u, double z)
{
	const double L = b.width;
	if (b.lights == 1)
		return ArchDepth (u, z, 0.0, L, 0.0, b.height);
	const auto eye = [&] (double axis, double span, double inset) { return span / 4.0 - inset - std::hypot (u - axis, z - span * std::sqrt (5.0) / 4.0); };
	double depth = eye (0.0, L, kMain / 2.0);
	for (const double side : {-1.0, 1.0})
	{
		const double axis = side * L / 4.0, lancet = ArchDepth (u, z, axis, L / 2.0, kMain / 2.0, b.height);
		if (b.lights == 2)
		{
			depth = std::max (depth, lancet);
			continue;
		}
		double inner = eye (axis, L / 2.0, kMain / 2.0);
		for (const double half : {-1.0, 1.0})
			inner = std::max (inner, ArchDepth (u, z, axis + half * L / 8.0, L / 4.0, kSecondary / 2.0, b.height));
		depth = std::max (depth, std::min (inner, lancet));
	}
	return depth;
}

constexpr double kReach = 0.35;   // demi-longueur des rayons, au-dela des faces d'un remplage

// Ce qu'un rayon peut rencontrer dans une fenetre : les faces proches du plan milieu du mur ; et le dedans de tout l'edifice.
struct Surround
{
	std::vector<Facet> facets;
	const UpRay       &inside;

	Surround (const std::vector<Facet> &all, const UpRay &inAll, const Bay &b) : inside (inAll)
	{
		const V3 low = {-b.width / 2.0 - 0.01, -b.height - 0.01, -kReach - 0.01}, high = {b.width / 2.0 + 0.01, b.Apex () + 0.01, kReach + 0.01};
		for (const Facet &f : all)
		{
			const std::array<V3, 3> q = {b.Local (f.p[0]), b.Local (f.p[1]), b.Local (f.p[2])};
			bool in = true;
			for (std::size_t k = 0; k < 3 && in; ++k)
				in = std::max ({q[0][k], q[1][k], q[2][k]}) >= low[k] && std::min ({q[0][k], q[1][k], q[2][k]}) <= high[k];
			if (in)
				facets.push_back (f);
		}
	}
};

// Le milieu du mur, ou est le remplage, se traverse en (u, z). Pres des nus, les voutes et les tailloirs debordent sur la baie.
// Un segment tout entier dans le mur ne traverse aucune face : son bout est juge aussi.
inline bool Through (const Surround &near, const Bay &b, double u, double z)
{
	const V3 a = b.At (u, z, kReach);
	return Free (near.facets, a, b.At (u, z, -kReach)) && near.inside.From ({a[0] + 7.3e-6, a[1] + 4.1e-6, a[2]}).winding <= 0;
}

// Segments d'un demi-arc de lancette de `span` de portee, et quart des cotes de l'oeil du meme trace.
inline int LancetChords (double span, int segments)
{
	return std::max (2, static_cast<int> (std::ceil ((span >= 1.75 ? 0.75 : 0.5) * segments / 6.0 - 1e-6)));
}

// Petit oeil de l'epure : rayon du cercle tangent au jour de la grande lancette, et retrait que les cordes de ce jour imposent au plus.
struct SmallEye
{
	double tangent = 0.0, retreat = 0.0;

	SmallEye (const Bay &b, int segments) : tangent (b.width / 8.0 - kMain / 2.0)
	{
		const double radius = b.width / 2.0 - kMain / 2.0;
		retreat = 1.25 * radius * (1.0 - std::cos (std::acos (b.width / 4.0 / radius) / (2.0 * LancetChords (b.width / 2.0, segments))));
	}
};

struct GridResult
{
	std::size_t open = 0, solid = 0;
	std::string first;   // le premier point qui contredit l'epure
	std::size_t wrong = 0;
};

// Chaque point de la baie, au pas `pitch` : un jour de l'epure se traverse, un membre arrete le rayon. `glazed` : tout l'arrete.
// Les points a moins de la fleche des cordes du bord d'un jour ne sont pas juges.
inline GridResult CheckTracery (const Surround &near, const Bay &b, int segments, double pitch, bool glazed)
{
	double chords = 0.01 + 22.0 * (b.width < 3.5 ? b.width / 2.0 : b.width / 4.0) / (segments * segments);
	if (b.lights == 4)
	{
		const SmallEye eye (b, segments);
		chords = std::max (chords, eye.retreat + eye.tangent * (1.0 - std::cos (3.14159265358979323846 / (4 * LancetChords (b.width / 4.0, segments)))) + 0.002);
	}
	GridResult r;
	const auto judge = [&] (double u, double z) {
		const double depth = LightDepth (b, u, z);
		if (ArchDepth (u, z, 0.0, b.width, 0.0, b.height) < 0.002 || (!glazed && depth > -0.004 && depth < chords))
			return;
		const bool expected = !glazed && depth > 0.0;
		++(expected ? r.open : r.solid);
		if (Through (near, b, u, z) != expected && r.wrong++ == 0)
			r.first = b.name + " u " + std::to_string (u) + " z " + std::to_string (z) + (expected ? " bouche" : " perce");
	};
	for (double z = -b.height + 0.0131; z < b.Apex (); z += pitch)
	{
		for (double u = -b.width / 2.0 + 0.0137; u < b.width / 2.0; u += pitch)
			judge (u, z);
		// Contre le bord de la baie.
		const double edge = z <= 0.0 ? b.width / 2.0 : std::sqrt (b.width * b.width - z * z) - b.width / 2.0;
		for (const double side : {-1.0, 1.0})
			judge (side * (edge - 0.0041), z);
	}
	return r;
}

struct Mullions
{
	std::size_t lights = 0;
	double      narrowestLight = 1e9, thinnest = 1e9;
};

// Jours et meneaux de la baie, a la hauteur z de la naissance.
inline Mullions MeasureMullions (const Surround &near, const Bay &b, double z)
{
	constexpr double kStep = 0.004;
	Mullions r;
	double since = -b.width / 2.0;
	bool open = false;
	for (double u = -b.width / 2.0 + kStep / 3.0; u < b.width / 2.0; u += kStep)
	{
		const bool now = Through (near, b, u, z);
		if (now == open)
			continue;
		if (now)
		{
			if (r.lights++ > 0)
				r.thinnest = std::min (r.thinnest, u - since);
		}
		else
			r.narrowestLight = std::min (r.narrowestLight, u - since);
		since = u;
		open = now;
	}
	if (open)
		r.narrowestLight = std::min (r.narrowestLight, b.width / 2.0 - since);
	return r;
}

// Defauts de pose des remplages et des vitrages ; vide si tout est pris dans la pierre. `glazed` : vitrage attendu.
inline std::string FittingFault (const Model &m, const std::vector<Bay> &windows, bool glazed)
{
	std::vector<Facet> masonry;
	std::vector<std::size_t> fittings;
	std::size_t at = 0;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		const bool fitting = m.pieces[i].terminal == "gothique.remplage" || m.pieces[i].terminal == "gothique.vitrage";
		if (fitting)
			fittings.push_back (i);
		else
			masonry.insert (masonry.end (), m.facets.begin () + static_cast<std::ptrdiff_t> (at), m.facets.begin () + static_cast<std::ptrdiff_t> (at + m.pieces[i].f.size ()));
		at += m.pieces[i].f.size ();
	}
	const UpRay inside (masonry);
	std::size_t used = 0;
	for (const Bay &b : windows)
	{
		std::size_t plates = 0, panes = 0;
		std::vector<double> bars;
		std::array<double, 2> glass = {0.0, 0.0};
		double springingBar = 1e9;
		for (const std::size_t i : fittings)
		{
			const Piece &p = m.pieces[i];
			V3 low = {1e9, 1e9, 1e9}, high = {-1e9, -1e9, -1e9};
			for (const V3 &v : p.v)
			{
				const V3 q = b.Local (v);
				for (std::size_t k = 0; k < 3; ++k)
				{
					low[k] = std::min (low[k], q[k]);
					high[k] = std::max (high[k], q[k]);
				}
			}
			if (std::max (std::fabs (low[2]), std::fabs (high[2])) > b.thickness / 2.0 || std::max (-low[0], high[0]) > b.width || low[1] < -b.height - 1.0 || high[1] > b.Apex () + 1.0)
				continue;
			++used;
			double grip = 1e9;
			for (const V3 &v : p.v)
			{
				const V3 q = b.Local (v);
				const double depth = ArchDepth (q[0], q[1], 0.0, b.width, 0.0, b.height);
				grip = std::min (grip, depth);
				// Decale de quelques micrometres pour qu'un rayon n'aille pas dans une arete.
				if (depth < 0.0 && inside.From ({v[0] + 7.3e-6, v[1] + 4.1e-6, v[2]}).winding <= 0)
					return b.name + " : " + p.terminal + " sort du mur";
			}
			if (p.terminal == "gothique.remplage")
			{
				if (grip > -0.02 && plates == 0)
					return b.name + " : remplage sans prise";
				++plates;
				continue;
			}
			if (grip > -0.02)
				return b.name + " : vitrage sans prise";
			if (high[1] - low[1] > 0.1)
			{
				++panes;
				glass = {low[2], high[2]};
				continue;
			}
			if (std::max (low[2], glass[0]) >= std::min (high[2], glass[1]))
				return b.name + " : barre loin du verre";
			if ((low[2] + high[2] < 0.0) != b.high)
				return b.name + " : barre du mauvais cote";
			const double level = (low[1] + high[1]) / 2.0;
			// Prise des quatre coins de chaque bout.
			for (const V3 &v : p.v)
				if (ArchDepth (b.Local (v)[0], b.Local (v)[1], 0.0, b.width, 0.0, b.height) > -0.01)
					return b.name + " : bout de barre a l'air";
			if (!bars.empty () && !(level > bars.back () && level - bars.back () <= 0.8 + 1e-3))
				return b.name + " : barres trop ecartees";
			bars.push_back (level);
			springingBar = std::min (springingBar, std::fabs (level));
		}
		const std::size_t expected = b.lights == 4 ? 3 : b.lights == 2 ? 1 : 0;
		if (plates != expected)
			return b.name + " : " + std::to_string (plates) + " dalles de remplage, " + std::to_string (expected) + " attendues";
		if (panes != (glazed ? 1u : 0u) || bars.empty () == glazed)
			return b.name + " : " + std::to_string (panes) + " panneaux, " + std::to_string (bars.size ()) + " barres";
		if (glazed && (springingBar > 1e-3 || bars.front () + b.height > 0.8 + 1e-3))
			return b.name + " : pas de barre a la naissance, ou premiere barre trop haute";
	}
	return used == fittings.size () ? "" : std::to_string (fittings.size () - used) + " pieces hors de toute fenetre";
}

// Petits oeils entiers : sommets d'un seul cercle, au plus tangent au jour de la grande lancette de l'epure et pres de l'etre,
// et aucun dans la pierre du premier ordre. Vide si tout va bien.
inline std::string SmallEyeFault (const Model &m, const Bay &b)
{
	if (b.lights != 4)
		return "";
	const SmallEye small (b, static_cast<int> (m.values.at ("segments")));
	const double L = b.width, axis = L / 4.0, up = L * std::sqrt (5.0) / 8.0, tangent = small.tangent;
	std::array<std::vector<V3>, 2> eyes;
	std::vector<Facet> main;
	std::size_t at = 0;
	for (const Piece &p : m.pieces)
	{
		const std::size_t from = at;
		at += p.f.size ();
		if (p.terminal != "gothique.remplage")
			continue;
		double reach = 0.0, thick = 0.0;
		for (const V3 &v : p.v)
		{
			const V3 q = b.Local (v);
			reach = std::max (reach, std::max (std::fabs (q[0]) - L / 2.0, q[1] - b.Apex ()));
			thick = std::max (thick, std::fabs (q[2]));
		}
		if (reach > 1.0 || thick > b.thickness / 2.0)
			continue;
		if (thick > 0.2)
		{
			main.insert (main.end (), m.facets.begin () + static_cast<std::ptrdiff_t> (from), m.facets.begin () + static_cast<std::ptrdiff_t> (at));
			continue;
		}
		for (const V3 &v : p.v)
		{
			const V3 q = b.Local (v);
			// Les autres sommets du second ordre, bord cache dans le premier compris, sont a 0,1 m au moins du cercle.
			if (std::hypot (std::fabs (q[0]) - axis, q[1] - up) < tangent + 0.08)
				eyes[q[0] > 0.0 ? 1 : 0].push_back (q);
		}
	}
	const UpRay inMain (main);
	for (std::size_t k = 0; k < 2; ++k)
	{
		const double centre = k ? axis : -axis;
		if (eyes[k].size () < 16)
			return b.name + " : petit oeil de " + std::to_string (eyes[k].size ()) + " sommets";
		const double r = std::hypot (eyes[k][0][0] - centre, eyes[k][0][1] - up);
		if (r > tangent + 1e-4 || r < tangent - small.retreat)
			return b.name + " : petit oeil de rayon " + std::to_string (r) + ", tangent a " + std::to_string (tangent);
		for (const V3 &q : eyes[k])
		{
			if (std::fabs (std::hypot (q[0] - centre, q[1] - up) - r) > 1e-4)
				return b.name + " : petit oeil hors de son cercle";
			// Un millimetre en dedans : un sommet peut toucher le bord du premier ordre.
			const double t = 1.0 - 1e-3 / r;
			const V3 p = b.At (centre + t * (q[0] - centre), up + t * (q[1] - up), 0.0);
			if (inMain.From ({p[0] + 7.3e-6, p[1] + 4.1e-6, p[2]}).winding > 0)
				return b.name + " : petit oeil mordu par le premier ordre";
		}
	}
	return "";
}

// Tous les controles, fenetre par fenetre ; le premier defaut, ou rien.
inline std::string WindowFault (const Model &m, double pitch)
{
	const bool glazed = m.choices.at ("vitrages") == "oui";
	const std::vector<Bay> windows = WindowsOf (m);
	const UpRay inside (m.facets);
	if (const std::string fault = FittingFault (m, windows, glazed); !fault.empty ())
		return fault;
	for (const Bay &b : windows)
	{
		if (const std::string fault = SmallEyeFault (m, b); !fault.empty ())
			return fault;
		const Surround near (m.facets, inside, b);
		const GridResult r = CheckTracery (near, b, static_cast<int> (m.values.at ("segments")), pitch, glazed);
		if (r.wrong > 0 || r.solid + r.open < 30 || (!glazed && r.open == 0))
			return r.first + " (" + std::to_string (r.wrong) + " points)";
		if (glazed)
			continue;
		const Mullions w = MeasureMullions (near, b, -b.height / 2.0);
		if (w.lights != static_cast<std::size_t> (b.lights) || w.narrowestLight < kLeastLight - 0.01 || (b.lights > 1 && w.thinnest < kSecondary - 0.006))
			return b.name + " : " + std::to_string (w.lights) + " jours de " + std::to_string (w.narrowestLight) + ", meneau de " + std::to_string (w.thinnest);
	}
	return "";
}

// Jour de la premiere fenetre `name`, en m2, que les voutes cachent a un rayon horizontal venu du dehors, arrete a `reach` du plan milieu du mur
// vers le vaisseau : 0,55 le mene a 5 cm devant le nu interieur, 0,43 le garde dans le tableau. Points au pas `pitch`, a 2 cm au moins de l'epure.
inline double MaskedLight (const Model &m, const std::string &name, double reach, double pitch)
{
	const std::vector<Bay> windows = WindowsOf (m);
	const auto b = std::find_if (windows.begin (), windows.end (), [&name] (const Bay &w) { return w.name == name; });
	std::vector<Facet> near;
	for (const VaultRange &v : VaultsOf (m))
		for (const Facet &f : FacetsOf (m, v.first, v.first + v.Size ()))
		{
			const std::array<V3, 3> q = {b->Local (f.p[0]), b->Local (f.p[1]), b->Local (f.p[2])};
			if (std::max ({q[0][2], q[1][2], q[2][2]}) > -reach && std::min ({std::fabs (q[0][0]), std::fabs (q[1][0]), std::fabs (q[2][0])}) < b->width)
				near.push_back (f);
		}
	std::size_t masked = 0;
	for (double z = -b->height + 0.01; z < b->Apex (); z += pitch)
		for (double u = -b->width / 2.0 + pitch / 3.0; u < b->width / 2.0; u += pitch)
			masked += LightDepth (*b, u, z) > 0.02 && !Free (near, b->At (u, z, kReach), b->At (u, z, -reach)) ? 1 : 0;
	return static_cast<double> (masked) * pitch * pitch;
}

// Dalles de remplage de la premiere fenetre `name`.
inline std::size_t TraceryPlates (const Model &m, const std::string &name)
{
	const std::vector<Bay> windows = WindowsOf (m);
	const auto b = std::find_if (windows.begin (), windows.end (), [&name] (const Bay &w) { return w.name == name; });
	return static_cast<std::size_t> (std::count_if (m.pieces.begin (), m.pieces.end (), [&b] (const Piece &p) {
		return p.terminal == "gothique.remplage" && std::all_of (p.v.begin (), p.v.end (), [&b] (const V3 &v) {
			const V3 q = b->Local (v);
			return std::fabs (q[2]) < b->thickness / 2.0 && std::fabs (q[0]) < b->width && q[1] > -b->height - 1.0 && q[1] < b->Apex () + 1.0;
		});
	}));
}

// Faces de l'edifice sans ses vitrages : une barre ou un verre plus mince que le pas d'une union y ferait des morceaux epars.
inline std::vector<Facet> WithoutGlazing (const Model &m)
{
	std::vector<Facet> kept;
	for (const Facet &f : m.facets)
		if (f.terminal != "gothique.vitrage")
			kept.push_back (f);
	return kept;
}

} // namespace gothic_checks
