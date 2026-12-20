#include <cgarchi/gothic_rose_roughness.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <stdexcept>

namespace cgarchi::roughness
{

namespace
{

double PixelSize (const Window &window, int width)
{
	return (window.xMax - window.xMin) / static_cast<double> (width);
}

void RequireFinite (const std::vector<GothicRing> &rings)
{
	for (const GothicRing &ring : rings)
		for (const Vector2d &v : ring)
			if (!std::isfinite (v.x) || !std::isfinite (v.y))
				throw std::invalid_argument ("rugosite : sommet non fini");
}

// Decoupe de Liang-Barsky du segment (u0, v0) -> (u1, v1) au rectangle [0, w] x [0, h] ;
// faux si le segment est dehors. Un segment interieur est rendu inchange.
bool ClipToImage (double &u0, double &v0, double &u1, double &v1, double w, double h)
{
	double t0 = 0.0, t1 = 1.0;
	const double du = u1 - u0, dv = v1 - v0;
	const double q[4][2] = {{-du, u0}, {du, w - u0}, {-dv, v0}, {dv, h - v0}};
	for (const auto &[pk, qk] : q)
	{
		if (pk == 0.0)
		{
			if (qk < 0.0)
				return false;
			continue;
		}
		const double t = qk / pk;
		if (pk < 0.0)
			t0 = std::max (t0, t);
		else
			t1 = std::min (t1, t);
		if (t0 > t1)
			return false;
	}
	const double su = u0, sv = v0;
	if (t1 < 1.0)
	{
		u1 = su + t1 * du;
		v1 = sv + t1 * dv;
	}
	if (t0 > 0.0)
	{
		u0 = su + t0 * du;
		v0 = sv + t0 * dv;
	}
	return true;
}

} // namespace

std::size_t Bitmap::Black () const
{
	return static_cast<std::size_t> (std::count (pixels.begin (), pixels.end (), std::uint8_t {1}));
}

Bitmap EmptyBitmap (const Window &window, int width)
{
	return Bitmap (width, ImageHeight (window, width));
}

int ImageHeight (const Window &window, int width)
{
	const double w = window.xMax - window.xMin, h = window.yMax - window.yMin;
	if (!(w > 0.0) || !(h > 0.0) || !std::isfinite (w) || !std::isfinite (h) || width <= 0)
		throw std::invalid_argument ("rugosite : fenetre vide ou largeur nulle");
	const double height = std::round (static_cast<double> (width) * h / w);
	if (!(height < static_cast<double> (std::numeric_limits<int>::max ())))
		throw std::invalid_argument ("rugosite : image trop haute");
	return std::max (1, static_cast<int> (height));
}

Bitmap FilledBitmap (const std::vector<GothicRing> &rings, const Window &window, int width)
{
	RequireFinite (rings);
	Bitmap image = EmptyBitmap (window, width);
	const double p = PixelSize (window, width);
	std::vector<double> xs;
	for (int row = 0; row < image.height; ++row)
	{
		const double yc = window.yMax - (row + 0.5) * p;
		xs.clear ();
		for (const GothicRing &ring : rings)
			for (std::size_t i = 0, n = ring.size (); i < n; ++i)
			{
				const Vector2d &a = ring[i], &b = ring[(i + 1) % n];
				if ((a.y <= yc) != (b.y <= yc))
					xs.push_back (a.x + (yc - a.y) * (b.x - a.x) / (b.y - a.y));
			}
		std::sort (xs.begin (), xs.end ());
		for (std::size_t k = 0; k + 1 < xs.size (); k += 2)
		{
			const double first = std::ceil ((xs[k] - window.xMin) / p - 0.5);
			const double last = std::ceil ((xs[k + 1] - window.xMin) / p - 0.5) - 1.0;
			if (!(first <= static_cast<double> (image.width - 1)) || !(last >= 0.0))
				continue;
			const int i0 = static_cast<int> (std::max (first, 0.0));
			const int i1 = static_cast<int> (std::min (last, static_cast<double> (image.width - 1)));
			for (int i = i0; i <= i1; ++i)
				image.Set (i, row);
		}
	}
	return image;
}

Bitmap LineBitmap (const std::vector<GothicRing> &rings, const Window &window, int width)
{
	RequireFinite (rings);
	Bitmap image = EmptyBitmap (window, width);
	const double p = PixelSize (window, width);
	const auto mark = [&image] (long long x, long long y) {
		if (x >= 0 && y >= 0 && x < image.width && y < image.height)
			image.Set (static_cast<int> (x), static_cast<int> (y));
	};
	const double inf = std::numeric_limits<double>::infinity ();
	for (const GothicRing &ring : rings)
		for (std::size_t i = 0, n = ring.size (); n > 1 && i < n; ++i)
		{
			// Extremites ordonnees : un segment donne les memes cellules dans les deux sens (un
			// croisement exact d'un coin de grille est departage par le sens du parcours).
			const Vector2d &p0 = ring[i], &p1 = ring[(i + 1) % n];
			const bool swap = p1.x < p0.x || (p1.x == p0.x && p1.y < p0.y);
			const Vector2d &a = swap ? p1 : p0, &b = swap ? p0 : p1;
			double u0 = (a.x - window.xMin) / p, v0 = (window.yMax - a.y) / p;
			double u1 = (b.x - window.xMin) / p, v1 = (window.yMax - b.y) / p;
			if (!std::isfinite (u0) || !std::isfinite (v0) || !std::isfinite (u1) || !std::isfinite (v1) ||
			    !ClipToImage (u0, v0, u1, v1, static_cast<double> (image.width), static_cast<double> (image.height)))
				continue;
			long long ix = static_cast<long long> (std::floor (u0)), iy = static_cast<long long> (std::floor (v0));
			const long long ex = static_cast<long long> (std::floor (u1)), ey = static_cast<long long> (std::floor (v1));
			const double du = u1 - u0, dv = v1 - v0;
			const int sx = du > 0.0 ? 1 : -1, sy = dv > 0.0 ? 1 : -1;
			double tMaxX = du != 0.0 ? (sx > 0 ? static_cast<double> (ix + 1) - u0 : u0 - static_cast<double> (ix)) / std::fabs (du) : inf;
			double tMaxY = dv != 0.0 ? (sy > 0 ? static_cast<double> (iy + 1) - v0 : v0 - static_cast<double> (iy)) / std::fabs (dv) : inf;
			const double tDeltaX = du != 0.0 ? 1.0 / std::fabs (du) : inf;
			const double tDeltaY = dv != 0.0 ? 1.0 / std::fabs (dv) : inf;
			mark (ix, iy);
			for (long long steps = std::llabs (ex - ix) + std::llabs (ey - iy); steps > 0 && (ix != ex || iy != ey); --steps)
			{
				if (tMaxX < tMaxY)
				{
					ix += sx;
					tMaxX += tDeltaX;
				}
				else
				{
					iy += sy;
					tMaxY += tDeltaY;
				}
				mark (ix, iy);
			}
		}
	return image;
}

std::array<std::size_t, 4> CountBoxes (const Bitmap &bitmap)
{
	std::array<std::size_t, 4> counts {};
	for (std::size_t k = 0; k < kBoxSizes.size (); ++k)
	{
		const int box = kBoxSizes[k];
		const int nx = (bitmap.width + box - 1) / box, ny = (bitmap.height + box - 1) / box;
		std::vector<std::uint8_t> occupied (static_cast<std::size_t> (nx) * static_cast<std::size_t> (ny), 0);
		for (int y = 0; y < bitmap.height; ++y)
			for (int x = 0; x < bitmap.width; ++x)
				if (bitmap.At (x, y))
					occupied[static_cast<std::size_t> (y / box) * static_cast<std::size_t> (nx) + static_cast<std::size_t> (x / box)] = 1;
		counts[k] = static_cast<std::size_t> (std::count (occupied.begin (), occupied.end (), std::uint8_t {1}));
	}
	return counts;
}

Roughness FromCounts (const std::array<double, 4> &counts)
{
	for (double c : counts)
		if (!(c > 0.0) || !std::isfinite (c))
			throw std::invalid_argument ("rugosite : compte de boites nul ou non fini");
	const double h = std::log (2.0);
	const double y0 = std::log (counts[0]), y1 = std::log (counts[1]), y2 = std::log (counts[2]), y3 = std::log (counts[3]);
	Roughness r;
	for (std::size_t k = 0; k < counts.size (); ++k)
		r.counts[k] = static_cast<std::size_t> (std::llround (counts[k]));
	r.ps = (-2.0 * y0 + 9.0 * y1 - 18.0 * y2 + 11.0 * y3) / (6.0 * h);
	r.pr = (-1.5 * y0 - 0.5 * y1 + 0.5 * y2 + 1.5 * y3) / (5.0 * h);
	return r;
}

Roughness Measure (const Bitmap &bitmap)
{
	const std::array<std::size_t, 4> counts = CountBoxes (bitmap);
	Roughness r = FromCounts ({static_cast<double> (counts[0]), static_cast<double> (counts[1]), static_cast<double> (counts[2]), static_cast<double> (counts[3])});
	r.counts = counts;
	return r;
}

} // namespace cgarchi::roughness
