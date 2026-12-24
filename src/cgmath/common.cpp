#include <stdio.h>
#include <stdlib.h>

#include <algorithm>
#include <cmath>
#include <numeric>

#include "common.h"

float search_max (float *array, int n)
{
	float max = array[0];
	for (int i=1; i<n; i++)
		if (max < array[i])
			max = array[i];
	return max;
}

float search_min (float *array, int n)
{
	float min = array[0];
	for (int i=1; i<n; i++)
		if (min > array[i])
			min = array[i];
	return min;
}

void convolution (float *signal, int n, float **_convolution)
{
	float *convolution = (float*)malloc(n*sizeof(float));

	for (int i=0; i<n; i++)
	{
		convolution[i] = 0.;
		for (int j=0; j<n; j++)
			convolution[i] += signal[j]*signal[(j+i)%n];
	}

	*_convolution = convolution;
}


float
smoothstep (float a, float b, float x)
{
  if (x<a)
    return 0.0;
  if (x>b)
    return 1.0;
  x = (x-a) / (b-a);
  return (x*x*(3-2*x));
}

float
interpolation_linear (float a, float b, float x)
{
  return a*(1.0-x) + b*x;
}

float
interpolation_cosine (float a, float b, float x)
{
  float w = x*M_PI;
  float t = (1.0 - cos(w))*0.5;
  return a*(1.0 - t) + b*t;
}

float
interpolation_cubic (float a, float b, float c, float d, float x)
{
  float p = (d-c) - (a-b);
  float q = (a-b) - p;
  float r = c-a;
  float s = b;
  return p*x*x*x + q*x*x + r*x + s;
}

//
// filters
//

// http://www.scicos.org/ScicosModNum/modnum_web/src/modnum_422/interf/scicos/help/eng/htm/RCF_c.htm
float filter_raised_cosine_filter (float T, float alpha, float x)
{
	float fabsx = fabs(x);
	if (fabsx < (1.-alpha)/(2.*T))
		return 1.;
	else if (fabsx >= (1.-alpha)/(2.*T) && fabsx <= (1.+alpha)/(2.*T))
		return 0.5 * (1. + cos ((M_PI*T/alpha)*(x-(1.-alpha)/(2*T))));
	else // if (fabsx > (1.+alpha)/(2.*T))
		return 0.;
	
}

// output
void output_1array (float *signal, int size, const char *filename)
{
  FILE *ptr = fopen (filename, "w");
  if (!ptr)
  {
    fprintf (stderr, "output_1array: unable to open %s\n", filename);
    return;
  }
  for (int i=0; i<size; i++)
    fprintf (ptr, "%f\n", signal[i]);
  fclose (ptr);
}

// sort
int*
quicksort_indices (float *array, int size)
{
  if (size < 0) return nullptr;

  int *indices = (int*)malloc(size*sizeof(int));
  if (!indices) return nullptr;
  std::iota (indices, indices + size, 0);

  std::sort (indices, indices + size, [array] (int a, int b) {
    const bool nanA = std::isnan (array[a]);
    const bool nanB = std::isnan (array[b]);
    if (nanA != nanB) return nanB;
    if (!nanA && array[a] != array[b]) return array[a] < array[b];
    return a < b;
  });

  return indices;
}
