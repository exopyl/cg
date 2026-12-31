#pragma once

// Epaisseur de la matiere sous les faces visibles d'un edifice de pieces closes qui se penetrent, sans union.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "romanesque_mesh_checks.h"

namespace gothic_checks
{

using namespace romanesque_checks;

// Nombre de pieces qui contiennent un point, par une verticale vers le haut. Un point au droit d'une arete n'est pas sur : le decaler.
class Solids
{
public:
	explicit Solids (const Model &m)
	{
		for (const Piece &p : m.pieces)
			for (const auto &f : p.f)
			{
				const Triangle t {p.v[f[0]], p.v[f[1]], p.v[f[2]]};
				const double area = (t[1][0] - t[0][0]) * (t[2][1] - t[0][1]) - (t[1][1] - t[0][1]) * (t[2][0] - t[0][0]);
				if (std::fabs (area) < 1e-12)
					continue;
				const auto cell = [&t] (int k, bool high) {
					const double x = high ? std::max ({t[0][k], t[1][k], t[2][k]}) : std::min ({t[0][k], t[1][k], t[2][k]});
					return static_cast<int> (std::floor (x / kCell));
				};
				for (int i = cell (0, false); i <= cell (0, true); ++i)
					for (int j = cell (1, false); j <= cell (1, true); ++j)
						m_cells[{i, j}].push_back (t);
			}
	}

	int At (const V3 &p) const
	{
		const auto it = m_cells.find ({static_cast<int> (std::floor (p[0] / kCell)), static_cast<int> (std::floor (p[1] / kCell))});
		int count = 0;
		if (it != m_cells.end ())
			for (const Triangle &t : it->second)
			{
				const auto side = [&] (const V3 &a, const V3 &b) { return (b[0] - a[0]) * (p[1] - a[1]) - (b[1] - a[1]) * (p[0] - a[0]); };
				const double u = side (t[1], t[2]), v = side (t[2], t[0]), w = side (t[0], t[1]), sum = u + v + w;
				if (!((u > 0 && v > 0 && w > 0) || (u < 0 && v < 0 && w < 0)) || (u * t[0][2] + v * t[1][2] + w * t[2][2]) / sum <= p[2])
					continue;
				count += sum > 0 ? 1 : -1;   // sortie par le dessus, ou entree par le dessous
			}
		return count;
	}

private:
	using Triangle = std::array<V3, 3>;
	static constexpr double kCell = 0.5;
	std::map<std::pair<int, int>, std::vector<Triangle>> m_cells;
};

struct Thickness
{
	double visible = 0.0;       // m2 de faces a l'air libre
	double thin = 0.0;          // dont m2 devant moins de `least` de matiere
	double least = 0.0;         // la plus faible epaisseur vue, au pas de 5 mm
	V3     where {};
};

// Faces de `piece` a l'air libre, sondees en leur centre et aux milieux de leurs centres et sommets, vers l'interieur jusqu'a `least`.
inline Thickness ThicknessOf (const Solids &solids, const Piece &piece, double least)
{
	Thickness result;
	result.least = least;
	for (const auto &f : piece.f)
	{
		const V3 &a = piece.v[f[0]], &b = piece.v[f[1]], &c = piece.v[f[2]];
		const V3 ab {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, ac {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
		const V3 n {ab[1] * ac[2] - ab[2] * ac[1], ab[2] * ac[0] - ab[0] * ac[2], ab[0] * ac[1] - ab[1] * ac[0]};
		const double size = std::hypot (n[0], n[1], n[2]);
		if (size < 1e-9)
			continue;
		const double weights[4][3] = {{0.334, 0.335, 0.331}, {0.667, 0.168, 0.165}, {0.166, 0.667, 0.167}, {0.168, 0.165, 0.667}};
		for (const auto &w : weights)
		{
			const auto inside = [&] (double depth) {
				V3 p;
				for (int k = 0; k < 3; ++k)
					p[k] = w[0] * a[k] + w[1] * b[k] + w[2] * c[k] - n[k] / size * depth;
				return p;
			};
			if (solids.At (inside (-1e-4)) != 0)
				continue;
			result.visible += size / 8.0;
			double depth = 1e-4;
			while (depth < least && solids.At (inside (depth)) > 0)
				depth += 0.005;
			if (depth >= least)
				continue;
			result.thin += size / 8.0;
			if (depth < result.least)
			{
				result.least = depth;
				result.where = inside (0.0);
			}
		}
	}
	return result;
}

// Plus faible distance, au plus `least`, du dessous a l'air libre du voutain `piece` a son dos, le long de la normale du dessous, en `n`
// points par cote de face. Le dessous est fait de la premiere moitie de ses sommets, le dos de la seconde. `solids` : tout l'edifice.
inline double LeastUnder (const Solids &solids, const Piece &piece, double least, int n)
{
	const auto below = [&piece] (const auto &f) { return static_cast<int> (std::count_if (f.begin (), f.end (), [&piece] (const auto i) { return static_cast<std::size_t> (i) < piece.v.size () / 2; })); };
	for (const auto &f : piece.f)
	{
		if (below (f) != 3)
			continue;
		const V3 &a = piece.v[f[0]], ab = Sub (piece.v[f[1]], a), ac = Sub (piece.v[f[2]], a);
		V3 out = Cross (ab, ac);
		const double size = Length (out);
		if (size < 1e-9)
			continue;
		for (double &x : out)
			x /= size;
		for (int i = 0; i <= n; ++i)
			for (int j = 0; i + j <= n; ++j)
			{
				const double u = (i + 0.0013) / (n + 0.0037), v = (j + 0.0011) / (n + 0.0037);
				V3 at, ahead;
				for (int k = 0; k < 3; ++k)
				{
					at[k] = a[k] + u * ab[k] + v * ac[k];
					ahead[k] = at[k] + 1e-4 * out[k];
				}
				for (const auto &g : piece.f)
				{
					if (below (g) != 0)
						continue;
					const V3 &p = piece.v[g[0]], &q = piece.v[g[1]], &r = piece.v[g[2]], face = Cross (Sub (q, p), Sub (r, p));
					const double slope = Dot (face, out), depth = slope < 0.0 ? Dot (Sub (at, p), face) / slope : 0.0;
					if (!(depth > 0.0 && depth < least))
						continue;
					const V3 end {at[0] - depth * out[0], at[1] - depth * out[1], at[2] - depth * out[2]};
					const auto side = [&] (const V3 &s, const V3 &t) { return Dot (Cross (Sub (t, s), Sub (end, s)), face); };
					if (side (p, q) >= 0.0 && side (q, r) >= 0.0 && side (r, p) >= 0.0 && solids.At (ahead) == 0)
						least = depth;
				}
			}
	}
	return least;
}

} // namespace gothic_checks
