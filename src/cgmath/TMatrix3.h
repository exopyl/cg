#pragma once
#include "TVector3.h"
#include "common.h"

#include <cmath>
#include <cstring>
#include <iosfwd>   // operator<< / >> : gabarits sur le flux, corps compile a l'usage seulement

// TMatrix3[n][m] addresses the following element :
// n = row
// m = column
// ie
// m_Mat[0][0] m_Mat[0][1] m_Mat[0][2]
// m_Mat[1][0] m_Mat[1][1] m_Mat[1][2]
// m_Mat[2][0] m_Mat[2][1] m_Mat[2][2]

template <class TValue>
class TMatrix3 
{
public:

	//
	// Constructors
	//

	TMatrix3<TValue>()
	{
		SetIdentity();
	}

	TMatrix3<TValue>(TValue *mat)
	{
		std::memcpy( m_Mat, mat, 9*sizeof(TValue) );
	}

	TMatrix3<TValue>(
				TValue m0, TValue m3, TValue m6,
				TValue m1, TValue m4, TValue m7,
				TValue m2, TValue m5, TValue m8
				)
	{
		m_Mat[0][0]=m0; m_Mat[0][1]=m3; m_Mat[0][2]=m6;
		m_Mat[1][0]=m1; m_Mat[1][1]=m4; m_Mat[1][2]=m7;
		m_Mat[2][0]=m2; m_Mat[2][1]=m5; m_Mat[2][2]=m8;
	}

	// Rule of zero: m_Mat is a plain array, so the implicit destructor, copy/move
	// ctors and copy/move assignment are all correct and keep TMatrix3 trivially
	// copyable. (A user empty ~TMatrix3 + hand-written operator= used to defeat
	// that for no reason.)

	//
	// Operators
	//

	inline TMatrix3<TValue>& operator=(TValue *mat)
	{
		std::memcpy( m_Mat, mat, 9*sizeof(TValue) );
		return *this;
	}

	inline bool operator==(const TMatrix3<TValue> &right) const
	{
		for (int i=0; i<3; i++) 
			for (int j=0; j<3; j++) 
				if ( m_Mat[i][j] != right.m_Mat[i][j] )
					return false;

		return true;
	}

	inline bool operator!=(const TMatrix3<TValue> &right) const
	{
		for (int i=0; i<3; i++) 
			for (int j=0; j<3; j++) 
				if ( m_Mat[i][j] != right.m_Mat[i][j] )
					return true;

		return false;
	}

	inline TMatrix3<TValue>& operator+=(const TMatrix3<TValue>& right)
	{
		TMatrix3<TValue> res;

		for (int i=0; i<3; i++) 
			for (int j=0; j<3; j++) 
				res.m_Mat[i][j] = m_Mat[i][j] + right.m_Mat[i][j];

		*this = res;
		return *this;
	}

	inline TMatrix3<TValue>& operator*=(const TMatrix3<TValue>& right)
	{
		TMatrix3<TValue> res;
		int i,j,k;

		for (i=0; i<3; i++) 
			for (j=0; j<3; j++) 
			{
				res.m_Mat[i][j] = 0.0;
				for (k=0; k<3; k++) 
					res.m_Mat[i][j] += m_Mat[i][k] * (right.m_Mat[k][j]);
			}

		*this = res;
		return *this;
	}

	inline TMatrix3<TValue>& operator*= (TValue s)
	{
		for (int i=0; i<3; i++) 
			for (int j=0; j<3; j++) 
				m_Mat[i][j] *= s;

		return *this;
	}

	inline TMatrix3<TValue> operator* (TValue s) const noexcept
	{
		return TMatrix3<TValue>(m_Mat[0][0]*s, m_Mat[0][1]*s, m_Mat[0][2]*s,
	m_Mat[1][0]*s, m_Mat[1][1]*s, m_Mat[1][2]*s,
	   m_Mat[2][0]*s, m_Mat[2][1]*s, m_Mat[2][2]*s);
		}


	TMatrix3<TValue> operator* (const TMatrix3<TValue>& right) const
	{
	TMatrix3<TValue> res;
	int i,j,k;
		
		for (i=0; i<3; i++) 
			for (j=0; j<3; j++) 
			{
				res.m_Mat[i][j] = 0.0;
				for (k=0; k<3; k++) 
					res.m_Mat[i][j] += m_Mat[i][k] * (right.m_Mat[k][j]);
			}

	return res;
	}

	//
	// Set
	//

	inline void SetIdentity(void)
	{
		m_Mat[0][0]=1; m_Mat[0][1]=0; m_Mat[0][2]=0;
		m_Mat[1][0]=0; m_Mat[1][1]=1; m_Mat[1][2]=0;
		m_Mat[2][0]=0; m_Mat[2][1]=0; m_Mat[2][2]=1;
	}

	inline void Set(
				TValue m0, TValue m3, TValue m6,
				TValue m1, TValue m4, TValue m7,
				TValue m2, TValue m5, TValue m8
				)
	{
		m_Mat[0][0]=m0; m_Mat[0][1]=m3; m_Mat[0][2]=m6;
		m_Mat[1][0]=m1; m_Mat[1][1]=m4; m_Mat[1][2]=m7;
		m_Mat[2][0]=m2; m_Mat[2][1]=m5; m_Mat[2][2]=m8;
	}

	// Multiply(TValue*) A ETE RETIRE : il rendait un pointeur vers `res`, une
	// variable LOCALE detruite au retour -- comportement indefini arme, dans une
	// methode que personne n'appelait. Le cast final vers TMatrix3 n'avait pas
	// davantage de sens. La multiplication en place se fait par `*this = *this * m`,
	// que l'operateur * couvre et que les tests exercent.


	//
	// ROTATION
	//

	/*! Create a rotation matrice
	\param angle - Angle value for the rotation
	\param x - X value rotation vector
	\param y - Y Value rotation vector
	\param z - Z Value rotation vector
	*/
	inline void SetRotation( TValue angle, TValue x, TValue y, TValue z )
	{
		TValue length;
		TValue c,s,t;
		TValue theta = M_PI*angle/180.;//RS_DEGTORAD(angle);
		
		// Normalize
		length = std::sqrt(x*x + y*y + z*z);
		
		// Too close to 0, can't make a normalized vector
		if (length < 0.000001f)
			return;
		
		x /= length; y /= length; z /= length;
		
		// Do the trig
		c = std::cos(theta);
		s = std::sin(theta);
		t = 1-c;   
		
		// Build the rotation matrix
		m_Mat[0][0] = t*x*x + c;   m_Mat[0][1] = t*x*y - s*z; m_Mat[0][2] = t*x*z + s*y;
		m_Mat[1][0] = t*x*y + s*z; m_Mat[1][1] = t*y*y + c;   m_Mat[1][2] = t*y*z - s*x;
		m_Mat[2][0] = t*x*z - s*y; m_Mat[2][1] = t*y*z + s*x; m_Mat[2][2] = t*z*z + c;
	}

	/*! Create a rotation matrice
	\param angle - Angle value for the rotation
	\param x - X value rotation vector
	\param y - Y Value rotation vector
	\param z - Z Value rotation vector
	*/
	void SetRotation( TValue angle, TVector3<TValue> vRot )
	{
		SetRotation( angle, vRot.x, vRot.y, vRot.z );
	}

	/*! Create a rotation matrice around a single axis
	\param angle - Angle value for the rotation around X Axis
	*/
	void SetRotation_X( TValue angle )
	{
		TValue s = (TValue)std::sin(((angle)*M_PI/180.));
		TValue c = (TValue)std::cos(((angle)*M_PI/180.));

		SetIdentity();

		m_Mat[1][1] =  c;   m_Mat[1][2] = -s;
		m_Mat[2][1] =  s;   m_Mat[2][2] =  c;
	}

	/*! Create a rotation matrice around a single axis
	\param angle - Angle value for the rotation around Y Axis
	*/
	void SetRotation_Y( TValue angle )
	{
		TValue s = (TValue)std::sin(((angle)*M_PI/180.));
		TValue c = (TValue)std::cos(((angle)*M_PI/180.));

		SetIdentity();

		m_Mat[0][0] =  c;   m_Mat[0][2] =  s;
		m_Mat[2][0] = -s;   m_Mat[2][2] =  c;
	}

	/*! Create a rotation matrice around a single axis
	\param angle - Angle value for the rotation around Z Axis
	*/
	void SetRotation_Z( TValue angle )
	{
		TValue s = (TValue)std::sin(((angle)*M_PI/180.));
		TValue c = (TValue)std::cos(((angle)*M_PI/180.));

		SetIdentity();

		m_Mat[0][0] =  c;   m_Mat[0][1] = -s;
		m_Mat[1][0] =  s;   m_Mat[1][1] =  c;
	}
	//
	// ROTATION - END
	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
	// TRANSFORMATION
	//
	/*! Set the values for scaling
	\
	*/
	inline void SetScale( TValue x, TValue y, TValue z )
	{
		m_Mat[0][0] = x;
		m_Mat[1][1] = y;
		m_Mat[2][2] = z;
	}

	/*! Transform a point or a vector using the matrix (Rotation scale and translation)
	\param vec - The point/vector to transform
	*/
	inline void TransformPoint( TVector3<TValue> &vec ) const noexcept
	{
		TValue x = vec.x;
		TValue y = vec.y;
		TValue z = vec.z;

		//Since it's a point we are computing using the translation
		vec.x = x * m_Mat[0][0] + y * m_Mat[0][1] + z * m_Mat[0][2];
		vec.y = x * m_Mat[1][0] + y * m_Mat[1][1] + z * m_Mat[1][2];
		vec.z = x * m_Mat[2][0] + y * m_Mat[2][1] + z * m_Mat[2][2];
	}

	//Exactly the same function as above in the form of operator
	inline friend TVector3<TValue> operator* (const TMatrix3<TValue> &mat,const TVector3<TValue> &t)
	{
		return TVector3<TValue>(
				mat.m_Mat[0][0]*t.x + mat.m_Mat[0][1]*t.y + mat.m_Mat[0][2]*t.z,
				mat.m_Mat[1][0]*t.x + mat.m_Mat[1][1]*t.y + mat.m_Mat[1][2]*t.z,
				mat.m_Mat[2][0]*t.x + mat.m_Mat[2][1]*t.y + mat.m_Mat[2][2]*t.z
				);
	}


	//
	// TRANSFORMATION - END
	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
	// MATH
	//


	/*! isSymmetric
	*/
	bool isSymmetric (void) const noexcept
	{
		if (m_Mat[0][1] == m_Mat[1][0] &&
			m_Mat[0][2] == m_Mat[2][0] &&
			m_Mat[1][2] == m_Mat[2][1] )
			return true;
		else
			return false;
	}

	/*! Transpose the matrix
	*/
	void Transpose()
	{
		for (int i=0; i<3; i++ ) 
			for (int j=i+1; j<3; j++ )
			{
				TValue tmp = m_Mat[i][j];
				m_Mat[i][j] = m_Mat[j][i];
				m_Mat[j][i] = tmp;
			}
	}

	inline TValue Determinant() const noexcept
	{
		TValue d = m_Mat[0][0] * (m_Mat[1][1]*m_Mat[2][2] - m_Mat[2][1]*m_Mat[1][2])
				 - m_Mat[1][0] * (m_Mat[0][1]*m_Mat[2][2] - m_Mat[2][1]*m_Mat[0][2])
				 + m_Mat[2][0] * (m_Mat[0][1]*m_Mat[1][2] - m_Mat[1][1]*m_Mat[0][2]);

		return d;
	}

	/*! Solve M x = right by Cramer's rule.
	    Replacement for the C-API mat3_solve_linearsystem.
	    \return false if the matrix is singular (det == 0), true otherwise.
	*/
	inline bool SolveLinearSystem (const TVector3<TValue> &right, TVector3<TValue> &res) const
	{
		auto det3 = [] (TValue a, TValue b, TValue c,
				TValue d, TValue e, TValue f,
				TValue g, TValue h, TValue i) -> TValue
		{
			return a*(e*i - f*h) - b*(d*i - f*g) + c*(d*h - e*g);
		};

		const TValue det = det3 (m_Mat[0][0], m_Mat[0][1], m_Mat[0][2],
					 m_Mat[1][0], m_Mat[1][1], m_Mat[1][2],
					 m_Mat[2][0], m_Mat[2][1], m_Mat[2][2]);
		if (det == (TValue)0)
			return false;
		const TValue idet = (TValue)1 / det;

		// Cramer's rule: replace column j by 'right'
		res.x = det3 (right.x, m_Mat[0][1], m_Mat[0][2],
			      right.y, m_Mat[1][1], m_Mat[1][2],
			      right.z, m_Mat[2][1], m_Mat[2][2]) * idet;
		res.y = det3 (m_Mat[0][0], right.x, m_Mat[0][2],
			      m_Mat[1][0], right.y, m_Mat[1][2],
			      m_Mat[2][0], right.z, m_Mat[2][2]) * idet;
		res.z = det3 (m_Mat[0][0], m_Mat[0][1], right.x,
			      m_Mat[1][0], m_Mat[1][1], right.y,
			      m_Mat[2][0], m_Mat[2][1], right.z) * idet;
		return true;
	}

	/*! Inverse the matrix
	\return Returns FALSE if there is no inverse matrix.
	*/
	inline bool Inverse(void)
	{
		// Calculates the inverse of this Matrix 
		// The inverse is calculated using Cramers rule.
		// If no inverse exists then 'FALSE' is returned.

		TValue d = Determinant();
		if (d == 0.f)	//Impossible to inverse the matrix
			return false;

		//To avoid multiple division
		d = 1. / d;

		// http://fr.wikipedia.org/wiki/Matrice_inversible
		TValue m00 = (m_Mat[1][1]*m_Mat[2][2] - m_Mat[1][2]*m_Mat[2][1]) * d;
		TValue m01 = (m_Mat[0][2]*m_Mat[2][1] - m_Mat[0][1]*m_Mat[2][2]) * d;
		TValue m02 = (m_Mat[0][1]*m_Mat[1][2] - m_Mat[0][2]*m_Mat[1][1]) * d;
		
		TValue m10 = (m_Mat[1][2]*m_Mat[2][0] - m_Mat[1][0]*m_Mat[2][2]) * d;
		TValue m11 = (m_Mat[0][0]*m_Mat[2][2] - m_Mat[0][2]*m_Mat[2][0]) * d;
		TValue m12 = (m_Mat[0][2]*m_Mat[1][0] - m_Mat[0][0]*m_Mat[1][2]) * d;
		
		TValue m20 = (m_Mat[2][1]*m_Mat[1][0] - m_Mat[1][1]*m_Mat[2][0]) * d;
		TValue m21 = (m_Mat[0][1]*m_Mat[2][0] - m_Mat[0][0]*m_Mat[2][1]) * d;
		TValue m22 = (m_Mat[0][0]*m_Mat[1][1] - m_Mat[0][1]*m_Mat[1][0]) * d;

		Set (	m00, m01, m02,
				m10, m11, m12,
				m20, m21, m22	);

		return true;
	}

	/*! Calculate the inverse of the current matrix
	\param OutMatrix - In return contains the inverted matrix
	\return Returns FALSE if there is no inverse matrix.
	*/
	inline bool GetInverse(TMatrix3<TValue>& OutMatrix) const
	{
		// Compute the inverse into OutMatrix, leaving *this unchanged.
		// Returns false if the matrix is singular.
		// (Previously the body was entirely commented out: OutMatrix was left at
		//  identity and the function returned true, so callers such as
		//  bundle.cpp / regions_vertices_cylinders.cpp / vmeshes.cpp silently got a
		//  wrong "inverse". Now delegates to the working in-place Inverse().)
		OutMatrix = *this;
		return OutMatrix.Inverse();
	}

	/*! Calculate the inverse of the current matrix and assign
	the result to our object
	\return Returns FALSE if there is no inverse matrix.
	*/
	inline bool SetInverse()
	{
		TMatrix3<TValue> OutMatrix;

		bool bRet = GetInverse( OutMatrix );

		*this = OutMatrix;
		return bRet;
	}

	//
	// MATH - END
	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

	/*! Return a pointer to the array of value used as our matrix
	\return TValue* - Pointer to a linear array of value
	*/
	inline TValue *GetMatPtr()
	{
		return &m_Mat[0][0];
	}

	/*! Return a pointer to the array of value used as our matrix
	\return TValue* - Pointer to a linear array of value
	*/
	inline operator TValue* ()
	{
		return &m_Mat[0][0];
	}   

	//
	// Algebra
	//
/**
* Used by the method solving the eigensystem.
*/
void tridiagonal (TValue diag[3], TValue subd[3])
{
  TValue fm00 = m_Mat[0][0];
  TValue fm01 = m_Mat[0][1];
  TValue fm02 = m_Mat[0][2];
  TValue fm11 = m_Mat[1][1];
  TValue fm12 = m_Mat[1][2];
  TValue fm22 = m_Mat[2][2];
  
  diag[0] = fm00;
  subd[2] = 0.0;
  if (fm02 != 0.0)
  {
      TValue length = std::sqrt (fm01*fm01 + fm02*fm02);
      TValue invlength = 1.0 / length;
      TValue q;
      fm01 *= invlength;
      fm02 *= invlength;
      q = 2.0*fm01*fm12 + fm02*(fm22-fm11);
      diag[1] = fm11+fm02*q;
      diag[2] = fm22-fm02*q;
      subd[0] = length;
      subd[1] = fm12-fm01*q;
	  Set (	1.0, 0.0, 0.0,
			0.0, fm01, fm02,
			0.0, fm02, -fm01	);
  }
  else
  {
      diag[1] = fm11;
      diag[2] = fm22;
      subd[0] = fm01;
      subd[1] = fm12;
	  SetIdentity ();
  }
}

/**
* Implicit QL algorithm on the tridiagonal form (diag, subd); the rotations are
* accumulated into m_Mat. Each index i0 is iterated until its off-diagonal term
* is negligible (at most imaxiter sweeps), then the next index is processed.
* \returns false if an index did not converge.
*/
bool QLalgorithm (TValue diag[3], TValue subd[3])
{
	const int imaxiter = 32;

	for (int i0=0; i0<3; i0++)
	{
		int iter;
		for (iter=0; iter<imaxiter; iter++)
		{
			int i2;
			for (i2=i0; i2<=1; i2++)
			{
				TValue tmp = std::fabs (diag[i2]) + std::fabs(diag[i2+1]);
				if (std::fabs(subd[i2])+tmp == tmp)
					break;
			}
			if (i2 == i0)
				break;

			TValue G = (diag[i0+1] - diag[i0]) / (2.0*subd[i0]);
			TValue R = std::sqrt (G*G+1.0);
			if (G < 0.0)
				G = diag[i2] - diag[i0] + subd[i0] / (G - R);
			else
				G = diag[i2] - diag[i0] + subd[i0] / (G + R);

			TValue sinus = 1.0;
			TValue cosinus = 1.0;
			TValue P = 0.0;

			for (int i3=i2-1; i3>=i0; i3--)
			{
				TValue F = sinus*subd[i3];
				TValue B = cosinus*subd[i3];
				if (std::fabs(F) >= std::fabs(G))
				{
					cosinus = G/F;
					R = std::sqrt(cosinus*cosinus + 1.0);
					subd[i3+1] = F*R;
					sinus = 1.0/R;
					cosinus *= sinus;
				}
				else
				{
					sinus = F/G;
					R = std::sqrt (sinus*sinus + 1.0);
					subd[i3+1]=G*R;
					cosinus = 1.0/R;
					sinus *= cosinus;
				}
				G = diag[i3+1] - P;
				R = (diag[i3] - G)*sinus + 2.0*B*cosinus;
				P = sinus*R;
				diag[i3+1] = G + P;
				G = cosinus*R - B;

				for (int i4=0; i4<3; i4++)
				{
					F = m_Mat[i4][i3+1];
					m_Mat[i4][i3+1] = sinus*m_Mat[i4][i3] + cosinus*F;
					m_Mat[i4][i3] = cosinus*m_Mat[i4][i3] - sinus*F;
				}
			}
			diag[i0] -= P;
			subd[i0] = G;
			subd[i2] = 0.0;
		}
		if (iter == imaxiter)
			return false;
	}

	return true;
}

/**
* Used by the method solving the eigensystem.
*/
void decreasingsort (TValue diag[3], TValue subd[3])
{
  int i0, i1, i2;

  for (i0=0; i0<=1; i0++)
    {
      TValue max;
      i1 = i0;
      max = diag[i1];
      for (i2=i0+1; i2<3; i2++)
	{
	  if (diag[i2] > max)
	    {
	      i1 = i2;
	      max = diag[i1];
	    }
	}
      
      if (i1 != i0)
	{
	  diag[i1] = diag[i0];
	  diag[i0] = max;

	  for (i2=0; i2<3; i2++)
	    {
	      TValue tmp = m_Mat[i2][i0];
	      m_Mat[i2][i0] = m_Mat[i2][i1];
		  m_Mat[i2][i1] = tmp;
	    }
	}
    }
}

/**
* Solve the eigensystem based on the matrix.
*
* The steps followed by the algorithm are :
*
* tridiagonal.
*
* QLalgorithm.
*
* decreasingsort.
*
* The vector v contains the 3 eigenvalues.
* The eigenvectors associated to the eigenvalues are stored in the
* vectors e1, e2 and e3.
*
* \returns false if the eigensystem can't be solved , true otherwise.
*/
int SolveEigensystem (TVector3<TValue>& e1, TVector3<TValue>& e2, TVector3<TValue>& e3, TVector3<TValue>& v)
{
  // NOTE: a singular (det == 0) symmetric matrix is still diagonalizable — its
  // smallest eigenvalue is simply 0. This is precisely the case of a perfectly
  // planar point set in least-squares plane fitting, so we must NOT bail out on
  // det == 0 (doing so left the eigenvectors uninitialized for callers).
  if (isSymmetric ())
  {
	  TMatrix3<TValue> tmp (*this);

	  TValue diag[3] = {0.0, 0.0, 0.0};
	  TValue subd[3] = {0.0, 0.0, 0.0};
	  tmp.tridiagonal    (diag, subd);
	  const bool converged = tmp.QLalgorithm (diag, subd);
	  tmp.decreasingsort (diag, subd);

	  e1.Set (tmp.m_Mat[0][0], tmp.m_Mat[1][0], tmp.m_Mat[2][0]);
	  e2.Set (tmp.m_Mat[0][1], tmp.m_Mat[1][1], tmp.m_Mat[2][1]);
	  e3.Set (tmp.m_Mat[0][2], tmp.m_Mat[1][2], tmp.m_Mat[2][2]);
	  v.Set (diag[0], diag[1], diag[2]);
	  return converged;
  }
  else
  {
	  return false;
  }
}

	// (A second, non-const Cramer solver `SolveLinearsystem(TVector3, TVector3&)`
	//  used to live here — an unused duplicate of the const SolveLinearSystem
	//  above; removed.)

	//
	// IOstream
	//

	template <class CharT, class Traits>
	friend std::basic_ostream<CharT, Traits> & operator << ( std::basic_ostream<CharT, Traits> & out, const TMatrix3<TValue> &right)
	{
		return out << "( " << right.m_Mat[0][0] << " , " << right.m_Mat[0][1] << " , " << right.m_Mat[0][2] << " )" << '\n' \
			<< "( " << right.m_Mat[1][0] << " , " << right.m_Mat[1][1] << " , " << right.m_Mat[1][2] << " )" << '\n' \
			<< "( " << right.m_Mat[2][0] << " , " << right.m_Mat[2][1] << " , " << right.m_Mat[2][2] << " )";
	}

public:

	TValue m_Mat[3][3];
};

typedef TMatrix3<int>    Matrix3i;
typedef TMatrix3<float>  Matrix3f;
typedef TMatrix3<double> Matrix3d;
typedef TMatrix3<float>  Matrix3;
