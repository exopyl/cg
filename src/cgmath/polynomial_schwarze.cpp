// http://tog.acm.org/resources/GraphicsGems/category.html
// Schwarze, Jochen, Cubic and Quartic Roots, Graphics Gems, p. 404-407, code: p. 738-786, Roots3And4.c.
// http://tog.acm.org/resources/GraphicsGems/gems/Roots3And4.c

/*
 *  Roots3And4.c
 *
 *  Utility functions to find cubic and quartic roots,
 *  coefficients are passed like this:
 *
 *      c[0] + c[1]*x + c[2]*x^2 + c[3]*x^3 + c[4]*x^4 = 0
 *
 *  The functions return the number of non-complex roots and
 *  put the values into the s array.
 *
 *  Author:         Jochen Schwarze (schwarze@isa.de)
 *
 *  Jan 26, 1990    Version for Graphics Gems
 *  Oct 11, 1990    Fixed sign problem for negative q's in SolveQuartic
 *  	    	    (reported by Mark Podlipec),
 *  	    	    Old-style function definitions,
 *  	    	    IsZero() as a macro
 *  Nov 23, 1990    Some systems do not declare acos() and cbrt() in
 *                  <math.h>, though the functions exist in the library.
 *                  If large coefficients are used, EQN_EPS should be
 *                  reduced considerably (e.g. to 1E-30), results will be
 *                  correct but multiple roots might be reported more
 *                  than once.
 */

#include    <cfloat>
#include    <cmath>
#ifndef M_PI
#define M_PI          3.14159265358979323846
#endif

/* relative tolerance: the solvers work on polynomials scaled to coefficients of
   order 1, where rounding errors amount to a few units of DBL_EPSILON */

#define     EQN_TOL     (64 * DBL_EPSILON)

/* Reduces c[0..n] to a monic polynomial a[0..n] in y = x / scale, |a[i]| <= 1.
   The scale is a power of two, hence exact. Fails when c[n] is zero, or
   negligible to the point of overflowing the division, and on NaN: the callers
   then lower the degree, until a NaN leading coefficient ends the descent. */
static bool ScaleToMonic(const double *c, int n, double *a, double *scale)
{
    int     i, k, e;
    double  largest = 0;

    a[ n ] = 1;
    for (i = 0; i < n; ++i)
    {
	a[ i ] = c[ i ] / c[ n ];
	if (!std::isfinite(a[ i ]))
	    return false;
	largest = std::fmax(largest, pow(fabs(a[ i ]), 1.0 / (n - i)));
    }

    frexp(largest, &e);
    *scale = largest > 0 ? ldexp(1.0, e) : 1;

    for (i = 0; i < n; ++i)
	for (k = i; k < n; ++k)
	    a[ i ] /= *scale;

    return true;
}

/* Newton iterations on the monic polynomial a[0..n], kept only while they
   reduce the residual. */
static double RefineRoot(const double *a, int n, double x)
{
    double  best = x, residual = INFINITY;

    for (int iter = 0; iter < 4; ++iter)
    {
	double f = a[ n ], df = 0;
	for (int i = n - 1; i >= 0; --i)
	{
	    df = df * x + f;
	    f = f * x + a[ i ];
	}

	if (!(fabs(f) < residual))
	    break;
	best = x;
	residual = fabs(f);

	if (f == 0 || df == 0)
	    break;
	x -= f / df;
    }

    return best;
}

/* x^2 + 2px + q = 0; the roots are equal when the discriminant is within tol */
static int SolveNormalQuadric(double p, double q, double tol, double s[ 2 ])
{
    double D = p * p - q;

    if (fabs(D) <= tol)
    {
	s[ 0 ] = - p;
	return 1;
    }
    else if (D < 0)
    {
	return 0;
    }
    else // if (D > 0)
    {
	/* the root without cancellation first, the other one from their product */
	double r = p > 0 ? - p - sqrt(D) : - p + sqrt(D);

	s[ 0 ] = r;
	s[ 1 ] = q / r;
	return 2;
    }
}

int SolveQuadric(double c[ 3 ], double s[ 2 ])
{
    double  a[ 3 ], scale;
    int     i, num;

    if (!ScaleToMonic(c, 2, a, &scale))
    {
	if (std::isnan(c[ 2 ]))
	    return 0;

	/* linear equation */
	s[ 0 ] = - c[ 0 ] / c[ 1 ];
	return std::isfinite(s[ 0 ]) ? 1 : 0;
    }

    num = SolveNormalQuadric(a[ 1 ] / 2, a[ 0 ], EQN_TOL * (a[ 1 ] * a[ 1 ] + fabs(a[ 0 ])), s);

    for (i = 0; i < num; ++i)
	s[ i ] *= scale;

    return num;
}


int SolveCubic(double c[ 4 ], double s[ 3 ])
{
    int     i, num;
    double  a[ 4 ], scale;
    double  sub;
    double  A, B, C;
    double  sq_A, p, q;
    double  cb_p, D;

    if (!ScaleToMonic(c, 3, a, &scale))
	return std::isnan(c[ 3 ]) ? 0 : SolveQuadric(c, s);

    /* normal form: x^3 + Ax^2 + Bx + C = 0 */

    A = a[ 2 ];
    B = a[ 1 ];
    C = a[ 0 ];

    /*  substitute x = y - A/3 to eliminate quadric term:
	x^3 +px + q = 0 */

    sq_A = A * A;
    p = 1.0/3 * (- 1.0/3 * sq_A + B);
    q = 1.0/2 * (2.0/27 * A * sq_A - 1.0/3 * A * B + C);

    /* use Cardano's formula */

    cb_p = p * p * p;
    D = q * q + cb_p;

    /* error on D for errors of EQN_TOL on p and q */
    if (fabs(D) <= EQN_TOL * (fabs(q) + p * p + EQN_TOL))
    {
	if (fabs(q) <= EQN_TOL) /* one triple solution */
	{
	    s[ 0 ] = 0;
	    num = 1;
	}
	else /* one single and one double solution */
	{
	    double u = cbrt(-q);
	    s[ 0 ] = 2 * u;
	    s[ 1 ] = - u;
	    num = 2;
	}
    }
    else if (D < 0) /* Casus irreducibilis: three real solutions */
    {
	double phi = 1.0/3 * acos(std::fmax(-1.0, std::fmin(1.0, -q / sqrt(-cb_p))));
	double t = 2 * sqrt(-p);

	s[ 0 ] =   t * cos(phi);
	s[ 1 ] = - t * cos(phi + M_PI / 3);
	s[ 2 ] = - t * cos(phi - M_PI / 3);
	num = 3;
    }
    else /* one real solution */
    {
	/* the cube root without cancellation, the other one from uv = -p */
	double sqrt_D = sqrt(D);
	double u = q > 0 ? - cbrt(q + sqrt_D) : cbrt(sqrt_D - q);

	s[ 0 ] = u - p / u;
	num = 1;
    }

    /* resubstitute */

    sub = 1.0/3 * A;

    for (i = 0; i < num; ++i)
	s[ i ] = scale * RefineRoot(a, 3, s[ i ] - sub);

    return num;
}


int SolveQuartic(double c[ 5 ], double s[ 4 ])
{
    double  a[ 5 ], scale;
    double  coeffs[ 4 ], zs[ 3 ];
    double  depressed[ 5 ], y[ 5 ], y_scale;
    double  z, u, v, sub, tol;
    double  A, B, C, D;
    double  sq_A, p, q, r;
    int     i, num;

    if (!ScaleToMonic(c, 4, a, &scale))
	return std::isnan(c[ 4 ]) ? 0 : SolveCubic(c, s);

    /* normal form: x^4 + Ax^3 + Bx^2 + Cx + D = 0 */

    A = a[ 3 ];
    B = a[ 2 ];
    C = a[ 1 ];
    D = a[ 0 ];

    /*  substitute x = y - A/4 to eliminate cubic term:
	x^4 + px^2 + qx + r = 0 */

    sq_A = A * A;
    p = - 3.0/8 * sq_A + B;
    q = 1.0/8 * sq_A * A - 1.0/2 * A * B + C;
    r = - 3.0/256*sq_A*sq_A + 1.0/16*sq_A*B - 1.0/4*A*C + D;

    sub = 1.0/4 * A;

    if (fabs(p) <= EQN_TOL && fabs(q) <= EQN_TOL && fabs(r) <= EQN_TOL)
    {
	/* one quadruple solution */
	s[ 0 ] = - scale * sub;
	return 1;
    }

    /* close roots leave small p, q and r: scale again, along with the error */

    depressed[ 0 ] = r;
    depressed[ 1 ] = q;
    depressed[ 2 ] = p;
    depressed[ 3 ] = 0;
    depressed[ 4 ] = 1;
    ScaleToMonic(depressed, 4, y, &y_scale);
    r = y[ 0 ];
    q = y[ 1 ];
    p = y[ 2 ];
    tol = std::fmin(EQN_TOL / (y_scale * y_scale * y_scale * y_scale), 1e-6);

    /* solve the resolvent cubic ... */

    coeffs[ 0 ] = 1.0/2 * r * p - 1.0/8 * q * q;
    coeffs[ 1 ] = - r;
    coeffs[ 2 ] = - 1.0/2 * p;
    coeffs[ 3 ] = 1;

    num = SolveCubic(coeffs, zs);

    /* ... and take the largest real solution, for which u and v are positive ... */

    z = zs[ 0 ];
    for (i = 1; i < num; ++i)
	z = std::fmax(z, zs[ i ]);

    /* ... to build two quadric equations. uv = |q|/2: the smaller one comes from
       the larger one, whose square root is accurate */

    u = std::fmax(z * z - r, 0.0);
    v = std::fmax(2 * z - p, 0.0);

    if (u > v)
    {
	u = sqrt(u);
	v = fabs(q) / (2 * u);
    }
    else if (v > 0)
    {
	v = sqrt(v);
	u = fabs(q) / (2 * v);
    }

    if (q < 0)
	v = - v;

    num = SolveNormalQuadric(v / 2, z - u, tol, s);
    num += SolveNormalQuadric(- v / 2, z + u, tol, s + num);

    /* resubstitute */

    for (i = 0; i < num; ++i)
	s[ i ] = scale * RefineRoot(a, 4, y_scale * s[ i ] - sub);

    return num;
}
