#pragma once

#include <stdlib.h>
#if defined(__cplusplus)
#include <cmath>
#include <limits>
#else
#include <math.h>
#endif
#include <float.h>


// Constants rounded for 21 decimals
#ifndef M_E
#define M_E 2.71828182845904523536
#endif // M_E

#ifndef M_LOG2E
#define M_LOG2E 1.44269504088896340736
#endif // M_LOG2E

#ifndef M_LOG10E
#define M_LOG10E 0.434294481903251827651
#endif // M_LOG10E

#ifndef M_LN2
#define M_LN2 0.693147180559945309417
#endif // M_LN2

#ifndef M_LN10
#define M_LN10 2.30258509299404568402
#endif // M_LN10
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif // M_PI
#ifndef M_PI_2
#define M_PI_2 1.57079632679489661923
#endif // M_PI_2

#ifndef M_PI_4
#define M_PI_4 0.785398163397448309616
#endif // M_PI_4

#ifndef M_1_PI
#define M_1_PI 0.318309886183790671538
#endif // M_1_PI

#ifndef M_2_PI
#define M_2_PI 0.636619772367581343076
#endif // M_2_PI

#ifndef M_1_SQRTPI
#define M_1_SQRTPI 0.564189583547756286948
#endif // M_1_SQRTPI
#ifndef M_2_SQRTPI
#define M_2_SQRTPI 1.12837916709551257390
#endif // M_2_SQRTPI
#ifndef M_SQRT2
#define M_SQRT2 1.41421356237309504880
#endif // M_SQRT2
#ifndef M_SQRT_2
#define M_SQRT_2 0.707106781186547524401
#endif // M_SQRT_2

#ifndef DBL_EPSILON
#define DBL_EPSILON 2.2204460492503131e-16
#endif
#ifndef FLT_EPSILON
#define FLT_EPSILON 1.1920928955078125e-07
#endif

// (Retirees le 2026-12-01, debt_cgmath.md n° 4 : les macros globales ABS, MIN,
//  MAX, MIN3, MAX3, CLAMP, SWAP, SAFE_DELETE, SAFE_ARRAY_DELETE, SAFE_FREE,
//  DASSERT, DPRINTF, DEGTORAD, RADTODEG et EPSILON. Diffusees par cgmath.h dans
//  la plupart des unites de cgmesh, cgimg et cgarchi, elles reecrivaient tout
//  identifiant homonyme -- un `static constexpr float EPSILON` local, une
//  enumeration MAX... Leurs usages sont passes a std::min, std::max,
//  std::clamp, std::abs, FLT_EPSILON et a l'expression en clair (x*M_PI/180.).
//  Les constantes M_* sont toutes gardees par #ifndef : definies a la meme
//  valeur par <cmath> sous _USE_MATH_DEFINES, elles ne se redefinissent plus.)

static inline int sign(float number)
{
	if (number > 0.0f)
		return 1;
	if (number < 0.0f)
		return -1;
	else
		return 0;
}

// interpolations
extern float smoothstep (float a, float b, float x);

extern float interpolation_linear (float a, float b, float x);
extern float interpolation_cosine (float a, float b, float x);
extern float interpolation_cubic  (float a, float b, float c, float d, float x);

// filters
extern float filter_raised_cosine_filter (float T, float alpha, float x);

// output
extern void output_1array (float *signal, int size, const char *filename);
extern void output_2array (float *signal1, float *signal2, int size, char *filename);

// sort
extern int* quicksort_indices (float *array, int size);

extern void sort (int *array, int n);

// sort array1 and update array2
extern void sort_2arrays (float *array1, float *array2, int n);

float search_min (float *array, int n);
float search_max (float *array, int n);
void convolution (float *signal, int n, float **_convolution);

// compute 1/sqrt(x) using SSE instructions for efficiency
// from Nick nicolas@capens.net
inline float rsq (float x)
{
	return 1.0f / sqrt (x);
}

// unique IDs generator (singleton)
class IDGenerator
{
private:
	IDGenerator () : m_iCurrentId(0) {};
	~IDGenerator () {};
public:
	static IDGenerator* getInstance (void) { return m_pInstance; }

	unsigned int newId (void) { return m_iCurrentId++; };
private:
	unsigned int m_iCurrentId;
	static IDGenerator *m_pInstance;
};

#ifdef _MSC_VER

//const double infmyreal = std::numeric_limits<double>::infinity();
//const double nanmyreal = std::numeric_limits<double>::quiet_NaN();

//const double inf = (std::numeric_limits<double>::infinity());
//const double nan = (std::numeric_limits<double>::quiet_NaN());
//const double NAN = (std::numeric_limits<double>::quiet_NaN());

#ifndef INFINITY
#define INFINITY std::numeric_limits<float>::infinity()
#endif // INFINITY

#ifdef WIN32
    #ifndef NAN
        static const unsigned long __nan[2] = {0xffffffff, 0x7fffffff};
        #define NAN (*(const float *) __nan)
    #endif
#endif

// (Removed `#define isnan(x) ((x) != (x))`: as a macro it shadowed and broke
//  std::isnan for every consumer of common.h. Callers now use std::isnan.)

#else

// On linux, the std constants are incorrect, so we have
// to trick the compiler into producing inf and nan without
// producing a compile-time warning. Since sin (0.0) = 0.0,
// dividing byt it hides the divide by zero at compile time
// but procudes the correct constants.

/*
const double infmyreal = 1.0 / sin (0.0);
const double nanmyreal = 0.0 / sin (0.0);
const double inf = 1.0 / sin (0.0);
const double nan = 0.0 / sin (0.0);
*/

#endif // _MSC_VER
