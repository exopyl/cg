#pragma once

// Controles de la charpente communs a l'eglise et a la basilique romanes : place des
// bois par rapport aux toits, aux murs et a leurs baies, appuis, refus dus aux bois. Les cotes viennent des reglages
// et du registre RM-27 a RM-33, jamais de la grammaire.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <limits>
#include <numeric>
#include <string>
#include <vector>

#include "romanesque_matter_checks.h"

namespace romanesque_checks
{

inline constexpr const char *kTimber = "roman.bois";

// Un versant et son symetrique : `top`, dessous de la tuile a la distance `start` de
// l'axe ; murs qui le portent, d'un nu a l'autre ; egout.
struct Slope
{
	double start, top, eaves;
	double wallInner, wallOuter;
	double foot;   // dessous des entraits : aucun bois plus bas entre les murs
	double pitch = 0.0;   // pente du versant ; 0 : celle de Shell
};

struct Shell
{
	double                             xInt = 0.0, thickness = 0.0, slope = 0.0;
	Slope                              nave {};
	std::vector<Slope>                 aisle;   // vide, ou un
	std::vector<std::array<double, 2>> walls;   // murs longitudinaux, |y|
};

// Dessus d'un entrait au nu interieur du mur, ou le dessous de la tuile est a `under`.
inline double TieTop (double under, double slope) { return under - 0.52 * std::sqrt (1.0 + slope * slope); }

struct TimberFaults
{
	std::size_t tested = 0;
	std::size_t above = 0;     // plus de 3 cm dans la tuile
	std::size_t outside = 0;   // hors des murs, sauf les bouts des chevrons
	std::size_t bared = 0;     // dans l'epaisseur d'un mur, mais ni dans sa maconnerie ni dans la tuile : dans une baie
	std::size_t low = 0;       // sous les entraits, entre les murs

	std::size_t Bad () const { return above + outside + bared + low; }
};

inline TimberFaults FaultsOf (const Model &m, const Shell &shell)
{
	std::vector<Facet> others, timbers;
	std::partition_copy (m.facets.begin (), m.facets.end (), std::back_inserter (timbers), std::back_inserter (others),
	                     [] (const Facet &f) { return f.terminal == kTimber; });
	const UpRay ray (others);
	const double slack = 2e-3;   // PointsBefore est a 1 mm de la face
	TimberFaults faults;
	for (const Facet &f : timbers)
		for (const V3 &q : PointsBefore (f))
		{
			++faults.tested;
			const double x = std::fabs (q[0]), y = std::fabs (q[1]);
			const bool isAisle = !shell.aisle.empty () && q[2] < shell.aisle[0].top + 0.2;
			const Slope &s = isAisle ? shell.aisle[0] : shell.nave;
			const double pitch = s.pitch > 0.0 ? s.pitch : shell.slope, secant = std::sqrt (1.0 + pitch * pitch), under = s.top - pitch * (y - s.start);
			faults.above += q[2] > under + 0.03 * secant + slack ? 1 : 0;
			faults.low += y < s.wallInner && q[2] < s.foot - slack ? 1 : 0;
			const bool tail = y > s.wallOuter;
			const bool out = x > shell.xInt + 0.3 + slack || y > s.eaves - 0.05 || (tail && (x > shell.xInt || q[2] < under - 0.12 * secant - slack)) ||
			                 (isAisle && y < shell.walls[0][0] + 0.1);
			faults.outside += out ? 1 : 0;
			const bool inWall = x > shell.xInt + slack || std::any_of (shell.walls.begin (), shell.walls.end (), [&] (const std::array<double, 2> &w) {
				                    return y > w[0] + slack && y < w[1] - slack;
			                    });
			faults.bared += inWall && !tail && ray.From (q).winding <= 0 ? 1 : 0;
		}
	return faults;
}

// Points d'une face, espaces d'au plus `spacing`, a 1 mm devant elle, limites aux morceaux
// de la face que garde `keeps`, appelee sur leurs bornes.
template <class Keeps>
void FinePoints (const std::array<V3, 3> &t, const V3 &n, double spacing, const Keeps &keeps, std::vector<V3> &points)
{
	V3 low = t[0], high = t[0];
	for (const V3 &p : t)
		for (int k = 0; k < 3; ++k)
		{
			low[k] = std::min (low[k], p[k]);
			high[k] = std::max (high[k], p[k]);
		}
	if (!keeps (low, high))
		return;
	int longest = 0;
	for (int k = 1; k < 3; ++k)
		longest = Length (Sub (t[(k + 1) % 3], t[k])) > Length (Sub (t[(longest + 1) % 3], t[longest])) ? k : longest;
	const V3 &a = t[longest], &b = t[(longest + 1) % 3], &c = t[(longest + 2) % 3];
	if (Length (Sub (b, a)) <= spacing)
	{
		points.push_back ({(a[0] + b[0] + c[0]) / 3.0 + 1e-3 * n[0] + 7.3e-6, (a[1] + b[1] + c[1]) / 3.0 + 1e-3 * n[1] + 4.1e-6, (a[2] + b[2] + c[2]) / 3.0 + 1e-3 * n[2]});
		return;
	}
	const V3 middle = {(a[0] + b[0]) / 2.0, (a[1] + b[1]) / 2.0, (a[2] + b[2]) / 2.0};
	FinePoints ({a, middle, c}, n, spacing, keeps, points);
	FinePoints ({middle, b, c}, n, spacing, keeps, points);
}

// Points des bois encastres d'ou une baie est a moins de `reach`, dans le plan du mur ; les
// chevrons, larges de 0,12 m, passent sur la crete des murs et ne comptent pas. Comptes jusqu'a `enough` ; `spacing` : pas des points sur une face.
inline std::size_t NearBays (const Model &m, const Shell &shell, double reach, double spacing, std::size_t enough = std::numeric_limits<std::size_t>::max ())
{
	std::vector<Facet> others, timbers;
	std::size_t first = 0;
	for (const Piece &piece : m.pieces)
	{
		const auto from = m.facets.begin () + static_cast<std::ptrdiff_t> (first), to = from + static_cast<std::ptrdiff_t> (piece.f.size ());
		if (piece.terminal != kTimber)
			others.insert (others.end (), from, to);
		else if (std::fabs (piece.v.back ()[0] - piece.v.front ()[0] - 0.12) > 1e-4)
			timbers.insert (timbers.end (), from, to);
		first += piece.f.size ();
	}
	const UpRay ray (others);
	const double slack = 2e-3;
	const auto inWalls = [&] (const V3 &low, const V3 &high) {
		const double x = std::max (std::fabs (low[0]), std::fabs (high[0])), outer = std::max (std::fabs (low[1]), std::fabs (high[1]));
		const double inner = low[1] * high[1] <= 0.0 ? 0.0 : std::min (std::fabs (low[1]), std::fabs (high[1]));
		return x > shell.xInt || std::any_of (shell.walls.begin (), shell.walls.end (), [&] (const std::array<double, 2> &w) { return outer > w[0] && inner < w[1]; });
	};
	std::size_t near = 0;
	std::vector<V3> points;
	for (const Facet &f : timbers)
	{
		points.clear ();
		FinePoints (f.p, f.n, spacing, inWalls, points);
		for (const V3 &q : points)
		{
			const bool gable = std::fabs (q[0]) > shell.xInt + slack;
			const double y = std::fabs (q[1]);
			const bool side = std::any_of (shell.walls.begin (), shell.walls.end (), [&] (const std::array<double, 2> &w) {
				return y > w[0] + slack && y < w[1] - slack;
			});
			if (!gable && !side)
				continue;
			for (int k = 0; k < 16; ++k)
			{
				if (near >= enough)
					return near;
				const double a = k * 3.14159265358979323846 / 8.0;
				V3 p = q;
				p[gable ? 1 : 0] += reach * std::cos (a);
				p[2] += reach * std::sin (a);
				// Un rayon qui rase une arete manque un triangle : le vide est confirme a 0,2 mm.
				near += ray.From (p).winding <= 0 && ray.From ({p[0] + 1e-4, p[1] + 2e-4, p[2]}).winding <= 0 ? 1 : 0;
			}
		}
	}
	return near;
}

// Grammaire `text` sans les contraintes de la charpente.
inline std::shared_ptr<const sg::GrammarTree> WithoutTimberConstraints (std::string text)
{
	const std::string guard = "\nrequire not avecCharpente or ";
	std::size_t removed = 0;
	for (std::size_t at = text.find (guard); at != std::string::npos; at = text.find (guard, at + 1))
	{
		text.replace (at, guard.size (), "\nrequire 1 == 1 or ");
		++removed;
	}
	EXPECT_GT (removed, 0u);
	return sg::LoadRomanGrammar (text, "sans contraintes de charpente");
}

// Direction de la plus longue arete d'une piece prismatique d'axe X (sommets d'un about,
// puis de l'autre) : celle de son fil.
inline V3 LongestEdge (const Piece &p)
{
	const std::size_t n = p.v.size () / 2;
	V3 best = Sub (p.v[n], p.v[0]);
	for (std::size_t i = 0; i < n; ++i)
	{
		const V3 e = Sub (p.v[(i + 1) % n], p.v[i]);
		best = Length (e) > Length (best) ? e : best;
	}
	const double l = Length (best);
	return {best[0] / l, best[1] / l, best[2] / l};
}

// Bois sans appui : a chacun de ses deux bouts, sur 0,6 m au plus et un tiers de sa
// longueur, une piece touche un mur ou un autre bois. Ni la tuile, ni les chevrons, ni les
// chantignoles, larges de 0,12 et 0,14 m et portes par les autres bois, ne sont un appui. Une
// chantignole, plus courte que 0,3 m, a un seul appui a trouver.
inline std::vector<std::size_t> Unsupported (const Model &m)
{
	std::vector<Facet> supports;
	std::size_t at0 = 0;
	for (const Piece &piece : m.pieces)
	{
		// Une contrefiche, large de 0,18 m, soulage un arbaletrier sans lui tenir lieu d'appui.
		const double width = std::fabs (piece.v.back ()[0] - piece.v.front ()[0]);
		const bool carried = piece.terminal == kTimber && (width < 0.15 || std::fabs (width - 0.18) < 1e-4);
		for (std::size_t f = at0; f < at0 + piece.f.size () && !carried; ++f)
			if (m.facets[f].matter != Matter::Tile)
				supports.push_back (m.facets[f]);
		at0 += piece.f.size ();
	}
	const UpRay ray (supports);
	std::vector<std::size_t> loose;
	std::vector<V3> points;
	std::size_t first = 0;
	for (std::size_t i = 0; i < m.pieces.size (); first += m.pieces[i].f.size (), ++i)
	{
		const Piece &piece = m.pieces[i];
		if (piece.terminal != kTimber)
			continue;
		const V3 axis = LongestEdge (piece);
		double low = std::numeric_limits<double>::max (), high = -low;
		for (const V3 &p : piece.v)
		{
			low = std::min (low, Dot (p, axis));
			high = std::max (high, Dot (p, axis));
		}
		const double zone = high - low < 0.3 ? high - low : std::min (0.6, (high - low) / 3.0);
		// Un morceau de face, donne par ses bornes, touche l'une des deux zones.
		const auto atEnds = [&] (const V3 &from, const V3 &to) {
			double middle = 0.0, half = 0.0;
			for (int k = 0; k < 3; ++k)
			{
				middle += axis[k] * (from[k] + to[k]) / 2.0;
				half += std::fabs (axis[k]) * (to[k] - from[k]) / 2.0;
			}
			return middle - half < low + zone || middle + half > high - zone;
		};
		bool start = false, end = false;
		// Les joues, tournees selon X, en dernier : elles touchent rarement un appui.
		std::vector<std::size_t> order (piece.f.size ());
		std::iota (order.begin (), order.end (), first);
		std::stable_partition (order.begin (), order.end (), [&] (std::size_t f) { return std::fabs (m.facets[f].n[0]) < 0.5; });
		for (const std::size_t f : order)
		{
			if (start && end)
				break;
			points.clear ();
			FinePoints (m.facets[f].p, m.facets[f].n, 0.1, atEnds, points);
			for (const V3 &q : points)
			{
				const double at = Dot (q, axis);
				if ((start || at > low + zone) && (end || at < high - zone))
					continue;
				if (ray.From (q).winding <= 0)
					continue;
				start = start || at <= low + zone;
				end = end || at >= high - zone;
			}
		}
		if (!start || !end)
			loose.push_back (i);
	}
	return loose;
}

// Copie de `m` ou les sommets des bois sont deplaces.
template <class Move>
Model WithTimbers (Model m, Move move)
{
	for (Facet &f : m.facets)
		if (f.terminal == kTimber)
			for (V3 &p : f.p)
				p = move (p);
	return m;
}

inline std::vector<Piece> Timbers (const std::vector<Piece> &pieces)
{
	std::vector<Piece> kept;
	std::copy_if (pieces.begin (), pieces.end (), std::back_inserter (kept), [] (const Piece &p) { return p.terminal == kTimber; });
	return kept;
}

} // namespace romanesque_checks
