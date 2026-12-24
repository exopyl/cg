#pragma once

#include <vector>

#include "icurve.h"

/**
* Non-uniform rational B-spline (NURBS) curve.
*/
class CurveNURBS : public ICurve
{
public:
	CurveNURBS () = default;

	void dump () const;

	int addControlPoint (float x, float y, float z, float weight);

	// Knot vector, to be set AFTER the control points: with n points, size knots
	// give the degree p = size - n - 1.
	//
	// @return 1, or 0 when the vector is refused and the curve left unchanged:
	// p outside [0, n-1], non-finite or decreasing knot, empty domain [u_p, u_n].
	int setKnots (const float *knots, int size);
	int normalizeKnots (void);

	int nControlPoints (void) const { return (int)m_controlPoints.size (); }
	bool getControlPoints (int index, Vector3f &v) const
	{
		if (index < 0 || index >= (int)m_controlPoints.size ())
			return false;
		v = m_controlPoints[index];
		return true;
	}

	float basisFunction (int i, int j, float u) const;

	// ICurve: t in [0,1] maps linearly onto the domain [u_p, u_n] of the knots.
	// false when the knots do not match the control points or when the weights
	// sum to zero at t.
	bool eval (float t, Vector3f &p) const override;
	int tessellate (int nPoints, std::vector<Vector3f> &out) const override;

	void dumpAllBasisFunctions (int nPoints) const;
	void dumpBasisFunction (int index, int nPoints) const;

private:
	std::vector<Vector3f> m_controlPoints;
	std::vector<float> m_weights;
	std::vector<float> m_knots;
	int m_degree = 0;
};
