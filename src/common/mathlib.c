/* mathlib.c - math helpers of the Xbox build (decompiled from default.xbe) */
#include "mathlib.h"

/* 240220: out = (v.xyz, 1) * m (row vector times a 4x4 row-major matrix); stdcall, returns out */
vec4_t *__attribute__((stdcall)) Vec3TransformRowMat4(vec4_t *out, const float *v, const float *m)
{
    float x = v[0], y = v[1], z = v[2];
    float r0 = x * m[0] + y * m[4] + z * m[8] + m[12];
    float r1 = x * m[1] + y * m[5] + z * m[9] + m[13];
    float r2 = x * m[2] + y * m[6] + z * m[10] + m[14];
    float r3 = x * m[3] + y * m[7] + z * m[11] + m[15];
    (*out)[0] = r0; (*out)[1] = r1; (*out)[2] = r2; (*out)[3] = r3;
    return out;
}

/* 2402AB: out = v * m for a 4-component row vector */
vec4_t *__attribute__((stdcall)) Vec4TransformRowMat4(vec4_t *out, const float *v, const float *m)
{
    float x = v[0], y = v[1], z = v[2], w = v[3];
    float r0 = x * m[0] + y * m[4] + z * m[8] + w * m[12];
    float r1 = x * m[1] + y * m[5] + z * m[9] + w * m[13];
    float r2 = x * m[2] + y * m[6] + z * m[10] + w * m[14];
    float r3 = x * m[3] + y * m[7] + z * m[11] + w * m[15];
    (*out)[0] = r0; (*out)[1] = r1; (*out)[2] = r2; (*out)[3] = r3;
    return out;
}
