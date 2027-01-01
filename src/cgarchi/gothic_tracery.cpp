#include <cgarchi/gothic_tracery.h>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <utility>

namespace cgarchi
{
namespace gothic
{

namespace
{

constexpr double kPi = 3.14159265358979323846;
constexpr double kOrderGrip = 0.1;   // m, prise du second ordre dans les bords d'une grande lancette
constexpr double kMinRim = 0.02;     // m, plein du second ordre cache dans le premier
constexpr double kHiddenSag = 0.025;  // m, fleche des cordes du bord cache d'un second ordre, moindre que son plein
constexpr double kWideLancet = 1.75; // m, portee des lancettes a arcs plus fins
constexpr double kBarBite = 0.4;     // part de l'epaisseur du verre ou entre une barre
constexpr int    kMostBars = 1000;

[[noreturn]] void Refuse (const std::string &motif)
{
	throw std::invalid_argument (motif);
}

void RequirePositive (std::initializer_list<double> values)
{
	for (const double v : values)
		if (!std::isfinite (v) || !(v > 0.0))
			Refuse ("cote de fenetre nulle, negative ou non finie");
}

void RequireWindow (const Window &w)
{
	RequirePositive ({w.width});
	if (!std::isfinite (w.axis) || !std::isfinite (w.sill) || !std::isfinite (w.springing) || !(w.sill < w.springing))
		Refuse ("baie sans hauteur : appui au-dessus de la naissance de l'arc");
}

// Segments d'un demi-arc equilateral.
int EquilateralSegments (double segments)
{
	return std::max (2, static_cast<int> (std::ceil (segments / 6.0 - 1e-6)));
}

// Demi-arc et quart d'oeil d'un trace dont les lancettes ont `span` de portee.
int LancetSegments (double span, int segments)
{
	return EquilateralSegments ((span >= kWideLancet ? 0.75 : 0.5) * segments);
}

// Contour d'une baie equilaterale agrandie de `by` tout autour, dessous compris.
std::vector<Point2> Grown (const Window &w, double by, int n)
{
	return PointedBay (w.axis, w.sill - by, w.width / 2.0 + by, w.springing, w.width + by, n);
}

// Cotes de la rose de Braisne, en rayons de la baie.
constexpr int    kPetals = 12;
constexpr double kRim = 0.03;           // plein contre le mur
constexpr double kHub = 0.374;          // dehors de l'anneau central
constexpr double kCusp = 0.245, kLobe = 0.3;   // jour central : pointes et fonds des lobes
constexpr double kHalfSpoke = 0.046;
constexpr double kScallopCentre = 1.023, kScallop = 0.265, kHalfBand = 0.027;   // arcs du bout des rayons : centre, rayon, demi-largeur

Point2 EyeCentre (double axis, double springing, double span)
{
	return {axis, springing + span * std::sqrt (5.0) / 4.0};
}

// Le plus grand rayon, au plus `radius`, d'un oeil de `sides` cotes dont tous les sommets sont dans le polygone convexe et direct `bay`.
double EyeRadiusWithin (const std::vector<Point2> &bay, const Point2 &centre, double radius, int sides)
{
	for (const Point2 &direction : CircleOutline ({0.0, 0.0}, 1.0, sides))
		for (std::size_t i = 0; i < bay.size (); ++i)
		{
			const Point2 &a = bay[i], &b = bay[(i + 1) % bay.size ()];
			// Vers le dehors du cote a b, a sa longueur pres.
			const double nu = b[1] - a[1], nz = a[0] - b[0], outwards = direction[0] * nu + direction[1] * nz;
			if (outwards > 0.0)
				radius = std::min (radius, ((a[0] - centre[0]) * nu + (a[1] - centre[1]) * nz) / outwards);
		}
	return radius;
}

// Deux lancettes de portee `span` / 2 et un oeil de rayon `eye`, dans le contour `outline`, dont le premier cote est dessous.
PiercedPlate TwoLights (std::vector<Point2> outline, double axis, double springing, double span, double half, double eye, int n)
{
	if (!(eye > romanesque::kMinGap) || !(span / 4.0 - half > romanesque::kMinGap))
		Refuse ("baie trop etroite pour son remplage");
	PiercedPlate plate;
	plate.outer = NotchedOutline (outline, {{axis - span / 4.0, springing}, {axis + span / 4.0, springing}}, span / 4.0 - half, span / 2.0 - half, n);
	plate.holes = {CircleOutline (EyeCentre (axis, springing, span), eye, 4 * n)};
	return plate;
}

} // namespace

std::vector<Point2> CircleOutline (const Point2 &centre, double radius, int sides)
{
	std::vector<Point2> circle;
	for (int i = 0; i < sides; ++i)
	{
		const double a = kPi / 2.0 + 2.0 * kPi * i / sides;
		circle.push_back ({centre[0] + radius * std::cos (a), centre[1] + radius * std::sin (a)});
	}
	return circle;
}

PiercedPlate RoseTracery (const Point2 &centre, double radius, double grip, double depth, int segments)
{
	RequirePositive ({radius, grip, depth});
	if (!std::isfinite (centre[0]) || !std::isfinite (centre[1]) || segments < 1)
		Refuse ("rose : centre ou segments hors de leur domaine");
	const double half = kPi / kPetals;   // du milieu d'un grand jour au rayon voisin
	// Point a `along` du centre sur la direction `turn`, comptee du zenith, et a `aside` d'elle.
	const auto at = [&] (double turn, double along, double aside) {
		const double c = std::cos (kPi / 2.0 + turn), s = std::sin (kPi / 2.0 + turn);
		return Point2 {centre[0] + radius * (along * c - aside * s), centre[1] + radius * (along * s + aside * c)};
	};
	const auto steps = [segments] (double angle) { return std::max (2, static_cast<int> (std::ceil (angle / (2.0 * kPi) * segments - 1e-6))); };
	PiercedPlate plate;
	plate.outer = CircleOutline (centre, radius + grip, std::max (kPetals, segments));
	plate.depth1 = depth;

	const double wide = kScallop + kHalfBand, narrow = kScallop - kHalfBand;
	// Grand jour : dessous sur l'anneau, cotes des rayons, dos de deux arcs qui se coupent sur l'axe du jour.
	const double foot = half - std::asin (kHalfSpoke / kHub);
	const double side = kScallopCentre * std::sin (half), tip = kScallopCentre * std::cos (half) - std::sqrt (wide * wide - side * side);
	const double first = std::asin (kHalfSpoke / wide);                                   // angles vus du centre d'un arc, comptes vers le centre de la rose
	const double last = std::atan2 (side, kScallopCentre * std::cos (half) - tip) - half;
	const int    under = steps (2.0 * foot), back = steps (last - first);
	// Petit jour : du bord du mur au creux de l'arc.
	const double rim = 1.0 - kRim;
	const double open = std::acos ((kScallopCentre * kScallopCentre + rim * rim - narrow * narrow) / (2.0 * kScallopCentre * rim));
	const double reach = std::atan2 (rim * std::sin (open), kScallopCentre - rim * std::cos (open));
	const int    hollow = 2 * steps (reach), edge = steps (2.0 * open);
	std::vector<Point2> eye;
	for (int k = 0; k < kPetals; ++k)
	{
		const double axis = 2.0 * half * k, spoke = axis + half;
		std::vector<Point2> petal;
		for (int i = 0; i <= under; ++i)
			petal.push_back (at (axis - foot + 2.0 * foot * i / under, kHub, 0.0));
		for (int i = 0; i <= back; ++i)
		{
			const double a = first + (last - first) * i / back;
			petal.push_back (at (spoke, kScallopCentre - wide * std::cos (a), -wide * std::sin (a)));
		}
		for (int i = back - 1; i >= 0; --i)
		{
			const double a = first + (last - first) * i / back;
			petal.push_back (at (axis - half, kScallopCentre - wide * std::cos (a), wide * std::sin (a)));
		}
		plate.holes.push_back (std::move (petal));

		std::vector<Point2> lunette;
		for (int i = 0; i <= hollow; ++i)
		{
			const double a = -reach + 2.0 * reach * i / hollow;
			lunette.push_back (at (spoke, kScallopCentre - narrow * std::cos (a), narrow * std::sin (a)));
		}
		for (int i = edge - 1; i >= 1; --i)
			lunette.push_back (at (spoke - open + 2.0 * open * i / edge, rim, 0.0));
		plate.holes.push_back (std::move (lunette));

		// Un lobe, entre deux pointes emoussees.
		for (const Point2 &p : {Point2 {-0.77, kCusp}, Point2 {-0.5, 0.94 * kLobe}, Point2 {0.0, kLobe}, Point2 {0.5, 0.94 * kLobe}, Point2 {0.77, kCusp}})
			eye.push_back (at (axis + p[0] * half, p[1], 0.0));
	}
	plate.holes.push_back (std::move (eye));
	return plate;
}

std::vector<PiercedPlate> Tracery (const Window &window, const TracerySections &sections, int lights, int segments)
{
	RequireWindow (window);
	RequirePositive ({sections.main.width, sections.main.depth, sections.grip});
	if (lights != 2 && lights != 4)
		Refuse ("remplage de " + std::to_string (lights) + " lancettes (2 ou 4)");
	const double span = window.width, half = sections.main.width / 2.0;
	const int n = LancetSegments (span / 2.0, segments);
	const std::vector<Point2> outline = Grown (window, sections.grip, EquilateralSegments (segments));
	std::vector<PiercedPlate> plates = {TwoLights (outline, window.axis, window.springing, span, half, span / 4.0 - half, n)};
	plates[0].depth1 = sections.main.depth;
	if (lights == 2)
		return plates;

	RequirePositive ({sections.secondary.width, sections.secondary.depth});
	const double second = sections.secondary.width / 2.0;
	if (!(sections.secondary.depth < sections.main.depth) || !(second < half) || !(second >= half - kOrderGrip + kMinRim) || !(kOrderGrip < half))
		Refuse ("second ordre plus fort que le premier, ou trop mince pour y tenir");
	for (const double side : {-1.0, 1.0})
	{
		// Bord cache dans le premier ordre, de memes centres que le jour de la grande lancette.
		const double axis = window.axis + side * span / 4.0, radius = span / 2.0 - half + kOrderGrip;
		const PointedArc hidden {span / 2.0 - 2.0 * half + 2.0 * kOrderGrip, ArcRise (span / 4.0 - half + kOrderGrip, radius), 0.0};
		const int chords = std::max (n, static_cast<int> (std::ceil (hidden.Sweep () / (2.0 * std::acos (1.0 - kHiddenSag / radius)))));
		const std::vector<Point2> inner = PointedBay (axis, window.sill - sections.grip, hidden.span / 2.0, window.springing, radius, chords);
		// Le petit oeil est tangent au jour de la grande lancette, qui le laisse entier, cordes comprises.
		const int fine = LancetSegments (span / 4.0, segments);
		const std::vector<Point2> light = PointedBay (axis, window.sill, span / 4.0 - half, window.springing, span / 2.0 - half, n);
		const double eye = EyeRadiusWithin (light, EyeCentre (axis, window.springing, span / 2.0), span / 8.0 - half, 4 * fine);
		PiercedPlate plate = TwoLights (inner, axis, window.springing, span / 2.0, second, eye, fine);
		plate.depth0 = (sections.main.depth - sections.secondary.depth) / 2.0;
		plate.depth1 = plate.depth0 + sections.secondary.depth;
		plates.push_back (std::move (plate));
	}
	return plates;
}

std::vector<PiercedPlate> Glazing (const Window &window, const GlazingParts &parts, int segments)
{
	RequireWindow (window);
	RequirePositive ({parts.thickness, parts.grip, parts.barHeight, parts.barDepth, parts.barGrip, parts.barPitch});
	const double height = window.springing - window.sill, half = window.width / 2.0;
	const double apex = window.springing + ArcRise (half, window.width);
	if (!((apex - window.sill) / parts.barPitch < kMostBars) || !(parts.barHeight < parts.barPitch / 2.0))
		Refuse ("trop de barres");
	std::vector<PiercedPlate> plates (1);
	plates[0].outer = Grown (window, parts.grip, EquilateralSegments (segments));
	plates[0].depth1 = parts.thickness;

	const double pitch = height / std::ceil (height / parts.barPitch - 1e-6), bite = kBarBite * parts.thickness;
	for (int i = 1; window.sill + i * pitch <= apex - parts.barPitch / 2.0; ++i)
	{
		const double level = window.sill + i * pitch, low = level - parts.barHeight / 2.0, above = std::max (0.0, low - window.springing);
		// Demi-largeur de la baie au bas de la barre, ou elle est la plus grande.
		const double reach = std::sqrt (window.width * window.width - above * above) - half + parts.barGrip;
		PiercedPlate bar;
		bar.outer = {{window.axis - reach, low}, {window.axis + reach, low}, {window.axis + reach, low + parts.barHeight}, {window.axis - reach, low + parts.barHeight}};
		bar.depth0 = parts.barsInside ? parts.thickness - bite : bite - parts.barDepth;
		bar.depth1 = bar.depth0 + parts.barDepth;
		plates.push_back (std::move (bar));
	}
	return plates;
}

} // namespace gothic
} // namespace cgarchi
