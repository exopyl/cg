#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>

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
    EXPECT_FLOAT_EQ(matrix.at (0, 1), 5.f);  // [0][1] devient 5.f
    EXPECT_FLOAT_EQ(matrix.at (1, 0), 2.f);  // [1][0] devient 2.f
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
//  Stockage, copie et affectation : semantique de valeur, sans partage.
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
	b.at (1, 2) = 100.f;

	EXPECT_FLOAT_EQ (a.at (1, 2), 6.f);   // intact
	EXPECT_FLOAT_EQ (b.at (1, 2), 100.f);
	EXPECT_NE (a.GetMatPtr (), b.GetMatPtr ());
}

TEST(TEST_cgmath_tsquarematrix, AssignmentAtSameDimensionCopiesValues)
{
	SquareMatrixf a = Make3x3 (1.f);
	SquareMatrixf b = Make3x3 (10.f);
	b = a;
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			EXPECT_FLOAT_EQ (b.at (i, j), a.at (i, j));
	a.at (0, 0) = -1.f;
	EXPECT_FLOAT_EQ (b.at (0, 0), 1.f);   // pas de partage apres affectation
}

TEST(TEST_cgmath_tsquarematrix, AssignmentChangesDimension)
{
	SquareMatrixf small (2);
	SquareMatrixf big = Make3x3 (0.f);
	small = big;
	EXPECT_EQ (small.m_dimension, 3);
	EXPECT_FLOAT_EQ (small.at (2, 2), 8.f);
	big.at (2, 2) = -1.f;
	EXPECT_FLOAT_EQ (small.at (2, 2), 8.f);   // pas de partage
}

TEST(TEST_cgmath_tsquarematrix, MoveLeavesSourceEmpty)
{
	SquareMatrixf a = Make3x3 (1.f);
	SquareMatrixf b (std::move (a));
	EXPECT_EQ (b.m_dimension, 3);
	EXPECT_FLOAT_EQ (b.at (2, 1), 8.f);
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
			EXPECT_FLOAT_EQ (c.at (i, j), a.at (i, j) + b.at (i, j));

	a += b;
	EXPECT_TRUE (a == c);
	EXPECT_FLOAT_EQ (b.at (0, 0), 10.f);   // l'operande de droite est intact
}

TEST(TEST_cgmath_tsquarematrix, GetMatPtrIsContiguousRowMajor)
{
	SquareMatrixf a = Make3x3 (0.f);
	const float *p = a.GetMatPtr ();
	for (int k = 0; k < 9; k++)
		EXPECT_FLOAT_EQ (p[k], (float)k);
}

TEST(TEST_cgmath_tsquarematrix, SetChangesDimensionOfMatrixAndEigenSystem)
{
	SquareMatrixf a = Make3x3 (0.f);
	const float m4[16] = { 1.f, 0.f, 0.f, 0.f,
	                       0.f, 4.f, 0.f, 0.f,
	                       0.f, 0.f, 2.f, 0.f,
	                       0.f, 0.f, 0.f, 3.f };
	std::vector<float> data (m4, m4 + 16);
	a.Set (4, data.data ());
	EXPECT_EQ (a.m_dimension, 4);
	EXPECT_FLOAT_EQ (a.at (3, 3), 3.f);

	// Le systeme propre suit la nouvelle dimension.
	ASSERT_TRUE (a.SolveEigenSystem ());
	float values[4] = { -1.f, -1.f, -1.f, -1.f };
	a.GetEigenValues (values);
	for (int i = 0; i < 4; i++)
		EXPECT_FLOAT_EQ (values[i], 4.f - i);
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

// ---------------------------------------------------------------------------
//  Matrices degenerees : refus par la valeur de retour, sorties inchangees.
// ---------------------------------------------------------------------------

namespace
{
const solve_linear_system_method kMethods[] = { SOLVE_LINEAR_SYSTEM_LU_DECOMPOSITION,
                                                SOLVE_LINEAR_SYSTEM_GAUSS_JORDAN };

void ExpectRefused (int n, std::vector<float> m)
{
	SquareMatrixf A (n, m.data ());
	for (solve_linear_system_method method : kMethods)
	{
		SCOPED_TRACE (method);
		std::vector<float> b ((size_t)n, 1.f), x ((size_t)n, 42.f);
		EXPECT_EQ (A.SolveLinearSystem (b.data (), x.data (), method), 0);
		EXPECT_EQ (b, std::vector<float> ((size_t)n, 1.f));
		EXPECT_EQ (x, std::vector<float> ((size_t)n, 42.f));
	}

	SquareMatrixf inverse (n);
	EXPECT_FALSE (A.GetInverse (inverse));
	EXPECT_TRUE (inverse == SquareMatrixf (n));

	SquareMatrixf reduced (A);
	std::vector<float> b ((size_t)n, 1.f);
	EXPECT_FALSE (reduced.gaussj (b.data ()));
}
}

TEST(TEST_cgmath_tsquarematrix, NullMatrixIsRefused)
{
	ExpectRefused (7, std::vector<float> (49, 0.f));
	EXPECT_EQ (SquareMatrixf (7, std::vector<float> (49, 0.f).data ()).Determinant (), 0.f);
}

TEST(TEST_cgmath_tsquarematrix, NonFiniteMatrixIsRefused)
{
	const float inf = std::numeric_limits<float>::infinity ();
	const float nan = std::numeric_limits<float>::quiet_NaN ();
	ExpectRefused (7, std::vector<float> (49, nan));
	ExpectRefused (2, { 1.f, 0.f, nan, 1.f });
	ExpectRefused (2, { 1.f, 0.f, 0.f, inf });
}

TEST(TEST_cgmath_tsquarematrix, SingularMatrixIsRefusedAndHasNullDeterminant)
{
	// Rang 1, rang 2 dont le dernier pivot n'est nul qu'a l'arrondi pres, et la
	// meme a deux autres echelles.
	const std::vector<float> rank1 = { 1.f, 2.f, 2.f, 4.f };
	const std::vector<float> rank2 = { 0.1f, 0.2f, 0.3f,
	                                   0.4f, 0.5f, 0.6f,
	                                   0.7f, 0.8f, 0.9f };
	ExpectRefused (2, rank1);
	for (float scale : { 1.f, 1e-6f, 1e6f })
	{
		SCOPED_TRACE (scale);
		std::vector<float> m (rank2);
		for (float &value : m) value *= scale;
		ExpectRefused (3, m);
		EXPECT_EQ (SquareMatrixf (3, m.data ()).Determinant (), 0.f);
	}
}

// Une matrice reguliere dont les lignes et les colonnes ont des ordres de grandeur
// tres differents n'est pas singuliere, meme si son determinant n'est pas
// representable.
TEST(TEST_cgmath_tsquarematrix, BadlyScaledRegularMatrixIsSolved)
{
	const float base[9] = { 4.f, 1.f, 0.f,
	                        1.f, 3.f, 1.f,
	                        0.f, 1.f, 2.f };
	const float scales[3] = { 1e-9f, 1e-6f, 1e-3f };
	const float expected[3] = { 1.f, 2.f, 3.f };   // x[i] * scales[i]
	float m[9], b[3];
	for (int i = 0; i < 3; i++)
	{
		b[i] = 0.f;
		for (int j = 0; j < 3; j++)
		{
			m[3*i+j] = base[3*i+j] * scales[i] * scales[j];
			b[i] += base[3*i+j] * scales[i] * expected[j];
		}
	}

	SquareMatrixf A (3, m);
	for (solve_linear_system_method method : kMethods)
	{
		SCOPED_TRACE (method);
		float right[3] = { b[0], b[1], b[2] };
		float x[3] = { 0.f, 0.f, 0.f };
		ASSERT_EQ (A.SolveLinearSystem (right, x, method), 1);
		for (int i = 0; i < 3; i++)
			EXPECT_NEAR (x[i] * scales[i], expected[i], 1e-4f);
	}
}

TEST(TEST_cgmath_tsquarematrix, SetInverseLeavesSingularMatrixUntouched)
{
	float m[4] = { 1.f, 2.f, 2.f, 4.f };
	SquareMatrixf A (2, m);
	const SquareMatrixf before (A);
	EXPECT_FALSE (A.SetInverse ());
	EXPECT_TRUE (A == before);
}

TEST(TEST_cgmath_tsquarematrix, InverseTimesMatrixIsIdentity)
{
	float m[9] = { 0.f, 2.f, 1.f,
	               3.f, 1.f, 0.f,
	               1.f, 1.f, 4.f };   // premier pivot nul : l'echange de lignes est requis
	SquareMatrixf A (3, m), inverse;
	ASSERT_TRUE (A.GetInverse (inverse));
	inverse *= A;
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			EXPECT_NEAR (inverse.at (i, j), i == j ? 1.f : 0.f, 1e-6f);
	EXPECT_NEAR (A.Determinant (), -22.f, 1e-4f);
}

TEST(TEST_cgmath_tsquarematrix, ProductAndSumIgnoreAnotherDimension)
{
	SquareMatrixf big = Make3x3 (1.f);
	const SquareMatrixf before (big);
	big *= SquareMatrixf (2);
	EXPECT_TRUE (big == before);
	big += SquareMatrixf (2);
	EXPECT_TRUE (big == before);
}

// Chaque paire verifie A v = lambda v avec |v| = 1, valeurs propres decroissantes.
TEST(TEST_cgmath_tsquarematrix, EigenSystemOfDenseSymmetricMatrix)
{
	float m[9] = { 4.f, 1.f, 2.f,
	               1.f, 3.f, 0.5f,
	               2.f, 0.5f, 5.f };
	SquareMatrixf A (3, m);
	ASSERT_TRUE (A.SolveEigenSystem ());
	const SquareMatrixf moved (std::move (A));   // le systeme propre suit la matrice
	SquareMatrixf B (moved);

	float values[3];
	B.GetEigenValues (values);
	EXPECT_GE (values[0], values[1]);
	EXPECT_GE (values[1], values[2]);
	for (int k = 0; k < 3; k++)
	{
		SCOPED_TRACE (k);
		float v[3], Av[3];
		B.GetEigenVector (k, v);
		B.Multiply (v, Av);
		EXPECT_NEAR (v[0]*v[0] + v[1]*v[1] + v[2]*v[2], 1.f, 1e-5f);
		for (int i = 0; i < 3; i++)
			EXPECT_NEAR (Av[i], values[k] * v[i], 1e-5f);
	}
}

TEST(TEST_cgmath_tsquarematrix, EigenSystemReportsNonConvergenceSilently)
{
	std::vector<float> m (9, std::numeric_limits<float>::quiet_NaN ());
	SquareMatrixf A (3, m.data ());
	testing::internal::CaptureStdout ();
	const bool solved = A.SolveEigenSystem ();
	EXPECT_EQ (testing::internal::GetCapturedStdout (), "");
	EXPECT_FALSE (solved);
}
