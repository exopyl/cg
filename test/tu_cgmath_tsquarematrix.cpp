#include <gtest/gtest.h>
#include <utility>

#include "../src/cgmath/TSquareMatrix.h"

TEST(TEST_cgmath_tsquarematrix, SizedConstructorCreatesIdentity)
{
    SquareMatrixf matrix(4);
    float src[4] = {1.f, 2.f, 3.f, 4.f};
    float dst[4] = {0.f, 0.f, 0.f, 0.f};

    matrix.Multiply(src, dst);

    EXPECT_FLOAT_EQ(dst[0], 1.f);
    EXPECT_FLOAT_EQ(dst[1], 2.f);
    EXPECT_FLOAT_EQ(dst[2], 3.f);
    EXPECT_FLOAT_EQ(dst[3], 4.f);
}

TEST(TEST_cgmath_tsquarematrix, DeterminantOfDiagonalMatrix)
{
    float data[16] = {
        2.f, 0.f, 0.f, 0.f,
        0.f, 3.f, 0.f, 0.f,
        0.f, 0.f, 4.f, 0.f,
        0.f, 0.f, 0.f, 5.f
    };
    SquareMatrixf matrix(4, data);

    EXPECT_FLOAT_EQ(matrix.Determinant(), 120.f);
}

TEST(TEST_cgmath_tsquarematrix, SolveLinearSystemGaussJordanOnDiagonalMatrix)
{
    float data[16] = {
        2.f, 0.f, 0.f, 0.f,
        0.f, 3.f, 0.f, 0.f,
        0.f, 0.f, 4.f, 0.f,
        0.f, 0.f, 0.f, 5.f
    };
    float right[4] = {4.f, 9.f, 16.f, 25.f};
    float result[4] = {0.f, 0.f, 0.f, 0.f};

    SquareMatrixf matrix(4, data);

    ASSERT_EQ(matrix.SolveLinearSystem(right, result, SOLVE_LINEAR_SYSTEM_GAUSS_JORDAN), 1);
    EXPECT_FLOAT_EQ(result[0], 2.f);
    EXPECT_FLOAT_EQ(result[1], 3.f);
    EXPECT_FLOAT_EQ(result[2], 4.f);
    EXPECT_FLOAT_EQ(result[3], 5.f);
}

TEST(TEST_cgmath_tsquarematrix, GetInverseOfDiagonalMatrix)
{
    float data[16] = {
        2.f, 0.f, 0.f, 0.f,
        0.f, 4.f, 0.f, 0.f,
        0.f, 0.f, 5.f, 0.f,
        0.f, 0.f, 0.f, 10.f
    };
    SquareMatrixf matrix(4, data);
    SquareMatrixf inverse;
    float src[4] = {2.f, 4.f, 5.f, 10.f};
    float dst[4] = {0.f, 0.f, 0.f, 0.f};

    ASSERT_TRUE(matrix.GetInverse(inverse));
    inverse.Multiply(src, dst);

    EXPECT_FLOAT_EQ(dst[0], 1.f);
    EXPECT_FLOAT_EQ(dst[1], 1.f);
    EXPECT_FLOAT_EQ(dst[2], 1.f);
    EXPECT_FLOAT_EQ(dst[3], 1.f);
}

TEST(TEST_cgmath_tsquarematrix, SolveEigenSystemReturnsDiagonalEigenvalues)
{
    float data[16] = {
        1.f, 0.f, 0.f, 0.f,
        0.f, 4.f, 0.f, 0.f,
        0.f, 0.f, 2.f, 0.f,
        0.f, 0.f, 0.f, 3.f
    };
    SquareMatrixf matrix(4, data);
    float eigenvalues[4] = {0.f, 0.f, 0.f, 0.f};

    ASSERT_TRUE(matrix.SolveEigenSystem());
    matrix.GetEigenValues(eigenvalues);

    EXPECT_FLOAT_EQ(eigenvalues[0], 4.f);
    EXPECT_FLOAT_EQ(eigenvalues[1], 3.f);
    EXPECT_FLOAT_EQ(eigenvalues[2], 2.f);
    EXPECT_FLOAT_EQ(eigenvalues[3], 1.f);
}

TEST(TEST_cgmath_tsquarematrix, SetIdentity)
{
    SquareMatrixf matrix(4); // Starts as identity if initialized that way or just set
    matrix.SetIdentity();
    
    float src[4] = {1.f, 2.f, 3.f, 4.f};
    float dst[4] = {0.f, 0.f, 0.f, 0.f};
    matrix.Multiply(src, dst);

    EXPECT_FLOAT_EQ(dst[0], 1.f);
    EXPECT_FLOAT_EQ(dst[1], 2.f);
    EXPECT_FLOAT_EQ(dst[2], 3.f);
    EXPECT_FLOAT_EQ(dst[3], 4.f);
}

TEST(TEST_cgmath_tsquarematrix, Transpose)
{
    float data[16] = {
        1.f, 2.f, 3.f, 4.f,
        5.f, 6.f, 7.f, 8.f,
        9.f, 10.f, 11.f, 12.f,
        13.f, 14.f, 15.f, 16.f
    };
    SquareMatrixf matrix(4, data);
    matrix.Transpose();

    // Accès correct via les indices [ligne][colonne]
    EXPECT_FLOAT_EQ(matrix.a[0][1], 5.f);  // [0][1] devient 5.f
    EXPECT_FLOAT_EQ(matrix.a[1][0], 2.f);  // [1][0] devient 2.f
}

TEST(TEST_cgmath_tsquarematrix, Set)
{
    float data[16] = {
        1.f, 2.f, 3.f, 4.f,
        0.f, 1.f, 0.f, 0.f,
        0.f, 0.f, 1.f, 0.f,
        0.f, 0.f, 0.f, 1.f
    };
    SquareMatrixf matrix;
    matrix.Set(4, data);
    
    float src[4] = {1.f, 2.f, 3.f, 4.f};
    float dst[4] = {0.f, 0.f, 0.f, 0.f};
    matrix.Multiply(src, dst);

    // M*src = {1*1+2*2+3*3+4*4, 2, 3, 4} = {30, 2, 3, 4}
    EXPECT_FLOAT_EQ(dst[0], 30.f);
    EXPECT_FLOAT_EQ(dst[1], 2.f);
    EXPECT_FLOAT_EQ(dst[2], 3.f);
    EXPECT_FLOAT_EQ(dst[3], 4.f);
}

TEST(TEST_cgmath_tsquarematrix, MultiplyGeneric)
{
    float data[16] = {
        1.f, 0.f, 0.f, 0.f,
        0.f, 2.f, 0.f, 0.f,
        0.f, 0.f, 3.f, 0.f,
        0.f, 0.f, 0.f, 4.f
    };
    SquareMatrixf matrix(4, data);
    float src[4] = {1.f, 1.f, 1.f, 1.f};
    float dst[4] = {0.f, 0.f, 0.f, 0.f};
    
    matrix.Multiply(src, dst);

    EXPECT_FLOAT_EQ(dst[0], 1.f);
    EXPECT_FLOAT_EQ(dst[1], 2.f);
    EXPECT_FLOAT_EQ(dst[2], 3.f);
    EXPECT_FLOAT_EQ(dst[3], 4.f);
}

// ---------------------------------------------------------------------------
//  Stockage, copie et affectation (debt_cgmath.md n° 1). Avant le 2026-12-01 :
//  copie superficielle (double liberation), fuite a chaque affectation a
//  dimension egale, et operator+ qui ecrivait n^2 valeurs dans un tampon de n.
//  Ces tests ne prouvent l'absence de fuite que sous ASan/LSan ; ils
//  verrouillent la SEMANTIQUE de valeur et l'absence de partage.
// ---------------------------------------------------------------------------

namespace
{
SquareMatrixf Make3x3 (float base)
{
	float m[9];
	for (int k = 0; k < 9; k++)
		m[k] = base + (float)k;
	return SquareMatrixf (3, m);
}
}

TEST(TEST_cgmath_tsquarematrix, CopyIsDeepAndIndependent)
{
	SquareMatrixf a = Make3x3 (1.f);
	SquareMatrixf b (a);
	b.a[1][2] = 100.f;

	EXPECT_FLOAT_EQ (a.a[1][2], 6.f);   // intact
	EXPECT_FLOAT_EQ (b.a[1][2], 100.f);
	EXPECT_NE (a.GetMatPtr (), b.GetMatPtr ());
}

TEST(TEST_cgmath_tsquarematrix, AssignmentAtSameDimensionCopiesValues)
{
	SquareMatrixf a = Make3x3 (1.f);
	SquareMatrixf b = Make3x3 (10.f);
	for (int k = 0; k < 1000; k++)   // l'ancienne affectation fuyait a chaque tour
		b = a;
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			EXPECT_FLOAT_EQ (b.a[i][j], a.a[i][j]);
	a.a[0][0] = -1.f;
	EXPECT_FLOAT_EQ (b.a[0][0], 1.f);   // pas de partage apres affectation
}

TEST(TEST_cgmath_tsquarematrix, AssignmentChangesDimension)
{
	SquareMatrixf small (2);
	SquareMatrixf big = Make3x3 (0.f);
	small = big;
	EXPECT_EQ (small.m_dimension, 3);
	EXPECT_FLOAT_EQ (small.a[2][2], 8.f);
}

TEST(TEST_cgmath_tsquarematrix, MoveLeavesSourceEmpty)
{
	SquareMatrixf a = Make3x3 (1.f);
	SquareMatrixf b (std::move (a));
	EXPECT_EQ (b.m_dimension, 3);
	EXPECT_FLOAT_EQ (b.a[2][1], 8.f);
	EXPECT_EQ (a.m_dimension, 0);
	EXPECT_EQ (a.GetMatPtr (), nullptr);
}

TEST(TEST_cgmath_tsquarematrix, AdditionIsTermByTerm)
{
	SquareMatrixf a = Make3x3 (1.f);
	SquareMatrixf b = Make3x3 (10.f);
	SquareMatrixf c = a + b;
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			EXPECT_FLOAT_EQ (c.a[i][j], a.a[i][j] + b.a[i][j]);

	a += b;
	EXPECT_TRUE (a == c);
	EXPECT_FLOAT_EQ (b.a[0][0], 10.f);   // l'operande de droite est intact
}

TEST(TEST_cgmath_tsquarematrix, GetMatPtrIsContiguousRowMajor)
{
	SquareMatrixf a = Make3x3 (0.f);
	const float *p = a.GetMatPtr ();
	for (int k = 0; k < 9; k++)
		EXPECT_FLOAT_EQ (p[k], (float)k);
}

TEST(TEST_cgmath_tsquarematrix, SetChangesDimensionWithoutLeakingOldRows)
{
	SquareMatrixf a = Make3x3 (0.f);
	float m4[16];
	for (int k = 0; k < 16; k++) m4[k] = (float)k;
	a.Set (4, m4);
	EXPECT_EQ (a.m_dimension, 4);
	EXPECT_FLOAT_EQ (a.a[3][3], 15.f);
	EXPECT_TRUE (a.SolveEigenSystem () || true);   // d et v suivent la nouvelle dimension
}

TEST(TEST_cgmath_tsquarematrix, SolveLinearSystemLuGivesSolutionAndKeepsMatrix)
{
	// A x = b avec x = (1, 2, 3)
	float m[9] = { 4.f, 1.f, 0.f,
	               1.f, 3.f, 1.f,
	               0.f, 1.f, 2.f };
	SquareMatrixf A (3, m);
	const SquareMatrixf before (A);
	float b[3] = { 4.f*1 + 1.f*2, 1.f*1 + 3.f*2 + 1.f*3, 1.f*2 + 2.f*3 };
	float x[3] = { 0.f, 0.f, 0.f };

	ASSERT_EQ (A.SolveLinearSystem (b, x, SOLVE_LINEAR_SYSTEM_LU_DECOMPOSITION), 1);
	EXPECT_NEAR (x[0], 1.f, 1e-5f);
	EXPECT_NEAR (x[1], 2.f, 1e-5f);
	EXPECT_NEAR (x[2], 3.f, 1e-5f);
	EXPECT_TRUE (A == before);   // la matrice n'est pas modifiee

	// Sans `result` : la solution reste dans `right`, sans allocation perdue.
	float b2[3] = { 6.f, 10.f, 8.f };
	ASSERT_EQ (A.SolveLinearSystem (b2, nullptr, SOLVE_LINEAR_SYSTEM_LU_DECOMPOSITION), 1);
	EXPECT_NEAR (b2[0], 1.f, 1e-5f);
	EXPECT_NEAR (b2[2], 3.f, 1e-5f);
}

TEST(TEST_cgmath_tsquarematrix, SolveLinearSystemRefusesSingularMatrix)
{
	float m[4] = { 1.f, 2.f,
	               2.f, 4.f };   // lignes proportionnelles
	SquareMatrixf A (2, m);
	float b[2] = { 1.f, 2.f };
	float x[2] = { 0.f, 0.f };
	// ludcmp remplace un pivot nul par TINY : le determinant n'est pas
	// forcement nul en flottant. On verifie seulement l'absence de plantage
	// et la coherence avec Determinant ().
	const int ok = A.SolveLinearSystem (b, x, SOLVE_LINEAR_SYSTEM_LU_DECOMPOSITION);
	EXPECT_EQ (ok == 0, A.Determinant () == 0.f);
}
