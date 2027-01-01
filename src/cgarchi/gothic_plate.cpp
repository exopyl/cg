#include <cgarchi/gothic_plate.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <utility>

#include <cgarchi/classical_mesh.h>

#include "mesh.h"
#include "polygon2.h"

namespace cgarchi
{
namespace gothic
{

namespace
{

using Loop = std::vector<Point2>;
using Triangle = std::array<unsigned, 3>;
using romanesque::kMinGap;
using romanesque::WallFace;

constexpr double kAreaSlack = 1e-4;     // relatif : arrondi float des sommets triangules
constexpr double kSmoothTurn = 0.819;   // cosinus de 35 degres : au-dela, deux cotes font un angle vif

[[noreturn]] void Refuse (const std::string &motif)
{
	throw std::invalid_argument (motif);
}

double Cross (const Point2 &a, const Point2 &b, const Point2 &c)
{
	return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
}

double PointSegment (const Point2 &p, const Point2 &a, const Point2 &b)
{
	const double dx = b[0] - a[0], dy = b[1] - a[1], l2 = dx * dx + dy * dy;
	const double t = l2 > 0.0 ? std::clamp (((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / l2, 0.0, 1.0) : 0.0;
	return std::hypot (p[0] - a[0] - t * dx, p[1] - a[1] - t * dy);
}

double SegmentDistance (const Point2 &a, const Point2 &b, const Point2 &c, const Point2 &d)
{
	// Deux segments alignes et disjoints ont des produits nuls, de signe livre a l'arrondi : leurs boites les departagent.
	const auto meet = [&] (std::size_t k) { return std::max (a[k], b[k]) + kMinGap >= std::min (c[k], d[k]) && std::max (c[k], d[k]) + kMinGap >= std::min (a[k], b[k]); };
	if (meet (0) && meet (1) && (Cross (a, b, c) > 0.0) != (Cross (a, b, d) > 0.0) && (Cross (c, d, a) > 0.0) != (Cross (c, d, b) > 0.0))
		return 0.0;
	return std::min ({PointSegment (a, c, d), PointSegment (b, c, d), PointSegment (c, a, b), PointSegment (d, a, b)});
}

double LoopDistance (const Loop &p, const Loop &q)
{
	double best = std::hypot (p[0][0] - q[0][0], p[0][1] - q[0][1]);
	for (std::size_t i = 0; i < p.size (); ++i)
		for (std::size_t j = 0; j < q.size (); ++j)
			best = std::min (best, SegmentDistance (p[i], p[(i + 1) % p.size ()], q[j], q[(j + 1) % q.size ()]));
	return best;
}

bool Inside (const Point2 &p, const Loop &loop)
{
	bool in = false;
	for (std::size_t i = 0, j = loop.size () - 1; i < loop.size (); j = i++)
		if ((loop[i][1] > p[1]) != (loop[j][1] > p[1]) &&
		    p[0] < (loop[j][0] - loop[i][0]) * (p[1] - loop[i][1]) / (loop[j][1] - loop[i][1]) + loop[i][0])
			in = !in;
	return in;
}

double Area (const Loop &loop)
{
	double sum = 0.0;
	for (std::size_t i = 1; i + 1 < loop.size (); ++i)
		sum += Cross (loop[0], loop[i], loop[i + 1]);
	return sum / 2.0;
}

void RequireLoop (const Loop &loop, const std::string &what)
{
	const std::size_t n = loop.size ();
	if (n < 3)
		Refuse (what + " de moins de 3 sommets");
	for (const Point2 &p : loop)
		if (!std::isfinite (p[0]) || !std::isfinite (p[1]))
			Refuse (what + " non fini");
	for (std::size_t i = 0; i < n; ++i)
	{
		const Point2 &p = loop[i], &q = loop[(i + 1) % n];
		if (!(std::hypot (q[0] - p[0], q[1] - p[1]) >= kMinGap))
			Refuse (what + " : sommets " + std::to_string (i) + " et " + std::to_string ((i + 1) % n) + " confondus");
	}
	for (std::size_t i = 0; i < n; ++i)
		for (std::size_t j = i + 2; j < n; ++j)
			if (!(i == 0 && j == n - 1) && SegmentDistance (loop[i], loop[i + 1], loop[j], loop[(j + 1) % n]) < kMinGap)
				Refuse (what + " non simple ou trop resserre");
}

// Contour, puis trous, d'une face.
void RequireFace (const std::vector<Loop> &loops)
{
	RequireLoop (loops[0], "contour");
	for (std::size_t i = 1; i < loops.size (); ++i)
	{
		const std::string name = "baie " + std::to_string (i);
		RequireLoop (loops[i], name);
		if (!Inside (loops[i][0], loops[0]) || LoopDistance (loops[i], loops[0]) < kMinGap)
			Refuse (name + " hors du mur");
		for (std::size_t j = 1; j < i; ++j)
			if (Inside (loops[i][0], loops[j]) || Inside (loops[j][0], loops[i]) || LoopDistance (loops[i], loops[j]) < kMinGap)
				Refuse ("baies " + std::to_string (j) + " et " + std::to_string (i) + " qui se touchent");
	}
}

// Triangles directs de la face, sur les rangs des sommets mis bout a bout.
std::vector<Triangle> Triangulate (const std::vector<Loop> &loops)
{
	Polygon2 polygon;
	std::size_t count = 0;
	double area = 0.0;
	for (std::size_t c = 0; c < loops.size (); ++c)
	{
		std::vector<float> points;
		for (const Point2 &p : loops[c])
		{
			points.push_back (static_cast<float> (p[0]));
			points.push_back (static_cast<float> (p[1]));
		}
		polygon.add_contour (static_cast<unsigned> (c), static_cast<unsigned> (loops[c].size ()), points.data ());
		area += Area (loops[c]);
		count += loops[c].size ();
	}
	float *vertices = nullptr;
	unsigned *faces = nullptr, nv = 0, nf = 0;
	polygon.tesselate (&vertices, &nv, &faces, &nf);
	std::vector<Triangle> triangles;
	std::vector<Point2> points;
	if (nv == count)
	{
		delaunayFlips (vertices, faces, nf);
		for (unsigned f = 0; f < nf; ++f)
		{
			const unsigned *t = faces + 3 * static_cast<std::size_t> (f);
			triangles.push_back ({t[0], t[1], t[2]});
		}
		for (unsigned v = 0; v < nv; ++v)
			points.push_back ({static_cast<double> (vertices[3 * static_cast<std::size_t> (v)]), static_cast<double> (vertices[3 * static_cast<std::size_t> (v) + 1])});
	}
	std::free (vertices);
	std::free (faces);
	if (triangles.size () != count + 2 * (loops.size () - 1) - 2 || !CoversOnce (points, triangles, area))
		throw std::runtime_error ("triangulation d'une dalle en echec");
	return triangles;
}

Point3 Minus (const Point3 &a, const Point3 &b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
Point3 Vector (const Point3 &a, const Point3 &b)
{
	return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}
double Dot (const Point3 &a, const Point3 &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
Point3 Unit (const Point3 &a)
{
	const double l = std::sqrt (Dot (a, a));
	return {a[0] / l, a[1] / l, a[2] / l};
}

// Pour chaque cote d'un contour, l'ordonnee deroulee V a son depart et a son arrivee ; `curved` faux
// pour un cote isole entre deux angles vifs, que son plan suffit a developper.
struct Unrolled
{
	std::vector<Point2> ends;
	std::vector<bool>   curved;
};

Unrolled Unroll (const Loop &loop)
{
	const std::size_t n = loop.size ();
	Unrolled u {std::vector<Point2> (n), std::vector<bool> (n, false)};
	const auto side = [&] (std::size_t i) {
		const Point2 &p = loop[i % n], &q = loop[(i + 1) % n];
		const double l = std::hypot (q[0] - p[0], q[1] - p[1]);
		return std::array<double, 3> {(q[0] - p[0]) / l, (q[1] - p[1]) / l, l};
	};
	// Rupture au sommet i : angle vif, ou point haut.
	std::vector<bool> cut (n);
	std::size_t first = n;
	for (std::size_t i = 0; i < n; ++i)
	{
		const std::array<double, 3> a = side (i + n - 1), b = side (i);
		cut[i] = a[0] * b[0] + a[1] * b[1] < kSmoothTurn || (a[1] > 0.0) != (b[1] > 0.0);
		if (cut[i] && first == n)
			first = i;
	}
	if (first == n)
		return u;
	for (std::size_t from = first; from < first + n;)
	{
		std::size_t to = from + 1;
		while (!cut[to % n])
			++to;
		const bool upward = loop[to % n][1] >= loop[from % n][1];
		double v = upward ? -loop[from % n][1] : -loop[to % n][1];
		for (std::size_t k = 0; k < to - from; ++k)
		{
			const std::size_t i = upward ? from + k : to - 1 - k;
			const double next = v - side (i)[2];
			u.ends[i % n] = upward ? Point2 {v, next} : Point2 {next, v};
			u.curved[i % n] = to - from > 1;
			v = next;
		}
		from = to;
	}
	return u;
}

} // namespace

bool CoversOnce (const std::vector<Point2> &points, const std::vector<std::array<unsigned, 3>> &triangles, double area)
{
	double covered = 0.0;
	for (const Triangle &t : triangles)
	{
		const double part = Cross (points[t[0]], points[t[1]], points[t[2]]) / 2.0;
		if (!(part >= -kAreaSlack * area))
			return false;
		covered += part;
	}
	return std::fabs (covered - area) <= kAreaSlack * area;
}

std::unique_ptr<Mesh> PiercedPlateMesh (const PiercedPlate &plate, const PlatePlace &place, std::vector<WallFace> *roles, romanesque::UvMap *uv)
{
	if (!std::isfinite (plate.depth0) || !std::isfinite (plate.depth1) || !(std::fabs (plate.depth1 - plate.depth0) >= kMinGap))
		Refuse ("dalle sans epaisseur");
	std::array<std::vector<Loop>, 2> faces;
	faces[0] = plate.holes;
	faces[0].insert (faces[0].begin (), plate.outer);
	faces[1] = plate.innerHoles.empty () ? plate.holes : plate.innerHoles;
	faces[1].insert (faces[1].begin (), plate.inner.empty () ? plate.outer : plate.inner);
	const bool same = plate.inner.empty () && plate.innerHoles.empty () && plate.recesses.empty ();
	if (faces[0].size () != faces[1].size ())
		Refuse ("nombres de baies differents d'une face a l'autre");
	for (std::size_t c = 0; c < faces[0].size (); ++c)
		if (faces[0][c].size () != faces[1][c].size ())
			Refuse ("nombres de sommets differents d'une face a l'autre");
	const std::size_t through = faces[0].size ();   // contour et trous ; les renfoncements suivent, sur la face 1 seule
	const double depth = plate.depth1 - plate.depth0, floor = plate.depth1 - std::copysign (plate.recessDepth, depth);
	if (!plate.recesses.empty () && !(plate.recessDepth >= kMinGap && plate.recessDepth <= std::fabs (depth) - kMinGap))
		Refuse ("renfoncement nul, ou qui traverse la dalle");
	faces[1].insert (faces[1].end (), plate.recesses.begin (), plate.recesses.end ());
	for (const std::vector<Loop> &loops : faces)
		RequireFace (loops);
	for (std::size_t c = 0; c < through; ++c)
		if ((Area (faces[0][c]) > 0.0) != (Area (faces[1][c]) > 0.0))
			Refuse ("contours de sens opposes d'une face a l'autre");
	for (std::vector<Loop> &loops : faces)
	{
		for (std::size_t c = 0; c < loops.size (); ++c)
			if ((Area (loops[c]) > 0.0) != (c == 0))
				std::reverse (loops[c].begin (), loops[c].end ());
	}

	std::vector<Point3> points;
	for (std::size_t side = 0; side < 2; ++side)
		for (const Loop &loop : faces[side])
			for (const Point2 &p : loop)
				points.push_back (place (p[0], p[1], side == 0 ? plate.depth0 : plate.depth1));
	unsigned n = 0;   // sommets de la face 0
	for (const Loop &loop : faces[0])
		n += static_cast<unsigned> (loop.size ());
	const unsigned rims = 2 * n, floors = static_cast<unsigned> (points.size ());
	for (std::size_t c = through; c < faces[1].size (); ++c)
		for (const Point2 &p : faces[1][c])
			points.push_back (place (p[0], p[1], floor));

	// Triangles comme si (u, z, w) etait direct et w croissant de la face 0 a la face 1.
	const std::vector<Triangle> front = Triangulate (faces[0]), back = same ? front : Triangulate (faces[1]);
	std::vector<Triangle> triangles;
	std::vector<WallFace> role;
	for (const Triangle &t : front)
		triangles.push_back ({t[0], t[2], t[1]});
	role.assign (triangles.size (), WallFace::Outer);
	for (const Triangle &t : back)
		triangles.push_back ({t[0] + n, t[1] + n, t[2] + n});
	unsigned at = floors;
	for (std::size_t c = through; c < faces[1].size (); ++c)
	{
		// Le bord d'un trou est a rebours ; le fond se triangule dans le sens direct.
		const unsigned m = static_cast<unsigned> (faces[1][c].size ());
		for (const Triangle &t : Triangulate ({Loop (faces[1][c].rbegin (), faces[1][c].rend ())}))
			triangles.push_back ({at + m - 1 - t[0], at + m - 1 - t[1], at + m - 1 - t[2]});
		at += m;
	}
	role.resize (triangles.size (), WallFace::Inner);
	struct Band
	{
		bool     curved;
		unsigned from;    // sommet de la face 0 au depart du cote
		unsigned to;
		Point2   ends;
	};
	std::vector<Band> bands;   // une par triangle de bande
	// Du bord de rang `from` au bord en regard, `across` rangs plus loin, dans le sens de w croissant.
	const auto addBands = [&] (const Loop &loop, unsigned from, unsigned across, WallFace face) {
		const unsigned m = static_cast<unsigned> (loop.size ());
		const Unrolled unrolled = Unroll (loop);
		for (unsigned i = 0; i < m; ++i)
		{
			const unsigned a = from + i, b = from + (i + 1) % m;
			triangles.push_back ({a, b, b + across});
			triangles.push_back ({a, b + across, a + across});
			bands.insert (bands.end (), 2, Band {unrolled.curved[i], a, b, unrolled.ends[i]});
		}
		role.resize (triangles.size (), face);
	};
	unsigned base = 0;
	for (std::size_t c = 0; c < through; ++c)
	{
		addBands (faces[0][c], base, n, c == 0 ? WallFace::Edge : WallFace::Bay);
		base += static_cast<unsigned> (faces[0][c].size ());
	}
	// Du fond au bord : le fond suit les bords dans `points`, l'ecart de rang est donc negatif, modulo 2^32.
	for (std::size_t c = through, first = 0; c < faces[1].size (); first += faces[1][c].size (), ++c)
		addBands (faces[1][c], floors + static_cast<unsigned> (first), rims - floors, WallFace::Bay);
	double volume = 0.0;
	for (const Triangle &t : triangles)
		volume += Dot (Minus (points[t[0]], points[0]), Vector (Minus (points[t[1]], points[0]), Minus (points[t[2]], points[0])));
	if (volume < 0.0)
		for (Triangle &t : triangles)
			std::swap (t[1], t[2]);

	if (uv)
	{
		uv->surfaces.clear ();
		uv->ofFace.clear ();
		const std::size_t flat = triangles.size () - bands.size ();
		for (std::size_t f = 0; f < triangles.size (); ++f)
		{
			const Triangle &t = triangles[f];
			const Point3 normal = Unit (Vector (Minus (points[t[1]], points[t[0]]), Minus (points[t[2]], points[t[0]])));
			uv->ofFace.push_back (static_cast<unsigned> (f));
			if (f < flat || !bands[f - flat].curved)
			{
				uv->surfaces.emplace_back (romanesque::PlaneUv {normal});
				continue;
			}
			// V croit le long du cote, vers le bas de l'image ; U est la profondeur, jamais en miroir.
			const Band &band = bands[f - flat];
			const Point3 along = Unit (Minus (points[band.to], points[band.from]));
			const double sense = band.ends[1] > band.ends[0] ? 1.0 : -1.0;
			romanesque::AffineUv image;
			image.point = points[band.from];
			image.alongV = {along[0] * sense, along[1] * sense, along[2] * sense};
			image.alongU = Vector (normal, image.alongV);
			image.at = {Dot (image.point, image.alongU), band.ends[0]};
			uv->surfaces.emplace_back (image);
		}
	}
	if (roles)
		*roles = std::move (role);
	return classical::MakeTriangleMesh (points, triangles);
}

std::vector<Point2> NotchedOutline (const std::vector<Point2> &outline, const std::vector<Point2> &axesAndSpringings, double half, double radius, int n)
{
	if (outline.size () < 3 || !(std::fabs (outline[0][1] - outline[1][1]) < 1e-9) || !(outline[0][0] < outline[1][0]))
		Refuse ("le premier cote du contour, qui porte les arcades, doit etre horizontal et aller vers u croissant");
	std::vector<Point2> notched = {outline[0]};
	double from = outline[0][0];
	for (const Point2 &arcade : axesAndSpringings)
	{
		if (!(arcade[0] - half >= from + kMinGap))
			Refuse ("arcades qui se touchent, ou hors du mur");
		const std::vector<Point2> bay = PointedBay (arcade[0], outline[0][1], half, arcade[1], radius, n);
		// De la baie, directe, le mur suit le bord a rebours : jambage gauche, arc, jambage droit.
		notched.push_back (bay[0]);
		for (std::size_t i = bay.size (); i-- > 1;)
			notched.push_back (bay[i]);
		from = arcade[0] + half;
	}
	if (!(outline[1][0] >= from + kMinGap))
		Refuse ("arcades qui se touchent, ou hors du mur");
	notched.insert (notched.end (), outline.begin () + 1, outline.end ());
	return notched;
}

} // namespace gothic
} // namespace cgarchi
