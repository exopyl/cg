#include <cgarchi/romanesque_wall.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>

#include <cgarchi/classical_mesh.h>
#include <cgarchi/romanesque_uv.h>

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
constexpr double kOnEdge = 1e-9;      // m : extremite d'une ligne de partage tenue pour posee sur une arete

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

// Le meme point d'un arc brise ; n pair.
Point2 PointedArch (double halfWidth, double centerOffset, int j, int n)
{
	if (2 * j > n)
	{
		const Point2 p = PointedArch (halfWidth, centerOffset, n - j, n);
		return {-p[0], p[1]};
	}
	if (j == 0)
		return {halfWidth, 0.0};
	if (2 * j == n)
		return {0.0, ArchRise (halfWidth, centerOffset)};
	const double radius = halfWidth + centerOffset, angle = std::acos (centerOffset / radius) * (2.0 * j / n);
	return {radius * std::cos (angle) - centerOffset, radius * std::sin (angle)};
}

// Contour ferme direct d'un etage, axe a u = 0 : appui de gauche a droite (ses
// deux coins, ou un sommet sous chaque sommet du cintre), puis cintre de droite
// a gauche.
Loop StageContour (const ArchedBay &bay, const BayStage &s, bool sillUnderArch)
{
	const int n = bay.archSegments;
	Loop c;
	for (int j = n; j >= 0; j -= sillUnderArch ? 1 : n)
		c.push_back ({ArchPoint (s.halfWidth, bay.centerOffset, j, n)[0], s.sill});
	for (int j = 0; j <= n; ++j)
	{
		const Point2 p = ArchPoint (s.halfWidth, bay.centerOffset, j, n);
		c.push_back ({p[0], bay.springing + p[1]});
	}
	return c;
}

// Contour direct d'un oculus ; symetrique, au bit pres, par rapport a ses deux axes.
Loop OculusContour (const Oculus &o)
{
	const int half = o.segments / 2;
	Loop c;
	for (int j = 0; j < o.segments; ++j)
	{
		const Point2 p = UnitArch (j % half, half);
		const double side = j < half ? 1.0 : -1.0;
		c.push_back ({o.axis + side * o.radius * p[0], o.level + side * o.radius * p[1]});
	}
	return c;
}

void RequireOculus (const Oculus &o)
{
	if (!std::isfinite (o.axis) || !std::isfinite (o.level) || !std::isfinite (o.radius) || !(o.radius > 0.0))
		Refuse ("oculus mal defini");
	if (o.segments < 8 || o.segments % 4 != 0)
		Refuse ("segments d'un oculus : multiple de 4 attendu, 8 au moins");
}

// `front` : profondeur du parement d'ou part la baie.
void RequireBay (const ArchedBay &bay, double thickness, double front = 0.0)
{
	if (!std::isfinite (bay.axis) || !std::isfinite (bay.springing) || bay.archSegments < 2 || bay.stages.size () < 2)
		Refuse ("baie mal definie");
	if (!std::isfinite (bay.centerOffset) || bay.centerOffset < 0.0)
		Refuse ("ecart des centres d'un arc brise < 0 ou non fini");
	if (bay.centerOffset > 0.0 && bay.archSegments % 2 != 0)
		Refuse ("arc brise a nombre impair de segments");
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
	if (bay.stages[0].depth != front || bay.stages[last].depth != thickness || !(bay.stages[1].depth > front) ||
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
	std::vector<WallFace> roles;
	UvMap                 uv;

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

	// Donne le role `role` aux triangles ajoutes depuis le dernier appel.
	void Mark (WallFace role) { roles.resize (triangles.size (), role); }

	// Pose sur `surface` les triangles ajoutes depuis le dernier appel.
	void Unfold (const UvSurface &surface)
	{
		uv.surfaces.push_back (surface);
		uv.ofFace.resize (triangles.size (), static_cast<unsigned> (uv.surfaces.size () - 1));
	}

	// Paroi entre une arete a -> b du parement exterieur et son arete a' -> b' du
	// parement interieur, avec au plus un sommet pose sur chacune.
	void Side (unsigned a, unsigned b, unsigned b2, unsigned a2, const unsigned *onFront, const unsigned *onBack)
	{
		if (onFront)
			triangles.push_back ({a, *onFront, b2});
		triangles.push_back ({onFront ? *onFront : a, b, b2});
		if (onBack)
			triangles.push_back ({a, b2, *onBack});
		triangles.push_back ({a, onBack ? *onBack : b2, a2});
	}

	// Maillage a volume positif.
	std::unique_ptr<Mesh> Take (std::vector<WallFace> *faces, UvMap *unfolded)
	{
		if (faces)
			*faces = std::move (roles);
		if (unfolded)
			*unfolded = std::move (uv);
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

// Bandes d'une baie fermee, dont les contours directs ont la matiere a droite ;
// `surfaces` : une par bande (BayBands).
void AppendBay (Solid &solid, const std::vector<Indices> &rings, const std::vector<UvSurface> &surfaces)
{
	for (std::size_t s = 0; s + 1 < rings.size (); ++s)
	{
		const Indices front (rings[s].rbegin (), rings[s].rend ()), back (rings[s + 1].rbegin (), rings[s + 1].rend ());
		solid.Band (front, back, true);
		solid.Unfold (surfaces[s]);
	}
}

// Parement a trianguler : un contour, ses trous, et le partage eventuel de l'un
// et des autres par une ligne.
struct Face
{
	std::vector<Loop>    loops;   // contour, puis trous
	std::vector<Indices> ids;
};

struct EdgePoint
{
	unsigned id = 0;
	Point2   at {};
};

struct SplitFace
{
	Face                             near;    // porte le sommet 0 du contour
	std::optional<Face>              far;
	std::map<std::size_t, EdgePoint> onEdge;  // arete du contour -> extremite de la ligne

	const EdgePoint *On (std::size_t edge) const
	{
		const auto it = onEdge.find (edge);
		return it == onEdge.end () ? nullptr : &it->second;
	}
};

// Arete de `loop` qui porte `p` hors de ses sommets.
std::size_t EdgeOf (const Loop &loop, const Point2 &p, const std::string &face)
{
	for (std::size_t i = 0; i < loop.size (); ++i)
	{
		const Point2 &a = loop[i], &b = loop[(i + 1) % loop.size ()];
		if (PointSegment (p, a, b) <= kOnEdge && std::hypot (p[0] - a[0], p[1] - a[1]) >= kMinGap &&
		    std::hypot (p[0] - b[0], p[1] - b[1]) >= kMinGap)
			return i;
	}
	Refuse ("ligne de partage dont une extremite n'est pas sur un bord, parement " + face);
}

// Refuse une ligne qui n'est pas dans `outline`, extremites exceptees : elle ne
// s'approche d'aucune arete a moins de kMinGap, hors de ses deux extremites posees
// sur les aretes `first` et `last`, et part vers l'interieur.
void RequireWithin (const Loop &line, const Loop &outline, std::size_t first, std::size_t last, const std::string &face)
{
	const auto edge = [&outline] (std::size_t e) { return std::pair {outline[e], outline[(e + 1) % outline.size ()]}; };
	const std::size_t segments = line.size () - 1;
	bool within = Inside ({(line[0][0] + line[1][0]) / 2.0, (line[0][1] + line[1][1]) / 2.0}, outline) &&
	              PointSegment (line[1], edge (first).first, edge (first).second) >= kMinGap &&
	              PointSegment (line[segments - 1], edge (last).first, edge (last).second) >= kMinGap;
	for (std::size_t s = 0; s < segments && within; ++s)
		for (std::size_t e = 0; e < outline.size () && within; ++e)
			if (!(s == 0 && e == first) && !(s == segments - 1 && e == last))
				within = SegmentDistance (line[s], line[s + 1], edge (e).first, edge (e).second) >= kMinGap;
	if (!within)
		Refuse ("ligne de partage qui sort du contour ou en touche un bord, parement " + face);
}

// Partage `whole` par `line` ; `add` cree un sommet du parement.
template <typename Add>
SplitFace Split (Face whole, Loop line, const std::string &face, const Add &add)
{
	SplitFace split;
	if (line.empty ())
	{
		split.near = std::move (whole);
		return split;
	}
	for (const Point2 &p : line)
		if (!std::isfinite (p[0]) || !std::isfinite (p[1]))
			Refuse ("ligne de partage non finie, parement " + face);
	const Loop outline = whole.loops.front ();
	const Indices outlineIds = whole.ids.front ();
	std::size_t first = EdgeOf (outline, line.front (), face), last = EdgeOf (outline, line.back (), face);
	if (first == last)
		Refuse ("ligne de partage dont les extremites sont sur le meme bord, parement " + face);
	if (first > last)
	{
		std::reverse (line.begin (), line.end ());
		std::swap (first, last);
	}
	RequireWithin (line, outline, first, last, face);
	Indices lineIds;
	for (const Point2 &p : line)
		lineIds.push_back (add (p));
	split.onEdge = {{first, {lineIds.front (), line.front ()}}, {last, {lineIds.back (), line.back ()}}};

	const auto cut = [first, last] (const auto &contour, const auto &between, bool near) {
		const auto at = [&contour] (std::size_t i) { return contour.begin () + static_cast<std::ptrdiff_t> (i); };
		auto part = contour;
		if (near)
		{
			part.assign (contour.begin (), at (first + 1));
			part.insert (part.end (), between.begin (), between.end ());
			part.insert (part.end (), at (last + 1), contour.end ());
		}
		else
		{
			part.assign (at (first + 1), at (last + 1));
			part.insert (part.end (), between.rbegin (), between.rend ());
		}
		return part;
	};
	split.near = {{cut (outline, line, true)}, {cut (outlineIds, lineIds, true)}};
	split.far = Face {{cut (outline, line, false)}, {cut (outlineIds, lineIds, false)}};
	for (std::size_t h = 1; h < whole.loops.size (); ++h)
	{
		Face &part = Inside (whole.loops[h][0], split.far->loops.front ()) ? *split.far : split.near;
		part.loops.push_back (whole.loops[h]);
		part.ids.push_back (whole.ids[h]);
	}
	for (const Face *part : {&split.near, &*split.far})
		RequireFit (part->loops.front (), std::vector<Loop> (part->loops.begin () + 1, part->loops.end ()), face + " partage");
	return split;
}

Point3 Minus (const Point3 &a, const Point3 &b)
{
	return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}

// Normale unitaire de la paroi portee par `along` et `into`, du cote de `outward`.
Point3 SideNormal (const Point3 &along, const Point3 &into, const Point3 &outward)
{
	Point3 n = {along[1] * into[2] - along[2] * into[1], along[2] * into[0] - along[0] * into[2], along[0] * into[1] - along[1] * into[0]};
	const double length = std::sqrt (n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
	const double sign = n[0] * outward[0] + n[1] * outward[1] + n[2] * outward[2] < 0.0 ? -1.0 : 1.0;
	for (double &c : n)
		c *= sign / length;
	return n;
}

Loop Shifted (Loop loop, double du)
{
	for (Point2 &p : loop)
		p[0] += du;
	return loop;
}

} // namespace

double ArchRise (double halfWidth, double centerOffset)
{
	return centerOffset == 0.0 ? halfWidth : std::sqrt (halfWidth * (halfWidth + 2.0 * centerOffset));
}

Point2 ArchPoint (double halfWidth, double centerOffset, int j, int segments)
{
	if (centerOffset != 0.0)
		return PointedArch (halfWidth, centerOffset, j, segments);
	const Point2 p = UnitArch (j, segments);
	return {halfWidth * p[0], halfWidth * p[1]};
}

ArchedBay SplayedWindow (double axis, double sill, double halfWidth, double height, double splay, double reveal,
                         double thickness, int archSegments, double centerOffset)
{
	const double widening = halfWidth * (splay - 1.0);
	ArchedBay bay;
	bay.axis = axis;
	bay.springing = sill + height - ArchRise (halfWidth, centerOffset);
	bay.archSegments = archSegments;
	bay.centerOffset = centerOffset;
	bay.stages = {{0.0, halfWidth, sill}, {reveal * thickness, halfWidth, sill}, {thickness, halfWidth + widening, sill - widening}};
	return bay;
}

ArchedBay StraightBay (double axis, double sill, double halfWidth, double height, double thickness, int archSegments,
                       double centerOffset)
{
	ArchedBay bay;
	bay.axis = axis;
	bay.springing = sill + height - ArchRise (halfWidth, centerOffset);
	bay.archSegments = archSegments;
	bay.centerOffset = centerOffset;
	bay.stages = {{0.0, halfWidth, sill}, {thickness, halfWidth, sill}};
	return bay;
}

ArchedBay RecessedPortal (double axis, double foot, double halfWidth, double height, int orders, double step,
                          double thickness, int archSegments, double centerOffset)
{
	ArchedBay bay;
	bay.axis = axis;
	bay.springing = foot + height - ArchRise (halfWidth, centerOffset);
	bay.archSegments = archSegments;
	bay.centerOffset = centerOffset;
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

std::vector<Point2> OffsetArch (ArchedBay bay, double distance, int archSegments)
{
	bay.archSegments = archSegments;
	const BayStage &s = bay.stages.at (0);
	const Loop c = Shifted (StageContour (bay, {0.0, s.halfWidth + distance, s.sill}, false), bay.axis);
	Loop line = {c[0]};
	line.insert (line.end (), c.rbegin (), c.rend () - 2);
	line.push_back (c[1]);
	return line;
}

std::vector<Point2> LombardField (double axis, double foot, double width, double height, int arches, int archSegments)
{
	if (arches < 1 || archSegments < 2 || !(width > 0.0) || !(height > 0.0))
		Refuse ("champ sans arc, sans largeur ou sans hauteur");
	constexpr double kPendant = 0.2;   // d'un arc au suivant, en largeurs d'arc
	const double span = width / (arches + (arches - 1) * kPendant), radius = span / 2.0, springing = foot + height - radius;
	if (!(springing > foot))
		Refuse ("champ moins haut que ses arcs");
	Loop outline = {{axis - width / 2.0, foot}, {axis + width / 2.0, foot}};
	for (int k = arches - 1; k >= 0; --k)
	{
		const double centre = axis + (k - (arches - 1) / 2.0) * span * (1.0 + kPendant);
		for (int j = 0; j <= archSegments; ++j)
		{
			const Point2 p = UnitArch (j, archSegments);
			outline.push_back ({centre + radius * p[0], springing + radius * p[1]});
		}
	}
	return outline;
}

std::unique_ptr<Mesh> StraightWallMesh (const StraightWall &wall, const std::function<Point3 (double, double, double)> &place,
                                        std::vector<WallFace> *faces, UvMap *uv)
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
	for (const RecessedField &field : wall.fields)
		if (field.outline.size () < 3 || !(field.depth > 0.0) || !(field.depth < wall.thickness))
			Refuse ("champ de moins de 3 sommets, ou de retrait hors de l'epaisseur du mur");
	std::vector<Loop> closedLines = wall.outerRings;
	for (const RecessedField &field : wall.fields)
		closedLines.push_back (field.outline);
	for (const Loop &line : closedLines)
		if (line.size () < 3 || std::any_of (line.begin (), line.end (), [] (const Point2 &p) { return !std::isfinite (p[0]) || !std::isfinite (p[1]); }))
			Refuse ("champ ou anneau mal defini");
	// Champ de chaque baie, ou leur nombre : aucun.
	std::vector<ArchedBay> bays = wall.bays;
	std::vector<std::size_t> fieldOf;
	for (ArchedBay &bay : bays)
	{
		const auto field = std::find_if (wall.fields.begin (), wall.fields.end (), [&bay] (const RecessedField &f) { return Inside ({bay.axis, bay.springing}, f.outline); });
		fieldOf.push_back (static_cast<std::size_t> (field - wall.fields.begin ()));
		const double front = field == wall.fields.end () ? 0.0 : field->depth;
		if (front > 0.0 && !bay.stages.empty () && bay.stages.front ().depth == 0.0)
			bay.stages.front ().depth = front;
		RequireBay (bay, wall.thickness, front);
	}
	for (const Oculus &oculus : wall.oculi)
		RequireOculus (oculus);
	if (wall.door && !wall.footBays.empty ())
		Refuse ("portail et arcades au pied du meme mur");
	std::vector<ArchedBay> doors = wall.footBays;
	if (wall.door)
		doors.push_back (*wall.door);
	std::sort (doors.begin (), doors.end (), [] (const ArchedBay &a, const ArchedBay &b) { return a.axis < b.axis; });
	for (const ArchedBay &door : doors)
	{
		RequireBay (door, wall.thickness);
		for (const BayStage &s : door.stages)
			if (s.sill != wall.outer[0][1] || s.sill != wall.inner[0][1])
				Refuse (wall.door ? "seuil du portail hors du pied du mur" : "arcade ouverte dont le seuil est hors du pied du mur");
	}

	// Baies au pied : lignes ouvertes de pied a pied, dans le sens du contour (jambage
	// gauche, cintre de gauche a droite, jambage droit).
	std::vector<std::vector<Loop>> doorLines;
	for (const ArchedBay &door : doors)
	{
		std::vector<Loop> &lines = doorLines.emplace_back ();
		for (const BayStage &s : door.stages)
		{
			const Loop c = Shifted (StageContour (door, s, false), door.axis);
			Loop line = {c[0]};
			line.insert (line.end (), c.rbegin (), c.rend () - 2);
			line.push_back (c[1]);
			lines.push_back (std::move (line));
		}
	}

	const auto faceLoop = [&doorLines] (const Loop &contour, bool isOuter) {
		Loop loop = {contour[0]};
		for (const std::vector<Loop> &lines : doorLines)
		{
			const Loop &line = isOuter ? lines.front () : lines.back ();
			loop.insert (loop.end (), line.begin (), line.end ());
		}
		loop.insert (loop.end (), contour.begin () + 1, contour.end ());
		return loop;
	};
	const Loop frontLoop = faceLoop (wall.outer, true);
	const Loop backLoop = faceLoop (wall.inner, false);
	std::vector<Loop> frontHoles, backHoles;
	for (const ArchedBay &bay : bays)
	{
		frontHoles.push_back (Shifted (StageContour (bay, bay.stages.front (), false), bay.axis));
		backHoles.push_back (Shifted (StageContour (bay, bay.stages.back (), false), bay.axis));
	}
	for (const Oculus &oculus : wall.oculi)
	{
		frontHoles.push_back (OculusContour (oculus));
		backHoles.push_back (frontHoles.back ());
	}
	// Parement exterieur : ce qui le perce a w = 0, champs et anneaux compris ; puis les baies de chaque champ, dans son fond, et de
	// chaque anneau.
	std::vector<std::size_t> ringOf (frontHoles.size (), wall.outerRings.size ());
	std::vector<Loop> pierced;
	for (std::size_t h = 0; h < frontHoles.size (); ++h)
	{
		const bool sunk = h < bays.size () && fieldOf[h] < wall.fields.size ();
		for (std::size_t r = 0; r < wall.outerRings.size () && !sunk; ++r)
			if (Inside (frontHoles[h][0], wall.outerRings[r]))
				ringOf[h] = r;
		if (!sunk && ringOf[h] == wall.outerRings.size ())
			pierced.push_back (frontHoles[h]);
	}
	for (const RecessedField &field : wall.fields)
		pierced.push_back (field.outline);
	pierced.insert (pierced.end (), wall.outerRings.begin (), wall.outerRings.end ());
	RequireFit (frontLoop, pierced, "exterieur");
	const auto within = [&frontHoles] (const std::vector<std::size_t> &owner, std::size_t which) {
		std::vector<Loop> holes;
		for (std::size_t h = 0; h < owner.size (); ++h)
			if (owner[h] == which)
				holes.push_back (frontHoles[h]);
		return holes;
	};
	for (std::size_t k = 0; k < wall.fields.size (); ++k)
		RequireFit (wall.fields[k].outline, within (fieldOf, k), "du champ " + std::to_string (k + 1));
	for (std::size_t r = 0; r < wall.outerRings.size (); ++r)
		RequireFit (wall.outerRings[r], within (ringOf, r), "de l'anneau " + std::to_string (r + 1));
	RequireFit (backLoop, backHoles, "interieur");
	if (!(Area (wall.outer) > 0.0) || !(Area (wall.inner) > 0.0) || !(Area (frontLoop) > 0.0) || !(Area (backLoop) > 0.0))
		Refuse ("contour du mur en sens indirect, ou portail hors du mur");

	const Point3 corner = place (0.0, 0.0, 0.0), across = Minus (place (1.0, 0.0, 0.0), corner), inward = Minus (place (0.0, 0.0, 1.0), corner);
	const Point3 outward = {-inward[0], -inward[1], -inward[2]};
	const auto bands = [&] (const ArchedBay &bay) { return BayBands (bay, place (bay.axis, bay.springing, 0.0), across, inward); };

	Solid solid;
	const auto addLoop = [&] (const Loop &loop, double w) {
		Indices ids;
		for (const Point2 &p : loop)
			ids.push_back (solid.Add (place (p[0], p[1], w)));
		return ids;
	};
	const Indices front = addLoop (frontLoop, 0.0), back = addLoop (backLoop, wall.thickness);

	Face frontFace {{frontLoop}, {front}}, backFace {{backLoop}, {back}};
	std::vector<Face> sunkFaces (wall.fields.size ()), ringFaces;
	for (const Loop &ring : wall.outerRings)
		ringFaces.push_back ({{ring}, {addLoop (ring, 0.0)}});
	for (std::size_t b = 0; b < bays.size (); ++b)
	{
		const double axis = bays[b].axis;
		const std::vector<Indices> rings =
		    AddStages (solid, bays[b], false, [&] (double u, double z, double w) { return place (axis + u, z, w); });
		AppendBay (solid, rings, bands (bays[b]));
		Face &pane = fieldOf[b] < sunkFaces.size () ? sunkFaces[fieldOf[b]] : ringOf[b] < ringFaces.size () ? ringFaces[ringOf[b]] : frontFace;
		pane.loops.push_back (frontHoles[b]);
		backFace.loops.push_back (backHoles[b]);
		pane.ids.push_back (rings.front ());
		backFace.ids.push_back (rings.back ());
	}
	// La bande d'un oculus se deroule de facette en facette, U suivant la profondeur, depuis son point le plus bas.
	for (std::size_t o = bays.size (); o < frontHoles.size (); ++o)
	{
		const Loop &hole = frontHoles[o];
		const Indices near = addLoop (hole, 0.0), far = addLoop (hole, wall.thickness);
		const std::size_t n = hole.size (), lowest = 3 * n / 4;
		for (std::size_t k = 0; k < n; ++k)
		{
			const std::size_t i = (lowest + k) % n, j = (i + 1) % n;
			solid.Band ({near[j], near[i]}, {far[j], far[i]}, false);
			const Point3 &a = solid.positions[near[i]];
			const Point3 along = Minus (solid.positions[near[j]], a);
			const double chord = std::sqrt (along[0] * along[0] + along[1] * along[1] + along[2] * along[2]);
			solid.Unfold (AffineUv {a, {0.0, -static_cast<double> (k) * chord}, inward, {-along[0] / chord, -along[1] / chord, -along[2] / chord}});
		}
		Face &pane = ringOf[o] < ringFaces.size () ? ringFaces[ringOf[o]] : frontFace;
		pane.loops.push_back (hole);
		backFace.loops.push_back (hole);
		pane.ids.push_back (near);
		backFace.ids.push_back (far);
	}
	solid.Mark (WallFace::Bay);
	// Tranches des champs, une surface par arete : la matiere est a droite d'un contour direct.
	for (std::size_t k = 0; k < wall.fields.size (); ++k)
	{
		Loop rim = wall.fields[k].outline;
		if (Area (rim) < 0.0)
			std::reverse (rim.begin (), rim.end ());
		const Indices near = addLoop (rim, 0.0), far = addLoop (rim, wall.fields[k].depth);
		for (std::size_t i = 0; i < rim.size (); ++i)
		{
			const std::size_t j = (i + 1) % rim.size ();
			solid.Band ({near[j], near[i]}, {far[j], far[i]}, false);
			const double du = rim[j][0] - rim[i][0], dz = rim[j][1] - rim[i][1], length = std::hypot (du, dz);
			solid.Unfold (PlaneUv {{-dz / length * across[0], -dz / length * across[1], du / length}});
		}
		frontFace.loops.push_back (rim);
		frontFace.ids.push_back (near);
		sunkFaces[k].loops.insert (sunkFaces[k].loops.begin (), rim);
		sunkFaces[k].ids.insert (sunkFaces[k].ids.begin (), far);
	}
	solid.Mark (WallFace::Edge);
	for (const Face &ring : ringFaces)
	{
		frontFace.loops.push_back (ring.loops.front ());
		frontFace.ids.push_back (ring.ids.front ());
	}
	const auto adder = [&] (double w) { return [&solid, &place, w] (const Point2 &p) { return solid.Add (place (p[0], p[1], w)); }; };
	const SplitFace outer = Split (std::move (frontFace), wall.outerInset, "exterieur", adder (0.0));
	const SplitFace inner = Split (std::move (backFace), wall.innerBeyond, "interieur", adder (wall.thickness));
	const auto cover = [&] (const Face &part, bool isOuter, WallFace role) {
		std::vector<Triangle> face = Triangulate (part.loops, part.ids);
		if (isOuter)
			Reverse (face);
		solid.Append (face);
		solid.Mark (role);
		solid.Unfold (PlaneUv {isOuter ? outward : inward});
	};
	cover (outer.near, true, WallFace::Outer);
	for (const Face &sunk : sunkFaces)
		cover (sunk, true, WallFace::Outer);
	if (outer.far)
		cover (*outer.far, true, WallFace::OuterInset);
	for (const Face &ring : ringFaces)
		cover (ring, true, WallFace::OuterInset);
	cover (inner.near, false, WallFace::Inner);
	if (inner.far)
		cover (*inner.far, false, WallFace::InnerBeyond);

	// Bords du contour, du sommet qui termine le pied au sommet 0.
	// Arete du pied qui precede chaque baie au pied, puis derniere arete du pied : son rang dans le contour.
	std::vector<std::size_t> footEdges = {0};
	for (const std::vector<Loop> &lines : doorLines)
		footEdges.push_back (footEdges.back () + lines.front ().size ());
	const std::size_t footEnd = 1 + footEdges.back ();
	const auto side = [&] (std::size_t e) {
		const std::size_t j = (e + 1) % front.size ();
		const EdgePoint *onFront = outer.On (e), *onBack = inner.On (e);
		solid.Side (front[e], front[j], back[j], back[e], onFront ? &onFront->id : nullptr, onBack ? &onBack->id : nullptr);
		// Contour direct : le dehors est a droite de l'arete.
		const double du = frontLoop[j][0] - frontLoop[e][0], dz = frontLoop[j][1] - frontLoop[e][1];
		solid.Unfold (PlaneUv {SideNormal (Minus (solid.positions[front[j]], solid.positions[front[e]]),
		                                   Minus (solid.positions[back[e]], solid.positions[front[e]]),
		                                   {dz * across[0], dz * across[1], -du})});
	};
	for (std::size_t e = footEnd; e < front.size (); ++e)
		side (e);
	if (doors.empty ())
		side (0);
	solid.Mark (WallFace::Edge);
	if (doors.empty ())
		return solid.Take (faces, uv);

	// Lignes des baies au pied : les parements portent la premiere et la derniere.
	std::vector<std::vector<Indices>> lines (doors.size ());
	for (std::size_t d = 0; d < doors.size (); ++d)
	{
		for (std::size_t s = 0; s < doorLines[d].size (); ++s)
		{
			if (s == 0 || s + 1 == doorLines[d].size ())
			{
				const Indices &loop = s == 0 ? front : back;
				lines[d].emplace_back (loop.begin () + 1 + static_cast<std::ptrdiff_t> (footEdges[d]), loop.begin () + 1 + static_cast<std::ptrdiff_t> (footEdges[d + 1]));
			}
			else
				lines[d].push_back (addLoop (doorLines[d][s], doors[d].stages[s].depth));
		}
		const std::vector<UvSurface> doorBands = bands (doors[d]);
		for (std::size_t s = 0; s + 1 < lines[d].size (); ++s)
		{
			solid.Band (lines[d][s], lines[d][s + 1], false);
			solid.Unfold (doorBands[s]);
		}
	}
	solid.Mark (WallFace::Bay);

	// Pied du mur de part et d'autre de chaque baie, dans le plan (u, w), sommets des
	// lignes de partage compris.
	Loop left = {{wall.outer[0][0], 0.0}}, right = {{wall.outer[1][0], 0.0}, {wall.inner[1][0], wall.thickness}};
	Indices leftIds = {front[0]}, rightIds = {front[footEnd], back[footEnd]};
	const auto addOnFoot = [] (Loop &loop, Indices &ids, const EdgePoint *point, double w) {
		if (point)
		{
			loop.push_back ({point->at[0], w});
			ids.push_back (point->id);
		}
	};
	// Jambage gauche de la baie d, du dehors au dedans ; jambage droit, du dedans au dehors.
	const auto addLeftJamb = [&] (Loop &loop, Indices &ids, std::size_t d) {
		for (std::size_t s = 0; s < lines[d].size (); ++s)
		{
			loop.push_back ({doorLines[d][s].front ()[0], doors[d].stages[s].depth});
			ids.push_back (lines[d][s].front ());
		}
	};
	const auto addRightJamb = [&] (Loop &loop, Indices &ids, std::size_t d) {
		for (std::size_t s = lines[d].size (); s-- > 0;)
		{
			loop.push_back ({doorLines[d][s].back ()[0], doors[d].stages[s].depth});
			ids.push_back (lines[d][s].back ());
		}
	};
	addOnFoot (left, leftIds, outer.On (0), 0.0);
	addLeftJamb (left, leftIds, 0);
	addOnFoot (left, leftIds, inner.On (0), wall.thickness);
	addOnFoot (right, rightIds, inner.On (footEdges.back ()), wall.thickness);
	addRightJamb (right, rightIds, doors.size () - 1);
	addOnFoot (right, rightIds, outer.On (footEdges.back ()), 0.0);
	left.push_back ({wall.inner[0][0], wall.thickness});
	leftIds.push_back (back[0]);
	solid.Append (Triangulate ({left}, {leftIds}));
	for (std::size_t d = 1; d < doors.size (); ++d)
	{
		Loop between;
		Indices betweenIds;
		addRightJamb (between, betweenIds, d - 1);
		addOnFoot (between, betweenIds, outer.On (footEdges[d]), 0.0);
		addLeftJamb (between, betweenIds, d);
		addOnFoot (between, betweenIds, inner.On (footEdges[d]), wall.thickness);
		solid.Append (Triangulate ({between}, {betweenIds}));
	}
	solid.Append (Triangulate ({right}, {rightIds}));
	solid.Mark (WallFace::Edge);
	solid.Unfold (PlaneUv {{0.0, 0.0, -1.0}});
	return solid.Take (faces, uv);
}

std::unique_ptr<Mesh> ApseWallMesh (const ApseWall &wall, std::vector<WallFace> *faces, UvMap *uv)
{
	if (!(wall.innerRadius > 0.0) || !(wall.outerRadius > wall.innerRadius) || !std::isfinite (wall.outerRadius))
		Refuse ("rayons de l'abside mal definis");
	if (!(wall.top > wall.foot) || !std::isfinite (wall.top) || !std::isfinite (wall.foot) || !std::isfinite (wall.centerX) || !std::isfinite (wall.centerY))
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
		return Point3 {wall.centerX + r * std::cos (theta), wall.centerY + r * std::sin (theta), z};
	};
	Solid solid;
	std::vector<std::vector<Indices>> rings;
	for (const ArchedBay &bay : bays)
	{
		rings.push_back (AddStages (solid, bay, true, [&] (double u, double z, double w) {
			const double r = wall.outerRadius - w;
			return place (bay.axis + std::asin (u / r), z, r);
		}));
		const double c = std::cos (bay.axis), s = std::sin (bay.axis);
		AppendBay (solid, rings.back (), BayBands (bay, place (bay.axis, bay.springing, wall.outerRadius), {-s, c, 0.0}, {-c, -s, 0.0}));
	}
	solid.Mark (WallFace::Bay);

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
			if (!(s.sill - wall.foot >= kMinGap) || !(wall.top - bays[b].springing - ArchRise (s.halfWidth, bays[b].centerOffset) >= kMinGap))
				Refuse ("baie plus haute que le mur de l'abside, parement " + name);
			spans.push_back ({bays[b].axis - reach, bays[b].axis + reach});
			const int n = bays[b].archSegments;
			for (int c = 0; c <= n; ++c)
				cuts.push_back ({bays[b].axis + std::asin (ArchPoint (s.halfWidth, bays[b].centerOffset, n - c, n)[0] / r), false, b,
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
		solid.Mark (outer ? WallFace::Outer : WallFace::Inner);
		CylinderUv facing {wall.centerX, r, outer ? 1 : -1};
		facing.centerY = wall.centerY;
		solid.Unfold (facing);
		return edge;
	};
	const Edge front = buildFace (wall.outerRadius, true), back = buildFace (wall.innerRadius, false);
	classical::AppendZipper (front.bottom, front.at, back.bottom, back.at, false, solid.triangles);
	solid.Unfold (PlaneUv {{0.0, 0.0, -1.0}});
	classical::AppendZipper (front.top, front.at, back.top, back.at, true, solid.triangles);
	solid.Unfold (PlaneUv {{0.0, 0.0, 1.0}});
	solid.Band ({front.bottom.back (), front.top.back ()}, {back.bottom.back (), back.top.back ()}, false);
	solid.Band ({front.top.front (), front.bottom.front ()}, {back.top.front (), back.bottom.front ()}, false);
	solid.Mark (WallFace::Edge);
	solid.Unfold (PlaneUv {{-1.0, 0.0, 0.0}});
	return solid.Take (faces, uv);
}

} // namespace romanesque
} // namespace cgarchi
