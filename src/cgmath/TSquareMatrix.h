#pragma once

#include <cmath>     // std::fabs, std::isfinite, std::sqrt
#include <cstdlib>   // rand
#include <iosfwd>   // operator<< / >> : gabarits sur le flux, corps compile a l'usage seulement
#include <limits>
#include <utility>   // std::swap  (<algorithm> ne le declare plus depuis C++11)
#include <vector>

#include "common.h"

// TSquareMatrix[n][m] addresses the following element :
// n = row
// m = column
// ie
// a[0][0] a[0][1] ... a[0][m]
// ...
// a[n][0] a[n][1] ... a[n][m]

enum solve_linear_system_method
{
  SOLVE_LINEAR_SYSTEM_LU_DECOMPOSITION = 0,
  SOLVE_LINEAR_SYSTEM_GAUSS_JORDAN
};


template <class TValue>
class TSquareMatrix 
{
public:

	// STOCKAGE. La matrice, les valeurs propres et les vecteurs propres sont
	// possedes par des std::vector contigus (m_aData, m_dData, m_vData) ; `a`,
	// `d` et `v` n'en sont que des VUES privees (tableaux de pointeurs de
	// lignes), recalculees par rebind () apres toute copie. Les algorithmes
	// (Numerical Recipes) s'ecrivent ainsi a[i][j].
	//
	// `d` et `v` ne sont alloues que par SolveEigenSystem () ; ils sont nuls
	// avant.
	//
	// Aucune methode n'ecrit sur la sortie standard : un echec se lit dans la
	// valeur de retour.

	void initnullptr ()
	{
		m_aData.clear (); m_dData.clear (); m_vData.clear ();
		m_aRows.clear (); m_vRows.clear ();
		m_dimension = 0;
		nrot = 0;
		rebind ();
	}

	// Dimension n, contenu remis a zero ; le systeme propre est efface.
	void alloc (int n)
	{
		if (n < 0) n = 0;
		m_dimension = n;
		const size_t nn = (size_t)n * (size_t)n;
		m_aData.assign (nn, TValue (0));
		m_dData.clear ();
		m_vData.clear ();
		rebind ();
	}

	void desalloc ()
	{
		initnullptr ();
	}

	// Recalcule les vues a, d, v sur le stockage courant.
	void rebind ()
	{
		a = bind_rows (m_aRows, m_aData);
		v = bind_rows (m_vRows, m_vData);
		d = m_dData.empty () ? nullptr : m_dData.data ();
	}

	void swap (TSquareMatrix &other) noexcept
	{
		std::swap (m_dimension, other.m_dimension);
		std::swap (nrot, other.nrot);
		std::swap (a, other.a);
		std::swap (d, other.d);
		std::swap (v, other.v);
		m_aData.swap (other.m_aData);
		m_dData.swap (other.m_dData);
		m_vData.swap (other.m_vData);
		m_aRows.swap (other.m_aRows);
		m_vRows.swap (other.m_vRows);
	}

	/// Element (ligne, colonne).
	TValue& at (int row, int col) { return a[row][col]; }
	const TValue& at (int row, int col) const { return a[row][col]; }

	//
	// Constructors
	//

	TSquareMatrix()
	{
		initnullptr ();
	}

	TSquareMatrix(int n)
	{
		initnullptr ();

		alloc (n);
		SetIdentity ();
	}


	TSquareMatrix(int n, TValue *mat)
	{
		initnullptr ();

		alloc (n);

		for (int i=0; i<n; i++)
			for (int j=0; j<n; j++)
			{
				a[i][j] = mat[n*i+j];
			}
	}

	// Copie PROFONDE : matrice, valeurs et vecteurs propres.
	TSquareMatrix(const TSquareMatrix<TValue> &src)
		: m_dimension (src.m_dimension), nrot (src.nrot),
		  m_aData (src.m_aData), m_dData (src.m_dData), m_vData (src.m_vData)
	{
		rebind ();
	}

	// Les tampons changent de proprietaire sans etre recopies : les vues restent
	// valides et rien n'est alloue. La source devient vide.
	TSquareMatrix(TSquareMatrix<TValue> &&src) noexcept
		: m_dimension (0), nrot (0), a (nullptr), d (nullptr), v (nullptr)
	{
		swap (src);
	}

	//
	// Destructor
	//

	~TSquareMatrix() = default;

	//
	// Operators
	//
	// Affectation PROFONDE (matrice, valeurs et vecteurs propres). Les vecteurs
	// reutilisent leur capacite.
	inline TSquareMatrix<TValue>& operator=(const TSquareMatrix<TValue> &src)
	{
		if (this == &src)
			return *this;
		m_dimension = src.m_dimension;
		nrot = src.nrot;
		m_aData = src.m_aData;
		m_dData = src.m_dData;
		m_vData = src.m_vData;
		rebind ();
		return *this;
	}

	inline TSquareMatrix<TValue>& operator=(TSquareMatrix<TValue> &&src) noexcept
	{
		if (this == &src)
			return *this;
		initnullptr ();
		swap (src);
		return *this;
	}

	inline bool operator==(const TSquareMatrix<TValue> &right) const
	{
		if (m_dimension != right.m_dimension)
			return false;

		for (int i=0; i<m_dimension; i++) 
			for (int j=0; j<m_dimension; j++) 
				if ( a[i][j] != right.a[i][j] )
					return false;

		return true;
	}

	inline bool operator!=(const TSquareMatrix<TValue> &right) const
	{
		return !(*this == right);
	}

	// Produit *this * right. Sans effet si les dimensions different.
	inline TSquareMatrix<TValue>& operator*=(const TSquareMatrix<TValue>& right)
	{
	if (right.m_dimension != m_dimension)
		return *this;

	TSquareMatrix<TValue> res (m_dimension);
	int i,j,k;
		
		for (i=0; i<m_dimension; i++) 
		{
			for (j=0; j<m_dimension; j++) 
			{
				res.a[i][j] = 0.0;
				for (k=0; k<m_dimension; k++) 
				{
					res.a[i][j] += a[i][k] * (right.a[k][j]);
				}
			}
		}

		*this = res;
	return *this;
	}

	// Somme terme a terme. Les deux matrices doivent avoir la meme dimension ;
	// sinon le resultat est une copie de *this (aucune lecture hors bornes).
	TSquareMatrix<TValue> operator+ (const TSquareMatrix<TValue> &right) const
	{
		TSquareMatrix<TValue> res (*this);
		res += right;
		return res;
	}

	// Sans effet si les dimensions different.
	TSquareMatrix<TValue>& operator+= (const TSquareMatrix<TValue> &right)
	{
		if (right.m_dimension != m_dimension)
			return *this;
		for (size_t k = 0; k < m_aData.size (); k++)
			m_aData[k] += right.m_aData[k];
		return *this;
	}

	//
	// Set
	//

	inline void SetIdentity(void)
	{
		for (int i=0; i<m_dimension; i++)
			for (int j=0; j<m_dimension; j++)
			{
				a[i][j] = (i==j)? 1.0 : 0.0;
			}
	}

	inline void Set(int n, TValue *mat)
	{
		alloc (n);

		for (int i=0; i<n; i++)
			for (int j=0; j<n; j++)
			{
				a[i][j] = mat[n*i+j];
			}
	}

	inline void SetRandom(void)
	{
		for (int i=0; i<m_dimension; i++)
			for (int j=0; j<m_dimension; j++)
			{
				a[i][j] = (float)rand()/RAND_MAX;
			}
	}

	inline void SetRandomSymmetric(void)
	{
		for (int i=0; i<m_dimension; i++)
			for (int j=i; j<m_dimension; j++)
			{
				a[i][j] = (float)rand()/RAND_MAX;
				a[j][i] = a[i][j];

			}
	}

	//
	//
	//

	bool IsSymmetric (void)
	{
	  for (int i=0; i<m_dimension; i++)
		for (int j=i+1; j<m_dimension; j++)
		  if (a[i][j] != a[j][i]) return false;
	  return true;
	}

	inline void Multiply(TValue *src, TValue *dst)
	{
	int i,j;
		
		for (i=0; i<m_dimension; i++) 
		{
			dst[i] = 0.0;
			for (j=0; j<m_dimension; j++) 
			{
				dst[i] += a[i][j]*src[j];
			}
		}
	}

	/*! Transpose the matrice
	*/
	void Transpose()
	{
		int i,j;
			
		TValue Temp;
		for ( i=0; i<m_dimension; i++ ) 
			for ( j=i+1; j<m_dimension; j++ )
			{
				Temp = a[i][j];
				a[i][j] = a[j][i];
				a[j][i] = Temp;
			}
	}

	/*! Return transpose matrice
	\param TransposeMatrix - The matrix to transpose
	\return TValue* - Transpose matrix
	*/
	TValue *GetTranspose(TValue *TransposeMatrix)
	{
		int i,j;
		for ( i=0; i<m_dimension; i++ ) 
			for ( j=0; j<m_dimension; j++ ) 
				TransposeMatrix[m_dimension*i+j] = a[j][i];

		return TransposeMatrix;
	}

	/*!
	* Determinant
	* taken from Numerical Recipes in C (p. 49)
	* \return TValue - determinant : 0 pour une matrice singuliere au sens de
	* ludcmp, NaN si un element n'est pas fini
	*/
	inline TValue Determinant()
	{
		TValue det;
		TSquareMatrix<TValue> Temp (*this);
		std::vector<int> indx ((size_t)m_dimension);

		if (Temp.ludcmp (indx.data (), &det))
			for (int i=0;i<m_dimension;i++) det *= Temp.a[i][i];
		return det;
	}


	/*! Calculate the inverse of the matrix
	Brute force a bit slow
	\param OutMatrix - In return contains the inverted matrix
	\return Returns false if there is no inverse matrix (OutMatrix is then unchanged).
	*/
	inline bool GetInverse(TSquareMatrix<TValue>& OutMatrix)
	{
		const int n = m_dimension;
		TSquareMatrix<TValue> lu (*this), inverse (n);
		std::vector<int> indx ((size_t)n);
		std::vector<TValue> col ((size_t)n);
		TValue sign;
		if (!lu.ludcmp (indx.data (), &sign))
			return false;

		for (int j=0; j<n; j++)
		{
			for (int i=0; i<n; i++) col[i] = 0.0;
			col[j] = 1.0;
			lu.lubksb (indx.data (), col.data ());
			for (int i=0; i<n; i++) inverse.a[i][j] = col[i];
		}

		OutMatrix = std::move (inverse);
		return true;
	}

	/*! Calculate the inverse of the current matrix and assign
	the result to our object
	\return Returns false if there is no inverse matrix (the object is then unchanged).
	*/
	inline bool SetInverse()
	{
		return GetInverse (*this);
	}

	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
	// 
	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

	/*!
	* LU decomposition
	* from Numerical Recipes in C (p. 46)
	*
	* It is used by the LU decomposition as a method to solve a linear system.
	*
	* \param indx : les m_dimension permutations de lignes
	* \param d : signe de la permutation ; en cas d'echec, 0 si la matrice est
	* singuliere et NaN si une valeur n'est pas finie
	* \return false si une ligne est nulle ou non finie, ou si un pivot est
	* negligeable (cf. is_negligible_pivot). Le contenu de la matrice et de indx
	* est alors inutilisable.
	*/
	bool ludcmp (int *indx, TValue *d)
	{
		int n = m_dimension;
	  int i,imax,j,k;
	  TValue big,dum,sum,temp,terms,pivot_terms;
	  std::vector<TValue> vv ((size_t)n);

	  *d=std::numeric_limits<TValue>::quiet_NaN ();
	  for (i=0;i<n;i++)
		for (j=0;j<n;j++)
		  if (!std::isfinite (a[i][j])) return false;

	  *d=0.0;
	  for (i=0;i<n;i++) {
		big=0.0;
		for (j=0;j<n;j++)
		  if ((temp=std::fabs(a[i][j])) > big) big=temp;
		if (big == 0.0) return false;
		vv[i]=1.0/big;
		if (!std::isfinite (vv[i])) return false;
	  }

	  TValue sign=1.0;
	  for (j=0;j<n;j++) {
		for (i=0;i<j;i++) {
		  sum=a[i][j];
		  for (k=0;k<i;k++) sum -= a[i][k]*a[k][j];
		  a[i][j]=sum;
		}
		big=0.0;
		imax=j;
		pivot_terms=0.0;
		for (i=j;i<n;i++) {
		  sum=a[i][j];
		  terms=std::fabs(sum);
		  for (k=0;k<j;k++) {
			temp=a[i][k]*a[k][j];
			sum -= temp;
			terms += std::fabs(temp);
		  }
		  a[i][j]=sum;
		  if (!std::isfinite (sum)) {
			*d=std::numeric_limits<TValue>::quiet_NaN ();
			return false;
		  }
		  if ( (dum=vv[i]*std::fabs(sum)) >= big) {
			big=dum;
			imax=i;
			pivot_terms=terms;
		  }
		}
		if (is_negligible_pivot (a[imax][j], pivot_terms)) return false;
		if (j != imax) {
		  for (k=0;k<n;k++) std::swap (a[imax][k], a[j][k]);
		  sign = -sign;
		  vv[imax]=vv[j];
		}
		indx[j]=imax;
		dum=1.0/(a[j][j]);
		for (i=j+1;i<n;i++) a[i][j] *= dum;
	  }
	  *d=sign;
	  return true;
	}

	// Un pivot est une difference de termes. Il est negligeable quand il ne
	// depasse pas l'arrondi de leur somme, epsilon * (somme des valeurs absolues
	// des termes) : il ne lui reste alors aucun chiffre significatif. Le critere
	// est relatif : multiplier une ligne ou une colonne par une constante ne change
	// pas ce rapport, donc une matrice reguliere aux colonnes d'ordres de grandeur
	// differents n'est pas rejetee. En contrepartie, une matrice singuliere dont
	// l'arrondi a grossi le dernier pivot au-dela de ce seuil n'est pas reconnue.
	static bool is_negligible_pivot (TValue pivot, TValue terms)
	{
		return std::fabs (pivot) <= std::numeric_limits<TValue>::epsilon () * terms;
	}

	/**
	* forward substitution and backsubstitution
	* taken from Numerical Recipes in C (p. 47)
	*
	* It is used by the LU decomposition as a method to solve a linear system.
	*/
	void lubksb(int *indx, TValue b[])
	{
	  int i,ii=-1,ip,j;
	  int n = m_dimension;
	  TValue sum;

	  for (i=0;i<n;i++) {
		ip=indx[i];
		sum=b[ip];
		b[ip]=b[i];
		if (ii>-1)
		  for (j=ii;j<=i-1;j++) sum -= a[i][j]*b[j];
		else if (sum) ii=i;
		b[i]=sum;
	  }
	  for (i=n-1;i>=0;i--) {
		sum=b[i];
		for (j=i+1;j<n;j++) sum -= a[i][j]*b[j];
		b[i]=sum/a[i][i];
	  }
	}

	/*!
	* solve linear system gauss jordan
	* from Numerical Recipes in C (p. 39)
	*
	* La matrice est remplacee par son inverse, b par la solution.
	* \return false si une valeur n'est pas finie ou si un pivot est negligeable
	* (cf. is_negligible_pivot). Le contenu de la matrice et de b est alors
	* inutilisable.
	*/
	bool gaussj (TValue *b)
	{
		int n = m_dimension;
	  int i,icol,irow,j,k,l,ll;
	  TValue big,dum,pivinv,temp;
	  std::vector<int> indxc ((size_t)n), indxr ((size_t)n), ipiv ((size_t)n, 0);
	  // Somme des valeurs absolues des termes de chaque element, cf.
	  // is_negligible_pivot.
	  std::vector<TValue> terms ((size_t)n*n);

	  for (j=0;j<n;j++)
		for (k=0;k<n;k++) {
		  if (!std::isfinite (a[j][k])) return false;
		  terms[n*j+k]=std::fabs(a[j][k]);
		}

	  for (i=0;i<n;i++) {
		big=0.0;
		irow=icol=-1;
		for (j=0;j<n;j++)
		  if (ipiv[j] != 1)
			for (k=0;k<n;k++)
			  if (ipiv[k] == 0) {
				if (!std::isfinite (a[j][k])) return false;
				if (std::fabs(a[j][k]) >= big) {
				  big=std::fabs(a[j][k]);
				  irow=j;
				  icol=k;
				}
			  }
		if (is_negligible_pivot (a[irow][icol], terms[n*irow+icol])) return false;
		++(ipiv[icol]);
		if (irow != icol) {
			for (l=0;l<n;l++) {
			  std::swap(a[irow][l],a[icol][l]);
			  std::swap(terms[n*irow+l],terms[n*icol+l]);
			}
			std::swap(b[irow],b[icol]);
		}
		indxr[i]=irow;
		indxc[i]=icol;
		pivinv=1.0/a[icol][icol];
		if (!std::isfinite (pivinv)) return false;
		a[icol][icol]=1.0;
		for (l=0;l<n;l++) a[icol][l] *= pivinv;
		b[icol] *= pivinv;
		for (ll=0;ll<n;ll++)
		  if (ll != icol) {
			dum=a[ll][icol];
			a[ll][icol]=0.0;
			for (l=0;l<n;l++) {
			  temp=a[icol][l]*dum;
			  a[ll][l] -= temp;
			  terms[n*ll+l] += std::fabs(temp);
			}
			b[ll] -= b[icol]*dum;
		  }
	  }
	  for (l=n-1;l>=0;l--) {
		if (indxr[l] != indxc[l])
		  for (k=0;k<n;k++)
		std::swap(a[k][indxr[l]],a[k][indxc[l]]);
	  }
	  return true;
	}

	/**
	* Solve the linear system using the Gauss Jordan method.
	* \return false si la matrice est singuliere ; `result` est alors inchange.
	*/
	bool solve_linear_system_gauss_jordan (TValue *right, TValue *result)
	{
		// L'elimination se fait sur des COPIES, *this et `right` restent intacts.
		TSquareMatrix<TValue> Temp (*this);
		std::vector<TValue> b (right, right + m_dimension);
		if (!Temp.gaussj (b.data ()))
			return false;
		if (result)
			for (int i=0; i<m_dimension; i++) result[i] = b[i];
		return true;
	}

	/**
	* solve linear system lu decomposition
	* taken from Numerical Recipes in C (p. 48)
	* \return false si la matrice est singuliere ; `right` et `result` sont alors
	* inchanges.
	*/
	bool solve_linear_system_lu_decomposition (TValue *right, TValue *result)
	{
		// La decomposition se fait sur une COPIE, *this reste intact.
		TSquareMatrix<TValue> lu (*this);
		std::vector<int> indx ((size_t)m_dimension);
		TValue sign;
		if (!lu.ludcmp (indx.data (), &sign))
			return false;
		lu.solve_with_lu (indx.data (), right, result);
		return true;
	}

	// `right` et `result` d'une matrice deja decomposee par ludcmp : la solution
	// est ecrite en place dans `right`, puis copiee dans `result` s'il est
	// fourni (sans `result`, rien a rendre de plus).
	void solve_with_lu (int *indx, TValue *right, TValue *result)
	{
		lubksb (indx, right);
		if (result)
			for (int i=0; i<m_dimension; i++) result[i] = right[i];
	}

	/*!
	* Solve the linear system.
	* \param right : second membre. La methode LU y ecrit aussi la solution,
	* Gauss-Jordan le laisse intact.
	* \param result : la solution (peut etre nul).
	* \param id : the method used to solve it.
	* SOLVE_LINEAR_SYSTEM_LU_DECOMPOSITION SOLVE_LINEAR_SYSTEM_GAUSS_JORDAN
	* \return 1, ou 0 si la matrice est singuliere ou non finie ; `right` et
	* `result` sont alors inchanges.
	*
	* The matrix is not modified
	*/
	int SolveLinearSystem (TValue *right, TValue *result, solve_linear_system_method id)
	{
	  switch (id)
		{
		case SOLVE_LINEAR_SYSTEM_LU_DECOMPOSITION:
		  return solve_linear_system_lu_decomposition (right, result) ? 1 : 0;
		case SOLVE_LINEAR_SYSTEM_GAUSS_JORDAN:
		  return solve_linear_system_gauss_jordan (right, result) ? 1 : 0;
		default:
		  return 0;
		}
	}

	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
	// Eigensystem
	//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%

	#define ROTATE(a,i,j,k,l) g=a[i][j];h=a[k][l];a[i][j]=g-s*(h+g*tau);a[k][l]=h+s*(g-h*tau);
	// \return false si la methode n'a pas converge ; d et v portent alors la
	// derniere iteration.
	bool jacobi ()
	{
	  int n = m_dimension;
	  m_dData.assign ((size_t)n, TValue (0));
	  m_vData.assign ((size_t)n * n, TValue (0));
	  rebind ();
	  int j,iq,ip,i;
	  TValue tresh,theta,tau,t,sm,s,h,g,c;
	  std::vector<TValue> b ((size_t)n), z ((size_t)n);
	  for (ip=0;ip<n;ip++) {
		for (iq=0;iq<n;iq++)
		  v[ip][iq]=0.0;
		v[ip][ip]=1.0;
	  }
	  for (ip=0;ip<n;ip++) {
		b[ip]=d[ip]=a[ip][ip];
		z[ip]=0.0;
	  }
	  nrot=0;
	  for (i=0;i<100;i++) {
		sm=0.0;
		for (ip=0;ip<n-1;ip++) {
		  for (iq=ip+1;iq<n;iq++)
		sm += std::fabs(a[ip][iq]);
		}
		if (sm == 0.0)
		  return true;
		if (i < 4)
		  tresh=0.2*sm/(n*n);
		else
		  tresh=0.0;
		for (ip=0;ip<n-1;ip++) {
		  for (iq=ip+1;iq<n;iq++) {
		g=100.0*std::fabs(a[ip][iq]);
		if (i > 4 && (TValue)(std::fabs(d[ip])+g) == (TValue)std::fabs(d[ip])
			&& (TValue)(std::fabs(d[iq])+g) == (TValue)std::fabs(d[iq]))
		  a[ip][iq]=0.0;
		else if (std::fabs(a[ip][iq]) > tresh) {
		  h=d[iq]-d[ip];
		  if ((TValue)(std::fabs(h)+g) == (TValue)std::fabs(h))
			t=(a[ip][iq])/h;
		  else {
			theta=0.5*h/(a[ip][iq]);
			t=1.0/(std::fabs(theta)+std::sqrt(1.0+theta*theta));
			if (theta < 0.0) t = -t;
		  }
		  c=1.0/std::sqrt(1+t*t);
		  s=t*c;
		  tau=s/(1.0+c);
		  h=t*a[ip][iq];
		  z[ip] -= h;
		  z[iq] += h;
		  d[ip] -= h;
		  d[iq] += h;
		  a[ip][iq]=0.0;
		  for (j=0;j<=ip-1;j++) {
			ROTATE(a,j,ip,j,iq)
			  }
		  for (j=ip+1;j<=iq-1;j++) {
			ROTATE(a,ip,j,j,iq)
			  }
		  for (j=iq+1;j<n;j++) {
			ROTATE(a,ip,j,iq,j)
			  }
		  for (j=0;j<n;j++) {
			ROTATE(v,j,ip,j,iq)
			  }
		  ++nrot;
		}
		  }
		}
		for (ip=0;ip<n;ip++) {
		  b[ip] += z[ip];
		  d[ip] =  b[ip];
		  z[ip] =  0.0;
		}
	  }
	  return false;
	}
	#undef ROTATE

	void sort(void)
	{
	  int k,j,i;
	  TValue p;
	  int n = m_dimension;
	  for (i=0;i<n-1;i++)
	  {
		p=d[k=i];
		for (j=i+1;j<n;j++)
		  if (d[j] >= p) p=d[k=j];
		if (k != i)
		{
		  d[k]=d[i];
		  d[i]=p;
		  for (j=0;j<n;j++)
		  {
			p=v[j][i];
			v[j][i]=v[j][k];
			v[j][k]=p;
		  }
		}
	  }
	}

	/*! Solve the eigensystem
	\return Returns false if the eigensystem can't be solved.
	*/
	bool SolveEigenSystem (void)
	{
		TSquareMatrix<TValue> Temp;
		Temp = *this;
		
		const bool converged = Temp.jacobi ();
		Temp.sort ();

		m_dData = std::move (Temp.m_dData);
		m_vData = std::move (Temp.m_vData);
		rebind ();

		return converged;
	}

	// Valeurs propres decroissantes ; nulles avant SolveEigenSystem ().
	void GetEigenValues (TValue *eigenvalues)
	{
		for (int i=0; i<m_dimension; i++)
		{
			eigenvalues[i] = d ? d[i] : TValue (0);
		}
	}

	// Vecteur propre de la valeur propre `index` ; nul avant SolveEigenSystem ().
	void GetEigenVector (int index, TValue *eigenvector)
	{
		for (int i=0; i<m_dimension; i++)
		{
			eigenvector[i] = v ? v[i][index] : TValue (0);
		}
	}

//

	/*! Return a pointer to the array of value used as our matrix
	\return TValue* - Pointer to a linear array of value
	*/
	// Stockage contigu, par lignes. Nul pour une matrice vide.
	inline TValue *GetMatPtr()
	{
		return m_aData.empty () ? nullptr : m_aData.data ();
	}

	/*! Return a pointer to the array of value used as our matrix
	\return TValue* - Pointer to a linear array of value
	*/
	inline operator TValue* ()
	{
		return GetMatPtr ();
	}

	//
	// IOstream
	//

	template <class CharT, class Traits>
	friend std::basic_ostream<CharT, Traits> & operator << ( std::basic_ostream<CharT, Traits> & out, const TSquareMatrix<TValue> &right)
	{
		for (int i=0; i<right.m_dimension; i++)
		{
			for (int j=0; j<right.m_dimension; j++)
			{
				out << right.a[i][j] << " ";
			}
			out << '\n';
		}
		return out;
	}

public:

  int m_dimension;
  int nrot; // nombre de rotations de jacobi

private:
  // Une vue de lignes sur `data`, nulle si `data` est vide.
  TValue **bind_rows (std::vector<TValue*> &rows, std::vector<TValue> &data)
  {
	rows.resize (data.empty () ? 0 : (size_t)m_dimension);
	for (size_t i=0; i<rows.size (); i++)
		rows[i] = data.data () + i * m_dimension;
	return rows.empty () ? nullptr : rows.data ();
  }

  TValue **a;
  TValue *d; // eigenvalues
  TValue **v; // eigenvectors

  // Stockage possede ; a, d et v en sont des vues (cf. rebind).
  std::vector<TValue>  m_aData;   // n*n, par lignes
  std::vector<TValue>  m_dData;   // n
  std::vector<TValue>  m_vData;   // n*n, par lignes
  std::vector<TValue*> m_aRows;   // n pointeurs de lignes de m_aData
  std::vector<TValue*> m_vRows;   // n pointeurs de lignes de m_vData
};

//typedef TSquareMatrix<int>    SquareMatrixi;
typedef TSquareMatrix<float>  SquareMatrixf;
typedef TSquareMatrix<double> SquareMatrixd;
typedef TSquareMatrix<float>  SquareMatrix;
