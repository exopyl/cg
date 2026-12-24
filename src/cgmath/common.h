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

// Aucune macro utilitaire ici (ABS, MIN, MAX, CLAMP, EPSILON...) : cet en-tete
// est inclus presque partout, une macro y reecrirait tout identifiant homonyme.
// Utiliser std::min, std::max, std::clamp, std::abs et FLT_EPSILON.
// Les constantes M_* sont toutes gardees par #ifndef : <cmath> les definit a la
// meme valeur sous _USE_MATH_DEFINES.

// -1, 0 or 1, evaluated in the type of the argument (0 for a NaN).
template <typename T>
inline int sign(T number)
{
	return (number > T(0)) - (number < T(0));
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

// Indices of `array` in ascending order of value. Total order: equal values are
// ranked by index, NaNs come last. The caller releases the result with free().
// Returns nullptr on allocation failure or negative size.
extern int* quicksort_indices (float *array, int size);

float search_min (float *array, int n);
float search_max (float *array, int n);
void convolution (float *signal, int n, float **_convolution);

// compute 1/sqrt(x) using SSE instructions for efficiency
// from Nick nicolas@capens.net
inline float rsq (float x)
{
	return 1.0f / sqrt (x);
}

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

// No isnan macro here: it would shadow and break std::isnan.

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
