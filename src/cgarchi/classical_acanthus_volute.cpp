#include <cgarchi/classical_acanthus_detail.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/classical_volute.h>

namespace cgarchi::classical::detail
{
namespace
{

constexpr double kPi = 3.14159265358979323846;
constexpr double kDeg = kPi / 180.0;
using Vec = std::array<double, 3>;

Vec Add (const Vec &a, const Vec &b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
Vec Sub (const Vec &a, const Vec &b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
Vec Mul (double s, const Vec &a) { return {s * a[0], s * a[1], s * a[2]}; }
double Dot (const Vec &a, const Vec &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
Vec Cross (const Vec &a, const Vec &b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
double Norm (const Vec &a) { return std::sqrt (Dot (a, a)); }
Vec Unit (const Vec &a) { return Mul (1.0 / Norm (a), a); }

[[noreturn]] void Fail (const std::string &what)
{
	throw std::invalid_argument ("BuildVoluteRibbon : " + what);
}

double Smootherstep (double s)
{
	return s * s * s * (s * (6.0 * s - 15.0) + 10.0);
}

// Station du ruban : bord exterieur, direction vers le bord interieur, normale
// de la face vue, largeur.
struct Station
{
	Vec outer, m, n;
	double width = 0.0;
	double thickness = 1.0;   // part de la profondeur gardee, face interieure fixe
	double relief = 1.0;      // part de la hauteur du listel et du creux du canal
	double edge = 0.0;        // poids p de la bande de bord (Section)
};

// Cote z de la section a l'epaisseur `thickness` : la face interieure (-depth/2) reste en place.
double Thinned (double z, double depth, double thickness)
{
	return thickness == 1.0 ? z : -0.5 * depth + (z + 0.5 * depth) * thickness;
}

// Section en U (s, z) : face vue de s = 0 a s = 1 (listel plat, mur, canal, mur, listel plat), puis dos (1, -b/2)
// et (0, -b/2). Chaque mur est vertical : ses deux points ont le meme s. 2 rimSegments + channelSegments + 5 points.
// Listel a +b/2 + relief rimHeight w, fond du canal a +b/2 - relief channelDepth w.
// Bande de bord (stemEdgeBand > 0) : dos (1, z_e), (1 - e, -b/2), (e, -b/2), (0, z_e), z_e = -b/2 + edge (listel -
// stemEdgeThickness + b/2), e = share (part de la largeur, dans ]0, 1/2[) ; deux points de plus.
std::vector<std::array<double, 2>> Section (const VoluteSpec &spec, double width, double relief = 1.0, double edge = 0.0,
                                            double share = 0.0)
{
	const double half = 0.5 * spec.depth, rim = spec.rimWidth, top = half + relief * spec.rimHeight * width;
	const double floor = relief * spec.channelDepth * width;
	std::vector<std::array<double, 2>> out;
	for (int i = 0; i <= spec.rimSegments; ++i)
		out.push_back ({rim * i / spec.rimSegments, top});
	for (int i = 0; i <= spec.channelSegments; ++i)
	{
		const double t = static_cast<double> (i) / spec.channelSegments;
		const bool wall = i == 0 || i == spec.channelSegments;
		out.push_back ({rim + (1.0 - 2.0 * rim) * t, wall ? half : half - floor * std::sin (kPi * t)});
	}
	for (int i = 0; i <= spec.rimSegments; ++i)
		out.push_back ({i == spec.rimSegments ? 1.0 : 1.0 - rim + rim * i / spec.rimSegments, top});
	if (spec.stemEdgeBand > 0.0)
	{
		const double ze = -half + edge * (top - spec.stemEdgeThickness + half);
		out.insert (out.end (), {{1.0, ze}, {1.0 - share, -half}, {share, -half}, {0.0, ze}});
		return out;
	}
	out.push_back ({1.0, -half});
	out.push_back ({0.0, -half});
	return out;
}

// Indice, dans Section, du point au milieu du canal (s = 1/2).
unsigned ChannelMiddle (const VoluteSpec &spec)
{
	return static_cast<unsigned> (spec.rimSegments + 1 + spec.channelSegments / 2);
}

double SignedVolume (const std::vector<Vec> &p, const std::vector<std::array<unsigned, 3>> &t, std::size_t t0, std::size_t t1)
{
	double v = 0.0;
	for (std::size_t i = t0; i < t1; ++i)
		v += Dot (p[t[i][0]], Cross (p[t[i][1]], p[t[i][2]]));
	return v / 6.0;
}

void CheckSpec (const VoluteSpec &s)
{
	const auto ok = [] (bool c, const char *name) {
		if (!c)
			Fail (std::string ("forme hors domaine : ") + name);
	};
	ok (std::isfinite (s.scale) && s.scale > 0.0, "scale fini et > 0");
	ok (std::isfinite (s.eyeRadius) && s.eyeRadius > 0.0, "eyeRadius fini et > 0");
	ok (std::isfinite (s.eyeTheta) && std::isfinite (s.eyeHeight) && std::isfinite (s.planeAngle), "oeil et plan finis");
	ok (s.planeAngle > 0.0 && s.planeAngle < kPi && s.planeAngle != 0.5 * kPi, "planeAngle dans ]0, pi[, hors de pi/2");
	for (const double w : s.turnWidths)
		ok (std::isfinite (w) && w > 0.0, "turnWidths finies et > 0");
	ok (std::isfinite (s.minWidth) && s.minWidth > 0.0, "minWidth fini et > 0");
	ok (std::isfinite (s.depth) && s.depth > 0.0, "depth fini et > 0");
	ok (std::isfinite (s.clearance) && s.clearance > 0.0, "clearance fini et > 0");
	ok (std::isfinite (s.rimWidth) && s.rimWidth > 0.0 && s.rimWidth < 0.5, "rimWidth dans ]0, 1/2[");
	const double widest = *std::max_element (s.turnWidths.begin (), s.turnWidths.end ());
	ok (std::isfinite (s.rimHeight) && std::isfinite (s.channelDepth) && s.rimHeight >= 0.0 && s.channelDepth >= 0.0 &&
	        s.channelDepth * widest < 0.5 * s.depth,
	    "listel et canal finis et >= 0, canal channelDepth max (turnWidths) < depth / 2");
	ok (s.rimHeight > 0.0, "rimHeight > 0 (listel releve)");
	ok (std::isfinite (s.stemEdgeBand) && s.stemEdgeBand >= 0.0 && std::isfinite (s.stemEdgeThickness) && s.stemEdgeThickness > 0.0 &&
	        s.stemEdgeThickness < s.depth,
	    "bande de bord : stemEdgeBand fini et >= 0, stemEdgeThickness dans ]0, depth[");
	ok (std::isfinite (s.eyeExtraDepth) && s.eyeExtraDepth >= 0.0, "eyeExtraDepth fini et >= 0");
	ok (std::isfinite (s.eyeProjection) && s.eyeProjection >= 0.0, "eyeProjection fini et >= 0");
	ok (std::isfinite (s.stemTheta) && std::isfinite (s.stemFoot) && std::isfinite (s.stemBend) && s.stemBend > s.stemFoot,
	    "tige finie, stemBend > stemFoot");
	ok (std::isfinite (s.stemTangents) && s.stemTangents > 0.0, "stemTangents fini et > 0");
	ok (std::isfinite (s.stemLift) && s.stemLift >= 0.0, "stemLift fini et >= 0");
	ok (s.stemThin > 0.0 && s.stemThin <= 1.0, "stemThin dans ]0, 1]");
	ok (std::isfinite (s.stemThinLength) && s.stemThinLength > 0.0, "stemThinLength fini et > 0");
	ok (std::isfinite (s.maxTwistRate) && s.maxTwistRate > 0.0, "maxTwistRate fini et > 0");
	ok (s.samplesPerQuarter >= 1 && s.bellSegments >= 1 && s.bendSegments >= 2 && s.rimSegments >= 1 &&
	        s.channelSegments >= 2 && s.eyeSegments >= 3,
	    "echantillonnage");
	ok (s.channelSegments % 2 == 0, "channelSegments pair (point au milieu du canal)");
	ok (std::isfinite (s.faceGap) && s.faceGap >= 0.0, "faceGap fini et >= 0");
	ok (s.stemRelief > 0.0 && s.stemRelief <= 1.0, "stemRelief dans ]0, 1]");
}

// Volute de la tige 0, repere du tour en parties (x, y, h).
VolutePiece BuildStemZero (const CapitalEnvelope &env, const VoluteSpec &spec)
{
	const double k = spec.scale, c = spec.clearance, b = spec.depth;
	const double alpha = 0.5 * kPi - spec.planeAngle;
	const Vec U {std::cos (alpha), std::sin (alpha), 0.0}, Z {0.0, 0.0, 1.0}, N {std::sin (alpha), -std::cos (alpha), 0.0};
	// Face vue tournee vers le spectateur de la face de la tige 0 (axe theta = 0) : +1 si n a une composante x
	// positive, -1 sinon.
	const double face = N[0] > 0.0 ? 1.0 : -1.0;
	const Vec eye {spec.eyeRadius * std::cos (spec.eyeTheta), spec.eyeRadius * std::sin (spec.eyeTheta), spec.eyeHeight};
	const auto inPlane = [&] (double u, double v) { return Add (eye, Add (Mul (u, U), Mul (v, Z))); };

	// Spirale.
	IonicVoluteData data;
	data.eyeDiameter = 2.0 * k;
	data.centreFromTop = 9.0 * k;
	const VoluteSpiral spiral = BuildTwelveCentreVolute (data, VoluteJunction::CentreLine);
	const double eyeRadius = k;
	const auto schedule = [&] (double phi) {
		const std::array<double, 3> &w = spec.turnWidths;
		if (phi <= 2.0 * kPi)
			return w[0] + (w[1] - w[0]) * phi / (2.0 * kPi);
		if (phi <= 4.0 * kPi)
			return w[1] + (w[2] - w[1]) * (phi - 2.0 * kPi) / (2.0 * kPi);
		return w[2];
	};
	std::vector<Station> stations;
	std::vector<Station> spiralStations;
	double phi0 = 0.0, phiLast = 0.0;
	bool stop = false;
	for (std::size_t a = 0; a < spiral.outer.arcs.size () && !stop; ++a)
	{
		const VoluteArc &arc = spiral.outer.arcs[a];
		const double sweep = arc.a0 - arc.a1;
		const int n = std::max (1, static_cast<int> (std::ceil (sweep / (0.5 * kPi) * spec.samplesPerQuarter - 1e-9)));
		for (int i = a == 0 ? 0 : 1; i <= n; ++i)
		{
			const double angle = i == n ? arc.a1 : arc.a0 + (arc.a1 - arc.a0) * i / n;
			const VolutePoint o = arc.At (angle);
			const double mu = (arc.centre.u - o.u) / arc.radius, mv = (arc.centre.v - o.v) / arc.radius;
			const double phi = phi0 + (arc.a0 - angle);
			const double width = std::min (schedule (phi), std::hypot (o.u, o.v) - eyeRadius - c);
			if (width < spec.minWidth)
			{
				stop = true;
				break;
			}
			if (!(width < arc.radius - c))
				Fail ("largeur du ruban >= rayon local - c (" + std::to_string (width) + " contre " + std::to_string (arc.radius) + ")");
			spiralStations.push_back ({inPlane (o.u, o.v), Add (Mul (mu, U), Mul (mv, Z)), Mul (face, N), width});
			phiLast = phi;
		}
		phi0 += sweep;
	}
	if (phiLast < 2.0 * kPi)
		Fail ("oeil plus grand que la derniere spire (moins d'un tour de ruban)");

	// Tige.
	const Station &first = spiralStations.front ();
	const double w0 = first.width;
	// Bande de bord : part e = stemEdgeBand / w de la largeur de la tige, la meme a chaque station du ruban.
	const double share = spec.stemEdgeBand / w0;
	if (!(share < 0.5))
		Fail ("bande de bord : stemEdgeBand " + std::to_string (spec.stemEdgeBand) + " >= la demi-largeur de la tige " +
		      std::to_string (0.5 * w0));
	const Vec junction = Add (first.outer, Mul (0.5 * w0, first.m));
	const double ct = std::cos (spec.stemTheta), st = std::sin (spec.stemTheta);
	const Vec radial {ct, st, 0.0};
	const double off = c + 0.5 * b + spec.stemLift;
	const auto bellPoint = [&] (double h) { const double r = env.CoreRadius (h) + off; return Vec {r * ct, r * st, h}; };
	const auto bellTangent = [&] (double h) {
		const double slope = (env.CoreRadius (h + 1e-3) - env.CoreRadius (h - 1e-3)) / 2e-3;
		return Unit (Vec {slope * ct, slope * st, 1.0});
	};
	const auto bellFrame = [&] (double h, Vec &t, Vec &m, Vec &n) {
		t = bellTangent (h);
		n = Unit (Sub (radial, Mul (Dot (radial, t), t)));
		m = Mul (face, Cross (t, n));
	};
	const std::vector<std::array<double, 2>> section = Section (spec, w0, spec.stemRelief, 0.0, share);
	// Plus bas point de la premiere section a stemFoot.
	double hb = spec.stemFoot;
	for (int it = 0; it < 3; ++it)
	{
		Vec t, m, n;
		bellFrame (hb, t, m, n);
		const Vec centre = bellPoint (hb);
		double low = 1e300;
		for (const std::array<double, 2> &q : section)
			low = std::min (low, Add (centre, Add (Mul ((q[0] - 0.5) * w0, m), Mul (Thinned (q[1], b, spec.stemThin), n)))[2]);
		hb += spec.stemFoot - low;
	}
	if (!(hb < spec.stemBend))
		Fail ("forme hors domaine : stemBend sous la naissance de la tige");
	std::vector<Vec> centres, tangents, ms;
	for (int i = 0; i <= spec.bellSegments; ++i)
	{
		const double h = hb + (spec.stemBend - hb) * i / spec.bellSegments;
		Vec t, m, n;
		bellFrame (h, t, m, n);
		centres.push_back (bellPoint (h));
		tangents.push_back (t);
		ms.push_back (m);
	}
	const Vec p1 = centres.back (), t1 = tangents.back ();
	const double chord = Norm (Sub (junction, p1)) * spec.stemTangents;
	for (int i = 1; i <= spec.bendSegments; ++i)
	{
		const double s = static_cast<double> (i) / spec.bendSegments;
		const double h00 = 2 * s * s * s - 3 * s * s + 1, h10 = s * s * s - 2 * s * s + s, h01 = -2 * s * s * s + 3 * s * s,
		             h11 = s * s * s - s * s;
		centres.push_back (i == spec.bendSegments ? junction
		                                          : Add (Add (Mul (h00, p1), Mul (h10 * chord, t1)), Add (Mul (h01, junction), Mul (h11 * chord, U))));
	}
	const std::size_t nb = static_cast<std::size_t> (spec.bellSegments), nc = centres.size ();
	for (std::size_t i = nb + 1; i < nc; ++i)
		tangents.push_back (i + 1 == nc ? U : Unit (Sub (centres[i + 1], centres[i - 1])));
	ms.resize (nc);
	for (std::size_t i = nb; i + 1 < nc; ++i)
	{
		const Vec v1 = Sub (centres[i + 1], centres[i]);
		const double c1 = Dot (v1, v1);
		const Vec rL = Sub (ms[i], Mul (2.0 / c1 * Dot (v1, ms[i]), v1));
		const Vec tL = Sub (tangents[i], Mul (2.0 / c1 * Dot (v1, tangents[i]), v1));
		const Vec v2 = Sub (tangents[i + 1], tL);
		const double c2 = Dot (v2, v2);
		ms[i + 1] = c2 > 1e-24 ? Sub (rL, Mul (2.0 / c2 * Dot (v2, rL), v2)) : rL;
	}
	const double delta = std::atan2 (Dot (Cross (ms.back (), first.m), U), Dot (ms.back (), first.m));
	double twistRate = 0.0, previous = 0.0;
	double developed = 0.0;
	for (std::size_t i = 0; i + 1 < nc; ++i)
	{
		const double twist = i <= nb ? 0.0 : delta * Smootherstep (static_cast<double> (i - nb) / static_cast<double> (nc - 1 - nb));
		if (i > 0)
			twistRate = std::max (twistRate, std::fabs (twist - previous) / Norm (Sub (centres[i], centres[i - 1])));
		previous = twist;
		const Vec &t = tangents[i];
		const Vec m = Add (Mul (std::cos (twist), ms[i]), Mul (std::sin (twist), Cross (t, ms[i])));
		const Vec n = Mul (face, Cross (m, t));
		if (i > 0)
			developed += Norm (Sub (centres[i], centres[i - 1]));
		const double ramp = Smootherstep (std::min (1.0, developed / spec.stemThinLength));
		const double edge = i <= nb ? 1.0 : 1.0 - Smootherstep (static_cast<double> (i - nb) / static_cast<double> (nc - 1 - nb));
		stations.push_back ({Sub (centres[i], Mul (0.5 * w0, m)), m, n, w0, spec.stemThin + (1.0 - spec.stemThin) * ramp,
		                     spec.stemRelief + (1.0 - spec.stemRelief) * ramp, edge});
	}
	twistRate = std::max (twistRate, std::fabs (delta - previous) / Norm (Sub (centres[nc - 1], centres[nc - 2])));
	if ((spec.stemThin < 1.0 || spec.stemRelief < 1.0) && developed < spec.stemThinLength)
		Fail ("rampe d'epaisseur plus longue que la tige (" + std::to_string (developed) + " < " + std::to_string (spec.stemThinLength) + " p)");
	if (!(twistRate <= spec.maxTwistRate))
		Fail ("torsion de la tige trop rapide (" + std::to_string (twistRate) + " rad/p)");
	// Courbure de la ligne centrale de la tige (cercle par trois stations), contre la section a plein relief.
	double rimTop = 0.0;
	for (const std::array<double, 2> &q : Section (spec, w0, 1.0, 0.0, share))
		rimTop = std::max (rimTop, q[1]);
	const double halfDiagonal = std::hypot (0.5 * w0, std::max (rimTop, 0.5 * b));
	for (std::size_t i = 1; i + 1 < nc; ++i)
	{
		const Vec a = Sub (centres[i], centres[i - 1]), d = Sub (centres[i + 1], centres[i]), e = Sub (centres[i + 1], centres[i - 1]);
		const double area2 = Norm (Cross (a, d));
		if (area2 <= 0.0)
			continue;
		const double radius = Norm (a) * Norm (d) * Norm (e) / (2.0 * area2);
		if (!(radius >= halfDiagonal + c))
			Fail ("courbure de la tige : rayon " + std::to_string (radius) + " < demi-diagonale + c");
	}
	const unsigned stemCount = static_cast<unsigned> (stations.size ());
	stations.insert (stations.end (), spiralStations.begin (), spiralStations.end ());

	// Coque du ruban.
	VolutePiece piece;
	std::vector<Vec> pts;
	std::vector<std::array<unsigned, 3>> &tri = piece.triangles;
	unsigned nq = 0;
	for (const Station &s : stations)
	{
		const std::vector<std::array<double, 2>> ring = Section (spec, s.width, s.relief, s.edge, share);
		nq = static_cast<unsigned> (ring.size ());
		for (const std::array<double, 2> &q : ring)
			pts.push_back (Add (s.outer, Add (Mul (q[0] * s.width, s.m), Mul (Thinned (q[1], b, s.thickness), s.n))));
	}
	const unsigned ns = static_cast<unsigned> (stations.size ());
	for (unsigned j = 0; j + 1 < ns; ++j)
		for (unsigned i = 0; i < nq; ++i)
		{
			const unsigned a = j * nq + i, bq = j * nq + (i + 1) % nq, cq = (j + 1) * nq + (i + 1) % nq, d = (j + 1) * nq + i;
			tri.push_back ({a, bq, cq});
			tri.push_back ({a, cq, d});
		}
	// Bouchons : la face vue est monotone en s (non decroissante, murs compris), au-dessus du dos. Sans bande, chaque
	// moitie est vue de son coin du dos. Bande de bord : chaque listel et son mur interieur sont vus du coin (0, z_e)
	// ou (1, z_e), le canal du point du dos a s = e ou 1 - e, qui le voit tout entier quel que soit e dans ]0, 1/2[.
	const bool band = spec.stemEdgeBand > 0.0;
	const unsigned mid = ChannelMiddle (spec), front = band ? nq - 4 : nq - 2;
	const unsigned channelFirst = static_cast<unsigned> (spec.rimSegments + 1);
	const unsigned channelLast = channelFirst + static_cast<unsigned> (spec.channelSegments);
	for (const unsigned j : {0u, ns - 1})
	{
		const unsigned base = j * nq;
		if (band)
		{
			const unsigned left = base + nq - 1, back0 = base + nq - 2, back1 = base + nq - 3, right = base + front;
			for (unsigned i = 0; i < channelFirst; ++i)
				tri.push_back ({left, base + i, base + i + 1});
			tri.push_back ({left, base + channelFirst, back0});
			for (unsigned i = channelFirst; i < mid; ++i)
				tri.push_back ({back0, base + i, base + i + 1});
			tri.push_back ({back0, base + mid, back1});
			for (unsigned i = mid; i < channelLast; ++i)
				tri.push_back ({back1, base + i, base + i + 1});
			tri.push_back ({back1, base + channelLast, right});
			for (unsigned i = channelLast; i + 1 < front; ++i)
				tri.push_back ({right, base + i, base + i + 1});
			continue;
		}
		const unsigned back1 = base + nq - 2, back0 = base + nq - 1;
		for (unsigned i = 0; i < mid; ++i)
			tri.push_back ({back0, base + i, base + i + 1});
		for (unsigned i = mid; i + 1 < front; ++i)
			tri.push_back ({back1, base + i, base + i + 1});
		tri.push_back ({back0, base + mid, back1});
	}
	// Orientation : les deux bouchons doivent etre opposes ; le premier est retourne.
	const std::size_t capFirst = 2u * (ns - 1) * nq;
	for (std::size_t i = capFirst; i < capFirst + (nq - 2); ++i)
		std::swap (tri[i][1], tri[i][2]);
	if (SignedVolume (pts, tri, 0, tri.size ()) < 0.0)
		for (std::array<unsigned, 3> &t : tri)
			std::swap (t[1], t[2]);
	piece.ribbonVertices = static_cast<unsigned> (pts.size ());
	piece.ribbonTriangles = static_cast<unsigned> (tri.size ());

	// Oeil.
	const unsigned ne = static_cast<unsigned> (spec.eyeSegments), e0 = static_cast<unsigned> (pts.size ());
	// Face de l'oeil du cote de la face vue (face N), puis dos.
	const double eyeFront = 0.5 * b + spec.eyeProjection, eyeBack = -0.5 * (b + spec.eyeExtraDepth);
	for (const double z : {eyeFront, eyeBack})
		for (unsigned i = 0; i < ne; ++i)
		{
			const double a = 2.0 * kPi * i / ne;
			pts.push_back (Add (inPlane (eyeRadius * std::cos (a), eyeRadius * std::sin (a)), Mul (face * z, N)));
		}
	const std::size_t eyeFirst = tri.size ();
	for (unsigned i = 0; i < ne; ++i)
	{
		const unsigned a = e0 + i, bq = e0 + (i + 1) % ne, cq = e0 + ne + (i + 1) % ne, d = e0 + ne + i;
		tri.push_back ({a, cq, bq});
		tri.push_back ({a, d, cq});
	}
	for (unsigned i = 1; i + 1 < ne; ++i)
	{
		tri.push_back ({e0, e0 + i, e0 + i + 1});
		tri.push_back ({e0 + ne, e0 + ne + i + 1, e0 + ne + i});
	}
	if (SignedVolume (pts, tri, eyeFirst, tri.size ()) < 0.0)
		for (std::size_t i = eyeFirst; i < tri.size (); ++i)
			std::swap (tri[i][1], tri[i][2]);

	// Gardes sur tous les sommets, une categorie apres l'autre : abaque, cone, abaque en plan, corbeille.
	const double top = env.BandTop () - c;
	for (const Vec &p : pts)
		if (p[2] > top)
			Fail ("sommet au-dessus de l'abaque - c (h " + std::to_string (p[2]) + ")");
	for (const Vec &p : pts)
		if (!(std::hypot (p[0], p[1]) < env.ConeRadius (p[2])))
			Fail ("sommet hors du cone (r " + std::to_string (std::hypot (p[0], p[1])) + " a h " + std::to_string (p[2]) + ")");
	if (spec.planBound)
		for (const Vec &p : pts)
		{
			const double theta = std::atan2 (p[1], p[0]);
			if (!(std::hypot (p[0], p[1]) <= env.abacusOutline.RadiusAt (theta) - c))
				Fail ("sommet hors de l'abaque en plan (r " + std::to_string (std::hypot (p[0], p[1])) + " a theta " +
				      std::to_string (theta * 180.0 / kPi) + " degres)");
		}
	for (const Vec &p : pts)
		if (std::hypot (p[0], p[1]) < env.CoreRadius (p[2]) + c - 1e-9)
			Fail ("sommet dans la corbeille (r " + std::to_string (std::hypot (p[0], p[1])) + " a h " + std::to_string (p[2]) + ")");
	piece.positions = std::move (pts);
	piece.stemStations = stemCount;
	piece.spiralStations = ns - stemCount;
	piece.sectionPoints = nq;
	piece.turns = phiLast / (2.0 * kPi);
	piece.eye = eye;
	return piece;
}

} // namespace

VoluteSpec DefaultVoluteSpec (OrnamentDetail detail)
{
	VoluteSpec s;
	s.eyeRadius = 27.5;
	s.eyeTheta = 40.5 * kDeg;
	s.planeAngle = 22.5 * kDeg;
	s.planBound = true;
	s.stemTheta = 28.5 * kDeg;
	s.stemThin = 0.8;
	s.stemThinLength = 1.0;
	s.stemRelief = 0.1;
	s.stemEdgeBand = 0.35;
	s.stemLift = 0.03;
	if (detail == OrnamentDetail::Heavy)
	{
		s.samplesPerQuarter = 8;
		s.bellSegments = 8;
		s.bendSegments = 20;
		s.channelSegments = 8;
		s.eyeSegments = 32;
	}
	else if (detail == OrnamentDetail::Sculpted)
	{
		s.samplesPerQuarter = 12;
		s.bellSegments = 12;
		s.bendSegments = 30;
		s.channelSegments = 12;
		s.eyeSegments = 48;
	}
	return s;
}

VoluteSpec DefaultHelixSpec (OrnamentDetail detail, bool joint)
{
	VoluteSpec s = DefaultVoluteSpec (detail);
	s.eyeHeight = 30.05;
	s.planeAngle = 135.0 * kDeg;
	s.stemTheta = 12.0 * kDeg;
	s.stemFoot = 25.5;
	s.stemBend = 27.0;
	s.stemTangents = 0.8;
	s.stemLift = 0.03;
	s.planBound = false;
	if (!joint)
	{
		// Releve de la pl. XXVI (registre AC-59 a AC-63) : jour de la paire sur l'axe de face 2,2 +- 0,6 p.
		s.scale = 0.36;
		const double x = 21.5, y = 3.45;
		s.eyeRadius = std::hypot (x, y);
		s.eyeTheta = std::atan2 (y, x);
		s.turnWidths = {0.90, 0.44, 0.38};
		s.stemThin = 1.0;
		return s;
	}
	// Paire jointive (registres AC-101 et AC-111) ; y : point de depart du reglage par faceGap, pas une cote relevee ; les gardes
	// portent aussi sur l'oeil de depart.
	s.scale = 0.42;
	const double x = 23.0, y = 2.9;
	s.eyeRadius = std::hypot (x, y);
	s.eyeTheta = std::atan2 (y, x);
	s.turnWidths = {1.05, 0.5145, 0.441};
	s.depth = 1.45;
	s.stemThin = 1.0 / 1.45;
	s.stemThinLength = 2.0;
	s.faceGap = 0.5 * s.clearance;
	return s;
}

VolutePiece BuildVoluteRibbon (const CapitalEnvelope &env, const VoluteSpec &spec, int stem)
{
	if (stem != 0 && stem != 1)
		Fail ("tige " + std::to_string (stem) + " hors de {0, 1}");
	CheckSpec (spec);
	VolutePiece piece = BuildStemZero (env, spec);
	if (spec.faceGap > 0.0)
	{
		// L'oeil glisse en y : la spirale et l'oeil suivent, et le plus petit y, porte par l'enroulement exterieur,
		// glisse d'autant ; la construction est refaite a l'oeil deplace, gardes comprises.
		const auto lowestY = [] (const VolutePiece &p) {
			double y = std::numeric_limits<double>::infinity ();
			for (const Vec &q : p.positions)
				y = std::min (y, q[1]);
			return y;
		};
		const double target = 0.5 * spec.faceGap;
		VoluteSpec moved = spec;
		const double x = spec.eyeRadius * std::cos (spec.eyeTheta);
		const double y = spec.eyeRadius * std::sin (spec.eyeTheta) - (lowestY (piece) - target);
		moved.eyeRadius = std::hypot (x, y);
		moved.eyeTheta = std::atan2 (y, x);
		piece = BuildStemZero (env, moved);
		const double reached = lowestY (piece);
		if (!(std::fabs (reached - target) <= 1e-9))
		{
			char gap[32];
			std::snprintf (gap, sizeof gap, "%.3e", reached - target);
			Fail ("jour au plan de l'axe de face non atteint en deplacant l'oeil (" + std::to_string (2.0 * reached) + " p pour " +
			      std::to_string (spec.faceGap) + ", ecart " + gap + " p)");
		}
	}
	if (stem == 1)
	{
		for (Vec &p : piece.positions)
			std::swap (p[0], p[1]);
		for (std::array<unsigned, 3> &t : piece.triangles)
			std::swap (t[1], t[2]);
		std::swap (piece.eye[0], piece.eye[1]);
	}
	const double s = env.scale;
	for (Vec &p : piece.positions)
		p = {p[0] * s, p[1] * s, (env.foot + p[2]) * s};
	return piece;
}

namespace
{

// Arrondi admis sur un jour construit a clearance exactement (haut de la tige sous le soffite).
constexpr double kGapTolerance = 1e-9;

[[noreturn]] void FailTendril (const std::string &what)
{
	throw std::invalid_argument ("BuildTendril : " + what);
}

// Distance du point p au triangle (a, b, c) : point le plus proche par regions de Voronoi (Ericson, 5.1.5).
double PointTriangleDistance (const Vec &p, const Vec &a, const Vec &b, const Vec &c)
{
	const Vec ab = Sub (b, a), ac = Sub (c, a), ap = Sub (p, a);
	const double d1 = Dot (ab, ap), d2 = Dot (ac, ap);
	if (d1 <= 0.0 && d2 <= 0.0)
		return Norm (ap);
	const Vec bp = Sub (p, b);
	const double d3 = Dot (ab, bp), d4 = Dot (ac, bp);
	if (d3 >= 0.0 && d4 <= d3)
		return Norm (bp);
	const double vc = d1 * d4 - d3 * d2;
	if (vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0)
		return Norm (Sub (p, Add (a, Mul (d1 / (d1 - d3), ab))));
	const Vec cp = Sub (p, c);
	const double d5 = Dot (ab, cp), d6 = Dot (ac, cp);
	if (d6 >= 0.0 && d5 <= d6)
		return Norm (cp);
	const double vb = d5 * d2 - d1 * d6;
	if (vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0)
		return Norm (Sub (p, Add (a, Mul (d2 / (d2 - d6), ac))));
	const double va = d3 * d6 - d5 * d4;
	if (va <= 0.0 && (d4 - d3) >= 0.0 && (d5 - d6) >= 0.0)
		return Norm (Sub (p, Add (b, Mul ((d4 - d3) / ((d4 - d3) + (d5 - d6)), Sub (c, b)))));
	const double denom = 1.0 / (va + vb + vc);
	return Norm (Sub (p, Add (a, Add (Mul (vb * denom, ab), Mul (vc * denom, ac)))));
}

void CheckTendrilSpec (const TendrilSpec &s)
{
	const auto ok = [] (bool condition, const char *what) {
		if (!condition)
			FailTendril (std::string ("forme hors domaine (") + what + ")");
	};
	for (const double v : {s.scale, s.standoff, s.jointBelow, s.rootRadius, s.tipRadius, s.clearance})
		ok (std::isfinite (v), "valeurs finies");
	ok (s.scale > 0.0 && s.standoff > 0.0 && s.rootRadius > 0.0 && s.tipRadius > 0.0, "scale, standoff et rayons > 0");
	ok (s.tipRadius <= s.rootRadius, "tipRadius <= rootRadius");
	ok (s.clearance >= 0.0, "clearance >= 0");
	ok (s.arcs >= 1 && s.arcs <= 11, "arcs dans [1, 11]");
	ok (s.section >= 4 && s.section % 2 == 0, "section pair et >= 4");
	ok (s.stemStations >= 2, "stemStations >= 2");
	ok (s.arcSamples >= 1, "arcSamples >= 1");
}

// Station de la ligne centrale dans le plan de la diagonale : (rho, h), tangente unitaire (drho, dh), rayon de la
// section, longueur developpee depuis le haut.
struct TendrilStation
{
	double rho = 0.0, h = 0.0, trho = 0.0, th = 0.0, radius = 0.0, length = 0.0;
};

} // namespace

TendrilSpec DefaultTendrilSpec (OrnamentDetail detail)
{
	TendrilSpec s;
	if (detail == OrnamentDetail::Heavy || detail == OrnamentDetail::Sculpted)
	{
		s.section = 16;
		s.stemStations = 12;
		s.arcSamples = 8;
	}
	return s;
}

TendrilPiece BuildTendril (const CapitalEnvelope &env, const CapitalTour &tour, const TendrilSpec &spec)
{
	CheckTendrilSpec (spec);
	const double c = spec.clearance;
	const double rhoStem = env.abacus.radius + spec.standoff;

	// Tour vu dans le repere de la diagonale : x le long de theta = pi/4.
	// cos et sin de pi/4 pris egaux : la vrille est exactement symetrique par le plan theta = pi/4 (x <-> y).
	const double cq = std::sqrt (0.5), sq = cq;
	CapitalTour diagonal = tour;
	for (auto &ring : diagonal.points)
		for (auto &p : ring)
			p = {p[0] * cq + p[1] * sq, p[1] * cq - p[0] * sq};
	const double half = spec.rootRadius + c;
	double soffit = std::numeric_limits<double>::quiet_NaN ();
	for (std::size_t i = 0; i < diagonal.h.size (); ++i)
		if (diagonal.h[i] >= env.BandTop () &&
		    TourDepthMax (diagonal, diagonal.h[i], diagonal.h[i], -half, half) > rhoStem - spec.rootRadius - c)
		{
			soffit = diagonal.h[i];
			break;
		}
	if (!std::isfinite (soffit))
		FailTendril ("aucune rangee du tour au-dessus de la tige (soffite absent)");
	const double hTop = soffit - c, hJoint = env.BandTop () - spec.jointBelow;
	if (!(hTop - hJoint >= 2.0 * c))
		FailTendril ("tige plus courte que 2 clearance");

	IonicVoluteData data;
	data.eyeDiameter = 2.0 * spec.scale;
	data.centreFromTop = 9.0 * spec.scale;
	const VoluteSpiral spiral = BuildTwelveCentreVolute (data, VoluteJunction::CentreLine);
	if (spiral.outer.arcs.size () < static_cast<std::size_t> (spec.arcs) + 1)
		FailTendril ("spirale trop courte pour arcs");
	const VolutePoint joint = spiral.outer.arcs[0].End ();
	const double side = spec.inward ? 1.0 : -1.0;

	std::vector<TendrilStation> st;
	for (int i = 0; i < spec.stemStations; ++i)
	{
		TendrilStation s;
		s.rho = rhoStem;
		s.h = hTop + (hJoint - hTop) * i / (spec.stemStations - 1);
		s.trho = 0.0;
		s.th = -1.0;
		s.length = hTop - s.h;
		st.push_back (s);
	}
	for (int a = 1; a <= spec.arcs; ++a)
	{
		const VoluteArc &arc = spiral.outer.arcs[static_cast<std::size_t> (a)];
		if (!(spec.rootRadius + c < arc.radius))
			FailTendril ("rayon de la section au rayon de l'arc " + std::to_string (a) + " - clearance");
		for (int j = 1; j <= spec.arcSamples; ++j)
		{
			const double angle = arc.a0 + (arc.a1 - arc.a0) * j / spec.arcSamples;
			const VolutePoint q = arc.At (angle);
			TendrilStation s;
			s.rho = rhoStem - side * (joint.u - q.u);
			s.h = hJoint + (q.v - joint.v);
			// arc horaire, angle decroissant : tangente (sin a, -cos a) dans (u, v) ; u vers l'axe si inward
			s.trho = side * std::sin (angle);
			s.th = -std::cos (angle);
			s.length = st.back ().length + std::hypot (s.rho - st.back ().rho, s.h - st.back ().h);
			st.push_back (s);
		}
	}
	const double stemLength = hTop - hJoint, total = st.back ().length;
	for (TendrilStation &s : st)
		s.radius = s.length <= stemLength ? spec.rootRadius
		                                   : spec.rootRadius + (spec.tipRadius - spec.rootRadius) * (s.length - stemLength) / (total - stemLength);

	// Auto-contact : deux stations eloignees le long de la ligne ne se rapprochent pas a moins de r_i + r_j + c.
	for (std::size_t i = 0; i < st.size (); ++i)
		for (std::size_t j = i + 1; j < st.size (); ++j)
		{
			const double reach = st[i].radius + st[j].radius + c;
			if (st[j].length - st[i].length >= 0.5 * kPi * reach && std::hypot (st[i].rho - st[j].rho, st[i].h - st[j].h) < reach)
				FailTendril ("la vrille se touche (stations " + std::to_string (i) + " et " + std::to_string (j) + ")");
		}

	// Anneaux de section ; cos et sin de phi_k et phi_{n-k} images exactes l'un de l'autre.
	const int n = spec.section;
	std::vector<double> cosPhi (static_cast<std::size_t> (n)), sinPhi (static_cast<std::size_t> (n));
	for (int k = 0; k <= n / 2; ++k)
	{
		const double phi = 2.0 * kPi * k / n;
		cosPhi[static_cast<std::size_t> (k)] = (2 * k == n) ? -1.0 : std::cos (phi);
		sinPhi[static_cast<std::size_t> (k)] = (k == 0 || 2 * k == n) ? 0.0 : std::sin (phi);
		if (k > 0 && 2 * k < n)
		{
			cosPhi[static_cast<std::size_t> (n - k)] = cosPhi[static_cast<std::size_t> (k)];
			sinPhi[static_cast<std::size_t> (n - k)] = -sinPhi[static_cast<std::size_t> (k)];
		}
	}
	const Vec er {cq, sq, 0.0}, ez {0.0, 0.0, 1.0}, b {-sq, cq, 0.0};
	TendrilPiece piece;
	piece.soffit = soffit;
	std::vector<Vec> parts;
	parts.reserve (st.size () * static_cast<std::size_t> (n) + 2);
	for (const TendrilStation &s : st)
	{
		const Vec centre = Add (Mul (s.rho, er), Mul (s.h, ez));
		const Vec t = Add (Mul (s.trho, er), Mul (s.th, ez));
		const Vec normal = Cross (b, t);
		for (int k = 0; k < n; ++k)
			parts.push_back (Add (Add (centre, Mul (s.radius * cosPhi[static_cast<std::size_t> (k)], normal)),
			                      Mul (s.radius * sinPhi[static_cast<std::size_t> (k)], b)));
		piece.centreline.push_back ({s.rho, s.h});
		piece.radii.push_back (s.radius);
	}
	const unsigned top = static_cast<unsigned> (parts.size ());
	parts.push_back (Add (Mul (st.front ().rho, er), Mul (st.front ().h, ez)));
	parts.push_back (Add (Mul (st.back ().rho, er), Mul (st.back ().h, ez)));
	const unsigned un = static_cast<unsigned> (n);
	for (unsigned i = 0; i + 1 < st.size (); ++i)
		for (unsigned k = 0; k < un; ++k)
		{
			const unsigned k1 = (k + 1) % un;
			piece.triangles.push_back ({i * un + k, (i + 1) * un + k1, (i + 1) * un + k});
			piece.triangles.push_back ({i * un + k, i * un + k1, (i + 1) * un + k1});
		}
	const unsigned last = static_cast<unsigned> (st.size () - 1) * un;
	for (unsigned k = 0; k < un; ++k)
	{
		const unsigned k1 = (k + 1) % un;
		piece.triangles.push_back ({top, k1, k});
		piece.triangles.push_back ({top + 1, last + k, last + k1});
	}

	// Gardes : en plan sous l'arete superieure de l'abaque ; jour au maillage du tour, dans les deux sens, sur les
	// triangles et sommets du tour proches de la vrille.
	Vec lo {std::numeric_limits<double>::infinity (), std::numeric_limits<double>::infinity (), std::numeric_limits<double>::infinity ()};
	Vec hi = Mul (-1.0, lo);
	for (const Vec &p : parts)
	{
		const double theta = std::atan2 (p[1], p[0]);
		if (std::hypot (p[0], p[1]) > env.abacusOutline.RadiusAt (theta) - c)
			FailTendril ("sommet hors de l'abaque en plan");
		for (int a = 0; a < 3; ++a)
		{
			lo[static_cast<std::size_t> (a)] = std::min (lo[static_cast<std::size_t> (a)], p[static_cast<std::size_t> (a)] - 2.0 * c);
			hi[static_cast<std::size_t> (a)] = std::max (hi[static_cast<std::size_t> (a)], p[static_cast<std::size_t> (a)] + 2.0 * c);
		}
	}
	const auto inside = [&] (const Vec &p) {
		return p[0] >= lo[0] && p[0] <= hi[0] && p[1] >= lo[1] && p[1] <= hi[1] && p[2] >= lo[2] && p[2] <= hi[2];
	};
	const std::size_t na = tour.angles.size ();
	for (std::size_t i = 0; i + 1 < tour.h.size (); ++i)
	{
		if (std::max (tour.h[i], tour.h[i + 1]) < lo[2] || std::min (tour.h[i], tour.h[i + 1]) > hi[2])
			continue;
		for (std::size_t k = 0; k < na; ++k)
		{
			const std::size_t k1 = (k + 1) % na;
			const Vec qa {tour.points[i][k][0], tour.points[i][k][1], tour.h[i]};
			const Vec qb {tour.points[i][k1][0], tour.points[i][k1][1], tour.h[i]};
			const Vec qc {tour.points[i + 1][k1][0], tour.points[i + 1][k1][1], tour.h[i + 1]};
			const Vec qd {tour.points[i + 1][k][0], tour.points[i + 1][k][1], tour.h[i + 1]};
			bool near = true;
			for (std::size_t a = 0; a < 2 && near; ++a)
				near = std::max ({qa[a], qb[a], qc[a], qd[a]}) >= lo[a] && std::min ({qa[a], qb[a], qc[a], qd[a]}) <= hi[a];
			if (!near)
				continue;
			for (const Vec &p : parts)
				if (std::min (PointTriangleDistance (p, qa, qb, qc), PointTriangleDistance (p, qa, qc, qd)) < c - kGapTolerance)
					FailTendril ("sommet a moins de clearance du tour (h " + std::to_string (p[2]) + ")");
			for (const Vec &q : {qa, qb, qc, qd})
				if (inside (q))
					for (const auto &t : piece.triangles)
						if (PointTriangleDistance (q, parts[t[0]], parts[t[1]], parts[t[2]]) < c - kGapTolerance)
							FailTendril ("sommet du tour a moins de clearance de la vrille (h " + std::to_string (q[2]) + ")");
		}
	}

	const double sc = env.scale;
	piece.positions.reserve (parts.size ());
	for (const Vec &p : parts)
		piece.positions.push_back ({p[0] * sc, p[1] * sc, (p[2] + env.foot) * sc});
	return piece;
}

} // namespace cgarchi::classical::detail
