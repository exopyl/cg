#pragma once
// cubic ax^3 + bx^2 + cx + d = 0
// quartic ax^4 + bx^3 + cx^2 + dx + e = 0

extern float polynomial2_eval     (float a, float b, float c, float x);
extern int polynomial2_find_roots (float a, float b, float c, float roots[2]);
extern float polynomial3_eval     (float a, float b, float c, float d, float x);
extern int polynomial3_find_roots (float a, float b, float c, float d, float roots[3]);

// Schwarze: real roots of c[0] + c[1]*x + c[2]*x^2 + ... = 0, returned in s.
// The accuracy does not depend on the scale of the roots or of the coefficients.
// A null leading coefficient lowers the degree; a constant has no root. A
// multiple root is reported at least once, possibly several times by SolveQuartic.
extern int SolveQuadric (double c[3], double s[2]);
extern int SolveCubic   (double c[4], double s[3]);
extern int SolveQuartic (double c[5], double s[4]);
