// Supports gothiques : gothic_support.h, et renfoncements de gothic_plate.h.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/gothic_plate.h>
#include <cgarchi/gothic_support.h>

#include "mesh.h"
#include "romanesque_mesh_checks.h"

namespace
{

using namespace cgarchi::gothic;
using cgarchi::romanesque::WallFace;
namespace rc = romanesque_checks;

rc::Piece PieceOf (const Solid &s)
{
	return {"support", s.points, s.triangles};
}

rc::Piece PieceOf (const Mesh &mesh)
{
	std::vector<unsigned> faces;
	for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
		for (unsigned k = 0; k < 3; ++k)
			faces.push_back (static_cast<unsigned> (mesh.GetFaceVertex (f, k)));
	return rc::PieceOf ("dalle", mesh.GetVertices (), 0, mesh.GetNVertices (), faces, 0, mesh.GetNFaces ());
}

PierSettings Pier (double west = 9.0, double east = 9.0)
{
	PierSettings p;
	p.x = 6.0;
	p.y = -6.0;
	p.core = 0.6;
	p.column = 0.204;
	p.half = 0.93;
	p.west = west;
	p.east = east;
	p.ground = -0.1;
	p.socle = 0.65;
	p.slope = 0.8;
	p.plinth = 1.0;
	p.socleOffset = 0.19;
	p.plinthOffset = 0.14;
	p.base = 1.15;
	p.spread = 0.12;
	p.bell = 5.82;
	p.abacus = 6.62;
	p.springing = 6.96;
	p.abacusHalf = 1.06;
	p.chamfer = 0.08;
	return p;
}

double Extreme (const rc::Piece &p, std::size_t axis, double sign)
{
	double best = -1e9;
	for (const rc::V3 &v : p.v)
		best = std::max (best, sign * v[axis]);
	return sign * best;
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

TEST (TEST_cgarchi_gothic_support, a_compound_pier_has_its_overall_size_and_its_four_columns)
{
	const std::vector<Solid> solids = CompoundPier (Pier ());
	ASSERT_EQ (solids.size (), 7u);
	for (const Solid &s : solids)
		EXPECT_EQ (rc::Defect (PieceOf (s)), "");
	EXPECT_EQ (solids[1].points.size (), 4u * kPierSides + 2);
	EXPECT_EQ (solids[2].points.size (), 4u * kColumnSides + 2);
	// Colonnes aux quatre points cardinaux, hors tout 1,86 m a mi-hauteur.
	const auto reach = [&] (std::size_t i, std::size_t axis, double sign) {
		double best = -1e9;
		for (const Point3 &p : solids[i].points)
			if (p[2] > 1.1 && p[2] < 6.0)
				best = std::max (best, sign * (p[axis] - (axis == 0 ? 6.0 : -6.0)));
		return best;
	};
	EXPECT_NEAR (reach (2, 0, 1.0), 0.93, 1e-9);
	EXPECT_NEAR (reach (3, 1, 1.0), 0.93, 1e-9);
	EXPECT_NEAR (reach (4, 0, -1.0), 0.93, 1e-9);
	EXPECT_NEAR (reach (5, 1, -1.0), 0.93, 1e-9);
	// Tailloir carre, dessus a la naissance.
	const rc::Piece abacus = PieceOf (solids[6]);
	EXPECT_NEAR (Extreme (abacus, 0, 1.0) - Extreme (abacus, 0, -1.0), 2.12, 1e-9);
	EXPECT_NEAR (Extreme (abacus, 1, 1.0) - Extreme (abacus, 1, -1.0), 2.12, 1e-9);
	EXPECT_EQ (Extreme (abacus, 2, 1.0), 6.96);
	// Base octogonale : aire 8 (racine de 2 - 1) a^2, volume de 0,75 m de socle au moins.
	EXPECT_GT (rc::Volume (PieceOf (solids[0])), 8.0 * (std::sqrt (2.0) - 1.0) * 1.12 * 1.12 * 0.75);
}

TEST (TEST_cgarchi_gothic_support, a_half_pier_stays_within_its_cuts)
{
	const double whole = [] {
		double sum = 0.0;
		for (const Solid &s : CompoundPier (Pier ()))
			sum += rc::Volume (PieceOf (s));
		return sum;
	}();
	for (const double cut : {0.02, 0.1, 0.25, 0.46, 0.52, 0.7, 0.95, 1.05})
		for (const bool west : {true, false})
		{
			const std::vector<Solid> solids = CompoundPier (west ? Pier (cut, 9.0) : Pier (9.0, cut));
			EXPECT_EQ (solids.size (), cut < 0.726 ? 6u : 7u) << cut;
			double sum = 0.0;
			for (const Solid &s : solids)
			{
				const rc::Piece p = PieceOf (s);
				EXPECT_EQ (rc::Defect (p), "") << cut << " " << west;
				EXPECT_LE (west ? 6.0 - Extreme (p, 0, -1.0) : Extreme (p, 0, 1.0) - 6.0, cut + 1e-9) << cut << " " << west;
				sum += rc::Volume (p);
			}
			EXPECT_LT (sum, whole);
		}
	// Le tailloir et la corbeille gardent leurs coins au bord de la coupe.
	const std::vector<Solid> east = CompoundPier (Pier (9.0, 0.46));
	const auto corner = [] (const Solid &s, double x, double half) {
		return std::any_of (s.points.begin (), s.points.end (), [half, x] (const Point3 &p) { return std::hypot (p[0] - x, p[1] + 6.0 - half) < 1e-9; });
	};
	EXPECT_TRUE (corner (east.back (), 6.46, 1.06));
	EXPECT_TRUE (corner (east[1], 6.455, 1.06 - 0.08 - 0.02));   // en retrait : pas de plan commun
}

TEST (TEST_cgarchi_gothic_support, shafts_and_tables_are_closed)
{
	const Solid shaft = Shaft (1.0, 2.0, {{0.15, 0.0}, {0.11, 0.2}, {0.11, 5.0}, {0.14, 5.3}});
	EXPECT_EQ (rc::Defect (PieceOf (shaft)), "");
	EXPECT_EQ (shaft.points.size (), 4u * kShaftSides + 2);
	const Solid table = Table (0.45, 0.4, {{1.0, 0.0}, {1.1, 0.1}, {1.1, 0.2}});
	EXPECT_EQ (rc::Defect (PieceOf (table)), "");
	EXPECT_NEAR (rc::Volume (PieceOf (table)), 0.8 * (0.6 * 0.1 + 0.65 * 0.1), 1e-12);
}

TEST (TEST_cgarchi_gothic_support, impossible_supports_are_refused)
{
	const auto pier = [] (const std::function<void (PierSettings &)> &change) {
		PierSettings p = Pier ();
		change (p);
		return RefusalOf ([&] { CompoundPier (p); });
	};
	EXPECT_EQ (pier ([] (PierSettings &) {}), "");
	EXPECT_NE (pier ([] (PierSettings &p) { p.core = 0.0; }).find ("nulle"), std::string::npos);
	EXPECT_NE (pier ([] (PierSettings &p) { p.west = std::numeric_limits<double>::quiet_NaN (); }).find ("non finie"), std::string::npos);
	EXPECT_NE (pier ([] (PierSettings &p) { p.east = 0.01; }).find ("trop pres"), std::string::npos);
	EXPECT_NE (pier ([] (PierSettings &p) { p.bell = 1.0; }).find ("ne montent pas"), std::string::npos);
	EXPECT_NE (pier ([] (PierSettings &p) { p.half = 0.6; }).find ("dans le noyau"), std::string::npos);
	EXPECT_NE (pier ([] (PierSettings &p) { p.abacusHalf = 0.95; }).find ("ne s'evase pas"), std::string::npos);
	EXPECT_NE (RefusalOf ([] { Shaft (0.0, 0.0, {{0.1, 0.0}}); }), "");
	EXPECT_NE (RefusalOf ([] { Shaft (0.0, 0.0, {{0.1, 1.0}, {0.1, 1.0}}); }), "");
	EXPECT_NE (RefusalOf ([] { Table (0.5, 0.4, {{0.4, 0.0}, {1.0, 1.0}}); }), "");
}

TEST (TEST_cgarchi_gothic_plate, a_recess_removes_its_volume_from_the_inner_face)
{
	PiercedPlate plate;
	plate.outer = {{0.0, 0.0}, {12.0, 0.0}, {12.0, 9.0}, {0.0, 9.0}};
	plate.holes = {PointedBay (3.0, 1.0, 1.0, 4.0, 2.0, 6)};
	plate.depth1 = 1.0;
	const PlatePlace south = [] (double u, double z, double w) { return Point3 {u, w, z}; }, north = [] (double u, double z, double w) { return Point3 {u, -w, z}; };
	for (const PlatePlace &place : {south, north})
	{
		PiercedPlate hollow = plate;
		hollow.recesses = {{{6.0, 1.0}, {8.0, 1.0}, {8.0, 4.0}, {6.0, 4.0}}, PointedBay (10.0, 1.0, 1.0, 4.0, 2.0, 6)};
		hollow.recessDepth = 0.45;
		std::vector<WallFace> roles;
		const rc::Piece solid = PieceOf (*PiercedPlateMesh (plate, place, nullptr, nullptr)), carved = PieceOf (*PiercedPlateMesh (hollow, place, &roles, nullptr));
		ASSERT_EQ (rc::Defect (carved), "");
		ASSERT_EQ (roles.size (), carved.f.size ());
		double bay = 0.0;
		const std::vector<Point2> &loop = hollow.recesses[1];
		for (std::size_t i = 0; i < loop.size (); ++i)
			bay += (loop[i][0] * loop[(i + 1) % loop.size ()][1] - loop[(i + 1) % loop.size ()][0] * loop[i][1]) / 2.0;
		EXPECT_NEAR (rc::Volume (solid) - rc::Volume (carved), 0.45 * (6.0 + bay), 1e-4);
		// Le fond est a 0,45 m de la face interieure, en parement ; les bords sont ceux d'une baie.
		std::size_t floors = 0, edges = 0;
		for (std::size_t f = 0; f < carved.f.size (); ++f)
		{
			double low = 1e9, high = -1e9;
			for (const unsigned v : carved.f[f])
			{
				low = std::min (low, std::fabs (carved.v[v][1]));
				high = std::max (high, std::fabs (carved.v[v][1]));
			}
			if (high - low < 1e-6 && std::fabs (low - 0.55) < 1e-6)
			{
				++floors;
				EXPECT_EQ (roles[f], WallFace::Inner);
			}
			else if (std::fabs (low - 0.55) < 1e-6)
			{
				++edges;
				EXPECT_EQ (roles[f], WallFace::Bay);
			}
		}
		EXPECT_EQ (floors, 2u + loop.size () - 2);
		EXPECT_EQ (edges, 2 * (4 + loop.size ()));
	}
	const auto refusal = [&] (const std::vector<Point2> &recess, double depth) {
		PiercedPlate p = plate;
		p.recesses = {recess};
		p.recessDepth = depth;
		return RefusalOf ([&] { PiercedPlateMesh (p, south, nullptr, nullptr); });
	};
	const std::vector<Point2> clear = {{6.0, 1.0}, {8.0, 1.0}, {8.0, 4.0}, {6.0, 4.0}}, crossing = {{3.5, 1.0}, {8.0, 1.0}, {8.0, 4.0}, {3.5, 4.0}};
	EXPECT_EQ (refusal (clear, 0.45), "");
	EXPECT_NE (refusal (clear, 1.0).find ("traverse"), std::string::npos);
	EXPECT_NE (refusal (clear, 0.0).find ("nul"), std::string::npos);
	EXPECT_NE (refusal (crossing, 0.45).find ("se touchent"), std::string::npos);
}
