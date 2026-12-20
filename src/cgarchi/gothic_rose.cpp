#include <cgarchi/gothic_rose.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

#include <cgarchi/architecture_gothic_2d.h>
#include <cgmath/common.h>     // M_PI
#include <cgmath/geometry.h>

#include "architecture_gothic_detail.h"

namespace cgarchi::rose
{

namespace
{
	[[noreturn]] void refuse (const std::string &motif)
	{
		throw std::invalid_argument ("rose : " + motif);
	}

	void requireFinite (double v, const char *name)
	{
		if (!std::isfinite (v))
			refuse (std::string (name) + " non fini");
	}

	std::size_t segmentCount (double span, double maxAngle)
	{
		const int k = angularSegmentCount (span, maxAngle);
		if (static_cast<std::size_t> (k) > kMaxArcSegments)
			refuse ("arc de plus de " + std::to_string (kMaxArcSegments) + " segments (fleche trop petite pour le rayon)");
		return static_cast<std::size_t> (k);
	}

	std::vector<Vector2d> tessellate (const Arc &arc, double sagitta)
	{
		const std::size_t k = segmentCount (arc.spanAngle (), maxSegmentAngle (arc.circle.radius, sagitta));
		return arc.tessellate (static_cast<int> (k));
	}

	// Arc tessele en un nombre pair de segments : son milieu est un sommet.
	std::vector<Vector2d> tessellateEven (const Arc &arc, double sagitta)
	{
		std::size_t k = segmentCount (arc.spanAngle (), maxSegmentAngle (arc.circle.radius, sagitta));
		k += k % 2;
		if (k > kMaxArcSegments)
			refuse ("arc de plus de " + std::to_string (kMaxArcSegments) + " segments (fleche trop petite pour le rayon)");
		return arc.tessellate (static_cast<int> (k));
	}

	double radians (double degrees)
	{
		return std::fmod (degrees, 360.0) * (M_PI / 180.0);
	}

	// Naissance de la tete d'un compartiment (C2), toutes entrees verifiees.
	struct Springing
	{
		double ys = 0.0;   // hauteur de la corde de naissance
		double hs = 0.0;   // demi-largeur de la corde de naissance
		double xb = 0.0;   // coin bas droit
		double yb = 0.0;
	};

	// Flancs d'un compartiment (C2), toutes entrees verifiees.
	struct Flanks
	{
		double s = 0.0, c = 0.0, t = 0.0;   // sin, cos, tan de alpha = pi / n
		double k = 0.0;                     // membre / (2 cos alpha) : h (y) = y t - k
		double xb = 0.0;                    // coin bas droit
		double yb = 0.0;
	};

	Flanks flanks (int n, double innerRadius, double outerRadius, double memberWidth, double sagitta)
	{
		if (n < 3)
			refuse ("compte < 3");
		requireFinite (innerRadius, "rayon_interieur");
		requireFinite (outerRadius, "rayon_exterieur");
		requireFinite (memberWidth, "membre");
		if (!(innerRadius > 0.0))
			refuse ("rayon_interieur <= 0");
		if (!(outerRadius > innerRadius))
			refuse ("rayon_exterieur <= rayon_interieur");
		if (memberWidth < 0.0)
			refuse ("membre < 0");
		maxSegmentAngle (innerRadius, sagitta);

		const double alpha = M_PI / static_cast<double> (n);
		Flanks f;
		f.s = std::sin (alpha);
		f.c = std::cos (alpha);
		f.t = std::tan (alpha);
		f.k = memberWidth / (2.0 * f.c);
		if (!(2.0 * innerRadius * f.s > memberWidth))
			refuse ("flancs sans largeur au rayon interieur (sin(180/n) <= membre / (2 rayon_interieur))");
		// Coin bas droit : flanc droit x = y t - k sur le cercle innerRadius.
		f.yb = f.s * memberWidth / 2.0 + f.c * std::sqrt (innerRadius * innerRadius - memberWidth * memberWidth / 4.0);
		f.xb = f.yb * f.t - f.k;
		return f;
	}

	// Flancs d'une tete sans fond (F1) : aucun coin bas, les refus qui portent
	// sur le fond ne s'appliquent pas (yb = -infini).
	Flanks openFlanks (int n, double outerRadius, double memberWidth)
	{
		if (n < 3)
			refuse ("compte < 3");
		requireFinite (outerRadius, "rayon_exterieur");
		requireFinite (memberWidth, "membre");
		if (!(outerRadius > 0.0))
			refuse ("rayon_exterieur <= 0");
		if (memberWidth < 0.0)
			refuse ("membre < 0");
		const double alpha = M_PI / static_cast<double> (n);
		Flanks f;
		f.s = std::sin (alpha);
		f.c = std::cos (alpha);
		f.t = std::tan (alpha);
		f.k = memberWidth / (2.0 * f.c);
		f.xb = 0.0;
		f.yb = -std::numeric_limits<double>::infinity ();
		return f;
	}

	// Naissance de la tete dont la cle est a outerRadius quand ys + lift h (ys)
	// = outerRadius.
	Springing springAt (const Flanks &f, double outerRadius, double lift)
	{
		Springing out;
		out.xb = f.xb;
		out.yb = f.yb;
		out.ys = (outerRadius + lift * f.k) / (1.0 + lift * f.t);
		out.hs = out.ys * f.t - f.k;
		if (!(out.ys > out.yb))
			refuse ("naissance de la tete sous le fond (oeil trop grand pour la couronne)");
		if (!(2.0 * out.hs >= kMinHeadWidth))
			refuse ("tete de largeur < " + std::to_string (kMinHeadWidth) + " (compte trop grand pour les rayons)");
		return out;
	}

	Springing springing (Head head, int n, double innerRadius, double outerRadius, double memberWidth, double sagitta)
	{
		const Flanks f = flanks (n, innerRadius, outerRadius, memberWidth, sagitta);
		return springAt (f, outerRadius, head == Head::Pointed ? std::sqrt (3.0) : 1.0);
	}

	// Tete C1-P et sa naissance, toutes entrees verifiees. Points de la moitie
	// droite du contour de tete : T+, fin du lobe lateral, debut du lobe de
	// tete ; avec le raccord C13 (joined), milieu M de [c+, c0] entre les deux.
	struct JambGeometry
	{
		Flanks          flanks;
		Springing       springing;
		JambTrefoilHead head;
		Vector2d        lateral, top, middle;   // c+, c0, M
		Vector2d        tangency, lateralEnd, topStart;
		bool            joined = false;
	};

	// Distance de l'origine au segment [a, b].
	double originDistance (const Vector2d &a, const Vector2d &b)
	{
		const double vx = b.x - a.x, vy = b.y - a.y;
		const double length2 = vx * vx + vy * vy;
		const double w = length2 > 0.0 ? std::fmin (1.0, std::fmax (0.0, -(a.x * vx + a.y * vy) / length2)) : 0.0;
		return std::hypot (a.x + w * vx, a.y + w * vy);
	}

	// Tete C1-P sur les flancs f ; innerRadius = -infini pour une tete sans fond.
	JambGeometry jambGeometry (const Flanks &flanksOf, double innerRadius, double outerRadius, const JambTrefoil &lobes)
	{
		JambGeometry g;
		g.flanks = flanksOf;
		const Flanks &f = g.flanks;
		const double rho = lobes.lobe, kappa = lobes.overlap;
		requireFinite (rho, "lobe");
		requireFinite (kappa, "recouvrement");
		if (!(rho > 0.0))
			refuse ("lobe <= 0");
		if (!(kappa > 0.0))
			refuse ("recouvrement <= 0");
		if (!(rho * (2.0 * kappa + 1.0 / f.c) > 1.0))
			refuse ("lobe <= 1 / (2 recouvrement + 1 / cos(180/n)) = " + std::to_string (1.0 / (2.0 * kappa + 1.0 / f.c)) +
			        " (lobe de tete sous les lobes lateraux)");
		if (!(rho < f.c / (1.0 + f.c)))
			refuse ("lobe >= cos(180/n) / (1 + cos(180/n)) = " + std::to_string (f.c / (1.0 + f.c)) +
			        " (lobes lateraux secants l'un de l'autre)");

		// Domaine : 2 kappa rho > 1 - rho / cos alpha > 0, d'ou q > 0.
		const double lateralGap = 1.0 - rho / f.c;
		const double q = (2.0 * kappa * rho) * (2.0 * kappa * rho) - lateralGap * lateralGap;
		g.springing = springAt (f, outerRadius, std::sqrt (q) + rho);

		JambTrefoilHead &h = g.head;
		h.springing = g.springing.ys;
		h.halfWidth = g.springing.hs;
		h.radius = rho * h.halfWidth;
		h.lateralX = h.halfWidth - h.radius / f.c;
		h.headY = outerRadius - h.radius;
		if (!(h.springing - h.radius * f.s > f.yb))
			refuse ("naissance de la tete sous le fond : point de tangence du lobe lateral au flanc sous le coin du fond");

		const double r = h.radius;
		g.lateral = Vector2d (h.lateralX, h.springing);
		g.top = Vector2d (0.0, h.headY);
		g.middle = Vector2d ((g.lateral.x + g.top.x) / 2.0, (g.lateral.y + g.top.y) / 2.0);
		g.tangency = Vector2d (g.lateral.x + r * f.c, g.lateral.y - r * f.s);

		// u : de c+ vers c0 ; out : normale a u du cote de la cle et du flanc.
		const double dx = g.top.x - g.lateral.x, dy = g.top.y - g.lateral.y;
		const double halfDistance = std::hypot (dx, dy) / 2.0;
		const Vector2d u (dx / (2.0 * halfDistance), dy / (2.0 * halfDistance));
		const Vector2d out (u.y, -u.x);

		// Redent (C13) : raccord si le jeu 2 (kappa - 1) r entre les lobes atteint
		// kJambJoinMinGap, sinon intersection ou contact des lobes.
		g.joined = 2.0 * (kappa - 1.0) * r >= kJambJoinMinGap;
		if (g.joined)
		{
			const double along = 1.0 / kappa, across = std::sqrt ((kappa - 1.0) * (kappa + 1.0)) / kappa;
			g.lateralEnd = Vector2d (g.lateral.x + r * (along * u.x + across * out.x), g.lateral.y + r * (along * u.y + across * out.y));
			g.topStart = Vector2d (g.top.x + r * (-along * u.x + across * out.x), g.top.y + r * (-along * u.y + across * out.y));
		}
		else
		{
			const double height = std::sqrt (std::fmax (0.0, r * r - halfDistance * halfDistance));
			g.lateralEnd = Vector2d (g.middle.x + height * out.x, g.middle.y + height * out.y);
			g.topStart = g.lateralEnd;
		}

		// Le lobe lateral, entier, dans le cercle rayon_exterieur.
		const double reach = std::hypot (g.lateral.x, g.lateral.y) + r;
		if (!(reach <= outerRadius + kJambContainmentTolerance))
			refuse ("lobe lateral au-dela du rayon exterieur : |c+-| + r = " + std::to_string (reach) + " > rayon_exterieur = " +
			        std::to_string (outerRadius) + " (lobe de tete au niveau des lobes lateraux)");

		// Contour de tete hors du cercle rayon_interieur. Hypotheses, tenues par
		// les refus de RF-12 ci-dessus : x_l > 0 (borne haute, lobes lateraux
		// disjoints : x_l > r) et y0 > y_n (borne basse, q > 0). Sous elles, sur
		// chaque arc, le point le plus proche de l'origine est une extremite : le
		// point du cercle le plus proche de l'origine, dans la direction du centre
		// vers l'origine, est hors de l'arc.
		double nearest = std::fmin (std::hypot (g.tangency.x, g.tangency.y),
		                            std::fmin (std::hypot (g.lateralEnd.x, g.lateralEnd.y), std::hypot (g.topStart.x, g.topStart.y)));
		if (g.joined)
			nearest = std::fmin (nearest, std::fmin (originDistance (g.lateralEnd, g.middle), originDistance (g.middle, g.topStart)));
		if (!(nearest >= innerRadius))
			refuse ("contour de la tete sous le rayon interieur : distance a l'origine " + std::to_string (nearest) +
			        " < rayon_interieur = " + std::to_string (innerRadius) + " (le fond coupe la tete)");
		return g;
	}

	Vector2d mirrored (const Vector2d &p)
	{
		return Vector2d (-p.x, p.y);
	}

	// Contour de tete, de la naissance droite (ou T+) a la naissance gauche (ou
	// T-) ; arcs indexes a partir du premier sommet de la tete.
	struct HeadOutline
	{
		std::vector<Vector2d> points;
		std::vector<RoseArc>  arcs;
	};

	// Anneau du compartiment : coin bas droit, tete, fond de gauche a droite.
	RoseRing closeCompartment (const HeadOutline &head, double xb, double yb, double innerRadius, double sagitta)
	{
		const std::vector<Vector2d> &headPts = head.points;
		const Arc bottomArc (Circle (Vector2d (0.0, 0.0), innerRadius), Vector2d (-xb, yb), Vector2d (xb, yb), false);
		const std::vector<Vector2d> bottom = tessellate (bottomArc, sagitta);

		RoseRing ring;
		ring.points.reserve (headPts.size () + bottom.size ());
		ring.points.push_back (bottom.back ());
		ring.points.insert (ring.points.end (), headPts.begin (), headPts.end ());
		ring.points.insert (ring.points.end (), bottom.begin (), bottom.end () - 1);
		ring.arcs = head.arcs;
		for (RoseArc &a : ring.arcs)
			a.first += 1;
		ring.arcs.push_back ({Vector2d (0.0, 0.0), innerRadius, 1 + headPts.size (), bottom.size () - 1});
		return ring;
	}

	// Tete C2 (plein cintre, arc brise, trilobe C1) sur sa naissance.
	HeadOutline c2Head (Head head, const Springing &sp, double sagitta)
	{
		const double ys = sp.ys, hs = sp.hs;
		HeadOutline out;
		std::vector<Vector2d> &headPts = out.points;
		std::vector<RoseArc>  &headArcs = out.arcs;
		if (head == Head::Round)
		{
			const Arc arc (Circle (Vector2d (0.0, ys), hs), 0.0, M_PI, true);
			headPts = tessellateEven (arc, sagitta);
			headArcs.push_back ({arc.circle.center, hs, 0, headPts.size () - 1});
		}
		else if (head == Head::Trefoil)
		{
			const double r = kTrefoilLobeRatio * hs;
			const Arc right (Circle (Vector2d (hs - r, ys), r), 0.0, M_PI / 2.0, true);
			const Arc top (Circle (Vector2d (0.0, ys + hs - r), r), 0.0, M_PI, true);
			const Arc left (Circle (Vector2d (r - hs, ys), r), M_PI / 2.0, M_PI, true);
			std::vector<Vector2d> pr = tessellate (right, sagitta);
			std::vector<Vector2d> pt = tessellateEven (top, sagitta);
			std::vector<Vector2d> pl = tessellate (left, sagitta);
			// Naissances et redents poses exactement, symetriques par construction.
			const Vector2d cuspRight (hs / 2.0, ys + hs / 2.0), cuspLeft (-hs / 2.0, ys + hs / 2.0);
			pr.front () = Vector2d (hs, ys);
			pr.back () = cuspRight;
			pt.front () = cuspRight;
			pt.back () = cuspLeft;
			pl.front () = cuspLeft;
			pl.back () = Vector2d (-hs, ys);
			headPts = pr;
			headPts.insert (headPts.end (), pt.begin () + 1, pt.end ());
			headPts.insert (headPts.end (), pl.begin () + 1, pl.end ());
			headArcs.push_back ({right.circle.center, r, 0, pr.size () - 1});
			headArcs.push_back ({top.circle.center, r, pr.size () - 1, pt.size () - 1});
			headArcs.push_back ({left.circle.center, r, pr.size () + pt.size () - 2, pl.size () - 1});
		}
		else
		{
			const ArchGeom geom = buildArch ({Vector2d (-hs, ys), Vector2d (hs, ys), 1.0});
			const double maxAngle = maxSegmentAngle (geom.circleL.radius, sagitta);
			const std::size_t left = segmentCount (geom.arcLeft.spanAngle (), maxAngle);
			const std::size_t right = segmentCount (geom.arcRight.spanAngle (), maxAngle);
			headPts = gothic::detail::archOutlineCcw (geom, maxAngle);
			if (headPts.size () != left + right + 1)
				throw std::logic_error ("rose : archOutlineCcw ne rend pas le compte de segments attendu");
			headArcs.push_back ({geom.circleL.center, geom.circleL.radius, 0, left});
			headArcs.push_back ({geom.circleR.center, geom.circleR.radius, left, right});
		}
		return out;
	}

	// Tete C1-P et raccords C13 (voir jambTrefoilCompartment).
	HeadOutline jambHead (const JambGeometry &g, double sagitta)
	{
		const double r = g.head.radius;
		const Vector2d &lateral = g.lateral, &top = g.top, &middle = g.middle;
		const Vector2d &tangency = g.tangency, &lateralEnd = g.lateralEnd, &topStart = g.topStart;
		const bool joined = g.joined;

		const Arc right (Circle (lateral, r), tangency, lateralEnd, true);
		const Arc headArc (Circle (top, r), topStart, mirrored (topStart), true);
		std::vector<Vector2d> pr = tessellate (right, sagitta);
		std::vector<Vector2d> pt = tessellateEven (headArc, sagitta);
		pr.front () = tangency;
		pr.back () = lateralEnd;
		pt.front () = topStart;
		pt.back () = mirrored (topStart);

		// Lobe lateral gauche : image miroir du droit, parcourue en sens inverse.
		std::vector<Vector2d> pl (pr.size ());
		for (std::size_t i = 0; i < pr.size (); ++i)
			pl[i] = mirrored (pr[pr.size () - 1 - i]);

		HeadOutline out;
		std::vector<Vector2d> &headPts = out.points;
		headPts = pr;
		if (joined)
			headPts.push_back (middle);
		headPts.insert (headPts.end (), pt.begin () + (joined ? 0 : 1), pt.end ());
		if (joined)
			headPts.push_back (mirrored (middle));
		headPts.insert (headPts.end (), pl.begin () + (joined ? 0 : 1), pl.end ());

		// Ecart d'indice entre la fin d'un lobe et le debut du suivant : 0 au redent
		// commun ; 2 avec le raccord (point de contact, milieu M, point de contact).
		const std::size_t step = joined ? 2 : 0;
		const std::size_t topFirst = pr.size () - 1 + step;
		const std::size_t leftFirst = topFirst + pt.size () - 1 + step;
		out.arcs.push_back ({lateral, r, 0, pr.size () - 1});
		out.arcs.push_back ({top, r, topFirst, pt.size () - 1});
		out.arcs.push_back ({mirrored (lateral), r, leftFirst, pl.size () - 1});
		return out;
	}
} // namespace

double scaleOf (double diameter)
{
	requireFinite (diameter, "diametre");
	if (!(diameter > 0.0))
		refuse ("diametre <= 0");
	return diameter / kCanonicalDiameter;
}

double maxSegmentAngle (double radius, double sagitta)
{
	requireFinite (radius, "rayon");
	requireFinite (sagitta, "fleche");
	if (!(radius > 0.0))
		refuse ("rayon <= 0");
	if (!(sagitta > 0.0))
		refuse ("fleche <= 0");
	if (sagitta >= 2.0 * radius)
		return 2.0 * M_PI;
	return 4.0 * std::asin (std::sqrt (sagitta / (2.0 * radius)));
}

std::size_t circleVertexCount (double radius, int multiple, double sagitta)
{
	if (multiple < 1)
		refuse ("compte < 1");
	std::size_t n = segmentCount (2.0 * M_PI, maxSegmentAngle (radius, sagitta));
	if (n < 3)
		n = 3;
	const std::size_t m = static_cast<std::size_t> (multiple);
	n = ((n + m - 1) / m) * m;
	if (n > kMaxArcSegments)
		refuse ("cercle de plus de " + std::to_string (kMaxArcSegments) + " sommets");
	return n;
}

RoseRing circleRing (double radius, int multiple, double phaseDeg, double sagitta)
{
	requireFinite (phaseDeg, "phase");
	const std::size_t n = circleVertexCount (radius, multiple, sagitta);
	RoseRing ring;
	ring.points.reserve (n);
	for (std::size_t i = 0; i < n; ++i)
	{
		const double theta = radians (phaseDeg + 360.0 * static_cast<double> (i) / static_cast<double> (n));
		ring.points.emplace_back (radius * std::cos (theta), radius * std::sin (theta));
	}
	ring.arcs.push_back ({Vector2d (0.0, 0.0), radius, 0, n});
	return ring;
}

RoseCircle roundHeadCircle (int n, double innerRadius, double outerRadius, double memberWidth, double sagitta)
{
	const Springing sp = springing (Head::Round, n, innerRadius, outerRadius, memberWidth, sagitta);
	return {Vector2d (0.0, sp.ys), sp.hs};
}

double trefoilLobeRadius (int n, double innerRadius, double outerRadius, double memberWidth, double sagitta)
{
	return kTrefoilLobeRatio * roundHeadCircle (n, innerRadius, outerRadius, memberWidth, sagitta).radius;
}

bool trefoilLobeFits (double lobeRadius, double memberWidth)
{
	return !(lobeRadius < kTrefoilMinLobeToMember * memberWidth);
}

RoseRing compartment (Head head, int n, double innerRadius, double outerRadius, double memberWidth, double sagitta)
{
	const Springing sp = springing (head, n, innerRadius, outerRadius, memberWidth, sagitta);
	return closeCompartment (c2Head (head, sp, sagitta), sp.xb, sp.yb, innerRadius, sagitta);
}

JambTrefoilHead jambTrefoilHead (int n, double innerRadius, double outerRadius, double memberWidth,
                                 const JambTrefoil &lobes, double sagitta)
{
	const Flanks f = flanks (n, innerRadius, outerRadius, memberWidth, sagitta);
	return jambGeometry (f, innerRadius, outerRadius, lobes).head;
}

RoseRing jambTrefoilCompartment (int n, double innerRadius, double outerRadius, double memberWidth,
                                 const JambTrefoil &lobes, double sagitta)
{
	const Flanks f = flanks (n, innerRadius, outerRadius, memberWidth, sagitta);
	const JambGeometry g = jambGeometry (f, innerRadius, outerRadius, lobes);
	return closeCompartment (jambHead (g, sagitta), g.springing.xb, g.springing.yb, innerRadius, sagitta);
}

RoseRing rotated (const RoseRing &ring, double angleDeg)
{
	requireFinite (angleDeg, "angle");
	const double psi = radians (angleDeg);
	const double c = std::cos (psi), s = std::sin (psi);
	const auto turn = [c, s] (const Vector2d &p) { return Vector2d (p.x * c - p.y * s, p.x * s + p.y * c); };

	RoseRing out;
	out.points.reserve (ring.points.size ());
	for (const Vector2d &p : ring.points)
		out.points.push_back (turn (p));
	out.arcs = ring.arcs;
	for (RoseArc &a : out.arcs)
		a.center = turn (a.center);
	return out;
}

RoseRing posed (const RoseRing &sector, double axisDeg)
{
	requireFinite (axisDeg, "angle");
	return rotated (sector, axisDeg - 90.0);
}

RoseSector posed (const RoseSector &sector, double axisDeg)
{
	requireFinite (axisDeg, "angle");
	if (sector.rings.empty ())
		refuse ("secteur sans anneau");
	for (std::size_t i = 0; i < sector.rings.size (); ++i)
		if (sector.rings[i].points.size () < 3)
			refuse ("anneau " + std::to_string (i) + " du secteur de moins de 3 sommets");
	RoseSector out;
	out.rings.reserve (sector.rings.size ());
	for (const RoseRing &ring : sector.rings)
		out.rings.push_back (posed (ring, axisDeg));
	return out;
}

RoseRing compartment (const CompartmentShape &shape, double sagitta)
{
	if (shape.head.jambs)
		return jambTrefoilCompartment (shape.count, shape.innerRadius, shape.outerRadius, shape.memberWidth,
		                               shape.head.lobes, sagitta);
	return compartment (shape.head.head, shape.count, shape.innerRadius, shape.outerRadius, shape.memberWidth, sagitta);
}

// ----------------------------------------------------------------------------
// Decalage analytique d'une tete (F1)
// ----------------------------------------------------------------------------

namespace
{
	// Piece d'un contour : arc de cercle de a a b, dans le sens direct autour de
	// son centre si ccw, ou segment [a, b]. Extremites exactes.
	struct Piece
	{
		bool     arc = true;
		bool     ccw = true;
		Vector2d center;
		double   radius = 0.0;
		Vector2d a, b;
	};

	double distance (const Vector2d &p, const Vector2d &q)
	{
		return std::hypot (q.x - p.x, q.y - p.y);
	}

	double angleOf (const Vector2d &c, const Vector2d &p)
	{
		return std::atan2 (p.y - c.y, p.x - c.x);
	}

	// Angle de `from` a `to` dans le sens de parcours, dans [0, 2 pi).
	double turn (double from, double to, bool ccw)
	{
		double d = std::fmod (ccw ? to - from : from - to, 2.0 * M_PI);
		if (d < 0.0)
			d += 2.0 * M_PI;
		return d;
	}

	double pieceLength (const Piece &q)
	{
		if (!q.arc)
			return distance (q.a, q.b);
		return turn (angleOf (q.center, q.a), angleOf (q.center, q.b), q.ccw) * q.radius;
	}

	// Abscisse curviligne s de p, suppose sur le support de q ; vrai si p est
	// dans la piece a kOffsetTolerance pres.
	bool along (const Piece &q, const Vector2d &p, double &s)
	{
		const double length = pieceLength (q);
		if (q.arc)
		{
			s = turn (angleOf (q.center, q.a), angleOf (q.center, p), q.ccw) * q.radius;
			// Juste avant a : abscisse negative.
			if (s > length + kOffsetTolerance && 2.0 * M_PI * q.radius - s <= kOffsetTolerance)
				s -= 2.0 * M_PI * q.radius;
		}
		else
		{
			const double dx = q.b.x - q.a.x, dy = q.b.y - q.a.y;
			s = ((p.x - q.a.x) * dx + (p.y - q.a.y) * dy) / length;
		}
		return s >= -kOffsetTolerance && s <= length + kOffsetTolerance;
	}

	// Distance de p a la piece q (arc ou segment, extremites comprises).
	double distanceTo (const Piece &q, const Vector2d &p)
	{
		if (q.arc)
		{
			const double d = distance (q.center, p);
			if (d > 0.0)
			{
				const Vector2d foot (q.center.x + q.radius * (p.x - q.center.x) / d, q.center.y + q.radius * (p.y - q.center.y) / d);
				double s = 0.0;
				if (along (q, foot, s))
					return std::fabs (d - q.radius);
			}
			return std::fmin (distance (p, q.a), distance (p, q.b));
		}
		const double dx = q.b.x - q.a.x, dy = q.b.y - q.a.y, l2 = dx * dx + dy * dy;
		const double t = l2 > 0.0 ? std::fmin (1.0, std::fmax (0.0, ((p.x - q.a.x) * dx + (p.y - q.a.y) * dy) / l2)) : 0.0;
		return std::hypot (p.x - q.a.x - t * dx, p.y - q.a.y - t * dy);
	}

	// Decalage de largeur w du cote exterieur (a droite du sens de parcours
	// d'un contour direct, que la tete parcourt de la naissance droite vers la
	// cle) : arc de meme centre, rayon + w ; segment translate de w.
	Piece offsetPiece (const Piece &q, double w)
	{
		Piece o = q;
		if (q.arc)
		{
			const double k = (q.radius + w) / q.radius;
			o.radius = q.radius + w;
			o.a = Vector2d (q.center.x + k * (q.a.x - q.center.x), q.center.y + k * (q.a.y - q.center.y));
			o.b = Vector2d (q.center.x + k * (q.b.x - q.center.x), q.center.y + k * (q.b.y - q.center.y));
			return o;
		}
		const double l = distance (q.a, q.b);
		const Vector2d n ((q.b.y - q.a.y) / l, -(q.b.x - q.a.x) / l);
		o.a = Vector2d (q.a.x + w * n.x, q.a.y + w * n.y);
		o.b = Vector2d (q.b.x + w * n.x, q.b.y + w * n.y);
		return o;
	}

	// Points communs du cercle (c, r) et de la droite passant par p, de
	// direction unitaire d.
	std::vector<Vector2d> circleLine (const Vector2d &c, double r, const Vector2d &p, const Vector2d &d)
	{
		const double t = (c.x - p.x) * d.x + (c.y - p.y) * d.y;
		const Vector2d foot (p.x + t * d.x, p.y + t * d.y);
		const double h2 = r * r - (c.x - foot.x) * (c.x - foot.x) - (c.y - foot.y) * (c.y - foot.y);
		if (h2 < 0.0)
			return {};
		const double h = std::sqrt (h2);
		return {Vector2d (foot.x + h * d.x, foot.y + h * d.y), Vector2d (foot.x - h * d.x, foot.y - h * d.y)};
	}

	std::vector<Vector2d> circleCircle (const Vector2d &c0, double r0, const Vector2d &c1, double r1)
	{
		const double dx = c1.x - c0.x, dy = c1.y - c0.y, d = std::hypot (dx, dy);
		if (!(d > 0.0))
			return {};
		const double a = (r0 * r0 - r1 * r1 + d * d) / (2.0 * d);
		const double h2 = r0 * r0 - a * a;
		if (h2 < 0.0)
			return {};
		const double h = std::sqrt (h2);
		const Vector2d m (c0.x + a * dx / d, c0.y + a * dy / d);
		return {Vector2d (m.x - h * dy / d, m.y + h * dx / d), Vector2d (m.x + h * dy / d, m.y - h * dx / d)};
	}

	Vector2d unit (const Vector2d &a, const Vector2d &b)
	{
		const double l = distance (a, b);
		return Vector2d ((b.x - a.x) / l, (b.y - a.y) / l);
	}

	// Points communs des supports (cercle ou droite) de deux pieces.
	std::vector<Vector2d> meet (const Piece &p, const Piece &q)
	{
		if (p.arc && q.arc)
			return circleCircle (p.center, p.radius, q.center, q.radius);
		if (p.arc)
			return circleLine (p.center, p.radius, q.a, unit (q.a, q.b));
		if (q.arc)
			return circleLine (q.center, q.radius, p.a, unit (p.a, p.b));
		const Vector2d d = unit (p.a, p.b), e = unit (q.a, q.b);
		const double det = d.x * e.y - d.y * e.x;
		if (det == 0.0)
			return {};
		const double t = ((q.a.x - p.a.x) * e.y - (q.a.y - p.a.y) * e.x) / det;
		return {Vector2d (p.a.x + t * d.x, p.a.y + t * d.y)};
	}

	// Moitie droite du contour de tete, de la naissance droite (C2) ou du point
	// de tangence T+ (C1-P) jusqu'a l'axe, et contour entier.
	struct HalfHead
	{
		std::vector<Piece> pieces;
		Vector2d           start;                // premier point de la tete
		bool               convexStart = false;  // coin saillant entre le flanc et la tete (C2)
		bool               cusp = false;         // redent entre le premier et le dernier arc
		bool               toAxis = false;       // arc brise : decalage prolonge jusqu'a l'axe
		Flanks             flanks;
		HeadOutline        outline;
	};

	Piece arcPiece (const Vector2d &c, double r, const Vector2d &a, const Vector2d &b)
	{
		Piece p;
		p.center = c;
		p.radius = r;
		p.a = a;
		p.b = b;
		return p;
	}

	Piece segmentPiece (const Vector2d &a, const Vector2d &b)
	{
		Piece p;
		p.arc = false;
		p.a = a;
		p.b = b;
		return p;
	}

	// innerRadius = -infini pour une tete sans fond (flancs f de openFlanks).
	HalfHead halfHead (const HeadShape &shape, const Flanks &f, double innerRadius, double outerRadius, double sagitta)
	{
		HalfHead h;
		h.flanks = f;
		if (shape.jambs)
		{
			const JambGeometry g = jambGeometry (f, innerRadius, outerRadius, shape.lobes);
			const double r = g.head.radius;
			h.outline = jambHead (g, sagitta);
			h.start = g.tangency;
			h.cusp = true;
			h.pieces.push_back (arcPiece (g.lateral, r, g.tangency, g.lateralEnd));
			if (g.joined)
			{
				h.pieces.push_back (segmentPiece (g.lateralEnd, g.middle));
				h.pieces.push_back (segmentPiece (g.middle, g.topStart));
			}
			h.pieces.push_back (arcPiece (g.top, r, g.topStart, Vector2d (0.0, g.top.y + r)));
			return h;
		}
		const Springing sp = springAt (f, outerRadius, shape.head == Head::Pointed ? std::sqrt (3.0) : 1.0);
		const double ys = sp.ys, hs = sp.hs;
		h.outline = c2Head (shape.head, sp, sagitta);
		h.start = Vector2d (hs, ys);
		h.convexStart = true;
		if (shape.head == Head::Round)
			h.pieces.push_back (arcPiece (Vector2d (0.0, ys), hs, h.start, Vector2d (0.0, ys + hs)));
		else if (shape.head == Head::Trefoil)
		{
			const double r = kTrefoilLobeRatio * hs;
			const Vector2d cusp (hs / 2.0, ys + hs / 2.0);
			h.pieces.push_back (arcPiece (Vector2d (hs - r, ys), r, h.start, cusp));
			h.pieces.push_back (arcPiece (Vector2d (0.0, ys + hs - r), r, cusp, Vector2d (0.0, ys + hs)));
			h.cusp = true;
		}
		else
		{
			const ArchGeom geom = buildArch ({Vector2d (-hs, ys), Vector2d (hs, ys), 1.0});
			h.pieces.push_back (arcPiece (geom.circleL.center, geom.circleL.radius, h.start, geom.apex));
			h.toAxis = true;
		}
		return h;
	}

	// Decalage de largeur w de la moitie droite de la tete, de son debut a
	// l'axe : piece par piece, puis coupe au redent par l'intersection des deux
	// decalages qui l'encadrent. Les candidats sont les intersections d'un
	// decalage d'avant le redent (lobe lateral, segment C13 du lobe lateral) et
	// d'un decalage d'apres (segment C13 du lobe de tete, lobe de tete), dans
	// les deux pieces et a une distance >= w de toute la moitie de tete ; un
	// decalage que l'intersection depasse disparait. Arc brise : prolonge
	// jusqu'a l'axe (onglet). Coin saillant entre le flanc et la tete (C2) :
	// arc de rayon w centre au coin, de la normale du flanc a celle de la tete.
	std::vector<Piece> offsetChain (const HalfHead &h, double w)
	{
		std::vector<Piece> off;
		for (const Piece &p : h.pieces)
			off.push_back (offsetPiece (p, w));

		std::vector<Piece> chain;
		if (h.convexStart)
		{
			const Vector2d n (h.flanks.c, -h.flanks.s);   // normale exterieure du flanc droit
			chain.push_back (arcPiece (h.start, w, Vector2d (h.start.x + w * n.x, h.start.y + w * n.y), off.front ().a));
		}

		if (h.cusp)
		{
			const std::size_t last = off.size () - 1;
			std::vector<std::size_t> before {0}, after {last};
			if (off.size () == 4)
			{
				before.push_back (1);
				after.insert (after.begin (), 2);
			}
			std::size_t bi = 0, aj = 0, found = 0;
			Vector2d trim;
			for (std::size_t i : before)
				for (std::size_t j : after)
					for (const Vector2d &x : meet (off[i], off[j]))
					{
						double si = 0.0, sj = 0.0;
						if (!along (off[i], x, si) || !along (off[j], x, sj))
							continue;
						bool clear = true;
						for (const Piece &p : h.pieces)
							clear = clear && !(distanceTo (p, x) < w - kOffsetTolerance);
						if (!clear)
							continue;
						if (found > 0 && distance (x, trim) <= kOffsetTolerance)
							continue;
						if (found == 0)
						{
							bi = i;
							aj = j;
							trim = x;
						}
						++found;
					}
			if (found != 1)
				refuse ("decalage de la tete sans intersection unique au redent (" + std::to_string (found) +
				        " intersections admises)");
			for (std::size_t k = 0; k < bi; ++k)
				chain.push_back (off[k]);
			Piece head = off[bi];
			head.b = trim;
			Piece tail = off[aj];
			tail.a = trim;
			for (const Piece &p : {head, tail})
				if (distance (p.a, p.b) > kOffsetTolerance)
					chain.push_back (p);
			for (std::size_t k = aj + 1; k < off.size (); ++k)
				chain.push_back (off[k]);
		}
		else
			chain.insert (chain.end (), off.begin (), off.end ());

		if (h.toAxis)
		{
			Piece &last = chain.back ();
			const double y2 = last.radius * last.radius - last.center.x * last.center.x;
			last.b = Vector2d (0.0, last.center.y + std::sqrt (y2));
		}
		return chain;
	}

	// Point d'une chaine : piece, abscisse curviligne dans la piece, position.
	struct ChainPoint
	{
		std::size_t piece = 0;
		double      s = 0.0;
		Vector2d    p;
	};

	bool before (const ChainPoint &u, const ChainPoint &v)
	{
		return u.piece < v.piece || (u.piece == v.piece && u.s < v.s);
	}

	// Points communs de la chaine et d'une courbe (droite n . p = c, n unitaire,
	// ou cercle centre a l'origine de rayon c si circle), dans l'ordre de la
	// chaine ; un point a la jonction de deux pieces n'est compte qu'une fois.
	std::vector<ChainPoint> cuts (const std::vector<Piece> &chain, const Vector2d &n, double c, bool circle)
	{
		std::vector<ChainPoint> out;
		for (std::size_t k = 0; k < chain.size (); ++k)
		{
			const Piece &q = chain[k];
			std::vector<Vector2d> pts;
			if (circle)
				pts = meet (q, arcPiece (Vector2d (0.0, 0.0), c, Vector2d (), Vector2d ()));
			else
			{
				const Vector2d foot (c * n.x, c * n.y), d (-n.y, n.x);
				pts = q.arc ? circleLine (q.center, q.radius, foot, d) : std::vector<Vector2d> ();
				if (!q.arc)
				{
					const double da = n.x * q.a.x + n.y * q.a.y - c, db = n.x * q.b.x + n.y * q.b.y - c;
					if (da != db)
					{
						const double t = da / (da - db);
						pts.push_back (Vector2d (q.a.x + t * (q.b.x - q.a.x), q.a.y + t * (q.b.y - q.a.y)));
					}
				}
			}
			std::vector<ChainPoint> here;
			for (const Vector2d &p : pts)
			{
				ChainPoint cp;
				cp.piece = k;
				cp.p = p;
				if (along (q, p, cp.s))
					here.push_back (cp);
			}
			if (here.size () == 2 && here[1].s < here[0].s)
				std::swap (here[0], here[1]);
			for (const ChainPoint &cp : here)
				if (out.empty () || distance (out.back ().p, cp.p) > kOffsetTolerance)
					out.push_back (cp);
		}
		return out;
	}

	// Partie de la chaine de u a v (u avant v).
	std::vector<Piece> between (const std::vector<Piece> &chain, const ChainPoint &u, const ChainPoint &v)
	{
		std::vector<Piece> out;
		for (std::size_t k = u.piece; k <= v.piece; ++k)
		{
			Piece q = chain[k];
			if (k == u.piece)
				q.a = u.p;
			if (k == v.piece)
				q.b = v.p;
			if (distance (q.a, q.b) > kOffsetTolerance)
				out.push_back (q);
		}
		return out;
	}

	// Plus grande distance a l'origine d'un point des pieces.
	double farthest (const std::vector<Piece> &pieces)
	{
		double best = 0.0;
		for (const Piece &q : pieces)
		{
			best = std::fmax (best, std::fmax (std::hypot (q.a.x, q.a.y), std::hypot (q.b.x, q.b.y)));
			const double d = std::hypot (q.center.x, q.center.y);
			if (q.arc && d > 0.0)
			{
				const Vector2d far (q.center.x * (1.0 + q.radius / d), q.center.y * (1.0 + q.radius / d));
				double s = 0.0;
				if (along (q, far, s))
					best = std::fmax (best, d + q.radius);
			}
		}
		return best;
	}

	Piece reflected (const Piece &q, const Vector2d &n)
	{
		const auto r = [&n] (const Vector2d &p) {
			const double k = 2.0 * (n.x * p.x + n.y * p.y);
			return Vector2d (p.x - k * n.x, p.y - k * n.y);
		};
		Piece o = q;
		o.center = r (q.center);
		o.a = r (q.a);
		o.b = r (q.b);
		o.ccw = !q.ccw;
		return o;
	}

	// Anneau construit piece a piece depuis un premier sommet : chaque arc est
	// tessele a la fleche C5, extremites exactes.
	struct RingBuilder
	{
		RoseRing ring;
		double   sagitta = kSagitta;

		void add (const Vector2d &p)
		{
			ring.points.push_back (p);
		}

		// Piece q de la position courante (q.a, ou q.b si !forward) a l'autre extremite.
		void add (const Piece &q, bool forward)
		{
			const Vector2d &from = forward ? q.a : q.b, &to = forward ? q.b : q.a;
			if (!q.arc)
			{
				ring.points.push_back (to);
				return;
			}
			const Arc arc (Circle (q.center, q.radius), from, to, forward ? q.ccw : !q.ccw);
			std::vector<Vector2d> pts = tessellate (arc, sagitta);
			pts.front () = from;
			pts.back () = to;
			ring.arcs.push_back ({q.center, q.radius, ring.points.size () - 1, pts.size () - 1});
			ring.points.insert (ring.points.end (), pts.begin () + 1, pts.end ());
		}

		// Contour dont le premier sommet suit la position courante.
		void add (const HeadOutline &head)
		{
			const std::size_t first = ring.points.size ();
			ring.points.insert (ring.points.end (), head.points.begin (), head.points.end ());
			for (RoseArc a : head.arcs)
			{
				a.first += first;
				ring.arcs.push_back (a);
			}
		}

		// Ferme l'anneau : le dernier sommet, egal au premier, est retire.
		RoseRing close ()
		{
			if (ring.points.size () > 1 && distance (ring.points.back (), ring.points.front ()) <= kOffsetTolerance)
				ring.points.pop_back ();
			return std::move (ring);
		}
	};

	// Image miroir (x -> -x) d'un anneau, parcourue en sens inverse : direct, le
	// premier sommet garde.
	RoseRing mirroredRing (const RoseRing &ring)
	{
		const std::size_t n = ring.points.size ();
		RoseRing out;
		out.points.resize (n);
		for (std::size_t j = 0; j < n; ++j)
			out.points[j] = mirrored (ring.points[(n - j) % n]);
		for (const RoseArc &a : ring.arcs)
			out.arcs.push_back ({mirrored (a.center), a.radius, (2 * n - a.first - a.segments) % n, a.segments});
		return out;
	}

	double degrees (double radians)
	{
		return radians * (180.0 / M_PI);
	}
} // namespace

double headLobeRadius (const HeadShape &head, int n, double outerRadius, double memberWidth)
{
	const Flanks f = openFlanks (n, outerRadius, memberWidth);
	if (head.jambs)
		return jambGeometry (f, -std::numeric_limits<double>::infinity (), outerRadius, head.lobes).head.radius;
	const Springing sp = springAt (f, outerRadius, head.head == Head::Pointed ? std::sqrt (3.0) : 1.0);
	return head.head == Head::Trefoil ? kTrefoilLobeRatio * sp.hs : 0.0;
}

RoseSector offsetPair (const CompartmentShape &inner, const HeadShape &outerHead, int outerCount, double outerRadius,
                       double memberWidth, double arcature, double sagitta)
{
	compartment (inner, sagitta);
	if (outerCount != 2 * inner.count)
		refuse ("compte exterieur " + std::to_string (outerCount) + " different de 2 x compte interieur (" +
		        std::to_string (inner.count) + ")");
	requireFinite (arcature, "arcature");
	requireFinite (outerRadius, "rayon_exterieur");
	requireFinite (memberWidth, "membre");
	if (!(arcature > 0.0))
		refuse ("arcature <= 0");
	if (!(std::fabs (memberWidth - inner.memberWidth) <= kOffsetTolerance))
		refuse ("membre de la paire different de celui du compartiment interieur : les flancs exterieurs prolongent "
		        "les colonnettes interieures");
	headLobeRadius (outerHead, outerCount, outerRadius, memberWidth);

	// Fond : decalage de la moitie droite de la tete interieure, repere de son axe.
	const Flanks fi = flanks (inner.count, inner.innerRadius, inner.outerRadius, inner.memberWidth, sagitta);
	const HalfHead innerHalf = halfHead (inner.head, fi, inner.innerRadius, inner.outerRadius, sagitta);
	const std::vector<Piece> chain = offsetChain (innerHalf, arcature);

	// Flancs du compartiment droit, d'axe -180 / outerCount : celui qui prolonge
	// le flanc droit interieur (normale (cos a, -sin a), a = 180 / inner.count)
	// et le flanc commun x = membre / 2.
	const double half = memberWidth / 2.0;
	const std::vector<ChainPoint> right = cuts (chain, Vector2d (fi.c, -fi.s), -half, false);
	const std::vector<ChainPoint> common = cuts (chain, Vector2d (1.0, 0.0), half, false);
	if (right.size () != 1 || common.size () != 1)
		refuse ("fond decale coupe " + std::to_string (right.size ()) + " fois par le flanc exterieur et " +
		        std::to_string (common.size ()) + " fois par le flanc commun (une fois chacun attendu)");
	if (!before (right.front (), common.front ()))
		refuse ("fond decale : flancs exterieurs sans largeur au fond (le flanc commun coupe le fond avant le flanc exterieur)");
	const std::vector<Piece> bottom = between (chain, right.front (), common.front ());
	if (bottom.empty ())
		refuse ("fond decale : flancs exterieurs sans largeur au fond (les deux flancs coupent le fond au meme point, a "
		        "kOffsetTolerance pres)");

	// Tete exterieure, dans son repere, puis tournee de -180 / outerCount.
	const Flanks fo = openFlanks (outerCount, outerRadius, memberWidth);
	const HalfHead outerHalf =
	    halfHead (outerHead, fo, -std::numeric_limits<double>::infinity (), outerRadius, sagitta);
	double headNearest = std::numeric_limits<double>::infinity ();
	for (const Vector2d &p : outerHalf.outline.points)
		headNearest = std::fmin (headNearest, std::hypot (p.x, p.y));
	const double reach = farthest (bottom);
	if (!(reach < headNearest))
		refuse ("arcature : fond decale au niveau des tetes exterieures (distance a l'origine " + std::to_string (reach) +
		        " >= " + std::to_string (headNearest) + ", point de tete le plus proche)");
	RoseRing headRing;
	headRing.points = outerHalf.outline.points;
	headRing.arcs = outerHalf.outline.arcs;
	headRing = rotated (headRing, -180.0 / static_cast<double> (outerCount));
	HeadOutline head;
	head.points = std::move (headRing.points);
	head.arcs = std::move (headRing.arcs);

	// Compartiment droit : coin du flanc exterieur, tete, coin du flanc commun,
	// fond du flanc commun au flanc exterieur.
	RingBuilder b;
	b.sagitta = sagitta;
	b.add (right.front ().p);
	b.add (head);
	b.add (common.front ().p);
	for (std::size_t k = bottom.size (); k-- > 0;)
		b.add (bottom[k], false);
	RoseSector pair;
	pair.rings.push_back (b.close ());
	pair.rings.push_back (mirroredRing (pair.rings.front ()));
	return pair;
}

RoseSector pairSpandrels (const HeadShape &outerHead, int outerCount, double outerRadius, double memberWidth,
                          double spandrelRadius, double spandrelMember, double sagitta)
{
	headLobeRadius (outerHead, outerCount, outerRadius, memberWidth);
	requireFinite (spandrelRadius, "rayon_exterieur de l'ecoincon");
	requireFinite (spandrelMember, "membre de l'ecoincon");
	if (!(spandrelRadius > 0.0))
		refuse ("rayon_exterieur de l'ecoincon <= 0");
	if (spandrelMember < 0.0)
		refuse ("membre de l'ecoincon < 0");
	if (!(spandrelMember > memberWidth / 2.0))
		refuse ("membre de l'ecoincon <= membre / 2 : les tetes dilatees ne se rejoignent pas au-dessus de la colonnette");

	// Repere du compartiment a gauche de l'ecoincon ; colonnette sur la
	// demi-droite a -180 / outerCount, normale (cos a, -sin a).
	const Flanks fo = openFlanks (outerCount, outerRadius, memberWidth);
	const HalfHead half = halfHead (outerHead, fo, -std::numeric_limits<double>::infinity (), outerRadius, sagitta);
	const std::vector<Piece> chain = offsetChain (half, spandrelMember);
	const Vector2d n (fo.c, -fo.s);
	const std::vector<ChainPoint> axis = cuts (chain, n, 0.0, false);
	if (axis.empty ())
		refuse ("ecoincon : la tete dilatee ne coupe pas l'axe de la colonnette");
	const ChainPoint &bottom = axis.front ();
	RoseSector out;
	if (!(std::hypot (bottom.p.x, bottom.p.y) < spandrelRadius))
		return out;
	ChainPoint top;
	bool reached = false;
	for (const ChainPoint &cp : cuts (chain, Vector2d (), spandrelRadius, true))
		if (before (bottom, cp))
		{
			top = cp;
			reached = true;
			break;
		}
	if (!reached)
		refuse ("ecoincon : la tete dilatee n'atteint pas le cercle rayon_exterieur = " + std::to_string (spandrelRadius));
	for (std::size_t k = 1; k < axis.size (); ++k)
		if (before (axis[k], top))
			refuse ("ecoincon : l'axe de la colonnette coupe la tete dilatee plus d'une fois sous le cercle");

	// Vide : colonnette, cote droit (image miroir), arc du cercle, cote gauche.
	// Cote sans piece plus longue que kOffsetTolerance : V sur le cercle, vide
	// vide.
	const std::vector<Piece> side = between (chain, bottom, top);
	if (side.empty ())
		return out;
	RingBuilder b;
	b.sagitta = sagitta;
	b.add (bottom.p);
	for (const Piece &q : side)
		b.add (reflected (q, n), true);
	Piece cap = arcPiece (Vector2d (0.0, 0.0), spandrelRadius, reflected (side.back (), n).b, top.p);
	b.add (cap, true);
	for (std::size_t k = side.size (); k-- > 0;)
		b.add (side[k], false);
	const double alpha = degrees (M_PI / static_cast<double> (outerCount));
	const RoseRing onAxis = rotated (b.close (), alpha);
	out.rings.push_back (onAxis);
	out.rings.push_back (rotated (onAxis, 2.0 * alpha));
	return out;
}

} // namespace cgarchi::rose
