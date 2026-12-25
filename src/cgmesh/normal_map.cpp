#include "normal_map.h"

#include "parallel_ranges.h"

#include <cmath>
#include <cstddef>

std::shared_ptr<Img> normalMapFromHeights (const std::vector<float>& heights, unsigned int width,
                                           unsigned int height, const NormalMapOptions& options)
{
	if (width == 0 || height == 0 || heights.size () != (std::size_t)width * height)
		return nullptr;
	auto out = std::make_shared<Img> (width, height);
	if (out->data () == nullptr)
		return nullptr;

	const auto at = [&] (unsigned int x, unsigned int y) {
		const float h = heights[(std::size_t)y * width + x];
		return std::isfinite (h) ? (double)h : 0.0;
	};
	// Voisins de `i` sur un axe de `n` texels, et l'ecart qui les separe.
	struct Neighbours { unsigned int before, after; double span; };
	const auto neighbours = [] (unsigned int i, unsigned int n, bool repeat) {
		if (n == 1)
			return Neighbours { 0, 0, 1.0 };
		if (repeat)
			return Neighbours { i == 0 ? n - 1 : i - 1, i + 1 == n ? 0 : i + 1, 2.0 };
		const unsigned int before = i == 0 ? 0 : i - 1, after = i + 1 == n ? i : i + 1;
		return Neighbours { before, after, (double)(after - before) };
	};
	// Une composante nulle vaut 127,5, le point de bascule de l'arrondi : la marge la
	// fait toujours tomber sur 128, quel que soit le residu du calcul.
	const auto byte = [] (double v) { return (unsigned char)((0.5 * v + 0.5) * 255.0 + 0.5 + 1e-6); };

	unsigned char* data = out->data ();
	cgmesh_internal::ParallelRanges (height, 64u, [&] (unsigned int begin, unsigned int end) {
		for (unsigned int y = begin; y < end; ++y)
		{
			const Neighbours v = neighbours (y, height, options.repeat[1]);
			for (unsigned int x = 0; x < width; ++x)
			{
				const Neighbours u = neighbours (x, width, options.repeat[0]);
				const double right = (at (u.after, y) - at (u.before, y)) / u.span;
				// Les lignes descendent, Y monte.
				const double up = (at (x, v.before) - at (x, v.after)) / v.span;
				double sx = options.slope[0][0] * right + options.slope[0][1] * up;
				double sy = options.slope[1][0] * right + options.slope[1][1] * up;
				double length = std::sqrt (sx * sx + sy * sy + 1.0);
				if (!std::isfinite (length))
				{
					sx = sy = 0.0;
					length = 1.0;
				}
				unsigned char* p = data + 4 * ((std::size_t)y * width + x);
				p[0] = byte (-sx / length);
				p[1] = byte (-sy / length);
				p[2] = byte (1.0 / length);
				p[3] = 255;
			}
		}
	});
	return out;
}
