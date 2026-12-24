#include <stdio.h>
#include <math.h>

#include "curve_bezier.h"

// De Casteljau: repeated linear interpolation of the control points, stable at
// any degree. work holds the intermediate points; the caller keeps it from one
// parameter to the next to avoid an allocation per sample.
static Vector3f deCasteljau (const std::vector<Vector3f> &controlPoints, float t, std::vector<Vector3f> &work)
{
	work = controlPoints;
	for (size_t n = work.size () - 1; n > 0; n--)
		for (size_t i = 0; i < n; i++)
			work[i] = work[i] * (1.f - t) + work[i+1] * t;
	return work[0];
}

int CurveBezier::addControlPoint (const Vector3f &v)
{
	m_controlPoints.push_back (v);
	return 1;
}

int CurveBezier::addControlPoint (float x, float y, float z)
{
	m_controlPoints.emplace_back (x, y, z);
	return 1;
}

bool CurveBezier::eval (float t, Vector3f &p) const
{
	if (m_controlPoints.empty ())
		return false;

	std::vector<Vector3f> work;
	p = deCasteljau (m_controlPoints, t, work);
	return true;
}

int CurveBezier::tessellate (int nPoints, std::vector<Vector3f> &out) const
{
	out.clear ();
	if (nPoints < 2 || m_controlPoints.empty ())
		return 0;
	out.reserve (nPoints);
	std::vector<Vector3f> work;
	for (int i = 0; i < nPoints; i++)
	{
		float t = (float)i / (float)(nPoints - 1);
		out.push_back (deCasteljau (m_controlPoints, t, work));
	}
	return (int)out.size ();
}

bool CurveBezier::eval_on_x (float x, Vector3f &p) const
{
	if (m_controlPoints.empty ())
		return false;

	std::vector<Vector3f> work;
	float t1 = 0.f, t2 = 1.f;
	Vector3f pt1 = deCasteljau (m_controlPoints, t1, work);
	Vector3f pt2 = deCasteljau (m_controlPoints, t2, work);
	if (pt1.x > x && pt2.x < x)
		return false;

	do {
		float t = (t1 + t2) / 2.f;
		p = deCasteljau (m_controlPoints, t, work);
		if (p.x < x)
		{
			t1 = t;
			pt1 = p;
		}
		else
		{
			t2 = t;
			pt2 = p;
		}
	} while (fabs (t1 - t2) > 0.000001f);

	return true;
}

void CurveBezier::dump () const
{
	for (size_t i = 0; i < m_controlPoints.size (); i++)
		printf ("%zu : %f %f %f\n", i,
			m_controlPoints[i].x, m_controlPoints[i].y, m_controlPoints[i].z);
}
