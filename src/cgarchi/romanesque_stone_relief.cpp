#include <cgarchi/romanesque_stone_relief.h>

#include <algorithm>
#include <any>
#include <array>
#include <cmath>
#include <functional>
#include <iomanip>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <cgarchi/classical_mesh.h>
#include <cgarchi/romanesque_relief_solid.h>
#include <cgarchi/romanesque_stones.h>
#include <cgarchi/shape_grammar_roman.h>

#include "contour_ops.h"
#include "mesh.h"

namespace cgarchi::shape_grammar
{

namespace
{

using romanesque::Matter;
using romanesque::Stone;
using romanesque::StoneBond;
using romanesque::WallFace;
using namespace relief_detail;
using Contours = std::vector<ExtrudeContour>;

// Cotes en metres. PR-18 a PR-27.
constexpr double kLeastRelief = 0.015, kMostRelief = 0.030;
constexpr double kReliefMore = 0.001;       // hors des cotes rondes des autres pieces
constexpr double kReliefSpread = 0.004;     // selon le tirage de la pierre
constexpr double kEmbed = 0.030;
constexpr double kDressingMore = 0.002;     // des pierres d'encadrement et d'angle au-dela de `relief`
constexpr double kMostDetail = 0.040;
constexpr double kTurnedJoint = 0.001;      // de plus aux faces est et ouest : leurs lits ne sont pas dans ceux des autres
constexpr double kEdgeInset = 0.002;        // du contour, a un bord libre
constexpr double kCornerShort = 0.002;      // un parement prolonge a un angle saillant reste sous la face de l'autre
constexpr double kHiddenAt = 0.0045;        // section des pieces qui cachent, au-dela de `relief`
constexpr double kHiddenFrom = 0.005;       // et pres du mur : une piece qui en est ecartee ne cache pas
constexpr double kHiddenErosion = 0.010;
constexpr double kChamferDepth = 0.4142;    // du coin a l'arc, en rayons ; pan coupe tangent a l'arc
constexpr double kChamferLeg = 0.5858;
constexpr double kLeastButtress = 1.0;      // hauteur

constexpr double kFlat = 1e-6;              // ecart de normales de deux faces d'un meme plan
constexpr double kSamePlane = 2e-4;
constexpr double kWeld = 5e-4;              // fente entre deux faces voisines, comblee
constexpr double kInside = 1e-3;            // recul de la ligne ou se lit l'etendue d'un angle
constexpr double kBand = 0.010;             // recouvrement d'une bande d'angle et du parement
constexpr double kStraight = 4e-4;          // fleche admise en simplifiant un contour coupe
constexpr double kShort = 1e-3;             // rien de plus petit n'est pose, si fin que soit le detail
constexpr double kLip = 0.001;              // demi-largeur d'une languette, retiree d'une pierre qui ne peut etre construite avec elle
constexpr double kSameArea = 1e-6;          // une pierre dont un bord ne retire pas plus est entiere : un coin de 1,4 mm
constexpr double kFoldSagitta = 0.002;      // d'une facette de cylindre
constexpr double kFoldLeast = 0.040;        // largeur de la derniere facette
constexpr double kFoldSnap = 0.001;         // moins que `kEdgeInset` : une pierre n'entre pas dans une baie
constexpr double kThin = 5e-5;              // plus petite hauteur d'un triangle

[[noreturn]] void Refuse (const std::string &motif) { throw std::invalid_argument ("Relief des pierres : " + motif); }

// --- contours ---

Contours Union (const Contours &a) { return unionContours (a, {}); }
Contours Offset (const Contours &a, double by) { return offsetContours (a, static_cast<float> (by), StrokeJoin::Miter, 2.0f); }

ExtrudeContour ContourOf (const std::vector<Point2> &polygon)
{
	ExtrudeContour contour;
	for (const Point2 &p : polygon)
		contour.pts.push_back (Vector2f (static_cast<float> (p[0]), static_cast<float> (p[1])));
	return contour;
}

std::vector<Point2> PolygonOf (const ExtrudeContour &contour)
{
	std::vector<Point2> polygon;
	for (const Vector2f &p : contour.pts)
		polygon.push_back ({p.x, p.y});
	return polygon;
}

struct Box
{
	double x0 = 1e300, x1 = -1e300, y0 = 1e300, y1 = -1e300;

	void Add (double x, double y)
	{
		x0 = std::min (x0, x);
		x1 = std::max (x1, x);
		y0 = std::min (y0, y);
		y1 = std::max (y1, y);
	}
	bool Meets (const Box &b) const { return x0 <= b.x1 && b.x0 <= x1 && y0 <= b.y1 && b.y0 <= y1; }
	std::vector<Point2> Corners () const { return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}; }
};

Box BoxOf (const std::vector<Point2> &polygon)
{
	Box box;
	for (const Point2 &p : polygon)
		box.Add (p[0], p[1]);
	return box;
}

// Region du plan, rendue par contour_ops : aretes consultees pierre par pierre.
class Region
{
public:
	Region () = default;
	explicit Region (Contours contours) : m_contours (std::move (contours))
	{
		for (const ExtrudeContour &c : m_contours)
			for (std::size_t i = 0; i < c.pts.size (); ++i)
			{
				const Vector2f &a = c.pts[i], &b = c.pts[(i + 1) % c.pts.size ()];
				Edge edge {{a.x, a.y}, {b.x, b.y}, {}};
				edge.box.Add (a.x, a.y);
				edge.box.Add (b.x, b.y);
				m_edges.push_back (edge);
			}
	}

	const Contours &Outline () const { return m_contours; }

	// Vrai si la boite d'une arete rencontre `box` : sinon, `box` est tout entier dedans, ou tout entier dehors.
	bool EdgeNear (const Box &box) const
	{
		return std::any_of (m_edges.begin (), m_edges.end (), [&box] (const Edge &e) { return e.box.Meets (box); });
	}

	bool Contains (const Point2 &p) const
	{
		bool in = false;
		for (const Edge &e : m_edges)
			if ((e.a[1] > p[1]) != (e.b[1] > p[1]) && p[0] < e.a[0] + (p[1] - e.a[1]) / (e.b[1] - e.a[1]) * (e.b[0] - e.a[0]))
				in = !in;
		return in;
	}

	// Intervalles de y que la region occupe sur la droite x = `at`.
	std::vector<Point2> Along (double at) const
	{
		std::vector<double> cuts;
		for (const Edge &e : m_edges)
			if ((e.a[0] > at) != (e.b[0] > at))
				cuts.push_back (e.a[1] + (at - e.a[0]) / (e.b[0] - e.a[0]) * (e.b[1] - e.a[1]));
		std::sort (cuts.begin (), cuts.end ());
		std::vector<Point2> spans;
		for (std::size_t i = 0; i + 1 < cuts.size (); i += 2)
			spans.push_back ({cuts[i], cuts[i + 1]});
		return spans;
	}

private:
	struct Edge
	{
		Point2 a, b;
		Box    box;
	};
	Contours          m_contours;
	std::vector<Edge> m_edges;
};

double Apart (const Point2 &a, const Point2 &b) { return std::hypot (b[0] - a[0], b[1] - a[1]); }

// Distance de `p` a la droite a b.
double Off (const Point2 &p, const Point2 &a, const Point2 &b)
{
	return std::fabs ((b[0] - a[0]) * (p[1] - a[1]) - (b[1] - a[1]) * (p[0] - a[0])) / std::max (Apart (a, b), 1e-12);
}

bool Within (const std::vector<Point2> &polygon, const Point2 &q)
{
	bool in = false;
	for (std::size_t i = 0; i < polygon.size (); ++i)
	{
		const Point2 &a = polygon[i], &b = polygon[(i + 1) % polygon.size ()];
		if ((a[1] > q[1]) != (b[1] > q[1]) && q[0] < a[0] + (q[1] - a[1]) / (b[1] - a[1]) * (b[0] - a[0]))
			in = !in;
	}
	return in;
}

// Contour ferme dont chaque sommet omis est a moins de `kStraight` de la ligne gardee (Douglas-Peucker entre deux
// sommets extremes), et sans arete de moins de `kShort`.
std::vector<Point2> Simplified (std::vector<Point2> polygon)
{
	std::rotate (polygon.begin (), std::min_element (polygon.begin (), polygon.end ()), polygon.end ());
	const std::size_t n = polygon.size ();
	std::size_t far = 0;
	for (std::size_t i = 0; i < n; ++i)
		if (Apart (polygon[0], polygon[i]) > Apart (polygon[0], polygon[far]))
			far = i;
	polygon.push_back (polygon.front ());
	std::vector<bool> kept (n + 1, false);
	kept[0] = kept[far] = kept[n] = true;
	std::vector<std::array<std::size_t, 2>> open = {{0, far}, {far, n}};
	while (!open.empty ())
	{
		const auto [i, j] = open.back ();
		open.pop_back ();
		std::size_t most = i;
		double off = kStraight;
		for (std::size_t k = i + 1; k < j; ++k)
			if (const double d = Off (polygon[k], polygon[i], polygon[j]); d > off)
			{
				off = d;
				most = k;
			}
		if (most == i)
			continue;
		kept[most] = true;
		open.push_back ({i, most});
		open.push_back ({most, j});
	}
	std::vector<Point2> out;
	for (std::size_t i = 0; i < n; ++i)
		if (kept[i] && (out.empty () || Apart (out.back (), polygon[i]) > kShort))
			out.push_back (polygon[i]);
	while (out.size () > 3 && Apart (out.back (), out.front ()) <= kShort)
		out.pop_back ();
	return out;
}

// Aire signee, comptee d'un sommet : loin de l'origine, celle de contour_ops, en `float`, se trompe d'un centimetre carre.
double Area (const std::vector<Point2> &polygon)
{
	const Point2 &o = polygon.front ();
	double area = 0.0;
	for (std::size_t i = 1; i + 1 < polygon.size (); ++i)
		area += (polygon[i][0] - o[0]) * (polygon[i + 1][1] - o[1]) - (polygon[i][1] - o[1]) * (polygon[i + 1][0] - o[0]);
	return area / 2.0;
}

bool IsSimple (const std::vector<Point2> &polygon)
{
	const auto side = [] (const Point2 &a, const Point2 &b, const Point2 &c) { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };
	const std::size_t n = polygon.size ();
	for (std::size_t i = 0; i < n; ++i)
		for (std::size_t j = i + 2; j < n; ++j)
		{
			if (i == 0 && j == n - 1)
				continue;
			const Point2 &a = polygon[i], &b = polygon[i + 1], &c = polygon[j], &d = polygon[(j + 1) % n];
			if (side (a, b, c) * side (a, b, d) <= 0.0 && side (c, d, a) * side (c, d, b) <= 0.0)
				return false;
		}
	return true;
}

// Contour rentre de `by`, sommet pour sommet ; vide si une arete s'y retourne ou s'il se croise.
std::vector<Point2> Inset (const std::vector<Point2> &polygon, double by)
{
	const std::size_t n = polygon.size ();
	const auto along = [&] (std::size_t i) {
		const Point2 &a = polygon[i], &b = polygon[(i + 1) % n];
		const double length = Apart (a, b);
		return Point2 {(b[0] - a[0]) / length, (b[1] - a[1]) / length};
	};
	std::vector<Point2> out;
	for (std::size_t i = 0; i < n; ++i)
	{
		const Point2 before = along ((i + n - 1) % n), after = along (i);
		const double open = 1.0 + before[0] * after[0] + before[1] * after[1];
		if (open < 1e-3)
			return {};
		out.push_back ({polygon[i][0] - by * (before[1] + after[1]) / open, polygon[i][1] + by * (before[0] + after[0]) / open});
	}
	for (std::size_t i = 0; i < n; ++i)
	{
		const Point2 d = along (i), &a = out[i], &b = out[(i + 1) % n];
		if ((b[0] - a[0]) * d[0] + (b[1] - a[1]) * d[1] < kShort)
			return {};
	}
	return IsSimple (out) ? out : std::vector<Point2> {};
}

// --- pieces ---

struct Part
{
	const MeshPart       *source = nullptr;
	const RomanPiece     *piece = nullptr;   // nul si l'etiquette est d'une autre bibliotheque
	std::vector<Point3>   points;
	std::vector<Triangle> faces;
	Point3 lo {1e300, 1e300, 1e300}, hi {-1e300, -1e300, -1e300};

	bool IsRelief () const { return source->terminal.rfind ("relief.", 0) == 0; }
};

// Piece `source`, ses sommets avances de `lift` fois leur direction d'avance.
Part PartOf (const MeshSink &sink, const MeshPart &source, double lift)
{
	Part part;
	part.source = &source;
	part.piece = std::any_cast<RomanPiece> (&source.tag);
	if (part.piece)
	{
		const RomanPiece &piece = *part.piece;
		if (piece.matters.size () != source.faceCount || piece.uv.ofFace.size () != source.faceCount)
			Refuse (source.terminal + " : une matiere et une surface par face attendues");
		if ((!piece.roles.empty () && piece.roles.size () != source.faceCount) || (!piece.lift.empty () && piece.lift.size () != source.vertexCount))
			Refuse (source.terminal + " : un role par face et une avance par sommet attendus");
	}
	const bool advanced = part.piece && !part.piece->lift.empty ();
	for (std::size_t i = 0; i < source.vertexCount; ++i)
	{
		const std::size_t v = 3 * (source.firstVertex + i);
		Point3 p = {sink.Vertices ()[v], sink.Vertices ()[v + 1], sink.Vertices ()[v + 2]};
		if (advanced)
			p = p + lift * part.piece->lift[i];
		part.points.push_back (p);
		for (std::size_t k = 0; k < 3; ++k)
		{
			part.lo[k] = std::min (part.lo[k], p[k]);
			part.hi[k] = std::max (part.hi[k], p[k]);
		}
	}
	for (std::size_t f = source.firstFace; f < std::size_t {source.firstFace} + source.faceCount; ++f)
		part.faces.push_back ({sink.Faces ()[3 * f] - source.firstVertex, sink.Faces ()[3 * f + 1] - source.firstVertex, sink.Faces ()[3 * f + 2] - source.firstVertex});
	return part;
}

// Contours de la coupe de `part` par le plan n.p = limit, tous de meme sens autour de la matiere.
std::vector<std::vector<Point3>> SectionOf (const Part &part, const Point3 &n, double limit)
{
	double least = -limit, most = -limit;
	for (std::size_t k = 0; k < 3; ++k)
	{
		least += std::min (n[k] * part.lo[k], n[k] * part.hi[k]);
		most += std::max (n[k] * part.lo[k], n[k] * part.hi[k]);
	}
	if (least > 0.0 || most < 0.0)
		return {};
	std::vector<double> side;
	for (const Point3 &p : part.points)
		side.push_back (Dot (n, p) - limit);
	using Key = std::pair<unsigned, unsigned>;
	std::map<Key, Key> next;   // d'une arete coupee a la suivante
	for (const Triangle &t : part.faces)
	{
		const int inside = (side[t[0]] < 0.0) + (side[t[1]] < 0.0) + (side[t[2]] < 0.0);
		if (inside == 0 || inside == 3)
			continue;
		unsigned k = 0;   // le sommet seul de son cote
		while ((side[t[k]] < 0.0) != (inside == 1))
			++k;
		const Key ab = std::minmax (t[k], t[(k + 1) % 3]), ca = std::minmax (t[(k + 2) % 3], t[k]);
		if (inside == 1)
			next[ca] = ab;
		else
			next[ab] = ca;
	}
	std::vector<std::vector<Point3>> loops;
	while (!next.empty ())
	{
		std::vector<Point3> loop;
		for (auto it = next.begin (); it != next.end ();)
		{
			const Key key = it->second;
			const double t = side[key.first] / (side[key.first] - side[key.second]);
			loop.push_back (part.points[key.first] + t * (part.points[key.second] - part.points[key.first]));
			next.erase (it);
			it = next.find (key);
		}
		if (loop.size () >= 3)
			loops.push_back (std::move (loop));
	}
	return loops;
}

// --- parements ---

// Coordonnees d'un parement : (u, z, d), u de l'image, z la hauteur, d la saillie.
struct Sheet
{
	Matter matter = Matter::Rubble;
	Point3 normal {}, right {};      // plan
	double offset = 0.0;
	bool   round = false;            // cylindre : u = angle x rayon
	romanesque::CylinderUv cylinder;
	std::vector<double>    folds;    // u des aretes de facettes

	std::vector<std::array<Point2, 3>> faces;   // (u, z)
	std::vector<double> foldsOfWall, foldsOfCrown;
	std::vector<std::size_t> walls;  // rangs des pieces dont viennent `faces`
	Point2 origin {};                // des regions, dont les contours sont en `float`
	Box    box;                      // dans ce repere, comme tout ce qui suit
	Region whole;                    // faces reunies
	Region core;                     // sans la marge des bords
	Region laid;                     // avec les bandes d'angle
	Region hidden;
};

Sheet &SheetFor (std::vector<Sheet> &sheets, const Sheet &wanted)
{
	const auto same = [&wanted] (const Sheet &s) {
		if (s.matter != wanted.matter || s.round != wanted.round)
			return false;
		if (s.round)
			return std::hypot (s.cylinder.centerX - wanted.cylinder.centerX, s.cylinder.centerY - wanted.cylinder.centerY) < kSamePlane &&
			       std::fabs (s.cylinder.radius - wanted.cylinder.radius) < kSamePlane;
		return Length (s.normal - wanted.normal) < kFlat && std::fabs (s.offset - wanted.offset) < kSamePlane;
	};
	const auto found = std::find_if (sheets.begin (), sheets.end (), same);
	if (found != sheets.end ())
		return *found;
	sheets.push_back (wanted);
	return sheets.back ();
}

// Range dans `sheets` les faces de `part`, de rang `index`, qui recoivent un relief. PR-23.
void FindFaces (const Part &part, std::size_t index, std::vector<Sheet> &sheets)
{
	if (!part.piece || part.IsRelief ())
		return;
	const RomanPiece &piece = *part.piece;
	const bool buttress = part.source->terminal == "roman.boite" && part.hi[2] - part.lo[2] >= kLeastButtress;
	// Une colonne ou un arc de pierre taillee n'est pas appareille : chaque piece est une pierre.
	const bool dressed = !piece.roles.empty () || part.source->terminal == "roman.couronnement";
	for (std::size_t f = 0; f < part.faces.size (); ++f)
	{
		std::array<Point3, 3> p;
		for (std::size_t k = 0; k < 3; ++k)
			p[k] = part.points[part.faces[f][k]];
		const Point3 cross = Cross (p[1] - p[0], p[2] - p[0]);
		if (!(Length (cross) > 1e-9))
			continue;
		const romanesque::UvSurface &surface = piece.uv.surfaces.at (piece.uv.ofFace[f]);
		const WallFace role = piece.roles.empty () ? WallFace::Outer : piece.roles[f];
		Sheet wanted;
		wanted.matter = piece.matters[f];
		const bool stone = wanted.matter == Matter::Rubble || (dressed && wanted.matter == Matter::CutStone);
		const auto *cylinder = std::get_if<romanesque::CylinderUv> (&surface);
		if (cylinder && stone && cylinder->side == 1 && cylinder->alongSlope == 1.0 && role == WallFace::Outer)
		{
			wanted.round = true;
			wanted.cylinder = *cylinder;
		}
		else if (std::holds_alternative<romanesque::PlaneUv> (surface))
		{
			const bool wall = stone && !piece.roles.empty () && role != WallFace::Inner && role != WallFace::Bay;
			if (!wall && !(buttress && wanted.matter == Matter::CutStone))
				continue;
			const Point3 n = Unit (cross);
			if (std::fabs (n[2]) > kFlat)
				continue;
			wanted.normal = Unit ({n[0], n[1], 0.0});
			wanted.right = {-wanted.normal[1], wanted.normal[0], 0.0};
			wanted.offset = Dot (wanted.normal, p[0]);
		}
		else
			continue;
		Sheet &sheet = SheetFor (sheets, wanted);
		if (sheet.walls.empty () || sheet.walls.back () != index)
			sheet.walls.push_back (index);
		std::array<Point2, 3> at;
		if (sheet.round)
		{
			at = romanesque::DevelopUv (sheet.cylinder, p);
			for (Point2 &q : at)
			{
				q[1] = -q[1];
				(piece.roles.empty () ? sheet.foldsOfCrown : sheet.foldsOfWall).push_back (q[0]);
			}
		}
		else
			for (std::size_t k = 0; k < 3; ++k)
				at[k] = {Dot (sheet.right, p[k]), p[k][2]};
		sheet.faces.push_back (at);
	}
}

// Facettes : aretes du mur, espacees le plus possible sans que la fleche passe `kFoldSagitta`.
void PlaceFolds (Sheet &sheet)
{
	std::vector<double> &all = sheet.foldsOfWall.empty () ? sheet.foldsOfCrown : sheet.foldsOfWall;
	std::sort (all.begin (), all.end ());
	const double widest = std::sqrt (8.0 * sheet.cylinder.radius * kFoldSagitta);
	sheet.folds = {all.front ()};
	while (sheet.folds.back () < all.back () - 1e-5)
	{
		const double from = sheet.folds.back ();
		const auto beyond = std::upper_bound (all.begin (), all.end (), from + widest);
		const double reach = *(beyond - 1);
		sheet.folds.push_back (reach > from + 1e-5 ? reach : *beyond);
	}
	if (sheet.folds.size () > 2 && sheet.folds.back () - sheet.folds[sheet.folds.size () - 2] < kFoldLeast)
		sheet.folds.erase (sheet.folds.end () - 2);
}

void PlaceRegion (Sheet &sheet)
{
	Box box;
	for (const std::array<Point2, 3> &t : sheet.faces)
		for (const Point2 &p : t)
			box.Add (p[0], p[1]);
	sheet.origin = {box.x0, box.y0};
	Contours faces;
	for (std::array<Point2, 3> t : sheet.faces)
	{
		if ((t[1][0] - t[0][0]) * (t[2][1] - t[0][1]) - (t[1][1] - t[0][1]) * (t[2][0] - t[0][0]) < 0.0)
			std::swap (t[1], t[2]);
		std::vector<Point2> local;
		for (const Point2 &p : t)
			local.push_back ({p[0] - sheet.origin[0], p[1] - sheet.origin[1]});
		faces.push_back (ContourOf (local));
	}
	const Contours wide = Offset (Union (faces), kWeld);
	sheet.whole = Region (Offset (wide, -kWeld));
	sheet.core = Region (Offset (wide, -kWeld - kEdgeInset));
}

// Bandes dont les parements `a` et `b`, plans et d'equerre, se prolongent a un angle saillant.
void JoinCorner (const Sheet &a, const Sheet &b, double reach, Contours &onA, Contours &onB)
{
	if (a.round || b.round || std::fabs (Dot (a.normal, b.normal)) > kFlat)
		return;
	// Cote ou `b` borne `a`, et l'inverse.
	const double sa = Dot (b.normal, a.right), sb = Dot (a.normal, b.right);
	const double ua = sa * b.offset - a.origin[0], ub = sb * a.offset - b.origin[0];
	const double overlap = b.origin[1] - a.origin[1];
	for (const Point2 &s : a.whole.Along (ua - sa * kInside))
		for (const Point2 &t : b.whole.Along (ub - sb * kInside))
		{
			const double z0 = std::max (s[0], t[0] + overlap) + kEdgeInset, z1 = std::min (s[1], t[1] + overlap) - kEdgeInset;
			if (z1 - z0 < 2.0 * kBand)
				continue;
			const auto band = [&] (double u, double side, double low) {
				Box box;
				box.Add (u - side * kBand, z0 - low);
				box.Add (u + side * reach, z1 - low);
				return ContourOf (box.Corners ());
			};
			onA.push_back (band (ua, sa, 0.0));
			onB.push_back (band (ub, sb, overlap));
		}
}

// Retire des bandes de `a` ce que couvre `b`, d'une autre matiere dans le meme plan : l'angle y est plein.
void ClearBands (const Sheet &a, const Sheet &b, Contours &bands)
{
	if (bands.empty () || a.round || b.round || Length (a.normal - b.normal) > kFlat || std::fabs (a.offset - b.offset) > kSamePlane)
		return;
	Contours cover = b.whole.Outline ();
	const Vector2f shift (static_cast<float> (b.origin[0] - a.origin[0]), static_cast<float> (b.origin[1] - a.origin[1]));
	for (ExtrudeContour &c : cover)
		for (Vector2f &p : c.pts)
			p = Vector2f (p.x + shift.x, p.y + shift.y);
	bands = differenceContours (Union (bands), Offset (cover, kEdgeInset));
}

// Coupes des pieces de `parts` par le plan de normale `n` a la cote `limit` ; `at` donne (u, z), rendu dans le repere du parement.
Contours SectionsAt (const std::vector<const Part *> &parts, const Point3 &n, double limit, const Point2 &origin, const Box &within, const std::function<Point2 (const Point3 &)> &at)
{
	Contours loops;
	for (const Part *part : parts)
		for (const std::vector<Point3> &loop : SectionOf (*part, n, limit))
		{
			std::vector<Point2> polygon;
			for (const Point3 &p : loop)
			{
				const Point2 q = at (p);
				polygon.push_back ({q[0] - origin[0], q[1] - origin[1]});
			}
			if (BoxOf (polygon).Meets (within))
				loops.push_back (ContourOf (polygon));
		}
	return Union (loops);
}

// Ce que les pieces de `parts` ont de plein, a la fois a chacune des `depths` comptees du parement, dans `box`. Sur un
// cylindre, coupe facette par facette, un point garde son angle d'une profondeur a l'autre, comme dans une pierre.
Contours SolidAt (const Sheet &sheet, const Box &box, const std::vector<const Part *> &parts, const std::vector<double> &depths)
{
	if (!sheet.round)
	{
		const auto section = [&] (double depth) {
			return SectionsAt (parts, sheet.normal, sheet.offset + depth, sheet.origin, box, [&sheet] (const Point3 &p) { return Point2 {Dot (sheet.right, p), p[2]}; });
		};
		Contours all = section (depths.front ());
		for (std::size_t i = 1; i < depths.size (); ++i)
			all = intersectionContours (all, section (depths[i]));
		return all;
	}
	Contours solid;
	const Point3 axis = {sheet.cylinder.centerX, sheet.cylinder.centerY, 0.0};
	for (std::size_t i = 0; i + 1 < sheet.folds.size (); ++i)
	{
		const double u0 = sheet.folds[i], u1 = sheet.folds[i + 1], middle = (u0 + u1) / 2.0 / sheet.cylinder.radius, half = (u1 - u0) / 2.0 / sheet.cylinder.radius;
		const Point3 n = {std::cos (middle), std::sin (middle), 0.0}, along = {-n[1], n[0], 0.0};
		Box strip = box;
		strip.x0 = u0 - sheet.origin[0];
		strip.x1 = u1 - sheet.origin[0];
		Contours all = {ContourOf (strip.Corners ())};
		for (const double depth : depths)
		{
			const double r = sheet.cylinder.radius + depth, reach = r * std::sin (half);
			all = intersectionContours (all, SectionsAt (parts, n, Dot (n, axis) + r * std::cos (half), sheet.origin, strip, [&] (const Point3 &p) {
				return Point2 {(u0 + u1) / 2.0 + Dot (along, p - axis) / reach * (u1 - u0) / 2.0, p[2]};
			}));
		}
		solid.insert (solid.end (), all.begin (), all.end ());
	}
	return Offset (Offset (Union (solid), kWeld), -kWeld);
}

// Retire du contour d'un cylindre ce qui, a la profondeur du dos des pierres, donne dans une baie : le jambage est parallele
// a l'axe de la baie, le flanc d'une pierre au rayon. PR-22.
void ClearBays (Sheet &sheet, const std::vector<Part> &parts)
{
	std::vector<const Part *> walls;
	for (const std::size_t i : sheet.walls)
		walls.push_back (&parts[i]);
	Box box;
	for (const ExtrudeContour &c : sheet.whole.Outline ())
		for (const Vector2f &p : c.pts)
			box.Add (p.x, p.y);
	sheet.core = Region (intersectionContours (sheet.core.Outline (), Offset (SolidAt (sheet, box, walls, {-kEmbed}), -kEdgeInset)));
}

// Partie du parement que cachent les pieces : pleines a la fois pres du mur et au-dela des pierres.
Contours HiddenOf (const Sheet &sheet, const std::vector<Part> &parts, double relief)
{
	std::vector<const Part *> hiding;
	for (const Part &part : parts)
		if (!part.IsRelief ())
			hiding.push_back (&part);
	return SolidAt (sheet, sheet.box, hiding, {kHiddenFrom, relief + kHiddenAt});
}

// --- pierres ---

// Face d'une pierre, en sens direct vue de dehors : dos, dessus, ou flanc d'une arete du contour.
struct StoneFace
{
	enum class Kind { Back, Top, Side } kind = Kind::Back;
	std::vector<unsigned> loop;
	Point2                along {};   // d'un flanc : direction de son arete en (u, z)

	// Dans le plan de la face, en sens direct ; la seconde coordonnee varie le long d'une arete de facette.
	Point2 At (const Point3 &p) const
	{
		if (kind == Kind::Side)
			return {along[0] * p[0] + along[1] * p[1], p[2]};
		return {kind == Kind::Back ? -p[0] : p[0], p[1]};
	}
};

// Pierre en cours de pliage : ses faces sont coupees avant d'etre triangulees, et n'ont de sommets que sur leur contour.
class FoldedStone
{
public:
	// Contour `base` en (u, z), de d = -kEmbed a d = `top` ; `upper` : contour du dessus, sommet pour sommet.
	FoldedStone (const std::vector<Point2> &base, const std::vector<Point2> &upper, double top)
	{
		const unsigned n = static_cast<unsigned> (base.size ());
		StoneFace back, over;
		over.kind = StoneFace::Kind::Top;
		for (unsigned i = 0; i < n; ++i)
		{
			m_points.push_back ({base[i][0], base[i][1], -kEmbed});
			back.loop.push_back (n - 1 - i);
			over.loop.push_back (n + i);
		}
		for (const Point2 &p : upper)
			m_points.push_back ({p[0], p[1], top});
		m_faces = {back, over};
		for (unsigned i = 0; i < n; ++i)
		{
			const unsigned j = (i + 1) % n;
			const double length = Apart (base[i], base[j]);
			m_faces.push_back ({StoneFace::Kind::Side, {i, j, n + j, n + i}, {(base[j][0] - base[i][0]) / length, (base[j][1] - base[i][1]) / length}});
		}
	}

	// Coupe les faces a l'arete `fold` ; un sommet a moins de `snap` y est ramene. Deux faces voisines ont le meme point de
	// coupe. Faux si une face ne se partage pas.
	bool Fold (double fold, double snap)
	{
		for (Point3 &p : m_points)
			if (std::fabs (p[0] - fold) < snap)
				p[0] = fold;
		std::map<std::pair<unsigned, unsigned>, unsigned> cuts;
		std::vector<StoneFace> done;
		for (StoneFace &face : m_faces)
		{
			std::vector<unsigned> loop;
			for (std::size_t i = 0; i < face.loop.size (); ++i)
			{
				const unsigned a = face.loop[i], b = face.loop[(i + 1) % face.loop.size ()];
				loop.push_back (a);
				if (Side (a, fold) * Side (b, fold) >= 0)
					continue;
				const std::pair<unsigned, unsigned> key = std::minmax (a, b);
				const auto [it, added] = cuts.emplace (key, static_cast<unsigned> (m_points.size ()));
				if (added)
				{
					const Point3 p = m_points[key.first], q = m_points[key.second];
					Point3 on = p + ((fold - p[0]) / (q[0] - p[0])) * (q - p);
					on[0] = fold;
					m_points.push_back (on);
				}
				loop.push_back (it->second);
			}
			face.loop = std::move (loop);
			if (!Split (std::move (face), fold, done))
				return false;
		}
		m_faces = std::move (done);
		return true;
	}

	// Vide si une face n'a pas de triangulation.
	Solid Triangles () const
	{
		Solid s;
		s.points = m_points;
		for (const StoneFace &face : m_faces)
		{
			const std::vector<Triangle> triangles = TriangulationOf (Flat (face));
			if (triangles.empty ())
				return {};
			for (const Triangle &t : triangles)
				s.faces.push_back ({face.loop[t[0]], face.loop[t[1]], face.loop[t[2]]});
		}
		return s;
	}

private:
	int Side (unsigned v, double fold) const { return (m_points[v][0] > fold) - (m_points[v][0] < fold); }

	std::vector<Point2> Flat (const StoneFace &face) const
	{
		std::vector<Point2> polygon;
		for (const unsigned v : face.loop)
			polygon.push_back (face.At (m_points[v]));
		return polygon;
	}

	// Partage `face` le long de l'arete, dont les points sont deja sur son contour, jusqu'a ce que chaque part soit d'un cote.
	bool Split (StoneFace face, double fold, std::vector<StoneFace> &done) const
	{
		bool before = false, after = false;
		std::vector<std::size_t> on;
		for (std::size_t i = 0; i < face.loop.size (); ++i)
		{
			const int side = Side (face.loop[i], fold);
			before = before || side < 0;
			after = after || side > 0;
			if (side == 0)
				on.push_back (i);
		}
		if (!before || !after)
		{
			done.push_back (std::move (face));
			return true;
		}
		const std::vector<Point2> polygon = Flat (face);
		std::sort (on.begin (), on.end (), [&polygon] (std::size_t a, std::size_t b) { return polygon[a][1] < polygon[b][1]; });
		for (std::size_t k = 0; k + 1 < on.size (); ++k)
		{
			const auto [i, j] = std::minmax (on[k], on[k + 1]);
			if (j - i == 1 || j - i == face.loop.size () - 1)
				continue;
			if (!Within (polygon, {(polygon[i][0] + polygon[j][0]) / 2.0, (polygon[i][1] + polygon[j][1]) / 2.0}))
				continue;
			StoneFace one = face, two = face;
			one.loop.assign (face.loop.begin () + static_cast<std::ptrdiff_t> (i), face.loop.begin () + static_cast<std::ptrdiff_t> (j) + 1);
			two.loop.assign (face.loop.begin () + static_cast<std::ptrdiff_t> (j), face.loop.end ());
			two.loop.insert (two.loop.end (), face.loop.begin (), face.loop.begin () + static_cast<std::ptrdiff_t> (i) + 1);
			return Split (std::move (one), fold, done) && Split (std::move (two), fold, done);
		}
		return false;
	}

	std::vector<Point3>    m_points;   // (u, z, d)
	std::vector<StoneFace> m_faces;
};

// Passe `s` des coordonnees du parement a celles de l'edifice.
void Place (Solid &s, const Sheet &sheet)
{
	for (Point3 &p : s.points)
	{
		if (!sheet.round)
		{
			const double u = p[0], z = p[1];
			p = u * sheet.right + (sheet.offset + p[2]) * sheet.normal;
			p[2] = z;
			continue;
		}
		const auto beyond = std::upper_bound (sheet.folds.begin () + 1, sheet.folds.end () - 1, p[0]);
		const double u0 = *(beyond - 1), u1 = *beyond, t = (p[0] - u0) / (u1 - u0), r = sheet.cylinder.radius + p[2];
		const double a = u0 / sheet.cylinder.radius, b = u1 / sheet.cylinder.radius;
		p = {sheet.cylinder.centerX + r * ((1.0 - t) * std::cos (a) + t * std::cos (b)),
		     sheet.cylinder.centerY + r * ((1.0 - t) * std::sin (a) + t * std::sin (b)), p[1]};
	}
}

// Appareil dont les moities trop minces au detail sont reunies.
StoneBond MergedBond (StoneBond bond, double joint, double batter, double detail, std::size_t &merged)
{
	const auto thin = [&] (const Stone &s) { return s.y1 - s.y0 - joint - 2.0 * batter < detail - 1e-9; };
	std::vector<Stone> stones;
	for (std::size_t i = 0; i < bond.stones.size (); ++i)
	{
		Stone s = bond.stones[i];
		if (s.pair >= 0)
		{
			const Stone &other = bond.stones[static_cast<std::size_t> (s.pair)];
			if (thin (s) || thin (other))
			{
				if (static_cast<std::size_t> (s.pair) < i)
					continue;
				s.y0 = std::min (s.y0, other.y0);
				s.y1 = std::max (s.y1, other.y1);
				++merged;
			}
		}
		stones.push_back (s);
	}
	bond.stones = std::move (stones);
	return bond;
}

struct Masonry
{
	StoneBond bond;
	double    joint = 0.0, batter = 0.0;
};

// Regions sans trou : une region percee est coupee d'aplomb, d'un joint, au milieu de son premier trou.
void WithoutHoles (const std::vector<ExtrudeContour> &region, double joint, std::vector<std::vector<Point2>> &out)
{
	if (region.size () == 1)
	{
		out.push_back (PolygonOf (region.front ()));
		return;
	}
	const Box hole = BoxOf (PolygonOf (region[1])), all = BoxOf (PolygonOf (region.front ()));
	const double middle = (hole.x0 + hole.x1) / 2.0;
	for (const bool left : {true, false})
	{
		Box half = all;
		(left ? half.x1 : half.x0) = middle + (left ? -joint : joint) / 2.0;
		if (half.x1 > half.x0)
			for (const std::vector<ExtrudeContour> &piece : contourRegions (intersectionContours (region, {ContourOf (half.Corners ())})))
				WithoutHoles (piece, joint, out);
	}
}

class Layer
{
public:
	Layer (const Sheet &sheet, const Masonry &masonry, const StoneReliefSizes &sizes, StoneReliefReport &report) : m_sheet (sheet), m_masonry (masonry), m_sizes (sizes), m_report (report)
	{
		for (const double fold : sheet.folds)
			m_folds.push_back (fold - sheet.origin[0]);
		m_least = std::max (sizes.detail, kShort);
		m_joint = masonry.joint + (!sheet.round && std::fabs (sheet.normal[0]) > std::fabs (sheet.normal[1]) ? kTurnedJoint : 0.0);
	}

	// Toutes les pierres du parement.
	Solid Lay ()
	{
		const double tile = m_masonry.bond.meters;
		for (const Stone &stone : m_masonry.bond.stones)
		{
			Box home;   // joints deduits
			home.Add (stone.x0 + m_joint / 2.0 - m_sheet.origin[0], -stone.y1 + m_joint / 2.0 - m_sheet.origin[1]);
			home.Add (stone.x1 - m_joint / 2.0 - m_sheet.origin[0], -stone.y0 - m_joint / 2.0 - m_sheet.origin[1]);
			for (double i = std::ceil ((m_sheet.box.x0 - home.x1) / tile); home.x0 + i * tile < m_sheet.box.x1; ++i)
				for (double j = std::ceil ((m_sheet.box.y0 - home.y1) / tile); home.y0 + j * tile < m_sheet.box.y1; ++j)
				{
					Box at;
					at.Add (home.x0 + i * tile, home.y0 + j * tile);
					at.Add (home.x1 + i * tile, home.y1 + j * tile);
					LayOne (stone, at);
				}
		}
		return std::move (m_out);
	}

private:
	void LayOne (const Stone &stone, const Box &at)
	{
		const Point2 centre = {(at.x0 + at.x1) / 2.0, (at.y0 + at.y1) / 2.0};
		std::vector<Point2> outline = at.Corners ();
		if (kChamferDepth * stone.radius >= m_sizes.detail)
		{
			const double c = kChamferLeg * stone.radius;
			outline = {{at.x0 + c, at.y0}, {at.x1 - c, at.y0}, {at.x1, at.y0 + c}, {at.x1, at.y1 - c}, {at.x1 - c, at.y1}, {at.x0 + c, at.y1}, {at.x0, at.y1 - c}, {at.x0, at.y0 + c}};
		}
		const bool cut = m_sheet.laid.EdgeNear (at);
		if (!cut && !m_sheet.laid.Contains (centre))
			return;
		Contours visible = {ContourOf (outline)};
		if (cut)
			visible = intersectionContours (visible, m_sheet.laid.Outline ());
		if (visible.empty ())
			return;
		const bool shaded = m_sheet.hidden.EdgeNear (at);
		// Les bandes d'angle ne comptent pas : au dos d'un contrefort, elles seules se voient.
		if (shaded ? Offset (intersectionContours (differenceContours (visible, m_sheet.hidden.Outline ()), m_sheet.core.Outline ()), -kHiddenErosion).empty () : m_sheet.hidden.Contains (centre))
		{
			++m_report.hidden;
			return;
		}
		const double top = m_sizes.relief + kReliefSpread * (stone.draw + 0.5);
		if (!cut)
		{
			Count (Add (outline, top));
			return;
		}
		std::vector<std::vector<Point2>> pieces;
		for (const std::vector<ExtrudeContour> &region : contourRegions (visible))
			WithoutHoles (region, m_joint, pieces);
		for (const std::vector<Point2> &piece : pieces)
		{
			// Une pierre entiere garde les coordonnees de la table.
			if (Area (outline) - Area (piece) < kSameArea)
				Count (Add (outline, top));
			else if (Offset (intersectionContours ({ContourOf (piece)}, m_sheet.core.Outline ()), -(m_least / 2.0 - 1e-5)).empty ())
				++m_report.dropped;
			else
				Count (Add (Simplified (piece), top) || AddWithoutLips (piece, top));
		}
	}

	void Count (bool laid) { ++(laid ? m_report.stones : m_report.dropped); }

	bool AddWithoutLips (const std::vector<Point2> &piece, double top)
	{
		const Contours whole = {ContourOf (piece)};
		const Contours open = intersectionContours (Offset (Offset (whole, -kLip), kLip), whole);
		bool laid = false;
		for (const ExtrudeContour &part : open)
			if (!Offset ({part}, -(m_least / 2.0 - 1e-5)).empty ())
				laid = Add (Simplified (PolygonOf (part)), top) || laid;
		return laid;
	}

	// Faux, sans rien poser, si la pierre n'a pas de solide.
	bool Add (const std::vector<Point2> &outline, double top)
	{
		const double snap = std::min (kFoldSnap, m_least / 4.0);
		for (const double batter : {m_masonry.batter, 0.0})
		{
			const std::vector<Point2> upper = batter > 0.0 ? Inset (outline, batter) : outline;   // sans fruit : prisme droit
			if (upper.empty ())
				continue;
			FoldedStone stone (outline, upper, top);
			const Box box = BoxOf (outline);
			if (!std::all_of (m_folds.begin (), m_folds.end (), [&] (double fold) { return fold < box.x0 - snap || fold > box.x1 + snap || stone.Fold (fold, snap); }))
				continue;
			Solid s = stone.Triangles ();
			if (s.faces.empty ())
				continue;
			for (Point3 &p : s.points)
				p = {p[0] + m_sheet.origin[0], p[1] + m_sheet.origin[1], p[2]};
			Place (s, m_sheet);
			if (std::any_of (s.faces.begin (), s.faces.end (), [&s] (const Triangle &t) { return !(Altitude (s.points[t[0]], s.points[t[1]], s.points[t[2]]) > kThin); }))
				continue;
			const unsigned first = static_cast<unsigned> (m_out.points.size ());
			m_out.points.insert (m_out.points.end (), s.points.begin (), s.points.end ());
			for (const Triangle &t : s.faces)
				m_out.faces.push_back ({first + t[0], first + t[1], first + t[2]});
			return true;
		}
		return false;
	}

	const Sheet            &m_sheet;
	const Masonry          &m_masonry;
	const StoneReliefSizes &m_sizes;
	StoneReliefReport      &m_report;
	std::vector<double>     m_folds;   // dans le repere des regions
	double                  m_joint = 0.0;
	double                  m_least = 0.0;   // diametre du plus petit fragment
	Solid                   m_out;
};

} // namespace

StoneReliefSizes SizeStoneRelief (const PrintReliefOptions &options)
{
	CheckPrintScale (options.scale);
	if (!std::isfinite (options.minDetail) || !(options.minDetail >= 0.01) || !(options.minDetail <= 2.0))
		Refuse ("detail minimal hors de [0.01, 2] mm");
	StoneReliefSizes sizes;
	sizes.detail = options.minDetail * options.scale / 1000.0;
	if (sizes.detail > kMostDetail + 1e-12)
	{
		// Arrondi par defaut : la valeur proposee est admise.
		const double most = kMostDetail * 1000.0 / options.scale, unit = std::pow (10.0, std::floor (std::log10 (most)) - 1.0);
		std::ostringstream motif;
		motif << "au 1/" << options.scale << ", des joints de " << options.minDetail << " mm couvriraient plus du tiers des murs ; imprimer plus grand ou ramener le detail minimal a "
		      << std::setprecision (2) << std::floor (most / unit + 1e-9) * unit << " mm";
		Refuse (motif.str ());
	}
	const double rubble = romanesque::BondOf (Matter::Rubble).joint;
	sizes.relief = std::clamp (sizes.detail, kLeastRelief, kMostRelief) + kReliefMore;
	sizes.reliefBounded = sizes.detail > sizes.relief + 1e-12;
	sizes.embed = kEmbed;
	sizes.rubbleJoint = std::max (rubble, sizes.detail);
	sizes.cutJoint = std::max (romanesque::BondOf (Matter::CutStone).joint, sizes.detail);
	sizes.jointWidened = sizes.detail > rubble + 1e-12;
	sizes.dressingLift = sizes.relief + kDressingMore;
	return sizes;
}

StoneReliefReport AddStoneRelief (const MeshSink &in, const PrintReliefOptions &options, MeshSink &out)
{
	StoneReliefReport report;
	report.sizes = SizeStoneRelief (options);
	const StoneReliefSizes &sizes = report.sizes;
	if (!out.Parts ().empty ())
		throw std::logic_error ("Relief des pierres : sortie non vide");
	std::vector<Part> parts;
	std::vector<Sheet> sheets;
	for (const MeshPart &source : in.Parts ())
	{
		parts.push_back (PartOf (in, source, sizes.dressingLift));
		const Part &part = parts.back ();
		out.Append (*classical::MakeTriangleMesh (part.points, part.faces), {}, source.terminal, source.tag);
		FindFaces (part, parts.size () - 1, sheets);
	}
	for (Sheet &sheet : sheets)
	{
		if (sheet.round)
			PlaceFolds (sheet);
		PlaceRegion (sheet);
		if (sheet.round)
			ClearBays (sheet, parts);
	}
	report.dressed = !sheets.empty () && std::none_of (sheets.begin (), sheets.end (), [] (const Sheet &s) { return s.matter == Matter::Rubble; });
	report.joint = report.dressed ? sizes.cutJoint : sizes.rubbleJoint;
	report.jointWidened = report.dressed ? sizes.cutJoint > romanesque::BondOf (Matter::CutStone).joint + 1e-12 : sizes.jointWidened;
	std::vector<Contours> bands (sheets.size ());
	for (std::size_t i = 0; i < sheets.size (); ++i)
		for (std::size_t j = i + 1; j < sheets.size (); ++j)
			JoinCorner (sheets[i], sheets[j], sizes.relief - kCornerShort, bands[i], bands[j]);
	for (std::size_t i = 0; i < sheets.size (); ++i)
		for (std::size_t j = 0; j < sheets.size (); ++j)
			if (i != j)
				ClearBands (sheets[i], sheets[j], bands[i]);

	std::map<Matter, Masonry> masonries;
	for (const Matter matter : {Matter::Rubble, Matter::CutStone})
	{
		Masonry &m = masonries[matter];
		m.joint = matter == Matter::Rubble ? sizes.rubbleJoint : sizes.cutJoint;
		m.batter = std::min (sizes.relief / 2.0, m.joint / 4.0);
		m.bond = MergedBond (romanesque::BondOf (matter), m.joint, m.batter, sizes.detail, report.merged);
	}
	for (std::size_t i = 0; i < sheets.size (); ++i)
	{
		Sheet &sheet = sheets[i];
		sheet.laid = Region (unionContours (sheet.core.Outline (), bands[i]));
		if (sheet.laid.Outline ().empty ())
			continue;
		for (const ExtrudeContour &c : sheet.laid.Outline ())
			for (const Vector2f &p : c.pts)
				sheet.box.Add (p.x, p.y);
		sheet.hidden = Region (HiddenOf (sheet, parts, sizes.relief));
		const Solid stones = Layer (sheet, masonries.at (sheet.matter), sizes, report).Lay ();
		if (stones.faces.empty ())
			continue;
		RomanPiece piece;
		piece.matters.assign (stones.faces.size (), sheet.matter);
		piece.uv.ofFace.assign (stones.faces.size (), 0);
		if (sheet.round)
			piece.uv.surfaces = {sheet.cylinder};
		else
			piece.uv.surfaces = {romanesque::AffineUv {{}, {0.0, 0.0}, sheet.right, {0.0, 0.0, -1.0}}};
		out.Append (*classical::MakeTriangleMesh (stones.points, stones.faces), {}, kStoneReliefPiece, std::move (piece));
		++report.panels;
		report.triangles += stones.faces.size ();
	}
	return report;
}

} // namespace cgarchi::shape_grammar
