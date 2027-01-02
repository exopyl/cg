#include <cgarchi/gothic_vault.h>

#include <algorithm>
#include <array>
#include <cmath>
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
constexpr double kFootGrip = 0.05;        // m : une nervure entre dans le tailloir
constexpr double kBackGrip = 0.09;        // m : le dos d'une nervure depasse l'extrados, de moins que l'epaisseur d'un voutain,
constexpr double kFlare = 0.02;           // m : et deborde ses flancs
constexpr double kInset = 0.06;           // m : le voutain entre dans la nervure, compte en travers d'elle
constexpr double kRidgeClear = 0.2;       // m : du dernier rang a la ligne de clef, le long de l'ogive
constexpr double kWallStagger = 0.01;     // m : dans un mur, sommier, voutain et formeret s'arretent dans trois plans
constexpr double kWebDrop = 0.3;          // m : depart des voutains, sous le lit superieur du sommier ;
constexpr double kWebDropLeast = 0.15;    // m : au moins
constexpr double kWebClear = 0.12;        // m : deux nervures sont degagees a cette distance l'une de l'autre
constexpr double kStartStep = 0.01;       // m : pas de la recherche de ce depart
constexpr double kTallest = 100.0;        // m : des arcs, de la naissance au sommet ; borne aussi cette recherche
constexpr double kSpringerGrip = 0.03;    // m : le sommier entre dans le tailloir
constexpr double kSpringerAhead = 0.02;   // m : il passe devant l'extrados des arcs et deborde leurs flancs,
constexpr double kSpringerBehind = 0.04;  // m : puis se retire dans le voutain,
constexpr double kSpringerTop = 0.12;     // m : au-dessus de son lit superieur
constexpr double kSpringerMin = 0.04;     // m : un point du sommier reste devant son angle
constexpr double kSunkGrip = 0.12;        // m : derriere un pied d'ogive pris dans un mur, demi-largeur comprise
constexpr double kFlatTurn = 1e-3;        // sinus de l'angle de deux cotes : en dessous, le coin est plat ; et m, ecart de leurs rives
constexpr double kSeatMargin = 0.01;      // m : du pied d'une nervure au bord du tailloir
constexpr double kKeyGrip = 0.02;         // m : une branche s'arrete dans le cylindre de la clef
constexpr double kKeyBelow = 0.05;        // m : saillie de la clef sous les ogives
constexpr double kKeyAbove = 0.15;        // m : au-dessus du voutain, a la clef
constexpr double kFoldShare = 0.6;        // part du premier pas d'un rang que le pli de l'extrados prend au plus
constexpr double kEndPart = 0.6;          // de l'epaisseur d'un voutain, a son bout sur l'ogive
constexpr double kEdgeSkew = 0.5;         // plancher du cosinus entre la normale d'un voutain et le rayon de l'arc
constexpr int    kKeySides = 12;
constexpr int    kMostParts = 64;         // rangs, ou pas d'un rang
constexpr std::size_t kSpringerSides = 5;

[[noreturn]] void Refuse (const std::string &motif)
{
	throw std::invalid_argument ("voute : " + motif);
}

Point2 Minus (const Point2 &a, const Point2 &b) { return {a[0] - b[0], a[1] - b[1]}; }
Point2 Along (const Point2 &p, const Point2 &d, double s) { return {p[0] + d[0] * s, p[1] + d[1] * s}; }
double Dot (const Point2 &a, const Point2 &b) { return a[0] * b[0] + a[1] * b[1]; }
double Cross (const Point2 &a, const Point2 &b) { return a[0] * b[1] - a[1] * b[0]; }
Point2 Left (const Point2 &d) { return {-d[1], d[0]}; }

Point2 Unit (const Point2 &a, const char *what)
{
	const double l = std::hypot (a[0], a[1]);
	if (!std::isfinite (l) || !(l > 1e-6))
		Refuse (std::string (what) + " sans longueur");
	return {a[0] / l, a[1] / l};
}

Point3 Minus (const Point3 &a, const Point3 &b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
Point3 Plus (const Point3 &a, const Point3 &b, double t) { return {a[0] + t * b[0], a[1] + t * b[1], a[2] + t * b[2]}; }
double Dot (const Point3 &a, const Point3 &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
Point3 Cross (const Point3 &a, const Point3 &b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
double Length (const Point3 &a) { return std::sqrt (Dot (a, a)); }
Point3 Unit (const Point3 &a)
{
	const double l = Length (a);
	return {a[0] / l, a[1] / l, a[2] / l};
}

// Point de l'extrados dans le plan de l'arc : `s` depuis son origine, `z` au-dessus de la naissance ; (os, oz), direction
// unitaire vers l'exterieur ; `depth`, de l'extrados a l'intrados le long de cette direction.
struct Station
{
	double s = 0.0, z = 0.0, os = 0.0, oz = 0.0, depth = 0.0;
};

// Demi-arc, du pied `foot` vers son sommet, dans la direction `dir`.
struct HalfRib
{
	Point2               foot {}, dir {};
	std::vector<Station> stations;   // pied, milieu du sommier, depart du voutain, puis pas egaux jusqu'au sommet

	Point3 At (std::size_t i, double springing) const
	{
		const Point2 p = Along (foot, dir, stations[i].s);
		return {p[0], p[1], springing + stations[i].z};
	}
	Point3 Outward (std::size_t i) const { return {dir[0] * stations[i].os, dir[1] * stations[i].os, stations[i].oz}; }
	// Recul de l'extrados a la hauteur `z`, sur la ligne brisee des points.
	double Recess (double z) const
	{
		for (std::size_t i = 1; i < stations.size (); ++i)
			if (z <= stations[i].z)
			{
				const Station &a = stations[i - 1], &b = stations[i];
				return a.s + (b.s - a.s) * std::clamp ((z - a.z) / (b.z - a.z), 0.0, 1.0);
			}
		return stations.back ().s;
	}
};

constexpr std::size_t kWebStart = 2;   // rang du depart des voutains dans HalfRib::stations

// Hauteur du lit superieur du tas de charge : l'extrados y quitte l'aplomb de l'intrados a la naissance.
double SpringerHeight (const PointedArc &arc, double depth)
{
	const double outer = arc.Radius (), inner = outer - depth;
	if (!(inner > 0.0))
		Refuse ("nervure plus haute que le rayon de son arc");
	return arc.raise + outer * std::sin (std::acos (inner / outer));
}

HalfRib HalfOf (const Point2 &foot, const Point2 &dir, const PointedArc &arc, double depth, double start, int courses)
{
	const double radius = arc.Radius (), sweep = arc.Sweep (), total = arc.raise + radius * sweep, centre = radius - arc.span / 2.0;
	if (!std::isfinite (arc.raise) || arc.raise < 0.0)
		Refuse ("relevement negatif");
	if (!(start < arc.raise + arc.rise) || !(radius - depth > centre))
		Refuse ("arc trop petit pour sa nervure ou pour son sommier");
	const double first = start <= arc.raise ? start : arc.raise + radius * std::asin ((start - arc.raise) / radius);
	HalfRib half {foot, dir, {}};
	const auto add = [&] (double length) {
		if (length <= arc.raise)
			half.stations.push_back ({0.0, length, -1.0, 0.0, depth});
		else
		{
			const double angle = (length - arc.raise) / radius;
			half.stations.push_back ({radius * (1.0 - std::cos (angle)), arc.raise + radius * std::sin (angle), -std::cos (angle), std::sin (angle), depth});
		}
	};
	add (0.0);
	add (first / 2.0);
	for (int i = 0; i + 1 < courses; ++i)
		add (first + (total - first) * i / (courses - 1));
	// Au sommet, joint d'aplomb : l'intrados y est a la hauteur ou son cercle coupe l'axe.
	const double inner = radius - depth;
	half.stations.push_back ({arc.span / 2.0, arc.raise + arc.rise, 0.0, 1.0, arc.rise - std::sqrt (inner * inner - centre * centre)});
	return half;
}

void AddQuad (Solid &s, unsigned a, unsigned b, unsigned c, unsigned d)
{
	s.triangles.push_back ({a, b, c});
	s.triangles.push_back ({a, c, d});
}

double SignedVolume (const Solid &s)
{
	double sum = 0.0;
	for (const std::array<unsigned, 3> &t : s.triangles)
		sum += Dot (Minus (s.points[t[0]], s.points[0]), Cross (Minus (s.points[t[1]], s.points[0]), Minus (s.points[t[2]], s.points[0])));
	return sum;
}

// Anneaux de meme nombre de points, joints de proche en proche et fermes aux deux bouts, en eventail depuis `apex`.
Solid Loft (const std::vector<std::vector<Point3>> &rings, unsigned apex)
{
	Solid s;
	const unsigned n = static_cast<unsigned> (rings.front ().size ()), last = static_cast<unsigned> (rings.size () - 1) * n;
	for (const std::vector<Point3> &ring : rings)
		s.points.insert (s.points.end (), ring.begin (), ring.end ());
	for (unsigned j = 0; j < last; j += n)
		for (unsigned i = 0; i < n; ++i)
			AddQuad (s, j + i, j + (i + 1) % n, j + n + (i + 1) % n, j + n + i);
	for (unsigned i = 1; i + 1 < n; ++i)
	{
		const unsigned a = (apex + i) % n, b = (apex + i + 1) % n;
		s.triangles.push_back ({apex, b, a});
		s.triangles.push_back ({last + apex, last + a, last + b});
	}
	if (SignedVolume (s) < 0.0)
		for (std::array<unsigned, 3> &t : s.triangles)
			std::swap (t[1], t[2]);
	return s;
}

// ---------------------------------------------------------------- voutains

// Nervure qui porte un voutain par son flanc, a `lateral` de son axe : positif a gauche de sa marche.
struct Bearing
{
	const HalfRib *rib;
	double         lateral;

	Bearing Inset () const { return {rib, lateral > 0.0 ? lateral - kInset : lateral + kInset}; }
	Point2 Toward () const { return Along ({}, Left (rib->dir), lateral > 0.0 ? 1.0 : -1.0); }
	// Arete du flanc et de l'extrados.
	Point3 Shoulder (std::size_t station, double springing) const
	{
		const Point3 p = rib->At (station, springing);
		const Point2 at = Along ({p[0], p[1]}, Left (rib->dir), lateral);
		return {at[0], at[1], p[2]};
	}
};

// Demi-panneau : sa rive et sa diagonale, du meme coin vers la ligne de clef.
struct HalfWeb
{
	Bearing edge, diagonal;

	HalfWeb Inset () const { return {edge.Inset (), diagonal.Inset ()}; }
};

// Rencontre des deux flancs qui portent la ligne de clef ; a la hauteur de l'extrados, dont elle est un peu en deca du sommet.
Point3 KeyShoulder (const HalfWeb &first, const HalfWeb &second, double springing)
{
	const Point2 a = first.diagonal.Toward (), b = second.diagonal.Toward ();
	const double reach = std::fabs (first.diagonal.lateral) / (1.0 + Dot (a, b));
	const std::size_t last = first.diagonal.rib->stations.size () - 1;
	const Point3 key = first.diagonal.rib->At (last, springing);
	const Point2 aside = {reach * (a[0] + b[0]), reach * (a[1] + b[1])};
	double z = key[2];
	for (const Bearing *bearing : {&first.diagonal, &second.diagonal})
	{
		const Station &end = bearing->rib->stations[last], &before = bearing->rib->stations[last - 1];
		z = std::min (z, key[2] + Dot (aside, bearing->rib->dir) * (end.z - before.z) / (end.s - before.s));
	}
	return {key[0] + aside[0], key[1] + aside[1], z};
}

constexpr double kFlatDoming = 1e-6;   // m : en dessous, rangs droits

// Cercle commun des rangs ; rayon infini : rangs droits.
struct Doming
{
	double radius = HUGE_VAL;

	double At (double chord, double u) const
	{
		if (!std::isfinite (radius))
			return 0.0;
		const double x = chord * (u - 0.5);
		return std::sqrt (radius * radius - x * x) - std::sqrt (radius * radius - chord * chord / 4.0);
	}
};

// Rangs de la premiere moitie, ligne de clef, rangs de la seconde ; colonnes de la rive a la diagonale. Un rang joint les points de meme
// rang des deux nervures, de kInset en deca de chaque flanc. Contre un mur, ou il longe presque l'ogive, il va de flanc a flanc, puis en travers
// des deux nervures, sur leur extrados : jusqu'a la rive d'un cote, de kInset de l'autre. `aside` : VaultBay::ridgeAside.
VaultPiece WebOf (const HalfWeb &first, const HalfWeb &second, bool wall, double springing, const Doming &doming, double thickness, int steps, double aside)
{
	struct Row
	{
		const HalfWeb *half;
		std::size_t    station;
	};
	std::vector<Row> rows;
	const std::size_t top = first.edge.rib->stations.size () - 1;
	// Un rang trop pres de la ligne de clef, qui commence en deca de la clef, la croiserait.
	const Point3 shoulder = KeyShoulder (first, second, 0.0);
	const auto apart = [&] (const HalfWeb &half, std::size_t i) {
		const HalfRib &rib = *half.diagonal.rib;
		double clear = kRidgeClear;
		if (aside > 0.0)
		{
			const Point3 apex = half.edge.rib->At (top, 0.0);
			const Point2 line = Unit (Minus (Point2 {shoulder[0], shoulder[1]}, {apex[0], apex[1]}), "ligne de clef");
			// Dans un voutain court, des rangs restent en deca de la garde.
			const double room = Dot (Minus ({shoulder[0], shoulder[1]}, rib.foot), rib.dir) - rib.stations[kWebStart].s;
			clear = std::max (clear, std::min (aside / std::max (std::fabs (Cross (line, rib.dir)), 0.05), 0.6 * room));
		}
		return Dot (Minus ({shoulder[0], shoulder[1]}, rib.foot), rib.dir) - rib.stations[i].s > clear;
	};
	for (std::size_t i = kWebStart; i < top; ++i)
		if (apart (first, i))
			rows.push_back ({&first, i});
	const std::size_t ridge = rows.size ();
	rows.push_back ({&first, top});
	for (std::size_t i = top; i-- > kWebStart;)
		if (apart (second, i))
			rows.push_back ({&second, i});

	if (ridge == 0 || ridge + 1 == rows.size ())
		Refuse ("voutain trop court pour un rang");

	const std::size_t borders = wall ? 1 : 0, across = static_cast<std::size_t> (steps) + 2 * borders, columns = across + 1;
	std::vector<double> parts (columns, 0.0);   // place d'une colonne d'un flanc a l'autre
	for (std::size_t j = borders; j < columns; ++j)
		parts[j] = std::min (1.0, static_cast<double> (j - borders) / steps);
	const HalfWeb inner[] = {first.Inset (), second.Inset ()};
	std::vector<Point3> below;
	for (std::size_t r = 0; r < rows.size (); ++r)
	{
		const HalfWeb &half = *rows[r].half;
		const std::size_t station = rows[r].station;
		const auto end = [&] (const HalfWeb &a, const HalfWeb &b, const HalfWeb &own) {
			return r == ridge ? KeyShoulder (a, b, springing) : own.diagonal.Shoulder (station, springing);
		};
		const HalfWeb &inside = inner[r <= ridge ? 0 : 1], &span = wall ? half : inside;
		const Point3 deep = end (inner[0], inner[1], inside), p = span.edge.Shoulder (station, springing), q = wall ? end (first, second, half) : deep;
		const Point3 chord = Minus (q, p);
		const double length = Length (chord);
		// Garde de la racine : la ligne de clef, plus longue que les rangs, a deja borne le bombement.
		if (!(length / 2.0 < doming.radius))
			Refuse ("rang plus long que le cercle des rangs");
		if (wall)
			below.push_back (half.edge.rib->At (station, springing));
		for (std::size_t j = borders; j < columns - borders; ++j)
		{
			Point3 at = Plus (p, chord, parts[j]);
			if (j > borders && j + borders < across)
				at[2] += doming.At (length, parts[j]);
			below.push_back (at);
		}
		if (wall)
			below.push_back (deep);
	}
	const auto rank = [columns] (std::size_t r, std::size_t j) { return r * columns + j; };
	const unsigned lift = static_cast<unsigned> (below.size ());
	VaultPiece piece;
	piece.role = VaultRole::Web;
	piece.solid.points = below;
	// Normale au point (r, j), par ses voisins des colonnes `from` et `to`.
	const auto between = [&] (std::size_t low, std::size_t high, std::size_t r, std::size_t j, std::size_t from, std::size_t to) {
		return Unit (Cross (Minus (below[rank (high, j)], below[rank (low, j)]), Minus (below[rank (r, to)], below[rank (r, from)])));
	};
	// Avec `aside`, la normale de la ligne de clef est la bissectrice de ses deux pans, et `pitch` le cosinus de l'angle qu'elle fait avec eux.
	double pitch = 1.0;
	const auto normal = [&] (std::size_t r, std::size_t j, std::size_t from, std::size_t to) {
		pitch = 1.0;
		if (!(aside > 0.0) || r != ridge)
			return between (r == 0 ? 0 : r - 1, std::min (r + 1, rows.size () - 1), r, j, from, to);
		const Point3 before = between (r - 1, r, r, j, from, to), after = between (r, r + 1, r, j, from, to), crest = Unit (Plus (before, after, 1.0));
		pitch = Dot (before, crest);
		return crest;
	};
	for (std::size_t r = 0; r < rows.size (); ++r)
		for (std::size_t j = 0; j < columns; ++j)
		{
			double most = HUGE_VAL;     // longueur la plus grande de `shift`
			Point3 shift {}, face {};   // direction de l'epaisseur ; normale de la face dont elle tient l'epaisseur
			if (wall && (j <= 1 || j + 2 >= columns))
			{
				// Pli au flanc d'une nervure : sur l'extrados, le long de la bissectrice. La bande qui traverse la nervure suit le pli, et
				// celle du mur reste dans le plan de la rive.
				const bool edge = j <= 1;
				const Point3 out = (edge ? rows[r].half->edge : rows[r].half->diagonal).rib->Outward (rows[r].station);
				face = edge ? normal (r, 1, 1, 2) : normal (r, columns - 2, columns - 3, columns - 2);
				shift = j == 0 ? out : Unit (Plus (out, face, 1.0));
				// Un premier rang court : le pli ne passe pas le point voisin du rang.
				const Point3 aside = Minus (below[rank (r, edge ? 2 : columns - 3)], below[rank (r, edge ? 1 : columns - 2)]);
				if (const double drift = Dot (shift, aside) / Dot (aside, aside); drift > 0.0)
					most = kFoldShare / drift;
			}
			else
				shift = face = normal (r, j, j == 0 ? 0 : j - 1, std::min (j + 1, across));
			// Au bout de cette bande, moins epais : les deux voutains d'une ogive s'y croisent sans se confondre.
			const double part = wall && j == across ? kEndPart : 1.0;
			piece.solid.points.push_back (Plus (below[rank (r, j)], shift, part * std::min (most, thickness / std::max (pitch * Dot (face, shift), kEdgeSkew))));
		}

	std::vector<std::array<unsigned, 3>> faces;
	for (std::size_t r = 0; r + 1 < rows.size (); ++r)
		for (std::size_t j = 0; j < across; ++j)
		{
			const unsigned a = static_cast<unsigned> (rank (r, j)), b = static_cast<unsigned> (rank (r + 1, j)), c = b + 1, d = a + 1;
			// Cosinus du pli d'un quadrilatere gauche, coupe de p a q ; `s` et `t` sont ses deux autres coins.
			const auto fold = [&] (unsigned p, unsigned q, unsigned s, unsigned t) {
				const Point3 cut = Minus (below[q], below[p]);
				return Dot (Unit (Cross (cut, Minus (below[s], below[p]))), Unit (Cross (Minus (below[t], below[p]), cut)));
			};
			// Les deux moities sont coupees en miroir ; avec `aside`, chaque quadrilatere l'est la ou son pli est le plus faible.
			const bool mirrored = aside > 0.0 && (r < ridge ? fold (b, d, a, c) > fold (a, c, d, b) + 1e-3 : fold (a, c, d, b) > fold (b, d, a, c) + 1e-3);
			if ((r < ridge) != mirrored)
				faces.insert (faces.end (), {{a, b, c}, {a, c, d}});
			else
				faces.insert (faces.end (), {{a, b, d}, {b, c, d}});
		}
	auto &triangles = piece.solid.triangles;
	for (const std::array<unsigned, 3> &t : faces)
		triangles.push_back ({t[0], t[2], t[1]});
	piece.intrados = triangles.size ();
	for (const std::array<unsigned, 3> &t : faces)
		triangles.push_back ({t[0] + lift, t[1] + lift, t[2] + lift});
	std::vector<unsigned> rim;
	for (std::size_t r = 0; r < rows.size (); ++r)
		rim.push_back (static_cast<unsigned> (rank (r, 0)));
	for (std::size_t j = 1; j < columns; ++j)
		rim.push_back (static_cast<unsigned> (rank (rows.size () - 1, j)));
	for (std::size_t r = rows.size () - 1; r-- > 0;)
		rim.push_back (static_cast<unsigned> (rank (r, across)));
	for (std::size_t j = across; j-- > 1;)
		rim.push_back (static_cast<unsigned> (rank (0, j)));
	for (std::size_t i = 0; i < rim.size (); ++i)
	{
		const unsigned a = rim[i], b = rim[(i + 1) % rim.size ()];
		// Un bout de voutain est gauche : coupe vers le dehors, il ne traverse pas l'extrados.
		const auto &at = piece.solid.points;
		const bool end = a / columns == b / columns;
		if (end && Dot (Cross (Minus (at[b], at[a]), Minus (at[b + lift], at[a])), Minus (at[a + lift], at[a])) > 0.0)
			AddQuad (piece.solid, b, b + lift, a + lift, a);
		else
			AddQuad (piece.solid, a, b, b + lift, a + lift);
	}

	// Developpement : U, longueur le long du rang ; V, longueur cumulee en travers, au milieu des rangs.
	std::vector<Point2> flat (below.size ());
	double girth = 0.0;
	for (std::size_t r = 0; r < rows.size (); ++r)
	{
		if (r > 0)
			girth += Length (Minus (below[rank (r, across / 2)], below[rank (r - 1, across / 2)]));
		for (std::size_t j = 0; j < columns; ++j)
			flat[rank (r, j)] = {j == 0 ? 0.0 : flat[rank (r, j - 1)][0] + Length (Minus (below[rank (r, j)], below[rank (r, j - 1)])), girth};
	}
	for (const std::array<unsigned, 3> &t : triangles)
	{
		const Point3 &p = piece.solid.points[t[0]];
		const Point3 facing = Unit (Cross (Minus (piece.solid.points[t[1]], p), Minus (piece.solid.points[t[2]], p)));
		const std::size_t at = t[0] % lift, r = at / columns;
		// Sens du rang, ramene dans le plan du triangle ; un chant perpendiculaire au rang se developpe selon la verticale.
		Point3 course = Minus (below[rank (r, across)], below[rank (r, 0)]);
		course = Plus (course, facing, -Dot (course, facing));
		if (!(Length (course) > 1e-3))
			course = Plus ({0.0, 0.0, 1.0}, facing, -facing[2]);
		const Point3 u = Unit (course), v = Cross (u, facing);
		const Point3 climb = Minus (below[rank (std::min (r + 1, rows.size () - 1), across / 2)], below[rank (r == 0 ? 0 : r - 1, across / 2)]);
		const double sense = Dot (v, climb) < 0.0 ? -1.0 : 1.0;
		piece.uv.ofFace.push_back (static_cast<unsigned> (piece.uv.surfaces.size ()));
		piece.uv.surfaces.emplace_back (romanesque::AffineUv {p, {flat[at][0], sense * flat[at][1]}, u, v});
	}
	return piece;
}

// ---------------------------------------------------------------- nervures

// Tailloir ou pose un pied de nervure : axe du support, direction du vaisseau, demi-largeur ; 0 : pied libre.
struct Seat
{
	Point2 axis {}, dir {};
	double half = 0.0;

	// Resserre une section en travers du vaisseau, au quart de sa largeur au plus, sans en confondre deux points.
	void Bring (std::vector<Point2> &section) const
	{
		if (!(half > 0.0))
			return;
		const Point2 across = Left (dir);
		double low = HUGE_VAL, high = -HUGE_VAL;
		for (const Point2 &p : section)
		{
			low = std::min (low, Dot (Minus (p, axis), across));
			high = std::max (high, Dot (Minus (p, axis), across));
		}
		const double most = half - kSeatMargin, least = std::min ((high - low) / 4.0, most);
		const double from = std::clamp (low, -most, most - least), to = std::clamp (high, from + least, most);
		for (Point2 &p : section)
		{
			const double lateral = Dot (Minus (p, axis), across);
			p = Along (p, across, from + (lateral - low) * (to - from) / (high - low) - lateral);
		}
	}
};

// Nervure en construction : section de `right` a `left` en travers de `dir`, un peu plus large au dos ; un formeret, `right` > 0, est
// droit cote mur.
struct RibPath
{
	Point2               origin {}, dir {};
	std::vector<Station> stations;
	double               right = 0.0, left = 0.0;

	std::vector<Point3> Ring (std::size_t i, double springing, const Seat &seat) const
	{
		const Station &st = stations[i];
		const bool foot = st.z <= 0.0;
		const std::array<Point2, kRibSection> profile = {Point2 {right, -st.depth}, Point2 {left, -st.depth}, Point2 {left + kFlare, kBackGrip},
		                                                 Point2 {right > 0.0 ? right : right - kFlare, kBackGrip}};
		std::vector<Point2> section;
		for (const Point2 &p : profile)
			section.push_back (Along (Along (origin, dir, st.s + st.os * p[1]), Left (dir), p[0]));
		if (foot)
			seat.Bring (section);
		std::vector<Point3> ring;
		for (std::size_t k = 0; k < section.size (); ++k)
			ring.push_back ({section[k][0], section[k][1], springing + st.z + st.oz * profile[k][1] - (foot ? kFootGrip : 0.0)});
		return ring;
	}
};

// Arc entier : la premiere moitie, puis la seconde a rebours.
std::vector<Station> WholeArc (const HalfRib &first, const HalfRib &second, double span)
{
	std::vector<Station> stations = first.stations;
	for (std::size_t i = second.stations.size () - 1; i-- > 0;)
	{
		Station st = second.stations[i];
		st.s = span - st.s;
		st.os = -st.os;
		stations.push_back (st);
	}
	return stations;
}

Station Between (const Station &a, const Station &b, double u)
{
	const auto mix = [u] (double x, double y) { return x + u * (y - x); };
	return {mix (a.s, b.s), mix (a.z, b.z), mix (a.os, b.os), mix (a.oz, b.oz), mix (a.depth, b.depth)};
}

// Branche d'ogive, arretee dans la clef sur son dernier segment.
std::vector<Station> ShortOfKey (std::vector<Station> stations, double gap)
{
	Station &end = stations.back ();
	const Station &before = stations[stations.size () - 2];
	end = Between (end, before, std::min (gap / (end.s - before.s), 0.9));
	return stations;
}

// Arc trace depuis un pied.
struct Trace
{
	Point2     foot {}, dir {};
	PointedArc arc;

	// Extrados a la hauteur `z`.
	Point2 At (double z) const
	{
		const double r = arc.Radius (), up = std::max (0.0, z - arc.raise);
		return Along (foot, dir, r - std::sqrt (std::max (0.0, r * r - up * up)));
	}
};

// Hauteur ou partent les voutains d'un coin, `least` au moins : la plus basse ou le flanc de l'ogive est degage de ceux de ses deux
// voisines. Plus bas, un rang irait a rebours.
double StartOf (double least, const Trace &diagonal, double half, const std::array<std::pair<Trace, double>, 2> &sides)
{
	double top = diagonal.arc.raise + diagonal.arc.rise;
	for (const auto &[trace, lateral] : sides)
		top = std::min (top, trace.arc.raise + trace.arc.rise);
	for (int i = 0; least + i * kStartStep < top; ++i)
	{
		const double z = least + i * kStartStep;
		bool clear = true;
		for (const auto &[trace, lateral] : sides)
		{
			const double sense = lateral > 0.0 ? 1.0 : -1.0;   // le voutain est a gauche de la rive qui part, a droite de celle qui arrive
			const Point2 inward = Along ({}, Left (trace.dir), sense), aside = Along ({}, Left (diagonal.dir), -sense);
			const Point2 row = Minus (Along (diagonal.At (z), aside, half), Along (trace.At (z), inward, std::fabs (lateral)));
			clear = clear && Dot (row, inward) > kWebClear && -Dot (row, aside) > kWebClear;
		}
		if (clear)
			return z;
	}
	Refuse ("nervures d'un coin confondues jusqu'a leur sommet");
}

// Deux cotes de mur sur une meme droite : un pied d'ogive au milieu d'un mur.
bool OnOneWall (const VaultSide &previous, const VaultSide &side)
{
	const Point2 along = Unit (Minus (side.to, side.from), "cote"), before = Unit (Minus (previous.to, previous.from), "cote");
	return previous.kind == VaultSideKind::Wall && side.kind == VaultSideKind::Wall && std::fabs (Cross (before, along)) <= kFlatTurn && Dot (before, along) > 0.0 &&
	       std::fabs (Cross (along, Minus (previous.to, side.from))) <= kFlatTurn && Dot (along, Minus (side.from, previous.to)) >= 0.0;
}

struct Corner
{
	bool   flat = false;                  // OnOneWall ; `angle` est alors le pied de l'ogive, ramene sur la rive
	Point2 angle {}, along {}, back {};   // rencontre des deux rives ; sens du cote qui part, puis de celui qui arrive, a rebours
	double height = 0.0;                  // lit superieur du sommier
	double start = 0.0;                   // depart des voutains
	double nominal = 0.0;                 // le meme, si l'ogive y etait deja degagee : points des doubleaux, communs a deux travees
	Point2 sunk {};                       // le sommier va jusque-la derriere les rives : celle qui part, celle qui arrive
	Seat   seat;
};

// Largeur d'une nervure a gauche et a droite de son arc, vue de son pied.
struct Spread
{
	double left = 0.0, right = 0.0;
};

// Lits horizontaux qui prennent les trois nervures du coin sur toute leur largeur, depuis l'angle des deux rives. Un doubleau
// n'y est pris que jusqu'a son axe : la travee voisine construit l'autre moitie.
// Un lit est ferme par les deux rives et par kSpringerSides droites de normales fixes, du cote qui part a celui qui arrive ; chacune
// passe a kSpringerAhead du point le plus avance des nervures. Ses cotes gardent donc leur direction d'un lit a l'autre, sauf contre un
// mur : le flanc y part de la rive a kSpringerAhead du formeret, et ne passe pas devant la fenetre.
// A un coin plat, les deux rives sont une seule droite, et le lit a un point de moins.
// `seated` : le lit du bas est ramene sur le tailloir.
Solid SpringerOf (const Corner &corner, const HalfRib &starting, const Spread &startingSpread, const HalfRib &diagonal, const Spread &diagonalSpread, const HalfRib &ending,
                  const Spread &endingSpread, double springing, bool seated)
{
	const double start = corner.start, turn = corner.flat ? 1.0 : Cross (corner.along, corner.back);
	const auto halfway = [] (const Point2 &a, const Point2 &b) { return Unit ({a[0] + b[0], a[1] + b[1]}, "ogive"); };
	const std::array<Point2, kSpringerSides> normals = {corner.along, halfway (corner.along, diagonal.dir), diagonal.dir, halfway (diagonal.dir, corner.back), corner.back};
	const Point2 angle = corner.flat ? Along (corner.angle, Left (corner.along), -std::max (corner.sunk[0], corner.sunk[1]))
	                                 : Along (Along (corner.angle, corner.along, -corner.sunk[1]), corner.back, -corner.sunk[0]);
	const auto ring = [&] (double z, double level, double behind) {
		std::vector<Point2> reached;
		const auto reach = [&] (const HalfRib &arc, const Spread &spread) {
			for (const double lateral : {-spread.right, spread.left})
			{
				// L'arc avance jusqu'a sortir des deux rives, de kSpringerMin au moins.
				Point2 p = Along (Along (arc.foot, arc.dir, arc.Recess (level) - behind), Left (arc.dir), lateral);
				const Point2 gap = Minus (p, corner.angle);
				double more = 0.0;
				for (const auto &[depth, speed] : {std::pair {Cross (gap, corner.back), Cross (arc.dir, corner.back)}, std::pair {Cross (corner.along, gap), Cross (corner.along, arc.dir)}})
					if (speed > 1e-6)
						more = std::max (more, (kSpringerMin * turn - depth) / speed);
				reached.push_back (Along (p, arc.dir, more));
			}
		};
		reach (starting, startingSpread);
		reach (diagonal, diagonalSpread);
		reach (ending, endingSpread);

		std::vector<std::pair<Point2, double>> lines = {{{corner.along[1], -corner.along[0]}, 0.0}};   // normale vers le dehors, distance a `angle`
		for (const Point2 &normal : normals)
		{
			double support = 0.0;
			for (const Point2 &p : reached)
				support = std::max (support, Dot (Minus (p, angle), normal));
			lines.push_back ({normal, support + kSpringerAhead});
		}
		if (!corner.flat)
			lines.push_back ({Left (corner.back), 0.0});
		std::vector<Point3> points;
		for (std::size_t i = 0; i < lines.size (); ++i)
		{
			const auto &[n, a] = lines[i];
			const auto &[m, b] = lines[(i + 1) % lines.size ()];
			const double d = Cross (n, m);
			points.push_back ({angle[0] + (a * m[1] - b * n[1]) / d, angle[1] + (b * n[0] - a * m[0]) / d, springing + z});
		}
		const auto hold = [&] (Point3 &p, const Point2 &along, const HalfRib &wall) {
			const Point2 foot = Along (wall.foot, wall.dir, wall.Recess (level) - behind + kSpringerAhead);
			const double back = std::max (0.0, Dot (Minus (Point2 {p[0], p[1]}, foot), along));
			p = {p[0] - back * along[0], p[1] - back * along[1], p[2]};
		};
		if (corner.sunk[0] > 0.0)
			hold (points[0], corner.along, starting);
		if (corner.sunk[1] > 0.0)
			hold (points[kSpringerSides], corner.back, ending);
		return points;
	};
	const double top = corner.height + kSpringerTop;
	std::vector<Point3> foot = ring (-kSpringerGrip, 0.0, 0.0);
	if (seated)
	{
		std::vector<Point2> section;
		for (const Point3 &p : foot)
			section.push_back ({p[0], p[1]});
		corner.seat.Bring (section);
		for (std::size_t i = 0; i < foot.size (); ++i)
			foot[i] = {section[i][0], section[i][1], foot[i][2]};
	}
	const std::vector<std::vector<Point3>> rings = {foot, ring (start / 2.0, start / 2.0, 0.0), ring (start, start, 0.0), ring (corner.height, corner.height, 0.0),
	                                                ring (top, top, kSpringerAhead + kSpringerBehind)};
	return Loft (rings, static_cast<unsigned> (rings.front ().size () - 1));
}

Solid KeyOf (const Point2 &axis, double radius, double bottom, double top)
{
	std::vector<std::vector<Point3>> rings (2);
	for (int i = 0; i < kKeySides; ++i)
	{
		const double a = 2.0 * kPi * (i + 0.5) / kKeySides;
		for (std::size_t k = 0; k < 2; ++k)
			rings[k].push_back ({axis[0] + radius * std::cos (a), axis[1] + radius * std::sin (a), k == 0 ? bottom : top});
	}
	return Loft (rings, 0);
}

void Check (const VaultBay &bay)
{
	const std::size_t n = bay.feet.size ();
	if (n < 3 || bay.sides.size () != n)
		Refuse ("moins de trois coins, ou un nombre de cotes different");
	if (bay.courses < 3 || bay.steps < 2)
		Refuse ("moins de trois rangs, ou de deux pas");
	if (bay.courses > kMostParts || bay.steps > kMostParts)
		Refuse ("trop de rangs ou de pas");
	for (const double v : {bay.rise, bay.diagonal.width, bay.diagonal.depth, bay.transverse.width, bay.transverse.depth, bay.wall.width, bay.wall.depth,
	                       bay.thickness, bay.keyRadius, bay.embedment})
		if (!std::isfinite (v) || !(v > 0.0))
			Refuse ("cote non finie ou nulle");
	if (!std::isfinite (bay.doming) || bay.doming < 0.0)
		Refuse ("bombement non fini ou negatif");
	if (!(bay.thickness > kBackGrip))
		Refuse ("voutain plus mince que la prise des nervures");
	if (!(bay.diagonal.width > kInset) || !(bay.transverse.width > 2.0 * kInset))
		Refuse ("nervure trop etroite pour porter deux voutains");
	if (!(bay.keyRadius * std::cos (kPi / kKeySides) > bay.diagonal.width / 2.0 + kKeyGrip))
		Refuse ("clef plus etroite que les ogives");
	if (!std::isfinite (bay.springing) || !std::isfinite (bay.seat) || bay.seat < 0.0 || !std::isfinite (bay.ridgeAside) || bay.ridgeAside < 0.0)
		Refuse ("cote non finie");
	if (!(bay.raise + bay.rise < kTallest))
		Refuse ("arc trop haut");
	if (bay.seat > 0.0 && !(bay.seat > 2.0 * kSeatMargin))
		Refuse ("tailloir trop etroit");
	if (!bay.seats.empty () && bay.seats.size () != n)
		Refuse ("un tailloir par coin attendu");
	for (const double seat : bay.seats)
		if (!std::isfinite (seat) || !(seat > 2.0 * kSeatMargin))
			Refuse ("tailloir trop etroit");
	for (std::size_t i = 0; i < n; ++i)
	{
		const VaultSide &side = bay.sides[i], &previous = bay.sides[(i + n - 1) % n];
		const Point2 along = Unit (Minus (side.to, side.from), "cote"), before = Unit (Minus (previous.to, previous.from), "cote");
		if (!(Cross (before, along) > kFlatTurn) && !OnOneWall (previous, side))
			Refuse ("coins qui ne tournent pas dans le sens direct");
		if (!(Cross (along, Minus (bay.key, side.from)) > bay.keyRadius))
			Refuse ("clef hors de la travee");
	}
}

} // namespace

std::vector<VaultPiece> BuildVault (const VaultBay &bay)
{
	Check (bay);
	const std::size_t n = bay.feet.size ();
	const auto depthOf = [&] (const VaultSide &s) { return s.kind == VaultSideKind::Wall ? bay.wall.depth : bay.transverse.depth; };
	const auto widthOf = [&] (const VaultSide &s) { return s.kind == VaultSideKind::Wall ? bay.embedment + bay.wall.width : bay.transverse.width / 2.0; };
	const auto span = [] (const VaultSide &s) { return std::hypot (s.to[0] - s.from[0], s.to[1] - s.from[1]); };
	const auto arcOf = [&] (const VaultSide &s) { return PointedArc {span (s), s.rise, s.raise}; };
	const auto diagonalArc = [&] (const Point2 &foot, const Point2 &key) {
		return PointedArc {2.0 * std::hypot (key[0] - foot[0], key[1] - foot[1]), bay.rise, bay.raise};
	};

	std::vector<Corner> corners (n);
	for (std::size_t i = 0; i < n; ++i)
	{
		const VaultSide &side = bay.sides[i], &previous = bay.sides[(i + n - 1) % n];
		Corner &c = corners[i];
		c.along = Unit (Minus (side.to, side.from), "cote");
		c.back = Unit (Minus (previous.from, previous.to), "cote");
		c.flat = OnOneWall (previous, side);
		c.angle = Along (side.from, c.along, c.flat ? Dot (Minus (bay.feet[i], side.from), c.along) : Cross (Minus (previous.to, side.from), c.back) / Cross (c.along, c.back));
		// Le doubleau regle le lit superieur : deux travees voisines ont le meme.
		for (const VaultSide *s : {&side, &previous})
			if (s->kind != VaultSideKind::Wall)
				c.height = std::max (c.height, SpringerHeight (arcOf (*s), bay.transverse.depth));
		if (!(c.height > 0.0))
			c.height = SpringerHeight (diagonalArc (bay.feet[i], bay.key), bay.diagonal.depth);
		c.nominal = c.height - std::min (kWebDrop, c.height / 3.0);
		c.start = StartOf (c.nominal, {bay.feet[i], Unit (Minus (bay.key, bay.feet[i]), "ogive"), diagonalArc (bay.feet[i], bay.key)},
		                   bay.diagonal.width / 2.0, {std::pair {Trace {side.from, c.along, arcOf (side)}, widthOf (side)}, std::pair {Trace {previous.to, c.back, arcOf (previous)}, -widthOf (previous)}});
		c.height = std::max (c.height, c.start + kWebDropLeast);
		// Un pied d'ogive pose derriere une rive de mur : le sommier l'y suit.
		const auto sunk = [&] (const VaultSide &s, const Point2 &inward) {
			const double behind = -Dot (Minus (bay.feet[i], s.from), inward);
			return s.kind == VaultSideKind::Wall ? std::max (behind + kSunkGrip, kWallStagger) : 0.0;
		};
		c.sunk = {sunk (side, Left (c.along)), sunk (previous, {c.back[1], -c.back[0]})};
		const bool leaves = side.kind != VaultSideKind::Wall, arrives = previous.kind != VaultSideKind::Wall;
		c.seat = {c.angle, leaves ? c.along : arrives ? c.back : Unit (Minus (bay.key, bay.feet[i]), "ogive"), !bay.seats.empty () ? bay.seats[i] : leaves && arrives ? 0.0 : bay.seat};
	}
	const auto start = [&] (std::size_t corner) { return corners[corner].start; };

	std::vector<HalfRib> starting, ending, diagonals;   // par cote : du coin i, du coin i + 1 ; par coin
	std::vector<std::array<HalfRib, 2>> ribs;           // par cote, les deux demi-arcs de sa nervure
	for (std::size_t i = 0; i < n; ++i)
	{
		const VaultSide &side = bay.sides[i];
		const Point2 along = corners[i].along;
		// Demi-arc d'un cote : points de la nervure, et points ou le voutain s'y appuie, pris sur sa ligne brisee.
		const auto halfSide = [&] (const Point2 &foot, const Point2 &dir, std::size_t corner, HalfRib &rib) {
			HalfRib half = HalfOf (foot, dir, arcOf (side), depthOf (side), start (corner), bay.courses);
			rib = half;
			if (side.kind != VaultSideKind::Wall)
			{
				rib = HalfOf (foot, dir, arcOf (side), depthOf (side), corners[corner].nominal, bay.courses);
				for (Station &st : half.stations)
					st.s = rib.Recess (st.z);
			}
			return half;
		};
		std::array<HalfRib, 2> &own = ribs.emplace_back ();
		starting.push_back (halfSide (side.from, along, i, own[0]));
		ending.push_back (halfSide (side.to, {-along[0], -along[1]}, (i + 1) % n, own[1]));
		diagonals.push_back (HalfOf (bay.feet[i], Unit (Minus (bay.key, bay.feet[i]), "ogive"), diagonalArc (bay.feet[i], bay.key), bay.diagonal.depth, start (i), bay.courses));
	}
	const double half = bay.diagonal.width / 2.0;
	const auto panel = [&] (std::size_t i) {
		return std::pair {HalfWeb {{&starting[i], widthOf (bay.sides[i])}, {&diagonals[i], -half}}, HalfWeb {{&ending[i], -widthOf (bay.sides[i])}, {&diagonals[(i + 1) % n], half}}};
	};
	// La plus longue ligne de clef, telle que WebOf la construit, prend la fleche entiere : aucun voutain ne depasse
	// naissance + relevement + fleche + bombement + epaisseur.
	double longest = 0.0;
	for (std::size_t i = 0; i < n; ++i)
	{
		const auto [first, second] = panel (i);
		const bool wall = bay.sides[i].kind == VaultSideKind::Wall;
		const HalfWeb a = wall ? first : first.Inset (), b = wall ? second : second.Inset ();
		longest = std::max (longest, Length (Minus (KeyShoulder (a, b, 0.0), a.edge.Shoulder (starting[i].stations.size () - 1, 0.0))));
	}
	if (!(bay.doming < longest / 2.0))
		Refuse ("bombement de plus d'un demi-cercle");
	const Doming doming {bay.doming > kFlatDoming ? (longest * longest / 4.0 + bay.doming * bay.doming) / (2.0 * bay.doming) : HUGE_VAL};

	std::vector<VaultPiece> pieces;
	for (std::size_t i = 0; i < n; ++i)
	{
		const VaultSide &side = bay.sides[i];
		if (side.kind == VaultSideKind::Neighbour)
			continue;
		const std::size_t next = (i + 1) % n;
		const bool wall = side.kind == VaultSideKind::Wall;
		const RibPath path {side.from, corners[i].along, WholeArc (ribs[i][0], ribs[i][1], span (side)), wall ? kWallStagger : -widthOf (side), widthOf (side)};
		std::vector<std::vector<Point3>> rings;
		for (std::size_t k = 0; k < path.stations.size (); ++k)
			rings.push_back (path.Ring (k, bay.springing, 2 * k < path.stations.size () ? corners[i].seat : corners[next].seat));
		pieces.push_back ({VaultRole::Rib, Loft (rings, 0), 0, {}});
	}
	const double inscribed = bay.keyRadius * std::cos (kPi / kKeySides), keyGap = std::sqrt (inscribed * inscribed - half * half) - kKeyGrip;
	for (std::size_t i = 0; i < n; ++i)
	{
		const RibPath path {diagonals[i].foot, diagonals[i].dir, ShortOfKey (diagonals[i].stations, keyGap), -half, half};
		std::vector<std::vector<Point3>> rings;
		for (std::size_t k = 0; k < path.stations.size (); ++k)
			rings.push_back (path.Ring (k, bay.springing, corners[i].seat));
		pieces.push_back ({VaultRole::Rib, Loft (rings, 0), 0, {}});
	}
	for (std::size_t i = 0; i < n; ++i)
	{
		const auto [first, second] = panel (i);
		pieces.push_back (WebOf (first, second, bay.sides[i].kind == VaultSideKind::Wall, bay.springing, doming, bay.thickness, bay.steps, bay.ridgeAside));
	}
	for (std::size_t i = 0; i < n; ++i)
	{
		const std::size_t before = (i + n - 1) % n;
		pieces.push_back ({VaultRole::Springer,
		                   SpringerOf (corners[i], starting[i], {widthOf (bay.sides[i]), 0.0}, diagonals[i], {half, half}, ending[before], {0.0, widthOf (bay.sides[before])}, bay.springing, !bay.seats.empty ()), 0, {}});
	}
	const double crown = bay.springing + bay.raise + bay.rise;
	Solid key = KeyOf (bay.key, bay.keyRadius, crown - diagonals.front ().stations.back ().depth - kKeyBelow, crown + bay.thickness + kKeyAbove);
	pieces.push_back ({VaultRole::Key, std::move (key), 0, {}});
	return pieces;
}

} // namespace gothic
} // namespace cgarchi
