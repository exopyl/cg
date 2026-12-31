#pragma once

// Controles de l'eglise gothique : union des pieces par enroulement sur une grille de colonnes
// verticales, coplanaires superposees visibles, segment libre de toute face.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <numeric>
#include <vector>

#include "romanesque_matter_checks.h"

namespace gothic_checks
{

using namespace romanesque_checks;

struct Union
{
	std::size_t         solids = 0;
	std::size_t         negative = 0;   // cellules d'enroulement negatif : piece retournee ou repliee
	std::vector<double> voids;          // volumes des vides clos, m3, decroissants
};

// Colonnes au pas `step` ; dans chacune, l'enroulement cumule des faces donne les intervalles pleins, comptes en
// cellules entieres. Deux intervalles de colonnes voisines qui se recouvrent sont d'un meme morceau.
inline Union UnionOf (const std::vector<Facet> &facets, double step)
{
	std::array<double, 3> lo {1e9, 1e9, 1e9}, hi {-1e9, -1e9, -1e9};
	for (const Facet &f : facets)
		for (const V3 &p : f.p)
			for (std::size_t k = 0; k < 3; ++k)
			{
				lo[k] = std::min (lo[k], p[k]);
				hi[k] = std::max (hi[k], p[k]);
			}
	const std::array<double, 3> shift {0.0548, 0.0684, 0.0452};
	std::array<long, 3> size;
	for (std::size_t k = 0; k < 3; ++k)
	{
		lo[k] -= (2.0 + shift[k]) * step;
		size[k] = std::lround (std::ceil ((hi[k] - lo[k]) / step)) + 3;
	}
	struct Crossing
	{
		long cell;
		int  change;
	};
	std::vector<std::vector<Crossing>> columns (static_cast<std::size_t> (size[0] * size[1]));
	for (const Facet &f : facets)
	{
		std::array<V3, 3> p;
		for (std::size_t i = 0; i < 3; ++i)
			for (std::size_t k = 0; k < 3; ++k)
				p[i][k] = (f.p[i][k] - lo[k]) / step;
		const double d = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[2][0] - p[0][0]) * (p[1][1] - p[0][1]);
		if (std::fabs (d) < 1e-12)
			continue;
		const auto range = [&] (std::size_t k) {
			const auto [a, b] = std::minmax ({p[0][k], p[1][k], p[2][k]});
			return std::array<long, 2> {std::lround (std::ceil (a)), std::lround (std::floor (b))};
		};
		const std::array<long, 2> across = range (0), along = range (1);
		for (long x = across[0]; x <= across[1]; ++x)
			for (long y = along[0]; y <= along[1]; ++y)
			{
				// Chaque arete est evaluee dans un seul sens : deux faces voisines ne prennent ni ne perdent une colonne.
				bool in = true;
				for (std::size_t k = 0; k < 3 && in; ++k)
				{
					const V3 *a = &p[k], *b = &p[(k + 1) % 3];
					const bool flipped = (*b)[0] < (*a)[0] || ((*b)[0] == (*a)[0] && (*b)[1] < (*a)[1]);
					if (flipped)
						std::swap (a, b);
					const double side = ((*b)[0] - (*a)[0]) * (y - (*a)[1]) - ((*b)[1] - (*a)[1]) * (x - (*a)[0]);
					in = (side >= 0.0) == ((d > 0.0) != flipped);
				}
				if (!in)
					continue;
				const double u = ((x - p[0][0]) * (p[2][1] - p[0][1]) - (p[2][0] - p[0][0]) * (y - p[0][1])) / d;
				const double v = ((p[1][0] - p[0][0]) * (y - p[0][1]) - (x - p[0][0]) * (p[1][1] - p[0][1])) / d;
				const double z = p[0][2] + u * (p[1][2] - p[0][2]) + v * (p[2][2] - p[0][2]);
				columns[static_cast<std::size_t> (x * size[1] + y)].push_back ({std::lround (std::ceil (z)), d > 0.0 ? -1 : 1});
			}
	}

	struct Span
	{
		long from, to;
	};
	Union result;
	std::vector<std::vector<Span>> solid (columns.size ()), empty (columns.size ());
	for (std::size_t c = 0; c < columns.size (); ++c)
	{
		std::sort (columns[c].begin (), columns[c].end (), [] (const Crossing &a, const Crossing &b) { return a.cell < b.cell; });
		int winding = 0;
		long last = 0, opened = 0, vacant = 0;
		for (std::size_t i = 0; i < columns[c].size ();)
		{
			const long cell = columns[c][i].cell;
			const int before = winding;
			for (; i < columns[c].size () && columns[c][i].cell == cell; ++i)
				winding += columns[c][i].change;
			if (before < 0)
				result.negative += static_cast<std::size_t> (cell - last);
			if (before <= 0 && winding > 0)
				opened = cell;
			if (before > 0 && winding <= 0)
			{
				if (opened > vacant)
					empty[c].push_back ({vacant, opened});
				solid[c].push_back ({opened, cell});
				vacant = cell;
			}
			last = cell;
		}
		result.negative += winding == 0 ? 0 : 1;
		empty[c].push_back ({vacant, size[2]});
	}

	const auto volumes = [&] (const std::vector<std::vector<Span>> &spans) {
		std::vector<std::size_t> first (spans.size () + 1, 0);
		for (std::size_t c = 0; c < spans.size (); ++c)
			first[c + 1] = first[c] + spans[c].size ();
		std::vector<std::size_t> parent (first.back ());
		std::iota (parent.begin (), parent.end (), std::size_t {0});
		const auto root = [&] (std::size_t i) {
			while (parent[i] != i)
				i = parent[i] = parent[parent[i]];
			return i;
		};
		const auto link = [&] (std::size_t c, std::size_t d) {
			for (std::size_t i = 0, j = 0; i < spans[c].size () && j < spans[d].size ();)
			{
				const Span &a = spans[c][i], &b = spans[d][j];
				if (std::min (a.to, b.to) > std::max (a.from, b.from))
				{
					const std::size_t r = root (first[c] + i), s = root (first[d] + j);
					parent[std::max (r, s)] = std::min (r, s);
				}
				++(a.to < b.to ? i : j);
			}
		};
		const std::size_t deep = static_cast<std::size_t> (size[1]);
		for (std::size_t c = 0; c < spans.size (); ++c)
		{
			if (c + deep < spans.size ())
				link (c, c + deep);
			if ((c + 1) % deep != 0)
				link (c, c + 1);
		}
		std::vector<double> volume (parent.size (), 0.0);
		for (std::size_t c = 0; c < spans.size (); ++c)
			for (std::size_t i = 0; i < spans[c].size (); ++i)
				volume[root (first[c] + i)] += static_cast<double> (spans[c][i].to - spans[c][i].from) * step * step * step;
		volume.erase (std::remove (volume.begin (), volume.end (), 0.0), volume.end ());
		std::sort (volume.rbegin (), volume.rend ());
		return volume;
	};
	result.solids = volumes (solid).size ();
	result.voids = volumes (empty);
	result.voids.erase (result.voids.begin ());   // le dehors
	return result;
}

// Aire des faces de pieces differentes superposees dans un meme plan, tournees du meme cote et visibles :
// leur centre commun, avance de 1 mm, n'est dans aucune piece.
inline double VisibleOverlap (const Model &m)
{
	struct Face
	{
		std::size_t piece, facet;
		double      offset;
	};
	std::vector<std::size_t> owner;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		owner.insert (owner.end (), m.pieces[i].f.size (), i);
	std::map<std::array<long, 3>, std::vector<Face>> byNormal;
	for (std::size_t f = 0; f < m.facets.size (); ++f)
	{
		const V3 &n = m.facets[f].n;
		byNormal[{std::lround (n[0] * 100.0), std::lround (n[1] * 100.0), std::lround (n[2] * 100.0)}].push_back ({owner[f], f, Dot (n, m.facets[f].p[0])});
	}
	const UpRay inside (m.facets);
	double total = 0.0;
	for (auto &[key, faces] : byNormal)
	{
		std::sort (faces.begin (), faces.end (), [] (const Face &a, const Face &b) { return a.offset < b.offset; });
		for (std::size_t i = 0; i < faces.size (); ++i)
			for (std::size_t j = i + 1; j < faces.size () && faces[j].offset - faces[i].offset < 1e-3; ++j)
			{
				const Facet &a = m.facets[faces[i].facet], &b = m.facets[faces[j].facet];
				if (faces[i].piece == faces[j].piece || Dot (a.n, b.n) < 1.0 - 1e-8)
					continue;
				const double area = OverlapArea (a.p, b.p, a.n);
				if (!(area > 1e-6))
					continue;
				// Points de la plus petite des deux faces qui sont aussi dans l'autre.
				const Facet &small = a.area < b.area ? a : b, &large = a.area < b.area ? b : a;
				std::size_t shared = 0, seen = 0;
				for (int u = 1; u < 12; ++u)
					for (int v = 1; u + v < 12; ++v)
					{
						V3 q;
						for (std::size_t k = 0; k < 3; ++k)
							q[k] = small.p[0][k] + (small.p[1][k] - small.p[0][k]) * u / 12.0 + (small.p[2][k] - small.p[0][k]) * v / 12.0 + a.n[k] * 1e-3 +
							       (k == 0 ? 3.1e-6 : k == 1 ? 1.7e-6 : 0.0);
						bool in = true;
						for (std::size_t e = 0; e < 3 && in; ++e)
							in = Dot (a.n, Cross (Sub (large.p[(e + 1) % 3], large.p[e]), Sub (q, large.p[e]))) > 0.0;
						if (!in)
							continue;
						++shared;
						seen += inside.From (q).winding <= 0 ? 1 : 0;
					}
				if (shared > 0)
					total += area * static_cast<double> (seen) / static_cast<double> (shared);
			}
	}
	return total;
}

// Vrai si le segment a -> b ne traverse aucune face.
inline bool Free (const std::vector<Facet> &facets, const V3 &a, const V3 &b)
{
	for (const Facet &f : facets)
	{
		const double da = Dot (f.n, Sub (a, f.p[0])), db = Dot (f.n, Sub (b, f.p[0]));
		if ((da > 0.0) == (db > 0.0))
			continue;
		V3 q;
		for (std::size_t k = 0; k < 3; ++k)
			q[k] = a[k] + (b[k] - a[k]) * da / (da - db);
		bool in = true;
		for (std::size_t e = 0; e < 3 && in; ++e)
			in = Dot (f.n, Cross (Sub (f.p[(e + 1) % 3], f.p[e]), Sub (q, f.p[e]))) >= 0.0;
		if (in)
			return false;
	}
	return true;
}

} // namespace gothic_checks
