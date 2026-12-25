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

/* 067330: AngleVectors (cdecl).  angles are pitch, yaw, roll in degrees.  (Calls an empty hook, [378520] = 1141E0.) */
#ifdef PLATFORM_VITA
/* p2 (docs/server_cpu_p2.md, round 5): the six sines and cosines of AngleVectors, cached per thread and keyed on the
 * three angles' bits (sin and cos are pure functions of the bits; the same doubles come back). Each thread that calls
 * it (the main thread, the server thread, the job workers) claims one of 8 caches by its thread pointer with an atomic
 * compare-and-swap; a thread that finds none free computes as before. The test build computes as before. */
#include <stdint.h>
#include "plat_svt_split.h"
typedef struct { uint32_t key[3]; uint32_t valid; double v[6]; } av_entry_t;
#define AV_ENTRIES 128
typedef struct { void *owner; av_entry_t e[AV_ENTRIES]; } av_cache_t;
static av_cache_t s_avcache[8];
static av_cache_t *AVCache(void)
{
    void *tp = svt_thread_pointer();
    for (int i = 0; i < 8; i++) if (__atomic_load_n(&s_avcache[i].owner, __ATOMIC_RELAXED) == tp) return &s_avcache[i];   /* (only this thread ever stores its own pointer) */
    for (int i = 0; i < 8; i++) {
        void *expect = 0;
        if (__atomic_compare_exchange_n(&s_avcache[i].owner, &expect, tp, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) return &s_avcache[i];
    }
    return 0;
}
static void AngleSinCos(const float *angles, double *v)
{
    v[0] = sin(angles[YAW] * (M_PI * 2 / 360)); v[1] = cos(angles[YAW] * (M_PI * 2 / 360));
    v[2] = sin(angles[PITCH] * (M_PI * 2 / 360)); v[3] = cos(angles[PITCH] * (M_PI * 2 / 360));
    v[4] = sin(angles[ROLL] * (M_PI * 2 / 360)); v[5] = cos(angles[ROLL] * (M_PI * 2 / 360));
}
#endif
void AngleVectors(const float *angles, float *forward, float *right, float *up)
{
#ifdef PLATFORM_VITA
    double v[6];
    av_cache_t *c = AVCache();
    if (c) {
        uint32_t k0, k1, k2;
        __builtin_memcpy(&k0, &angles[0], 4); __builtin_memcpy(&k1, &angles[1], 4); __builtin_memcpy(&k2, &angles[2], 4);
        uint32_t h = (k0 * 0x9E3779B1u) ^ (k1 * 0x85EBCA77u) ^ (k2 * 0xC2B2AE3Du); h ^= h >> 15;
        av_entry_t *e = &c->e[h % AV_ENTRIES];
        if (e->valid && e->key[0] == k0 && e->key[1] == k1 && e->key[2] == k2) for (int i = 0; i < 6; i++) v[i] = e->v[i];
        else {
            AngleSinCos(angles, v);
            e->key[0] = k0; e->key[1] = k1; e->key[2] = k2; e->valid = 1;
            for (int i = 0; i < 6; i++) e->v[i] = v[i];
        }
    } else AngleSinCos(angles, v);
    double sy = v[0], cy = v[1], sp = v[2], cp = v[3], sr = v[4], cr = v[5];
#else
    double sy = sin(angles[YAW] * (M_PI * 2 / 360)), cy = cos(angles[YAW] * (M_PI * 2 / 360));
    double sp = sin(angles[PITCH] * (M_PI * 2 / 360)), cp = cos(angles[PITCH] * (M_PI * 2 / 360));
    double sr = sin(angles[ROLL] * (M_PI * 2 / 360)), cr = cos(angles[ROLL] * (M_PI * 2 / 360));
#endif
    float fsy = (float)sy, fsp = (float)sp, fcp = (float)cp, fsr = (float)sr, fcr = (float)cr;
    if (forward) { forward[0] = (float)(fcp * cy); forward[1] = fcp * fsy; forward[2] = -fsp; }
    if (right) {
        right[0] = (float)(fcr * (double)fsy - (double)fsr * fsp * cy);
        right[1] = (float)(fcr * cy * -1.0 - (double)fsr * fsp * fsy);
        right[2] = fsr * fcp * -1.0f;
    }
    if (up) {
        up[0] = (float)((double)fsr * fsy + (double)fcr * fsp * cy);
        up[1] = (float)((double)fcr * fsp * fsy - (double)fsr * cy);
        up[2] = fcr * fcp;
    }
}

/* 067600: NormalizeAngles (ecx = angles): each component into (-180, 180] */
void NormalizeAngles(float *angles_)
{
    ufloat *angles = angles_;   /* (may be a member of a packed entity state: mathlib.h) */
    for (int i = 0; i < 3; i++) {
        if (angles[i] > 180.0) angles[i] -= 360.0f;
        else if (angles[i] < -180.0) angles[i] += 360.0f;
    }
}

/* 0676A0: InterpolateAngles (esi = start, edx = end, edi = output, stack = frac).  Both inputs are normalized in
 * place first; the difference takes the short way round; the result is normalized. */
void InterpolateAngles(float *start_, float *end_, float *output_, float frac)
{
    ufloat *start = start_, *end = end_, *output = output_;   /* (packed entity states: mathlib.h) */
    NormalizeAngles(start);
    NormalizeAngles(end);
    for (int i = 0; i < 3; i++) {
        double d = (double)end[i] - start[i];
        if (d > 180.0f) d -= 360.0f;
        else if (d < -180.0f) d += 360.0f;
        output[i] = (float)(d * frac + start[i]);
    }
    NormalizeAngles(output);
}

/* 067780: VectorTransform (ecx = in, eax = 3x4 matrix, edx = out) */
void VectorTransform(const float *in1, const float in2[3][4], float *out)
{
    out[0] = in1[0] * in2[0][0] + in2[0][2] * in1[2] + in2[0][1] * in1[1] + in2[0][3];
    out[1] = in2[1][2] * in1[2] + in2[1][1] * in1[1] + in2[1][0] * in1[0] + in2[1][3];
    out[2] = in2[2][2] * in1[2] + in2[2][1] * in1[1] + in2[2][0] * in1[0] + in2[2][3];
}

/* 0677D0: VectorCompare (eax, ecx): 1 when all three components are equal */
int VectorCompare(const float *v1_, const float *v2_)
{
    const ufloat *v1 = v1_, *v2 = v2_;   /* (packed entity states: mathlib.h) */
    for (int i = 0; i < 3; i++) if (v1[i] != v2[i]) return 0;
    return 1;
}

/* 066AC0: BoxOnPlaneSide (ecx = emins, eax = emaxs, esi = plane): 1 front, 2 back, 3 both.  The original calls
 * Sys_Error ("BoxOnPlaneSide:  Bad signbits") for signbits > 7, which cannot happen. */
int BoxOnPlaneSide(const float *emins, const float *emaxs, const mplane_t *p)
{
    /* each case of the original's switch sums (e1 n1 + e2 n2) + e0 n0 on the x87 stack; dist1 is stored as a float,
     * dist2 is compared unrounded (p4: was summed n0 first and both rounded: 122 of 4500 boxes on de_aztec's real
     * planes, those touching a slanted plane, came out on the wrong side) */
    const float *n = p->normal;
    const float *a, *b, *c, *d, *e, *f;     /* dist1's corner, dist2's corner: x, y, z */
    if (p->signbits > 7) {
        float zero = 0;
        int sides = p->dist <= zero;
        if (zero < p->dist) sides |= 2;
        return sides;
    }
    a = p->signbits & 1 ? emins : emaxs; d = p->signbits & 1 ? emaxs : emins;
    b = p->signbits & 2 ? emins : emaxs; e = p->signbits & 2 ? emaxs : emins;
    c = p->signbits & 4 ? emins : emaxs; f = p->signbits & 4 ? emaxs : emins;
    float dist1 = ((xreal)b[1] * n[1] + (xreal)c[2] * n[2]) + (xreal)a[0] * n[0];
    xreal dist2 = ((xreal)e[1] * n[1] + (xreal)f[2] * n[2]) + (xreal)d[0] * n[0];
    int sides = p->dist <= dist1;
    if (dist2 < p->dist) sides |= 2;
    return sides;
}
