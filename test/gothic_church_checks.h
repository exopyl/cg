#pragma once

// Controles de l'eglise gothique : union des pieces par enroulement sur une grille de colonnes
// verticales, coplanaires superposees visibles, segment libre de toute face.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <string>
#include <utility>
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
	V3                  folded {};      // la premiere cellule d'enroulement negatif
	V3                  apart {};       // une cellule du plus petit morceau
	V3                  hollow {};      // une cellule du plus grand vide clos
};

// Colonnes au pas `step` ; dans chacune, l'enroulement cumule des faces donne les intervalles pleins, comptes en
// cellules entieres. Deux intervalles de colonnes voisines qui se recouvrent sont d'un meme morceau.
// `window` : seules les colonnes de ce rectangle (x0, x1, y0, y1) ; ce qui en touche le bord est tenu pour ouvert, et
// `solids` compte les morceaux de la seule fenetre.
inline Union UnionOf (const std::vector<Facet> &facets, double step, const std::optional<std::array<double, 4>> &window = std::nullopt)
{
	std::array<double, 3> lo {1e9, 1e9, 1e9}, hi {-1e9, -1e9, -1e9};
	for (const Facet &f : facets)
		for (const V3 &p : f.p)
			for (std::size_t k = 0; k < 3; ++k)
			{
				lo[k] = std::min (lo[k], p[k]);
				hi[k] = std::max (hi[k], p[k]);
			}
	if (window)
		for (std::size_t k = 0; k < 2; ++k)
		{
			lo[k] = (*window)[2 * k];
			hi[k] = (*window)[2 * k + 1];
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
			return std::array<long, 2> {std::max (0L, std::lround (std::ceil (a))), std::min (size[k] - 1, std::lround (std::floor (b)))};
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
	const auto centre = [&] (std::size_t column, long cell) {
		const std::size_t deep = static_cast<std::size_t> (size[1]);
		return V3 {lo[0] + static_cast<double> (column / deep) * step, lo[1] + static_cast<double> (column % deep) * step, lo[2] + static_cast<double> (cell) * step};
	};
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
			{
				if (result.negative == 0)
					result.folded = centre (c, last);
				result.negative += static_cast<std::size_t> (cell - last);
			}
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

	// Volumes des composantes ; avec `outside`, sans celle du dehors, qui comprend la derniere travee de chaque
	// colonne et, dans une fenetre, tout ce qui touche son bord.
	const auto volumes = [&] (const std::vector<std::vector<Span>> &spans, bool outside) {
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
		const auto join = [&] (std::size_t i) {
			const std::size_t r = root (first[1] - 1), s = root (i);
			parent[std::max (r, s)] = std::min (r, s);
		};
		for (std::size_t c = 0; outside && c < spans.size (); ++c)
		{
			const std::size_t x = c / deep, y = c % deep;
			const bool border = window && (x == 0 || y == 0 || y + 1 == deep || c + deep >= spans.size ());
			for (std::size_t i = border ? 0 : spans[c].size () - 1; i < spans[c].size (); ++i)
				join (first[c] + i);
		}
		std::vector<double> volume (parent.size (), 0.0);
		for (std::size_t c = 0; c < spans.size (); ++c)
			for (std::size_t i = 0; i < spans[c].size (); ++i)
				volume[root (first[c] + i)] += static_cast<double> (spans[c][i].to - spans[c][i].from) * step * step * step;
		if (outside)
		{
			volume[root (first[1] - 1)] = 0.0;
			double most = 0.0;
			for (std::size_t c = 0; c < spans.size (); ++c)
				for (std::size_t i = 0; i < spans[c].size (); ++i)
					if (const double v = volume[root (first[c] + i)]; v > most)
					{
						most = v;
						result.hollow = centre (c, spans[c][i].from);
					}
		}
		else
		{
			double least = 1e9;
			for (std::size_t c = 0; c < spans.size (); ++c)
				for (std::size_t i = 0; i < spans[c].size (); ++i)
					if (const double v = volume[root (first[c] + i)]; v < least)
					{
						least = v;
						result.apart = centre (c, spans[c][i].from);
					}
		}
		volume.erase (std::remove (volume.begin (), volume.end (), 0.0), volume.end ());
		std::sort (volume.rbegin (), volume.rend ());
		return volume;
	};
	result.solids = volumes (solid, false).size ();
	result.voids = volumes (empty, true);
	return result;
}

// Aires des faces de pieces differentes superposees dans un meme plan et tournees du meme cote. Un point du
// recouvrement est visible si, avance de 1 mm, il n'est dans aucune piece ; enfoui sinon.
struct Overlaps
{
	double visible = 0.0, buried = 0.0;
	V3     where {};             // un point visible du plus grand recouvrement
	std::string terminals;       // ses deux pieces
};

inline Overlaps OverlapsOf (const Model &m)
{
	struct Face
	{
		std::size_t piece, facet;
		double      offset;
	};
	std::map<std::array<long, 3>, std::vector<Face>> byNormal;
	for (std::size_t i = 0, f = 0; i < m.pieces.size (); ++i)
		for (std::size_t end = f + m.pieces[i].f.size (); f < end; ++f)
		{
			// Une normale proche du bord d'une case est rangee des deux cotes.
			const V3 &n = m.facets[f].n;
			std::set<std::array<long, 3>> keys;
			for (int corner = 0; corner < 8; ++corner)
			{
				std::array<long, 3> key;
				for (std::size_t k = 0; k < 3; ++k)
					key[k] = std::lround ((n[k] + ((corner >> k) & 1 ? 2e-4 : -2e-4)) * 100.0);
				keys.insert (key);
			}
			for (const std::array<long, 3> &key : keys)
				byNormal[key].push_back ({i, f, Dot (n, m.facets[f].p[0])});
		}
	const UpRay inside (m.facets);
	std::set<std::pair<std::size_t, std::size_t>> done;
	Overlaps result;
	double widest = 0.0;
	for (auto &[key, faces] : byNormal)
	{
		std::sort (faces.begin (), faces.end (), [] (const Face &a, const Face &b) { return a.offset < b.offset; });
		for (std::size_t i = 0; i < faces.size (); ++i)
			for (std::size_t j = i + 1; j < faces.size () && faces[j].offset - faces[i].offset < 1e-3; ++j)
			{
				const Facet &a = m.facets[faces[i].facet], &b = m.facets[faces[j].facet];
				if (faces[i].piece == faces[j].piece || Dot (a.n, b.n) < 1.0 - 1e-8)
					continue;
				const std::vector<V3> common = CommonPolygon (a.p, b.p, a.n);
				if (common.size () < 3 || !done.insert (std::minmax (faces[i].facet, faces[j].facet)).second)
					continue;
				double visible = 0.0;
				for (std::size_t c = 1; c + 1 < common.size (); ++c)
				{
					const V3 u = Sub (common[c], common[0]), v = Sub (common[c + 1], common[0]);
					const double area = Dot (a.n, Cross (u, v)) / 2.0;
					if (!(area > 1e-7))
						continue;
					const int parts = std::clamp (static_cast<int> (std::ceil (std::max ({Length (u), Length (v), Length (Sub (u, v))}) / 0.1)), 2, 24);
					// Centres des parts^2 triangles egaux d'une division reguliere.
					for (int s = 0; s < parts; ++s)
						for (int t = 0; s + t < parts; ++t)
							for (int down = 0; down < (s + t + 1 < parts ? 2 : 1); ++down)
							{
								const double p = (s + (1.0 + down) / 3.0) / parts, q = (t + (1.0 + down) / 3.0) / parts;
								V3 at;
								for (std::size_t k = 0; k < 3; ++k)
									at[k] = common[0][k] + p * u[k] + q * v[k] + a.n[k] * 1e-3 + (k == 0 ? 3.1e-6 : k == 1 ? 1.7e-6 : 0.0);
								const double part = area / (static_cast<double> (parts) * parts);
								if (inside.From (at).winding > 0)
								{
									result.buried += part;
									continue;
								}
								visible += part;
								if (visible > widest)
								{
									widest = visible;
									result.where = at;
									result.terminals = a.terminal + " " + std::to_string (faces[i].piece) + ", " + b.terminal + " " + std::to_string (faces[j].piece);
								}
							}
				}
				result.visible += visible;
			}
	}
	return result;
}

// De combien, en metres, une piece interieure sort des murs : facade, murs des bas-cotes, murs est, pans de l'abside.
// Negatif : la plus petite marge. `x1` : derniere ligne ; les cotes sont celles des nus exterieurs.
struct Envelope
{
	double west, x1, eastOfAisle, yNave, yAisle, centre;

	double Excess (const V3 &p) const
	{
		if (std::fabs (p[1]) > yNave)
			return std::max ({west - p[0], p[0] - (x1 + eastOfAisle), std::fabs (p[1]) - yAisle});
		double apse = -1e9;
		for (int i = 0; i < 5; ++i)
		{
			const double a = (-90.0 + 45.0 * i) * 3.14159265358979323846 / 180.0;
			apse = std::max (apse, (p[0] - centre) * std::cos (a) + p[1] * std::sin (a) - yNave);
		}
		return std::max (west - p[0], p[0] > x1 + eastOfAisle ? apse : -1e9);
	}
};

// Deplace une piece.
inline void Move (Model &m, std::size_t piece, const V3 &by)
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
