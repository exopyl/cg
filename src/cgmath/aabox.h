#pragma once

#include <limits>

#include "TVector3.h"
#include "ray.h"
class Triangle;

class AABox {
public:
	// Empty box: contains nothing, and the first AddVertex sets both corners.
	AABox() {
		const float inf = std::numeric_limits<float>::infinity ();
		parameters[0].Set (inf, inf, inf);
		parameters[1].Set (-inf, -inf, -inf);
	}
	AABox(float x, float y, float z) {
		parameters[0].x = x;
		parameters[0].y = y;
		parameters[0].z = z;

		parameters[1].x = x;
		parameters[1].y = y;
		parameters[1].z = z;
	}
	AABox(const Vector3 &min, const Vector3 &max) {
		parameters[0] = min;
		parameters[1] = max;
	}

	void AddVertex (float x, float y, float z);
	bool contains (float x, float y, float z) const;
	bool empty (void) const; // true as long as no vertex has been added

	void Dump (void);

	bool intersection (const Ray &, float t0, float t1) const; // (t0, t1) is the interval for valid hits

	// 
	bool contains (const Triangle &) const;
	bool intersection (Triangle &) const;
	
	// corners: min, max (+inf, -inf when the box is empty)
	Vector3 parameters[2];
};
