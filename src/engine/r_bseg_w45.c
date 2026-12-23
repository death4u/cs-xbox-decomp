/* r_bseg_w45.c - a segmented beam (GoldSrc r_beam.c R_DrawSegs), agent w45 */
#define W43_DEFINES_R_DrawSegs
#include "r_w45.h"

/* 087EA0: R_DrawSegs: a point-to-point beam as screen-facing quads (Begin(TRI_QUADS) by the caller): each segment
 * point is displaced by the noise table (fractal: along vup, then vright by cos(3 pi fraction + freq); sine noise:
 * around the beam by sin / cos of the phase), the beam is widened along the screen-space normal of the segment, the
 * texture scrolls by freq * speed, brightness follows FBEAM_SHADEIN / FBEAM_SHADEOUT. */
void R_DrawSegs(const float *source, const float *delta, float width, float scale, float freq, float speed, int segments,
                int flags)
{
    float length, div, vStep, vLast, brightness, fraction, factor, nwidth, n0f, n1f, n2f;
    int sine;
    vec3_t point, last1, last2, tmp, screen, screenLast;
    int i, noiseIndex, noiseStep;
    xreal d, a0, a1, n0, n1, n2, fe, p0, p1, x, c, d0, d1, len;
    float a2, m0, m1, m2;

    if (segments < 2)
        return;
    if (segments > NOISE_DIVISIONS)
        segments = NOISE_DIVISIONS;
    d = R_sqrt((xreal)delta[0] * delta[0] + (xreal)delta[1] * delta[1] + (xreal)delta[2] * delta[2]) * 0.01;
    length = d;
    if (d < 0.5)
        length = 0.5;
    d = 1.0 / (xreal)(segments - 1);
    div = d;
    vStep = d * length;
    vLast = fmod((xreal)freq * speed, 1.0);
    sine = flags & FBEAM_SINENOISE;
    if (sine) {
        if (segments < 16)
            segments = 16;
        scale = (xreal)scale * 100.0f;
        length = (xreal)segments * 0.1;
    } else
        scale = (xreal)length * scale;

    ScreenTransform(source, screenLast);
    point[0] = (xreal)div * delta[0] + source[0];
    point[1] = (xreal)div * delta[1] + source[1];
    point[2] = (xreal)div * delta[2] + source[2];
    ScreenTransform(point, screen);
    tmp[0] = (xreal)screen[0] - screenLast[0];
    tmp[2] = 0;
    tmp[1] = (xreal)screen[1] - screenLast[1];
    VectorNormalize(tmp);
    /* the normal: perpendicular to the beam on the screen */
    a0 = (xreal)vup[0] * tmp[0];
    a1 = (xreal)vup[1] * tmp[0];
    a2 = (xreal)vup[2] * tmp[0];
    tmp[1] = -tmp[1];
    n0f = (xreal)tmp[1] * vright[0] + a0;
    n1 = (xreal)tmp[1] * vright[1] + a1;
    n2 = (xreal)tmp[1] * vright[2] + a2;
    last1[0] = (xreal)n0f * width + source[0];
    last1[1] = n1 * width + source[1];
    last1[2] = width * n2 + source[2];
    nwidth = -width;
    last2[0] = (xreal)n0f * nwidth + source[0];
    last2[1] = n1 * nwidth + source[1];
    last2[2] = n2 * nwidth + source[2];

    noiseStep = Q_ftol((xreal)div * 128.0f * 65536.0);
    noiseIndex = sine ? 0 : noiseStep;
    brightness = (flags & FBEAM_SHADEIN) ? 0.0f : 1.0f;
    for (i = 1; i < segments; i++) {
        fraction = (xreal)i * div;
        W43_TRI->Brightness(brightness);
        W43_TRI->TexCoord2f(0, vLast);
        W43_TRI->Vertex3fv(last1);
        W43_TRI->Brightness(brightness);
        W43_TRI->TexCoord2f(1, vLast);
        W43_TRI->Vertex3fv(last2);
        if (flags & FBEAM_SHADEIN)
            brightness = fraction;
        else if (flags & FBEAM_SHADEOUT)
            brightness = 1.0 - (xreal)fraction;

        point[0] = (xreal)fraction * delta[0] + source[0];
        point[1] = (xreal)fraction * delta[1] + source[1];
        point[2] = (xreal)fraction * delta[2] + source[2];
        if (scale != 0) {
            fe = (xreal)scale * rgNoise[noiseIndex >> 16];
            factor = fe;
            if (sine) {
                x = (xreal)fraction * length * M_PI + freq;
                c = R_sin(x) * factor;
                point[0] = (xreal)vup[0] * c + point[0];
                point[1] = (xreal)vup[1] * c + point[1];
                point[2] = c * vup[2] + point[2];
                c = R_cos(x) * factor;
                point[0] = (xreal)vright[0] * c + point[0];
                point[1] = (xreal)vright[1] * c + point[1];
            } else {
                p0 = (xreal)factor * vup[0] + point[0];
                p1 = (xreal)factor * vup[1] + point[1];
                point[2] = (xreal)factor * vup[2] + point[2];
                c = R_cos((xreal)fraction * (double)0x1.2d97c7f3321d2p+3 /* 3 pi */ + freq) * fe;
                factor = c;
                point[0] = c * vright[0] + p0;
                point[1] = (xreal)factor * vright[1] + p1;
                c = factor;
            }
            point[2] = c * vright[2] + point[2];
        }
        ScreenTransform(point, screen);
        d0 = (xreal)screen[0] - screenLast[0];
        d1 = (xreal)screen[1] - screenLast[1];
        len = R_sqrt(d1 * d1 + d0 * d0);
        if (len != 0) {
            len = 1.0f / len;
            d0 = d0 * len;
            d1 = d1 * len;
        }
        m0 = vup[0] * d0;
        m1 = vup[1] * d0;
        m2 = vup[2] * d0;
        d1 = -d1;
        n0 = vright[0] * d1 + m0;
        n1f = d1 * vright[1] + m1;
        n2f = d1 * vright[2] + m2;
        last1[0] = width * n0 + point[0];
        last1[1] = (xreal)n1f * width + point[1];
        last1[2] = (xreal)n2f * width + point[2];
        last2[0] = nwidth * n0 + point[0];
        last2[1] = (xreal)n1f * nwidth + point[1];
        last2[2] = (xreal)n2f * nwidth + point[2];
        vLast = (xreal)vLast + vStep;
        W43_TRI->Brightness(brightness);
        W43_TRI->TexCoord2f(1, vLast);
        W43_TRI->Vertex3fv(last2);
        W43_TRI->Brightness(brightness);
        W43_TRI->TexCoord2f(0, vLast);
        W43_TRI->Vertex3fv(last1);
        screenLast[0] = screen[0];
        screenLast[1] = screen[1];
        vLast = fmod(vLast, 1.0);
        noiseIndex += noiseStep;
    }
}
