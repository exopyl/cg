#include <gtest/gtest.h>
#include <math.h>
#include <string.h>

#include "../src/cgmath/quadric.h"

TEST(TEST_cgmath_quadric, Zero)
{
	// context & action
	quadric_t q;
	quadric_zero(q);

	// expectations
	for (int i = 0; i < 10; i++)
		EXPECT_DOUBLE_EQ(q[i], 0.0);
}

TEST(TEST_cgmath_quadric, Copy)
{
	// context
	quadric_t src;
	for (int i = 0; i < 10; i++)
		src[i] = (double)(i + 1);

	// action
	quadric_t dst;
	quadric_copy(dst, src);

	// expectations
	for (int i = 0; i < 10; i++)
		EXPECT_DOUBLE_EQ(dst[i], src[i]);
}

TEST(TEST_cgmath_quadric, Add)
{
	// context
	quadric_t q1, q2, qr;
	for (int i = 0; i < 10; i++)
	{
		q1[i] = (double)i;
		q2[i] = (double)(i * 2);
	}

	// action
	quadric_add(qr, q1, q2);

	// expectations
	for (int i = 0; i < 10; i++)
		EXPECT_DOUBLE_EQ(qr[i], (double)(i * 3));
}

TEST(TEST_cgmath_quadric, Scale)
{
	// context
	quadric_t q, qr;
	for (int i = 0; i < 10; i++)
		q[i] = (double)(i + 1);

	// action
	quadric_scale(qr, q, 2.f);

	// expectations
	for (int i = 0; i < 10; i++)
		EXPECT_DOUBLE_EQ(qr[i], (double)((i + 1) * 2));
}

TEST(TEST_cgmath_quadric, ScaleZero)
{
	// context
	quadric_t q, qr;
	for (int i = 0; i < 10; i++)
		q[i] = (double)(i + 1);

	// action
	quadric_scale(qr, q, 0.f);

	// expectations
	for (int i = 0; i < 10; i++)
		EXPECT_DOUBLE_EQ(qr[i], 0.0);
}

TEST(TEST_cgmath_quadric, PlaneQuadric)
{
	// context - plane equation (1, 0, 0, 0) => normal along x
	plane_t plane = {1.f, 0.f, 0.f, 0.f};

	// action
	quadric_t q;
	plane_quadric(plane, q);

	// expectations - only q[0] should be 1, rest 0
	EXPECT_DOUBLE_EQ(q[0], 1.0);
	EXPECT_DOUBLE_EQ(q[1], 0.0);
	EXPECT_DOUBLE_EQ(q[2], 0.0);
	EXPECT_DOUBLE_EQ(q[3], 0.0);
}

TEST(TEST_cgmath_quadric, PlaneQuadricGeneral)
{
	// context - plane (1, 2, 3, 4)
	plane_t plane = {1.f, 2.f, 3.f, 4.f};

	// action
	quadric_t q;
	plane_quadric(plane, q);

	// expectations
	EXPECT_DOUBLE_EQ(q[0], 1.0);   // 1*1
	EXPECT_DOUBLE_EQ(q[1], 4.0);   // 2*2
	EXPECT_DOUBLE_EQ(q[2], 9.0);   // 3*3
	EXPECT_DOUBLE_EQ(q[3], 16.0);  // 4*4
	EXPECT_DOUBLE_EQ(q[4], 2.0);   // 1*2
	EXPECT_DOUBLE_EQ(q[5], 6.0);   // 2*3
	EXPECT_DOUBLE_EQ(q[6], 12.0);  // 3*4
	EXPECT_DOUBLE_EQ(q[7], 3.0);   // 1*3
	EXPECT_DOUBLE_EQ(q[8], 8.0);   // 2*4
	EXPECT_DOUBLE_EQ(q[9], 4.0);   // 1*4
}

TEST(TEST_cgmath_quadric, EvalAtOrigin)
{
	// context - quadric from plane (0, 0, 1, -5) evaluated at origin
	plane_t plane = {0.f, 0.f, 1.f, -5.f};
	quadric_t q;
	plane_quadric(plane, q);
	Vector3f v = {0.f, 0.f, 0.f};

	// action
	double val = quadric_eval(q, v);

	// expectations - should be d^2 = 25
	EXPECT_NEAR(val, 25.0, 1e-6);
}

TEST(TEST_cgmath_quadric, EvalOnPlane)
{
	// context - quadric from plane z=0 evaluated at point on plane
	plane_t plane = {0.f, 0.f, 1.f, 0.f};
	quadric_t q;
	plane_quadric(plane, q);
	Vector3f v = {3.f, 4.f, 0.f};

	// action
	double val = quadric_eval(q, v);

	// expectations - point is on plane, distance should be 0
	EXPECT_NEAR(val, 0.0, 1e-6);
}

TEST(TEST_cgmath_quadric, MinimizeSingular)
{
	// context - zero quadric => singular matrix
	quadric_t q;
	quadric_zero(q);
	Vector3f vnew;
	float error;

	// action
	int res = quadric_minimize(q, vnew, &error);

	// expectations
	EXPECT_EQ(res, -1);
}

// The error metric of a vertex taken on its own plane is null, whatever the
// distance of the triangle to the origin.
TEST(TEST_cgmath_quadric, EvalOnPlaneFarFromOrigin)
{
	const Vector3f v0 = {1000.3f, 1000.1f, 999.7f};
	const Vector3f v1 = {1001.1f, 1000.4f, 1000.2f};
	const Vector3f v2 = {1000.6f, 1001.3f, 1000.9f};
	plane_t plane;
	plane_init(plane, v0, v1, v2);
	quadric_t q;
	plane_quadric(plane, q);

	// The plane itself is rounded to float: 1000 * FLT_EPSILON ~ 1e-4 off.
	EXPECT_NEAR(quadric_eval(q, v0), 0.0, 1e-7);
	EXPECT_NEAR(quadric_eval(q, v1), 0.0, 1e-7);
	EXPECT_NEAR(quadric_eval(q, v2), 0.0, 1e-7);
}

TEST(TEST_cgmath_quadric, Minimize2Fallback)
{
	// context - a single plane z=0 has no free optimum. It cuts the edge at a
	// quarter: neither an end point nor the midpoint can pass for the optimum.
	plane_t plane = {0.f, 0.f, 1.f, 0.f};
	quadric_t q;
	plane_quadric(plane, q);
	Vector3f v0 = {0.f, 0.f, 3.f};
	Vector3f v1 = {4.f, 0.f, -1.f};
	Vector3f vnew;
	float error;

	// action
	int res = quadric_minimize2(q, vnew, &error, v0, v1);

	// expectations
	EXPECT_EQ(res, 0);
	EXPECT_NEAR(vnew[0], 3.f, 1e-6f);
	EXPECT_NEAR(vnew[1], 0.f, 1e-6f);
	EXPECT_NEAR(vnew[2], 0.f, 1e-6f);
	EXPECT_NEAR(error, 0.f, 1e-6f);
}

TEST(TEST_cgmath_quadric, MinimizeThreePlanes)
{
	// context - three orthogonal planes
	quadric_t q1, q2, q3, qtotal, qtmp;
	plane_t p1 = {1.f, 0.f, 0.f, -1.f};
	plane_t p2 = {0.f, 1.f, 0.f, -2.f};
	plane_t p3 = {0.f, 0.f, 1.f, -3.f};
	plane_quadric(p1, q1);
	plane_quadric(p2, q2);
	plane_quadric(p3, q3);
	quadric_add(qtmp, q1, q2);
	quadric_add(qtotal, qtmp, q3);

	Vector3f vnew;
	float error;

	// action
	int res = quadric_minimize(qtotal, vnew, &error);

	// expectations - optimal point is intersection (1, 2, 3)
	EXPECT_EQ(res, 0);
	EXPECT_NEAR(vnew[0], 1.f, 1e-6f);
	EXPECT_NEAR(vnew[1], 2.f, 1e-6f);
	EXPECT_NEAR(vnew[2], 3.f, 1e-6f);
	EXPECT_NEAR(error, 0.f, 1e-6f);
}

// The plane x = length/4 cuts the edge at a quarter of its length: the result
// must not depend on the scale of the mesh.
TEST(TEST_cgmath_quadric, MinimizeEdge)
{
	for (float length : {1e4f, 1.f, 1e-4f, 1e-8f})
	{
		plane_t plane = {1.f, 0.f, 0.f, -0.25f * length};
		quadric_t q;
		plane_quadric(plane, q);
		Vector3f v0 = {0.f, 0.f, 0.f};
		Vector3f v1 = {length, length, 0.f};
		Vector3f vnew;
		float error;

		ASSERT_EQ(quadric_minimize_edge(q, vnew, &error, v0, v1), 0) << "length " << length;
		EXPECT_NEAR(vnew[0] / length, 0.25f, 1e-6f) << "length " << length;
		EXPECT_NEAR(vnew[1] / length, 0.25f, 1e-6f) << "length " << length;
	}
}

// Every point of an edge lying in the plane is as good as another: there is no
// optimum to find.
TEST(TEST_cgmath_quadric, MinimizeEdgeRejectsAnEdgeParallelToThePlane)
{
	plane_t plane = {0.f, 0.f, 1.f, -2.f};
	quadric_t q;
	plane_quadric(plane, q);
	Vector3f vnew;
	float error;

	EXPECT_EQ(quadric_minimize_edge(q, vnew, &error, {0.f, 0.f, 1.f}, {1e4f, 1.f, 1.f}), -1);
	EXPECT_EQ(quadric_minimize_edge(q, vnew, &error, {1.f, 1.f, 1.f}, {1.f, 1.f, 1.f}), -1);
}

// Three almost parallel planes meet at (100, 0, 0), a hundred lengths away from
// the edge.
TEST(TEST_cgmath_quadric, Minimize2BoundsTheDistanceOnDemand)
{
	const float c = cosf(0.1f), s = sinf(0.1f);
	const plane_t planes[3] = { {0.f, 0.f, 1.f, 0.f}, {s, 0.f, c, -100.f * s}, {0.f, s, c, 0.f} };
	quadric_t q;
	quadric_zero(q);
	for (const plane_t& plane : planes)
	{
		plane_t p = {plane[0], plane[1], plane[2], plane[3]};
		quadric_t qp;
		plane_quadric(p, qp);
		quadric_add(q, q, qp);
	}
	const Vector3f v0 = {0.f, 0.f, 0.f};
	const Vector3f v1 = {1.f, 0.f, 0.f};
	Vector3f vnew;
	float error;

	ASSERT_EQ(quadric_minimize2(q, vnew, &error, v0, v1), 0);
	EXPECT_NEAR(vnew[0], 100.f, 1e-2f);

	ASSERT_EQ(quadric_minimize2(q, vnew, &error, v0, v1, 4.0), 0);
	EXPECT_NEAR(vnew[0], 1.f, 1e-6f);
	EXPECT_NEAR(vnew[1], 0.f, 1e-6f);
	EXPECT_NEAR(vnew[2], 0.f, 1e-6f);
	EXPECT_NEAR(error, 99.f * 99.f * s * s, 1e-2f);
}
