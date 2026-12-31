#include <cgarchi/gothic_arc.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace cgarchi
{
namespace gothic
{

namespace
{

constexpr double kPi = 3.14159265358979323846;
constexpr double kRoundSlack = 1e-9;   // relatif : un plein cintre calcule a une fleche egale a sa demi-portee, a l'arrondi pres

void RequireArc (double half, double radius)
{
	if (!std::isfinite (half) || !std::isfinite (radius) || !(half > 0.0))
		throw std::invalid_argument ("arc sans ouverture");
	if (!(radius >= half * (1.0 - kRoundSlack)))
		throw std::invalid_argument ("arc plus surbaisse que le plein cintre");
}

} // namespace

double PointedArc::Radius () const
{
	if (!std::isfinite (span) || !std::isfinite (rise) || !(span > 0.0) || !(rise > 0.0))
		throw std::invalid_argument ("arc sans portee ou sans fleche");
	if (!(rise >= span / 2.0 * (1.0 - kRoundSlack)))
		throw std::invalid_argument ("arc plus surbaisse que le plein cintre");
	return (rise * rise + span * span / 4.0) / span;
}

double PointedArc::Sweep () const
{
	const double radius = Radius ();
	return std::atan2 (rise, radius - span / 2.0);
}

double ArcRise (double half, double radius)
{
	RequireArc (half, radius);
	return std::sqrt (std::max (0.0, half * (2.0 * radius - half)));
}

int ArcSegments (double sweep, int segments)
{
	return std::max (2, static_cast<int> (std::ceil (segments * sweep / (2.0 * kPi) - 1e-6)));
}

std::vector<Point2> HalfArc (const PointedArc &arc, int n)
{
	if (n < 1 || !std::isfinite (arc.raise) || arc.raise < 0.0)
		throw std::invalid_argument ("demi-arc mal defini");
	const double radius = arc.Radius (), total = arc.raise + radius * arc.Sweep ();
	std::vector<Point2> points;
	for (int i = 0; i < n; ++i)
	{
		const double length = total * i / n;
		if (length <= arc.raise)
		{
			points.push_back ({0.0, length});
			continue;
		}
		const double angle = (length - arc.raise) / radius;
		points.push_back ({radius * (1.0 - std::cos (angle)), arc.raise + radius * std::sin (angle)});
	}
	points.push_back ({arc.span / 2.0, arc.raise + arc.rise});
	return points;
}

std::vector<Point2> PointedBay (double axis, double sill, double half, double springing, double radius, int n)
{
	RequireArc (half, radius);
	if (!std::isfinite (axis) || !std::isfinite (sill) || !std::isfinite (springing) || n < 1)
		throw std::invalid_argument ("baie mal definie");
	if (!(sill < springing))
		throw std::invalid_argument ("baie sans hauteur : appui au-dessus de la naissance de l'arc");
	const PointedArc arc {2.0 * half, ArcRise (half, radius), 0.0};
	const std::vector<Point2> rise = HalfArc (arc, n);
	std::vector<Point2> bay = {{axis - half, sill}, {axis + half, sill}};
	for (const Point2 &p : rise)
		bay.push_back ({axis + (half - p[0]), springing + p[1]});
	for (std::size_t i = rise.size () - 1; i-- > 0;)
		bay.push_back ({axis - (half - rise[i][0]), springing + rise[i][1]});
	return bay;
}

} // namespace gothic
} // namespace cgarchi
