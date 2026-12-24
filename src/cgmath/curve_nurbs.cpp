#include <stdio.h>
#include <assert.h>
#include <math.h>
#include <algorithm>
#include <cmath>

#include "curve_nurbs.h"

// Tolerance guarding divisions by a near-zero knot span length. Below this the
// term is treated as null / skipped.
static constexpr float NURBS_DENOM_EPSILON = 1e-5f;

int
CurveNURBS::addControlPoint (float x, float y, float z, float weight)
{
	m_controlPoints.emplace_back (x, y, z);
	m_weights.push_back (weight);
	return 1;
}

int
CurveNURBS::setKnots (const float *knots, int size)
{
	const int n = (int)m_controlPoints.size ();
	const int degree = size - n - 1;
	if (!knots || degree < 0 || degree >= n)
		return 0;
	if (!std::all_of (knots, knots + size, [] (float k) { return std::isfinite (k); }))
		return 0;
	if (!std::is_sorted (knots, knots + size) || !(knots[degree] < knots[n]))
		return 0;

	m_knots.assign (knots, knots + size);
	m_degree = degree;
	return 1;
}

/**
* Normalizes the knots
*/
int
CurveNURBS::normalizeKnots (void)
{
	// Ramene [premier noeud, dernier noeud] sur [0, 1]. La courbe est inchangee :
	// eval () parcourt le domaine des noeuds, quelle que soit leur echelle.
	if (m_knots.empty ())
		return 0;
	const float first = m_knots.front ();
	const float length = m_knots.back () - first;

	if (length >= NURBS_DENOM_EPSILON)
	{
		for (float &k : m_knots)
			k = (k - first) / length;
		return 1;
	}
	return 0;
}

/**
* B-spline basis function (Cox-de Boor recursion).
*
* @param i : index
* @param j : degree
* @param u : knot-domain parameter
*
* @return 0 when the knots do not define N_i,j
*
* ref :
* http://web.cs.wpi.edu/~matt/courses/cs563/talks/nurbs.html
* http://en.wikipedia.org/wiki/Non-uniform_rational_B-spline
*/
float
CurveNURBS::basisFunction (int i, int j, float u) const
{
	if (i < 0 || j < 0 || i + j + 1 >= (int)m_knots.size ())
		return 0.f;

	if (j == 0)
	{
		if (m_knots[i] <= u && u < m_knots[i+1])
			return 1.f;
		// Les intervalles [u_i, u_i+1[ sont semi-ouverts et aucun ne contient le
		// DERNIER noeud. Convention usuelle : il appartient au dernier intervalle
		// non vide.
		const float last = m_knots.back ();
		return (u == last && m_knots[i] < m_knots[i+1] && m_knots[i+1] == last) ? 1.f : 0.f;
	}
	else
	{
		float n1 = (u - m_knots[i]) * basisFunction (i, j-1, u);
		float d1 = (m_knots[i+j] - m_knots[i]);
		float n2 = (m_knots[i+j+1] - u) * basisFunction (i+1, j-1, u);
		float d2 = (m_knots[i+j+1] - m_knots[i+1]);
		// Convention de Cox-de Boor : un terme dont le denominateur est nul
		// (noeuds repetes) vaut 0. C'est elle qui fait sommer a 1 les fonctions
		// de base (debt_cgmath.md n° 2).
		float a = 0.0f, b = 0.0f;
		if (d1 > NURBS_DENOM_EPSILON) a = n1 / d1;
		if (d2 > NURBS_DENOM_EPSILON) b = n2 / d2;
		return a + b;
	}
}

/**
* Position on the NURBS curve at t in [0,1].
*
*         sum(i = 0, n){w_i * P_i * N_i,k(u)}
*  C(u) = -------------------------------------
*                sum(i = 0, n){w_i * N_i,k(u)}
*
* De Boor's algorithm on the homogeneous points (w_i * P_i, w_i), in O(p^2).
*/
bool
CurveNURBS::eval (float t, Vector3f &p) const
{
	const int n = (int)m_controlPoints.size ();
	const int degree = m_degree;
	// a control point added after setKnots () invalidates the knot vector
	if (n == 0 || (int)m_knots.size () != n + degree + 1)
		return false;

	if (!(t > 0.0f)) t = 0.0f;
	if (t > 1.0f) t = 1.0f;
	const float first = m_knots[degree];
	const float last = m_knots[n];
	if (!(first < last))
		return false;
	const float u = std::min (first + t * (last - first), last);

	// span k such that u_k <= u < u_k+1, the last non-empty one at the domain end
	const auto begin = m_knots.begin ();
	const auto next = (u < last)? std::upper_bound (begin + degree, begin + n, u)
				    : std::lower_bound (begin + degree, begin + n, last);
	const int k = (int)(next - begin) - 1;

	std::vector<Vector3f> d (degree + 1);
	std::vector<float> w (degree + 1);
	for (int j = 0; j <= degree; j++)
	{
		w[j] = m_weights[k - degree + j];
		d[j] = m_controlPoints[k - degree + j] * w[j];
	}
	for (int r = 1; r <= degree; r++)
		for (int j = degree; j >= r; j--)
		{
			// the interval contains [u_k, u_k+1]: its length is never zero
			const float left = m_knots[k - degree + j];
			const float a = (u - left) / (m_knots[k + 1 + j - r] - left);
			d[j] = d[j-1] * (1.f - a) + d[j] * a;
			w[j] = w[j-1] * (1.f - a) + w[j] * a;
		}

	if (w[degree] == 0.f)
		return false;
	p = d[degree] / w[degree];
	return true;
}

int
CurveNURBS::tessellate (int nPoints, std::vector<Vector3f> &out) const
{
	out.clear ();
	if (nPoints < 2)
		return 0;
	out.reserve (nPoints);
	for (int i = 0; i < nPoints; i++)
	{
		float t = (float)i / (float)(nPoints - 1);
		Vector3f p;
		if (!eval (t, p))
		{
			out.clear ();
			return 0;
		}
		out.push_back (p);
	}
	return (int)out.size ();
}

/**
* dump
*/
void
CurveNURBS::dump (void) const
{
	printf ("nControlPoints : %d\n", (int)m_controlPoints.size ());
	for (size_t i = 0; i < m_controlPoints.size (); i++)
		printf ("%zu : %f %f %f (%f)\n", i,
			m_controlPoints[i].x, m_controlPoints[i].y, m_controlPoints[i].z, m_weights[i]);

	printf ("m_degree : %d\n", m_degree);
	printf ("m_nKnots : %d\n", (int)m_knots.size ());
	for (size_t i = 0; i < m_knots.size (); i++)
		printf ("%zu : %f\n", i, m_knots[i]);
}

/**
* with gnuplot :
* plot "output.txt" using 1:2 with lines, ...
*/
void CurveNURBS::dumpAllBasisFunctions (int nPoints) const
{
	FILE *ptr = fopen ("output.txt", "w");
	if (!ptr)
		return;
	for (int i = 0; i < nPoints; i++)
	{
		float t = (float)i / nPoints;
		fprintf (ptr, "%f ", t);
		for (int j = 0; j < (int)m_controlPoints.size (); j++)
			fprintf (ptr, "%f ", basisFunction (j, m_degree, t));
		fprintf (ptr, "\n");
	}
	fclose (ptr);
}

void CurveNURBS::dumpBasisFunction (int index, int nPoints) const
{
	assert (index >= 0 && index < (int)m_controlPoints.size ());
	for (int i = 0; i < nPoints; i++)
	{
		float t = (float)i / nPoints;
		printf ("t : %f => %f\n", t, basisFunction (index, m_degree, t));
	}
}
