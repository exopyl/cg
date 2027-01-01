// File de voutes d'aretes romanes (romanesque_groin_vault.h) : volume ferme, volume et intrados de la formule, aretes en diagonale croisees a la
// clef, image deroulee, refus.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <cgarchi/romanesque_groin_vault.h>
#include <cgarchi/romanesque_uv.h>

#include "../src/cgmesh/mesh.h"
#include "romanesque_mesh_checks.h"

namespace rq = cgarchi::romanesque;
namespace rc = romanesque_checks;

namespace
{

constexpr double kPi = 3.14159265358979323846;

rc::Piece PieceOf (const Mesh &mesh)
{
	std::vector<float> v = const_cast<Mesh &> (mesh).GetVertices ();
	const std::vector<unsigned> f = const_cast<Mesh &> (mesh).GetTriangles ();
	return rc::PieceOf ("", v, 0, static_cast<unsigned> (v.size () / 3), f, 0, static_cast<unsigned> (f.size () / 3));
}

// Bas-cote nord de l'eglise par defaut.
rq::GroinVault Aisle ()
{
	rq::GroinVault g;
	g.start = -11.55;
	g.end = 11.55;
	g.axis = 5.05;
	g.halfSpan = 1.55;
	g.springing = 10.534;
	g.lunettes = {-9.2, -4.6, 0.0, 4.6, 9.2};
	g.thickness = 0.3;
	g.embed = 0.05;
	return g;
}

// Une travee carree, seule.
rq::GroinVault Bay ()
{
	rq::GroinVault g = Aisle ();
	g.start = -1.6;
	g.end = 1.6;
	g.axis = 0.0;
	g.springing = 0.0;
	g.lunettes = {0.0};
	return g;
}

const std::vector<std::pair<const char *, rq::GroinVault>> &Vaults ()
{
	static const std::vector<std::pair<const char *, rq::GroinVault>> all = [] {
		std::vector<std::pair<const char *, rq::GroinVault>> v = {{"bas-cote", Aisle ()}, {"travee", Bay ()}};
		rq::GroinVault g = Aisle ();
		g.lunettes = {-6.2, -3.1, 0.0, 3.1, 6.2};   // lunettes jointives, longs bouts
		v.emplace_back ("jointives", g);
		g.lunettes = {-9.2, -5.9, 0.4, 3.7, 9.9};   // pas inegaux ; une vallee de l'extrados avant le mur
		v.emplace_back ("inegales", g);
		g = Bay ();
		g.start = -1.55;
		g.end = 1.75;                               // un bout au bord de la lunette
		v.emplace_back ("bout au bord", g);
		g.embed = 0.297;
		g.end = 4.0;
		v.emplace_back ("prise presque egale a l'epaisseur", g);
		return v;
	}();
	return all;
}

double Offset (const rq::GroinVault &g, double x)
{
	double u = 1e9;
	for (const double axis : g.lunettes)
		u = std::min (u, std::fabs (x - axis));
	return u;
}

// Demi-section de la voute a la distance `least` des axes ; `combine` : min pour une voute d'aretes, max pour une voute en arc de cloitre.
double Under (const rq::GroinVault &g, double least) { return g.springing + std::sqrt (std::max (0.0, g.halfSpan * g.halfSpan - std::pow (std::min (least, g.halfSpan), 2))); }
double Back (const rq::GroinVault &g, double least) { return g.springing + std::sqrt (std::max (0.0, std::pow (g.halfSpan + g.thickness, 2) - least * least)); }

using Combine = std::function<double (double, double)>;
const Combine kGroin = [] (double u, double v) { return std::min (u, v); }, kCloister = [] (double u, double v) { return std::max (u, v); };

// Volume de la formule, au point milieu.
double Volume (const rq::GroinVault &g, const Combine &combine)
{
	constexpr int kAlong = 2000, kAcross = 400;
	const double dx = (g.end - g.start) / kAlong, dv = (g.halfSpan + g.embed) / kAcross;
	double sum = 0.0;
	for (int i = 0; i < kAlong; ++i)
	{
		const double u = Offset (g, g.start + dx * (i + 0.5));
		for (int j = 0; j < kAcross; ++j)
		{
			const double least = combine (u, dv * (j + 0.5));
			sum += least < g.halfSpan + g.thickness ? Back (g, least) - Under (g, least) : 0.0;
		}
	}
	return 2.0 * sum * dx * dv;
}

// Cotes des faces de `p` a l'aplomb de (x, y), croissantes.
std::vector<double> Levels (const rc::Piece &p, double x, double y)
{
	std::vector<double> levels;
	for (const auto &f : p.f)
	{
		const rc::V3 &a = p.v[f[0]], &b = p.v[f[1]], &c = p.v[f[2]];
		const auto turn = [&] (const rc::V3 &s, const rc::V3 &t) { return (t[0] - s[0]) * (y - s[1]) - (t[1] - s[1]) * (x - s[0]); };
		const double ab = turn (a, b), bc = turn (b, c), ca = turn (c, a), all = ab + bc + ca;
		if (std::fabs (all) > 1e-9 && ab / all >= 0.0 && bc / all >= 0.0 && ca / all >= 0.0)
			levels.push_back ((bc * a[2] + ca * b[2] + ab * c[2]) / all);
	}
	std::sort (levels.begin (), levels.end ());
	return levels;
}

// Plus grands ecarts verticaux a la formule, sur `count` points : intrados, puis extrados.
std::array<double, 2> Gaps (const rq::GroinVault &g, const rc::Piece &p, int count, const Combine &combine)
{
	std::array<double, 2> worst = {0.0, 0.0};
	for (int i = 0; i < count; ++i)
	{
		const double x = g.start + (g.end - g.start) * std::fmod (0.5 + i * 0.7548776662466927, 1.0), v = 0.97 * g.halfSpan * (2.0 * std::fmod (0.5 + i * 0.5698402909980532, 1.0) - 1.0);
		const double u = Offset (g, x), least = combine (std::min (u, g.halfSpan), std::fabs (v));
		const std::vector<double> levels = Levels (p, x, g.axis + v);
		if (levels.size () < 2)
			return {1e9, 1e9};
		worst[0] = std::max (worst[0], std::fabs (levels.front () - Under (g, least)));
		worst[1] = std::max (worst[1], std::fabs (levels.back () - Back (g, combine (u, std::fabs (v)))));
	}
	return worst;
}

std::string RefusalOf (const std::function<void (rq::GroinVault &)> &change)
{
	rq::GroinVault g = Aisle ();
	change (g);
	try
	{
		rq::GroinVaultMesh (g);
	}
	catch (const std::invalid_argument &e)
	{
		return e.what ();
	}
	return "";
}

} // namespace

TEST (TEST_cgarchi_romanesque_groin_vault, is_closed_at_every_count_of_segments)
{
	for (const auto &[name, vault] : Vaults ())
		for (const int segments : {32, 40, 96, 256})
		{
			rq::GroinVault g = vault;
			g.segments = segments;
			const rc::Piece piece = PieceOf (*rq::GroinVaultMesh (g));
			EXPECT_EQ (rc::Defect (piece), "") << name << ", " << segments;
			if (segments == 96)
			{
				std::printf ("%s : %zu faces, %.3f m3\n", name, piece.f.size (), rc::Volume (piece));
				EXPECT_LT (piece.f.size (), 6000u) << name;
			}
		}
	rc::Piece open = PieceOf (*rq::GroinVaultMesh (Bay ()));
	open.f.pop_back ();
	EXPECT_NE (rc::Defect (open), "");
}

// Travees carrees, ou l'avant-derniere station est a R (1 - cos pas) du bord de la lunette : moins de 0,1 mm aux tours les plus fins.
TEST (TEST_cgarchi_romanesque_groin_vault, square_bays_are_sound_at_the_finest_segments)
{
	for (const double radius : {0.75, 1.25, 2.0, 3.0})
		for (const int segments : {400, 504, 512})
			for (const double gap : {0.0, 1e-5, 1e-4, 1e-3})
			{
				rq::GroinVault g;
				g.halfSpan = radius;
				g.thickness = 0.3;
				g.embed = 0.05;
				g.axis = 5.0;
				g.springing = 8.0;
				g.segments = segments;
				for (int k = -2; k <= 2; ++k)
					g.lunettes.push_back (k * (2.0 * radius + gap));
				g.end = 2.5 * (2.0 * radius + gap) + 0.05;
				g.start = -g.end;
				EXPECT_EQ (rc::Defect (PieceOf (*rq::GroinVaultMesh (g))), "") << radius << ", " << segments << ", " << gap;
				// Voute mince, a la plus grande prise : l'extrados finit au ras de la naissance.
				g.thickness = 0.05;
				g.embed = 0.99 * g.thickness;
				EXPECT_EQ (rc::Defect (PieceOf (*rq::GroinVaultMesh (g))), "") << radius << ", " << segments << ", " << gap;
			}
}

// Intrados et extrados a la fleche des facettes pres, 1 000 points ; volume integre de la formule. Une voute en arc de cloitre, max au lieu de
// min, est loin des deux.
TEST (TEST_cgarchi_romanesque_groin_vault, follows_the_two_cylinders)
{
	EXPECT_NEAR (Volume (Aisle (), kGroin), 26.279, 0.01);
	for (const auto &[name, g] : Vaults ())
	{
		const rc::Piece piece = PieceOf (*rq::GroinVaultMesh (g));
		const std::array<double, 2> gaps = Gaps (g, piece, 1000, kGroin);
		EXPECT_LT (gaps[0], 0.005) << name;
		EXPECT_LT (gaps[1], 0.005) << name;
		EXPECT_NEAR (rc::Volume (piece) / Volume (g, kGroin), 1.0, 0.01) << name;
		EXPECT_GT (Gaps (g, piece, 1000, kCloister)[0], 0.5) << name;
		EXPECT_GT (std::fabs (rc::Volume (piece) / Volume (g, kCloister) - 1.0), 0.02) << name;
	}
}

// Aretes : plis de l'intrados, sur les deux diagonales de chaque travee, de la clef aux quatre angles, sans lacune.
TEST (TEST_cgarchi_romanesque_groin_vault, the_groins_run_along_the_diagonals_and_cross_at_the_key)
{
	const rq::GroinVault g = Aisle ();
	rq::UvMap uv;
	const rc::Piece piece = PieceOf (*rq::GroinVaultMesh (g, &uv));
	std::map<std::pair<unsigned, unsigned>, std::size_t> faceOf;
	for (std::size_t f = 0; f < piece.f.size (); ++f)
		for (int k = 0; k < 3; ++k)
			faceOf[{piece.f[f][k], piece.f[f][(k + 1) % 3]}] = f;
	const auto normal = [&] (std::size_t f) {
		const rc::V3 n = rc::Cross (rc::Sub (piece.v[piece.f[f][1]], piece.v[piece.f[f][0]]), rc::Sub (piece.v[piece.f[f][2]], piece.v[piece.f[f][0]]));
		const double l = std::sqrt (rc::Dot (n, n));
		return rc::V3 {n[0] / l, n[1] / l, n[2] / l};
	};
	const double facet = 2.0 * kPi / g.segments;
	double length = 0.0;
	std::size_t keys = 0;
	for (const auto &[edge, face] : faceOf)
	{
		if (edge.first > edge.second)
			continue;
		const rc::V3 a = normal (face), b = normal (faceOf.at ({edge.second, edge.first})), &p = piece.v[edge.first], &q = piece.v[edge.second];
		if (a[2] > -1e-6 || b[2] > -1e-6 || std::fabs (p[0] - q[0]) < 1e-6 || std::fabs (p[1] - q[1]) < 1e-6 || rc::Dot (a, b) > 1.0 - 1e-9)
			continue;
		// Pli entre une facette du berceau et une d'une lunette.
		const double w = Offset (g, p[0]), t = Offset (g, q[0]);
		EXPECT_NEAR (w, std::fabs (p[1] - g.axis), 1e-5);
		EXPECT_NEAR (t, std::fabs (q[1] - g.axis), 1e-5);
		// Le pli ne s'efface qu'a la clef.
		const rc::V3 along = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
		EXPECT_GT (std::sqrt (rc::Dot (along, along)), facet / 4.0);
		length += std::hypot (q[0] - p[0], q[1] - p[1]);
		keys += std::min (w, t) < 1e-6 ? 1 : 0;
	}
	EXPECT_NEAR (length, 5.0 * 4.0 * g.halfSpan * std::sqrt (2.0), 1e-3);
	EXPECT_EQ (keys, 5u * 4u);
}

// L'image se deroule sans etirement ni miroir, d'une facette a la suivante d'un meme cylindre sans rupture ; elle se rompt aux aretes.
// L'intrados est emis d'abord.
TEST (TEST_cgarchi_romanesque_groin_vault, the_image_is_unrolled_along_each_cylinder)
{
	rq::UvMap uv;
	const rc::Piece piece = PieceOf (*rq::GroinVaultMesh (Aisle (), &uv));
	ASSERT_EQ (uv.ofFace.size (), piece.f.size ());
	struct Shown
	{
		rc::V3                     normal;
		std::array<rq::Point2, 3>  image;
		bool                       curved;
	};
	std::vector<Shown> shown;
	std::size_t under = 0, over = 0;
	for (std::size_t f = 0; f < piece.f.size (); ++f)
	{
		const rc::V3 &a = piece.v[piece.f[f][0]], &b = piece.v[piece.f[f][1]], &c = piece.v[piece.f[f][2]];
		const rc::V3 n = rc::Cross (rc::Sub (b, a), rc::Sub (c, a));
		const double area = rc::Length (n);
		const rq::UvSurface &surface = uv.surfaces[uv.ofFace[f]];
		shown.push_back ({{n[0] / area, n[1] / area, n[2] / area}, rq::DevelopUv (surface, {a, b, c}), std::holds_alternative<rq::AffineUv> (surface)});
		const auto &i = shown.back ().image;
		// Aire de l'image : celle de la face, V vers le bas ; cotes : ceux de la face.
		EXPECT_NEAR ((i[1][0] - i[0][0]) * (i[2][1] - i[0][1]) - (i[1][1] - i[0][1]) * (i[2][0] - i[0][0]), -area, 1e-4) << f;
		for (int k = 0; k < 3; ++k)
			EXPECT_NEAR (std::hypot (i[(k + 1) % 3][0] - i[k][0], i[(k + 1) % 3][1] - i[k][1]), rc::Length (rc::Sub (piece.v[piece.f[f][(k + 1) % 3]], piece.v[piece.f[f][k]])), 1e-4) << f;
		if (!shown.back ().curved)
			continue;
		if (n[2] < 0.0)
			EXPECT_EQ (over, 0u) << "intrados apres l'extrados, face " << f;
		++(n[2] < 0.0 ? under : over);
	}
	EXPECT_GT (std::min (under, over), 500u);
	std::map<std::pair<unsigned, unsigned>, std::pair<std::size_t, int>> edges;
	for (std::size_t f = 0; f < piece.f.size (); ++f)
		for (int k = 0; k < 3; ++k)
			edges[{piece.f[f][k], piece.f[f][(k + 1) % 3]}] = {f, k};
	std::size_t joined = 0, torn = 0;
	for (const auto &[edge, side] : edges)
	{
		const auto &[g, j] = edges.at ({edge.second, edge.first});
		const Shown &one = shown[side.first], &two = shown[g];
		// Meme cylindre : normales d'un meme plan vertical, x ou y, et du meme cote.
		const bool along = std::fabs (one.normal[0]) < 1e-4 && std::fabs (two.normal[0]) < 1e-4, across = std::fabs (one.normal[1]) < 1e-4 && std::fabs (two.normal[1]) < 1e-4;
		if (!one.curved || !two.curved || !(along || across) || rc::Dot (one.normal, two.normal) < 0.9)
			continue;
		const rq::Point2 &p = one.image[side.second], &q = two.image[(j + 1) % 3];
		++(std::hypot (p[0] - q[0], p[1] - q[1]) < 1e-4 ? joined : torn);
	}
	EXPECT_GT (joined, 1000u);
	EXPECT_EQ (torn, 0u);
}

TEST (TEST_cgarchi_romanesque_groin_vault, impossible_vaults_are_refused_by_name)
{
	using G = rq::GroinVault;
	const double nan = std::numeric_limits<double>::quiet_NaN ();
	const std::vector<std::pair<std::function<void (G &)>, const char *>> cases = {
		{[] (G &g) { g.lunettes[1] = -6.2; }, "pas inferieur a la largeur"},
		{[] (G &g) { std::swap (g.lunettes[1], g.lunettes[2]); }, "pas inferieur a la largeur"},
		{[] (G &g) { g.lunettes[0] = -10.1; }, "hors de la voute"},
		{[] (G &g) { g.end = 10.7; }, "hors de la voute"},
		{[] (G &g) { g.lunettes.clear (); }, "aucune lunette"},
		{[=] (G &g) { g.lunettes[2] = nan; }, "axe de lunette non fini"},
		{[=] (G &g) { g.axis = nan; }, "cote non finie"},
		{[] (G &g) { g.springing = std::numeric_limits<double>::infinity (); }, "cote non finie"},
		{[] (G &g) { g.halfSpan = 0.0; }, "<= 0"},
		{[] (G &g) { g.thickness = -0.3; }, "<= 0"},
		{[] (G &g) { g.embed = 0.0; }, "<= 0"},
		{[] (G &g) { g.embed = 0.3; }, "prise > 99 %"},
		{[] (G &g) { g.embed = 0.2971; }, "prise > 99 %"},
		{[] (G &g) { g.segments = 12; }, "segments"},
		{[] (G &g) { g.segments = 50; }, "segments"},
		{[] (G &g) { g.segments = 16; g.thickness = 0.04; g.embed = 0.03; }, "epaisseur trop faible"},
		{[] (G &g) { g.axis = 1e30; }, "cote au-dela"},
		{[] (G &g) { g.springing = -2e3; }, "cote au-dela"},
		{[] (G &g) { g.halfSpan = 1e30; }, "cote au-dela"},
		{[] (G &g) { g.segments = 4096; }, "trop de segments"},
	};
	EXPECT_EQ (RefusalOf ([] (G &) {}), "");
	for (const auto &[change, motif] : cases)
		EXPECT_NE (RefusalOf (change).find (motif), std::string::npos) << motif << " / " << RefusalOf (change);
}
