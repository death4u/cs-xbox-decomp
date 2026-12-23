/* r_bring_w45.c - a beam ring between two points (GoldSrc r_beam.c R_DrawRing), agent w45 */
#define W43_DEFINES_R_DrawRing
#include "r_w45.h"

/* 088F70: R_DrawRing (ecx = source, eax = delta): a circle through source and source + delta, in the plane of delta
 * and z (TRI_QUAD_STRIP by the caller), pi segments per input segment (at most 1024), culled by the PVS and the
 * frustum, displaced by the noise table (regenerated every eighth of the circle when there is an amplitude), widened
 * along the screen-space normal.  delta is halved in place (the caller's pbeam->delta). */
void R_DrawRing(const float *source, const float *delta, float width, float scale, float freq, float speed, int segments)
{
    float length, div, vStep, vLast, amp, radius, factor, nf;
    vec3_t center, xaxis, yaxis, mins, maxs, point, screen, screenLast, tmp, last1, last2;
    float *d = (float *)delta;
    int i, j, segs, noiseIndex, noiseStep;
    xreal x, s, c, d0, d1, p2, a0, a1, n1, n2, nw;
    float a2, n0f;
    double freqd;

    if (segments < 2)
        return;
    segs = Q_ftol((xreal)segments * M_PI);
    if (segs > NOISE_DIVISIONS * 8)
        segs = NOISE_DIVISIONS * 8;
    x = R_sqrt((xreal)delta[0] * delta[0] + (xreal)delta[1] * delta[1] + (xreal)delta[2] * delta[2]) * (double)0x1.015bf9217271ap-5 /* 0.01 pi */;
    length = x;
    if (x < 0.5)
        length = 0.5;
    x = 1.0 / (xreal)(segs - 1);
    div = x;
    vStep = x * length * 0.125;
    vLast = fmod((xreal)freq * speed, 1.0);
    amp = (xreal)length * scale * 0.125;
    noiseStep = Q_ftol((xreal)div * 128.0f * 65536.0) << 3;
    noiseIndex = 0;
    d0 = (xreal)d[0] * 0.5f;
    d[0] = d0;
    d1 = (xreal)d[1] * 0.5f;
    d[1] = d1;
    xaxis[2] = (xreal)d[2] * 0.5f;
    d[2] = xaxis[2];
    center[0] = d0 + source[0];
    center[1] = d1 + source[1];
    center[2] = (xreal)xaxis[2] + source[2];
    xaxis[0] = d0;
    xaxis[1] = d1;
    radius = R_sqrt((xreal)xaxis[0] * xaxis[0] + (xreal)xaxis[1] * xaxis[1] + (xreal)xaxis[2] * xaxis[2]);
    maxs[0] = (xreal)radius + center[0];
    maxs[1] = (xreal)radius + center[1];
    maxs[2] = (xreal)center[2] + amp;
    mins[0] = (xreal)center[0] - radius;
    mins[1] = (xreal)center[1] - radius;
    mins[2] = (xreal)center[2] - amp;
    if (!cl_worldmodel || !PVSNode(cl_worldmodel->nodes, mins, maxs))
        return;
    if (R_CullBox(maxs, mins))   /* (the arguments swapped, as in GoldSrc) */
        return;
    yaxis[0] = xaxis[1];
    yaxis[1] = -xaxis[0];
    yaxis[2] = 0;
    VectorNormalize(yaxis);
    yaxis[0] = (xreal)yaxis[0] * radius;
    yaxis[1] = (xreal)yaxis[1] * radius;
    yaxis[2] = (xreal)yaxis[2] * radius;
    j = segs / 8;
    freqd = freq;
    for (i = 0; i <= segs; i++) {
        x = (xreal)i * div;
        p2 = x;
        x = (x + x) * M_PI;
        s = R_sin(x);
        c = R_cos(x);
        point[0] = (yaxis[0] * c + s * xaxis[0]) + center[0];
        point[1] = (yaxis[1] * c + s * xaxis[1]) + center[1];
        x = (c * yaxis[2] + s * xaxis[2]) + center[2];
        c = (xreal)amp * rgNoise[(noiseIndex >> 16) & (NOISE_DIVISIONS - 1)];
        factor = c;
        point[0] = vup[0] * c + point[0];
        point[1] = vup[1] * c + point[1];
        x = x + c * vup[2];
        c = R_cos(p2 * (double)0x1.2d97c7f3321d2p+6 /* 24 pi */ + freqd) * factor;
        point[0] = vright[0] * c + point[0];
        point[1] = vright[1] * c + point[1];
        point[2] = c * vright[2] + x;
        ScreenTransform(point, screen);
        if (i != 0) {
            tmp[0] = (xreal)screen[0] - screenLast[0];
            tmp[2] = 0;
            tmp[1] = (xreal)screen[1] - screenLast[1];
            VectorNormalize(tmp);
            a0 = (xreal)tmp[0] * vup[0];
            a1 = (xreal)tmp[0] * vup[1];
            a2 = (xreal)tmp[0] * vup[2];
            nf = -tmp[1];
            n0f = (xreal)nf * vright[0] + a0;
            n1 = (xreal)nf * vright[1] + a1;
            n2 = (xreal)nf * vright[2] + a2;
            last1[0] = (xreal)n0f * width + point[0];
            last1[1] = n1 * width + point[1];
            last1[2] = width * n2 + point[2];
            nw = -(xreal)width;
            last2[0] = n0f * nw + point[0];
            last2[1] = n1 * nw + point[1];
            last2[2] = n2 * nw + point[2];
            vLast = (xreal)vLast + vStep;
            W43_TRI->TexCoord2f(1, vLast);
            W43_TRI->Vertex3fv(last2);
            W43_TRI->TexCoord2f(0, vLast);
            W43_TRI->Vertex3fv(last1);
        }
        screenLast[0] = screen[0];
        screenLast[1] = screen[1];
        vLast = fmod(vLast, 1.0);
        noiseIndex += noiseStep;
        if (--j == 0 && scale != 0) {
            j = segs / 8;
            FracNoise(rgNoise, NOISE_DIVISIONS);
        }
    }
}
