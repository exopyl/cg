#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_acanthus.h>
#include <cgarchi/classical_acanthus_detail.h>
#include <cgarchi/classical_lathe.h>
#include <cgarchi/classical_mesh.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_profile.h>
#include <cgarchi/parameterized_classical.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"
#include "acanthus_test_support.h"

using namespace cgarchi::classical;

// Vrille sous la corne (lot 7, AcanthusOptions::cornerTendrils) : piece de la corne pi/4, dans le plan de la
// diagonale ; cotes en parties, h depuis le pied du chapiteau.

namespace
{

constexpr double kPi = 3.14159265358979323846;
constexpr double kC = 0.05;
// Sommets de l'ornement et du tour stockes en float, z = h + foot (foot 318 p) : ulp 3,05e-5 p a z 360, un demi-ulp
// d'arrondi par maillage.
constexpr double kFloat = 3.1e-5;

using Point = std::array<double, 3>;

const char *LevelName (OrnamentDetail d)
{
	return d == OrnamentDetail::Light ? "Light" : d == OrnamentDetail::Heavy ? "Heavy" : "Sculpted";
}

struct Setting
{
	int radialSegments;
	bool flutes;
	const char *name;
};

const std::vector<Setting> &Settings ()
{
	static const std::vector<Setting> s {{8, false, "8 secteurs"}, {48, false, "48 secteurs"}, {256, false, "256 secteurs"},
	                                     {48, true, "48 secteurs, cannelures"}};
	return s;
}

struct Column
{
	ColumnProfile profile;
	detail::CapitalEnvelope env;
	detail::CapitalTour tour;
	std::unique_ptr<Mesh> lathe;
	int radialSegments = 48;
};

Column MakeColumn (const Setting &setting)
{
	const OrderData &order = ClassicalOrders ().Get (Order::Corinthian);
	ColumnOptions options;
	options.order = Order::Corinthian;
	options.flutes = setting.flutes;
	Column c;
	c.profile = BuildColumnProfile (order, options);
	c.env = detail::ReadCapitalEnvelope (order, c.profile, 1.0);
	LatheOptions lathe;
	lathe.radialSegments = setting.radialSegments;
	c.tour = detail::ReadCapitalTour (c.profile, LatheAngles (c.profile, lathe), c.env);
	c.lathe = LatheColumnProfile (c.profile, lathe);
	c.radialSegments = setting.radialSegments;
	return c;
}

const Column &DefaultColumn ()
{
	static const Column c = MakeColumn (Settings ()[1]);
	return c;
}

Point Parts (const Point &p, const detail::CapitalEnvelope &env)
{
	return {p[0] / env.scale, p[1] / env.scale, p[2] / env.scale - env.foot};
}

Point MeshParts (const Mesh &m, const detail::CapitalEnvelope &env, unsigned v)
{
	float q[3] {};
	m.GetVertex (v, q);
	return Parts ({q[0], q[1], q[2]}, env);
}

CapitalOrnament Ornament (const Column &c, OrnamentDetail level, bool tendrils)
{
	AcanthusOptions o;
	o.detail = level;
	o.radialSegments = c.radialSegments;
	o.cornerTendrils = tendrils;
	return BuildCorinthianOrnament (ClassicalOrders ().Get (Order::Corinthian), c.profile, o);
}

struct Tendril
{
	detail::TendrilSpec spec;
	detail::TendrilPiece piece;
	std::vector<Point> parts;
};

Tendril MakeTendril (OrnamentDetail level, const Column &c = DefaultColumn ())
{
	Tendril t;
	t.spec = detail::DefaultTendrilSpec (level);
	t.piece = detail::BuildTendril (c.env, c.tour, t.spec);
	for (const Point &p : t.piece.positions)
		t.parts.push_back (Parts (p, c.env));
	return t;
}

// Triangles du maillage du tour de `c`, en parties, qui coupent la boite [lo - margin, hi + margin].
std::vector<std::array<Point, 3>> LatheTrianglesNear (const Column &c, const Point &lo, const Point &hi, double margin)
{
	std::vector<std::array<Point, 3>> tris;
	for (unsigned f = 0; f < static_cast<unsigned> (c.lathe->GetNFaces ()); ++f)
	{
		std::array<Point, 3> t;
		for (unsigned e = 0; e < 3; ++e)
			t[e] = MeshParts (*c.lathe, c.env, static_cast<unsigned> (c.lathe->GetFaceVertex (f, e)));
		bool near = true;
		for (int a = 0; a < 3 && near; ++a)
			near = std::max ({t[0][a], t[1][a], t[2][a]}) >= lo[a] - margin && std::min ({t[0][a], t[1][a], t[2][a]}) <= hi[a] + margin;
		if (near)
			tris.push_back (t);
	}
	return tris;
}

void Box (const std::vector<Point> &points, Point &lo, Point &hi)
{
	lo = {1e300, 1e300, 1e300};
	hi = {-1e300, -1e300, -1e300};
	for (const Point &p : points)
		for (int a = 0; a < 3; ++a)
		{
			lo[a] = std::min (lo[a], p[a]);
			hi[a] = std::max (hi[a], p[a]);
		}
}

std::string MessageOf (const Column &c, const detail::CapitalTour &tour, const detail::TendrilSpec &s)
{
	try
	{
		detail::BuildTendril (c.env, tour, s);
	}
	catch (const std::invalid_argument &e)
	{
		return e.what ();
	}
	return {};
}

} // namespace

// Sans cornerTendrils, aucune vrille : 60 pieces. Avec : les 60 memes pieces, au bit pres (sommets float et faces),
// puis 4 vrilles contigues, theta = pi/4 + k pi/2 croissant, aux comptes de la representante ; None n'en construit pas.
TEST (TEST_cgarchi_classical_acanthus_tendril, the_tendrils_are_appended_only_on_request)
{
	const Column &col = DefaultColumn ();
	for (const OrnamentDetail level : {OrnamentDetail::Light, OrnamentDetail::Heavy, OrnamentDetail::Sculpted})
	{
		SCOPED_TRACE (LevelName (level));
		const CapitalOrnament without = Ornament (col, level, false), with = Ornament (col, level, true);
		ASSERT_EQ (without.pieces.size (), 60u);
		ASSERT_EQ (with.pieces.size (), 60u + detail::kTendrils);
		for (const CapitalPiece &p : without.pieces)
			EXPECT_NE (p.kind, CapitalPieceKind::Tendril);
		const CapitalPiece &last = without.pieces.back ();
		ASSERT_GE (with.mesh->GetNVertices (), static_cast<int> (last.vertexEnd));
		bool same = true;
		for (std::size_t i = 0; i < without.pieces.size (); ++i)
			same = same && std::memcmp (&without.pieces[i], &with.pieces[i], sizeof (CapitalPiece)) == 0;
		for (unsigned v = 0; v < last.vertexEnd && same; ++v)
		{
			float a[3] {}, b[3] {};
			without.mesh->GetVertex (v, a);
			with.mesh->GetVertex (v, b);
			same = std::memcmp (a, b, sizeof a) == 0;
		}
		for (unsigned f = 0; f < last.faceEnd && same; ++f)
			for (unsigned e = 0; e < 3; ++e)
				same = same && without.mesh->GetFaceVertex (f, e) == with.mesh->GetFaceVertex (f, e);
		EXPECT_TRUE (same);
		EXPECT_EQ (without.mesh->GetNVertices (), static_cast<int> (last.vertexEnd));
		const Tendril t = MakeTendril (level, col);
		for (std::size_t k = 0; k < static_cast<std::size_t> (detail::kTendrils); ++k)
		{
			const CapitalPiece &p = with.pieces[60 + k];
			const CapitalPiece &before = with.pieces[59 + k];
			EXPECT_EQ (p.kind, CapitalPieceKind::Tendril) << k;
			EXPECT_EQ (p.vertexBegin, before.vertexEnd) << k;
			EXPECT_EQ (p.faceBegin, before.faceEnd) << k;
			EXPECT_EQ (p.vertexEnd - p.vertexBegin, t.piece.positions.size ()) << k;
			EXPECT_EQ (p.faceEnd - p.faceBegin, t.piece.triangles.size ()) << k;
			// centre du haut de la tige : sommet section * stations
			const Point top = MeshParts (*with.mesh, col.env, p.vertexBegin + static_cast<unsigned> (t.piece.centreline.size ()) * static_cast<unsigned> (t.spec.section));
			EXPECT_NEAR (std::remainder (std::atan2 (top[1], top[0]) - (0.25 + 0.5 * static_cast<double> (k)) * kPi, 2.0 * kPi), 0.0, 1e-6) << k;
		}
		EXPECT_EQ (with.pieces.back ().vertexEnd, static_cast<unsigned> (with.mesh->GetNVertices ()));
		EXPECT_EQ (with.pieces.back ().faceEnd, static_cast<unsigned> (with.mesh->GetNFaces ()));
	}
	AcanthusOptions none;
	none.detail = OrnamentDetail::None;
	none.cornerTendrils = true;
	const CapitalOrnament empty = BuildCorinthianOrnament (ClassicalOrders ().Get (Order::Corinthian), col.profile, none);
	EXPECT_EQ (empty.mesh->GetNVertices (), 0);
	EXPECT_TRUE (empty.pieces.empty ());
}

// Comptes : stations = stemStations + arcs arcSamples ; sommets = stations section + 2 ; triangles = 2 section
// (stations - 1) + 2 section. Light 6 + 7 x 4, section 8 ; Heavy 12 + 7 x 8, section 16.
TEST (TEST_cgarchi_classical_acanthus_tendril, the_tendril_counts_follow_the_formula)
{
	for (const auto &[level, vertices, triangles] : {std::make_tuple (OrnamentDetail::Light, 274u, 544u),
	                                                 std::make_tuple (OrnamentDetail::Heavy, 1090u, 2176u),
	                                                 std::make_tuple (OrnamentDetail::Sculpted, 1090u, 2176u)})
	{
		const Tendril t = MakeTendril (level);
		const unsigned stations = static_cast<unsigned> (t.spec.stemStations + t.spec.arcs * t.spec.arcSamples);
		const unsigned n = static_cast<unsigned> (t.spec.section);
		EXPECT_EQ (t.piece.centreline.size (), stations) << LevelName (level);
		EXPECT_EQ (t.piece.positions.size (), stations * n + 2u) << LevelName (level);
		EXPECT_EQ (t.piece.triangles.size (), 2u * n * (stations - 1u) + 2u * n) << LevelName (level);
		EXPECT_EQ (t.piece.positions.size (), vertices) << LevelName (level);
		EXPECT_EQ (t.piece.triangles.size (), triangles) << LevelName (level);
	}
}

// Une coque fermee, orientee vers l'exterieur, sans auto-intersection.
TEST (TEST_cgarchi_classical_acanthus_tendril, the_tendril_is_a_closed_outward_shell)
{
	for (const OrnamentDetail level : {OrnamentDetail::Light, OrnamentDetail::Heavy})
	{
		const Tendril t = MakeTendril (level);
		MeshValidationOptions o;
		o.expectedComponents = 1u;
		const MeshValidationReport v = ValidateMesh (*MakeTriangleMesh (t.piece.positions, t.piece.triangles), o);
		EXPECT_TRUE (v.IsValid ()) << LevelName (level);
		EXPECT_GT (v.signedVolume, 0.0) << LevelName (level);
		EXPECT_FALSE (v.selfIntersectionTruncated) << LevelName (level);
	}
}

// Pendue sous la corne : le rayon vertical issu du centre du haut de la tige rencontre le maillage du tour a c (+-
// kFloat) au-dessus, sur l'abaque (h dans [bas de B + 1, haut]) ; tige au-dela de la corne de B de plus que son rayon
// + c, sous l'arete de l'abaque en plan - c ; raccord et bout sous le bas de l'abaque ; spirale vers l'axe (plus
// petit rho de la ligne centrale a plus de 1 p de la tige) ; section qui ne grossit pas vers le bout.
TEST (TEST_cgarchi_classical_acanthus_tendril, the_tendril_hangs_under_the_horn)
{
	const Column &c = DefaultColumn ();
	for (const OrnamentDetail level : {OrnamentDetail::Light, OrnamentDetail::Heavy})
	{
		SCOPED_TRACE (LevelName (level));
		const Tendril t = MakeTendril (level);
		const auto &line = t.piece.centreline;
		ASSERT_GE (line.size (), 2u);
		const double rho = line.front ()[0], hTop = line.front ()[1];
		const double s = std::sqrt (0.5);
		// rayon vertical depuis (rho cos pi/4, rho sin pi/4, hTop) : premier triangle du tour au-dessus
		double hit = std::numeric_limits<double>::infinity ();
		const Point o {rho * s, rho * s, hTop};
		for (const auto &tri : LatheTrianglesNear (c, o, {o[0], o[1], c.tour.top}, 0.01))
		{
			const double d = (tri[1][0] - tri[0][0]) * (tri[2][1] - tri[0][1]) - (tri[2][0] - tri[0][0]) * (tri[1][1] - tri[0][1]);
			if (std::fabs (d) < 1e-12)
				continue;
			const double u = ((o[0] - tri[0][0]) * (tri[2][1] - tri[0][1]) - (tri[2][0] - tri[0][0]) * (o[1] - tri[0][1])) / d;
			const double v = ((tri[1][0] - tri[0][0]) * (o[1] - tri[0][1]) - (o[0] - tri[0][0]) * (tri[1][1] - tri[0][1])) / d;
			if (u < -1e-9 || v < -1e-9 || u + v > 1.0 + 1e-9)
				continue;
			const double z = tri[0][2] + u * (tri[1][2] - tri[0][2]) + v * (tri[2][2] - tri[0][2]);
			if (z >= hTop - 1e-9)
				hit = std::min (hit, z);
		}
		ASSERT_TRUE (std::isfinite (hit));
		EXPECT_NEAR (hit - hTop, kC, kFloat);
		EXPECT_GE (hit, c.env.BandTop () + 1.0);
		EXPECT_LE (hit, c.tour.top);
		EXPECT_NEAR (t.piece.soffit, hit, kFloat);
		EXPECT_GT (rho - t.spec.rootRadius - kC, c.env.abacus.radius);
		EXPECT_LT (rho + t.spec.rootRadius, c.env.abacusOutline.RadiusAt (0.25 * kPi) - kC);
		double hLow = 1e9, rhoLow = 1e9, hJoint = 0.0;
		for (std::size_t i = 0; i < line.size (); ++i)
		{
			hLow = std::min (hLow, line[i][1]);
			rhoLow = std::min (rhoLow, line[i][0]);
			if (i < static_cast<std::size_t> (t.spec.stemStations))
			{
				EXPECT_DOUBLE_EQ (line[i][0], rho) << i;
				hJoint = line[i][1];
			}
			if (i > 0)
				EXPECT_LE (t.piece.radii[i], t.piece.radii[i - 1]) << i;
		}
		EXPECT_LT (hJoint, c.env.BandTop ());
		EXPECT_LT (hLow, c.env.BandTop () - 1.0);
		EXPECT_LT (rhoLow, rho - 1.0);
		EXPECT_LT (t.piece.radii.back (), t.piece.radii.front ());
		std::printf ("%s : vrille, tige rho %.3f (corne de B %.3f, arete de A %.3f) de h %.3f (dessous de l'abaque %.4f) a %.3f ; bas %.3f, "
		             "rho min %.3f ; section %.3f a %.3f ; pied du chapiteau a z %.3f\n",
		             LevelName (level), rho, c.env.abacus.radius, c.env.abacusOutline.RadiusAt (0.25 * kPi), hTop, hit, hJoint, hLow, rhoLow,
		             t.piece.radii.front (), t.piece.radii.back (), c.env.foot);
	}
}

// Symetrique par le plan theta = pi/4 : l'image (y, x, h) de chaque sommet est un sommet, a l'egalite exacte ; les
// quatre vrilles de l'ornement sont la representante tournee de k pi/2 (sommets a kFloat pres).
TEST (TEST_cgarchi_classical_acanthus_tendril, the_tendril_is_its_own_mirror_and_turns_with_the_square)
{
	const Column &col = DefaultColumn ();
	for (const OrnamentDetail level : {OrnamentDetail::Light, OrnamentDetail::Heavy})
	{
		SCOPED_TRACE (LevelName (level));
		const Tendril t = MakeTendril (level, col);
		std::vector<Point> sorted = t.piece.positions;
		std::sort (sorted.begin (), sorted.end ());
		int orphans = 0;
		for (const Point &p : t.piece.positions)
			orphans += std::binary_search (sorted.begin (), sorted.end (), Point {p[1], p[0], p[2]}) ? 0 : 1;
		EXPECT_EQ (orphans, 0);
		// controle negatif : un decalage de 1e-9 en y casse la symetrie exacte
		int shifted = 0;
		for (const Point &p : t.piece.positions)
			shifted += std::binary_search (sorted.begin (), sorted.end (), Point {p[1] + 1e-9, p[0], p[2]}) ? 0 : 1;
		EXPECT_EQ (shifted, static_cast<int> (t.piece.positions.size ()));
		const CapitalOrnament with = Ornament (col, level, true);
		double worst = 0.0;
		for (std::size_t k = 0; k < static_cast<std::size_t> (detail::kTendrils); ++k)
		{
			const CapitalPiece &p = with.pieces[60 + k];
			const double a = 0.5 * kPi * static_cast<double> (k), ca = std::cos (a), sa = std::sin (a);
			for (unsigned v = 0; v < p.vertexEnd - p.vertexBegin; ++v)
			{
				const Point q = MeshParts (*with.mesh, col.env, p.vertexBegin + v), r = t.parts[v];
				worst = std::max (worst, std::hypot (q[0] - (ca * r[0] - sa * r[1]), q[1] - (sa * r[0] + ca * r[1]), q[2] - r[2]));
			}
		}
		EXPECT_LE (worst, kFloat);
	}
}

// Jour >= c entre la vrille et le maillage du tour, sommets contre triangles dans les deux sens, a chaque reglage
// (8, 48, 256 secteurs ; cannelures), la vrille construite sur le tour du meme reglage ; une partie du tour est vue
// a moins de 1 p (l'instrument mesure).
TEST (TEST_cgarchi_classical_acanthus_tendril, the_tendril_keeps_c_from_the_tour_mesh)
{
	for (const Setting &setting : Settings ())
		for (const OrnamentDetail level : {OrnamentDetail::Light, OrnamentDetail::Heavy})
		{
			SCOPED_TRACE (std::string (setting.name) + ", " + LevelName (level));
			const Column col = MakeColumn (setting);
			const Tendril t = MakeTendril (level, col);
			Point lo, hi;
			Box (t.parts, lo, hi);
			const std::vector<std::array<Point, 3>> tris = LatheTrianglesNear (col, lo, hi, 1.0);
			ASSERT_FALSE (tris.empty ());
			double least = 1.0;
			for (const Point &p : t.parts)
				for (const auto &tri : tris)
					least = std::min (least, acanthus_test::PointTriangleDistance (p, tri[0], tri[1], tri[2]));
			for (const auto &tri : tris)
				for (const Point &q : tri)
					for (const auto &f : t.piece.triangles)
						least = std::min (least, acanthus_test::PointTriangleDistance (q, t.parts[f[0]], t.parts[f[1]], t.parts[f[2]]));
			EXPECT_GE (least, kC - kFloat);
			EXPECT_LT (least, 1.0);
			std::printf ("%s, %s : jour vrille / tour %.5f p\n", setting.name, LevelName (level), least);
		}
}

// PieceGap : jour >= c de chaque vrille aux 60 autres pieces et aux autres vrilles ; une piece au moins est vue a
// moins de 3 p (l'instrument mesure). Volutes, helices et le reste de l'ornement au reglage par defaut.
TEST (TEST_cgarchi_classical_acanthus_tendril, each_tendril_keeps_c_from_the_other_pieces)
{
	const Column &col = DefaultColumn ();
	for (const OrnamentDetail level : {OrnamentDetail::Light, OrnamentDetail::Heavy, OrnamentDetail::Sculpted})
	{
		const CapitalOrnament with = Ornament (col, level, true);
		const std::vector<CapitalPiece> &P = with.pieces;
		ASSERT_EQ (P.size (), 64u);
		double least = 3.0;
		std::size_t which = 0;
		std::array<double, 3> at {};
		for (std::size_t g = 60; g < P.size (); ++g)
			for (std::size_t i = 0; i < P.size (); ++i)
			{
				if (i == g)
					continue;
				std::array<double, 3> w {};
				const double d = acanthus_test::PieceGap (*with.mesh, col.env, P[g], P[i], 3.0, &w);
				if (d < least)
				{
					least = d;
					which = i;
					at = w;
				}
			}
		EXPECT_GE (least, kC - kFloat) << LevelName (level);
		EXPECT_LT (least, 3.0) << LevelName (level);
		std::printf ("%s : jour des vrilles aux autres pieces %.4f p (piece %zu, %s, sommet %.3f, %.3f, h %.3f)\n", LevelName (level), least,
		             which, P[which].kind == CapitalPieceKind::Volute ? "volute" : "autre", at[0], at[1], at[2]);
	}
}

// Mesures de l'ornement : la vrille est hors de la borne des feuilles (EnvelopeExcess -infini, comme un fleuron) et
// hors de la corbeille (CoreClearance > c).
TEST (TEST_cgarchi_classical_acanthus_tendril, the_tendril_measures_like_a_fleuron)
{
	const Column &col = DefaultColumn ();
	const CapitalOrnament with = Ornament (col, OrnamentDetail::Light, true);
	for (std::size_t k = 60; k < with.pieces.size (); ++k)
	{
		EXPECT_EQ (detail::EnvelopeExcess (*with.mesh, col.env, with.pieces[k]), -std::numeric_limits<double>::infinity ()) << k;
		EXPECT_GT (detail::CoreClearance (*with.mesh, col.env, with.pieces[k]), kC) << k;
	}
}

// Gardes : chaque refus nomme sa cause.
TEST (TEST_cgarchi_classical_acanthus_tendril, the_guards_name_their_cause)
{
	const Column &c = DefaultColumn ();
	const detail::TendrilSpec base = detail::DefaultTendrilSpec (OrnamentDetail::Light);
	EXPECT_EQ (MessageOf (c, c.tour, base), "");
	const auto expect = [&] (const detail::TendrilSpec &s, const char *fragment, const detail::CapitalTour *tour = nullptr) {
		const std::string m = MessageOf (c, tour ? *tour : c.tour, s);
		EXPECT_NE (m.find ("BuildTendril : "), std::string::npos) << m;
		EXPECT_NE (m.find (fragment), std::string::npos) << "attendu « " << fragment << " », recu « " << m << " »";
	};
	detail::TendrilSpec s = base;
	s.scale = 0.0;
	expect (s, "scale, standoff et rayons > 0");
	s = base;
	s.tipRadius = 0.3;
	expect (s, "tipRadius <= rootRadius");
	s = base;
	s.clearance = -0.01;
	expect (s, "clearance >= 0");
	s = base;
	s.arcs = 12;
	expect (s, "arcs dans [1, 11]");
	s = base;
	s.section = 7;
	expect (s, "section pair et >= 4");
	s = base;
	s.stemStations = 1;
	expect (s, "stemStations >= 2");
	s = base;
	s.arcSamples = 0;
	expect (s, "arcSamples >= 1");
	s = base;
	s.standoff = std::nan ("");
	expect (s, "valeurs finies");
	s = base;
	s.jointBelow = -3.5;
	expect (s, "tige plus courte que 2 clearance");
	s = base;
	s.rootRadius = 0.5;
	s.tipRadius = 0.5;
	expect (s, "rayon de la section au rayon de l'arc");
	s = base;
	s.rootRadius = 0.25;
	s.tipRadius = 0.25;
	expect (s, "la vrille se touche");
	s = base;
	s.standoff = 3.0;
	s.inward = false;
	expect (s, "hors de l'abaque en plan");
	detail::CapitalTour low = c.tour;
	const std::size_t keep = static_cast<std::size_t> (std::find_if (low.h.begin (), low.h.end (), [] (double h) { return h > 35.5; }) - low.h.begin ());
	low.h.resize (keep);
	low.points.resize (keep);
	expect (base, "soffite absent", &low);
	// anneau de rayon 31,5 insere a h 34,5, dans la spirale de la vrille : contact avec le tour
	detail::CapitalTour bulged = c.tour;
	const std::size_t at = static_cast<std::size_t> (std::upper_bound (bulged.h.begin (), bulged.h.end (), 34.5) - bulged.h.begin ());
	std::vector<std::array<double, 2>> ring;
	for (const double a : bulged.angles)
		ring.push_back ({31.5 * std::cos (a), 31.5 * std::sin (a)});
	bulged.h.insert (bulged.h.begin () + static_cast<std::ptrdiff_t> (at), 34.5);
	bulged.points.insert (bulged.points.begin () + static_cast<std::ptrdiff_t> (at), ring);
	expect (base, "a moins de clearance du tour", &bulged);

	// pointe du tour sur la diagonale, au milieu de la corde entre les deux stations de la spirale les plus proches de
	// l'axe, a 0,025 p de la face interieure du tube et loin de ses sommets : seul le sens tour -> vrille la voit
	const Tendril t = MakeTendril (OrnamentDetail::Light, c);
	const auto diagonal = std::find_if (c.tour.angles.begin (), c.tour.angles.end (), [] (double a) { return std::fabs (a - 0.25 * kPi) < 1e-12; });
	ASSERT_NE (diagonal, c.tour.angles.end ());
	const std::size_t kd = static_cast<std::size_t> (diagonal - c.tour.angles.begin ());
	const double hJoint = c.env.BandTop () - base.jointBelow;
	std::size_t inner = 0;
	for (std::size_t i = 0; i + 1 < t.piece.centreline.size (); ++i)
		if (t.piece.centreline[i][1] < hJoint - 1e-9 && t.piece.centreline[i + 1][1] < hJoint - 1e-9 &&
		    (inner == 0 || t.piece.centreline[i][0] < t.piece.centreline[inner][0]))
			inner = i;
	ASSERT_GT (inner, 0u);
	const double rho = 0.5 * (t.piece.centreline[inner][0] + t.piece.centreline[inner + 1][0]);
	const double hs = 0.5 * (t.piece.centreline[inner][1] + t.piece.centreline[inner + 1][1]);
	const double rs = 0.5 * (t.piece.radii[inner] + t.piece.radii[inner + 1]);
	const auto tubeDistance = [&] (const Point &q) {
		double d = 1e9;
		for (const auto &f : t.piece.triangles)
			d = std::min (d, acanthus_test::PointTriangleDistance (q, t.parts[f[0]], t.parts[f[1]], t.parts[f[2]]));
		return d;
	};
	const double cq = std::sqrt (0.5);
	Point tip {};
	for (double r = rho - rs - 0.2; r < rho; r += 1e-4)
	{
		tip = {r * cq, r * cq, hs};
		if (tubeDistance (tip) < 0.025)
			break;
	}
	ASSERT_LT (tubeDistance (tip), kC);
	double nearest = 1e9;
	for (const Point &q : t.parts)
		nearest = std::min (nearest, std::hypot (q[0] - tip[0], q[1] - tip[1], q[2] - tip[2]));
	EXPECT_GT (nearest, 2.0 * kC);
	detail::CapitalTour spiked = c.tour;
	const std::size_t below = static_cast<std::size_t> (std::upper_bound (spiked.h.begin (), spiked.h.end (), hs) - spiked.h.begin ());
	ASSERT_GT (below, 0u);
	ASSERT_LT (below, spiked.h.size ());
	const auto ringAt = [&] (double h) {
		const double u = (h - c.tour.h[below - 1]) / (c.tour.h[below] - c.tour.h[below - 1]);
		std::vector<std::array<double, 2>> ring;
		for (std::size_t k = 0; k < c.tour.angles.size (); ++k)
			ring.push_back ({c.tour.points[below - 1][k][0] + u * (c.tour.points[below][k][0] - c.tour.points[below - 1][k][0]),
			                 c.tour.points[below - 1][k][1] + u * (c.tour.points[below][k][1] - c.tour.points[below - 1][k][1])});
		return ring;
	};
	constexpr double kStep = 1e-3;
	std::vector<std::array<double, 2>> peak = ringAt (hs);
	peak[kd] = {tip[0], tip[1]};
	const auto where = spiked.h.begin () + static_cast<std::ptrdiff_t> (below);
	spiked.h.insert (where, {hs - kStep, hs, hs + kStep});
	spiked.points.insert (spiked.points.begin () + static_cast<std::ptrdiff_t> (below), {ringAt (hs - kStep), peak, ringAt (hs + kStep)});
	expect (base, "sommet du tour a moins de clearance de la vrille", &spiked);
}

// Registre AC-110 : ecart a Vignole signale quand les vrilles sont construites (corinthien de Vignole, Volutes
// coche, ornement demande) ; sinon « sans effet », avec la premiere raison qui s'applique ; rien sans vrilles ; les
// avertissements se suivent (auteur, debord, vrilles). Le reglage sans effet ne change pas le maillage ; avec effet, la
// colonne a 4 vrilles de plus.
TEST (TEST_cgarchi_classical_acanthus_tendril, the_tendrils_are_reported_as_a_departure_or_as_without_effect)
{
	using cgarchi::ClassicalColumnSettings;
	using cgarchi::ClassicalColumnWarnings;
	const auto settings = [] (Order order, int ornaments, bool tendrils) {
		ClassicalColumnSettings s;
		s.order = static_cast<int> (order);
		s.capitalOrnaments = ornaments;
		s.cornerTendrils = tendrils;
		return s;
	};
	const std::string departure = "ecart a Vignole : vrille sous chaque corne de l'abaque (Corner tendrils), absente des planches";
	const ClassicalColumnSettings acting = settings (Order::Corinthian, 1, true);
	EXPECT_EQ (ClassicalColumnWarnings (acting), departure);
	EXPECT_EQ (ClassicalColumnWarnings (settings (Order::Corinthian, 1, false)), "");
	EXPECT_EQ (ClassicalColumnWarnings (settings (Order::Ionic, 1, true)), "Corner tendrils sans effet : ordre non corinthien");
	EXPECT_EQ (ClassicalColumnWarnings (settings (Order::Corinthian, 0, true)), "Corner tendrils sans effet : Capital ornaments None");
	ClassicalColumnSettings noVolutes = acting;
	noVolutes.volutes = false;
	EXPECT_EQ (ClassicalColumnWarnings (noVolutes), "Corner tendrils sans effet : Volutes decoche");
	ClassicalColumnSettings both = acting;
	both.beakOverhang = 1.f;
	EXPECT_EQ (ClassicalColumnWarnings (both),
	           "ecart a Vignole : debord des becs (Leaf tip overhang 1) : becs des feuilles F avances vers les plans des cornes "
	           "de l'abaque ; sans effet sur les feuilles E, deja au-dela de ces plans\n" + departure);
	ClassicalColumnSettings scamozzi = acting;
	scamozzi.source = static_cast<int> (OrderSource::Scamozzi);
	EXPECT_EQ (ClassicalColumnWarnings (scamozzi),
	           "scamozzi corinthien : chapiteau construit sans ornement : acanthe non tracee, absente des donnees de la "
	           "source ; Volutes et Capital ornaments sans effet\nCorner tendrils sans effet : acanthe absente des donnees "
	           "de la source");

	for (const ClassicalColumnSettings &idle : {settings (Order::Ionic, 1, true), settings (Order::Corinthian, 0, true), noVolutes})
	{
		ClassicalColumnSettings reference = idle;
		reference.cornerTendrils = false;
		const std::unique_ptr<Mesh> a = cgarchi::BuildClassicalColumnMesh (idle), b = cgarchi::BuildClassicalColumnMesh (reference);
		ASSERT_EQ (a->GetNVertices (), b->GetNVertices ());
		EXPECT_EQ (a->GetVertices (), b->GetVertices ());
	}
	const std::unique_ptr<Mesh> with = cgarchi::BuildClassicalColumnMesh (acting),
	                            without = cgarchi::BuildClassicalColumnMesh (settings (Order::Corinthian, 1, false));
	const Tendril t = MakeTendril (OrnamentDetail::Light);
	EXPECT_EQ (with->GetNFaces () - without->GetNFaces (), static_cast<int> (detail::kTendrils * t.piece.triangles.size ()));
}
