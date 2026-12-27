#include <cgarchi/romanesque_wall.h>

#include <algorithm>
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
namespace romanesque
{

namespace
{

constexpr double kPi = 3.14159265358979323846;
// Un pas de la grille angulaire a moins de cette fraction de pas d'une baie est
// omis : pas de colonne plus etroite.
constexpr double kGridMargin = 0.25;
constexpr double kAreaSlack = 1e-4;   // relatif : arrondi float des sommets triangules

using Loop = std::vector<Point2>;
using Triangle = std::array<unsigned, 3>;
using Indices = std::vector<unsigned>;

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
	const double dx = b[0] - a[0], dy = b[1] - a[1];
	const double l2 = dx * dx + dy * dy;
	const double t = l2 > 0.0 ? std::clamp (((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / l2, 0.0, 1.0) : 0.0;
	return std::hypot (p[0] - a[0] - t * dx, p[1] - a[1] - t * dy);
}

double SegmentDistance (const Point2 &a, const Point2 &b, const Point2 &c, const Point2 &d)
{
	if ((Cross (a, b, c) > 0.0) != (Cross (a, b, d) > 0.0) && (Cross (c, d, a) > 0.0) != (Cross (c, d, b) > 0.0))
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

void RequireSimple (const Loop &loop, const std::string &face)
{
	const std::size_t n = loop.size ();
	for (std::size_t i = 0; i < n; ++i)
		for (std::size_t j = i + 2; j < n; ++j)
			if (!(i == 0 && j == n - 1) && SegmentDistance (loop[i], loop[i + 1], loop[j], loop[(j + 1) % n]) < kMinGap)
				Refuse ("contour non simple ou trop resserre, parement " + face);
}

void RequireFit (const Loop &outline, const std::vector<Loop> &holes, const std::string &face)
{
	RequireSimple (outline, face);
	for (std::size_t i = 0; i < holes.size (); ++i)
	{
		if (!Inside (holes[i][0], outline) || LoopDistance (holes[i], outline) < kMinGap)
			Refuse ("baie " + std::to_string (i + 1) + " hors du mur, parement " + face);
		for (std::size_t j = 0; j < i; ++j)
			if (Inside (holes[i][0], holes[j]) || Inside (holes[j][0], holes[i]) || LoopDistance (holes[i], holes[j]) < kMinGap)
				Refuse ("baies " + std::to_string (j + 1) + " et " + std::to_string (i + 1) + " qui se touchent, parement " + face);
	}
}

// Point j du demi-cercle unite a n segments, de (1, 0) a (-1, 0) ; les points j
// et n - j sont l'image exacte l'un de l'autre.
Point2 UnitArch (int j, int n)
{
	if (2 * j == n)
		return {0.0, 1.0};
	if (2 * j > n)
	{
		const Point2 p = UnitArch (n - j, n);
		return {-p[0], p[1]};
	}
	if (j == 0)
		return {1.0, 0.0};
	return {std::cos (kPi * j / n), std::sin (kPi * j / n)};
}

// Contour ferme direct d'un etage, axe a u = 0 : appui de gauche a droite (ses
// deux coins, ou un sommet sous chaque sommet du cintre), puis cintre de droite
// a gauche.
Loop StageContour (const ArchedBay &bay, const BayStage &s, bool sillUnderArch)
{
	const int n = bay.archSegments;
	Loop c;
	for (int j = n; j >= 0; j -= sillUnderArch ? 1 : n)
		c.push_back ({s.halfWidth * UnitArch (j, n)[0], s.sill});
	for (int j = 0; j <= n; ++j)
	{
		const Point2 p = UnitArch (j, n);
		c.push_back ({s.halfWidth * p[0], bay.springing + s.halfWidth * p[1]});
	}
	return c;
}

void RequireBay (const ArchedBay &bay, double thickness)
{
	if (!std::isfinite (bay.axis) || !std::isfinite (bay.springing) || bay.archSegments < 2 || bay.stages.size () < 2)
		Refuse ("baie mal definie");
	for (std::size_t i = 0; i < bay.stages.size (); ++i)
	{
		const BayStage &s = bay.stages[i];
		if (!std::isfinite (s.depth) || !std::isfinite (s.sill) || !std::isfinite (s.halfWidth) || !(s.halfWidth > 0.0))
			Refuse ("etage de baie mal defini");
		if (!(s.sill < bay.springing))
			Refuse ("baie plus large que haute : appui au-dessus de la naissance du cintre");
		if (i > 0 && s.depth < bay.stages[i - 1].depth)
			Refuse ("etages de baie a profondeur decroissante (ressauts plus profonds que le mur ?)");
	}
	// L'etage voisin d'un parement en est distinct en profondeur.
	const std::size_t last = bay.stages.size () - 1;
	if (bay.stages[0].depth != 0.0 || bay.stages[last].depth != thickness || !(bay.stages[1].depth > 0.0) ||
	    !(bay.stages[last - 1].depth < thickness))
		Refuse ("baie qui ne va pas d'un parement a l'autre");
}

// Triangulation directe de la region comprise entre un contour et ses trous
// (sens quelconques). Les triangles portent les indices donnes ; aucun sommet
// n'est ajoute.
std::vector<Triangle> Triangulate (const std::vector<Loop> &loops, const std::vector<Indices> &ids)
{
	Polygon2 polygon;
	Indices flat;
	double area = 0.0;
	for (std::size_t c = 0; c < loops.size (); ++c)
	{
		std::vector<float> points;
		Loop loop = loops[c];
		Indices index = ids[c];
		if ((Area (loop) > 0.0) != (c == 0))
		{
			std::reverse (loop.begin (), loop.end ());
			std::reverse (index.begin (), index.end ());
		}
		area += Area (loop);
		for (const Point2 &p : loop)
		{
			points.push_back (static_cast<float> (p[0]));
			points.push_back (static_cast<float> (p[1]));
		}
		polygon.add_contour (static_cast<unsigned> (c), static_cast<unsigned> (loop.size ()), points.data ());
		flat.insert (flat.end (), index.begin (), index.end ());
	}
	float *vertices = nullptr;
	unsigned *faces = nullptr, nv = 0, nf = 0;
	polygon.tesselate (&vertices, &nv, &faces, &nf);
	std::vector<Triangle> triangles;
	double covered = 0.0;
	if (nv == flat.size ())
	{
		delaunayFlips (vertices, faces, nf);
		for (unsigned f = 0; f < nf; ++f)
		{
			const unsigned *t = faces + 3 * static_cast<std::size_t> (f);
			const auto at = [&] (unsigned k) {
				return Point2 {static_cast<double> (vertices[3 * t[k]]), static_cast<double> (vertices[3 * t[k] + 1])};
			};
			covered += Cross (at (0), at (1), at (2)) / 2.0;
			triangles.push_back ({flat[t[0]], flat[t[1]], flat[t[2]]});
		}
	}
	std::free (vertices);
	std::free (faces);
	if (triangles.size () != flat.size () + 2 * (loops.size () - 1) - 2 || !(std::fabs (covered - area) <= kAreaSlack * area))
		throw std::runtime_error ("triangulation d'un parement en echec");
	return triangles;
}

void Reverse (std::vector<Triangle> &triangles)
{
	for (Triangle &t : triangles)
		std::swap (t[1], t[2]);
}

struct Solid
{
	std::vector<Point3>   positions;
	std::vector<Triangle> triangles;

	unsigned Add (const Point3 &p)
	{
		positions.push_back (p);
		return static_cast<unsigned> (positions.size () - 1);
	}
	void Append (const std::vector<Triangle> &t) { triangles.insert (triangles.end (), t.begin (), t.end ()); }

	// Bande entre une ligne `front` et la ligne `back`, plus profonde, de memes
	// sommets ; la matiere du parement est a gauche de `front` dans le plan (u, z).
	void Band (const Indices &front, const Indices &back, bool closed)
	{
		const std::size_t n = front.size ();
		for (std::size_t i = 0; i + (closed ? 0 : 1) < n; ++i)
		{
			const std::size_t j = (i + 1) % n;
			triangles.push_back ({front[i], front[j], back[j]});
			triangles.push_back ({front[i], back[j], back[i]});
		}
	}

	// Maillage a volume positif.
	std::unique_ptr<Mesh> Take ()
	{
		double volume = 0.0;
		const Point3 o = positions.front ();
		const auto rel = [&] (unsigned v) {
			return Point3 {positions[v][0] - o[0], positions[v][1] - o[1], positions[v][2] - o[2]};
		};
		for (const Triangle &t : triangles)
		{
			const Point3 a = rel (t[0]), b = rel (t[1]), c = rel (t[2]);
			volume += a[0] * (b[1] * c[2] - b[2] * c[1]) + a[1] * (b[2] * c[0] - b[0] * c[2]) + a[2] * (b[0] * c[1] - b[1] * c[0]);
		}
		if (volume < 0.0)
			Reverse (triangles);
		return classical::MakeTriangleMesh (positions, triangles);
	}
};

// Etages d'une baie, places : un anneau d'indices par etage.
template <typename Place>
std::vector<Indices> AddStages (Solid &solid, const ArchedBay &bay, bool sillUnderArch, const Place &place)
{
	std::vector<Indices> rings;
	for (const BayStage &s : bay.stages)
	{
		Indices ring;
		for (const Point2 &p : StageContour (bay, s, sillUnderArch))
			ring.push_back (solid.Add (place (p[0], p[1], s.depth)));
		rings.push_back (std::move (ring));
	}
	return rings;
}

// Bandes d'une baie fermee, dont les contours directs ont la matiere a droite.
void AppendBay (Solid &solid, const std::vector<Indices> &rings)
{
	for (std::size_t s = 0; s + 1 < rings.size (); ++s)
	{
		const Indices front (rings[s].rbegin (), rings[s].rend ()), back (rings[s + 1].rbegin (), rings[s + 1].rend ());
		solid.Band (front, back, true);
	}
}

Loop Shifted (Loop loop, double du)
{
	for (Point2 &p : loop)
		p[0] += du;
	return loop;
}

} // namespace

ArchedBay SplayedWindow (double axis, double sill, double halfWidth, double height, double splay, double reveal,
                         double thickness, int archSegments)
{
	const double widening = halfWidth * (splay - 1.0);
	ArchedBay bay;
	bay.axis = axis;
	bay.springing = sill + height - halfWidth;
	bay.archSegments = archSegments;
	bay.stages = {{0.0, halfWidth, sill}, {reveal * thickness, halfWidth, sill}, {thickness, halfWidth + widening, sill - widening}};
	return bay;
}

ArchedBay StraightBay (double axis, double sill, double halfWidth, double height, double thickness, int archSegments)
{
	ArchedBay bay;
	bay.axis = axis;
	bay.springing = sill + height - halfWidth;
	bay.archSegments = archSegments;
	bay.stages = {{0.0, halfWidth, sill}, {thickness, halfWidth, sill}};
	return bay;
}

ArchedBay RecessedPortal (double axis, double foot, double halfWidth, double height, int orders, double step,
                          double thickness, int archSegments)
{
	ArchedBay bay;
	bay.axis = axis;
	bay.springing = foot + height - halfWidth;
	bay.archSegments = archSegments;
	for (int i = 0; i < orders; ++i)
	{
		const double r = halfWidth + (orders - i) * step;
		bay.stages.push_back ({i * step, r, foot});
		bay.stages.push_back ({(i + 1) * step, r, foot});
	}
	bay.stages.push_back ({orders * step, halfWidth, foot});
	bay.stages.push_back ({thickness, halfWidth, foot});
	return bay;
}

std::unique_ptr<Mesh> StraightWallMesh (const StraightWall &wall, const std::function<Point3 (double, double, double)> &place)
{
	if (!(wall.thickness > 0.0) || !std::isfinite (wall.thickness))
		Refuse ("epaisseur du mur <= 0");
	if (wall.outer.size () < 3 || wall.outer.size () != wall.inner.size ())
		Refuse ("contours du mur de moins de 3 sommets, ou de nombres de sommets differents");
	for (const Loop *loop : {&wall.outer, &wall.inner})
	{
		for (const Point2 &p : *loop)
			if (!std::isfinite (p[0]) || !std::isfinite (p[1]))
				Refuse ("contour du mur non fini");
		if (!((*loop)[0][1] == (*loop)[1][1] && (*loop)[0][0] < (*loop)[1][0]))
			Refuse ("pied du mur (premiere arete du contour) non horizontal");
	}
	for (const ArchedBay &bay : wall.bays)
		RequireBay (bay, wall.thickness);
	if (wall.door)
	{
		RequireBay (*wall.door, wall.thickness);
		for (const BayStage &s : wall.door->stages)
			if (s.sill != wall.outer[0][1] || s.sill != wall.inner[0][1])
				Refuse ("seuil du portail hors du pied du mur");
	}

	// Portail : lignes ouvertes de pied a pied, dans le sens du contour (jambage
	// gauche, cintre de gauche a droite, jambage droit).
	std::vector<Loop> doorLines;
	if (wall.door)
		for (const BayStage &s : wall.door->stages)
		{
			const Loop c = Shifted (StageContour (*wall.door, s, false), wall.door->axis);
			Loop line = {c[0]};
			line.insert (line.end (), c.rbegin (), c.rend () - 2);
			line.push_back (c[1]);
			doorLines.push_back (std::move (line));
		}

	const auto faceLoop = [] (const Loop &contour, const Loop *door) {
		Loop loop = {contour[0]};
		if (door)
			loop.insert (loop.end (), door->begin (), door->end ());
		loop.insert (loop.end (), contour.begin () + 1, contour.end ());
		return loop;
	};
	const Loop frontLoop = faceLoop (wall.outer, wall.door ? &doorLines.front () : nullptr);
	const Loop backLoop = faceLoop (wall.inner, wall.door ? &doorLines.back () : nullptr);
	std::vector<Loop> frontHoles, backHoles;
	for (const ArchedBay &bay : wall.bays)
	{
		frontHoles.push_back (Shifted (StageContour (bay, bay.stages.front (), false), bay.axis));
		backHoles.push_back (Shifted (StageContour (bay, bay.stages.back (), false), bay.axis));
	}
	RequireFit (frontLoop, frontHoles, "exterieur");
	RequireFit (backLoop, backHoles, "interieur");
	if (!(Area (wall.outer) > 0.0) || !(Area (wall.inner) > 0.0) || !(Area (frontLoop) > 0.0) || !(Area (backLoop) > 0.0))
		Refuse ("contour du mur en sens indirect, ou portail hors du mur");

	Solid solid;
	const auto addLoop = [&] (const Loop &loop, double w) {
		Indices ids;
		for (const Point2 &p : loop)
			ids.push_back (solid.Add (place (p[0], p[1], w)));
		return ids;
	};
	const Indices front = addLoop (frontLoop, 0.0), back = addLoop (backLoop, wall.thickness);

	std::vector<Loop> frontLoops = {frontLoop}, backLoops = {backLoop};
	std::vector<Indices> frontIds = {front}, backIds = {back};
	for (std::size_t b = 0; b < wall.bays.size (); ++b)
	{
		const double axis = wall.bays[b].axis;
		const std::vector<Indices> rings =
		    AddStages (solid, wall.bays[b], false, [&] (double u, double z, double w) { return place (axis + u, z, w); });
		AppendBay (solid, rings);
		frontLoops.push_back (frontHoles[b]);
		backLoops.push_back (backHoles[b]);
		frontIds.push_back (rings.front ());
		backIds.push_back (rings.back ());
	}
	std::vector<Triangle> face = Triangulate (frontLoops, frontIds);
	Reverse (face);
	solid.Append (face);
	solid.Append (Triangulate (backLoops, backIds));

	// Bords du contour, du sommet qui termine le pied au sommet 0.
	const std::size_t doorSize = wall.door ? doorLines.front ().size () : 0;
	const std::size_t footEnd = 1 + doorSize;
	const auto rim = [&] (const Indices &loop) {
		Indices line (loop.begin () + static_cast<std::ptrdiff_t> (footEnd), loop.end ());
		line.push_back (loop[0]);
		return line;
	};
	solid.Band (rim (front), rim (back), false);
	if (!wall.door)
	{
		solid.Band ({front[0], front[1]}, {back[0], back[1]}, false);
		return solid.Take ();
	}

	// Lignes du portail : les parements portent la premiere et la derniere.
	std::vector<Indices> lines;
	for (std::size_t s = 0; s < doorLines.size (); ++s)
	{
		if (s == 0 || s + 1 == doorLines.size ())
		{
			const Indices &loop = s == 0 ? front : back;
			lines.emplace_back (loop.begin () + 1, loop.begin () + static_cast<std::ptrdiff_t> (footEnd));
		}
		else
			lines.push_back (addLoop (doorLines[s], wall.door->stages[s].depth));
	}
	for (std::size_t s = 0; s + 1 < lines.size (); ++s)
		solid.Band (lines[s], lines[s + 1], false);

	// Pied du mur de part et d'autre du portail, dans le plan (u, w).
	Loop left = {{wall.outer[0][0], 0.0}}, right = {{wall.outer[1][0], 0.0}, {wall.inner[1][0], wall.thickness}};
	Indices leftIds = {front[0]}, rightIds = {front[footEnd], back[footEnd]};
	for (std::size_t s = 0; s < lines.size (); ++s)
	{
		const std::size_t r = lines.size () - 1 - s;
		left.push_back ({doorLines[s].front ()[0], wall.door->stages[s].depth});
		leftIds.push_back (lines[s].front ());
		right.push_back ({doorLines[r].back ()[0], wall.door->stages[r].depth});
		rightIds.push_back (lines[r].back ());
	}
	left.push_back ({wall.inner[0][0], wall.thickness});
	leftIds.push_back (back[0]);
	solid.Append (Triangulate ({left}, {leftIds}));
	solid.Append (Triangulate ({right}, {rightIds}));
	return solid.Take ();
}

std::unique_ptr<Mesh> ApseWallMesh (const ApseWall &wall)
{
	if (!(wall.innerRadius > 0.0) || !(wall.outerRadius > wall.innerRadius) || !std::isfinite (wall.outerRadius))
		Refuse ("rayons de l'abside mal definis");
	if (!(wall.top > wall.foot) || !std::isfinite (wall.top) || !std::isfinite (wall.foot) || !std::isfinite (wall.centerX))
		Refuse ("hauteur du mur de l'abside <= 0");
	if (wall.segments < 8 || wall.segments % 8 != 0)
		Refuse ("segments de l'abside : multiple de 8 attendu");
	std::vector<ArchedBay> bays = wall.bays;
	for (const ArchedBay &bay : bays)
	{
		RequireBay (bay, wall.outerRadius - wall.innerRadius);
		for (const BayStage &s : bay.stages)
			if (!(s.halfWidth < wall.innerRadius))
				Refuse ("baie plus large que l'abside");
	}
	std::sort (bays.begin (), bays.end (), [] (const ArchedBay &a, const ArchedBay &b) { return a.axis < b.axis; });

	const auto place = [&] (double theta, double z, double r) {
		return Point3 {wall.centerX + r * std::cos (theta), r * std::sin (theta), z};
	};
	Solid solid;
	std::vector<std::vector<Indices>> rings;
	for (const ArchedBay &bay : bays)
	{
		rings.push_back (AddStages (solid, bay, true, [&] (double u, double z, double w) {
			const double r = wall.outerRadius - w;
			return place (bay.axis + std::asin (u / r), z, r);
		}));
		AppendBay (solid, rings.back ());
	}

	// Un parement : colonnes entre les angles de coupe, qui sont ceux de la grille
	// hors des baies et ceux des sommets de cintre dans les baies.
	struct Edge
	{
		std::vector<double> at;   // angles de coupe
		Indices             bottom, top;
	};
	struct Cut
	{
		double      theta;
		bool        grid;
		std::size_t bay, column;   // hors grille : baie, et rang du sommet d'appui
	};
	const int half = wall.segments / 2;
	const double step = kPi / half;
	const auto buildFace = [&] (double r, bool outer) {
		const std::string name = outer ? "exterieur" : "interieur";
		const auto stage = [&] (std::size_t b) -> const BayStage & { return outer ? bays[b].stages.front () : bays[b].stages.back (); };
		const auto ring = [&] (std::size_t b) -> const Indices & { return outer ? rings[b].front () : rings[b].back (); };
		const auto sillAt = [&] (const Cut &c) { return ring (c.bay)[c.column]; };
		const auto archAt = [&] (const Cut &c) {
			return ring (c.bay)[2 * static_cast<std::size_t> (bays[c.bay].archSegments) + 1 - c.column];
		};
		std::vector<Cut> cuts;
		std::vector<std::array<double, 2>> spans;
		for (std::size_t b = 0; b < bays.size (); ++b)
		{
			const BayStage &s = stage (b);
			const double reach = std::asin (s.halfWidth / r);
			const double left = b == 0 ? -kPi / 2.0 : spans.back ()[1];
			if (!((bays[b].axis - reach - left) * r >= kMinGap) || !((kPi / 2.0 - bays[b].axis - reach) * r >= kMinGap))
				Refuse ("baies de l'abside qui se touchent ou en sortent, parement " + name);
			if (!(s.sill - wall.foot >= kMinGap) || !(wall.top - bays[b].springing - s.halfWidth >= kMinGap))
				Refuse ("baie plus haute que le mur de l'abside, parement " + name);
			spans.push_back ({bays[b].axis - reach, bays[b].axis + reach});
			const int n = bays[b].archSegments;
			for (int c = 0; c <= n; ++c)
				cuts.push_back ({bays[b].axis + std::asin (s.halfWidth * UnitArch (n - c, n)[0] / r), false, b,
				                 static_cast<std::size_t> (c)});
		}
		for (int k = 0; k <= half; ++k)
		{
			const double theta = (k - half / 2) * step;
			bool keep = true;
			for (const std::array<double, 2> &span : spans)
				keep = keep && (theta < span[0] - kGridMargin * step || theta > span[1] + kGridMargin * step);
			if (keep || k == 0 || k == half)
				cuts.push_back ({theta, true, 0, 0});
		}
		std::sort (cuts.begin (), cuts.end (), [] (const Cut &a, const Cut &b) { return a.theta < b.theta; });

		Edge edge;
		for (const Cut &c : cuts)
		{
			edge.at.push_back (c.theta);
			edge.bottom.push_back (solid.Add (place (c.theta, wall.foot, r)));
			edge.top.push_back (solid.Add (place (c.theta, wall.top, r)));
		}
		// Triangles directs dans le plan (angle, z).
		std::vector<Triangle> face;
		for (std::size_t k = 0; k + 1 < cuts.size (); ++k)
		{
			const Cut &a = cuts[k], &b = cuts[k + 1];
			if (!a.grid && !b.grid && a.bay == b.bay)
			{
				face.push_back ({edge.bottom[k], edge.bottom[k + 1], sillAt (b)});
				face.push_back ({edge.bottom[k], sillAt (b), sillAt (a)});
				face.push_back ({archAt (a), archAt (b), edge.top[k + 1]});
				face.push_back ({archAt (a), edge.top[k + 1], edge.top[k]});
				continue;
			}
			// Colonne pleine : un jambage ajoute ses deux sommets au bord.
			const auto chain = [&] (const Cut &c, std::size_t at, std::vector<double> &z) {
				Indices ids = {edge.bottom[at]};
				z = {wall.foot};
				if (!c.grid)
				{
					ids.push_back (sillAt (c));
					ids.push_back (archAt (c));
					z.push_back (stage (c.bay).sill);
					z.push_back (bays[c.bay].springing);
				}
				ids.push_back (edge.top[at]);
				z.push_back (wall.top);
				return ids;
			};
			std::vector<double> za, zb;
			const Indices left = chain (a, k, za), right = chain (b, k + 1, zb);
			classical::AppendZipper (left, za, right, zb, true, face);
		}
		if (outer)
			Reverse (face);
		solid.Append (face);
		return edge;
	};
	const Edge front = buildFace (wall.outerRadius, true), back = buildFace (wall.innerRadius, false);
	classical::AppendZipper (front.bottom, front.at, back.bottom, back.at, false, solid.triangles);
	classical::AppendZipper (front.top, front.at, back.top, back.at, true, solid.triangles);
	solid.Band ({front.bottom.back (), front.top.back ()}, {back.bottom.back (), back.top.back ()}, false);
	solid.Band ({front.top.front (), front.bottom.front ()}, {back.top.front (), back.bottom.front ()}, false);
	return solid.Take ();
}

} // namespace romanesque
} // namespace cgarchi
