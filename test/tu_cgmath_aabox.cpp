#include <gtest/gtest.h>

#include "../src/cgmath/aabox.h"
#include "../src/cgmath/geometry.h"

TEST(TEST_cgmath_aabox, contains_point)
{
    // context
    Vector3 min(0.f, 0.f, 0.f);
    Vector3 max(1.f, 1.f, 1.f);
    AABox aab(min, max);

    // action 1
    bool bIsInside = aab.contains(.1f, .2f, .3f);

    // expectations
    EXPECT_TRUE(bIsInside);

    // action 1
    bIsInside = aab.contains(.1f, -.2f, .3f);

    // expectations
    EXPECT_FALSE(bIsInside);
}

TEST(TEST_cgmath_aabox, contains_triangle)
{
    // context
    Vector3 min(0.f, 0.f, 0.f);
    Vector3 max(1.f, 1.f, 1.f);
    AABox aab(min, max);

    Triangle tri;
    tri.SetVertex(0, .1f, .1f, .1f);
    tri.SetVertex(1, .1f, .2f, .8f);
    tri.SetVertex(2, .2f, .3f, .4f);

    // action
    bool bIsInside = aab.contains(tri);

    // expectations
    EXPECT_TRUE(bIsInside);
}

TEST(TEST_cgmath_aabox, a_default_box_is_empty)
{
    const AABox aab;
    Triangle tri;
    tri.Init(-1.f, -1.f, 0.f, 1.f, -1.f, 0.f, 0.f, 1.f, 0.f);

    EXPECT_TRUE(aab.empty());
    EXPECT_FALSE(aab.contains(0.f, 0.f, 0.f));
    EXPECT_FALSE(aab.intersection(Ray(0.f, 0.f, -5.f, 0.f, 0.f, 1.f), 0.f, 100.f));
    EXPECT_FALSE(aab.intersection(tri));
}

TEST(TEST_cgmath_aabox, a_default_box_grows_to_the_added_vertices_only)
{
    AABox aab;
    aab.AddVertex(2.f, 3.f, 4.f);
    aab.AddVertex(5.f, 1.f, 6.f);

    EXPECT_FALSE(aab.empty());
    EXPECT_EQ(aab.parameters[0], Vector3(2.f, 1.f, 4.f));
    EXPECT_EQ(aab.parameters[1], Vector3(5.f, 3.f, 6.f));
}
