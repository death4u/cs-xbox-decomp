/* pm_math_w2.c - math helpers the movement code needs (decompiled from default.xbe) */
#include "mathlib.h"

/* 067460: AngleVectorsTranspose (eax = angles, ecx = forward, edx = right, esi = up): the rows of the inverse
 * (transposed) rotation of AngleVectors */
void AngleVectorsTranspose(const float *angles, float *forward, float *right, float *up)
{
    xreal a = angles[YAW] * (M_PI * 2 / 360);
    float sy = (float)sin(a);
    xreal cy = cos(a);
    a = angles[PITCH] * (M_PI * 2 / 360);
    float sp = (float)sin(a), cp = (float)cos(a);
    a = angles[ROLL] * (M_PI * 2 / 360);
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
