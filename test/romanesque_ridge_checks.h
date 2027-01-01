#pragma once

// Controles des tuiles faitieres et d'aretier, communs a l'eglise et a la basilique romanes : toute arete
// saillante d'un toit est couverte, chaque tuile est posee dans les pans, hors du reste de l'edifice et des autres
// tuiles. Les aretes sont cherchees sur le maillage des toits, jamais dans la grammaire.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "romanesque_fitting_checks.h"

namespace romanesque_checks
{

inline constexpr const char *kRidge = "roman.faitiere";

// Chapeau de la tour : la seule piece tournee en tuile.
inline bool IsRidgeCap (const Piece &piece, Matter matter) { return piece.terminal == "roman.tournee" && matter == Matter::Tile; }
inline bool IsRidgePiece (const Piece &piece, Matter matter) { return piece.terminal == kRidge || IsRidgeCap (piece, matter); }

inline constexpr double kRidgeJoint = 0.015;     // m, RM-66
inline constexpr double kHipOverlap = 0.06;      // m, en plan, RM-66

struct RidgeFaults
{
	std::size_t tiles = 0, hips = 0, caps = 0, lines = 0, tested = 0;   // hips : tuiles en pente ; lines : aretes des toits
	std::size_t floating = 0;   // points du dessous d'une tuile hors des pans
	std::size_t buried = 0;     // points d'une tuile dans autre chose qu'un toit ou une tuile
	std::size_t tight = 0;      // a moins de 5 cm sous autre chose
	std::size_t crossed = 0;    // dans une autre tuile, hors du recouvrement des aretiers
	std::size_t open = 0;       // points du bout haut d'une tuile d'aretier que rien ne couvre
	double      bare = 0.0;     // m, plus long morceau d'arete a nu
	std::vector<double> bareOf; // m, le meme, arete par arete, dans l'ordre de RidgeLines
	double      least = 1e9;    // m, plus petite hauteur d'une tuile au-dessus de l'arete

	std::size_t Bad () const { return floating + buried + tight + crossed + open + (bare > kRidgeJoint + 0.011 ? 1 : 0) + (tiles > 0 && least < 0.03 ? 1 : 0); }
	std::string Text () const
	{
		return "faitieres : flottent " + std::to_string (floating) + ", dans l'edifice " + std::to_string (buried) + ", serrees " + std::to_string (tight) + ", traversees " +
		       std::to_string (crossed) + ", bouts ouverts " + std::to_string (open) + ", arete nue sur " + std::to_string (bare) + " m, hauteur " + std::to_string (least) + " ";
	}
};

// Aretes convexes entre deux pans tournes vers le haut d'une couverture. Les facettes voisines du demi-cone de
// l'abside se plient bien moins (cosinus au moins 0,98) que deux versants a la pente de 0,2 (0,96).
inline std::vector<std::array<V3, 2>> RidgeLines (const Model &m)
{
	std::vector<std::array<V3, 2>> lines;
	std::size_t first = 0;
	for (std::size_t i = 0; i < m.pieces.size (); first += m.pieces[i].f.size (), ++i)
	{
		const Piece &piece = m.pieces[i];
		if (IsRidgePiece (piece, m.matters[i].front ()))
			continue;
		std::map<std::pair<unsigned, unsigned>, std::size_t> faceOf;
		for (std::size_t f = 0; f < piece.f.size (); ++f)
			if (m.matters[i][f] == Matter::Tile && m.facets[first + f].n[2] > 0.05)
				for (int k = 0; k < 3; ++k)
					faceOf[{piece.f[f][k], piece.f[f][(k + 1) % 3]}] = first + f;
		for (const auto &[edge, face] : faceOf)
		{
			const auto other = faceOf.find ({edge.second, edge.first});
			if (edge.first > edge.second || other == faceOf.end () || Dot (m.facets[face].n, m.facets[other->second].n) > 0.975)
				continue;
			const Facet &g = m.facets[other->second];
			const V3 middle = {(g.p[0][0] + g.p[1][0] + g.p[2][0]) / 3.0, (g.p[0][1] + g.p[1][1] + g.p[2][1]) / 3.0, (g.p[0][2] + g.p[1][2] + g.p[2][2]) / 3.0};
			if (Dot (m.facets[face].n, Sub (middle, piece.v[edge.first])) < 0.0)
				lines.push_back ({piece.v[edge.first], piece.v[edge.second]});
		}
	}
	return lines;
}

inline RidgeFaults RidgeFaultsOf (const Model &m)
{
	RidgeFaults faults;
	std::vector<std::size_t> firsts, tiles;
	Bounds box;
	for (std::size_t i = 0, first = 0; i < m.pieces.size (); first += m.pieces[i].f.size (), ++i)
	{
		firsts.push_back (first);
		if (!IsRidgePiece (m.pieces[i], m.matters[i].front ()))
			continue;
		tiles.push_back (i);
		for (const V3 &v : m.pieces[i].v)
			box.Add (v);
	}
	std::vector<Facet> roofs, ridges, others;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		const bool ridge = IsRidgePiece (m.pieces[i], m.matters[i].front ());
		for (std::size_t f = firsts[i]; f < firsts[i] + m.pieces[i].f.size (); ++f)
		{
			const Facet &facet = m.facets[f];
			// Rayons vers le haut : seules comptent les faces au-dessus, ou autour, des tuiles.
			if (!tiles.empty () && (std::max ({facet.p[0][2], facet.p[1][2], facet.p[2][2]}) < box.lo[2] - 0.1 || std::min ({facet.p[0][1], facet.p[1][1], facet.p[2][1]}) > box.hi[1] + 0.1 ||
			                        std::max ({facet.p[0][1], facet.p[1][1], facet.p[2][1]}) < box.lo[1] - 0.1))
				continue;
			(ridge ? ridges : m.pieces[i].terminal == "roman.couronnement" || facet.matter != Matter::Tile ? others : roofs).push_back (facet);
		}
	}
	const UpRay inRoofs (roofs), inRidges (ridges), inOthers (others);
	const auto within = [] (const UpRay &ray, const V3 &q, int own = 0) {
		return ray.From (q).winding > own && ray.From ({q[0] + 1e-4, q[1] + 2e-4, q[2]}).winding > own;
	};
	const auto everywhere = [] (const V3 &, const V3 &) { return true; };

	for (const std::array<V3, 2> &line : RidgeLines (m))
	{
		++faults.lines;
		const V3 way = Sub (line[1], line[0]);
		const int n = static_cast<int> (std::ceil (Length (way) / 0.005));
		int run = 0;
		faults.bareOf.push_back (0.0);
		for (int i = 0; i < n; ++i)
		{
			const double t = (i + 0.5) / n;
			const V3 q = {line[0][0] + t * way[0] + 1.3e-5, line[0][1] + t * way[1] + 2.1e-5, line[0][2] + t * way[2] + 0.01};
			// Dans un mur, un toit n'a pas d'arete a couvrir.
			run = within (inRidges, q) || within (inOthers, q) ? 0 : run + 1;
			faults.bareOf.back () = std::max (faults.bareOf.back (), run * Length (way) / n);
			faults.bare = std::max (faults.bare, faults.bareOf.back ());
		}
	}

	std::vector<V3> points;
	for (const std::size_t i : tiles)
	{
		const Piece &piece = m.pieces[i];
		const Bounds b = BoundsOf (piece);
		const bool cap = piece.terminal != kRidge;
		V3 axis = {};
		double low = 1e9, high = -1e9;   // le long de l'axe, vers le bas pour une tuile en pente
		bool hip = false;
		if (cap)
			++faults.caps;
		else
		{
			++faults.tiles;
			// Premier sommet de chaque coupe : le dessous, sous l'arete.
			axis = Sub (piece.v[piece.v.size () - 8], piece.v[0]);
			const double length = Length (axis);
			for (double &c : axis)
				c /= length;
			hip = std::fabs (axis[2]) > 1e-3;
			faults.hips += hip ? 1 : 0;
			for (const V3 &v : piece.v)
			{
				low = std::min (low, Dot (v, axis));
				high = std::max (high, Dot (v, axis));
			}
			// Au-dessus de l'arete, au milieu, depuis 4 mm au-dessus du dessous des bords : le sommet de la tuile moins le dessus des pans.
			const V3 middle = {(piece.v[0][0] + piece.v[piece.v.size () - 8][0]) / 2.0 + 1.3e-5, (piece.v[0][1] + piece.v[piece.v.size () - 8][1]) / 2.0 + 2.1e-5,
			                   (piece.v[0][2] + piece.v[piece.v.size () - 8][2]) / 2.0 + 0.004};
			double rise = 0.0;
			for (V3 q = middle; rise < 0.3; rise += 0.002, q[2] += 0.002)
				if (!within (inRidges, q))
					break;
			double sunk = 0.0;
			for (V3 q = middle; sunk < 0.3; sunk += 0.002, q[2] += 0.002)
				if (!within (inRoofs, q))
					break;
			faults.least = std::min (faults.least, rise - sunk);
		}
		for (std::size_t f = firsts[i]; f < firsts[i] + piece.f.size (); ++f)
		{
			const Facet &facet = m.facets[f];
			points.clear ();
			FinePoints (facet.p, facet.n, 0.08, everywhere, points);
			const double lengthwise = Dot (facet.n, axis);
			const bool under = facet.n[2] < -0.3 && std::fabs (lengthwise) < 0.7;
			for (const V3 &q : points)
			{
				++faults.tested;
				const V3 in = {q[0] - 5e-3 * facet.n[0], q[1] - 5e-3 * facet.n[1], q[2] - 5e-3 * facet.n[2]};
				faults.floating += under && !within (inRoofs, q) ? 1 : 0;
				faults.buried += within (inOthers, in) ? 1 : 0;
				faults.tight += within (inOthers, {q[0], q[1], q[2] + 0.05}) ? 1 : 0;
				if (cap)
					continue;
				const double s = Dot (q, axis), end = std::min (s - low, high - s);
				// Sous le chapeau, les tuiles des quatre aretes ne se touchent pas non plus.
				const bool shared = hip && end < 1.5 * kHipOverlap + 0.01;
				const bool top = hip && b.hi[2] - q[2] < 0.35 && s - low < 0.35;
				faults.crossed += !shared && !top && within (inRidges, in, 1) ? 1 : 0;
				faults.open += hip && lengthwise < -0.9 && !within (inRidges, q) ? 1 : 0;
			}
		}
	}
	return faults;
}

// Copie de `m` ou les sommets des tuiles faitieres et du chapeau sont deplaces.
template <class Move>
Model WithRidges (Model m, Move move)
{
	std::size_t first = 0;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		Piece &piece = m.pieces[i];
		if (IsRidgePiece (piece, m.matters[i].front ()))
		{
			for (std::size_t f = first; f < first + piece.f.size (); ++f)
				for (V3 &p : m.facets[f].p)
					p = move (p);
			for (V3 &p : piece.v)
				p = move (p);
		}
		first += piece.f.size ();
	}
	return m;
}

// Cotes d'une faitiere horizontale, le long de x : la tuile entiere, puis le corps entre ses deux bords releves.
struct RidgeTile
{
	Bounds whole, body;

	double Width () const { return whole.hi[1] - whole.lo[1]; }
	double BodyWidth () const { return body.hi[1] - body.lo[1]; }
	double LowLip () const { return body.lo[0] - whole.lo[0]; }
	double HighLip () const { return whole.hi[0] - body.hi[0]; }
};

inline RidgeTile RidgeTileOf (const Piece &piece)
{
	RidgeTile tile;
	tile.whole = BoundsOf (piece);
	for (const V3 &v : piece.v)
		if (v[0] > tile.whole.lo[0] + 1e-3 && v[0] < tile.whole.hi[0] - 1e-3)
			tile.body.Add (v);
	return tile;
}

inline std::size_t RidgeCount (const Model &m)
{
	std::size_t n = 0;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		n += IsRidgePiece (m.pieces[i], m.matters[i].front ()) ? 1 : 0;
	return n;
}

} // namespace romanesque_checks
