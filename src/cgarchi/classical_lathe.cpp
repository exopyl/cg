#include <cgarchi/classical_lathe.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>

#include <cgarchi/classical_flutes.h>
#include "mesh.h"

namespace cgarchi
{
namespace classical
{

namespace
{

constexpr double kPi = 3.14159265358979323846;

int RoundToEight (int n)
{
	return std::max (8, (n + 7) / 8 * 8);
}

bool SameY (double a, double b)
{
	return std::fabs (a - b) <= 1e-12 * std::max (1.0, std::max (std::fabs (a), std::fabs (b)));
}

} // namespace

std::vector<double> MergeAngles (std::vector<double> primary, const std::vector<double> &secondary)
{
	const double tol = kFluteAngleTolerance;
	auto normalise = [] (std::vector<double> &v) {
		for (double &a : v)
		{
			a = std::fmod (a, 2.0 * kPi);
			if (a < 0.0)
				a += 2.0 * kPi;
		}
		std::sort (v.begin (), v.end ());
		v.erase (std::unique (v.begin (), v.end (), [] (double a, double b) { return b - a < kFluteAngleTolerance; }),
		         v.end ());
		while (v.size () > 1 && v.back () > 2.0 * kPi - kFluteAngleTolerance)
			v.pop_back ();
	};
	normalise (primary);
	std::vector<double> extra = secondary;
	normalise (extra);
	auto near = [&] (double a) {
		const auto it = std::lower_bound (primary.begin (), primary.end (), a - tol);
		if (it != primary.end () && *it <= a + tol)
			return true;
		// Voisinage de 0 et 2 pi.
		return (!primary.empty () && (a < tol || a > 2.0 * kPi - tol) && primary.front () < tol);
	};
	std::vector<double> out = primary;
	for (double a : extra)
		if (!near (a))
			out.push_back (a);
	std::sort (out.begin (), out.end ());
	return out;
}

std::vector<double> LatheAngles (const ColumnProfile &profile, const LatheOptions &options)
{
	std::vector<double> angles;
	if (profile.flutes)
	{
		// Grille des cannelures : centres, sommets interieurs et aretes de
		// chaque cannelure (aretes des anneaux de tete comprises), plus les
		// angles k pi/4 des anneaux carres.
		const FluteGrid &g = *profile.flutes;
		for (int j = 0; j < g.count; ++j)
			for (double offset : g.offsets)
				for (double side : { -1.0, 1.0 })
				{
					double t = 2.0 * kPi * j / g.count + side * offset;
					if (t < 0.0)
						t += 2.0 * kPi;
					angles.push_back (t);
				}
		for (int k = 0; k < 8; ++k)
			angles.push_back (kPi * k / 4.0);
	}
	else
	{
		const int n = RoundToEight (options.radialSegments);
		angles.reserve (n);
		for (int i = 0; i < n; ++i)
			angles.push_back (2.0 * kPi * i / n);
	}

	std::vector<double> crossings;
	// Coins d'un anneau cannele ecrete : sans eux, le tour couperait l'angle
	// entre l'arc du cercle et le flanc de la cannelure. Une racine t de
	// [0, pi/4] vaut pour les 8 images k pi/2 +- t.
	for (const ProfileVertex &v : profile.vertices)
		for (double t : RingCorners (v.ring))
			for (int k = 0; k < 4; ++k)
			{
				crossings.push_back (k * 0.5 * kPi + t);
				crossings.push_back (k * 0.5 * kPi + 0.5 * kPi - t);
			}
	if (options.splitAtPlanCrossings)
	{
		for (std::size_t i = 1; i < profile.vertices.size (); ++i)
		{
			const ProfileVertex &lo = profile.vertices[i - 1];
			const ProfileVertex &hi = profile.vertices[i];
			if (!SameY (lo.y, hi.y))
				continue;
			// Une racine t de [0, pi/4] vaut pour les 8 images k pi/2 +- t.
			for (double t : RingCrossings (lo.ring, hi.ring))
				for (int k = 0; k < 4; ++k)
				{
					crossings.push_back (k * 0.5 * kPi + t);
					crossings.push_back (k * 0.5 * kPi + 0.5 * kPi - t);
				}
		}
	}
	return MergeAngles (std::move (angles), crossings);
}

namespace
{

using Point = std::array<double, 3>;
using Triangle = std::array<unsigned, 3>;

constexpr double kAngleTie = 1e-9;   // radian
constexpr double kCountSlack = 1e-9; // sur un nombre de segments
constexpr double kLengthTie = 1e-9;  // relatif, sur les conditions d'arret du dessus

void CheckRefinement (const ColumnProfile &profile, const LatheRefinement &r, const char *caller)
{
	if (r.first < 1)
		throw std::invalid_argument (std::string (caller) + " : premier anneau raffine " + std::to_string (r.first) +
		                             " : le premier anneau du profil ne se raffine pas");
	if (r.first > r.last)
		throw std::invalid_argument (std::string (caller) + " : premier anneau raffine " + std::to_string (r.first) +
		                             " apres le dernier " + std::to_string (r.last));
	if (r.last >= profile.vertices.size ())
		throw std::invalid_argument (std::string (caller) + " : dernier anneau raffine " + std::to_string (r.last) +
		                             " hors du profil (" + std::to_string (profile.vertices.size ()) + " sommets)");
	if (!(std::isfinite (r.maxChord) && r.maxChord > 0.0))
		throw std::invalid_argument (std::string (caller) + " : corde maximale non finie ou <= 0");
	if (!(std::isfinite (r.topStep) && r.topStep > 0.0))
		throw std::invalid_argument (std::string (caller) + " : pas du dessus non fini ou <= 0");
}

double AngleAt (const Point &a, const Point &b, const Point &c)
{
	const Point u {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
	const Point v {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
	const Point w {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
	const double cross = std::sqrt (w[0] * w[0] + w[1] * w[1] + w[2] * w[2]);
	const double dot = u[0] * v[0] + u[1] * v[1] + u[2] * v[2];
	return std::atan2 (cross, dot);
}

// Plus petit angle du triangle ; +infini s'il repete un sommet (triangle
// retire, qui ne contraint pas le choix).
double SmallestAngle (const std::vector<Point> &positions, const Triangle &t)
{
	if (t[0] == t[1] || t[1] == t[2] || t[2] == t[0])
		return std::numeric_limits<double>::infinity ();
	const Point &a = positions[t[0]], &b = positions[t[1]], &c = positions[t[2]];
	return std::min ({AngleAt (a, b, c), AngleAt (b, c, a), AngleAt (c, a, b)});
}

// Double de l'aire signee en projection sur le plan xy.
double SignedArea2 (const Point &a, const Point &b, const Point &c)
{
	return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
}

// Bande entre la chaine `lower` (anneau du dessous, ou exterieur au dessus) et
// la chaine `upper`, de meme sens, extremites appariees : triangles
// (lower_i, lower_i+1, upper_j) et (lower_i, upper_j+1, upper_j), qui
// maximisent le plus petit angle ; triangles a sommet repete omis. Bande plane
// (tous ses sommets a la meme hauteur) d'aire non nulle : un triangle a sommets
// distincts dont l'aire signee en projection n'a pas le signe de celle du
// polygone lower puis upper a rebours (nulle comprise) n'est pas admis. Leve
// std::logic_error si aucune triangulation n'est admise.
void TriangulateStrip (const std::vector<unsigned> &lower, const std::vector<unsigned> &upper,
                       const std::vector<Point> &positions, std::vector<Triangle> &out)
{
	const std::size_t m = lower.size () - 1, n = upper.size () - 1;
	const std::size_t width = n + 1;

	double orientation = 0.0;
	{
		bool plane = true;
		const double z = positions[lower[0]][2];
		for (unsigned v : lower)
			plane = plane && positions[v][2] == z;
		for (unsigned v : upper)
			plane = plane && positions[v][2] == z;
		if (plane)
		{
			std::vector<unsigned> polygon (lower);
			polygon.insert (polygon.end (), upper.rbegin (), upper.rend ());
			double area = 0.0;
			for (std::size_t k = 0; k < polygon.size (); ++k)
			{
				const Point &p = positions[polygon[k]], &q = positions[polygon[(k + 1) % polygon.size ()]];
				area += p[0] * q[1] - p[1] * q[0];
			}
			orientation = area > 0.0 ? 1.0 : area < 0.0 ? -1.0 : 0.0;
		}
	}
	auto admitted = [&] (const Triangle &t) {
		if (orientation == 0.0 || t[0] == t[1] || t[1] == t[2] || t[2] == t[0])
			return true;
		return orientation * SignedArea2 (positions[t[0]], positions[t[1]], positions[t[2]]) > 0.0;
	};

	std::vector<double> value ((m + 1) * width, -1.0);
	std::vector<char> fromLower ((m + 1) * width, 0);
	value[0] = std::numeric_limits<double>::infinity ();
	for (std::size_t s = 0; s < m + n; ++s)
		for (std::size_t i = (s > n ? s - n : 0); i <= std::min (m, s); ++i)
		{
			const std::size_t j = s - i;
			const double here = value[i * width + j];
			if (here < 0.0)
				continue;
			auto relax = [&] (std::size_t ni, std::size_t nj, const Triangle &t, char lowerStep) {
				if (!admitted (t))
					return;
				const double v = std::min (here, SmallestAngle (positions, t));
				double &slot = value[ni * width + nj];
				if (slot < 0.0 || v > slot + kAngleTie)
				{
					slot = v;
					fromLower[ni * width + nj] = lowerStep;
				}
			};
			if (i < m)
				relax (i + 1, j, {lower[i], lower[i + 1], upper[j]}, 1);
			if (j < n)
				relax (i, j + 1, {lower[i], upper[j + 1], upper[j]}, 0);
		}
	if (value[m * width + n] < 0.0)
		throw std::logic_error ("LatheColumnProfile : bande plane sans triangulation admise");
	std::vector<Triangle> strip;
	strip.reserve (m + n);
	for (std::size_t i = m, j = n; i + j > 0;)
	{
		if (fromLower[i * width + j])
		{
			strip.push_back ({lower[i - 1], lower[i], upper[j]});
			--i;
		}
		else
		{
			strip.push_back ({lower[i], upper[j], upper[j - 1]});
			--j;
		}
	}
	for (auto it = strip.rbegin (); it != strip.rend (); ++it)
		if ((*it)[0] != (*it)[1] && (*it)[1] != (*it)[2] && (*it)[2] != (*it)[0])
			out.push_back (*it);
}

// Rotation de k quarts de tour ; un zero sort +0,0 (la negation rendrait -0,0).
std::array<double, 2> RotateQuarter (double x, double y, int k)
{
	std::array<double, 2> p;
	switch (k & 3)
	{
	case 1: p = {-y, x}; break;
	case 2: p = {-x, -y}; break;
	case 3: p = {y, -x}; break;
	default: p = {x, y}; break;
	}
	p[0] += 0.0;
	p[1] += 0.0;
	return p;
}

// Anneau decale du dessus raffine : rayon des arcs, coin u (corne en (u, -u)
// pour la face theta = 0), demi-ouverture des arcs, segments par face.
struct TopRing
{
	double radius, u, phiMax;
	std::size_t segments;
};

// Fermeture du dessus raffine (voir classical_lathe.h) : `outer` est le dernier
// anneau du tour, sur la grille fine `fine`. Rend les quatre chaines du dernier
// anneau construit, de corne a corne, a fermer en eventail depuis l'axe.
std::array<std::vector<unsigned>, 4> CloseRefinedTop (const Ring &ring, double y, double step, double scale,
                                                      const std::vector<double> &fine, const std::vector<unsigned> &outer,
                                                      std::vector<Point> &positions, std::vector<Triangle> &triangles)
{
	const char *const caller = "LatheColumnProfile : dessus raffine";
	const double a = ring.radius / std::sqrt (2.0);
	if (ring.shape != RingShape::ConcaveSquare || !(ring.face < a))
		throw std::invalid_argument (std::string (caller) + " : carre concave creuse requis");
	const double face = ring.face;
	const double xc = (face * face - 2.0 * a * a) / (2.0 * (face - a));
	const double rho = xc - face;
	const std::size_t nf = fine.size ();

	// Cornes : theta = pi/4 + k pi/2 ; la face k va de la corne k - 1 a la corne k.
	std::array<std::size_t, 4> horn {};
	for (int k = 0; k < 4; ++k)
	{
		const double target = 0.25 * kPi + 0.5 * kPi * k;
		std::optional<std::size_t> found;
		for (std::size_t f = 0; f < nf && !found; ++f)
			if (std::fabs (std::fmod (fine[f], 2.0 * kPi) - target) <= 1e-9)
				found = f;
		if (!found)
			throw std::invalid_argument (std::string (caller) + " : corne absente de la grille fine");
		horn[static_cast<std::size_t> (k)] = *found;
	}
	std::array<std::vector<unsigned>, 4> chains;
	for (int k = 0; k < 4; ++k)
	{
		const std::size_t f0 = horn[static_cast<std::size_t> ((k + 3) % 4)], f1 = horn[static_cast<std::size_t> (k)];
		std::vector<unsigned> &c = chains[static_cast<std::size_t> (k)];
		for (std::size_t f = f0;; f = (f + 1) % nf)
		{
			c.push_back (outer[f]);
			if (f == f1)
				break;
		}
	}

	// Anneaux, bornes avant toute construction.
	std::vector<TopRing> rings;
	std::size_t vertices = 0;
	for (std::size_t j = 1;; ++j)
	{
		const double radius = rho + step * static_cast<double> (j);
		const double disc = 2.0 * radius * radius - xc * xc;
		if (!(disc > kLengthTie * xc * xc) || !(xc - radius > kLengthTie * xc))
			break;
		const double u = 0.5 * (xc - std::sqrt (disc));
		const double phiMax = std::atan2 (u, xc - u);
		const double segments = std::ceil (2.0 * phiMax * radius / step - kCountSlack);
		if (segments < 2.0)
			break;
		if (!(segments <= static_cast<double> (kMaxRefinedAngles)))
			throw std::invalid_argument (std::string (caller) + " : plus de " + std::to_string (kMaxRefinedAngles) +
			                             " segments par face : pas du dessus trop petit");
		rings.push_back ({radius, u, phiMax, static_cast<std::size_t> (segments)});
		vertices += 4 * rings.back ().segments;
		if (vertices > kMaxRefinedTopVertices)
			throw std::invalid_argument (std::string (caller) + " : plus de " + std::to_string (kMaxRefinedTopVertices) +
			                             " sommets : pas du dessus trop petit");
	}

	for (const TopRing &r : rings)
	{
		std::array<unsigned, 4> corners {};
		for (int k = 0; k < 4; ++k)
		{
			const std::array<double, 2> p = RotateQuarter (r.u, -r.u, k);
			corners[static_cast<std::size_t> (k)] = static_cast<unsigned> (positions.size ());
			positions.push_back ({p[0] * scale, p[1] * scale, y * scale});
		}
		std::array<std::vector<unsigned>, 4> inner;
		for (int k = 0; k < 4; ++k)
		{
			std::vector<unsigned> &c = inner[static_cast<std::size_t> (k)];
			c.push_back (corners[static_cast<std::size_t> (k)]);
			for (std::size_t s = 1; s < r.segments; ++s)
			{
				const double phi = -r.phiMax + 2.0 * r.phiMax * static_cast<double> (s) / static_cast<double> (r.segments);
				const std::array<double, 2> p = RotateQuarter (xc - r.radius * std::cos (phi), r.radius * std::sin (phi), k);
				c.push_back (static_cast<unsigned> (positions.size ()));
				positions.push_back ({p[0] * scale, p[1] * scale, y * scale});
			}
			c.push_back (corners[static_cast<std::size_t> ((k + 1) % 4)]);
		}
		for (std::size_t k = 0; k < 4; ++k)
			TriangulateStrip (chains[k], inner[k], positions, triangles);
		chains = std::move (inner);
	}
	return chains;
}

// RefinedLatheAngles, messages prefixes par `caller`.
RefinedAngles RefineAngles (const ColumnProfile &profile, const std::vector<double> &coarse, const LatheRefinement &refinement,
                            const char *caller)
{
	CheckRefinement (profile, refinement, caller);
	if (coarse.empty ())
		throw std::invalid_argument (std::string (caller) + " : grille vide");
	const std::size_t na = coarse.size ();
	RefinedAngles grid;
	grid.coarseToFine.assign (na, 0);
	for (std::size_t k = 0; k < na; ++k)
	{
		const double t0 = coarse[k];
		const double t1 = k + 1 < na ? coarse[k + 1] : coarse[0] + 2.0 * kPi;
		double n = 1.0;
		for (std::size_t i = refinement.first; i <= refinement.last; ++i)
		{
			const Ring &ring = profile.vertices[i].ring;
			const double r0 = ring.RadiusAt (t0), r1 = ring.RadiusAt (t1);
			const double chord = std::hypot (r1 * std::cos (t1) - r0 * std::cos (t0), r1 * std::sin (t1) - r0 * std::sin (t0));
			n = std::max (n, std::ceil (chord / refinement.maxChord - kCountSlack));
		}
		if (!(n <= static_cast<double> (kMaxRefinedAngles)) ||
		    grid.angles.size () + static_cast<std::size_t> (n) > kMaxRefinedAngles)
			throw std::invalid_argument (std::string (caller) + " : grille fine de plus de " + std::to_string (kMaxRefinedAngles) +
			                             " angles : corde maximale trop petite");
		const std::size_t count = static_cast<std::size_t> (n);
		grid.coarseToFine[k] = grid.angles.size ();
		grid.angles.push_back (t0);
		for (std::size_t j = 1; j < count; ++j)
			grid.angles.push_back (t0 + (t1 - t0) * static_cast<double> (j) / static_cast<double> (count));
	}
	return grid;
}

} // namespace

RefinedAngles RefinedLatheAngles (const ColumnProfile &profile, const std::vector<double> &coarse, const LatheRefinement &refinement)
{
	return RefineAngles (profile, coarse, refinement, "RefinedLatheAngles");
}

std::unique_ptr<Mesh> LatheColumnProfile (const ColumnProfile &profile, const LatheOptions &options)
{
	const std::vector<ProfileVertex> &pv = profile.vertices;
	if (pv.size () < 2)
		throw std::invalid_argument ("LatheColumnProfile : profil de moins de deux sommets");

	const std::vector<double> angles = LatheAngles (profile, options);
	const std::size_t na = angles.size ();
	const double scale = options.scale;

	// Grille fine et correspondance des grilles.
	const LatheRefinement *refinement = options.refinement ? &*options.refinement : nullptr;
	RefinedAngles refined;
	if (refinement)
		refined = RefineAngles (profile, angles, *refinement, "LatheColumnProfile");
	const std::vector<double> &fine = refined.angles;
	const std::vector<std::size_t> &coarseToFine = refined.coarseToFine;
	const std::size_t nf = fine.size ();
	std::vector<std::optional<std::size_t>> fineToCoarse (nf);
	for (std::size_t k = 0; k < coarseToFine.size (); ++k)
		fineToCoarse[coarseToFine[k]] = k;
	auto isFine = [&] (std::size_t i) { return refinement && i >= refinement->first && i <= refinement->last; };
	const bool refinedTop = refinement && refinement->last + 1 == pv.size ();

	std::vector<Point> positions;
	std::vector<Triangle> triangles;
	positions.reserve (pv.size () * std::max (na, nf) + 2);
	triangles.reserve (2 * pv.size () * std::max (na, nf));

	std::vector<double> cosines (na), sines (na), fineCosines (nf), fineSines (nf);
	for (std::size_t k = 0; k < na; ++k)
	{
		cosines[k] = std::cos (angles[k]);
		sines[k] = std::sin (angles[k]);
	}
	for (std::size_t k = 0; k < nf; ++k)
	{
		fineCosines[k] = std::cos (fine[k]);
		fineSines[k] = std::sin (fine[k]);
	}

	std::vector<unsigned> previous, current;
	std::vector<double> previousRadius, currentRadius;
	bool previousFine = false;
	for (std::size_t i = 0; i < pv.size (); ++i)
	{
		const bool ringFine = isFine (i);
		const std::size_t count = ringFine ? nf : na;
		const std::vector<double> &grid = ringFine ? fine : angles;
		const std::vector<double> &cs = ringFine ? fineCosines : cosines;
		const std::vector<double> &sn = ringFine ? fineSines : sines;
		current.assign (count, 0);
		currentRadius.assign (count, 0.0);
		const bool flat = i > 0 && SameY (pv[i - 1].y, pv[i].y);
		for (std::size_t k = 0; k < count; ++k)
		{
			const double r = pv[i].ring.RadiusAt (grid[k]);
			currentRadius[k] = r;
			// Sommet de meme angle sur l'anneau precedent, s'il y en a un.
			std::optional<std::size_t> same;
			if (flat)
			{
				if (ringFine == previousFine)
					same = k;
				else if (ringFine)
					same = fineToCoarse[k];
				else
					same = coarseToFine[k];
			}
			if (same && std::fabs (r - previousRadius[*same]) <= 1e-9 * std::max (1.0, r))
			{
				current[k] = previous[*same];
				continue;
			}
			current[k] = static_cast<unsigned> (positions.size ());
			positions.push_back ({r * cs[k] * scale, r * sn[k] * scale, pv[i].y * scale});
		}

		if (i > 0 && !ringFine && !previousFine)
		{
			for (std::size_t k = 0; k < na; ++k)
			{
				const std::size_t k1 = (k + 1) % na;
				const unsigned a = previous[k], b = previous[k1], c = current[k1], d = current[k];
				const bool ad = a == d, bc = b == c;
				if (ad && bc)
					continue;
				if (ad)
					triangles.push_back ({a, b, c});
				else if (bc)
					triangles.push_back ({a, b, d});
				else
				{
					triangles.push_back ({a, b, c});
					triangles.push_back ({a, c, d});
				}
			}
		}
		else if (i > 0)
		{
			// Secteurs de la grille la plus grossiere des deux anneaux.
			const bool bothFine = ringFine && previousFine;
			const std::size_t sectors = bothFine ? nf : na;
			std::vector<unsigned> lower, upper;
			auto chain = [&] (const std::vector<unsigned> &ring, bool ringIsFine, std::size_t s, std::vector<unsigned> &out) {
				out.clear ();
				if (bothFine || !ringIsFine)
				{
					out.push_back (ring[s]);
					out.push_back (ring[(s + 1) % ring.size ()]);
					return;
				}
				const std::size_t f0 = coarseToFine[s];
				const std::size_t f1 = s + 1 < na ? coarseToFine[s + 1] : nf + coarseToFine[0];
				for (std::size_t f = f0; f <= f1; ++f)
					out.push_back (ring[f % nf]);
			};
			for (std::size_t s = 0; s < sectors; ++s)
			{
				chain (previous, previousFine, s, lower);
				chain (current, ringFine, s, upper);
				TriangulateStrip (lower, upper, positions, triangles);
			}
		}
		std::swap (previous, current);
		std::swap (previousRadius, currentRadius);
		previousFine = ringFine;
	}

	std::array<std::vector<unsigned>, 4> topChains;
	if (refinedTop)
		topChains = CloseRefinedTop (pv.back ().ring, pv.back ().y, refinement->topStep, scale, fine, previous, positions, triangles);

	// Fermetures en eventail. Le premier anneau occupe les indices 0 .. na-1
	// (il ne partage aucun sommet) ; le dernier est `previous` apres la boucle.
	std::vector<unsigned> first (na);
	for (std::size_t k = 0; k < na; ++k)
		first[k] = static_cast<unsigned> (k);
	const std::vector<unsigned> &last = previous;

	const unsigned bottom = static_cast<unsigned> (positions.size ());
	positions.push_back ({0.0, 0.0, pv.front ().y * scale});
	const unsigned top = static_cast<unsigned> (positions.size ());
	positions.push_back ({0.0, 0.0, pv.back ().y * scale});
	if (!refinedTop)
	{
		// Le dernier anneau est alors sur la grille grossiere.
		for (std::size_t k = 0; k < na; ++k)
		{
			const std::size_t k1 = (k + 1) % na;
			triangles.push_back ({bottom, first[k1], first[k]});
			triangles.push_back ({top, last[k], last[k1]});
		}
	}
	else
	{
		for (std::size_t k = 0; k < na; ++k)
			triangles.push_back ({bottom, first[(k + 1) % na], first[k]});
		for (const std::vector<unsigned> &c : topChains)
			for (std::size_t s = 0; s + 1 < c.size (); ++s)
				triangles.push_back ({top, c[s], c[s + 1]});
	}

	auto mesh = std::make_unique<Mesh> (static_cast<unsigned> (positions.size ()),
	                                    static_cast<unsigned> (triangles.size ()));
	for (std::size_t v = 0; v < positions.size (); ++v)
		mesh->SetVertex (static_cast<unsigned> (v), static_cast<float> (positions[v][0]),
		                 static_cast<float> (positions[v][1]), static_cast<float> (positions[v][2]));
	for (std::size_t f = 0; f < triangles.size (); ++f)
		mesh->FaceAt (static_cast<unsigned> (f))->SetTriangle (triangles[f][0], triangles[f][1], triangles[f][2]);
	return mesh;
}

} // namespace classical
} // namespace cgarchi
