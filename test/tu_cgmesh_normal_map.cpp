#include <gtest/gtest.h>

#include "../src/cgmesh/normal_map.h"

#include <cmath>
#include <limits>
#include <vector>

namespace {

using Texel = std::vector<int>;

Texel at (const Img& n, unsigned int x, unsigned int y)
{
	const unsigned char* p = n.data () + 4 * (y * n.width () + x);
	return { p[0], p[1], p[2], p[3] };
}

// Hauteur 0,5 x : pente 0,5, normale (-0,5 ; 0 ; 1) / 1,1180. Octets : 127,5 (1 + c).
const Texel kLeansLeft = { 70, 128, 242, 255 }, kLeansRight = { 185, 128, 242, 255 },
            kLeansDown = { 128, 70, 242, 255 }, kFlatTexel = { 128, 128, 255, 255 };

std::vector<float> ramp (unsigned int w, unsigned int h, float perColumn, float perRow)
{
	std::vector<float> out;
	for (unsigned int y = 0; y < h; ++y)
		for (unsigned int x = 0; x < w; ++x)
			out.push_back (perColumn * (float)x + perRow * (float)y);
	return out;
}

NormalMapOptions clamped ()
{
	NormalMapOptions o;
	o.repeat[0] = o.repeat[1] = false;
	return o;
}

} // namespace

TEST (TEST_cgmesh_normal_map, a_flat_field_points_straight_up)
{
	const auto n = normalMapFromHeights (std::vector<float> (12, 0.7f), 4, 3);
	ASSERT_NE (n, nullptr);
	ASSERT_EQ (n->width (), 4u);
	ASSERT_EQ (n->height (), 3u);
	for (unsigned int y = 0; y < 3; ++y)
		for (unsigned int x = 0; x < 4; ++x)
			EXPECT_EQ (at (*n, x, y), kFlatTexel);
}

// La normale s'ecarte du cote HAUT : rouge sous 128 si la hauteur croit a droite.
TEST (TEST_cgmesh_normal_map, red_follows_the_slope_to_the_right)
{
	const auto n = normalMapFromHeights (ramp (5, 3, 0.5f, 0.f), 5, 3, clamped ());
	ASSERT_NE (n, nullptr);
	for (unsigned int x = 0; x < 5; ++x)
		EXPECT_EQ (at (*n, x, 1), kLeansLeft) << "bords compris, mesures d'un cote, x = " << x;
}

// Y monte dans l'image : hauteur croissante vers le HAUT, vert sous 128.
TEST (TEST_cgmesh_normal_map, green_follows_the_slope_to_the_top)
{
	const auto n = normalMapFromHeights (ramp (3, 5, 0.f, -0.5f), 3, 5, clamped ());
	ASSERT_NE (n, nullptr);
	for (unsigned int y = 0; y < 5; ++y)
		EXPECT_EQ (at (*n, 1, y), kLeansDown) << y;
}

TEST (TEST_cgmesh_normal_map, the_seam_wraps_on_the_repeated_axis_only)
{
	// 0 0,5 1 1,5 repete : au bord, (0,5 - 1,5) / 2 = -0,5.
	NormalMapOptions o = clamped ();
	o.repeat[0] = true;
	auto n = normalMapFromHeights (ramp (4, 4, 0.5f, 0.f), 4, 4, o);
	EXPECT_EQ (at (*n, 0, 0), kLeansRight);
	EXPECT_EQ (at (*n, 3, 0), kLeansRight);
	EXPECT_EQ (at (*n, 1, 0), kLeansLeft);

	n = normalMapFromHeights (ramp (4, 4, 0.f, -0.5f), 4, 4, o);
	EXPECT_EQ (at (*n, 0, 0), kLeansDown);
	EXPECT_EQ (at (*n, 0, 3), kLeansDown);
}

TEST (TEST_cgmesh_normal_map, the_slope_matrix_scales_and_mixes_the_axes)
{
	NormalMapOptions o = clamped ();
	o.slope[0][0] = 0.0;
	o.slope[1][0] = 1.0;    // la montee vers la droite devient une montee vers le haut
	EXPECT_EQ (at (*normalMapFromHeights (ramp (3, 3, 0.5f, 0.f), 3, 3, o), 1, 1), kLeansDown);
	o = clamped ();
	o.slope[0][0] = 0.5;
	EXPECT_EQ (at (*normalMapFromHeights (ramp (3, 3, 1.f, 0.f), 3, 3, o), 1, 1), kLeansLeft);
}

// Une pente residuelle, de l'un ou l'autre signe, reste a plat : 127,5 est le point de
// bascule de l'arrondi.
TEST (TEST_cgmesh_normal_map, a_residual_slope_stays_flat)
{
	for (const float h : { 1e-12f, -1e-12f, 1e-16f, -1e-16f })
		EXPECT_EQ (at (*normalMapFromHeights (ramp (3, 3, h, h), 3, 3, clamped ()), 1, 1), kFlatTexel) << h;
}

TEST (TEST_cgmesh_normal_map, degenerate_inputs_stay_defined)
{
	EXPECT_EQ (normalMapFromHeights ({}, 0, 0), nullptr);
	EXPECT_EQ (normalMapFromHeights ({ 1.f, 2.f }, 3, 1), nullptr);
	EXPECT_EQ (at (*normalMapFromHeights ({ 5.f }, 1, 1), 0, 0), kFlatTexel);

	const float nan = std::numeric_limits<float>::quiet_NaN (), big = std::numeric_limits<float>::max ();
	EXPECT_EQ (at (*normalMapFromHeights ({ nan, nan, nan }, 3, 1), 1, 0), kFlatTexel);
	NormalMapOptions o;
	o.slope[0][0] = std::numeric_limits<double>::max ();
	EXPECT_EQ (at (*normalMapFromHeights ({ -big, 0.f, big }, 3, 1, o), 1, 0), kFlatTexel);
}
