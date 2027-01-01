// Mur perce de baies en plein cintre ou en arc brise, droit et courbe (romanesque_wall.h) :
// volume ferme, volume analytique, cotes des baies sur chaque parement, refus.

#include <gtest/gtest.h>

#include <cmath>
#include <functional>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/romanesque_uv.h>
#include <cgarchi/romanesque_wall.h>
#include <cgarchi/shape_grammar_roman.h>

#include "../src/cgmesh/mesh.h"
#include "romanesque_mesh_checks.h"
#include "romanesque_decor_checks.h"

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

// Oculus : trou rond et droit, seul ou parmi d'autres baies, dans un mur droit ou incline.
TEST (TEST_cgarchi_romanesque_wall, an_oculus_is_a_round_hole_right_through_the_wall)
{
	for (const int n : {8, 32, 96})
		for (int content = 0; content < 4; ++content)
		{
			SCOPED_TRACE (std::to_string (n) + " segments, contenu " + std::to_string (content));
			rq::StraightWall wall = Rectangle (8.0, 6.0, 0.9);
			double removed = 0.0;
			if (content & 1)
				wall.bays.push_back (rq::SplayedWindow (1.5, 3.0, 0.25, 1.2, 1.7, 0.3, 0.9, 24));
			if (content & 2)
				wall.door = rq::RecessedPortal (4.5, 0.0, 0.75, 3.0, 2, 0.22, 0.9, 24);
			for (const rq::ArchedBay &bay : wall.bays)
				removed += BayVolume (bay);
			if (wall.door)
				removed += BayVolume (*wall.door);
			const double area = n / 2.0 * 0.4 * 0.4 * std::sin (2.0 * kPi / n);
			wall.oculi = {{4.5, 4.5, 0.4, n}};
			std::vector<rq::WallFace> roles;
			rq::UvMap uv;
			const std::unique_ptr<Mesh> mesh = rq::StraightWallMesh (wall, Place, &roles, &uv);
			const rc::Piece piece = PieceOf (*mesh);
			EXPECT_EQ (rc::Defect (piece), "");
			EXPECT_NEAR (rc::Volume (piece), 8.0 * 6.0 * 0.9 - removed - area * 0.9, 2e-5);

			// Aire percee dans chaque parement : celle du polygone.
			ASSERT_EQ (roles.size (), piece.f.size ());
			ASSERT_EQ (uv.ofFace.size (), piece.f.size ());
			const auto faceArea = [&] (rq::WallFace role) {
				double sum = 0.0;
				for (std::size_t f = 0; f < piece.f.size (); ++f)
					if (roles[f] == role)
						sum += rc::Length (rc::Cross (rc::Sub (piece.v[piece.f[f][1]], piece.v[piece.f[f][0]]), rc::Sub (piece.v[piece.f[f][2]], piece.v[piece.f[f][0]]))) / 2.0;
				return sum;
			};
			rq::StraightWall plain = wall;
			plain.oculi.clear ();
			std::vector<rq::WallFace> plainRoles;
			const rc::Piece full = PieceOf (*rq::StraightWallMesh (plain, Place, &plainRoles));
			double fullOuter = 0.0;
			for (std::size_t f = 0; f < full.f.size (); ++f)
				if (plainRoles[f] == rq::WallFace::Outer)
					fullOuter += rc::Length (rc::Cross (rc::Sub (full.v[full.f[f][1]], full.v[full.f[f][0]]), rc::Sub (full.v[full.f[f][2]], full.v[full.f[f][0]]))) / 2.0;
			EXPECT_NEAR (fullOuter - faceArea (rq::WallFace::Outer), area, 1e-6);

			// La bande : sur le cylindre, image sans etirement, qui se suit d'une facette a l'autre.
			double highest = 0.0;
			for (std::size_t f = 0; f < piece.f.size (); ++f)
			{
				const auto *band = std::get_if<rq::AffineUv> (&uv.surfaces.at (uv.ofFace[f]));
				if (!band)
					continue;
				EXPECT_EQ (roles[f], rq::WallFace::Bay);
				std::array<rq::Point3, 3> corners;
				for (int k = 0; k < 3; ++k)
				{
					const rc::V3 &p = piece.v[piece.f[f][k]];
					corners[k] = p;
					EXPECT_NEAR (std::hypot (p[0] - 4.5, p[2] - 4.5), 0.4, 1e-6);
				}
				const std::array<rq::Point2, 3> image = rq::DevelopUv (*band, corners);
				for (int k = 0; k < 3; ++k)
				{
					const int l = (k + 1) % 3;
					EXPECT_NEAR (std::hypot (image[k][0] - image[l][0], image[k][1] - image[l][1]), rc::Length (rc::Sub (corners[k], corners[l])), 2e-6);
					highest = std::max (highest, std::fabs (image[k][1]));
				}
			}
			EXPECT_NEAR (highest, n * 2.0 * 0.4 * std::sin (kPi / n), 1e-5);
		}
}

// Terminal `mur` : le point le plus haut et le plus bas du jour, et les refus par leur motif.
TEST (TEST_cgarchi_romanesque_wall, the_oculus_of_the_grammar_is_placed_and_refused_by_name)
{
	namespace sg = cgarchi::shape_grammar;
	const auto wall = [] (const std::string &face, const std::string &keys) {
		return rc::ModelOf (sg::LoadRomanGrammar ("grammar essai/v2\nuses roman\naxiom A\nA --> roman.mur(\"" + face + "\", \"enduit\") {\ncontour = polygone u [-3, 3, 3, -3] h [0, 0, 8, 8] m\nposition = 2 m\nepaisseur = 0.5 m\nsegments = 48 1\n" + keys + "}\n", "essai"), {});
	};
	const std::string round = "oculus = polygone u [1] h [6] m\nrayonOculus = 0.5 m\n";
	for (const std::string face : {"ouest", "est", "sud", "nord"})
	{
		const rc::Model m = wall (face, round);
		ASSERT_EQ (m.pieces.size (), 1u);
		EXPECT_EQ (rc::Defect (m.pieces.front ()), "") << face;
		EXPECT_NEAR (rc::Volume (m.pieces.front ()), 0.5 * (48.0 - 24.0 * 0.25 * std::sin (2.0 * kPi / 48.0)), 2e-5) << face;
		const int along = face == "ouest" || face == "est" ? 1 : 0;
		double top = 0.0, side = -9.0;
		for (const rc::V3 &p : m.pieces.front ().v)
			if (p[2] > 0.1 && p[2] < 7.9)
			{
				top = std::max (top, p[2]);
				side = std::max (side, p[along]);
			}
		EXPECT_NEAR (top, 6.5, 1e-6) << face;
		EXPECT_NEAR (side, 1.5, 1e-6) << face;
	}
	EXPECT_EQ (wall ("ouest", round + "nombreOculus = 0 1\n").pieces.front ().f.size (), wall ("ouest", "").pieces.front ().f.size ());
	EXPECT_GT (wall ("ouest", round + "nombreOculus = 1 1\n").pieces.front ().f.size (), wall ("ouest", "").pieces.front ().f.size ());
	const auto refusal = [&] (const std::string &keys) {
		try
		{
			wall ("ouest", keys);
		}
		catch (const std::exception &e)
		{
			return std::string (e.what ());
		}
		return std::string ();
	};
	EXPECT_NE (refusal ("oculus = polygone u [1] h [6] m\n").find ("incomplet"), std::string::npos);
	EXPECT_NE (refusal ("nombreOculus = 1 1\n").find ("sans son oculus"), std::string::npos);
	EXPECT_NE (refusal ("oculus = polygone u [1, 2] h [6, 6] m\nrayonOculus = 0.5 m\n").find ("un seul point"), std::string::npos);
	EXPECT_NE (refusal ("oculus = polygone u [1] h [6] m\nrayonOculus = 0 m\n").find ("rayonOculus"), std::string::npos);
	EXPECT_NE (refusal ("oculus = polygone u [1] h [7.6] m\nrayonOculus = 0.5 m\n").find ("hors du mur"), std::string::npos);
	EXPECT_NE (refusal (round + "arcades = polygone u [0] h [3] m\nlargeurArcade = 1.5 m\nhauteurArcade = 3.2 m\n").find ("se touchent"), std::string::npos);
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

// Arc brise : sommets a la meme distance du centre de leur branche, clef au milieu, de la hauteur d'un cercle ; deux contours
// paralleles sont a la distance voulue, et non homothetiques.
TEST (TEST_cgarchi_romanesque_wall, a_pointed_arch_has_two_centres_and_parallel_outlines)
{
	for (const double b : {0.51, 0.71, 1.0})
		for (const int n : {2, 8, 24, 64})
		{
			SCOPED_TRACE (std::to_string (b) + ", " + std::to_string (n) + " segments");
			const double half = 0.4, offset = half * (2.0 * b - 1.0), widening = 0.28;
			EXPECT_NEAR (rq::ArchRise (half, offset), half * std::sqrt (4.0 * b - 1.0), 1e-12);
			for (const double d : {0.0, widening})
			{
				const double radius = half + d + offset;
				for (int j = 0; j <= n; ++j)
				{
					const rq::Point2 p = rq::ArchPoint (half + d, offset, j, n), image = rq::ArchPoint (half + d, offset, n - j, n);
					EXPECT_NEAR (std::hypot (std::fabs (p[0]) + offset, p[1]), radius, 1e-12);
					EXPECT_TRUE (p[0] == -image[0] && p[1] == image[1]);
				}
				const rq::Point2 key = rq::ArchPoint (half + d, offset, n / 2, n);
				EXPECT_EQ (key[0], 0.0);
				EXPECT_NEAR (key[1], std::sqrt (radius * radius - offset * offset), 1e-12);
				EXPECT_NEAR (rq::ArchPoint (half + d, offset, 0, n)[0], half + d, 1e-12);
			}
			EXPECT_GT (rq::ArchRise (half + widening, offset) - rq::ArchRise (half, offset), widening);
		}
	for (int j = 0; j <= 24; ++j)   // plein cintre : le demi-cercle, exactement
		EXPECT_NEAR (std::hypot (rq::ArchPoint (0.4, 0.0, j, 24)[0], rq::ArchPoint (0.4, 0.0, j, 24)[1]), 0.4, 1e-12);
	EXPECT_EQ (rq::ArchRise (0.4, 0.0), 0.4);
}

// Mur droit et mur courbe perces de baies brisees : fermes, de la hauteur demandee a la clef, et d'un volume moindre de celui des
// baies. Entre deux etages, chaque sommet va en ligne droite : la section est quadratique en w.
TEST (TEST_cgarchi_romanesque_wall, a_wall_pierced_with_pointed_bays_is_closed)
{
	const auto section = [] (const rq::ArchedBay &bay, const rq::BayStage &a, const rq::BayStage &b, double t) {
		std::vector<rq::Point2> c = {{-(a.halfWidth + t * (b.halfWidth - a.halfWidth)), a.sill + t * (b.sill - a.sill)}, {a.halfWidth + t * (b.halfWidth - a.halfWidth), a.sill + t * (b.sill - a.sill)}};
		for (int j = 0; j <= bay.archSegments; ++j)
		{
			const rq::Point2 p = rq::ArchPoint (a.halfWidth, bay.centerOffset, j, bay.archSegments), q = rq::ArchPoint (b.halfWidth, bay.centerOffset, j, bay.archSegments);
			c.push_back ({p[0] + t * (q[0] - p[0]), bay.springing + p[1] + t * (q[1] - p[1])});
		}
		double twice = 0.0;
		for (std::size_t i = 0; i < c.size (); ++i)
			twice += c[i][0] * c[(i + 1) % c.size ()][1] - c[(i + 1) % c.size ()][0] * c[i][1];
		return twice / 2.0;
	};
	const auto volume = [&] (const rq::ArchedBay &bay) {
		double sum = 0.0;
		for (std::size_t s = 0; s + 1 < bay.stages.size (); ++s)
			sum += (bay.stages[s + 1].depth - bay.stages[s].depth) / 6.0 *
			       (section (bay, bay.stages[s], bay.stages[s + 1], 0.0) + 4.0 * section (bay, bay.stages[s], bay.stages[s + 1], 0.5) + section (bay, bay.stages[s], bay.stages[s + 1], 1.0));
		return sum;
	};
	for (const double b : {0.71, 1.0})
		for (const int n : {2, 8, 24, 64})
		{
			SCOPED_TRACE (std::to_string (b) + ", " + std::to_string (n) + " segments");
			const double w = 2.0 * b - 1.0;
			rq::StraightWall wall = Rectangle (8.0, 6.0, 0.9);
			wall.bays.push_back (rq::SplayedWindow (1.5, 3.0, 0.25, 1.2, 1.7, 0.3, 0.9, n, 0.25 * w));
			wall.bays.push_back (rq::StraightBay (4.0, 4.0, 0.4, 1.6, 0.9, n, 0.4 * w));
			wall.door = rq::RecessedPortal (4.5, 0.0, 0.75, 3.0, 2, 0.22, 0.9, n, 0.75 * w);
			EXPECT_NEAR (wall.bays[0].springing + rq::ArchRise (0.25, 0.25 * w), 4.2, 1e-12);
			EXPECT_NEAR (wall.door->springing + rq::ArchRise (0.75, 0.75 * w), 3.0, 1e-12);
			const rc::Piece piece = PieceOf (*rq::StraightWallMesh (wall, Place));
			EXPECT_EQ (rc::Defect (piece), "");
			// Les faces d'un ebrasement, gauches, sont coupees en triangles : moins de 0,1 l.
			EXPECT_NEAR (rc::Volume (piece), 8.0 * 6.0 * 0.9 - volume (wall.bays[0]) - volume (wall.bays[1]) - volume (*wall.door), n == 2 ? 2e-3 : 1e-4);

			rq::ApseWall apse;
			apse.innerRadius = 2.25;
			apse.outerRadius = 3.15;
			apse.top = 3.6;
			for (const double axis : {-0.8, 0.0, 0.8})
				apse.bays.push_back (rq::SplayedWindow (axis, 1.9, 0.25, 1.2, 1.7, 0.3, apse.outerRadius - apse.innerRadius, n, 0.25 * w));
			const rc::Piece curved = PieceOf (*rq::ApseWallMesh (apse));
			EXPECT_EQ (rc::Defect (curved), "");
			EXPECT_LT (rc::Volume (curved), rc::Volume (PieceOf (*rq::ApseWallMesh ([&] { rq::ApseWall solid = apse; solid.bays.clear (); return solid; }()))) - 3.0 * 0.9 * 0.5 * 0.9);
		}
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

// Centre hors de l'axe : le meme mur, translate, au bit pres de la position simple precision.
TEST (TEST_cgarchi_romanesque_wall, an_apse_wall_may_stand_off_the_axis)
{
	rq::ApseWall wall;
	wall.innerRadius = 1.2;
	wall.outerRadius = 2.2;
	wall.top = 6.6;
	wall.centerX = 12.5;
	wall.segments = 96;
	wall.bays.push_back (rq::SplayedWindow (0.3, 3.3, 0.4, 2.4, 1.7, 0.3, wall.outerRadius - wall.innerRadius, 24));
	const rc::Piece centred = PieceOf (*rq::ApseWallMesh (wall));
	for (const double y : {-5.05, 5.05})
	{
		wall.centerY = y;
		const rc::Piece moved = PieceOf (*rq::ApseWallMesh (wall));
		EXPECT_EQ (rc::Defect (moved), "");
		ASSERT_EQ (moved.v.size (), centred.v.size ());
		EXPECT_EQ (moved.f, centred.f);
		for (std::size_t i = 0; i < moved.v.size (); ++i)
		{
			EXPECT_NEAR (moved.v[i][0], centred.v[i][0], 1e-6);
			EXPECT_NEAR (moved.v[i][1], centred.v[i][1] + y, 1e-6);
			EXPECT_NEAR (moved.v[i][2], centred.v[i][2], 1e-6);
		}
	}
	wall.centerY = std::nan ("");
	EXPECT_ANY_THROW (rq::ApseWallMesh (wall));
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

	const auto round = [] (double axis, double level, double radius, int segments) { return rq::Oculus {axis, level, radius, segments}; };
	EXPECT_EQ (wallWith ([&] (rq::StraightWall &w) { w.oculi = {round (2.0, 5.0, 0.5, 32)}; }), "");
	EXPECT_NE (wallWith ([&] (rq::StraightWall &w) { w.oculi = {round (2.0, 5.6, 0.5, 32)}; }).find ("hors du mur"), std::string::npos);
	EXPECT_NE (wallWith ([&] (rq::StraightWall &w) {
		           w.bays = {window (2.0, 3.0, 1.0)};
		           w.oculi = {round (2.0, 4.6, 0.5, 32)};
	           }).find ("se touchent"), std::string::npos);
	EXPECT_NE (wallWith ([&] (rq::StraightWall &w) { w.oculi = {round (2.0, 5.0, 0.0, 32)}; }).find ("oculus mal defini"), std::string::npos);
	EXPECT_NE (wallWith ([&] (rq::StraightWall &w) { w.oculi = {round (2.0, 5.0, 0.5, 30)}; }).find ("multiple de 4"), std::string::npos);

	// Arc brise : clef plus haute que la demi-largeur, ecart et nombre de segments refuses par leur nom.
	EXPECT_EQ (wallWith ([] (rq::StraightWall &w) { w.bays = {rq::StraightBay (2.0, 3.0, 0.5, 0.87, 0.9, 12, 0.5)}; }), "");
	EXPECT_NE (wallWith ([] (rq::StraightWall &w) { w.bays = {rq::StraightBay (2.0, 3.0, 0.5, 0.86, 0.9, 12, 0.5)}; }).find ("plus large que haute"), std::string::npos);
	EXPECT_NE (wallWith ([] (rq::StraightWall &w) { w.bays = {rq::StraightBay (2.0, 3.0, 0.5, 1.2, 0.9, 13, 0.5)}; }).find ("nombre impair de segments"), std::string::npos);
	EXPECT_EQ (wallWith ([] (rq::StraightWall &w) { w.bays = {rq::StraightBay (2.0, 3.0, 0.5, 1.2, 0.9, 13)}; }), "");
	for (const double offset : {-0.1, std::nan ("")})
		EXPECT_NE (wallWith ([=] (rq::StraightWall &w) {
			           w.bays = {rq::StraightBay (2.0, 3.0, 0.5, 1.2, 0.9, 12)};
			           w.bays[0].centerOffset = offset;
		           }).find ("ecart des centres"), std::string::npos);

	const auto apseWith = [&] (double axis0, double axis1, double sill, double offset = 0.0) {
		return RefusalOf ([&] {
			rq::ApseWall wall;
			wall.innerRadius = 2.25;
			wall.outerRadius = 3.15;
			wall.top = 3.6;
			for (const double axis : {axis0, axis1})
				wall.bays.push_back (rq::SplayedWindow (axis, sill, 0.25, 1.2, 1.7, 0.3, wall.outerRadius - wall.innerRadius, 12, offset));
			rq::ApseWallMesh (wall);
		});
	};
	EXPECT_EQ (apseWith (-0.5, 0.5, 1.5), "");
	EXPECT_NE (apseWith (-0.1, 0.1, 1.5).find ("se touchent"), std::string::npos);
	EXPECT_NE (apseWith (0.0, 1.5, 1.5).find ("en sortent"), std::string::npos);
	EXPECT_NE (apseWith (-0.5, 0.5, 2.3).find ("plus haute"), std::string::npos);
	EXPECT_NE (apseWith (-0.5, 0.5, 0.1).find ("plus haute"), std::string::npos);
	// Arc brise en tiers-point : clef interieure a 1,394 m de l'appui, et non a 1,192 m, naissance et demi-largeur.
	EXPECT_EQ (apseWith (-0.5, 0.5, 2.15, 0.25), "");
	EXPECT_NE (apseWith (-0.5, 0.5, 2.3, 0.25).find ("plus haute"), std::string::npos);
}
