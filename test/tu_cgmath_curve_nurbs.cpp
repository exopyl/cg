#include <gtest/gtest.h>
#include "../src/cgmath/curve_bezier.h"
#include <vector>

#include "../src/cgmath/curve_nurbs.h"

TEST(TEST_cgmath_curve_nurbs, AddControlPoint)
{
	CurveNURBS curve;

	int res1 = curve.addControlPoint(0.f, 0.f, 0.f, 1.f);
	int res2 = curve.addControlPoint(1.f, 1.f, 0.f, 1.f);

	EXPECT_EQ(res1, 1);
	EXPECT_EQ(res2, 1);
	EXPECT_EQ(curve.nControlPoints(), 2);
}

TEST(TEST_cgmath_curve_nurbs, GetControlPoints)
{
	CurveNURBS curve;
	curve.addControlPoint(1.f, 2.f, 3.f, 1.f);
	curve.addControlPoint(4.f, 5.f, 6.f, 1.f);

	Vector3f v;
	bool res = curve.getControlPoints(0, v);

	EXPECT_TRUE(res);
	EXPECT_FLOAT_EQ(v.x, 1.f);
	EXPECT_FLOAT_EQ(v.y, 2.f);
	EXPECT_FLOAT_EQ(v.z, 3.f);
}

TEST(TEST_cgmath_curve_nurbs, GetControlPointsSecond)
{
	CurveNURBS curve;
	curve.addControlPoint(1.f, 2.f, 3.f, 1.f);
	curve.addControlPoint(4.f, 5.f, 6.f, 1.f);

	Vector3f v;
	bool res = curve.getControlPoints(1, v);

	EXPECT_TRUE(res);
	EXPECT_FLOAT_EQ(v.x, 4.f);
	EXPECT_FLOAT_EQ(v.y, 5.f);
	EXPECT_FLOAT_EQ(v.z, 6.f);
}

TEST(TEST_cgmath_curve_nurbs, GetControlPointsOutOfRange)
{
	CurveNURBS curve;
	curve.addControlPoint(1.f, 2.f, 3.f, 1.f);

	Vector3f v;
	EXPECT_FALSE(curve.getControlPoints(5, v));
	EXPECT_FALSE(curve.getControlPoints(-1, v));
}

TEST(TEST_cgmath_curve_nurbs, NControlPoints)
{
	CurveNURBS curve;

	curve.addControlPoint(0.f, 0.f, 0.f, 1.f);
	curve.addControlPoint(1.f, 0.f, 0.f, 1.f);
	curve.addControlPoint(2.f, 0.f, 0.f, 1.f);

	EXPECT_EQ(curve.nControlPoints(), 3);
}

TEST(TEST_cgmath_curve_nurbs, SetKnots)
{
	CurveNURBS curve;
	curve.addControlPoint(0.f, 0.f, 0.f, 1.f);
	curve.addControlPoint(1.f, 1.f, 0.f, 1.f);
	curve.addControlPoint(2.f, 0.f, 0.f, 1.f);
	curve.addControlPoint(3.f, 1.f, 0.f, 1.f);
	float knots[] = {0.f, 0.f, 0.f, 0.f, 1.f, 1.f, 1.f, 1.f};

	int res = curve.setKnots(knots, 8);

	EXPECT_EQ(res, 1);
}

TEST(TEST_cgmath_curve_nurbs, NormalizeKnots)
{
	CurveNURBS curve;
	curve.addControlPoint(0.f, 0.f, 0.f, 1.f);
	curve.addControlPoint(1.f, 1.f, 0.f, 1.f);
	curve.addControlPoint(2.f, 0.f, 0.f, 1.f);
	curve.addControlPoint(3.f, 1.f, 0.f, 1.f);
	float knots[] = {0.f, 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f};
	curve.setKnots(knots, 8);

	int res = curve.normalizeKnots();

	EXPECT_EQ(res, 1);
}

TEST(TEST_cgmath_curve_nurbs, CopyConstructor)
{
	CurveNURBS curve;
	curve.addControlPoint(1.f, 2.f, 3.f, 0.5f);
	curve.addControlPoint(4.f, 5.f, 6.f, 1.f);

	CurveNURBS copy(curve);

	EXPECT_EQ(copy.nControlPoints(), 2);
	Vector3f v;
	copy.getControlPoints(0, v);
	EXPECT_FLOAT_EQ(v.x, 1.f);
	EXPECT_FLOAT_EQ(v.y, 2.f);
	EXPECT_FLOAT_EQ(v.z, 3.f);
}

TEST(TEST_cgmath_curve_nurbs, DynamicGrowth)
{
	CurveNURBS curve;

	for (int i = 0; i < 10; i++)
		curve.addControlPoint((float)i, (float)i, 0.f, 1.f);

	EXPECT_EQ(curve.nControlPoints(), 10);
}

TEST(TEST_cgmath_curve_nurbs, Tessellate)
{
	CurveNURBS curve;
	curve.addControlPoint(0.f, 0.f, 0.f, 1.f);
	curve.addControlPoint(1.f, 2.f, 0.f, 1.f);
	curve.addControlPoint(2.f, 2.f, 0.f, 1.f);
	curve.addControlPoint(3.f, 0.f, 0.f, 1.f);
	float knots[] = {0.f, 0.f, 0.f, 0.f, 1.f, 1.f, 1.f, 1.f};
	curve.setKnots(knots, 8);

	std::vector<Vector3f> pts;
	int n = curve.tessellate(10, pts);

	EXPECT_EQ(n, 10);
	EXPECT_EQ(pts.size(), 10u);
}

TEST(TEST_cgmath_curve_nurbs, TessellateWithoutKnots)
{
	CurveNURBS curve;
	curve.addControlPoint(0.f, 0.f, 0.f, 1.f);

	std::vector<Vector3f> pts;
	EXPECT_EQ(curve.tessellate(10, pts), 0);
}

// ---------------------------------------------------------------------------
//  Proprietes des fonctions de base (debt_cgmath.md n° 2). Avant le
//  2026-12-01, un terme 0/0 valait 1 : Σ N = 5 sur une quadratique serree, et
//  la courbe ne passait par aucune de ses extremites.
// ---------------------------------------------------------------------------

namespace
{
CurveNURBS ClampedCubic ()
{
	CurveNURBS curve;
	curve.addControlPoint (0.f, 0.f, 0.f, 1.f);
	curve.addControlPoint (1.f, 2.f, 0.f, 1.f);
	curve.addControlPoint (2.f, 2.f, 0.f, 1.f);
	curve.addControlPoint (3.f, 0.f, 0.f, 1.f);
	float knots[] = { 0.f, 0.f, 0.f, 0.f, 1.f, 1.f, 1.f, 1.f };
	curve.setKnots (knots, 8);
	return curve;
}
}

TEST(TEST_cgmath_curve_nurbs, BasisFunctionsArePartitionOfUnity)
{
	CurveNURBS curve;
	for (int i = 0; i < 5; i++)
		curve.addControlPoint ((float)i, 0.f, 0.f, 1.f);
	float knots[] = { 0.f, 0.f, 0.f, 0.3f, 0.7f, 1.f, 1.f, 1.f };   // quadratique, noeuds internes
	curve.setKnots (knots, 8);

	for (float u : { 0.f, 0.1f, 0.3f, 0.5f, 0.69f, 0.7f, 0.99f, 1.f })
	{
		float sum = 0.f;
		for (int i = 0; i < 5; i++)
		{
			const float n = curve.basisFunction (i, 2, u);
			EXPECT_GE (n, 0.f) << "u=" << u << " i=" << i;
			sum += n;
		}
		EXPECT_NEAR (sum, 1.f, 1e-5f) << "u=" << u;
	}
}

TEST(TEST_cgmath_curve_nurbs, ClampedCurveInterpolatesItsEndPoints)
{
	CurveNURBS curve = ClampedCubic ();
	Vector3f p;
	ASSERT_TRUE (curve.eval (0.f, p));
	EXPECT_NEAR (p.x, 0.f, 1e-5f);
	EXPECT_NEAR (p.y, 0.f, 1e-5f);
	ASSERT_TRUE (curve.eval (1.f, p));
	EXPECT_NEAR (p.x, 3.f, 1e-5f);
	EXPECT_NEAR (p.y, 0.f, 1e-5f);
}

TEST(TEST_cgmath_curve_nurbs, ClampedCubicWithUnitWeightsEqualsBezier)
{
	CurveNURBS nurbs = ClampedCubic ();
	CurveBezier bezier;
	bezier.addControlPoint (0.f, 0.f, 0.f);
	bezier.addControlPoint (1.f, 2.f, 0.f);
	bezier.addControlPoint (2.f, 2.f, 0.f);
	bezier.addControlPoint (3.f, 0.f, 0.f);

	for (int k = 0; k <= 20; k++)
	{
		const float t = (float)k / 20.f;
		Vector3f a, b;
		ASSERT_TRUE (nurbs.eval (t, a));
		ASSERT_TRUE (bezier.eval (t, b));
		EXPECT_NEAR (a.x, b.x, 1e-4f) << "t=" << t;
		EXPECT_NEAR (a.y, b.y, 1e-4f) << "t=" << t;
	}
}

TEST(TEST_cgmath_curve_nurbs, NormalizeKnotsMapsFirstAndLastKnotsToZeroAndOne)
{
	CurveNURBS curve;
	for (int i = 0; i < 4; i++)
		curve.addControlPoint ((float)i, 0.f, 0.f, 1.f);
	float knots[] = { 2.f, 2.f, 2.f, 2.f, 6.f, 6.f, 6.f, 6.f };
	curve.setKnots (knots, 8);
	ASSERT_EQ (curve.normalizeKnots (), 1);

	// Domaine ramene sur [0, 1] : la courbe passe par ses extremites.
	Vector3f p;
	curve.eval (0.f, p);
	EXPECT_NEAR (p.x, 0.f, 1e-5f);
	curve.eval (1.f, p);
	EXPECT_NEAR (p.x, 3.f, 1e-5f);
}
