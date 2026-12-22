/* round floats on assignment like the original's x87 code (gcc's default "fast" keeps them in registers) */
#pragma GCC optimize ("excess-precision=standard")
/* pm_math_w2.c - math helpers the movement code needs (decompiled from default.xbe) */
#include "pm_defs_w2.h"

/* 067460: AngleVectorsTranspose (eax = angles, ecx = forward, edx = right, esi = up): the rows of the inverse
 * (transposed) rotation of AngleVectors */
void AngleVectorsTranspose(const float *angles, float *forward, float *right, float *up)
{
    xreal a = angles[YAW] * D(M_PI * 2 / 360);
    float sy = (float)sin(a);
    xreal cy = cos(a);
    a = angles[PITCH] * D(M_PI * 2 / 360);
    float sp = (float)sin(a), cp = (float)cos(a);
    a = angles[ROLL] * D(M_PI * 2 / 360);
    float sr = (float)sin(a), cr = (float)cos(a);
    if (forward) {
        forward[0] = (float)(cp * cy);
        forward[1] = (float)((xreal)sr * sp * cy - (xreal)cr * sy);
        forward[2] = (float)((xreal)cr * sp * cy + (xreal)sr * sy);
    }
    if (right) {
        right[0] = cp * sy;
        right[1] = (float)((xreal)sr * sp * sy + cr * cy);
        right[2] = (float)((xreal)cr * sp * sy - sr * cy);
    }
    if (up) {
        up[0] = -sp;
        up[1] = sr * cp;
        up[2] = cr * cp;
    }
}

/* 1BA870: VectorNormalize (ecx = v): returns the length (unrounded, on the x87 stack) */
xreal VectorNormalize(float *v)
{
    xreal length = xsqrt(((xreal)v[0] * v[0] + (xreal)v[1] * v[1]) + (xreal)v[2] * v[2]);
    if (length != 0.0f) {
        xreal ilength = 1.0f / length;
        v[0] = (float)(ilength * v[0]);
        v[1] = (float)(ilength * v[1]);
        v[2] = (float)(ilength * v[2]);
    }
    return length;
}

/* 1BA770: Length (eax = v): unrounded, on the x87 stack */
xreal Length(const float *v)
{
    return xsqrt(((xreal)v[0] * v[0] + (xreal)v[1] * v[1]) + (xreal)v[2] * v[2]);
}
