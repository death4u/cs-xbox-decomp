/* mathlib_w44.c - mathlib.c rest (agent w44): AngleMatrix, CrossProduct, VectorVectors, VectorAngles, the
 * rotation / transform concatenations and the 4x4 inverse.  Sums follow the original's order of additions. */
#include "mathlib_w44.h"

/* 067540: AngleMatrix (ecx = angles, eax = matrix): the 3x4 rotation of pitch / yaw / roll in degrees, no translation */
void AngleMatrix(const float *angles, float (*matrix)[4])
{
    xreal angle, sy, cy, sp;
    float cp, sr, cr;
    xreal t, q;

    angle = angles[YAW] * (double)(M_PI * 2 / 360);
    sy = sinl(angle);
    cy = cosl(angle);
    angle = angles[PITCH] * (double)(M_PI * 2 / 360);
    sp = sinl(angle);
    cp = (float)cosl(angle);
    angle = angles[ROLL] * (double)(M_PI * 2 / 360);
    matrix[0][3] = 0;
    matrix[1][3] = 0;
    matrix[2][3] = 0;
    sr = (float)sinl(angle);
    cr = (float)cosl(angle);

    matrix[0][0] = (float)(cp * cy);
    matrix[1][0] = (float)(cp * sy);
    matrix[2][0] = (float)-sp;
    t = sr * sp;
    matrix[0][1] = (float)(t * cy - cr * sy);
    matrix[1][1] = (float)(t * sy + cr * cy);
    matrix[2][1] = sr * cp;
    q = sp * cr;
    matrix[0][2] = (float)(q * cy + sr * sy);
    matrix[1][2] = (float)(q * sy - sr * cy);
    matrix[2][2] = cr * cp;
}

/* 067830: CrossProduct_eng (the engine's copy; the game DLL's is 17ADE0 CrossProduct) (ecx = v1, eax = v2, edx = cross) */
void CrossProduct_eng(const float *v1, const float *v2, float *cross)
{
    cross[0] = v2[2] * v1[1] - v1[2] * v2[1];
    cross[1] = v1[2] * v2[0] - v1[0] * v2[2];
    cross[2] = v1[0] * v2[1] - v2[0] * v1[1];
}

/* 067860: VectorVectors (edx = forward, ecx = right, esi = up): a right and up vector perpendicular to forward */
void VectorVectors(const float *forward, float *right, float *up)
{
    if (forward[0] == 0 && forward[1] == 0) {
        right[0] = 1;
        right[1] = 0;
        right[2] = 0;
        up[0] = -forward[2];
        up[1] = 0;
        up[2] = 0;
        return;
    }
    /* right = (forward[1], -forward[0], 0) as the original computes it (the 0.0f products are kept) */
    right[0] = forward[1] - forward[2] * 0.0f;
    right[1] = forward[2] * 0.0f - forward[0];
    right[2] = forward[0] * 0.0f - forward[1] * 0.0f;
    VectorNormalize(right);
    up[0] = forward[2] * right[1] - forward[1] * right[2];
    up[1] = right[2] * forward[0] - right[0] * forward[2];
    up[2] = forward[1] * right[0] - forward[0] * right[1];
    VectorNormalize(up);
}

/* 067910: VectorAngles_eng (the engine's copy; the game DLL's is 1BA790 VectorAngles) (ecx = forward, edx = angles): pitch and yaw in degrees in [0, 360), roll 0 */
void VectorAngles_eng(const float *forward, float *angles)
{
    xreal yaw, pitch, tmp;
    if (forward[1] == 0 && forward[0] == 0) {
        angles[2] = 0;
        angles[0] = forward[2] > 0 ? 90.0f : 270.0f;
        angles[1] = 0;
        return;
    }
    yaw = atan2l(forward[1], forward[0]) * (double)(180 / M_PI);
    if (yaw < 0)
        yaw += 360.0f;
    tmp = sqrtl((xreal)forward[1] * forward[1] + (xreal)forward[0] * forward[0]);
    pitch = atan2l(forward[2], tmp) * (double)(180 / M_PI);
    if (pitch < 0)
        pitch += 360.0f;
    angles[0] = (float)pitch;
    angles[2] = 0;
    angles[1] = (float)yaw;
}

/* 0679E0: R_ConcatRotations (ecx = in1, eax = in2, edx = out): out = in1 * in2 (3x3) */
void R_ConcatRotations(float in1[3][3], float in2[3][3], float out[3][3])
{
#define M(i, j, k) ((xreal)in1[i][k] * in2[k][j])
    out[0][0] = (float)(M(0, 0, 0) + M(0, 0, 1) + M(0, 0, 2));
    out[0][1] = (float)(M(0, 1, 1) + M(0, 1, 2) + M(0, 1, 0));
    out[0][2] = (float)(M(0, 2, 1) + M(0, 2, 2) + M(0, 2, 0));
    out[1][0] = (float)(M(1, 0, 1) + M(1, 0, 0) + M(1, 0, 2));
    out[1][1] = (float)(M(1, 1, 2) + M(1, 1, 1) + M(1, 1, 0));
    out[1][2] = (float)(M(1, 2, 2) + M(1, 2, 1) + M(1, 2, 0));
    out[2][0] = (float)(M(2, 0, 0) + M(2, 0, 2) + M(2, 0, 1));
    out[2][1] = (float)(M(2, 1, 2) + M(2, 1, 1) + M(2, 1, 0));
    out[2][2] = (float)(M(2, 2, 2) + M(2, 2, 1) + M(2, 2, 0));
}

/* 067AC0: R_ConcatTransforms (eax = in1, ecx = in2, edx = out): out = in1 * in2 for 3x4 transforms */
void R_ConcatTransforms(float (*in1)[4], float (*in2)[4], float (*out)[4])
{
    int i, j;
    out[0][0] = (float)(M(0, 0, 0) + M(0, 0, 1) + M(0, 0, 2));
    for (j = 1; j < 3; j++)
        out[0][j] = (float)(M(0, j, 1) + M(0, j, 0) + M(0, j, 2));
    out[0][3] = (float)(M(0, 3, 1) + M(0, 3, 0) + M(0, 3, 2) + in1[0][3]);
    for (i = 1; i < 3; i++) {
        for (j = 0; j < 3; j++)
            out[i][j] = (float)(M(i, j, 2) + M(i, j, 1) + M(i, j, 0));
        out[i][3] = (float)(M(i, 3, 2) + M(i, 3, 1) + M(i, 3, 0) + in1[i][3]);
    }
#undef M
}

/* 066CB0: InvertMatrix (eax = in, ebx = out): the inverse of a column-major 4x4 matrix by Gauss-Jordan elimination
 * with partial pivoting (Mesa's invert_matrix); returns 0 (out untouched) when the matrix is singular.  The first two
 * elimination steps multiply by the pivot's reciprocal; the first multipliers are rounded to float, the last kept. */
#define W44_SWAP_ROWS(a, b) { float *_tmp = a; (a) = (b); (b) = _tmp; }
int InvertMatrix(const float *m, float *out)
{
    float wtmp[4][8];
    float m1, m2, s, *r0, *r1, *r2, *r3;
    xreal inv, m3, xs;
    int i, k;

    r0 = wtmp[0]; r1 = wtmp[1]; r2 = wtmp[2]; r3 = wtmp[3];
    for (i = 0; i < 4; i++) {
        float *r = wtmp[i];
        r[0] = m[i]; r[1] = m[4 + i]; r[2] = m[8 + i]; r[3] = m[12 + i];
        r[4] = r[5] = r[6] = r[7] = 0;
        r[4 + i] = 1.0f;
    }

    /* choose pivot - or die */
    if (__builtin_fabsf(r3[0]) > __builtin_fabsf(r2[0])) W44_SWAP_ROWS(r3, r2);
    if (__builtin_fabsf(r2[0]) > __builtin_fabsf(r1[0])) W44_SWAP_ROWS(r2, r1);
    if (__builtin_fabsf(r1[0]) > __builtin_fabsf(r0[0])) W44_SWAP_ROWS(r1, r0);
    if (0.0 == r0[0])
        return 0;

    /* eliminate first variable */
    inv = 1.0f / r0[0];
    m1 = (float)(inv * r1[0]);
    m2 = (float)(inv * r2[0]);
    m3 = inv * r3[0];
    for (k = 1; k < 4; k++) {
        s = r0[k];
        r1[k] = r1[k] - m1 * s; r2[k] = r2[k] - m2 * s; r3[k] = (float)(r3[k] - m3 * s);
    }
    for (k = 4; k < 8; k++) {
        s = r0[k];
        if (s != 0.0) { r1[k] = r1[k] - m1 * s; r2[k] = r2[k] - m2 * s; r3[k] = (float)(r3[k] - m3 * s); }
    }

    /* choose pivot - or die */
    if (__builtin_fabsf(r3[1]) > __builtin_fabsf(r2[1])) W44_SWAP_ROWS(r3, r2);
    if (__builtin_fabsf(r2[1]) > __builtin_fabsf(r1[1])) W44_SWAP_ROWS(r2, r1);
    if (0.0 == r1[1])
        return 0;

    /* eliminate second variable */
    inv = 1.0f / r1[1];
    m2 = (float)(inv * r2[1]);
    m3 = inv * r3[1];
    for (k = 2; k < 4; k++) {
        r2[k] = r2[k] - m2 * r1[k]; r3[k] = (float)(r3[k] - m3 * r1[k]);
    }
    for (k = 4; k < 8; k++) {
        s = r1[k];
        if (s != 0.0) { r2[k] = r2[k] - m2 * s; r3[k] = (float)(r3[k] - m3 * s); }
    }

    /* choose pivot - or die */
    if (__builtin_fabsf(r3[2]) > __builtin_fabsf(r2[2])) W44_SWAP_ROWS(r3, r2);
    if (0.0 == r2[2])
        return 0;

    /* eliminate third variable */
    m3 = (xreal)r3[2] / r2[2];
    for (k = 3; k < 8; k++)
        r3[k] = (float)(r3[k] - m3 * r2[k]);

    /* last check */
    if (0.0 == r3[3])
        return 0;

    xs = 1.0 / r3[3];                 /* now back substitute row 3 */
    for (k = 4; k < 8; k++) r3[k] = (float)(xs * r3[k]);
    m2 = r2[3];                       /* now back substitute row 2 */
    xs = 1.0 / r2[2];
    for (k = 4; k < 8; k++) r2[k] = (float)((r2[k] - m2 * r3[k]) * xs);
    m1 = r1[3];
    for (k = 4; k < 8; k++) r1[k] = r1[k] - m1 * r3[k];
    m1 = r0[3];
    for (k = 4; k < 8; k++) r0[k] = r0[k] - m1 * r3[k];
    m1 = r1[2];                       /* now back substitute row 1 */
    xs = 1.0 / r1[1];
    for (k = 4; k < 8; k++) r1[k] = (float)((r1[k] - m1 * r2[k]) * xs);
    m1 = r0[2];
    for (k = 4; k < 8; k++) r0[k] = r0[k] - m1 * r2[k];
    m1 = r0[1];                       /* now back substitute row 0 */
    xs = 1.0 / r0[0];
    for (k = 4; k < 8; k++) r0[k] = (float)((r0[k] - m1 * r1[k]) * xs);

    for (k = 0; k < 4; k++) {
        out[4 * k + 0] = r0[4 + k];
        out[4 * k + 1] = r1[4 + k];
        out[4 * k + 2] = r2[4 + k];
        out[4 * k + 3] = r3[4 + k];
    }
    return 1;
}
