#pragma once

// Controles de maillage communs aux tests de l'architecture romane : fermeture,
// orientation, triangles non degeneres, faces coplanaires superposees.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace romanesque_checks
{

using V3 = std::array<double, 3>;
using Tri = std::array<unsigned, 3>;

struct Piece
{
	std::string      terminal;
	std::vector<V3>  v;
	std::vector<Tri> f;
};

inline V3 Sub (const V3 &a, const V3 &b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline double Dot (const V3 &a, const V3 &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline V3 Cross (const V3 &a, const V3 &b)
{
	return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}
inline double Length (const V3 &a) { return std::sqrt (Dot (a, a)); }

inline Piece PieceOf (const std::string &terminal, const std::vector<float> &v, unsigned v0, unsigned nv,
                      const std::vector<unsigned> &f, unsigned f0, unsigned nf)
{
	Piece p;
	p.terminal = terminal;
	for (unsigned i = v0; i < v0 + nv; ++i)
		p.v.push_back ({v[3 * i], v[3 * i + 1], v[3 * i + 2]});
	for (unsigned i = f0; i < f0 + nf; ++i)
		p.f.push_back ({f[3 * i] - v0, f[3 * i + 1] - v0, f[3 * i + 2] - v0});
	return p;
}

inline double Volume (const Piece &p)
{
	double sum = 0.0;
	for (const Tri &t : p.f)
		sum += Dot (Sub (p.v[t[0]], p.v[0]), Cross (Sub (p.v[t[1]], p.v[0]), Sub (p.v[t[2]], p.v[0])));
	return sum / 6.0;
}

// Vide si la piece est un volume ferme et oriente : chaque arete orientee est
// portee une fois, son opposee une fois, chaque sommet est utilise, le volume est
// positif, et aucune hauteur de triangle ne descend sous `minAltitude`.
inline std::string Defect (const Piece &p, double minAltitude = 1e-5)
{
	std::map<std::pair<unsigned, unsigned>, int> edges;
	std::vector<bool> used (p.v.size (), false);
	for (const Tri &t : p.f)
	{
		double longest = 0.0;
		for (int k = 0; k < 3; ++k)
		{
			if (t[k] >= p.v.size ())
				return "indice hors de la piece";
			used[t[k]] = true;
			++edges[{t[k], t[(k + 1) % 3]}];
			longest = std::max (longest, Length (Sub (p.v[t[k]], p.v[t[(k + 1) % 3]])));
		}
		const double area2 = Length (Cross (Sub (p.v[t[1]], p.v[t[0]]), Sub (p.v[t[2]], p.v[t[0]])));
		if (!(area2 > minAltitude * longest))
			return "triangle degenere";
	}
	for (const auto &[edge, count] : edges)
	{
		const auto opposite = edges.find ({edge.second, edge.first});
		if (count != 1 || opposite == edges.end () || opposite->second != 1)
			return "arete ouverte ou non variete";
	}
	if (std::find (used.begin (), used.end (), false) != used.end ())
		return "sommet isole";
	if (!(Volume (p) > 0.0))
		return "volume <= 0";
	return p.f.empty () ? "vide" : "";
}

// Polygone convexe commun a deux triangles d'un meme plan de normale unitaire `n`, vide si leurs boites sont a plus de
// 1 mm l'une de l'autre : des plans confondus a `planeSlack` pres ont des boites disjointes.
inline std::vector<V3> CommonPolygon (const std::array<V3, 3> &a, const std::array<V3, 3> &b, const V3 &n)
{
	for (std::size_t k = 0; k < 3; ++k)
		if (std::max ({a[0][k], a[1][k], a[2][k]}) + 1e-3 < std::min ({b[0][k], b[1][k], b[2][k]}) ||
		    std::max ({b[0][k], b[1][k], b[2][k]}) + 1e-3 < std::min ({a[0][k], a[1][k], a[2][k]}))
			return {};
	std::vector<V3> poly (a.begin (), a.end ());
	for (int k = 0; k < 3 && !poly.empty (); ++k)
	{
		const V3 inward = Cross (n, Sub (b[(k + 1) % 3], b[k]));
		std::vector<V3> cut;
		for (std::size_t i = 0; i < poly.size (); ++i)
		{
			const V3 &p = poly[i], &q = poly[(i + 1) % poly.size ()];
			const double dp = Dot (Sub (p, b[k]), inward), dq = Dot (Sub (q, b[k]), inward);
			if (dp >= 0.0)
				cut.push_back (p);
			if ((dp > 0.0 && dq < 0.0) || (dp < 0.0 && dq > 0.0))
			{
				const double t = dp / (dp - dq);
				cut.push_back ({p[0] + t * (q[0] - p[0]), p[1] + t * (q[1] - p[1]), p[2] + t * (q[2] - p[2])});
			}
		}
		poly = cut;
	}
	return poly;
}

// Son aire.
inline double OverlapArea (const std::array<V3, 3> &a, const std::array<V3, 3> &b, const V3 &n)
{
	const std::vector<V3> poly = CommonPolygon (a, b, n);
	double area = 0.0;
	for (std::size_t i = 1; i + 1 < poly.size (); ++i)
		area += Dot (n, Cross (Sub (poly[i], poly[0]), Sub (poly[i + 1], poly[0]))) / 2.0;
	return area;
}

// Aire des faces de pieces differentes superposees dans un meme plan et tournees
// du meme cote : deux surfaces visibles confondues, qui scintillent au rendu. `counted`, s'il est donne, juge chaque triangle du
// recouvrement et sa normale : faux, il n'est pas compte.
inline double CoplanarOverlap (const std::vector<Piece> &pieces, double planeSlack = 1e-4, const std::function<bool (const std::array<V3, 3> &, const V3 &)> &counted = {})
{
	struct Facet
	{
		std::size_t       piece;
		V3                n;
		double            offset;
		std::array<V3, 3> p;
	};
	std::map<std::array<long, 3>, std::vector<Facet>> byNormal;
	for (std::size_t i = 0; i < pieces.size (); ++i)
		for (const Tri &t : pieces[i].f)
		{
			Facet facet {i, {}, 0.0, {pieces[i].v[t[0]], pieces[i].v[t[1]], pieces[i].v[t[2]]}};
			facet.n = Cross (Sub (facet.p[1], facet.p[0]), Sub (facet.p[2], facet.p[0]));
			const double l = Length (facet.n);
			for (double &c : facet.n)
				c /= l;
			facet.offset = Dot (facet.n, facet.p[0]);
			byNormal[{std::lround (facet.n[0] * 100.0), std::lround (facet.n[1] * 100.0), std::lround (facet.n[2] * 100.0)}].push_back (facet);
		}
	double total = 0.0;
	for (auto &[key, facets] : byNormal)
	{
		std::sort (facets.begin (), facets.end (), [] (const Facet &a, const Facet &b) { return a.offset < b.offset; });
		for (std::size_t i = 0; i < facets.size (); ++i)
			for (std::size_t j = i + 1; j < facets.size () && facets[j].offset - facets[i].offset < planeSlack; ++j)
				if (facets[i].piece != facets[j].piece && Dot (facets[i].n, facets[j].n) > 1.0 - 1e-8)
				{
					const V3 &n = facets[i].n;
					if (!counted)
					{
						total += std::max (0.0, OverlapArea (facets[i].p, facets[j].p, n));
						continue;
					}
					const std::vector<V3> poly = CommonPolygon (facets[i].p, facets[j].p, n);
					for (std::size_t k = 1; k + 1 < poly.size (); ++k)
					{
						const double area = Dot (n, Cross (Sub (poly[k], poly[0]), Sub (poly[k + 1], poly[0]))) / 2.0;
						if (area > 1e-9 && counted ({poly[0], poly[k], poly[k + 1]}, n))
							total += area;
					}
				}
	}
	return total;
}

} // namespace romanesque_checks
