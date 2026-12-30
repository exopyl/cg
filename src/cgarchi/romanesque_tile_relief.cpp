#include <cgarchi/romanesque_tile_relief.h>

#include <algorithm>
#include <any>
#include <array>
#include <cmath>
#include <iomanip>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <cgarchi/classical_mesh.h>
#include <cgarchi/shape_grammar_roman.h>

#include "mesh.h"

namespace cgarchi::shape_grammar
{

namespace
{

using romanesque::Matter;
using romanesque::Point2;
using romanesque::Point3;
using Triangle = std::array<unsigned, 3>;

constexpr double kPi = 3.14159265358979323846;

// Image `tuile` (tools/make_romanesque_textures.py) : pas des canaux et longueur d'un rang, en metres ; fleche du bord bas
// d'un rang, en rangs.
constexpr double kPitch = romanesque::kTileChannelMeters;
constexpr double kRow = 1.0 / 3.0;
constexpr double kBow = 0.1;

// Cotes du relief, en metres, hauteurs comptees du pan lisse. Demi-largeurs en pas de canal. PR-3 a PR-8.
constexpr double kNaturalLap = 0.0175;     // ressaut reel, milieu de 15 a 20 mm
constexpr double kMostLap = 0.03;
constexpr double kBodyDrop = 0.015;        // abaissement du corps
constexpr double kPanFloor = -0.01;        // fond d'un courant, en tete de rang
constexpr double kPanRise = 0.012;         // du fond aux bords
constexpr double kCoverCrown = 0.027;      // sommet d'un couvrant, en tete de rang
constexpr double kCoverFoot = -0.012;      // pied de son arc
constexpr double kPanBase = -0.040;        // dessous des coques
constexpr double kCoverBase = -0.048;
constexpr double kNest = 0.002;            // le bout bas d'une tuile deborde sa voisine aussi par dessous
constexpr double kCoverHead = 0.27, kCoverTail = 0.30;
constexpr double kPanHead = 0.415, kPanTail = 0.425;

// Bords, en metres. PR-9 a PR-12.
constexpr double kEavesReach = 0.04;       // au-dela de l'egout
constexpr double kVergeReach = 0.015;      // au-dela d'une rive
constexpr double kWallReach = 0.02;        // dans un mur
constexpr double kRidgeReach = -0.05;      // en deca d'une arete couverte de faitieres
constexpr double kSeamReach = 0.003;       // au-dela d'une arete nue
constexpr double kCoverReach = 0.004;      // des couvrants au-dela des courants : leurs bouts ne sont pas dans un meme plan
constexpr double kPanelStep = 0.002;       // de plus pour un pan sur deux : les abouts de deux versants non plus
constexpr double kTipReach = 0.01;         // au-dela d'une pointe
constexpr double kNarrow = 0.01;           // en deca, une coque n'est pas posee

// Remplissage d'une arete couverte, en metres. PR-14.
constexpr double kFillWide = 0.07;         // de part et d'autre, du plan bissecteur : 2 cm dans les coques, arretees a 5 cm
constexpr double kFillLeast = 0.02;        // au moins
constexpr double kFillTop = -0.0055;       // dessus, sous les pans : dans la tuile faitiere, dont le dessous est plus bas
constexpr double kFillStep = 0.0015;       // dessus et dessous plus bas pour le suivant, quand deux aretes d'un pan sont couvertes
constexpr double kFillBase = -0.030;       // dessous, dans le corps
constexpr double kFillTrim = 0.003;        // en retrait du bout de l'arete, et d'autant dans le mur qu'elle touche
constexpr double kFillCorner = 0.01;       // en retrait du coin de deux egouts
constexpr double kFillCross = 0.01;        // au-dela du sommet ou plusieurs aretes couvertes se croisent

constexpr double kHold = 0.01;             // epaisseur de corps au-dessus d'un point pris

constexpr double kFlat = 5e-4;             // ecart de normales de deux faces d'un meme plan
constexpr double kShort = 5e-4;            // arete retiree apres une coupe
constexpr double kThin = 2e-5;             // hauteur d'un triangle presque plat

Point3 operator+ (const Point3 &a, const Point3 &b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
Point3 operator- (const Point3 &a, const Point3 &b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
Point3 operator* (double s, const Point3 &a) { return {s * a[0], s * a[1], s * a[2]}; }
double Dot (const Point3 &a, const Point3 &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
double Length (const Point3 &a) { return std::sqrt (Dot (a, a)); }
Point3 Unit (const Point3 &a) { return (1.0 / Length (a)) * a; }
Point3 Cross (const Point3 &a, const Point3 &b)
{
	return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

[[noreturn]] void Refuse (const std::string &motif) { throw std::invalid_argument ("Relief des tuiles : " + motif); }

// --- solides ---

struct Solid
{
	std::vector<Point3>   points;
	std::vector<Triangle> faces;
};

double Volume (const Solid &s)
{
	double sum = 0.0;
	for (const Triangle &t : s.faces)
		sum += Dot (s.points[t[0]] - s.points[0], Cross (s.points[t[1]] - s.points[0], s.points[t[2]] - s.points[0]));
	return sum / 6.0;
}

// Demi-espace n.p <= limit, n unitaire.
struct Plane
{
	Point3 n {};
	double limit = 0.0;
};

// Triangles d'un polygone simple en sens direct, par rangs de ses sommets : une des triangulations dont la plus petite hauteur
// d'un triangle est la plus grande. Des sommets alignes sont admis ; aucun triangle n'est plat. Cout cubique.
std::vector<Triangle> Triangulated (const std::vector<Point2> &polygon)
{
	const std::size_t n = polygon.size ();
	const auto apart = [&] (std::size_t a, std::size_t b) { return std::hypot (polygon[b][0] - polygon[a][0], polygon[b][1] - polygon[a][1]); };
	const auto altitude = [&] (std::size_t a, std::size_t b, std::size_t c) {
		const Point2 &p = polygon[a], &q = polygon[b], &r = polygon[c];
		const double area = (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0]);
		return area > 0.0 ? area / std::max ({apart (a, b), apart (b, c), apart (c, a)}) : 0.0;
	};
	std::vector<double> best (n * n, 1e300);
	std::vector<std::size_t> apex (n * n, 0);
	for (std::size_t span = 2; span < n; ++span)
		for (std::size_t i = 0; i + span < n; ++i)
		{
			const std::size_t j = i + span;
			best[i * n + j] = 0.0;
			for (std::size_t k = i + 1; k < j; ++k)
			{
				const double sides = std::min (best[i * n + k], best[k * n + j]);
				if (!(sides > best[i * n + j]))
					continue;
				const double least = std::min (sides, altitude (i, k, j));
				if (least > best[i * n + j])
				{
					best[i * n + j] = least;
					apex[i * n + j] = k;
				}
			}
		}
	if (n < 3 || !(best[n - 1] > 0.0))
		throw std::logic_error ("Relief des tuiles : coupe sans triangulation");
	std::vector<Triangle> triangles;
	std::vector<std::array<std::size_t, 2>> open = {{0, n - 1}};
	while (!open.empty ())
	{
		const auto [i, j] = open.back ();
		open.pop_back ();
		if (j < i + 2)
			continue;
		const std::size_t k = apex[i * n + j];
		triangles.push_back ({static_cast<unsigned> (i), static_cast<unsigned> (k), static_cast<unsigned> (j)});
		open.push_back ({i, k});
		open.push_back ({k, j});
	}
	return triangles;
}

// Contour d'une coupe : sommets du solide, et leur place dans le plan de coupe.
struct Loop
{
	std::vector<unsigned> vertex;
	std::vector<Point2>   at;
};

double SignedArea (const std::vector<Point2> &polygon)
{
	double area = 0.0;
	for (std::size_t i = 0; i < polygon.size (); ++i)
	{
		const Point2 &p = polygon[i], &q = polygon[(i + 1) % polygon.size ()];
		area += p[0] * q[1] - q[0] * p[1];
	}
	return area / 2.0;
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

// Joint `hole` a `outer` par le plus court segment qui ne coupe ni eux ni les autres trous : un seul contour, ou les deux bouts du
// segment figurent deux fois.
void Bridge (Loop &outer, const Loop &hole, const std::vector<Loop> &holes)
{
	const auto side = [] (const Point2 &a, const Point2 &b, const Point2 &c) { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };
	const auto crosses = [&side] (const Loop &loop, const Point2 &p, const Point2 &q) {
		for (std::size_t i = 0; i < loop.at.size (); ++i)
		{
			const Point2 &a = loop.at[i], &b = loop.at[(i + 1) % loop.at.size ()];
			if (a == p || a == q || b == p || b == q)
				continue;
			if (side (p, q, a) * side (p, q, b) <= 0.0 && side (a, b, p) * side (a, b, q) <= 0.0)
				return true;
		}
		return false;
	};
	double shortest = 1e300;
	std::size_t from = 0, to = 0;
	for (std::size_t i = 0; i < outer.at.size (); ++i)
		for (std::size_t j = 0; j < hole.at.size (); ++j)
		{
			const Point2 &p = outer.at[i], &q = hole.at[j];
			const double length = std::hypot (q[0] - p[0], q[1] - p[1]);
			if (length < shortest && !crosses (outer, p, q) && std::none_of (holes.begin (), holes.end (), [&] (const Loop &h) { return crosses (h, p, q); }))
			{
				shortest = length;
				from = i;
				to = j;
			}
		}
	if (shortest > 1e299)
		throw std::logic_error ("Relief des tuiles : trou sans acces au contour");
	Loop joined;
	const auto take = [&joined] (const Loop &loop, std::size_t i) {
		joined.vertex.push_back (loop.vertex[i % loop.vertex.size ()]);
		joined.at.push_back (loop.at[i % loop.at.size ()]);
	};
	for (std::size_t i = 0; i <= from; ++i)
		take (outer, i);
	for (std::size_t j = 0; j <= hole.at.size (); ++j)
		take (hole, to + j);
	for (std::size_t i = from; i < outer.at.size (); ++i)
		take (outer, i);
	outer = std::move (joined);
}

double Altitude (const Point3 &a, const Point3 &b, const Point3 &c)
{
	return Length (Cross (b - a, c - a)) / std::max ({Length (b - a), Length (c - b), Length (a - c), 1e-300});
}

// Un triangle presque plat qui n'a pas d'arete courte a un sommet presque sur son plus long cote : ce cote est remplace par l'autre
// diagonale des deux faces qu'il separe, si les deux nouveaux triangles sont moins plats.
void FlipThin (Solid &s)
{
	for (std::size_t f = 0; f < s.faces.size (); ++f)
	{
		const Triangle t = s.faces[f];
		const double thin = Altitude (s.points[t[0]], s.points[t[1]], s.points[t[2]]);
		if (thin >= kThin)
			continue;
		unsigned k = 0;
		double longest = 0.0;
		for (unsigned i = 0; i < 3; ++i)
			if (const double length = Length (s.points[t[(i + 1) % 3]] - s.points[t[i]]); length > longest)
			{
				longest = length;
				k = i;
			}
		const unsigned a = t[k], b = t[(k + 1) % 3], c = t[(k + 2) % 3];
		std::size_t across = s.faces.size ();
		unsigned d = 0;
		bool joined = false;   // c et d deja voisins : la surface ne serait plus une variete
		for (std::size_t g = 0; g < s.faces.size (); ++g)
			for (unsigned i = 0; i < 3; ++i)
				if (s.faces[g][i] == b && s.faces[g][(i + 1) % 3] == a)
				{
					across = g;
					d = s.faces[g][(i + 2) % 3];
				}
		if (across == s.faces.size ())
			continue;
		for (const Triangle &g : s.faces)
			joined = joined || (std::count (g.begin (), g.end (), c) != 0 && std::count (g.begin (), g.end (), d) != 0);
		const Triangle one = {a, d, c}, two = {d, b, c};
		const auto normal = [&s] (const Triangle &g) { return Cross (s.points[g[1]] - s.points[g[0]], s.points[g[2]] - s.points[g[0]]); };
		const auto height = [&s] (const Triangle &g) { return Altitude (s.points[g[0]], s.points[g[1]], s.points[g[2]]); };
		const Point3 n = normal (s.faces[across]);
		if (joined || std::min (height (one), height (two)) <= thin || Dot (normal (one), n) <= 0.0 || Dot (normal (two), n) <= 0.0)
			continue;
		s.faces[f] = one;
		s.faces[across] = two;
	}
}

// Retire les aretes de moins de `kShort` que laissent les coupes, une extremite ramenee sur l'autre : sinon, deux aretes
// voisines coupees pres de leur sommet commun portent un triangle presque plat. Une arete est gardee si la surface n'y etait plus
// une variete, ou si un triangle s'y retournait ou s'y couchait sur son voisin.
void Tidy (Solid &s)
{
	const auto collapse = [&s] (unsigned from, unsigned to) {
		std::vector<unsigned> aroundFrom, aroundTo, shared;
		for (const Triangle &t : s.faces)
			for (unsigned k = 0; k < 3; ++k)
			{
				if (t[k] == from)
					aroundFrom.push_back (t[(k + 1) % 3]);
				if (t[k] == to)
					aroundTo.push_back (t[(k + 1) % 3]);
			}
		std::sort (aroundFrom.begin (), aroundFrom.end ());
		std::sort (aroundTo.begin (), aroundTo.end ());
		std::set_intersection (aroundFrom.begin (), aroundFrom.end (), aroundTo.begin (), aroundTo.end (), std::back_inserter (shared));
		if (shared.size () != 2)
			return false;
		const auto has = [] (const Triangle &t, unsigned v) { return t[0] == v || t[1] == v || t[2] == v; };
		std::vector<Triangle> fan;   // faces du sommet garde, une fois l'arete retiree
		for (const Triangle &t : s.faces)
		{
			if (has (t, from) == has (t, to))
				continue;
			Triangle &kept = fan.emplace_back (t);
			std::replace (kept.begin (), kept.end (), from, to);
			if (has (t, to))
				continue;
			std::array<Point3, 3> old, moved;
			for (unsigned k = 0; k < 3; ++k)
			{
				old[k] = s.points[t[k]];
				moved[k] = s.points[t[k] == from ? to : t[k]];
			}
			const double before = Altitude (old[0], old[1], old[2]), after = Altitude (moved[0], moved[1], moved[2]);
			if (after < std::min (before, kThin) ||
			    (before > kThin && Dot (Cross (old[1] - old[0], old[2] - old[0]), Cross (moved[1] - moved[0], moved[2] - moved[0])) <= 0.0))
				return false;
		}
		const auto normal = [&s] (const Triangle &t) { return Cross (s.points[t[1]] - s.points[t[0]], s.points[t[2]] - s.points[t[0]]); };
		for (std::size_t i = 0; i < fan.size (); ++i)
			for (std::size_t j = i + 1; j < fan.size (); ++j)
			{
				const Point3 a = normal (fan[i]), b = normal (fan[j]);
				if (has (fan[i], fan[j][0]) + has (fan[i], fan[j][1]) + has (fan[i], fan[j][2]) >= 2 && Dot (a, b) < -0.999 * Length (a) * Length (b))
					return false;
			}
		s.faces.erase (std::remove_if (s.faces.begin (), s.faces.end (), [&] (const Triangle &t) { return has (t, from) && has (t, to); }), s.faces.end ());
		for (Triangle &t : s.faces)
			for (unsigned &v : t)
				v = v == from ? to : v;
		return true;
	};
	for (std::size_t f = 0; f < s.faces.size (); ++f)
		for (unsigned k = 0; k < 3; ++k)
		{
			const unsigned a = s.faces[f][k], b = s.faces[f][(k + 1) % 3];
			if (Length (s.points[a] - s.points[b]) < kShort && (collapse (a, b) || collapse (b, a)))
			{
				f = static_cast<std::size_t> (-1);   // les faces ont change de rang
				break;
			}
		}
	FlipThin (s);
	std::vector<unsigned> rank (s.points.size (), 0);
	for (const Triangle &t : s.faces)
		for (const unsigned v : t)
			rank[v] = 1;
	std::vector<Point3> points;
	for (std::size_t v = 0; v < s.points.size (); ++v)
		if (rank[v] != 0)
		{
			rank[v] = static_cast<unsigned> (points.size ());
			points.push_back (s.points[v]);
		}
	for (Triangle &t : s.faces)
		for (unsigned &v : t)
			v = rank[v];
	s.points = std::move (points);
}

// `plane` deplace de 0,8 mm au plus pour passer loin des sommets : une coupe au ras d'un sommet laisserait
// un triangle presque plat.
Plane ClearOfVertices (const Solid &s, Plane plane)
{
	constexpr int    kTries = 40;
	constexpr double kStep = 2e-5, kEnough = 6e-4;
	std::vector<double> near;
	for (const Point3 &p : s.points)
		if (const double d = Dot (plane.n, p) - plane.limit; std::fabs (d) < 2e-3)
			near.push_back (d);
	double best = -1.0, shift = 0.0;
	for (int i = 0; i <= 2 * kTries && best < kEnough; ++i)
	{
		const double at = (i % 2 == 0 ? 1 : -1) * ((i + 1) / 2) * kStep;
		double clear = 1.0;
		for (const double d : near)
			clear = std::min (clear, std::fabs (d - at));
		if (clear > best)
		{
			best = clear;
			shift = at;
		}
	}
	plane.limit += shift;
	return plane;
}

// Partie de `s` dans le demi-espace, refermee dans le plan de coupe ; vide si rien n'y est.
Solid Clipped (const Solid &s, const Plane &wanted)
{
	const auto [least, most] = [&] {
		std::array<double, 2> range = {1e300, -1e300};
		for (const Point3 &p : s.points)
		{
			const double d = Dot (wanted.n, p) - wanted.limit;
			range = {std::min (range[0], d), std::max (range[1], d)};
		}
		return range;
	}();
	if (most < -1.5e-3)
		return s;
	if (!(least < -1.5e-3))
		return {};
	const Plane plane = ClearOfVertices (s, wanted);
	Solid out;
	constexpr unsigned kNone = std::numeric_limits<unsigned>::max ();
	std::vector<double> side;
	std::vector<unsigned> kept (s.points.size (), kNone);
	for (const Point3 &p : s.points)
		side.push_back (Dot (plane.n, p) - plane.limit);
	const auto keep = [&] (unsigned v) {
		if (kept[v] == kNone)
		{
			kept[v] = static_cast<unsigned> (out.points.size ());
			out.points.push_back (s.points[v]);
		}
		return kept[v];
	};
	std::map<std::pair<unsigned, unsigned>, unsigned> cuts;
	const auto cut = [&] (unsigned a, unsigned b) {
		const std::pair<unsigned, unsigned> key = std::minmax (a, b);
		const auto [it, added] = cuts.emplace (key, static_cast<unsigned> (out.points.size ()));
		if (added)
		{
			const double t = side[key.first] / (side[key.first] - side[key.second]);
			out.points.push_back (s.points[key.first] + t * (s.points[key.second] - s.points[key.first]));
		}
		return it->second;
	};
	std::map<unsigned, unsigned> next;   // contour de la coupe, bord du chapeau
	for (const Triangle &t : s.faces)
	{
		const int inside = (side[t[0]] < 0.0) + (side[t[1]] < 0.0) + (side[t[2]] < 0.0);
		if (inside == 0)
			continue;
		if (inside == 3)
		{
			out.faces.push_back ({keep (t[0]), keep (t[1]), keep (t[2])});
			continue;
		}
		// a : le sommet seul de son cote.
		unsigned k = 0;
		while ((side[t[k]] < 0.0) != (inside == 1))
			++k;
		const unsigned a = t[k], b = t[(k + 1) % 3], c = t[(k + 2) % 3], ab = cut (a, b), ca = cut (c, a);
		if (inside == 1)
		{
			out.faces.push_back ({keep (a), ab, ca});
			next[ca] = ab;
			continue;
		}
		const unsigned vb = keep (b), vc = keep (c);
		const auto shape = [&] (unsigned p, unsigned q, unsigned r) { return Altitude (out.points[p], out.points[q], out.points[r]); };
		if (std::min (shape (ab, vb, vc), shape (ab, vc, ca)) > std::min (shape (ab, vb, ca), shape (vb, vc, ca)))
			out.faces.insert (out.faces.end (), {{ab, vb, vc}, {ab, vc, ca}});
		else
			out.faces.insert (out.faces.end (), {{ab, vb, ca}, {vb, vc, ca}});
		next[ab] = ca;
	}
	const Point3 across = Unit (Cross (plane.n, std::fabs (plane.n[2]) < 0.9 ? Point3 {0.0, 0.0, 1.0} : Point3 {1.0, 0.0, 0.0}));
	const Point3 up = Cross (plane.n, across);
	std::vector<Loop> outer, holes;
	while (!next.empty ())
	{
		Loop loop;
		for (auto it = next.begin (); it != next.end (); it = next.find (loop.vertex.back ()))
		{
			loop.vertex.push_back (it->second);
			loop.at.push_back ({Dot (across, out.points[it->second]), Dot (up, out.points[it->second])});
			next.erase (it);
		}
		(SignedArea (loop.at) > 0.0 ? outer : holes).push_back (std::move (loop));
	}
	// Un plan vertical, dans une forte pente, sort par le ressaut d'un rang et rentre dans le suivant : la coupe a un trou.
	for (const Loop &hole : holes)
	{
		const auto around = std::find_if (outer.begin (), outer.end (), [&hole] (const Loop &loop) { return Within (loop.at, hole.at.front ()); });
		if (around == outer.end ())
			throw std::logic_error ("Relief des tuiles : trou hors d'une coupe");
		Bridge (*around, hole, holes);
	}
	for (const Loop &loop : outer)
		for (const Triangle &t : Triangulated (loop.at))
			out.faces.push_back ({loop.vertex[t[0]], loop.vertex[t[1]], loop.vertex[t[2]]});
	Tidy (out);
	return out;
}

// --- pans ---

struct Edge
{
	Point3 from {}, to {};
	Point3 outward {};   // unitaire, dans le plan du pan
	Plane  plane;        // limite des courants
	double reach = 0.0;
	int    next = -1;        // pan de l'autre cote
	bool   covered = false;  // sous des tuiles faitieres ou d'aretier
};

struct Panel
{
	std::vector<Edge>      edges;    // en sens direct, vu de dehors
	Point3                 normal {};
	// p = origin + U perU + V perV, dans le plan ; U et V de l'image, en metres.
	Point3                 origin {}, perU {}, perV {};
	romanesque::AffineUv   uv;
	std::vector<Plane>     tips;     // pointes trop aigues
};

struct Part
{
	const MeshPart     *part = nullptr;
	std::vector<Point3> points;
	std::vector<Triangle> faces;
	Point3 lo {1e300, 1e300, 1e300}, hi {-1e300, -1e300, -1e300};
	bool   ridge = false;            // tuile faitiere ou d'aretier
	std::vector<Panel> panels;
	std::vector<double> drop;        // abaissement de chaque sommet
};

// Vrai si `p` est dans la piece, fermee : somme des angles solides de ses faces.
bool Contains (const Part &part, const Point3 &p)
{
	for (std::size_t k = 0; k < 3; ++k)
		if (p[k] < part.lo[k] || p[k] > part.hi[k])
			return false;
	double turns = 0.0;
	for (const Triangle &t : part.faces)
	{
		const Point3 a = part.points[t[0]] - p, b = part.points[t[1]] - p, c = part.points[t[2]] - p;
		const double la = Length (a), lb = Length (b), lc = Length (c);
		turns += std::atan2 (Dot (a, Cross (b, c)), la * lb * lc + Dot (a, b) * lc + Dot (b, c) * la + Dot (c, a) * lb);
	}
	return turns / (2.0 * kPi) > 0.5;
}

// Vrai si une autre piece, faitiere ou non selon `ridge`, contient un point du bord deplace de `offset`. Les points ne sont pas
// en progression reguliere : ils tomberaient tous dans les joints d'un rang de faitieres.
bool AnyContains (const std::vector<Part> &parts, const Part &own, bool ridge, const Edge &edge, const Point3 &offset)
{
	for (const double t : {0.07, 0.19, 0.33, 0.46, 0.58, 0.71, 0.85, 0.94})
	{
		const Point3 p = edge.from + t * (edge.to - edge.from) + offset;
		for (const Part &part : parts)
			if (&part != &own && part.ridge == ridge && Contains (part, p))
				return true;
	}
	return false;
}

Part PartOf (const MeshSink &sink, const MeshPart &source)
{
	Part part;
	part.part = &source;
	for (unsigned v = source.firstVertex; v < source.firstVertex + source.vertexCount; ++v)
	{
		const Point3 p = {sink.Vertices ()[3 * std::size_t {v}], sink.Vertices ()[3 * std::size_t {v} + 1], sink.Vertices ()[3 * std::size_t {v} + 2]};
		part.points.push_back (p);
		for (std::size_t k = 0; k < 3; ++k)
		{
			part.lo[k] = std::min (part.lo[k], p[k]);
			part.hi[k] = std::max (part.hi[k], p[k]);
		}
	}
	for (std::size_t f = source.firstFace; f < std::size_t {source.firstFace} + source.faceCount; ++f)
		part.faces.push_back ({sink.Faces ()[3 * f] - source.firstVertex, sink.Faces ()[3 * f + 1] - source.firstVertex, sink.Faces ()[3 * f + 2] - source.firstVertex});
	const auto *piece = std::any_cast<RomanPiece> (&source.tag);
	if (!piece)
		return part;
	if (piece->matters.size () != source.faceCount || piece->uv.ofFace.size () != source.faceCount)
		Refuse (source.terminal + " : une matiere et une surface par face attendues");
	for (std::size_t f = 0; f < part.faces.size (); ++f)
		part.ridge = part.ridge || std::holds_alternative<romanesque::RidgeUv> (piece->uv.surfaces.at (piece->uv.ofFace[f]));
	return part;
}

// Image du pan : (U, V) de son plus grand triangle, prolonge dans son plan.
void PlaceImage (Panel &panel, const std::array<Point3, 3> &p, const std::array<Point2, 3> &uv)
{
	const Point3 e1 = p[1] - p[0], e2 = p[2] - p[0];
	const double u1 = uv[1][0] - uv[0][0], v1 = uv[1][1] - uv[0][1], u2 = uv[2][0] - uv[0][0], v2 = uv[2][1] - uv[0][1];
	const double det = u1 * v2 - u2 * v1;
	panel.perU = (1.0 / det) * (v2 * e1 - v1 * e2);
	panel.perV = (1.0 / det) * (u1 * e2 - u2 * e1);
	panel.origin = p[0] - uv[0][0] * panel.perU - uv[0][1] * panel.perV;
	const Point3 n = Cross (panel.perU, panel.perV);
	const double area = Dot (n, n);
	panel.uv = {p[0], uv[0], (1.0 / area) * Cross (panel.perV, n), (1.0 / area) * Cross (n, panel.perU)};
}

// Pans de `part` : faces de tuile voisines, d'un meme plan, tournees vers le haut. `neighbour[i][j]` : pan de
// l'autre cote du bord j du pan i, ou -1.
void FindPanels (Part &part, std::vector<std::vector<int>> &neighbour)
{
	const auto *piece = std::any_cast<RomanPiece> (&part.part->tag);
	if (!piece)
		return;
	const std::size_t n = part.faces.size ();
	std::vector<Point3> normals (n);
	std::vector<double> areas (n);
	std::vector<int> group (n, -1);
	std::map<std::pair<unsigned, unsigned>, std::size_t> faceOf;
	std::vector<std::size_t> roof;
	for (std::size_t f = 0; f < n; ++f)
	{
		if (piece->matters[f] != Matter::Tile)
			continue;
		const romanesque::UvSurface &surface = piece->uv.surfaces.at (piece->uv.ofFace[f]);
		if (!std::holds_alternative<romanesque::PlaneUv> (surface) && !std::holds_alternative<romanesque::ConeUv> (surface))
			return;   // tuile courbee
		const Triangle &t = part.faces[f];
		const Point3 cross = Cross (part.points[t[1]] - part.points[t[0]], part.points[t[2]] - part.points[t[0]]);
		areas[f] = Length (cross) / 2.0;
		if (!(areas[f] > 0.0))
			continue;
		normals[f] = Unit (cross);
		if (normals[f][2] < 0.1 || normals[f][2] > 0.9999)
			continue;   // dessous, rive ou plan sans pente
		roof.push_back (f);
		for (unsigned k = 0; k < 3; ++k)
			faceOf[{t[k], t[(k + 1) % 3]}] = f;
	}
	const auto across = [&] (std::size_t f, unsigned k) {
		const auto it = faceOf.find ({part.faces[f][(k + 1) % 3], part.faces[f][k]});
		return it == faceOf.end () ? n : it->second;
	};
	part.drop.assign (part.points.size (), 0.0);
	std::vector<std::vector<unsigned>> outlines;
	for (const std::size_t seed : roof)
	{
		if (group[seed] >= 0)
			continue;
		const int id = static_cast<int> (part.panels.size ());
		std::vector<std::size_t> members = {seed};
		group[seed] = id;
		std::map<unsigned, unsigned> next;
		std::size_t largest = seed;
		for (std::size_t i = 0; i < members.size (); ++i)
		{
			const std::size_t f = members[i];
			if (areas[f] > areas[largest])
				largest = f;
			for (unsigned k = 0; k < 3; ++k)
			{
				const std::size_t g = across (f, k);
				if (g < n && Length (normals[g] - normals[seed]) < kFlat)
				{
					if (group[g] < 0)
					{
						group[g] = id;
						members.push_back (g);
					}
				}
				else if (!next.emplace (part.faces[f][k], part.faces[f][(k + 1) % 3]).second)
					Refuse (part.part->terminal + " : pan de contour non simple");
			}
		}
		Panel panel;
		panel.normal = normals[largest];
		std::array<Point3, 3> corners;
		for (unsigned k = 0; k < 3; ++k)
			corners[k] = part.points[part.faces[largest][k]];
		PlaceImage (panel, corners, romanesque::DevelopUv (piece->uv.surfaces[piece->uv.ofFace[largest]], corners));
		const std::size_t count = next.size ();
		std::vector<unsigned> outline;
		for (auto it = next.begin (); it != next.end (); it = next.find (outline.back ()))
		{
			outline.push_back (it->second);
			next.erase (it);
		}
		if (outline.size () != count)
			Refuse (part.part->terminal + " : pan perce");
		for (std::size_t i = 0; i < count; ++i)
		{
			Edge edge;
			edge.from = part.points[outline[i]];
			edge.to = part.points[outline[(i + 1) % count]];
			edge.outward = Unit (Cross (edge.to - edge.from, panel.normal));
			panel.edges.push_back (edge);
		}
		for (const Edge &edge : panel.edges)
			for (const Edge &other : panel.edges)
				if (Dot (edge.outward, other.from - edge.from) > 1e-3)
					Refuse (part.part->terminal + " : pan non convexe");
		for (const unsigned v : outline)
			part.drop[v] = std::max (part.drop[v], kBodyDrop / panel.normal[2]);
		part.panels.push_back (std::move (panel));
		outlines.push_back (std::move (outline));
	}
	for (const std::vector<unsigned> &outline : outlines)
	{
		std::vector<int> &sides = neighbour.emplace_back ();
		for (std::size_t i = 0; i < outline.size (); ++i)
		{
			const auto it = faceOf.find ({outline[(i + 1) % outline.size ()], outline[i]});
			sides.push_back (it == faceOf.end () ? -1 : group[it->second]);
		}
	}
}

// Ou s'arretent les tuiles a chaque bord des pans de `part`.
void PlaceEdges (Part &part, const std::vector<Part> &parts, const std::vector<std::vector<int>> &neighbour)
{
	for (std::size_t i = 0; i < part.panels.size (); ++i)
	{
		Panel &panel = part.panels[i];
		for (std::size_t j = 0; j < panel.edges.size (); ++j)
		{
			Edge &edge = panel.edges[j];
			Point3 lean = panel.normal;   // le plan de coupe contient le bord et `lean`
			if (neighbour[i][j] >= 0)
			{
				lean = Unit (panel.normal + part.panels[static_cast<std::size_t> (neighbour[i][j])].normal);
				edge.next = neighbour[i][j];
				edge.covered = AnyContains (parts, part, true, edge, {0.0, 0.0, 0.02});
				edge.reach = edge.covered ? kRidgeReach : kSeamReach;
			}
			else if (AnyContains (parts, part, false, edge, 0.03 * edge.outward + 0.02 * panel.normal))
				edge.reach = kWallReach;
			else
				edge.reach = Dot (edge.outward, Unit (panel.perV)) > 0.5 ? kEavesReach : kVergeReach;
			if (!edge.covered)
				edge.reach += (i % 2) * kPanelStep;
			const Point3 n = Unit (Cross (edge.to - edge.from, lean));
			edge.plane = {n, Dot (n, edge.from) + edge.reach};
		}
		// Deux bords prolonges se rejoignent loin au-dela d'une pointe aigue. Coupe d'aplomb : le dessous des coques n'avance pas plus que le
		// dessus dans le mur ou finit un demi-cone.
		for (std::size_t j = 0; j < panel.edges.size (); ++j)
		{
			const Edge &a = panel.edges[j], &b = panel.edges[(j + 1) % panel.edges.size ()];
			if (a.reach + b.reach <= 0.0 || Dot (a.outward, b.outward) > -std::cos (kPi / 6.0))
				continue;
			const Point3 bisector = a.outward + b.outward, n = Unit ({bisector[0], bisector[1], 0.0});
			panel.tips.push_back ({n, Dot (n, a.to) + kTipReach});
		}
	}
}

// --- files de tuiles ---

// Coupe d'une tuile a un de ses bouts : points (x en pas de canal, compte de l'axe, h), en sens direct.
using Section = std::vector<Point2>;

// `foot` et `base` : pied de l'arc, dessous de la coque.
Section CoverSection (double half, double crown, double base, int facets)
{
	Section s;
	for (int i = 0; i <= facets; ++i)
	{
		const double angle = kPi * i / facets;
		s.push_back ({half * std::cos (angle), kCoverFoot + (crown - kCoverFoot) * std::sin (angle)});
	}
	s.front ()[0] = half;
	s.back ()[0] = -half;
	s.push_back ({-half, base});
	s.push_back ({half, base});
	return s;
}

Section PanSection (double half, double floor, double base, int facets)
{
	Section s;
	for (int i = 0; i <= facets; ++i)
	{
		const double x = 1.0 - 2.0 * i / facets;
		s.push_back ({half * x, floor + kPanRise * x * x});
	}
	s.push_back ({-half, base});
	s.push_back ({half, base});
	return s;
}

struct TileShape
{
	Section head, tail;            // bouts haut et bas d'une tuile ; le second contient le premier
	std::vector<Triangle> cap;     // triangles d'un bout
	double phase = 0.0;            // bord bas d'un rang, en rangs, a la rive de la tuile
	double bow = 0.0;              // et de combien il descend de plus sur l'axe
	double half = 0.0;             // demi-largeur, en pas
	double reach = 0.0;            // au-dela des plans de coupe des courants
};

TileShape CoverShape (const TileReliefSizes &sizes)
{
	// Un ressaut elargi se prend pour moitie sur la tete du rang : le sommet s'eleve d'autant moins.
	const double crown = kCoverCrown - std::max (0.0, sizes.lap - 0.02) / 2.0;
	TileShape shape {CoverSection (kCoverHead, crown, kCoverBase, sizes.coverFacets),
	                 CoverSection (kCoverTail, crown + sizes.lap, kCoverBase - kNest, sizes.coverFacets), {}, 0.0, kBow, kCoverTail, kCoverReach};
	shape.cap = Triangulated (shape.head);
	return shape;
}

TileShape PanShape (const TileReliefSizes &sizes)
{
	TileShape shape {PanSection (kPanHead, kPanFloor, kPanBase, sizes.panFacets),
	                 PanSection (kPanTail, kPanFloor + sizes.lap, kPanBase - kNest, sizes.panFacets), {}, 0.5, -kBow, kPanTail, 0.0};
	shape.cap = Triangulated (shape.head);
	return shape;
}

// File de tuiles d'axe `axis`, en pas de canal, des rangs `first` a `last`. Deux coupes par rang, la tete et le bout bas ; le bout
// bas d'un rang et la tete du suivant sont au meme V : la bande qui les joint est le ressaut.
Solid Column (const Panel &panel, const TileShape &shape, double axis, int first, int last)
{
	const unsigned n = static_cast<unsigned> (shape.head.size ());
	Solid s;
	const auto ring = [&] (const Section &section, int row) {
		for (const Point2 &p : section)
		{
			const double x = p[0] / std::fabs (section.back ()[0]);
			const double u = (axis + p[0]) * kPitch, v = (row + shape.phase + shape.bow * (1.0 - x * x)) * kRow;
			s.points.push_back (panel.origin + u * panel.perU + v * panel.perV + p[1] * panel.normal);
		}
	};
	for (int row = first; row < last; ++row)
	{
		ring (shape.head, row);
		ring (shape.tail, row + 1);
	}
	const unsigned end = static_cast<unsigned> (s.points.size ()) - n;
	for (const Triangle &t : shape.cap)
	{
		s.faces.push_back (t);
		s.faces.push_back ({end + t[0], end + t[2], end + t[1]});
	}
	for (unsigned a = 0; a < end; a += n)
		for (unsigned i = 0; i < n; ++i)
		{
			const unsigned j = (i + 1) % n;
			s.faces.push_back ({a + i, a + j + n, a + j});
			s.faces.push_back ({a + i, a + i + n, a + j + n});
		}
	if (Volume (s) < 0.0)
		for (Triangle &t : s.faces)
			std::swap (t[1], t[2]);
	return s;
}

std::vector<Point2> ClippedPolygon (const std::vector<Point2> &polygon, const std::array<double, 3> &line)
{
	std::vector<Point2> out;
	for (std::size_t i = 0; i < polygon.size (); ++i)
	{
		const Point2 &p = polygon[i], &q = polygon[(i + 1) % polygon.size ()];
		const double dp = line[0] * p[0] + line[1] * p[1] - line[2], dq = line[0] * q[0] + line[1] * q[1] - line[2];
		if (dp <= 0.0)
			out.push_back (p);
		if ((dp < 0.0 && dq > 0.0) || (dp > 0.0 && dq < 0.0))
			out.push_back ({p[0] + dp / (dp - dq) * (q[0] - p[0]), p[1] + dp / (dp - dq) * (q[1] - p[1])});
	}
	return out;
}

std::array<double, 2> Range (const std::vector<Point2> &polygon, std::size_t k)
{
	std::array<double, 2> r = {1e300, -1e300};
	for (const Point2 &p : polygon)
		r = {std::min (r[0], p[k]), std::max (r[1], p[k])};
	return r;
}

// Retire les morceaux que les coupes detachent sans prise dans le corps : le bout d'un rang, au-dessus du ressaut, le long d'une arete.
void DropLoose (Solid &s, const Part &body)
{
	std::vector<unsigned> root (s.points.size ());
	std::iota (root.begin (), root.end (), 0u);
	const auto top = [&root] (unsigned v) {
		while (root[v] != v)
			v = root[v] = root[root[v]];
		return v;
	};
	for (const Triangle &t : s.faces)
	{
		root[top (t[1])] = top (t[0]);
		root[top (t[2])] = top (t[0]);
	}
	std::vector<bool> held (s.points.size (), false);
	for (unsigned v = 0; v < s.points.size (); ++v)
		if (!held[top (v)] && Contains (body, s.points[v]) && Contains (body, s.points[v] + Point3 {0.0, 0.0, kHold}))
			held[top (v)] = true;
	const auto loose = [&] (const Triangle &t) { return !held[top (t[0])]; };
	if (std::none_of (s.faces.begin (), s.faces.end (), loose))
		return;
	s.faces.erase (std::remove_if (s.faces.begin (), s.faces.end (), loose), s.faces.end ());
	Tidy (s);
}

// Remplissage sous les tuiles qui couvrent `edge`, entre `panel` et `other` : deux ailes de section constante, plus etroites vers un bout
// ou leur pan se ferme. `level` : rang du dessus parmi ceux des remplissages voisins ; `into` : le bout touche un mur, au debut et a la fin.
// Les faces de la moitie `other` suivent celles de la moitie `panel`, dont `firsts` recoit le nombre.
Solid RidgeFill (const Panel &panel, const Panel &other, const Edge &edge, int level, const std::array<bool, 2> &into, std::size_t &firsts)
{
	const Point3 axis = Unit (edge.to - edge.from);
	const double length = Length (edge.to - edge.from);
	const std::array<const Panel *, 2> sides = {&panel, &other};
	// Pente de chaque aile a chaque bout : largeur du pan par metre d'arete, infinie si l'angle n'est pas aigu.
	std::array<std::array<double, 2>, 2> opening;
	std::array<Point3, 2> inward;
	std::array<bool, 2> acute = {false, false}, crossed = {false, false};
	for (std::size_t s = 0; s < 2; ++s)
	{
		inward[s] = s == 0 ? Cross (sides[s]->normal, axis) : Cross (axis, sides[s]->normal);
		opening[s] = {std::numeric_limits<double>::infinity (), std::numeric_limits<double>::infinity ()};
		for (const Edge &e : sides[s]->edges)
			for (std::size_t end = 0; end < 2; ++end)
			{
				const Point3 corner = end == 0 ? edge.from : edge.to, along = (end == 0 ? 1.0 : -1.0) * axis;
				const bool here = Length (e.from - corner) < 1e-6, there = Length (e.to - corner) < 1e-6;
				if (here == there)
					continue;
				const Point3 d = Unit ((here ? e.to : e.from) - corner);
				if (const double run = Dot (d, along), rise = Dot (d, inward[s]); rise > 1e-6 && run > 1e-3)
				{
					opening[s][end] = std::min (opening[s][end], rise / run);
					acute[end] = true;
					crossed[end] = crossed[end] || e.covered;
				}
			}
	}
	std::array<double, 2> ends;
	for (std::size_t end = 0; end < 2; ++end)
		ends[end] = into[end] ? -kFillTrim : crossed[end] ? -kFillCross : acute[end] ? kFillCorner : kFillTrim;
	std::vector<double> stations = {ends[0], length - ends[1]};
	std::array<double, 2> full;   // largeurs des ailes, dans leur pan
	for (std::size_t k = 0; k < 2; ++k)
	{
		full[k] = -kFillWide / Dot (edge.plane.n, inward[k]) * (k == 0 ? 1.0 : -1.0);
		if (std::isfinite (opening[k][0]))
			stations.push_back (full[k] / opening[k][0]);
		if (std::isfinite (opening[k][1]))
			stations.push_back (length - full[k] / opening[k][1]);
	}
	std::sort (stations.begin (), stations.end ());
	std::vector<double> kept;
	for (const double at : stations)
		if (at >= ends[0] && at <= length - ends[1] && (kept.empty () || at > kept.back () + 2.0 * kShort))
			kept.push_back (at);
	Solid s;
	if (kept.size () < 2)
		return s;
	const Point3 lean = Unit (panel.normal + other.normal);
	const double top = kFillTop - level * kFillStep, base = kFillBase - level * kFillStep;
	for (const double at : kept)
	{
		const Point3 on = edge.from + at * axis;
		const auto wing = [&] (std::size_t k, double h) {
			double wide = full[k];
			if (std::isfinite (opening[k][0]))
				wide = std::min (wide, opening[k][0] * at);
			if (std::isfinite (opening[k][1]))
				wide = std::min (wide, opening[k][1] * (length - at));
			wide = std::max (wide, kFillLeast);
			return on + wide * inward[k] + h * sides[k]->normal;
		};
		const double slant = Dot (lean, panel.normal);
		for (const Point3 &p : {on + (top / slant) * lean, wing (0, top), wing (0, base), on + (base / slant) * lean, wing (1, base), wing (1, top)})
			s.points.push_back (p);
	}
	const unsigned end = static_cast<unsigned> (s.points.size ()) - 6;
	const auto quad = [&s] (unsigned a, unsigned b, unsigned c, unsigned d) {
		s.faces.push_back ({a, b, c});
		s.faces.push_back ({a, c, d});
	};
	const auto half = [&] (const std::array<unsigned, 4> &q) {   // de l'arete au bout de l'aile, puis retour par dessous
		quad (q[0], q[1], q[2], q[3]);
		quad (end + q[0], end + q[3], end + q[2], end + q[1]);
		for (unsigned a = 0; a < end; a += 6)
			for (unsigned i = 0; i < 3; ++i)
				quad (a + q[i], a + q[i] + 6, a + q[i + 1] + 6, a + q[i + 1]);
	};
	half ({0, 1, 2, 3});
	firsts = s.faces.size ();
	half ({3, 4, 5, 0});
	if (Volume (s) < 0.0)
		for (Triangle &t : s.faces)
			std::swap (t[1], t[2]);
	return s;
}

// Ajoute a `solids` les files de forme `shape` du pan, sur le corps abaisse `body`.
void LayColumns (const Part &body, const Panel &panel, const TileShape &shape, std::vector<Solid> &solids)
{
	std::vector<Point2> outline;   // en (U, V)
	for (const Edge &edge : panel.edges)
	{
		const Point3 d = edge.from - panel.uv.point;
		outline.push_back ({panel.uv.at[0] + Dot (panel.uv.alongU, d), panel.uv.at[1] + Dot (panel.uv.alongV, d)});
	}
	// Part du pan que les tuiles couvrent, sans leurs debords : une file qui n'y a pas de largeur flotterait.
	std::vector<Point2> held = outline;
	for (const Edge &edge : panel.edges)
		if (edge.reach < 0.0)
			held = ClippedPolygon (held, {Dot (edge.plane.n, panel.perU), Dot (edge.plane.n, panel.perV), edge.plane.limit - Dot (edge.plane.n, panel.origin)});
	if (held.size () < 3)
		return;
	const double centre = shape.phase == 0.0 ? 0.5 : 0.0;   // axe d'un couvrant a un demi-pas du bord de l'image, d'un courant au bord
	const std::array<double, 2> wide = Range (outline, 0);
	const int first = static_cast<int> (std::floor (wide[0] / kPitch)) - 1, last = static_cast<int> (std::ceil (wide[1] / kPitch)) + 1;
	const double pitch = Length (panel.perU);
	for (int k = first; k <= last; ++k)
	{
		const double axis = k + centre, u0 = (axis - shape.half) * kPitch, u1 = (axis + shape.half) * kPitch;
		const auto strip = [&] (const std::vector<Point2> &polygon, double margin) {
			return ClippedPolygon (ClippedPolygon (polygon, {-1.0, 0.0, margin - u0}), {1.0, 0.0, u1 + margin});
		};
		const std::vector<Point2> under = strip (held, 0.0);
		if (under.size () < 3)
			continue;
		const std::array<double, 2> across = Range (under, 0), along = Range (under, 1);
		if ((across[1] - across[0]) * pitch < kNarrow || (along[1] - along[0]) * Length (panel.perV) < kNarrow)
			continue;
		// Les bouts de la file tombent hors du pan : les plans de coupe les retirent.
		constexpr double kMargin = 0.15;
		const std::array<double, 2> rows = Range (strip (outline, 0.06), 1);
		Solid solid = Column (panel, shape, axis, static_cast<int> (std::floor ((rows[0] - kMargin) / kRow - shape.phase)) - 1,
		                      static_cast<int> (std::ceil ((rows[1] + kMargin) / kRow - shape.phase)) + 1);
		for (const Edge &edge : panel.edges)
			if (!solid.faces.empty ())
				solid = Clipped (solid, {edge.plane.n, edge.plane.limit + shape.reach});
		for (const Plane &tip : panel.tips)
			if (!solid.faces.empty ())
				solid = Clipped (solid, {tip.n, tip.limit + shape.reach});
		DropLoose (solid, body);
		if (!solid.faces.empty ())
			solids.push_back (std::move (solid));
	}
}

} // namespace

void CheckPrintScale (double scale)
{
	if (!std::isfinite (scale) || !(scale >= 1.0) || !(scale <= 1000.0))
		throw std::invalid_argument ("Echelle d'impression hors de [1, 1000]");
}

TileReliefSizes SizeTileRelief (const TileReliefOptions &options)
{
	CheckPrintScale (options.scale);
	if (!std::isfinite (options.minDetail) || !(options.minDetail >= 0.01) || !(options.minDetail <= 2.0))
		Refuse ("detail minimal hors de [0.01, 2] mm");
	const double detail = options.minDetail * options.scale / 1000.0;   // m
	const double radius = kCoverTail * kPitch;
	if (detail > radius + 1e-12)
	{
		std::ostringstream motif;
		motif << "au 1/" << options.scale << ", la demi-largeur d'une tuile ne mesure que " << std::setprecision (2) << radius * 1000.0 / options.scale
		      << " mm, moins que le detail minimal ; imprimer plus grand ou reduire ce detail";
		Refuse (motif.str ());
	}
	TileReliefSizes sizes;
	sizes.lap = std::min (kMostLap, std::max (kNaturalLap, detail));
	sizes.lapBounded = detail > kMostLap;
	sizes.tolerance = detail / 10.0;
	const double turn = std::acos (1.0 - std::min (0.5, sizes.tolerance / radius));
	sizes.coverFacets = std::clamp (2 * static_cast<int> (std::ceil (kPi / (4.0 * turn))), 6, 24);
	sizes.panFacets = std::max (4, 2 * ((sizes.coverFacets + 2) / 4));
	return sizes;
}

TileReliefReport AddTileRelief (const MeshSink &in, const TileReliefOptions &options, MeshSink &out)
{
	TileReliefReport report;
	report.sizes = SizeTileRelief (options);
	if (!out.Parts ().empty ())
		throw std::logic_error ("Relief des tuiles : sortie non vide");
	std::vector<Part> parts;
	for (const MeshPart &part : in.Parts ())
		parts.push_back (PartOf (in, part));
	for (Part &part : parts)
	{
		std::vector<std::vector<int>> neighbour;
		FindPanels (part, neighbour);
		PlaceEdges (part, parts, neighbour);
	}
	std::vector<Part> bodies = parts;   // abaisses
	for (Part &body : bodies)
	{
		for (std::size_t v = 0; v < body.drop.size (); ++v)
			if (body.drop[v] > 0.0)
				body.points[v][2] -= body.drop[v];
		out.Append (*classical::MakeTriangleMesh (body.points, body.faces), {}, body.part->terminal, body.part->tag);
	}
	const TileShape cover = CoverShape (report.sizes), pan = PanShape (report.sizes);
	for (const Part &body : bodies)
		for (const Panel &panel : body.panels)
		{
			++report.panels;
			std::vector<Solid> solids;
			LayColumns (body, panel, pan, solids);
			LayColumns (body, panel, cover, solids);
			for (const Solid &solid : solids)
			{
				RomanPiece piece;
				piece.matters.assign (solid.faces.size (), Matter::Tile);
				piece.uv.surfaces = {panel.uv};
				piece.uv.ofFace.assign (solid.faces.size (), 0);
				out.Append (*classical::MakeTriangleMesh (solid.points, solid.faces), {}, kTileReliefPiece, std::move (piece));
				++report.shells;
				report.triangles += solid.faces.size ();
			}
		}
	for (const Part &part : parts)
	{
		std::vector<std::vector<int>> levels (part.panels.size ());   // des remplissages poses, par pan
		for (std::size_t i = 0; i < part.panels.size (); ++i)
			for (const Edge &edge : part.panels[i].edges)
			{
				if (!edge.covered || edge.next <= static_cast<int> (i))
					continue;
				const std::size_t j = static_cast<std::size_t> (edge.next);
				const auto taken = [&] (int level) { return std::count (levels[i].begin (), levels[i].end (), level) + std::count (levels[j].begin (), levels[j].end (), level) != 0; };
				int level = 0;
				while (taken (level))
					++level;
				levels[i].push_back (level);
				levels[j].push_back (level);
				const Point3 axis = Unit (edge.to - edge.from);
				const auto walled = [&] (const Point3 &p) {
					return std::any_of (parts.begin (), parts.end (), [&] (const Part &wall) { return &wall != &part && !wall.ridge && Contains (wall, p); });
				};
				const std::array<bool, 2> into = {walled (edge.from - 0.02 * axis - Point3 {0.0, 0.0, 0.02}), walled (edge.to + 0.02 * axis - Point3 {0.0, 0.0, 0.02})};
				std::size_t firsts = 0;
				const Solid solid = RidgeFill (part.panels[i], part.panels[j], edge, level, into, firsts);
				if (solid.faces.empty ())
					continue;
				RomanPiece piece;
				piece.matters.assign (solid.faces.size (), Matter::Tile);
				piece.uv.surfaces = {part.panels[i].uv, part.panels[j].uv};
				piece.uv.ofFace.assign (solid.faces.size (), 1);
				std::fill_n (piece.uv.ofFace.begin (), firsts, 0u);
				out.Append (*classical::MakeTriangleMesh (solid.points, solid.faces), {}, kRidgeFillPiece, std::move (piece));
				++report.fills;
				report.triangles += solid.faces.size ();
			}
	}
	return report;
}

} // namespace cgarchi::shape_grammar
