#include <cmath>
#include <gtest/gtest.h>
#include <initializer_list>

#include "../src/cgmath/TMatrix2.h"

//
// Real tests for the 2x2 matrix operations the cgmesh code relies on:
//   - symmetric eigensystem (curvature tensors, polygon PCA)
//   - 2D rotation (surface_architecture)
//

TEST(TEST_cgmath_TMatrix2, SolveEigensystemDiagonal) {
    Matrix2f m(2.f, 0.f, 0.f, 3.f);
    Vector2f ev1, ev2, evals;
    ASSERT_TRUE(m.SolveEigensystem(ev1, ev2, evals));
    EXPECT_FLOAT_EQ(evals[0], 2.f);
    EXPECT_FLOAT_EQ(evals[1], 3.f);
    EXPECT_FLOAT_EQ(ev1[0], 1.f);
    EXPECT_FLOAT_EQ(ev1[1], 0.f);
    EXPECT_FLOAT_EQ(ev2[0], 0.f);
    EXPECT_FLOAT_EQ(ev2[1], 1.f);
}

TEST(TEST_cgmath_TMatrix2, SolveEigensystemSymmetric) {
    // [[2,1],[1,2]] -> eigenvalues 3 and 1, eigenvectors (1,1) and (1,-1).
    Matrix2f m(2.f, 1.f, 1.f, 2.f);
    Vector2f ev1, ev2, evals;
    ASSERT_TRUE(m.SolveEigensystem(ev1, ev2, evals));
    EXPECT_NEAR(evals[0], 3.f, 1e-5f);
    EXPECT_NEAR(evals[1], 1.f, 1e-5f);
    const float s = 0.70710678f;
    EXPECT_NEAR(ev1[0], s, 1e-5f);
    EXPECT_NEAR(ev1[1], s, 1e-5f);
    EXPECT_NEAR(ev2[0], s, 1e-5f);
    EXPECT_NEAR(ev2[1], -s, 1e-5f);
}

TEST(TEST_cgmath_TMatrix2, RotationTransform) {
    // +90 deg rotation maps (1,0) to (0,1) (same semantics as mat2_transform).
    const float th = 1.57079632679f;
    Matrix2f rot(cosf(th), -sinf(th), sinf(th), cosf(th));
    Vector2f r = rot * Vector2f(1.f, 0.f);
    EXPECT_NEAR(r[0], 0.f, 1e-6f);
    EXPECT_NEAR(r[1], 1.f, 1e-6f);
}

// Chaque paire verifie A v = lambda v avec |v| = 1, oriente vers les x positifs.
static void ExpectEigenPairs (Matrix2d m)
{
    Vector2d v[2], evals;
    ASSERT_TRUE(m.SolveEigensystem(v[0], v[1], evals));
    for (int k = 0; k < 2; k++)
    {
        SCOPED_TRACE(k);
        const Vector2d r = m * v[k] - v[k] * evals[k];
        EXPECT_NEAR(v[k].getLength(), 1., 1e-12);
        EXPECT_NEAR(r.getLength(), 0., 1e-12);
        EXPECT_GE(v[k].x, 0.);
    }
}

TEST(TEST_cgmath_TMatrix2, SolveEigensystemNonSymmetric) {
    ExpectEigenPairs(Matrix2d(2., 0., 1., 1.));    // triangulaire inferieure
    ExpectEigenPairs(Matrix2d(1., 0., 1., 2.));
    ExpectEigenPairs(Matrix2d(1., 0., -3., 2.));
    ExpectEigenPairs(Matrix2d(2., 1., 0., 1.));    // triangulaire superieure
    ExpectEigenPairs(Matrix2d(1., 2., 3., 4.));
    ExpectEigenPairs(Matrix2d(2., 0., 1., 2.));    // defective
}

// Terme hors diagonale si petit que la pente du vecteur propre n'est pas
// representable.
TEST(TEST_cgmath_TMatrix2, SolveEigensystemNearlyDiagonal) {
    Matrix2f m(3.f, 1e-30f, 1e-30f, 1.f);
    Vector2f ev1, ev2, evals;
    ASSERT_TRUE(m.SolveEigensystem(ev1, ev2, evals));
    EXPECT_FLOAT_EQ(std::fabs(ev1[0]), 1.f);
    EXPECT_FLOAT_EQ(std::fabs(ev2[1]), 1.f);
}

// Un terme hors diagonale reduit au bruit d'arrondi laisse les vecteurs propres
// sur les axes, dans les deux ordres de la diagonale.
TEST(TEST_cgmath_TMatrix2, SolveEigensystemSmallOffDiagonal) {
    for (float b : {1e-3f, 1e-4f, 1e-5f, 1e-6f, 1e-7f, -1e-6f}) {
        for (bool swapped : {false, true}) {
            const float a = swapped ? 0.9f : 1.7f, d = swapped ? 1.7f : 0.9f;
            SCOPED_TRACE(testing::Message() << "a " << a << " b " << b);
            Matrix2f m(a, b, b, d);
            Vector2f v[2], evals;
            ASSERT_TRUE(m.SolveEigensystem(v[0], v[1], evals));
            for (int k = 0; k < 2; k++) {
                EXPECT_NEAR(a * v[k][0] + b * v[k][1], evals[k] * v[k][0], 1e-6f);
                EXPECT_NEAR(b * v[k][0] + d * v[k][1], evals[k] * v[k][1], 1e-6f);
            }
        }
    }
}

TEST(TEST_cgmath_TMatrix2, SolveEigensystemSmallOffDiagonalNonSymmetric) {
    Matrix2f m(2.f, 1e-9f, 1.f, 1.f);
    Vector2f ev1, ev2, evals;
    ASSERT_TRUE(m.SolveEigensystem(ev1, ev2, evals));
    EXPECT_NEAR(ev1[0], std::sqrt(0.5f), 1e-6f);
    EXPECT_NEAR(ev1[1], std::sqrt(0.5f), 1e-6f);
}

TEST(TEST_cgmath_TMatrix2, SingularMatrixHasNoInverse) {
    Matrix2f m(1.f, 2.f, 2.f, 4.f), inverse;
    EXPECT_FALSE(m.GetInverse(inverse));
}
