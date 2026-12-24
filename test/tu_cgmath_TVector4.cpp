#include <gtest/gtest.h>
#include <type_traits>

#include "../src/cgmath/TVector4.h"

// Un scalaire seul est ambigu (quatre composantes, ou x seulement) : refuse.
static_assert(!std::is_constructible<Vector4f, float>::value, "TVector4(scalaire) doit rester interdit");
static_assert(!std::is_convertible<float, Vector4f>::value, "TVector4(scalaire) doit rester interdit");

TEST(TEST_cgmath_TVector4, Construction)
{
	EXPECT_TRUE(Vector4f() == Vector4f(0.f, 0.f, 0.f, 0.f));
	EXPECT_TRUE(Vector4f(1.f, 2.f) == Vector4f(1.f, 2.f, 0.f, 0.f));
	EXPECT_TRUE(Vector4f(Vector3f(1.f, 2.f, 3.f)) == Vector4f(1.f, 2.f, 3.f, 1.f));
	EXPECT_TRUE(Vector4f(Vector3f(1.f, 2.f, 3.f), 0.f) == Vector4f(1.f, 2.f, 3.f, 0.f));
}

TEST(TEST_cgmath_TVector4, ConstructAndAccess)
{
	Vector4f v(1.f, 2.f, 3.f, 4.f);
	EXPECT_FLOAT_EQ(v.x, 1.f);
	EXPECT_FLOAT_EQ(v.y, 2.f);
	EXPECT_FLOAT_EQ(v.z, 3.f);
	EXPECT_FLOAT_EQ(v.w, 4.f);
	EXPECT_FLOAT_EQ(v[2], 3.f);
}

TEST(TEST_cgmath_TVector4, Arithmetic)
{
	Vector4f a(1.f, 2.f, 3.f, 4.f);
	Vector4f b(5.f, 6.f, 7.f, 8.f);

	Vector4f s = a + b;
	EXPECT_FLOAT_EQ(s.x, 6.f);
	EXPECT_FLOAT_EQ(s.w, 12.f);

	Vector4f d = b - a;
	EXPECT_FLOAT_EQ(d.x, 4.f);
	EXPECT_FLOAT_EQ(d.w, 4.f);

	Vector4f m = a * 2.f;
	EXPECT_FLOAT_EQ(m.x, 2.f);
	EXPECT_FLOAT_EQ(m.w, 8.f);
}

// Comparaisons sur des operandes const : elles comparent les composantes, pas les
// adresses (operator const float*() ne doit pas etre retenu).
TEST(TEST_cgmath_TVector4, EqualityOnConstOperands)
{
    const Vector4f a(1.f, 2.f, 3.f, 4.f);
    const Vector4f b(1.f, 2.f, 3.f, 4.f);
    const Vector4f c(1.f, 2.f, 3.f, 5.f);
    Vector4f m(1.f, 2.f, 3.f, 4.f);
    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a != b);
    EXPECT_FALSE(a == c);
    EXPECT_TRUE(a != c);
    EXPECT_TRUE(a == m);
    EXPECT_FALSE(a != m);
    EXPECT_TRUE(m == a);
    EXPECT_FALSE(c == m);
    EXPECT_TRUE(c != m);
    EXPECT_TRUE(a == a);
}

// Les operateurs composes rendent l'objet lui-meme : un enchainement s'y accumule.
TEST(TEST_cgmath_TVector4, CompoundOperatorsReturnTheObject)
{
	const Vector4f one(1.f, 1.f, 1.f, 1.f);
	Vector4f v(1.f, 2.f, 3.f, 4.f);

	(v -= one) -= one;
	EXPECT_TRUE(v == Vector4f(-1.f, 0.f, 1.f, 2.f));
	(v *= 2.f) *= 3.f;
	EXPECT_TRUE(v == Vector4f(-6.f, 0.f, 6.f, 12.f));
	(v /= 2.f) /= 3.f;
	EXPECT_TRUE(v == Vector4f(-1.f, 0.f, 1.f, 2.f));
	v.Clamp(0.f, 1.f) += one;
	EXPECT_TRUE(v == Vector4f(1.f, 1.f, 2.f, 2.f));
}

TEST(TEST_cgmath_TVector4, DivisionByZero)
{
	const Vector4f v(1.f, 2.f, 3.f, 4.f);
	EXPECT_TRUE(v / 0.f == Vector4f());
	Vector4f w(v);
	w /= 0.f;
	EXPECT_TRUE(w == v);
}
