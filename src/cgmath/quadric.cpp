#include <cstdio>
#include <string.h>
#include <cfloat>
#include <math.h>

#include "quadric.h"
#include "common.h"


void plane_init(plane_t plane, const Vector3f &v1, const Vector3f &v2, const Vector3f &v3)
{
	Vector3f n = Vector3f::evaluate_triangle_normal (v1, v2, v3);
	n.Normalize ();
	plane[0] = n[0];
	plane[1] = n[1];
	plane[2] = n[2];
	plane[3] = -(v1[0] * plane[0] + v1[1] * plane[1] + v1[2] * plane[2]);
}

void plane_quadric(plane_t plane_eq, quadric_t q)
{
	// The products of float coefficients are only exact in double.
	const double a = plane_eq[0];
	const double b = plane_eq[1];
	const double c = plane_eq[2];
	const double d = plane_eq[3];

	q[0] = a * a;
	q[1] = b * b;
	q[2] = c * c;
	q[3] = d * d;
	q[4] = a * b;
	q[5] = b * c;
	q[6] = c * d;
	q[7] = a * c;
	q[8] = b * d;
	q[9] = a * d;
}

void quadric_zero(quadric_t q)
{
	memset(q, 0, sizeof(quadric_t));
}

void quadric_copy(quadric_t q1, quadric_t q2)
{
	memcpy(q1, q2, sizeof(quadric_t));
}

void quadric_add(quadric_t qr, quadric_t q1, quadric_t q2)
{
	qr[0] = q1[0] + q2[0];
	qr[1] = q1[1] + q2[1];
	qr[2] = q1[2] + q2[2];
	qr[3] = q1[3] + q2[3];
	qr[4] = q1[4] + q2[4];
	qr[5] = q1[5] + q2[5];
	qr[6] = q1[6] + q2[6];
	qr[7] = q1[7] + q2[7];
	qr[8] = q1[8] + q2[8];
	qr[9] = q1[9] + q2[9];
}

void quadric_scale(quadric_t qr, quadric_t q, float scale)
{
	for (unsigned int i = 0; i < 10; i++)
		qr[i] = q[i] * scale;
}

void quadric_dump(quadric_t q)
{
	for (unsigned int i = 0; i < 10; i++)
		printf ("%f ", q[i]);
	printf ("\n");
}

int quadric_minimize(quadric_t q, Vector3f &vnew, float *error)
{
	double fdet, finvdet;

	fdet = q[0] * (q[1]*q[2] - q[5]*q[5]) -
	       q[4] * (q[4]*q[2] - q[5]*q[7]) +
	       q[7] * (q[4]*q[5] - q[1]*q[7]);

	if (fabs(fdet) <= FLT_EPSILON)
		return -1;

	if (std::isnan(fdet))
		return -1;

	finvdet = 1.0 / fdet;
	//quadric_dump (q);
	//printf ("fdet : %e\n", fdet);
	//printf ("finvdet : %e\n", finvdet);

	double Ai[3][3];
	double vest[3];
	Ai[0][0] = -(q[2]*q[1] - q[5]*q[5]) * finvdet;
	Ai[0][1] = -(q[5]*q[7] - q[2]*q[4]) * finvdet;
	Ai[0][2] = -(q[5]*q[4] - q[1]*q[7]) * finvdet;
	Ai[1][0] = -(q[7]*q[5] - q[2]*q[4]) * finvdet;
	Ai[1][1] = -(q[2]*q[0] - q[7]*q[7]) * finvdet;
	Ai[1][2] = -(q[4]*q[7] - q[5]*q[0]) * finvdet;
	Ai[2][0] = -(q[5]*q[4] - q[7]*q[1]) * finvdet;
	Ai[2][1] = -(q[7]*q[4] - q[5]*q[0]) * finvdet;
	Ai[2][2] = -(q[1]*q[0] - q[4]*q[4]) * finvdet;

	/* vnew = - A^(-1) B */
	vest[0] = Ai[0][0] * q[9] + Ai[0][1] * q[8] + Ai[0][2] * q[6];
	vest[1] = Ai[1][0] * q[9] + Ai[1][1] * q[8] + Ai[1][2] * q[6];
	vest[2] = Ai[2][0] * q[9] + Ai[2][1] * q[8] + Ai[2][2] * q[6];
	//printf ("vest %e %e %e\n", vest[0], vest[1], vest[2]);

	/* distance = b'vnew + c */
	*error = vest[0] * q[9] + vest[1] * q[8] + vest[2] * q[6] + q[3];
	vnew[0] = (float) vest[0];
	vnew[1] = (float) vest[1];
	vnew[2] = (float) vest[2];
	//printf ("vnew %e %e %e\n", vnew[0], vnew[1], vnew[2]);
	//printf ("%e %e %e %e %e %e %e => %e => err %e\n", vest[0], q[9], vest[1], q[8], vest[2], q[6], q[3], vest[0] * q[9] + vest[1] * q[8] + vest[2] * q[6] + q[3], *error);

	return 0;
}

double quadric_eval(quadric_t q, const Vector3f &v)
{
	const double x = v[0];
	const double y = v[1];
	const double z = v[2];

	/* vAv + 2bv + c */
	return x*x*q[0] + y*y*q[1] + z*z*q[2] +
		2*y*z*q[5] + 2*x*y*q[4] + 2*x*z*q[7] +
		2*x*q[9] + 2*y*q[8] + 2*z*q[6] +
		q[3];
}

int quadric_minimize_edge(quadric_t q, Vector3f &vnew, float *error, const Vector3f &v0, const Vector3f &v1)
{
	const double dx = (double)v0[0] - v1[0];
	const double dy = (double)v0[1] - v1[1];
	const double dz = (double)v0[2] - v1[2];

	/* A d */
	const double Adx = q[0]*dx + q[4]*dy + q[7]*dz;
	const double Ady = q[4]*dx + q[1]*dy + q[5]*dz;
	const double Adz = q[7]*dx + q[5]*dy + q[2]*dz;

	// d'Ad is quadratic in the edge length and linear in the weight of the
	// quadric: it is negligible relatively to |d|^2 trace(A), at any scale.
	// The negated comparison also rejects NaN.
	const double dAd = dx*Adx + dy*Ady + dz*Adz;
	const double scale = (dx*dx + dy*dy + dz*dz) * (q[0] + q[1] + q[2]);
	if (!(fabs(dAd) > FLT_EPSILON * scale))
		return -1;

	/* minimum of the quadric along v1 + a d */
	double a = -(q[9]*dx + q[8]*dy + q[6]*dz +
		     v1[0]*Adx + v1[1]*Ady + v1[2]*Adz) / dAd;

	if (a < 0.0)
		a = 0.0;
	else if(a > 1.0)
		a = 1.0;

	vnew[0] = (float)(v1[0] + a*dx);
	vnew[1] = (float)(v1[1] + a*dy);
	vnew[2] = (float)(v1[2] + a*dz);

	/* vAv + 2bv + c */
	*error = quadric_eval(q, vnew);

	return 0;
}

// Is v within max_distance edge lengths of the midpoint of (v0, v1) ?
static bool is_near_edge(const Vector3f &v, const Vector3f &v0, const Vector3f &v1, double max_distance)
{
	double length2 = 0.0;
	double distance2 = 0.0;
	for (int i = 0; i < 3; i++)
	{
		const double e = (double)v1[i] - v0[i];
		const double m = v[i] - 0.5 * ((double)v0[i] + v1[i]);
		length2 += e * e;
		distance2 += m * m;
	}
	return distance2 <= max_distance * max_distance * length2;
}

int quadric_minimize2(quadric_t q, Vector3f &vnew, float *error, const Vector3f &v0, const Vector3f &v1, double max_distance)
{
	if (quadric_minimize(q, vnew, error) == 0 &&
	    (max_distance <= 0.0 || is_near_edge(vnew, v0, v1, max_distance)))
	{
		//printf ("A\n");
		return 0;
	}

	if (quadric_minimize_edge(q, vnew, error, v0, v1) == 0)
	{
		//printf ("B\n");
		return 0;
	}
	//printf ("C\n");
	
	Vector3f vm = v0 + v1;
	vm = vm * 0.5f;

	double e0 = quadric_eval(q, v0);
	double e1 = quadric_eval(q, v1);
	double em = quadric_eval(q, vm);

	if (std::isnan(e0) || std::isnan(e1) || std::isnan(em))
		return -1;

	if (e0 < e1) {
		if (em < e0) {
			*error = em;
			vnew = vm;
			return 0;
		} else {
			*error = e0;
			vnew = v0;
			return 0;
		}
	} else {
		if (em < e1) {
			*error = em;
			vnew = vm;
			return 0;
		} else {
			*error = e1;
			vnew = v1;
			return 0;
		}
	}
}

