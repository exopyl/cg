#include <gtest/gtest.h>
#include "../src/cgmath/curve_bezier.h"
#include <limits>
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
//  Proprietes des fonctions de base et de la courbe (debt_cgmath.md n° 2)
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

// ---------------------------------------------------------------------------
//  Validite et domaine du vecteur de noeuds (debt_cgmath.md n° 29)
// ---------------------------------------------------------------------------

namespace
{
CurveNURBS FourPoints (float w0 = 1.f, float w1 = 1.f, float w2 = 1.f, float w3 = 1.f)
{
	CurveNURBS curve;
	curve.addControlPoint (0.f, 0.f, 0.f, w0);
	curve.addControlPoint (1.f, 2.f, 0.f, w1);
	curve.addControlPoint (2.f, 2.f, 0.f, w2);
	curve.addControlPoint (3.f, 0.f, 0.f, w3);
	return curve;
}
}

TEST(TEST_cgmath_curve_nurbs, KnotsSetBeforeThePointsAreRefused)
{
	CurveNURBS curve;
	const float knots[] = { 0.f, 0.f, 1.f, 1.f };
	EXPECT_EQ (curve.setKnots (knots, 4), 0);
	curve.addControlPoint (0.f, 0.f, 0.f, 1.f);
	curve.addControlPoint (1.f, 0.f, 0.f, 1.f);
	Vector3f p;
	EXPECT_FALSE (curve.eval (0.5f, p));
}

TEST(TEST_cgmath_curve_nurbs, KnotsThatDefineNoCurveAreRefused)
{
	const float nan = std::numeric_limits<float>::quiet_NaN ();
	const std::vector<std::vector<float>> refused = {
		{ 0.f, 0.f, 1.f, 1.f },                                     // trop peu : degre negatif
		{ 0.f, 0.f, 0.f, 0.f, 0.f, 1.f, 1.f, 1.f, 1.f },            // trop : degre 4 pour 4 points
		{ 0.f, 0.f, 0.f, 0.f, 1.f, 1.f, 0.5f, 1.f },                // decroissant
		{ 0.f, 0.f, 0.f, nan, 1.f, 1.f, 1.f, 1.f },
		{ 0.f, 0.f, 0.f, 1.f, 1.f, 1.f, 2.f, 2.f },                 // domaine [u_3, u_4] vide
	};
	for (size_t i = 0; i < refused.size (); i++)
	{
		CurveNURBS curve = FourPoints ();
		EXPECT_EQ (curve.setKnots (refused[i].data (), (int)refused[i].size ()), 0) << i;
	}
	CurveNURBS curve = FourPoints ();
	EXPECT_EQ (curve.setKnots (nullptr, 8), 0);
}

TEST(TEST_cgmath_curve_nurbs, APointAddedAfterTheKnotsInvalidatesTheCurve)
{
	CurveNURBS curve = ClampedCubic ();
	curve.addControlPoint (4.f, 0.f, 0.f, 1.f);
	Vector3f p;
	EXPECT_FALSE (curve.eval (0.5f, p));
	std::vector<Vector3f> pts;
	EXPECT_EQ (curve.tessellate (10, pts), 0);
}

TEST(TEST_cgmath_curve_nurbs, UnclampedUniformCubicSpansItsOwnDomain)
{
	// Un seul troncon, sur [u_3, u_4] : extremites (P0 + 4 P1 + P2) / 6 et (P1 + 4 P2 + P3) / 6.
	CurveNURBS curve = FourPoints ();
	const float knots[] = { 0.f, 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f };
	ASSERT_EQ (curve.setKnots (knots, 8), 1);
	Vector3f p;
	ASSERT_TRUE (curve.eval (0.f, p));
	EXPECT_NEAR (p.x, 1.f, 1e-5f);
	EXPECT_NEAR (p.y, 10.f / 6.f, 1e-5f);
	ASSERT_TRUE (curve.eval (1.f, p));
	EXPECT_NEAR (p.x, 2.f, 1e-5f);
	EXPECT_NEAR (p.y, 10.f / 6.f, 1e-5f);
}

TEST(TEST_cgmath_curve_nurbs, ScalingAllTheWeightsLeavesTheCurveUnchanged)
{
	const float knots[] = { 0.f, 0.f, 0.f, 0.f, 1.f, 1.f, 1.f, 1.f };
	CurveNURBS a = FourPoints (1.f, 2.f, 0.5f, 1.f);
	CurveNURBS b = FourPoints (1e-6f, 2e-6f, 0.5e-6f, 1e-6f);
	ASSERT_EQ (a.setKnots (knots, 8), 1);
	ASSERT_EQ (b.setKnots (knots, 8), 1);
	Vector3f pa, pb;
	ASSERT_TRUE (a.eval (0.4f, pa));
	ASSERT_TRUE (b.eval (0.4f, pb));
	EXPECT_NEAR (pa.x, pb.x, 1e-5f);
	EXPECT_NEAR (pa.y, pb.y, 1e-5f);
}

TEST(TEST_cgmath_curve_nurbs, EvalEqualsTheRationalSumOfTheBasisFunctions)
{
	// Quadratique serree : noeud interne double en 0.3, poids inegaux.
	const float w[] = { 1.f, 3.f, 0.5f, 2.f, 1.f, 4.f };
	const float knots[] = { 0.f, 0.f, 0.f, 0.3f, 0.3f, 0.7f, 1.f, 1.f, 1.f };
	CurveNURBS curve;
	for (int i = 0; i < 6; i++)
		curve.addControlPoint ((float)i, (float)(i * i % 7), (float)(i % 3), w[i]);
	ASSERT_EQ (curve.setKnots (knots, 9), 1);

	for (int s = 0; s <= 50; s++)
	{
		const float t = (float)s / 50.f;
		Vector3f sum (0.f, 0.f, 0.f), p;
		float denom = 0.f;
		for (int i = 0; i < 6; i++)
		{
			Vector3f c;
			curve.getControlPoints (i, c);
			const float b = w[i] * curve.basisFunction (i, 2, t);
			sum += c * b;
			denom += b;
		}
		ASSERT_TRUE (curve.eval (t, p));
		EXPECT_NEAR (p.x, sum.x / denom, 1e-5f) << "t=" << t;
		EXPECT_NEAR (p.y, sum.y / denom, 1e-5f) << "t=" << t;
		EXPECT_NEAR (p.z, sum.z / denom, 1e-5f) << "t=" << t;
	}
}
