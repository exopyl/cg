#pragma once

// Controles des voutes gothiques : dos des nervures sous un voutain, rives dans les murs, plis, vides fermes par les voutes.
// Longueurs en metres.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include <cgarchi/gothic_vault.h>

#include "gothic_church_checks.h"

namespace gothic_checks
{

// Pieces d'une travee dans le modele, dans l'ordre de BuildVault.
struct VaultRange
{
	std::size_t first = 0;
	bool        apse = false;
	std::size_t ribs = 7, webs = 4;   // 12 et 6 a l'abside, 11 et 6 a une travee sexpartite

	std::size_t Ribs () const { return ribs; }
	std::size_t Webs () const { return webs; }
	std::size_t Web (std::size_t i) const { return first + Ribs () + i; }
	std::size_t Size () const { return Ribs () + 2 * Webs () + 1; }
	// Voutain porte par un formeret.
	bool AgainstWall (std::size_t web) const { return apse ? web < 5 : web % (webs / 2) != webs / 2 - 1; }
};

inline std::vector<VaultRange> VaultsOf (const Model &m)
{
	std::vector<std::size_t> first = {0};
	for (const Piece &p : m.pieces)
		first.push_back (first.back () + p.f.size ());
	std::vector<VaultRange> vaults;
	for (std::size_t i = 0; i < m.pieces.size ();)
	{
		const bool apse = m.pieces[i].terminal == "gothique.voute_abside";
		if (apse || m.pieces[i].terminal == "gothique.voute")
		{
			// Les voutains sont les seules pieces de voute qui ont un enduit.
			const auto plastered = [&] (std::size_t p) {
				return std::any_of (m.facets.begin () + static_cast<std::ptrdiff_t> (first[p]), m.facets.begin () + static_cast<std::ptrdiff_t> (first[p + 1]),
				                    [] (const Facet &f) { return f.matter == Matter::Plaster; });
			};
			std::size_t web = i, end = i;
			while (!plastered (web))
				++web;
			for (end = web; plastered (end); ++end)
				;
			vaults.push_back ({i, apse, web - i, end - web});
			i += vaults.back ().Size ();
		}
		else
			++i;
	}
	return vaults;
}

// Pas d'un rang de voutain : sa premiere face a le point 0 et deux autres, dont l'un ouvre le rang suivant. Le premier voutain
// d'une voute est contre un mur, et a trois colonnes de plus que de pas.
inline std::size_t WebSteps (const Model &m)
{
	const VaultRange vault = VaultsOf (m).front ();
	std::size_t columns = static_cast<std::size_t> (-1);
	for (const auto corner : m.pieces[vault.Web (0)].f[0])
		if (static_cast<std::size_t> (corner) > 1)
			columns = std::min (columns, static_cast<std::size_t> (corner));
	return columns - 3;
}

inline std::vector<std::size_t> FirstFacets (const Model &m)
{
	std::vector<std::size_t> first = {0};
	for (const Piece &p : m.pieces)
		first.push_back (first.back () + p.f.size ());
	return first;
}

inline std::vector<Facet> FacetsOf (const Model &m, std::size_t from, std::size_t to)
{
	const std::vector<std::size_t> first = FirstFacets (m);
	return {m.facets.begin () + static_cast<std::ptrdiff_t> (first[from]), m.facets.begin () + static_cast<std::ptrdiff_t> (first[to])};
}

// Points d'une face, a `pitch` au plus les uns des autres (40 par cote au plus), a 1 mm devant elle ; decales de quelques
// micrometres pour qu'un rayon n'aille pas dans une arete.
inline std::vector<V3> Before (const Facet &f, double pitch)
{
	double longest = 0.0;
	for (std::size_t k = 0; k < 3; ++k)
		longest = std::max (longest, Length (Sub (f.p[k], f.p[(k + 1) % 3])));
	const int n = std::clamp (static_cast<int> (std::ceil (longest / pitch)), 1, 40);
	std::vector<V3> points;
	for (int i = 0; i < n; ++i)
		for (int j = 0; i + j < n; ++j)
		{
			const double a = (i + 1.0 / 3.0) / n, b = (j + 1.0 / 3.0) / n;
			V3 q;
			for (std::size_t k = 0; k < 3; ++k)
				q[k] = f.p[0][k] + a * (f.p[1][k] - f.p[0][k]) + b * (f.p[2][k] - f.p[0][k]) + 1e-3 * f.n[k] + (k == 0 ? 7.3e-6 : k == 1 ? 4.1e-6 : 0.0);
			points.push_back (q);
		}
	return points;
}

struct Exposed
{
	std::size_t tested = 0, open = 0;
	V3          where {};   // le premier point ouvert
};

inline void Note (Exposed &e, const V3 &q)
{
	if (e.open++ == 0)
		e.where = q;
}

// Vrai si la premiere face de voutain au-dessus de `q` est un intrados : `q` communique avec le vaisseau.
class Soffits
{
public:
	explicit Soffits (std::vector<Facet> facets)
	{
		for (const Facet &f : facets)
			if (std::fabs (f.n[2]) > 1e-9)
				for (long x = Cell (Least (f, 0)); x <= Cell (Most (f, 0)); ++x)
					for (long y = Cell (Least (f, 1)); y <= Cell (Most (f, 1)); ++y)
						m_cells[{x, y}].push_back (f);
	}

	bool Above (const V3 &q) const
	{
		const auto cell = m_cells.find ({Cell (q[0]), Cell (q[1])});
		double lowest = 1e9;
		bool soffit = false;
		if (cell == m_cells.end ())
			return false;
		for (const Facet &f : cell->second)
		{
			const double sign = f.n[2] > 0.0 ? 1.0 : -1.0;
			bool in = true;
			for (std::size_t k = 0; k < 3 && in; ++k)
			{
				const V3 &a = f.p[k], &b = f.p[(k + 1) % 3];
				in = sign * ((b[0] - a[0]) * (q[1] - a[1]) - (b[1] - a[1]) * (q[0] - a[0])) > 0.0;
			}
			const double z = f.p[0][2] - (f.n[0] * (q[0] - f.p[0][0]) + f.n[1] * (q[1] - f.p[0][1])) / f.n[2];
			if (in && z > q[2] && z < lowest)
			{
				lowest = z;
				soffit = f.matter == Matter::Plaster;
			}
		}
		return soffit;
	}

private:
	static long Cell (double x) { return static_cast<long> (std::floor (x / 0.25)); }
	static double Least (const Facet &f, std::size_t k) { return std::min ({f.p[0][k], f.p[1][k], f.p[2][k]}); }
	static double Most (const Facet &f, std::size_t k) { return std::max ({f.p[0][k], f.p[1][k], f.p[2][k]}); }

	std::map<std::array<long, 2>, std::vector<Facet>> m_cells;
};

// Jours entre nervures et voutains : points du dos des nervures, entre leurs deux flancs, hors de toute piece et sous un intrados.
// Le milieu du dos peut donner dans le comble.
inline Exposed RibGaps (const Model &m, double pitch)
{
	const std::vector<VaultRange> vaults = VaultsOf (m);
	std::vector<Facet> webs;
	for (const VaultRange &v : vaults)
	{
		const std::vector<Facet> own = FacetsOf (m, v.Web (0), v.Web (v.Webs ()));
		webs.insert (webs.end (), own.begin (), own.end ());
	}
	const UpRay inside (m.facets);
	const Soffits soffits (webs);
	const std::vector<std::size_t> first = FirstFacets (m);
	constexpr std::size_t n = cgarchi::gothic::kRibSection;
	Exposed e;
	for (const VaultRange &v : vaults)
		for (std::size_t r = v.first; r < v.first + v.Ribs (); ++r)
			for (std::size_t s = 0; s + 1 < m.pieces[r].v.size () / n; ++s)
			{
				// Un segment : 2 n triangles, intrados, flanc, dos, flanc ; le premier cote de la section est l'intrados.
				const V3 &corner = m.pieces[r].v[n * s], width = Sub (m.pieces[r].v[n * s + 1], corner);
				for (std::size_t t = 4; t < 6; ++t)
					for (const V3 &q : Before (m.facets[first[r] + 2 * n * s + t], pitch))
					{
						const double across = Dot (Sub (q, corner), width) / Dot (width, width);
						if (across < 0.0 || across > 1.0)
							continue;
						++e.tested;
						if (inside.From (q).winding <= 0 && soffits.Above (q))
							Note (e, q);
					}
			}
	return e;
}

// Bouts des voutains sur les nervures : points pris au quart de leur epaisseur, hors de toute nervure, sommier, clef ou mur.
inline Exposed LooseEnds (const Model &m)
{
	const std::vector<VaultRange> vaults = VaultsOf (m);
	std::vector<Facet> bearers = FacetsOf (m, 0, vaults.front ().first);
	for (const VaultRange &v : vaults)
		for (const auto &[from, to] : {std::pair (v.first, v.Web (0)), std::pair (v.Web (v.Webs ()), v.first + v.Size ())})
		{
			const std::vector<Facet> own = FacetsOf (m, from, to);
			bearers.insert (bearers.end (), own.begin (), own.end ());
		}
	const UpRay inside (bearers);
	Exposed e;
	for (const VaultRange &v : vaults)
		for (std::size_t w = 0; w < v.Webs (); ++w)
		{
			const std::vector<V3> &points = m.pieces[v.Web (w)].v;
			const std::size_t columns = WebSteps (m) + (v.AgainstWall (w) ? 3 : 1), lift = points.size () / 2;
			for (const std::size_t end : {std::size_t {0}, columns - 1})
				for (std::size_t i = end; i + columns < lift; i += columns)
					for (int part = 0; part < 8; ++part)
					{
						const double u = (part + 0.5) / 8.0;
						V3 q;
						for (std::size_t k = 0; k < 3; ++k)
							q[k] = 0.75 * ((1.0 - u) * points[i][k] + u * points[i + columns][k]) + 0.25 * ((1.0 - u) * points[i + lift][k] + u * points[i + columns + lift][k]) + (k == 0 ? 7.3e-6 : k == 1 ? 4.1e-6 : 0.0);
						++e.tested;
						if (inside.From (q).winding <= 0)
							Note (e, q);
					}
		}
	return e;
}

// Pieds des nervures et lits du bas des sommiers : points, a 2 cm sous la naissance, hors du gros oeuvre, c'est-a-dire des pieces d'avant
// les voutes : un tailloir, une pile ou un mur.
inline Exposed FootGaps (const Model &m, double pitch)
{
	const std::vector<VaultRange> vaults = VaultsOf (m);
	const std::vector<Facet> bearers = FacetsOf (m, 0, vaults.front ().first);
	const UpRay inside (bearers);
	Exposed e;
	const auto bed = [&] (const std::vector<V3> &points, std::size_t from, std::size_t count, double up) {
		V3 centre {};
		for (std::size_t i = from; i < from + count; ++i)
			for (std::size_t k = 0; k < 3; ++k)
				centre[k] += points[i][k] / static_cast<double> (count);
		for (std::size_t i = 0; i < count; ++i)
		{
			Facet f {{centre, points[from + i], points[from + (i + 1) % count]}, {}, 0.0, Matter::CutStone, {}};
			for (V3 q : Before (f, pitch))
			{
				q[2] += up;
				++e.tested;
				if (inside.From (q).winding <= 0)
					Note (e, q);
			}
		}
	};
	constexpr std::size_t n = cgarchi::gothic::kRibSection, kSpringerBeds = 5;
	for (const VaultRange &v : vaults)
	{
		for (std::size_t r = v.first; r < v.first + v.Ribs (); ++r)
		{
			const std::vector<V3> &points = m.pieces[r].v;
			bed (points, 0, n, 0.03);
			if (points.back ()[2] < points.front ()[2] + 1e-3)   // une branche d'ogive n'a qu'un pied
				bed (points, points.size () - n, n, 0.03);
		}
		for (std::size_t s = v.Web (v.Webs ()); s + 1 < v.first + v.Size (); ++s)
			bed (m.pieces[s].v, 0, m.pieces[s].v.size () / kSpringerBeds, 0.01);
	}
	return e;
}

// Chant de rive des voutains portes par un mur : points hors du gros oeuvre, c'est-a-dire des pieces d'avant les voutes.
inline Exposed RiveGaps (const Model &m, double pitch)
{
	const std::vector<VaultRange> vaults = VaultsOf (m);
	const std::vector<Facet> walls = FacetsOf (m, 0, vaults.front ().first);
	const UpRay inside (walls);
	const std::vector<std::size_t> first = FirstFacets (m);
	const std::size_t across = WebSteps (m) + 2;
	Exposed e;
	for (const VaultRange &v : vaults)
		for (std::size_t w = 0; w < v.Webs (); ++w)
		{
			if (!v.AgainstWall (w))
				continue;
			// Apres l'intrados et l'extrados, le chant commence par la rive.
			const std::size_t rows = m.pieces[v.Web (w)].v.size () / 2 / (across + 1), rim = first[v.Web (w)] + 4 * (rows - 1) * across;
			for (std::size_t t = 0; t < 2 * (rows - 1); ++t)
				for (const V3 &q : Before (m.facets[rim + t], pitch))
				{
					++e.tested;
					if (inside.From (q).winding <= 0)
						Note (e, q);
				}
		}
	return e;
}

// Hauteur du plus grand repli d'une piece fermee : sur des colonnes verticales, longueur ou l'enroulement est negatif. Les hauteurs sont
// exactes ; `step` n'est que l'ecart des colonnes.
inline double FoldHeight (const std::vector<Facet> &facets, double step, V3 &where)
{
	std::map<std::array<long, 2>, std::vector<std::pair<double, int>>> columns;
	for (const Facet &f : facets)
	{
		const V3 &a = f.p[0], &b = f.p[1], &c = f.p[2];
		const double area = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
		if (std::fabs (area) < 1e-12)
			continue;
		const auto [x0, x1] = std::minmax ({a[0], b[0], c[0]});
		const auto [y0, y1] = std::minmax ({a[1], b[1], c[1]});
		for (long i = std::lround (std::floor (x0 / step)); i <= std::lround (std::ceil (x1 / step)); ++i)
			for (long j = std::lround (std::floor (y0 / step)); j <= std::lround (std::ceil (y1 / step)); ++j)
			{
				const double x = (i + 0.0548) * step, y = (j + 0.0684) * step;   // hors des aretes, posees sur des cotes rondes
				const double u = ((x - a[0]) * (c[1] - a[1]) - (y - a[1]) * (c[0] - a[0])) / area, v = ((b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0])) / area;
				if (u >= 0.0 && v >= 0.0 && u + v <= 1.0)
					columns[{i, j}].push_back ({a[2] + u * (b[2] - a[2]) + v * (c[2] - a[2]), area > 0.0 ? -1 : 1});
			}
	}
	double highest = 0.0;
	for (auto &[at, crossings] : columns)
	{
		std::sort (crossings.begin (), crossings.end ());
		int winding = 0;
		double folded = 0.0;
		for (std::size_t i = 0; i < crossings.size (); ++i)
		{
			if (winding < 0)
				folded += crossings[i].first - crossings[i - 1].first;
			winding += crossings[i].second;
		}
		if (winding == 0 && folded > highest)   // non nul : la colonne passe par une arete
		{
			highest = folded;
			where = {at[0] * step, at[1] * step, crossings.front ().first};
		}
	}
	return highest;
}

// Pieces de voute repliees de plus de 0,1 mm ; vide si aucune.
inline std::string Folded (const Model &m, double step)
{
	std::size_t folded = 0;
	std::string which;
	for (const VaultRange &v : VaultsOf (m))
		for (std::size_t i = v.first; i < v.first + v.Size (); ++i)
		{
			V3 at {};
			const double height = FoldHeight (FacetsOf (m, i, i + 1), step, at);
			if (height > 1e-4 && folded++ == 0)
				which = "piece " + std::to_string (i - v.first) + " de la voute " + std::to_string (v.first) + ", " + std::to_string (height) + " m, en " + std::to_string (at[0]) + " " +
				        std::to_string (at[1]) + " " + std::to_string (at[2]);
		}
	return folded == 0 ? "" : std::to_string (folded) + " pieces, dont " + which;
}

// Deplace un point d'une piece, et les faces qui le touchent.
inline void MovePoint (Model &m, std::size_t piece, std::size_t point, const V3 &by)
{
	const std::size_t first = FirstFacets (m)[piece];
	Piece &p = m.pieces[piece];
	for (std::size_t k = 0; k < 3; ++k)
		p.v[point][k] += by[k];
	for (std::size_t f = 0; f < p.f.size (); ++f)
		for (std::size_t k = 0; k < 3; ++k)
			if (p.f[f][k] == point)
				m.facets[first + f].p[k] = p.v[point];
}

// De combien les nervures et sommiers du bas-cote passent, vus de lui, devant l'ouverture de la grande arcade de la travee 1, jusqu'a
// 0,6 m du mur et a 1 m au-dessus du chapiteau. Negatif : elle est libre, a cette marge pres.
inline double ArcadeMask (const Model &m)
{
	const double W = m.values.at ("largeur"), t = m.values.at ("travee") * W, capital = m.values.at ("chapiteau") * m.values.at ("elancement") * W;
	const double opening = t - 0.1 * W - 0.1, radius = m.values.at ("brisureArcades") * opening, axis = 1.5 * t, wall = W / 2.0 + 0.5;
	std::vector<Facet> facets;
	for (const VaultRange &v : VaultsOf (m))
		for (const Facet &f : FacetsOf (m, v.first, v.first + v.Size ()))
			if (std::max ({f.p[0][1], f.p[1][1], f.p[2][1]}) > wall && std::min ({f.p[0][2], f.p[1][2], f.p[2][2]}) < capital + 1.0)
				facets.push_back (f);
	double mask = -1e9;
	for (int i = 0; i <= 50; ++i)
	{
		const double up = 0.01 + 0.0198 * i, z = capital + up, half = opening / 2.0 - radius + std::sqrt (radius * radius - up * up);
		for (const Facet &f : facets)
		{
			std::vector<V3> cut;
			for (std::size_t k = 0; k < 3; ++k)
			{
				const V3 &a = f.p[k], &b = f.p[(k + 1) % 3];
				if ((a[2] < z) == (b[2] < z))
					continue;
				const double u = (z - a[2]) / (b[2] - a[2]);
				cut.push_back ({a[0] + u * (b[0] - a[0]), a[1] + u * (b[1] - a[1]), z});
			}
			for (int s = 0; cut.size () == 2 && s <= 40; ++s)
			{
				const double u = s / 40.0, x = cut[0][0] + u * (cut[1][0] - cut[0][0]), y = cut[0][1] + u * (cut[1][1] - cut[0][1]);
				if (y > wall + 0.01 && y < wall + 0.6)
					mask = std::max (mask, half - std::fabs (x - axis));
			}
		}
	}
	return mask;
}

inline void AddBox (Model &m, const V3 &a, const V3 &b)
{
	Piece p;
	p.terminal = "bouchon";
	for (int i = 0; i < 8; ++i)
		p.v.push_back ({i & 1 ? b[0] : a[0], i & 2 ? b[1] : a[1], i & 4 ? b[2] : a[2]});
	for (const std::array<unsigned, 4> &q : {std::array<unsigned, 4> {0, 2, 3, 1}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 6, 7, 3}, {0, 4, 6, 2}, {1, 3, 7, 5}})
		for (const std::array<unsigned, 3> &t : {std::array<unsigned, 3> {q[0], q[1], q[2]}, std::array<unsigned, 3> {q[0], q[2], q[3]}})
		{
			p.f.push_back (t);
			Facet f {{p.v[t[0]], p.v[t[1]], p.v[t[2]]}, {}, 0.0, Matter::Rubble, p.terminal};
			f.n = Cross (Sub (f.p[1], f.p[0]), Sub (f.p[2], f.p[0]));
			const double l = Length (f.n);
			for (double &c : f.n)
				c /= l;
			f.area = l / 2.0;
			m.facets.push_back (f);
		}
	m.pieces.push_back (p);
}

// Bouche les trois jours des combles, dans le mur de la facade.
inline void PlugLofts (Model &m)
{
	const double W = m.values.at ("largeur"), H = W * m.values.at ("elancement"), A = W * m.values.at ("basCote");
	const double top = H * m.values.at ("arase"), floor = H * m.values.at ("triforium"), sill = H * m.values.at ("appui");
	const double yWall = W / 2.0 + 0.5, yOut = W / 2.0 + A + m.values.at ("murBasCote"), slope = (sill - 0.3 - floor) / (yOut - yWall);
	const double y = yWall + 1.6, z = floor + (yOut - y) * slope;
	AddBox (m, {-0.9, -0.6, top + 2.4}, {-0.1, 0.6, top + 5.1});
	for (const double c : {-1.0, 1.0})
		AddBox (m, {-0.9, std::min (c * (y - 0.4), c * (y + 0.4)), z - 1.8}, {-0.1, std::max (c * (y - 0.4), c * (y + 0.4)), z - 0.2});
}

// Vides clos de plus de 5 m3, au pas `step`.
inline std::size_t LargeVoids (const Model &m, double step)
{
	const Union u = UnionOf (m.facets, step);
	return static_cast<std::size_t> (std::count_if (u.voids.begin (), u.voids.end (), [] (double v) { return v > 5.0; }));
}

} // namespace gothic_checks
