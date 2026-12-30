#pragma once

// Solides des reliefs d'impression (romanesque_tile_relief.cpp, romanesque_stone_relief.cpp).
// En-tete interne.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

#include <cgarchi/romanesque_wall.h>   // Point2, Point3

namespace cgarchi::shape_grammar::relief_detail
{

using romanesque::Point2;
using romanesque::Point3;
using Triangle = std::array<unsigned, 3>;

inline Point3 operator+ (const Point3 &a, const Point3 &b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
inline Point3 operator- (const Point3 &a, const Point3 &b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline Point3 operator* (double s, const Point3 &a) { return {s * a[0], s * a[1], s * a[2]}; }
inline double Dot (const Point3 &a, const Point3 &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline double Length (const Point3 &a) { return std::sqrt (Dot (a, a)); }
inline Point3 Unit (const Point3 &a) { return (1.0 / Length (a)) * a; }
inline Point3 Cross (const Point3 &a, const Point3 &b)
{
	return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

struct Solid
{
	std::vector<Point3>   points;
	std::vector<Triangle> faces;
};

inline double SolidVolume (const Solid &s)
{
	double sum = 0.0;
	for (const Triangle &t : s.faces)
		sum += Dot (s.points[t[0]] - s.points[0], Cross (s.points[t[1]] - s.points[0], s.points[t[2]] - s.points[0]));
	return sum / 6.0;
}

// Triangles d'un polygone simple en sens direct, par rangs de ses sommets : une des triangulations dont la plus petite hauteur
// d'un triangle est la plus grande. Des sommets alignes sont admis ; aucun triangle n'est plat. Vide si le polygone n'en a pas. Cout cubique.
inline std::vector<Triangle> TriangulationOf (const std::vector<Point2> &polygon)
{
	const std::size_t n = polygon.size ();
	const auto apart = [&] (std::size_t a, std::size_t b) { return std::hypot (polygon[b][0] - polygon[a][0], polygon[b][1] - polygon[a][1]); };
	const auto altitude = [&] (std::size_t a, std::size_t b, std::size_t c) {
		const Point2 &p = polygon[a], &q = polygon[b], &r = polygon[c];
		const double area = (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0]);
		return area > 0.0 ? area / std::max ({apart (a, b), apart (b, c), apart (c, a)}) : 0.0;
	};
	std::vector<double> best (n * n, 1e300);
	std::vector<std::size_t> apex (n * n, 0);
	for (std::size_t span = 2; span < n; ++span)
		for (std::size_t i = 0; i + span < n; ++i)
		{
			const std::size_t j = i + span;
			best[i * n + j] = 0.0;
			for (std::size_t k = i + 1; k < j; ++k)
			{
				const double sides = std::min (best[i * n + k], best[k * n + j]);
				if (!(sides > best[i * n + j]))
					continue;
				const double least = std::min (sides, altitude (i, k, j));
				if (least > best[i * n + j])
				{
					best[i * n + j] = least;
					apex[i * n + j] = k;
				}
			}
		}
	if (n < 3 || !(best[n - 1] > 0.0))
		return {};
	std::vector<Triangle> triangles;
	std::vector<std::array<std::size_t, 2>> open = {{0, n - 1}};
	while (!open.empty ())
	{
		const auto [i, j] = open.back ();
		open.pop_back ();
		if (j < i + 2)
			continue;
		const std::size_t k = apex[i * n + j];
		triangles.push_back ({static_cast<unsigned> (i), static_cast<unsigned> (k), static_cast<unsigned> (j)});
		open.push_back ({i, k});
		open.push_back ({k, j});
	}
	return triangles;
}

inline double Altitude (const Point3 &a, const Point3 &b, const Point3 &c)
{
	return Length (Cross (b - a, c - a)) / std::max ({Length (b - a), Length (c - b), Length (a - c), 1e-300});
}

} // namespace cgarchi::shape_grammar::relief_detail
