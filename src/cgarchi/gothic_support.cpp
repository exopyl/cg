#include <cgarchi/gothic_support.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <stdexcept>
#include <string>

namespace cgarchi
{
namespace gothic
{

namespace
{

constexpr double kPi = 3.14159265358979323846;
constexpr double kGrip = 0.05;         // m : un fut entre dans la plinthe, une corbeille dans le tailloir
constexpr double kBellInset = 0.02;    // m : retrait du haut du noyau evase sur le dessous du tailloir
constexpr double kColumnInset = 0.03;  // m : de meme, pour les colonnes
constexpr double kCutInset = 0.005;    // m : une coupe recule de la base et du tailloir au noyau, puis aux colonnes, sans plan commun
constexpr double kSameAngle = 0.035;   // rad
constexpr double kInfinity = HUGE_VAL;

using Ring = std::vector<Point3>;

[[noreturn]] void Refuse (const std::string &motif)
{
	throw std::invalid_argument (motif);
}

void RequireRising (const std::vector<double> &levels, const std::string &what)
{
	for (std::size_t i = 0; i < levels.size (); ++i)
		if (!std::isfinite (levels[i]) || (i > 0 && !(levels[i] > levels[i - 1])))
			Refuse (what + " : niveaux qui ne montent pas");
}

void RequirePositive (const std::vector<double> &values, const std::string &what)
{
	for (const double v : values)
		if (!std::isfinite (v) || !(v > 0.0))
			Refuse (what + " : cote non finie ou nulle");
}

Point3 Minus (const Point3 &a, const Point3 &b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }

// Positif si d est du cote de la normale de (a, b, c).
double Side (const Point3 &a, const Point3 &b, const Point3 &c, const Point3 &d)
{
	const Point3 u = Minus (b, a), v = Minus (c, a), w = Minus (d, a);
	return (u[1] * v[2] - u[2] * v[1]) * w[0] + (u[2] * v[0] - u[0] * v[2]) * w[1] + (u[0] * v[1] - u[1] * v[0]) * w[2];
}

// Sections directes, vues d'en haut, de memes nombres de sommets et etoilees autour de (x, y).
Solid Stack (const std::vector<Ring> &rings, double x, double y)
{
	Solid s;
	const unsigned n = static_cast<unsigned> (rings.front ().size ()), top = static_cast<unsigned> (rings.size () - 1) * n;
	for (const Ring &ring : rings)
		s.points.insert (s.points.end (), ring.begin (), ring.end ());
	for (unsigned j = 0; j < top; j += n)
		for (unsigned i = 0; i < n; ++i)
		{
			const unsigned a = j + i, b = j + (i + 1) % n, c = b + n, d = a + n;
			// Un quadrilatere gauche se plie en saillie.
			if (Side (s.points[a], s.points[b], s.points[c], s.points[d]) <= 1e-12)
				s.triangles.insert (s.triangles.end (), {{a, b, c}, {a, c, d}});
			else
				s.triangles.insert (s.triangles.end (), {{a, b, d}, {b, c, d}});
		}
	const unsigned below = static_cast<unsigned> (s.points.size ()), above = below + 1;
	s.points.push_back ({x, y, rings.front ()[0][2]});
	s.points.push_back ({x, y, rings.back ()[0][2]});
	for (unsigned i = 0; i < n; ++i)
	{
		const unsigned j = (i + 1) % n;
		s.triangles.push_back ({below, j, i});
		s.triangles.push_back ({above, top + i, top + j});
	}
	return s;
}

struct Cut
{
	double west, east;   // distances a l'axe de la piece

	double Clamp (double dx) const { return std::clamp (dx, -west, east); }
	// Rayon jusqu'au bord, dans la direction `angle`.
	double Reach (double angle) const
	{
		const double c = std::cos (angle);
		return c > 1e-9 ? east / c : c < -1e-9 ? west / -c : kInfinity;
	}
};

// Angles des sommets d'un fut a `sides` cotes, avec ceux des coins que `cut` laisse a un carre de demi-cote `square`.
std::vector<double> Angles (int sides, double square, const Cut &cut)
{
	std::vector<double> angles;
	for (int i = 0; i < sides; ++i)
		angles.push_back (2.0 * kPi * i / sides);
	for (const double x : {cut.east, -cut.west})
	{
		if (!(std::fabs (x) < square))
			continue;
		const double corner = std::atan2 (square, x);
		for (const double angle : {corner, 2.0 * kPi - corner})
		{
			const auto near = std::find_if (angles.begin (), angles.end (), [angle] (double a) { return std::fabs (a - angle) < kSameAngle; });
			if (near != angles.end ())
				*near = angle;
			else
				angles.push_back (angle);
		}
	}
	std::sort (angles.begin (), angles.end ());
	return angles;
}

template <typename Radius>
Ring RingOf (double x, double y, double z, const std::vector<double> &angles, const Cut &cut, Radius radius)
{
	Ring ring;
	for (const double a : angles)
	{
		const double r = std::min (radius (a), cut.Reach (a));
		ring.push_back ({x + r * std::cos (a), y + r * std::sin (a), z});
	}
	return ring;
}

} // namespace

std::vector<Solid> CompoundPier (const PierSettings &p)
{
	RequirePositive ({p.core, p.column, p.half, p.west, p.east, p.socleOffset, p.plinthOffset, p.spread, p.abacusHalf, p.chamfer}, "pile");
	RequireRising ({p.ground, p.socle, p.slope, p.plinth, p.base, p.bell, p.abacus, p.abacus + p.chamfer, p.springing}, "pile");
	if (p.columns != 4 && std::abs (p.columns) > 1)
		Refuse ("pile : colonnes autres que 4, 1, 0 ou -1");
	const double axis = p.columns == 0 ? 0.0 : p.half - p.column, under = p.abacusHalf - p.chamfer, square = under - kBellInset, flare = under - kColumnInset - axis;
	if ((p.columns != 0 && !(axis > 0.0)) || !(p.half > p.core))
		Refuse ("pile : colonnes dans le noyau");
	if (!(std::min (p.west, p.east) > 2.0 * kCutInset))
		Refuse ("pile : coupe trop pres de l'axe");
	if (!(square > p.core) || (p.columns != 0 && !(flare > p.column)))
		Refuse ("pile : corbeille qui ne s'evase pas");
	std::vector<Solid> solids;
	const Cut cut {p.west, p.east}, coreCut {p.west - kCutInset, p.east - kCutInset};

	const auto octagon = [&] (double z, double apothem) {
		const double side = apothem * (std::sqrt (2.0) - 1.0);
		Ring ring;
		for (const Point2 &c : {Point2 {apothem, -side}, Point2 {apothem, side}, Point2 {side, apothem}, Point2 {-side, apothem}, Point2 {-apothem, side},
		                        Point2 {-apothem, -side}, Point2 {-side, -apothem}, Point2 {side, -apothem}})
			ring.push_back ({p.x + cut.Clamp (c[0]), p.y + c[1], z});
		return ring;
	};
	solids.push_back (Stack ({octagon (p.ground, p.half + p.socleOffset), octagon (p.socle, p.half + p.socleOffset), octagon (p.slope, p.half + p.plinthOffset),
	                          octagon (p.plinth, p.half + p.plinthOffset)},
	                         p.x, p.y));

	const std::vector<double> around = Angles (kPierSides, square, coreCut);
	const auto circle = [] (double r) { return [r] (double) { return r; }; };
	solids.push_back (Stack ({RingOf (p.x, p.y, p.plinth - kGrip, around, coreCut, circle (p.core + p.spread)), RingOf (p.x, p.y, p.base, around, coreCut, circle (p.core)),
	                          RingOf (p.x, p.y, p.bell, around, coreCut, circle (p.core)),
	                          RingOf (p.x, p.y, p.abacus + kGrip, around, coreCut, [square] (double a) { return square / std::max (std::fabs (std::cos (a)), std::fabs (std::sin (a))); })},
	                         p.x, p.y));
	for (const Point2 &c : {Point2 {axis, 0.0}, Point2 {0.0, axis}, Point2 {-axis, 0.0}, Point2 {0.0, -axis}})
	{
		if (p.columns != 4 && (c[0] != 0.0 || c[1] * p.columns <= 0.0))
			continue;
		const Cut own {p.west - 2.0 * kCutInset + c[0], p.east - 2.0 * kCutInset - c[0]};
		if (!(own.west > 0.0) || !(own.east > 0.0))
			continue;
		const std::vector<double> angles = Angles (kColumnSides, 0.0, own);
		const double x = p.x + c[0], y = p.y + c[1];
		solids.push_back (Stack ({RingOf (x, y, p.plinth - kGrip, angles, own, circle (p.column + p.spread)), RingOf (x, y, p.base, angles, own, circle (p.column)),
		                          RingOf (x, y, p.bell, angles, own, circle (p.column)), RingOf (x, y, p.abacus + kGrip, angles, own, circle (flare))},
		                         x, y));
	}

	const auto plate = [&] (double z, double half) {
		return Ring {{p.x + cut.Clamp (half), p.y - half, z}, {p.x + cut.Clamp (half), p.y + half, z}, {p.x + cut.Clamp (-half), p.y + half, z},
		             {p.x + cut.Clamp (-half), p.y - half, z}};
	};
	solids.push_back (Stack ({plate (p.abacus, under), plate (p.abacus + p.chamfer, p.abacusHalf), plate (p.springing, p.abacusHalf)}, p.x, p.y));
	return solids;
}

Solid Shaft (double x, double y, const std::vector<Point2> &rings)
{
	if (rings.size () < 2)
		Refuse ("colonnette de moins de deux cercles");
	std::vector<Ring> stack;
	std::vector<double> radii, levels;
	for (const Point2 &r : rings)
	{
		radii.push_back (r[0]);
		levels.push_back (r[1]);
		Ring &ring = stack.emplace_back ();
		for (int i = 0; i < kShaftSides; ++i)
		{
			const double a = 2.0 * kPi * (i + 0.5) / kShaftSides;
			ring.push_back ({x + r[0] * std::cos (a), y + r[0] * std::sin (a), r[1]});
		}
	}
	RequirePositive (radii, "colonnette");
	RequireRising (levels, "colonnette");
	return Stack (stack, x, y);
}

Solid Table (double back, double half, const std::vector<Point2> &levels)
{
	if (levels.size () < 2)
		Refuse ("table de moins de deux niveaux");
	std::vector<Ring> stack;
	std::vector<double> depths = {half}, heights;
	double shallow = kInfinity;
	for (const Point2 &l : levels)
	{
		depths.push_back (l[0] - back);
		heights.push_back (l[1]);
		shallow = std::min (shallow, l[0]);
		stack.push_back ({{back, -half, l[1]}, {l[0], -half, l[1]}, {l[0], half, l[1]}, {back, half, l[1]}});
	}
	RequirePositive (depths, "table");
	RequireRising (heights, "table");
	return Stack (stack, (back + shallow) / 2.0, 0.0);
}

} // namespace gothic
} // namespace cgarchi
