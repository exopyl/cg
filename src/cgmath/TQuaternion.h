#pragma once
#include "common.h"
#include <cfloat>
#include "TVector3.h"

#include <cmath>
#include <cstddef>
#include <iosfwd>   // operator<< / >> : gabarits sur le flux, corps compile a l'usage seulement
#include <type_traits>

template <class TValue>
class TQuaternion
{
 public:

	 //
	 // Constructors
	 //
	 
	 // Quaternion nul (0, 0, 0, 0), et non la rotation identite (0, 0, 0, 1).
	 TQuaternion ()
	 {
		 Set (0., 0., 0., 0.);
	 }

	 // Constructor : Initializes to (_i, _j, _k, _r)
	 TQuaternion (TValue _i, TValue _j, TValue _k, TValue _r)
	 {
		 Set (_i, _j, _k, _r);
	 }

	 // Constructor : rotation matrix
	 TQuaternion (TValue *m)
	 {
		TValue s;

		// trace
		TValue trace = 1 + m[0] + m[5] + m[10];
		if (trace > FLT_EPSILON)
		{
			s = 2.0 * std::sqrt (trace);
			x = (m[9] - m[6]) / s;
			y = (m[2] - m[8]) / s;
			z = (m[4] - m[1]) / s;
			w = 0.25 * s;
			return;
		}
		// what is the greatest value on the diagonal
		if (m[0] > m[5] && m[0] > m[10])
		{
			s = 2.0 * std::sqrt (1.0 + m[0] - m[5] - m[10]);
			x = 0.25 * s;
			y = (m[4] + m[1]) / s;
			z = (m[2] + m[8]) / s;
			w = (m[9] - m[6]) / s;
		}
		else if (m[5] > m[10])
		{
			s = 2.0 * std::sqrt (1.0 + m[5] - m[0] - m[10]);
			x = (m[4] + m[1]) / s;
			y = 0.25 * s;
			z = (m[9] + m[6]) / s;
			w = (m[2] - m[8]) / s;
		}
		else
		{
			s = 2.0 * std::sqrt (1.0 + m[10] - m[0] - m[5]);
			x = (m[2] + m[8]) / s;
			y = (m[9] + m[6]) / s;
			z = 0.25 * s;
			w = (m[4] - m[1]) / s;
		}
	 }

	 // Constructor : Initializes with the vector axis
	 // and the angle alpha (expressed in radian).
	 // It generates a rotation around this axis with
	 // the angle alpha.
	 TQuaternion (TVector3<TValue> axis, TValue alpha)
	 {
		axis.Normalize ();
		TValue sina = (TValue)std::sin (alpha/2.0);
		TValue cosa = (TValue)std::cos (alpha/2.0);
		w = cosa;
		x = axis.x * sina;
		y = axis.y * sina;
		z = axis.z * sina;
	 }

	// Regle de zero : ni destructeur, ni copie ecrits a la main.

	void Set (const TValue _x, const TValue _y, const TValue _z, const TValue _w)
	{
		x = _x;
		y = _y;
		z = _z;
		w = _w;
	}

	//
	// Operations
	//

	inline TQuaternion<TValue>  operator+  (const TQuaternion<TValue> &q) const
	{
		return TQuaternion (x+q.x, y+q.y, z+q.z, w+q.w);
	}

	inline TQuaternion<TValue> &operator+= (const TQuaternion<TValue> &q)
	{
		TQuaternion<TValue> res = *this + q;
		*this = res;
		return *this;
	}

	inline TQuaternion<TValue>  operator-  (const TQuaternion<TValue> &q) const
	{
		return TQuaternion (x-q.x, y-q.y, z-q.z, w-q.w);
	}

	inline TQuaternion<TValue> &operator-= (const TQuaternion<TValue> &q)
	{
		TQuaternion<TValue> res = *this - q;
		*this = res;
		return *this;
	}

	inline TQuaternion<TValue>  operator*  (const TValue d) const
	{
		return TQuaternion (d*x, d*y, d*z, d*w);
	}

	inline TQuaternion<TValue>  operator*  (const TQuaternion<TValue> &q) const
	{
		TValue r1=w, r2=q.w;
		TValue u1=x, u2=q.x;
		TValue v1=y, v2=q.y;
		TValue w1=z, w2=q.z;

		return TQuaternion<TValue> (	r1*u2+r2*u1+v1*w2-w1*v2,
									r1*v2-u1*w2+v1*r2+w1*u2,
									r1*w2+u1*v2-u2*v1+r2*w1,
									r1*r2-u1*u2-v1*v2-w1*w2		);
	}

	inline TQuaternion<TValue> &operator*= (const TQuaternion<TValue> &q)
	{
		TQuaternion res = *this * q;
		*this = res;
		return *this;
	}

	inline TQuaternion<TValue>  operator/  (const TValue d) const
	{
		return TQuaternion<TValue> (x/d, y/d, z/d, w/d);
	}

	// const : voir TVector2::operator==.
	bool operator== (const TQuaternion &s) const noexcept
	{
		return ( x == s.x && y == s.y && z == s.z && w == s.w );
	}

	bool operator!= (const TQuaternion &q) const noexcept
	{
		return !(*this == q);
	}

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
	// [0,3] rabat sur w.
	inline constexpr const TValue  operator[](int i) const
	{
		return (i == 0) ? x : ((i == 1) ? y : ((i == 2) ? z : w));
	}

	inline constexpr TValue &operator[](int i)
	{
		return (i == 0) ? x : ((i == 1) ? y : ((i == 2) ? z : w));
	}

	void Conjugate (void)
	{
		Set (-x, -y, -z, w);
	}

	TQuaternion<TValue> GetConjugate (void) const
	{
		return TQuaternion (-x, -y, -z, w);
	}

	bool IsUnit (void) const
	{
		return (Length() == 1.0)?true:false;
	}

	TValue Length (void) const
	{
		return std::sqrt (w*w + x*x + y*y + z*z);
	}

	// Inverse : conjugue / |q|^2. Un quaternion nul n'a pas d'inverse : rend (0, 0, 0, 0).
	TQuaternion<TValue> GetInverse (void) const
	{
		const TValue norm2 = w*w + x*x + y*y + z*z;
		if (norm2 == TValue (0))
			return TQuaternion<TValue> (0, 0, 0, 0);
		TQuaternion<TValue> res = GetConjugate();
		res = res / norm2;
		return res;
	}

	// Un quaternion nul reste nul.
	void Normalize (void)
	{
		const TValue l = Length();
		if (l == TValue (0))
			return;
		TValue invl = (TValue) 1.0 / l;
		x *= invl;  y *= invl;  z *= invl; w *= invl;
	}

	void get_parameters (TValue *_x, TValue *_y, TValue *_z, TValue *_w) const
	{
		*_x = x; *_y = y; *_z = z; *_w = w;
	}

	// Spherical Linear intERPolation
	// SLERP (p,q,t,theta) = ( p sin((1-t)theta)+q sin(t theta) ) / sin (theta)
	//
	// q et -q representant la meme rotation, on prend le PLUS COURT chemin
	// (cos theta >= 0). cos theta est borne avant acos. Aux petits angles,
	// interpolation lineaire renormalisee.
	void slerp (const TQuaternion<TValue>* p, const TQuaternion<TValue>* q, TValue t)
	{
		TValue qx = q->x, qy = q->y, qz = q->z, qw = q->w;

		// Calculate angle beteen them.
		TValue costheta = p->w * qw + p->x * qx + p->y * qy + p->z * qz;
		if (costheta < TValue (0))
		{
			qx = -qx; qy = -qy; qz = -qz; qw = -qw;
			costheta = -costheta;
		}
		if (costheta > TValue (1))
			costheta = TValue (1);

		TValue ratioA, ratioB;
		const TValue theta = std::acos (costheta);
		const TValue sinTheta = std::sin (theta);
		if (sinTheta < TValue (0.001))
		{
			// Quasi alignes : interpolation lineaire, renormalisee plus bas.
			ratioA = TValue (1) - t;
			ratioB = t;
		}
		else
		{
			ratioA = std::sin ((TValue (1) - t) * theta) / sinTheta;
			ratioB = std::sin (t * theta) / sinTheta;
		}

		Set (
			(p->x * ratioA + qx * ratioB),
			(p->y * ratioA + qy * ratioB),
			(p->z * ratioA + qz * ratioB),
			(p->w * ratioA + qw * ratioB)
			);
		if (sinTheta < TValue (0.001))
		{
			const TValue l = Length ();
			if (l > TValue (0))
			{
				x /= l; y /= l; z /= l; w /= l;
			}
		}
	}

	// quaternion as a rotation
	// Apply a rotation, represented by the quaternion, to a vector.
	// \param dest : the result of the rotation.
	// \param orig : the initial coordinates of the vector.
	void rotate (TVector3<TValue> &dest, TVector3<TValue> orig) const
	{
		TQuaternion q(orig.x, orig.y, orig.z, 0.0);
		TQuaternion quat_pt_rotated = *this * q * GetInverse();
		dest.Set (quat_pt_rotated.x, quat_pt_rotated.y, quat_pt_rotated.z);
	}

	// Matrice 4x4 de la rotation, rangee PAR LIGNES : l'element (ligne, colonne)
	// est m[4*ligne+colonne], et p' = M p. OpenGL et TMatrix4 (par defaut) lisent
	// par colonnes : sans transposition, ils y lisent la rotation inverse.
	void get_matrix_rotation (float *m) const
	{
		m[0]  = 1 - 2 * (y*y + z*z);
		m[1]  =     2 * (x*y - z*w);
		m[2]  =     2 * (x*z + y*w);
		m[3]  = 0.0;

		m[4]  =     2 * (x*y + z*w);
		m[5]  = 1 - 2 * (x*x + z*z);
		m[6]  =     2 * (y*z - x*w);
		m[7]  = 0.0;

		m[8]  =     2 * (x*z - y*w);
		m[9]  =     2 * (y*z + x*w);
		m[10] = 1 - 2 * (x*x + y*y);
		m[11] = 0.0;

		m[12] = 0.0;
		m[13] = 0.0;
		m[14] = 0.0;
		m[15] = 1.0;
	}

	// Gets the axis and the angle of the rotation represented by the quaternion.
	// Le quaternion n'a pas a etre unitaire. L'axe est unitaire et l'angle dans
	// [0, 2 pi] ; l'axe est nul quand la partie imaginaire l'est (axe indefini).
	// atan2 garde sa precision aux petits angles, ou acos (w) la perd.
	void get_axis_angle (TVector3<TValue> &axis, TValue *alpha) const
	{
		axis.Set (x, y, z);
		*alpha = (TValue)2.0 * std::atan2 (axis.getLength (), w);
		axis.Normalize ();
	}

	//
	// IOstream
	//

	template <class CharT, class Traits>
	friend std::basic_ostream<CharT, Traits> & operator << ( std::basic_ostream<CharT, Traits> & out, const TQuaternion<TValue> &right)
	{
		return out << "TQuaternion ( " << right.x << " , " << right.y << " , " << right.z << " , " << right.w <<" )";
	}

	template <class CharT, class Traits>
	friend std::basic_istream<CharT, Traits> & operator >> (std::basic_istream<CharT, Traits> & in, TQuaternion<TValue> &right)
	{
		return in >> right.x >> right.y >> right.z >> right.w;
	}

 public:
  TValue x, y, z, w;
};

// Meme promesse de disposition memoire que TVector3 : `&x` publie comme base d'un
// tableau de 4 scalaires par les conversions implicites ci-dessus. Verifiee, pas
// supposee -- sans quoi operator[] et ces conversions pourraient diverger
// silencieusement si l'ordre des membres changeait.
static_assert (sizeof (TQuaternion<float>)  == 4 * sizeof (float),  "TQuaternion<float> : padding interdit");
static_assert (sizeof (TQuaternion<double>) == 4 * sizeof (double), "TQuaternion<double> : padding interdit");
static_assert (offsetof (TQuaternion<float>, w) == 3 * sizeof (float), "TQuaternion<float> : w mal place");
static_assert (std::is_standard_layout_v<TQuaternion<float>>,       "TQuaternion : standard-layout requis");
static_assert (std::is_trivially_copyable_v<TQuaternion<float>>,    "TQuaternion : regle de zero");

typedef TQuaternion<float>		Quaternionf;
typedef TQuaternion<double>		Quaterniond;
typedef TQuaternion<float>		Quaternion;
