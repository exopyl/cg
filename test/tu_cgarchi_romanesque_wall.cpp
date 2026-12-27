// Mur perce de baies en plein cintre, droit et courbe (romanesque_wall.h) :
// volume ferme, volume analytique, cotes des baies sur chaque parement, refus.

#include <gtest/gtest.h>

#include <cmath>
#include <functional>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/romanesque_wall.h>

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

rq::Point3 Place (double u, double z, double w) { return {u, w, z}; }

rq::StraightWall Rectangle (double width, double height, double thickness)
{
	rq::StraightWall wall;
	wall.outer = {{0, 0}, {width, 0}, {width, height}, {0, height}};
	wall.inner = wall.outer;
	wall.thickness = thickness;
	return wall;
}

// Aire d'une baie : rectangle sous la naissance, demi-polygone regulier au-dessus.
double BayArea (double halfWidth, double legs, int n)
{
	return 2.0 * halfWidth * legs + n / 2.0 * halfWidth * halfWidth * std::sin (kPi / n);
}

// Volume retire par une baie : la section est quadratique en w entre deux
// etages, Simpson est exact.
double BayVolume (const rq::ArchedBay &bay)
{
	double volume = 0.0;
	for (std::size_t s = 0; s + 1 < bay.stages.size (); ++s)
	{
		const rq::BayStage &a = bay.stages[s], &b = bay.stages[s + 1];
		const auto area = [&] (double r, double sill) { return BayArea (r, bay.springing - sill, bay.archSegments); };
		volume += (b.depth - a.depth) / 6.0 *
		          (area (a.halfWidth, a.sill) + 4.0 * area ((a.halfWidth + b.halfWidth) / 2.0, (a.sill + b.sill) / 2.0) +
		           area (b.halfWidth, b.sill));
	}
	return volume;
}

std::string RefusalOf (const std::function<void ()> &f)
{
	try
	{
		f ();
	}
	catch (const std::invalid_argument &e)
	{
		return e.what ();
	}
	return "";
}

} // namespace

TEST (TEST_cgarchi_romanesque_wall, a_pierced_wall_is_closed_and_has_the_analytic_volume)
{
	for (const int n : {2, 8, 24, 64})
		for (int content = 0; content < 8; ++content)
		{
			SCOPED_TRACE (std::to_string (n) + " segments, contenu " + std::to_string (content));
			rq::StraightWall wall = Rectangle (8.0, 6.0, 0.9);
			double removed = 0.0;
			if (content & 1)
				wall.bays.push_back (rq::SplayedWindow (1.5, 3.0, 0.25, 1.2, 1.7, 0.3, 0.9, n));
			if (content & 2)
				wall.bays.push_back (rq::StraightBay (4.0, 4.0, 0.4, 1.6, 0.9, n));
			if (content & 4)
				wall.door = rq::RecessedPortal (4.5, 0.0, 0.75, 3.0, 2, 0.22, 0.9, n);
			for (const rq::ArchedBay &bay : wall.bays)
				removed += BayVolume (bay);
			if (wall.door)
				removed += BayVolume (*wall.door);
			const rc::Piece piece = PieceOf (*rq::StraightWallMesh (wall, Place));
			EXPECT_EQ (rc::Defect (piece), "");
			EXPECT_NEAR (rc::Volume (piece), 8.0 * 6.0 * 0.9 - removed, 2e-5);
		}
}

// Contours differents : dessus incline, volume du prisme trapezoidal ; pignon.
TEST (TEST_cgarchi_romanesque_wall, the_outline_may_slope_through_the_thickness_or_be_a_gable)
{
	rq::StraightWall sloped = Rectangle (8.0, 6.0, 0.9);
	sloped.inner = {{0, 0}, {8, 0}, {8, 6.36}, {0, 6.36}};
	const rc::Piece piece = PieceOf (*rq::StraightWallMesh (sloped, Place));
	EXPECT_EQ (rc::Defect (piece), "");
	EXPECT_NEAR (rc::Volume (piece), 8.0 * 0.9 * 6.18, 1e-5);

	rq::StraightWall gable = Rectangle (8.0, 6.0, 0.9);
	gable.outer = {{-4, 0}, {4, 0}, {4, 6}, {1, 7}, {1, 9}, {0, 9.5}, {-1, 9}, {-1, 7}, {-4, 6}};
	gable.inner = gable.outer;
	gable.door = rq::RecessedPortal (0.0, 0.0, 0.75, 3.0, 3, 0.22, 0.9, 24);
	const rc::Piece g = PieceOf (*rq::StraightWallMesh (gable, Place));
	EXPECT_EQ (rc::Defect (g), "");
	EXPECT_NEAR (rc::Volume (g), 0.9 * (48.0 + 5.0 + 4.0 + 0.5) - BayVolume (*gable.door), 2e-5);
}

// Une ligne partage un parement en deux roles : volume, aires et fermeture.
TEST (TEST_cgarchi_romanesque_wall, a_line_shares_a_face_between_two_roles)
{
	rq::StraightWall wall = Rectangle (8.0, 6.0, 0.9);
	wall.bays = {rq::SplayedWindow (1.5, 2.0, 0.25, 1.2, 1.7, 0.3, 0.9, 24), rq::StraightBay (6.0, 4.6, 0.3, 1.0, 0.9, 24)};
	wall.door = rq::RecessedPortal (4.5, 0.0, 0.75, 3.0, 2, 0.22, 0.9, 24);
	std::vector<rq::WallFace> roles;
	const rc::Piece plain = PieceOf (*rq::StraightWallMesh (wall, Place, &roles));
	ASSERT_EQ (roles.size (), plain.f.size ());
	const auto area = [] (const rc::Piece &p, const std::vector<rq::WallFace> &r, rq::WallFace role) {
		double sum = 0.0;
		for (std::size_t f = 0; f < p.f.size (); ++f)
			if (r[f] == role)
				sum += rc::Length (rc::Cross (rc::Sub (p.v[p.f[f][1]], p.v[p.f[f][0]]), rc::Sub (p.v[p.f[f][2]], p.v[p.f[f][0]]))) / 2.0;
		return sum;
	};
	const double outer = area (plain, roles, rq::WallFace::Outer), inner = area (plain, roles, rq::WallFace::Inner);
	EXPECT_EQ (area (plain, roles, rq::WallFace::OuterInset) + area (plain, roles, rq::WallFace::InnerBeyond), 0.0);
	EXPECT_NEAR (outer, 48.0 - BayArea (0.25, 0.95, 24) - BayArea (0.3, 0.7, 24) - BayArea (1.19, 2.25, 24), 1e-5);

	wall.outerInset = rq::OffsetArch (*wall.door, 0.35, 24);
	for (const std::vector<rq::Point2> &line : std::vector<std::vector<rq::Point2>> {{{0, 4.2}, {4, 4.4}, {8, 4.2}}, {{8, 4.2}, {4, 4.4}, {0, 4.2}}})
	{
		wall.innerBeyond = line;
		const rc::Piece shared = PieceOf (*rq::StraightWallMesh (wall, Place, &roles));
		ASSERT_EQ (roles.size (), shared.f.size ());
		EXPECT_EQ (rc::Defect (shared), "");
		EXPECT_NEAR (rc::Volume (shared), rc::Volume (plain), 2e-5);
		const double inset = area (shared, roles, rq::WallFace::OuterInset), beyond = area (shared, roles, rq::WallFace::InnerBeyond);
		EXPECT_NEAR (inset, BayArea (1.54, 2.25, 24) - BayArea (1.19, 2.25, 24), 1e-5);
		EXPECT_NEAR (beyond, 8.0 * 1.7 - BayArea (0.3, 0.7, 24), 1e-5);
		EXPECT_NEAR (area (shared, roles, rq::WallFace::Outer) + inset, outer, 1e-5);
		EXPECT_NEAR (area (shared, roles, rq::WallFace::Inner) + beyond, inner, 1e-5);
	}

	const auto refusal = [&] (std::vector<rq::Point2> line) {
		return RefusalOf ([&] {
			wall.innerBeyond = std::move (line);
			rq::StraightWallMesh (wall, Place);
		});
	};
	EXPECT_NE (refusal ({{0, 4.2}, {7, 4.2}}).find ("n'est pas sur un bord"), std::string::npos);
	EXPECT_NE (refusal ({{0, 4.2}, {8, 6}}).find ("n'est pas sur un bord"), std::string::npos);
	EXPECT_NE (refusal ({{0, 4.2}, {4, 4.4}, {0, 5}}).find ("sur le meme bord"), std::string::npos);
	EXPECT_NE (refusal ({{0, 5}, {8, 5}}).find ("hors du mur"), std::string::npos);   // coupe la seconde baie
}

// Une ligne qui quitte le contour est refusee, quelles que soient les aires des
// deux parties ; une ligne acceptee ne change ni la fermeture ni le volume.
TEST (TEST_cgarchi_romanesque_wall, a_sharing_line_stays_inside_the_outline)
{
	const auto refusal = [] (rq::StraightWall wall, std::vector<rq::Point2> line, bool outer = false) {
		(outer ? wall.outerInset : wall.innerBeyond) = std::move (line);
		return RefusalOf ([&] { rq::StraightWallMesh (wall, Place); });
	};
	const char *leaves = "sort du contour";
	const rq::StraightWall plain = Rectangle (4.0, 5.0, 1.0);
	EXPECT_NE (refusal (plain, {{3, 5}, {5, 6}, {4, 4}}).find (leaves), std::string::npos);            // contourne un angle
	EXPECT_NE (refusal (plain, {{0, 2}, {2, 2}, {5, 3}, {2, 4}, {4, 4.5}}).find (leaves), std::string::npos);   // sort et rentre
	EXPECT_NE (refusal (plain, {{0, 2}, {2, 5}, {4, 2}}).find (leaves), std::string::npos);            // touche le bord
	EXPECT_EQ (refusal (plain, {{0, 2}, {2, 4}, {4, 2}}), "");

	// Contour en U : lignes qui passent dans l'echancrure.
	rq::StraightWall notched = plain;
	notched.outer = {{0, 0}, {4, 0}, {4, 5}, {3, 5}, {3, 2}, {1, 2}, {1, 5}, {0, 5}};
	notched.inner = notched.outer;
	EXPECT_NE (refusal (notched, {{0, 4}, {4, 4}}).find (leaves), std::string::npos);
	EXPECT_NE (refusal (notched, {{1, 4}, {3, 4}}).find (leaves), std::string::npos);
	EXPECT_NE (refusal (notched, {{0.5, 5}, {3.5, 5}}).find (leaves), std::string::npos);
	EXPECT_EQ (refusal (notched, {{0, 1}, {4, 1}}), "");
	EXPECT_EQ (refusal (notched, {{0, 4}, {1, 3}}), "");

	// Baie traversee, et entaille du portail traversee.
	rq::StraightWall pierced = plain;
	pierced.bays = {rq::StraightBay (2.0, 3.0, 0.4, 1.2, 1.0, 24)};
	EXPECT_NE (refusal (pierced, {{0, 3.5}, {4, 3.5}}).find ("hors du mur"), std::string::npos);
	EXPECT_EQ (refusal (pierced, {{0, 2.5}, {4, 2.5}}), "");
	rq::StraightWall door = plain;
	door.door = rq::StraightBay (2.0, 0.0, 0.5, 2.0, 1.0, 24);
	EXPECT_NE (refusal (door, {{0, 1}, {4, 1}}, true).find (leaves), std::string::npos);
	EXPECT_NE (refusal (door, {{0, 1}, {4, 1}}).find (leaves), std::string::npos);

	std::mt19937 random (20261227u);
	const auto unit = [&] { return static_cast<double> (random ()) / 4294967296.0; };
	std::size_t accepted = 0, refused = 0;
	for (int i = 0; i < 3000; ++i)
	{
		rq::StraightWall wall = i % 2 == 0 ? notched : pierced;
		const rc::Piece whole = PieceOf (*rq::StraightWallMesh (wall, Place));
		const auto onEdge = [&] {
			const std::size_t e = random () % wall.inner.size ();
			const rq::Point2 &a = wall.inner[e], &b = wall.inner[(e + 1) % wall.inner.size ()];
			const double t = 0.05 + 0.9 * unit ();
			return rq::Point2 {a[0] + t * (b[0] - a[0]), a[1] + t * (b[1] - a[1])};
		};
		wall.innerBeyond = {onEdge ()};
		for (int k = static_cast<int> (random () % 4u); k > 0; --k)
			wall.innerBeyond.push_back ({-0.5 + 5.0 * unit (), -0.5 + 6.0 * unit ()});
		wall.innerBeyond.push_back (onEdge ());
		std::string line;
		for (const rq::Point2 &p : wall.innerBeyond)
			line += "(" + std::to_string (p[0]) + ", " + std::to_string (p[1]) + ") ";
		std::unique_ptr<Mesh> mesh;
		if (!RefusalOf ([&] { mesh = rq::StraightWallMesh (wall, Place); }).empty ())
		{
			++refused;
			continue;
		}
		++accepted;
		const rc::Piece shared = PieceOf (*mesh);
		EXPECT_EQ (rc::Defect (shared), "") << line;
		EXPECT_NEAR (rc::Volume (shared), rc::Volume (whole), 2e-5) << line;
	}
	EXPECT_GT (accepted, 200u);
	EXPECT_GT (refused, 200u);
}

// Une symetrie de placement ne retourne pas les normales.
TEST (TEST_cgarchi_romanesque_wall, a_mirrored_placement_keeps_outward_normals)
{
	rq::StraightWall wall = Rectangle (8.0, 6.0, 0.9);
	wall.bays.push_back (rq::SplayedWindow (1.5, 3.0, 0.25, 1.2, 1.7, 0.3, 0.9, 24));
	const rc::Piece mirrored = PieceOf (*rq::StraightWallMesh (wall, [] (double u, double z, double w) { return rq::Point3 {u, -w, z}; }));
	EXPECT_EQ (rc::Defect (mirrored), "");
}

// Largeur et hauteur du jour dehors, de l'ebrasement dedans.
TEST (TEST_cgarchi_romanesque_wall, the_window_widens_from_the_reveal_to_the_inner_face)
{
	rq::StraightWall wall = Rectangle (4.0, 6.0, 1.0);
	wall.bays.push_back (rq::SplayedWindow (2.0, 3.0, 0.25, 1.2, 1.8, 0.3, 1.0, 24));
	const rc::Piece piece = PieceOf (*rq::StraightWallMesh (wall, Place));
	const auto box = [&] (double w) {
		std::array<double, 4> b {1e9, -1e9, 1e9, -1e9};
		for (const rc::V3 &p : piece.v)
			if (std::fabs (p[1] - w) < 1e-6 && p[0] > 0.0 && p[0] < 4.0)
				b = {std::min (b[0], p[0]), std::max (b[1], p[0]), std::min (b[2], p[2]), std::max (b[3], p[2])};
		return b;
	};
	for (const double w : {0.0, 0.3})
	{
		const std::array<double, 4> jour = box (w);
		EXPECT_NEAR (jour[1] - jour[0], 0.5, 1e-6) << w;
		EXPECT_NEAR (jour[2], 3.0, 1e-6) << w;
		EXPECT_NEAR (jour[3], 4.2, 1e-6) << w;
	}
	const std::array<double, 4> inside = box (1.0);
	EXPECT_NEAR (inside[1] - inside[0], 0.9, 1e-6);
	EXPECT_NEAR (inside[2], 2.8, 1e-6);
	EXPECT_NEAR (inside[3], 4.4, 1e-6);
}

TEST (TEST_cgarchi_romanesque_wall, the_apse_wall_is_closed_with_zero_to_five_windows)
{
	for (const int segments : {8, 32, 96, 256})
		for (int windows = 0; windows <= 5; ++windows)
		{
			SCOPED_TRACE (std::to_string (segments) + " segments, " + std::to_string (windows) + " fenetres");
			rq::ApseWall wall;
			wall.innerRadius = 2.25;
			wall.outerRadius = 3.15;
			wall.top = 3.6;
			wall.centerX = 7.9;
			wall.segments = segments;
			for (int k = 0; k < windows; ++k)
				wall.bays.push_back (rq::SplayedWindow ((k - (windows - 1) / 2.0) * kPi / (windows + 1), 1.9, 0.25, 1.2, 1.7, 0.3,
				                                        wall.outerRadius - wall.innerRadius, 24));
			const rc::Piece piece = PieceOf (*rq::ApseWallMesh (wall));
			EXPECT_EQ (rc::Defect (piece), "");
			// Sans fenetre, prisme regulier : aire exacte du demi-anneau polygonal.
			const double half = segments / 2.0;
			const double ring = half / 2.0 * std::sin (kPi / half) * (3.15 * 3.15 - 2.25 * 2.25) * 3.6;
			if (windows == 0)
				EXPECT_NEAR (rc::Volume (piece), ring, 2e-5);
			// Chaque fenetre ote entre son jour et son ebrasement sur l'epaisseur ;
			// le mur est plus finement facette au droit des baies.
			else if (segments >= 96)
			{
				EXPECT_LT (rc::Volume (piece), ring - windows * 0.9 * BayArea (0.25, 0.95, 24) + 0.02);
				EXPECT_GT (rc::Volume (piece), ring - windows * 1.0 * BayArea (0.425, 1.125, 24) - 0.02);
			}
			for (const rc::V3 &p : piece.v)
			{
				const double r = std::hypot (p[0] - 7.9, p[1]);
				ASSERT_GE (r, 2.25 - 1e-5);
				ASSERT_LE (r, 3.15 + 1e-5);
				ASSERT_GE (p[0], 7.9 - 1e-6);
			}
		}
}

// Les jambages d'une baie d'abside sont paralleles a son axe : largeur du jour sur
// le parement exterieur, de l'ebrasement sur le parement interieur.
TEST (TEST_cgarchi_romanesque_wall, an_apse_window_keeps_its_width_on_both_faces)
{
	rq::ApseWall wall;
	wall.innerRadius = 2.25;
	wall.outerRadius = 3.15;
	wall.top = 3.6;
	wall.bays.push_back (rq::SplayedWindow (0.0, 1.5, 0.25, 1.2, 1.7, 0.3, wall.outerRadius - wall.innerRadius, 24));
	const rc::Piece piece = PieceOf (*rq::ApseWallMesh (wall));
	const auto halfWidth = [&] (double radius, double sill) {
		double widest = 0.0;
		for (const rc::V3 &p : piece.v)
			if (std::fabs (std::hypot (p[0], p[1]) - radius) < 1e-5 && std::fabs (p[2] - sill) < 1e-5)
				widest = std::max (widest, std::fabs (p[1]));
		return widest;
	};
	EXPECT_NEAR (halfWidth (3.15, 1.5), 0.25, 1e-5);
	EXPECT_NEAR (halfWidth (2.25, 1.325), 0.425, 1e-5);
}

TEST (TEST_cgarchi_romanesque_wall, impossible_bays_are_refused_by_name)
{
	const auto wallWith = [] (const std::function<void (rq::StraightWall &)> &edit) {
		return RefusalOf ([&] {
			rq::StraightWall wall = Rectangle (4.0, 6.0, 0.9);
			edit (wall);
			rq::StraightWallMesh (wall, Place);
		});
	};
	const auto window = [] (double axis, double sill, double splay) { return rq::SplayedWindow (axis, sill, 0.25, 1.2, splay, 0.3, 0.9, 12); };
	EXPECT_EQ (wallWith ([] (rq::StraightWall &) {}), "");
	EXPECT_NE (wallWith ([&] (rq::StraightWall &w) { w.bays = {window (0.2, 3.0, 1.0)}; }).find ("hors du mur, parement exterieur"), std::string::npos);
	EXPECT_NE (wallWith ([&] (rq::StraightWall &w) { w.bays = {window (0.3, 3.0, 1.7)}; }).find ("hors du mur, parement interieur"), std::string::npos);
	EXPECT_NE (wallWith ([&] (rq::StraightWall &w) { w.bays = {window (9.0, 3.0, 1.0)}; }).find ("hors du mur"), std::string::npos);
	EXPECT_NE (wallWith ([&] (rq::StraightWall &w) { w.bays = {window (1.0, 3.0, 1.0), window (1.4, 3.0, 1.0)}; }).find ("se touchent"), std::string::npos);
	// Ecart de 0,05 mm, puis de 0,2 mm : de part et d'autre de kMinGap.
	EXPECT_NE (wallWith ([&] (rq::StraightWall &w) { w.bays = {window (1.0, 3.0, 1.0), window (1.50005, 3.0, 1.0)}; }).find ("se touchent"), std::string::npos);
	EXPECT_EQ (wallWith ([&] (rq::StraightWall &w) { w.bays = {window (1.0, 3.0, 1.0), window (1.5002, 3.0, 1.0)}; }), "");
	EXPECT_NE (wallWith ([&] (rq::StraightWall &w) { w.bays = {window (1.0, 3.0, 1.0), window (1.0, 3.0, 1.0)}; }).find ("se touchent"), std::string::npos);
	EXPECT_NE (wallWith ([&] (rq::StraightWall &w) {
		           w.bays = {window (2.0, 2.0, 1.0)};
		           w.door = rq::RecessedPortal (2.0, 0.0, 0.75, 3.0, 0, 0.2, 0.9, 12);
	           }).find ("hors du mur"), std::string::npos);
	EXPECT_NE (wallWith ([] (rq::StraightWall &w) { w.door = rq::RecessedPortal (2.0, 0.0, 2.0, 5.0, 0, 0.2, 0.9, 12); }).find ("contour"), std::string::npos);
	EXPECT_NE (wallWith ([] (rq::StraightWall &w) { w.door = rq::RecessedPortal (2.0, 0.0, 0.5, 3.0, 5, 0.2, 0.9, 12); }).find ("ressauts"), std::string::npos);
	EXPECT_NE (wallWith ([] (rq::StraightWall &w) { w.bays = {rq::StraightBay (2.0, 3.0, 0.5, 0.4, 0.9, 12)}; }).find ("plus large que haute"), std::string::npos);
	EXPECT_NE (wallWith ([] (rq::StraightWall &w) { std::reverse (w.outer.begin (), w.outer.end ()); }).find ("sens indirect"), std::string::npos);
	EXPECT_NE (wallWith ([] (rq::StraightWall &w) { w.outer[2][0] = std::nan (""); }).find ("non fini"), std::string::npos);

	const auto apseWith = [&] (double axis0, double axis1, double sill) {
		return RefusalOf ([&] {
			rq::ApseWall wall;
			wall.innerRadius = 2.25;
			wall.outerRadius = 3.15;
			wall.top = 3.6;
			for (const double axis : {axis0, axis1})
				wall.bays.push_back (rq::SplayedWindow (axis, sill, 0.25, 1.2, 1.7, 0.3, wall.outerRadius - wall.innerRadius, 12));
			rq::ApseWallMesh (wall);
		});
	};
	EXPECT_EQ (apseWith (-0.5, 0.5, 1.5), "");
	EXPECT_NE (apseWith (-0.1, 0.1, 1.5).find ("se touchent"), std::string::npos);
	EXPECT_NE (apseWith (0.0, 1.5, 1.5).find ("en sortent"), std::string::npos);
	EXPECT_NE (apseWith (-0.5, 0.5, 2.3).find ("plus haute"), std::string::npos);
	EXPECT_NE (apseWith (-0.5, 0.5, 0.1).find ("plus haute"), std::string::npos);
}
