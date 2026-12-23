/* vector_c2.c - operators of HLSDK's class Vector that the compiler did not inline (decompiled from default.xbe) */
#include "cbase_c2.h"

/* 103790: Vector_Equal */
int Vector_Equal(const float *a, const float *b) { return a[0] == b[0] && a[1] == b[1] && a[2] == b[2]; }

/* 1037D0: Vector_NotEqual */
int Vector_NotEqual(const float *a, const float *b) { return !(a[0] == b[0] && a[1] == b[1] && a[2] == b[2]); }

/* 103820: Vector_LengthSquared */
float Vector_LengthSquared(const float *v) { return (xreal)v[0] * v[0] + (xreal)v[1] * v[1] + (xreal)v[2] * v[2]; }
