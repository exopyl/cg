#include <gtest/gtest.h>

#include "../src/cgmath/bernstein.h"

// ===========================================================================
//  binomialCoefficient : la table est bornee, et le refus le dit
// ===========================================================================
//
// La table interne est [21][21] : hors d'elle, le refus rend -1, la valeur que la
// table donne aux couples invalides (n < k).

TEST (TEST_cgmath_bernstein, the_table_is_read_correctly_inside_its_bounds)
{
	EXPECT_EQ (binomialCoefficient (0, 0), 1);
	EXPECT_EQ (binomialCoefficient (5, 2), 10);
	EXPECT_EQ (binomialCoefficient (10, 5), 252);
	// Le dernier couple valide, celui qui touche le bord sans le franchir.
	EXPECT_EQ (binomialCoefficient (20, 10), 184756);
	EXPECT_EQ (binomialCoefficient (20, 20), 1);
}

TEST (TEST_cgmath_bernstein, an_invalid_pair_below_the_diagonal_is_refused)
{
	// Comportement d'origine, conserve : n < k n'a pas de coefficient.
	EXPECT_EQ (binomialCoefficient (2, 5), -1);
	EXPECT_EQ (binomialCoefficient (0, 1), -1);
}

TEST (TEST_cgmath_bernstein, a_degree_past_the_table_is_refused_instead_of_read_outside)
{
	// 21 est le premier degre hors table.
	EXPECT_EQ (binomialCoefficient (21, 0), -1);
	EXPECT_EQ (binomialCoefficient (21, 21), -1);
	EXPECT_EQ (binomialCoefficient (100, 50), -1);

	// Et les negatifs.
	EXPECT_EQ (binomialCoefficient (-1, 0), -1);
	EXPECT_EQ (binomialCoefficient (5, -2), -1);
}

TEST (TEST_cgmath_bernstein, the_polynomial_partitions_unity_on_a_valid_degree)
{
	// Controle de sens sur bernsteinPolynomial, seul appelant du coefficient :
	// pour un degre donne, la somme des polynomes vaut 1 en tout point. Sans lui,
	// les cas ci-dessus ne diraient rien de l'usage reel de la table.
	for (float t : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f })
	{
		double sum = 0.0;
		for (int k = 0; k <= 6; ++k)
			sum += bernsteinPolynomial (6, k, t);
		EXPECT_NEAR (sum, 1.0, 1e-9) << "t = " << t;
	}
}
