#include <cgarchi/classical_revolve.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string>

#include <cgarchi/classical_mesh.h>
#include "mesh.h"

namespace cgarchi
{
namespace classical
{

namespace
{

constexpr double kPi = 3.14159265358979323846;
constexpr double kCountSlack = 1e-9;   // sur un nombre de segments
constexpr double kAreaSlack = 1e-12;   // aire relative au carre de la boite
constexpr double kAxisSlack = 1e-12;   // rayon relatif a la taille de la boite
// Zone de doute des predicats d'orientation, en epsilon machine (voir Side).
constexpr double kDoubt = 8.0 * std::numeric_limits<double>::epsilon ();

using Point = std::array<double, 3>;
using Triangle = std::array<unsigned, 3>;

[[noreturn]] void Refuse (const std::string &reason)
{
	throw std::invalid_argument ("RevolveSection : " + reason);
}

std::string Vertex (std::size_t i)
{
	return "sommet " + std::to_string (i);
}

std::string Number (double x)
{
	char buffer[32];
	std::snprintf (buffer, sizeof buffer, "%.6g", x);
	return buffer;
}

// Produit vectoriel de (b - a) et (c - a) : > 0 si a, b, c tournent dans le
// sens direct du plan (r, z).
double Orient (const SectionPoint &a, const SectionPoint &b, const SectionPoint &c)
{
	return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
}

double Distance (const SectionPoint &a, const SectionPoint &b)
{
	return std::hypot (b[0] - a[0], b[1] - a[1]);
}

// Signe de Orient (a, b, p) ; 0 (alignes) dans la zone de doute
// |Orient| <= kDoubt (|b - a| |p - a| + m (|b - a| + |p - a|)), m la plus
// grande coordonnee des trois points en valeur absolue : le premier terme
// borne l'arrondi du calcul, le second l'arrondi des coordonnees d'entree
// (des points alignes par construction, mais calcules, s'en ecartent d'environ
// eps m).
int Side (const SectionPoint &a, const SectionPoint &b, const SectionPoint &p)
{
	const double o = Orient (a, b, p);
	const double ab = Distance (a, b), ap = Distance (a, p);
	const double m = std::max ({std::fabs (a[0]), std::fabs (a[1]), std::fabs (b[0]), std::fabs (b[1]),
	                            std::fabs (p[0]), std::fabs (p[1])});
	const double doubt = kDoubt * (ab * ap + m * (ab + ap));
	return o > doubt ? 1 : (o < -doubt ? -1 : 0);
}

// p, aligne sur la droite (a, b) au sens de Side, est-il sur le segment ferme
// [a, b] (parametre de sa projection dans [-kDoubt, 1 + kDoubt]) ?
bool WithinSegment (const SectionPoint &a, const SectionPoint &b, const SectionPoint &p)
{
	const double ab[2] = {b[0] - a[0], b[1] - a[1]};
	const double t = ((p[0] - a[0]) * ab[0] + (p[1] - a[1]) * ab[1]) / (ab[0] * ab[0] + ab[1] * ab[1]);
	return -kDoubt <= t && t <= 1.0 + kDoubt;
}

// Les segments fermes [a, b] et [c, d] ont-ils un point commun, ou en sont-ils
// a la precision du calcul pres ?
bool SegmentsTouch (const SectionPoint &a, const SectionPoint &b, const SectionPoint &c, const SectionPoint &d)
{
	const int s1 = Side (a, b, c), s2 = Side (a, b, d);
	const int s3 = Side (c, d, a), s4 = Side (c, d, b);
	if (s1 * s2 < 0 && s3 * s4 < 0)
		return true;
	return (s1 == 0 && WithinSegment (a, b, c)) || (s2 == 0 && WithinSegment (a, b, d)) ||
	       (s3 == 0 && WithinSegment (c, d, a)) || (s4 == 0 && WithinSegment (c, d, b));
}

// Double de l'aire signee (positive dans le sens direct du plan (r, z)).
double SignedArea2 (const std::vector<SectionPoint> &s)
{
	double sum = 0.0;
	for (std::size_t i = 0; i < s.size (); ++i)
	{
		const SectionPoint &p = s[i], &q = s[(i + 1) % s.size ()];
		sum += p[0] * q[1] - q[0] * p[1];
	}
	return sum;
}

// Contacts de la section avec l'axe au tour complet : chaque chaine maximale
// de sommets consecutifs a r = 0 doit compter au moins deux sommets (sinon
// pincement), au plus deux (un sommet interieur a la chaine ne serait porte
// par aucune face), et il n'y en a qu'une (sinon chaque arc entre deux chaines
// engendre sa propre coque, dont une cavite fermee).
void CheckAxisContactsOfFullTurn (const std::vector<SectionPoint> &s)
{
	const std::size_t n = s.size ();
	const auto onAxis = [&] (std::size_t i) { return s[i % n][0] == 0.0; };
	for (std::size_t i = 0; i < n; ++i)
		if (onAxis (i) && !onAxis (i + n - 1) && !onAxis (i + 1))
			Refuse (Vertex (i) + " seul sur l'axe : la surface du tour complet y serait pincee");
	for (std::size_t i = 0; i < n; ++i)
		if (onAxis (i) && onAxis (i + n - 1) && onAxis (i + 1))
			Refuse (Vertex (i) + " sur l'axe entre deux sommets sur l'axe : le tour complet ne le porterait par aucune face");
	std::size_t chains = 0;
	for (std::size_t i = 0; i < n; ++i)
		if (onAxis (i) && !onAxis (i + n - 1))
			++chains;
	if (chains > 1)
		Refuse ("la section touche l'axe en " + std::to_string (chains) +
		        " chaines disjointes : le tour complet engendrerait une cavite fermee");
}

void CheckSection (const std::vector<SectionPoint> &s, bool fullTurn)
{
	const std::size_t n = s.size ();
	if (n < 3)
		Refuse ("section de " + std::to_string (n) + " sommets, au moins 3 attendus");
	for (std::size_t i = 0; i < n; ++i)
		if (!std::isfinite (s[i][0]) || !std::isfinite (s[i][1]))
			Refuse (Vertex (i) + " non fini");

	const bool offAxisSide = std::any_of (s.begin (), s.end (), [] (const SectionPoint &p) { return p[0] > 0.0; });
	for (std::size_t i = 0; i < n; ++i)
		if (s[i][0] < 0.0)
			Refuse (offAxisSide ? "la section croise l'axe : " + Vertex (i) + " a r = " + std::to_string (s[i][0]) + " < 0"
			                    : Vertex (i) + " a r = " + std::to_string (s[i][0]) + " < 0");

	for (std::size_t i = 0; i < n; ++i)
		if (s[i] == s[(i + 1) % n])
			Refuse ("arete nulle du " + Vertex (i) + " au " + Vertex ((i + 1) % n));

	double rMin = s[0][0], rMax = s[0][0], zMin = s[0][1], zMax = s[0][1];
	for (const SectionPoint &p : s)
	{
		rMin = std::min (rMin, p[0]);
		rMax = std::max (rMax, p[0]);
		zMin = std::min (zMin, p[1]);
		zMax = std::max (zMax, p[1]);
	}
	const double box = std::max (rMax - rMin, zMax - zMin);
	for (std::size_t i = 0; i < n; ++i)
		if (s[i][0] > 0.0 && s[i][0] <= kAxisSlack * box)
			Refuse (Vertex (i) + " presque sur l'axe (r = " + Number (s[i][0]) + ") : ecrire r = 0");
	if (std::fabs (SignedArea2 (s)) <= 2.0 * kAreaSlack * box * box)
		Refuse ("section d'aire nulle");

	// Simplicite : deux aretes voisines ne se replient pas l'une sur l'autre ;
	// deux aretes non voisines n'ont aucun point commun. Un cas douteux (Side)
	// est refuse.
	for (std::size_t i = 0; i < n; ++i)
	{
		const SectionPoint &a = s[i], &b = s[(i + 1) % n], &c = s[(i + 2) % n];
		const double dot = (a[0] - b[0]) * (c[0] - b[0]) + (a[1] - b[1]) * (c[1] - b[1]);
		if (Side (b, a, c) == 0 && dot > 0.0)
			Refuse ("section non simple : les aretes voisines du " + Vertex ((i + 1) % n) + " se replient");
	}
	for (std::size_t i = 0; i < n; ++i)
		for (std::size_t j = i + 2; j < n; ++j)
		{
			if (i == 0 && j == n - 1)
				continue;   // voisines par le sommet 0
			if (SegmentsTouch (s[i], s[(i + 1) % n], s[j], s[(j + 1) % n]))
				Refuse ("section non simple : l'arete " + std::to_string (i) + " touche l'arete " + std::to_string (j));
		}

	if (fullTurn)
		CheckAxisContactsOfFullTurn (s);
}

// Plus petit angle du triangle (a, b, c) du plan (r, z).
double SmallestAngle (const SectionPoint &a, const SectionPoint &b, const SectionPoint &c)
{
	const auto angle = [] (const SectionPoint &o, const SectionPoint &u, const SectionPoint &v) {
		const double ux = u[0] - o[0], uy = u[1] - o[1], vx = v[0] - o[0], vy = v[1] - o[1];
		return std::atan2 (std::fabs (ux * vy - uy * vx), ux * vx + uy * vy);
	};
	return std::min ({angle (a, b, c), angle (b, c, a), angle (c, a, b)});
}

// Triangulation par oreilles d'un polygone simple dans le sens direct, sans
// sommet ajoute. Une oreille est un sommet strictement convexe dont le
// triangle ferme ne contient aucun autre sommet restant : un sommet aligne sur
// un bord reste un sommet de la triangulation (pas de jonction en T). Les
// predicats sont ceux de Side : un sommet douteux est tenu pour contenu, une
// pointe douteuse pour non convexe. A chaque pas, l'oreille coupee est celle
// dont le plus petit angle est le plus grand (la premiere a egalite) : un
// sommet presque aligne n'est pas la pointe d'un triangle plat tant qu'une
// autre oreille existe.
std::vector<Triangle> TriangulateSection (const std::vector<SectionPoint> &s)
{
	std::vector<unsigned> ring (s.size ());
	std::iota (ring.begin (), ring.end (), 0u);
	std::vector<Triangle> triangles;
	triangles.reserve (s.size () - 2);
	while (ring.size () > 3)
	{
		std::size_t best = ring.size ();
		double bestAngle = -1.0;
		for (std::size_t k = 0; k < ring.size (); ++k)
		{
			const unsigned ia = ring[(k + ring.size () - 1) % ring.size ()], ib = ring[k], ic = ring[(k + 1) % ring.size ()];
			const SectionPoint &a = s[ia], &b = s[ib], &c = s[ic];
			if (Side (a, b, c) <= 0)
				continue;
			bool empty = true;
			for (const unsigned ip : ring)
			{
				if (ip == ia || ip == ib || ip == ic)
					continue;
				const SectionPoint &p = s[ip];
				if (Side (a, b, p) >= 0 && Side (b, c, p) >= 0 && Side (c, a, p) >= 0)
				{
					empty = false;
					break;
				}
			}
			if (!empty)
				continue;
			const double angle = SmallestAngle (a, b, c);
			if (angle > bestAngle)
			{
				bestAngle = angle;
				best = k;
			}
		}
		if (best == ring.size ())
			throw std::logic_error ("RevolveSection : face radiale sans oreille (" + std::to_string (ring.size ()) +
			                        " sommets restants)");
		triangles.push_back ({ring[(best + ring.size () - 1) % ring.size ()], ring[best], ring[(best + 1) % ring.size ()]});
		ring.erase (ring.begin () + static_cast<std::ptrdiff_t> (best));
	}
	if (Side (s[ring[0]], s[ring[1]], s[ring[2]]) <= 0)
		throw std::logic_error ("RevolveSection : dernier triangle de la face radiale plat ou retourne");
	triangles.push_back ({ring[0], ring[1], ring[2]});
	return triangles;
}

} // namespace

int RevolveSegments (int segments, int columns)
{
	if (segments < kMinRevolveSegments)
		Refuse ("segments = " + std::to_string (segments) + " < " + std::to_string (kMinRevolveSegments));
	if (columns < 1)
		Refuse ("colonnes = " + std::to_string (columns) + " < 1");
	const long long step = std::lcm (8LL, static_cast<long long> (columns));
	const long long n = (static_cast<long long> (segments) + step - 1) / step * step;
	if (n > kMaxRevolveSegments)
		Refuse ("segments arrondis a " + std::to_string (n) + " > " + std::to_string (kMaxRevolveSegments));
	return static_cast<int> (n);
}

int RevolveSectorSegments (int fullTurnSegments, const RevolveSector &sector)
{
	if (fullTurnSegments < kMinRevolveSegments)
		Refuse ("segments du tour complet = " + std::to_string (fullTurnSegments) + " < " +
		        std::to_string (kMinRevolveSegments));
	if (!std::isfinite (sector.theta0) || !std::isfinite (sector.theta1))
		Refuse ("angle de secteur non fini");
	const double span = sector.theta1 - sector.theta0;
	if (!(span > 0.0))
		Refuse ("secteur vide ou negatif (theta1 - theta0 = " + std::to_string (span) + ")");
	if (span >= 2.0 * kPi)
		Refuse ("secteur d'un tour ou plus (theta1 - theta0 = " + std::to_string (span) +
		        ") : demander le tour complet sans secteur");
	const double count = std::ceil (fullTurnSegments * span / (2.0 * kPi) - kCountSlack);
	return std::max (1, static_cast<int> (count));
}

std::unique_ptr<Mesh> RevolveSection (const std::vector<SectionPoint> &section, const RevolveOptions &options,
                                      std::vector<unsigned> *edges)
{
	const int fullTurn = RevolveSegments (options.segments, options.columns);
	const bool isSector = options.sector.has_value ();
	const int segments = isSector ? RevolveSectorSegments (fullTurn, *options.sector) : fullTurn;
	CheckSection (section, !isSector);

	std::vector<SectionPoint> s = section;
	const bool reversed = SignedArea2 (s) < 0.0;
	if (reversed)
		std::reverse (s.begin (), s.end ());

	// Angles : N au tour complet (le dernier secteur se referme sur le premier
	// anneau), M + 1 pour un secteur.
	std::vector<double> angles;
	if (isSector)
	{
		const RevolveSector &sec = *options.sector;
		for (int k = 0; k <= segments; ++k)
			angles.push_back (k == segments ? sec.theta1 : sec.theta0 + (sec.theta1 - sec.theta0) * k / segments);
	}
	else
		for (int k = 0; k < segments; ++k)
			angles.push_back (2.0 * kPi * k / segments);

	// Sommets : un par sommet sur l'axe, un anneau par sommet hors de l'axe.
	std::vector<Point> positions;
	std::vector<unsigned> first (s.size ());
	for (std::size_t i = 0; i < s.size (); ++i)
	{
		first[i] = static_cast<unsigned> (positions.size ());
		const double r = s[i][0], z = s[i][1];
		if (r == 0.0)
			positions.push_back ({0.0, 0.0, z});
		else
			for (const double t : angles)
				positions.push_back ({r * std::cos (t), r * std::sin (t), z});
	}
	const auto at = [&] (std::size_t i, int k) -> unsigned {
		if (s[i][0] == 0.0)
			return first[i];
		return first[i] + static_cast<unsigned> (isSector ? k : k % segments);
	};

	// Bandes : pour l'arete (i, j) dans le sens direct du plan (r, z),
	// triangles (i_k, i_k+1, j_k+1) et (i_k, j_k+1, j_k), normale sortante ;
	// un triangle qui repete un sommet de l'axe est omis.
	std::vector<Triangle> triangles;
	std::vector<unsigned> edgeOfFace;
	for (std::size_t i = 0; i < s.size (); ++i)
	{
		const std::size_t j = (i + 1) % s.size ();
		const bool iAxis = s[i][0] == 0.0, jAxis = s[j][0] == 0.0;
		if (iAxis && jAxis)
			continue;
		for (int k = 0; k < segments; ++k)
		{
			if (!iAxis)
				triangles.push_back ({at (i, k), at (i, k + 1), at (j, k + 1)});
			if (!jAxis)
				triangles.push_back ({at (i, k), at (j, k + 1), at (j, k)});
		}
		// Arete (i, j) de la section retournee : (n - 1 - j, n - 1 - i) de la donnee.
		if (edges)
			edgeOfFace.resize (triangles.size (), static_cast<unsigned> (reversed ? s.size () - 1 - j : i));
	}

	// Faces radiales : la section, directe dans le plan (r, z), a pour normale
	// r x z = -theta : sortante a theta0, retournee a theta1.
	if (isSector)
		for (const Triangle &t : TriangulateSection (s))
		{
			triangles.push_back ({at (t[0], 0), at (t[1], 0), at (t[2], 0)});
			triangles.push_back ({at (t[0], segments), at (t[2], segments), at (t[1], segments)});
		}

	if (edges)
	{
		edgeOfFace.resize (triangles.size (), static_cast<unsigned> (s.size ()));
		*edges = std::move (edgeOfFace);
	}
	return MakeTriangleMesh (positions, triangles);
}

} // namespace classical
} // namespace cgarchi
