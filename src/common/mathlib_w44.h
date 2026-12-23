/* mathlib_w44.h - mathlib.c rest (agent w44); the prototypes belong in mathlib.h */
#ifndef MATHLIB_W44_H
#define MATHLIB_W44_H
#include "mathlib.h"
long double sinl(long double); long double cosl(long double); long double sqrtl(long double);
long double atan2l(long double, long double);
xreal VectorNormalize(float *v);                                          /* 1BA870 (ecx = v; pm_math_w2.c) */
void AngleMatrix(const float *angles, float (*matrix)[4]);
void CrossProduct_eng(const float *v1, const float *v2, float *cross);
void VectorVectors(const float *forward, float *right, float *up);
void VectorAngles_eng(const float *forward, float *angles);
void R_ConcatRotations(float in1[3][3], float in2[3][3], float out[3][3]);
void R_ConcatTransforms(float (*in1)[4], float (*in2)[4], float (*out)[4]);
int InvertMatrix(const float *m, float *out);
#endif
