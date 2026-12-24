#pragma once
#include <cstddef>
#include <iosfwd>   // operator<< / >> : gabarits sur le flux, corps compile a l'usage seulement
#include <type_traits>

#include "TVector3.h"

template <class TValue>
class TVector4
{
public:
	constexpr TVector4() noexcept
		: x (0), y (0), z (0), w (0) {}

	constexpr TVector4(TValue _x, TValue _y, TValue _z = 0, TValue _w = 0) noexcept
		: x (_x), y (_y), z (_z), w (_w) {}

	// Un scalaire seul ne dit pas s'il remplit les quatre composantes ou x
	// seulement : ecrire Set (s) ou les quatre composantes. La suppression est
	// explicite parce qu'un scalaire se convertirait sinon en TVector3.
	TVector4(TValue) = delete;

	constexpr TVector4(const TVector3<TValue> &src, const TValue _w = 1) noexcept
		: x (src.x), y (src.y), z (src.z), w (_w) {}

	TVector4(TValue *mat)
	{
		x = mat[0];
		y = mat[1];
		z = mat[2];
		w = mat[3];
	}

	// Regle de zero, comme TVector3 : ni destructeur, ni copie ecrits a la main.

	//
	// Operators
	//

	inline operator const TValue*() const
	{
		return &x;
	}

	inline operator TValue*()
	{
		return &x;
	}

	// Selection de membre, et non arithmetique de pointeur : `&x` ne designe qu'un
	// seul TValue, donc `((TValue*)&x)[i]` lirait au-dela de l'objet. Un indice hors
	// [0,3] rabat sur x.
	inline constexpr const TValue  operator[](int i) const
	{
		return (i == 1) ? y : ((i == 2) ? z : ((i == 3) ? w : x));
	}

	inline constexpr TValue &operator[](int i)
	{
		return (i == 1) ? y : ((i == 2) ? z : ((i == 3) ? w : x));
	}

	inline constexpr TVector4<TValue> &operator = (const TVector3<TValue> &src) noexcept
	{
		x = src.x;
		y = src.y;
		z = src.z;
		w = 1.0f;
		return *this;
	}

	inline constexpr TVector4<TValue> operator + (const TVector4<TValue> &right) const noexcept
	{
		return TVector4<TValue>(right.x + x, right.y + y, right.z + z, right.w + w );
	}

	inline constexpr TVector4<TValue> operator - (const TVector4<TValue>  &right) const noexcept
	{
		return TVector4<TValue>(-right.x + x, -right.y + y, -right.z + z, -right.w + w );
	}

	inline constexpr TVector4<TValue> operator * (const TValue s) const noexcept
	{
		return TVector4<TValue>(x*s, y*s, z*s, w*s);
	}

	// Division par zero : rend le vecteur nul, sans signal. L'appelant qui doit
	// distinguer ce cas teste s avant.
	inline constexpr TVector4<TValue> operator / (const TValue s) const noexcept
	{
		return s ? TVector4<TValue>(x/s, y/s, z/s, w/s) : TVector4<TValue>(0, 0, 0, 0);
	}

	inline constexpr TVector4<TValue> &operator += (const TVector4<TValue> &right) noexcept
	{
		x += right.x;
		y += right.y;
		z += right.z;
		w += right.w;
		return *this;
	}

	inline constexpr TVector4<TValue> &operator -= (const TVector4<TValue> &right) noexcept
	{
		x -= right.x;
		y -= right.y;
		z -= right.z;
		w -= right.w;
		return *this;
	}

	inline constexpr TVector4<TValue> &Clamp(const TValue min, const TValue max) noexcept
	{
		x = (x < min) ? min : (x > max) ? max : x;
		y = (y < min) ? min : (y > max) ? max : y;
		z = (z < min) ? min : (z > max) ? max : z;
		w = (w < min) ? min : (w > max) ? max : w;
		return *this;
	}

	inline constexpr TVector4<TValue> &operator *= (const TValue s) noexcept
	{
		x *= s;
		y *= s;
		z *= s;
		w *= s;
		return *this;
	} 

	// Division par zero : laisse le vecteur inchange, sans signal. L'appelant qui doit
	// distinguer ce cas teste s avant.
	inline constexpr TVector4<TValue> &operator /= (const TValue s) noexcept
	{
		if(s)
		{
			x /= s;
			y /= s;
			z /= s;
			w /= s;
		}
		return *this;
	}

	// const : voir TVector2::operator==.
	inline constexpr bool operator == (const TVector4<TValue> &right) const noexcept
	{
		return (
			x == right.x &&
			y == right.y &&
			z == right.z &&
			w == right.w
			);
	}

	constexpr bool operator != (const TVector4<TValue> &right) const noexcept
	{
		return !(
			x == right.x &&
			y == right.y &&
			z == right.z &&
			w == right.w
			);
	}

	//
	// Set
	//

	inline void Set(TValue xyzw)
	{
		x = y = z = w = xyzw;
	}

	inline void Set(TValue _x, TValue _y, TValue _z, TValue _w)
	{
		x = _x;
		y = _y;
		z = _z;
		w = _w;
	}

	inline void Set(const TVector4<TValue> &src)
	{
		x = src.x;
		y = src.y;
		z = src.z;
		w = src.w;   
	}

	inline void Set(const TVector3<TValue>  &src, const TValue _w = 1)
	{
		x = src.x;
		y = src.y;
		z = src.z;
		w = _w;   
	}

	//
	// IOstream
	//

	template <class CharT, class Traits>
	friend std::basic_ostream<CharT, Traits> & operator << ( std::basic_ostream<CharT, Traits> & out, const TVector4<TValue> &right)
	{
		return out << "( " << right.x << " , " << right.y << " , " << right.z << " , " << right.w << " )";
	}

	template <class CharT, class Traits>
	friend std::basic_istream<CharT, Traits> & operator >> (std::basic_istream<CharT, Traits> & in, TVector4<TValue> &right)
	{
		return in >> right.x >> right.y >> right.z >> right.w;
	}

public:

    TValue x, y, z, w;
};

// Meme promesse de disposition memoire que TVector3 : `&x` publie comme base d'un
// tableau de 4 scalaires par les conversions implicites (TMatrix4, code OpenGL).
static_assert (sizeof (TVector4<float>)  == 4 * sizeof (float),  "TVector4<float> : padding interdit");
static_assert (sizeof (TVector4<double>) == 4 * sizeof (double), "TVector4<double> : padding interdit");
static_assert (offsetof (TVector4<float>, w) == 3 * sizeof (float), "TVector4<float> : w mal place");
static_assert (std::is_standard_layout_v<TVector4<float>>,        "TVector4 : standard-layout requis");
static_assert (std::is_trivially_copyable_v<TVector4<float>>,     "TVector4 : regle de zero");

typedef TVector4<int   > Vector4i;
typedef TVector4<float > Vector4f;
typedef TVector4<double> Vector4d;
typedef TVector4<float > Vector4;
