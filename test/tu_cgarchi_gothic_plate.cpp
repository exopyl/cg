// Arc brise et dalle percee : gothic_arc.h, gothic_plate.h.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/gothic_arc.h>
#include <cgarchi/gothic_plate.h>

#include "mesh.h"
#include "romanesque_mesh_checks.h"

namespace
{

using namespace cgarchi::gothic;
using cgarchi::romanesque::WallFace;
namespace rc = romanesque_checks;

const PlatePlace kSouth = [] (double u, double z, double w) { return Point3 {u, w, z}; };
const PlatePlace kNorth = [] (double u, double z, double w) { return Point3 {u, -w, z}; };

rc::Piece PieceOf (const Mesh &mesh)
{
	std::vector<unsigned> faces;
	for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
		for (unsigned k = 0; k < 3; ++k)
			faces.push_back (static_cast<unsigned> (mesh.GetFaceVertex (f, k)));
	return rc::PieceOf ("dalle", mesh.GetVertices (), 0, mesh.GetNVertices (), faces, 0, mesh.GetNFaces ());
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

double AreaOf (const std::vector<Point2> &loop)
{
	double sum = 0.0;
	for (std::size_t i = 0; i < loop.size (); ++i)
	{
		const Point2 &p = loop[i], &q = loop[(i + 1) % loop.size ()];
		sum += p[0] * q[1] - q[0] * p[1];
	}
	return sum / 2.0;
}

const std::vector<Point2> kWall = {{0.0, 0.0}, {12.0, 0.0}, {12.0, 9.0}, {0.0, 9.0}};

PiercedPlate WindowedWall ()
{
	PiercedPlate p;
	p.outer = kWall;
	p.holes = {PointedBay (3.0, 1.0, 1.0, 4.0, 2.0, 6), PointedBay (8.0, 1.0, 1.5, 4.0, 3.0, 6)};
	p.depth1 = 1.0;
	return p;
}

} // namespace

TEST (TEST_cgarchi_gothic_arc, an_arch_passes_by_its_springing_and_its_apex)
{
	for (const double rise : {3.0, 5.196152422706632, 7.0})
	{
		const PointedArc arc {6.0, rise, 1.5};
		const double radius = arc.Radius ();
		EXPECT_NEAR (ArcRise (3.0, radius), rise, 1e-12);
		EXPECT_NEAR (std::hypot (3.0 - radius, rise), radius, 1e-12);
		const std::vector<Point2> points = HalfArc (arc, 10);
		ASSERT_EQ (points.size (), 11u);
		EXPECT_EQ (points.front (), (Point2 {0.0, 0.0}));
		EXPECT_EQ (points.back (), (Point2 {3.0, 1.5 + rise}));
		const double step = (1.5 + radius * arc.Sweep ()) / 10;
		for (std::size_t i = 0; i < points.size (); ++i)
		{
			const Point2 &p = points[i];
			const double length = p[1] <= 1.5 ? p[1] : 1.5 + radius * std::atan2 (p[1] - 1.5, radius - p[0]);
			EXPECT_NEAR (length, step * static_cast<double> (i), 1e-9) << rise << " " << i;
			if (p[1] > 1.5)
				EXPECT_NEAR (std::hypot (p[0] - radius, p[1] - 1.5), radius, 1e-9) << rise << " " << i;
		}
	}
	EXPECT_NEAR ((PointedArc {6.0, 6.0 * std::sqrt (3.0) / 2.0, 0.0}).Radius (), 6.0, 1e-12);
	EXPECT_NEAR ((PointedArc {6.0, 6.0 * std::sqrt (3.0) / 2.0, 0.0}).Sweep (), std::acos (0.5), 1e-12);
	EXPECT_EQ (ArcSegments (std::acos (0.5), 36), 6);
	EXPECT_EQ (ArcSegments (std::acos (0.5), 37), 7);
	EXPECT_EQ (ArcSegments (0.01, 16), 2);
}

TEST (TEST_cgarchi_gothic_arc, a_bay_is_a_direct_and_symmetric_contour)
{
	const std::vector<Point2> bay = PointedBay (5.0, 1.0, 1.25, 4.0, 2.0, 7);
	ASSERT_EQ (bay.size (), 2u * 7 + 3);
	EXPECT_GT (AreaOf (bay), 0.0);
	EXPECT_EQ (bay[0], (Point2 {3.75, 1.0}));
	EXPECT_EQ (bay[1], (Point2 {6.25, 1.0}));
	for (std::size_t i = 0; i <= 14; ++i)
	{
		const Point2 &p = bay[2 + i], &q = bay[2 + 14 - i];
		EXPECT_NEAR (p[0] + q[0], 10.0, 1e-12);
		EXPECT_EQ (p[1], q[1]);
	}
	EXPECT_NEAR (bay[2 + 7][1], 4.0 + ArcRise (1.25, 2.0), 1e-12);
}

TEST (TEST_cgarchi_gothic_arc, refuses_a_flat_or_empty_arch)
{
	EXPECT_NE (RefusalOf ([] { ArcRise (2.0, 1.9); }).find ("surbaisse"), std::string::npos);
	EXPECT_EQ (RefusalOf ([] { ArcRise (2.0, 2.0); }), "");
	EXPECT_NE (RefusalOf ([] { (void) PointedArc {4.0, 1.9, 0.0}.Radius (); }).find ("surbaisse"), std::string::npos);
	EXPECT_NE (RefusalOf ([] { ArcRise (0.0, 2.0); }).find ("sans ouverture"), std::string::npos);
	EXPECT_NE (RefusalOf ([] { PointedBay (0.0, 4.0, 1.0, 4.0, 2.0, 4); }).find ("sans hauteur"), std::string::npos);
	EXPECT_NE (RefusalOf ([] { HalfArc ({4.0, 3.0, -1.0}, 4); }), "");
	EXPECT_NE (RefusalOf ([] { HalfArc ({4.0, 3.0, 0.0}, 0); }), "");
	EXPECT_NE (RefusalOf ([] { PointedBay (std::nan (""), 0.0, 1.0, 4.0, 2.0, 4); }), "");
}

TEST (TEST_cgarchi_gothic_plate, a_pierced_wall_is_closed_and_has_the_volume_of_its_section)
{
	const PiercedPlate plate = WindowedWall ();
	const double expected = AreaOf (plate.outer) - AreaOf (plate.holes[0]) - AreaOf (plate.holes[1]);
	for (const PlatePlace &place : {kSouth, kNorth})
	{
		std::vector<WallFace> roles;
		const std::unique_ptr<Mesh> mesh = PiercedPlateMesh (plate, place, &roles, nullptr);
		const rc::Piece piece = PieceOf (*mesh);
		EXPECT_EQ (rc::Defect (piece), "");
		EXPECT_NEAR (rc::Volume (piece), expected, 1e-4);
		// Aucun sommet ajoute : deux faces de n sommets.
		EXPECT_EQ (mesh->GetNVertices (), 2u * (4 + 15 + 15));
		ASSERT_EQ (roles.size (), piece.f.size ());
		EXPECT_EQ (std::count (roles.begin (), roles.end (), WallFace::Bay), 2 * 30);
		EXPECT_EQ (std::count (roles.begin (), roles.end (), WallFace::Edge), 2 * 4);
		for (std::size_t f = 0; f < roles.size (); ++f)
		{
			const auto at = [&] (int k) { return std::fabs (piece.v[piece.f[f][static_cast<std::size_t> (k)]][1]); };
			if (roles[f] == WallFace::Outer)
				EXPECT_EQ (at (0) + at (1) + at (2), 0.0);
			if (roles[f] == WallFace::Inner)
				EXPECT_EQ (at (0) + at (1) + at (2), 3.0);
		}
		// Le controle voit une face retiree et une face retournee.
		rc::Piece open = piece, turned = piece;
		open.f.pop_back ();
		std::swap (turned.f[3][0], turned.f[3][1]);
		EXPECT_NE (rc::Defect (open), "");
		EXPECT_NE (rc::Defect (turned), "");
	}
}

TEST (TEST_cgarchi_gothic_plate, two_unequal_faces_make_a_mitre)
{
	PiercedPlate plate;
	plate.outer = {{-3.0, 0.0}, {3.0, 0.0}, {3.0, 5.0}, {-3.0, 5.0}};
	plate.inner = {{-2.0, 0.0}, {2.0, 0.0}, {2.0, 5.5}, {-2.0, 5.5}};
	plate.holes = {PointedBay (0.0, 1.0, 1.0, 2.0, 2.0, 5)};
	plate.depth1 = 1.0;
	const rc::Piece piece = PieceOf (*PiercedPlateMesh (plate, kSouth, nullptr, nullptr));
	EXPECT_EQ (rc::Defect (piece), "");
	// Prismatoide : (A0 + 4 Am + A1) / 6, moins la baie.
	const double middle = 5.0 * 5.25;
	EXPECT_NEAR (rc::Volume (piece), (30.0 + 4.0 * middle + 22.0) / 6.0 - AreaOf (plate.holes[0]), 1e-4);
}

TEST (TEST_cgarchi_gothic_plate, refuses_what_does_not_fit)
{
	const auto refusal = [] (const std::function<void (PiercedPlate &)> &change) {
		PiercedPlate p = WindowedWall ();
		change (p);
		return RefusalOf ([&] { PiercedPlateMesh (p, kSouth, nullptr, nullptr); });
	};
	EXPECT_EQ (refusal ([] (PiercedPlate &) {}), "");
	EXPECT_NE (refusal ([] (PiercedPlate &p) { p.depth1 = 0.0; }).find ("sans epaisseur"), std::string::npos);
	EXPECT_NE (refusal ([] (PiercedPlate &p) { p.holes[1] = PointedBay (11.0, 1.0, 1.5, 4.0, 3.0, 6); }).find ("baie 2 hors du mur"), std::string::npos);
	EXPECT_NE (refusal ([] (PiercedPlate &p) { p.holes[1] = PointedBay (5.0, 1.0, 1.5, 4.0, 3.0, 6); }).find ("baies 1 et 2 qui se touchent"), std::string::npos);
	EXPECT_NE (refusal ([] (PiercedPlate &p) { p.holes[1] = PointedBay (3.0, 1.5, 0.5, 3.0, 1.0, 6); }).find ("baies 1 et 2 qui se touchent"), std::string::npos);
	EXPECT_NE (refusal ([] (PiercedPlate &p) { std::swap (p.outer[0], p.outer[1]); }).find ("non simple"), std::string::npos);
	EXPECT_NE (refusal ([] (PiercedPlate &p) { p.outer[2] = p.outer[1]; }).find ("confondus"), std::string::npos);
	EXPECT_NE (refusal ([] (PiercedPlate &p) { p.outer.resize (2); }).find ("moins de 3 sommets"), std::string::npos);
	EXPECT_NE (refusal ([] (PiercedPlate &p) { p.outer[2][1] = std::nan (""); }).find ("non fini"), std::string::npos);
	EXPECT_NE (refusal ([] (PiercedPlate &p) { p.inner = {{0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}}; }).find ("nombres de sommets"), std::string::npos);
	EXPECT_NE (refusal ([] (PiercedPlate &p) { p.innerHoles = {p.holes[0]}; }).find ("nombres de baies"), std::string::npos);
	EXPECT_NE (refusal ([] (PiercedPlate &p) { p.inner.assign (p.outer.rbegin (), p.outer.rend ()); }).find ("sens opposes"), std::string::npos);
	EXPECT_NE (refusal ([] (PiercedPlate &p) { p.innerHoles = p.holes; std::reverse (p.innerHoles[1].begin (), p.innerHoles[1].end ()); }).find ("sens opposes"), std::string::npos);
	// La seconde face est controlee comme la premiere.
	EXPECT_NE (refusal ([] (PiercedPlate &p) { p.inner = {{4.0, 0.0}, {12.0, 0.0}, {12.0, 9.0}, {4.0, 9.0}}; }).find ("baie 1 hors du mur"), std::string::npos);
}

// Quadrilatere rentrant en B : la diagonale AC, exterieure, donne un triangle retourne et la meme aire signee que BD.
TEST (TEST_cgarchi_gothic_plate, a_turned_triangle_does_not_cover_the_face)
{
	const std::vector<Point2> dart = {{0.0, 0.0}, {2.0, 1.0}, {4.0, 0.0}, {2.0, 3.0}};
	EXPECT_TRUE (cgarchi::gothic::CoversOnce (dart, {{0, 1, 3}, {1, 2, 3}}, AreaOf (dart)));
	EXPECT_FALSE (cgarchi::gothic::CoversOnce (dart, {{0, 1, 2}, {0, 2, 3}}, AreaOf (dart)));
	EXPECT_FALSE (cgarchi::gothic::CoversOnce (dart, {{0, 1, 3}}, AreaOf (dart)));
}

TEST (TEST_cgarchi_gothic_plate, a_notched_outline_opens_the_foot_of_the_wall)
{
	const std::vector<Point2> notched = NotchedOutline (kWall, {{3.0, 3.0}, {9.0, 3.0}}, 2.0, 3.0, 5);
	EXPECT_EQ (notched.size (), 4u + 2 * (2 * 5 + 3));
	EXPECT_NEAR (AreaOf (notched), AreaOf (kWall) - 2.0 * AreaOf (PointedBay (3.0, 0.0, 2.0, 3.0, 3.0, 5)), 1e-9);
	PiercedPlate plate;
	plate.outer = notched;
	plate.depth1 = 1.0;
	const rc::Piece piece = PieceOf (*PiercedPlateMesh (plate, kSouth, nullptr, nullptr));
	EXPECT_EQ (rc::Defect (piece), "");
	EXPECT_NEAR (rc::Volume (piece), AreaOf (notched), 1e-4);
	EXPECT_NE (RefusalOf ([] { NotchedOutline (kWall, {{3.0, 3.0}, {6.0, 3.0}}, 2.0, 3.0, 5); }).find ("se touchent"), std::string::npos);
	EXPECT_NE (RefusalOf ([] { NotchedOutline (kWall, {{11.0, 3.0}}, 2.0, 3.0, 5); }).find ("hors du mur"), std::string::npos);
	EXPECT_NE (RefusalOf ([] { NotchedOutline ({{0.0, 0.0}, {4.0, 1.0}, {0.0, 4.0}}, {{2.0, 1.0}}, 0.5, 1.0, 3); }).find ("horizontal"), std::string::npos);
}

// L'image n'est ni etiree ni en miroir, et suit le bord courbe d'une facette a l'autre.
TEST (TEST_cgarchi_gothic_plate, the_image_follows_the_curved_edges_without_stretching)
{
	for (const PlatePlace &place : {kSouth, kNorth})
	{
		const PiercedPlate plate = WindowedWall ();
		std::vector<WallFace> roles;
		cgarchi::romanesque::UvMap uv;
		const rc::Piece piece = PieceOf (*PiercedPlateMesh (plate, place, &roles, &uv));
		ASSERT_EQ (uv.ofFace.size (), piece.f.size ());
		struct Seen
		{
			rc::V3 p;
			Point2 uv;
			rc::V3 n;
		};
		std::vector<Seen> seen;
		for (std::size_t f = 0; f < piece.f.size (); ++f)
		{
			const std::array<Point3, 3> p = {piece.v[piece.f[f][0]], piece.v[piece.f[f][1]], piece.v[piece.f[f][2]]};
			const std::array<Point2, 3> q = cgarchi::romanesque::DevelopUv (uv.surfaces.at (uv.ofFace[f]), p);
			for (std::size_t k = 0; k < 3; ++k)
			{
				const std::size_t l = (k + 1) % 3;
				EXPECT_NEAR (std::hypot (q[l][0] - q[k][0], q[l][1] - q[k][1]), rc::Length (rc::Sub (p[l], p[k])), 1e-4) << f;
			}
			// U a droite, V vers le bas : l'aire signee est negative pour un triangle direct vu de dehors.
			EXPECT_LT ((q[1][0] - q[0][0]) * (q[2][1] - q[0][1]) - (q[1][1] - q[0][1]) * (q[2][0] - q[0][0]), 0.0) << f;
			const rc::V3 n = rc::Cross (rc::Sub (p[1], p[0]), rc::Sub (p[2], p[0]));
			const double length = rc::Length (n);
			if (roles[f] == WallFace::Bay)
				for (std::size_t k = 0; k < 3; ++k)
					seen.push_back ({p[k], q[k], {n[0] / length, n[1] / length, n[2] / length}});
		}
		// Deux facettes voisines du meme bord donnent la meme image a leur arete commune, hors de l'appui et du sommet.
		std::size_t shared = 0, torn = 0;
		for (std::size_t i = 0; i < seen.size (); ++i)
			for (std::size_t j = 0; j < i; ++j)
			{
				if (rc::Length (rc::Sub (seen[i].p, seen[j].p)) > 1e-6 || rc::Dot (seen[i].n, seen[j].n) < 0.85)
					continue;
				++shared;
				torn += std::hypot (seen[i].uv[0] - seen[j].uv[0], seen[i].uv[1] - seen[j].uv[1]) > 1e-3 ? 1 : 0;
			}
		EXPECT_GT (shared, 100u);
		EXPECT_EQ (torn, 0u);
	}
}
