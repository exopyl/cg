#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <memory>
#include <numeric>
#include <random>
#include <vector>

#include "../src/cgmath/common.h"

namespace {

std::vector<int> sortedIndices(std::vector<float> values)
{
	std::unique_ptr<int, decltype(&free)> indices(
		quicksort_indices(values.data(), (int)values.size()), &free);
	if (!indices)
		return {};
	return std::vector<int>(indices.get(), indices.get() + values.size());
}

const float kNan = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

}  // namespace

TEST(TEST_cgmath_common, quicksort_indices_orders_a_permutation)
{
	std::mt19937 rng(7u);
	std::uniform_real_distribution<float> value(-10.f, 10.f);
	std::vector<float> values(1000);
	for (float& v : values)
		v = value(rng);

	const std::vector<int> indices = sortedIndices(values);

	ASSERT_EQ(indices.size(), values.size());
	for (size_t i = 1; i < indices.size(); i++)
		EXPECT_LE(values[indices[i - 1]], values[indices[i]]);

	std::vector<int> identity(values.size());
	std::iota(identity.begin(), identity.end(), 0);
	EXPECT_TRUE(std::is_permutation(indices.begin(), indices.end(), identity.begin()));
}

TEST(TEST_cgmath_common, quicksort_indices_ranks_equal_values_by_index)
{
	const std::vector<int> expected = { 1, 3, 5, 0, 2, 4, 6 };
	EXPECT_EQ(sortedIndices({ 2.f, 1.f, 2.f, 1.f, 2.f, 1.f, 2.f }), expected);
}

// NaN compares false with everything: without an explicit rank, the values
// around it would not be sorted either.
TEST(TEST_cgmath_common, quicksort_indices_puts_nan_last)
{
	const std::vector<int> expected = { 5, 3, 1, 6, 0, 2, 4 };
	EXPECT_EQ(sortedIndices({ kNan, 2.f, kNan, 1.f, kNan, -kInf, kInf }), expected);
}

TEST(TEST_cgmath_common, quicksort_indices_accepts_a_single_value)
{
	EXPECT_EQ(sortedIndices({ 3.f }), std::vector<int>{ 0 });
}

TEST(TEST_cgmath_common, sign_is_evaluated_in_the_type_of_its_argument)
{
	EXPECT_EQ(sign(1e-60), 1);
	EXPECT_EQ(sign(-1e-60), -1);
	EXPECT_EQ(sign(0.0), 0);
	EXPECT_EQ(sign(-0.0f), 0);
	EXPECT_EQ(sign(-3), -1);
	EXPECT_EQ(sign(kNan), 0);
}

TEST(TEST_cgmath_common, output_1array_survives_an_unwritable_path)
{
	float values[2] = { 1.f, 2.f };
	output_1array(values, 2, "./no_such_directory/output.dat");
}

TEST(TEST_cgmath_common, smoothstep_is_clamped_and_symmetric)
{
	EXPECT_FLOAT_EQ(smoothstep(1.f, 3.f, 0.f), 0.f);
	EXPECT_FLOAT_EQ(smoothstep(1.f, 3.f, 4.f), 1.f);
	EXPECT_FLOAT_EQ(smoothstep(1.f, 3.f, 2.f), 0.5f);
	EXPECT_FLOAT_EQ(smoothstep(1.f, 3.f, 1.5f), 0.15625f);
}

TEST(TEST_cgmath_common, interpolations_pass_through_their_end_points)
{
	EXPECT_FLOAT_EQ(interpolation_linear(2.f, 6.f, 0.25f), 3.f);
	EXPECT_FLOAT_EQ(interpolation_cosine(2.f, 6.f, 0.f), 2.f);
	EXPECT_FLOAT_EQ(interpolation_cosine(2.f, 6.f, 1.f), 6.f);
	EXPECT_FLOAT_EQ(interpolation_cubic(1.f, 2.f, 6.f, 9.f, 0.f), 2.f);
	EXPECT_FLOAT_EQ(interpolation_cubic(1.f, 2.f, 6.f, 9.f, 1.f), 6.f);
}
