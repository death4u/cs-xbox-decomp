/* r_bshape_w45.c - the round beam shapes (GoldSrc r_beam.c R_DrawTorus, R_DrawDisk, R_DrawCylinder), agent w45 */
#define W43_DEFINES_R_DrawTorus
#define W43_DEFINES_R_DrawDisk
#define W43_DEFINES_R_DrawCylinder
#include "r_w45.h"

/* 0884B0: R_DrawTorus: a ring of radius freq * delta[2] around source in the xy plane (TRI_QUAD_STRIP by the caller),
 * displaced by the noise table along vup and vright (cos(3 pi fraction + freq)), widened along its screen-space
 * normal, with the texture scrolling by freq * speed. */
void R_DrawTorus(const float *source, const float *delta, float width, float scale, float freq, float speed,
                 int segments)
{
    float length, div, vStep, vLast, factor, nwidth, n1f, n2f, m0, m1, m2;
    vec3_t point, last1, last2, screen, screenLast;
    int i, noiseIndex, noiseStep;
    xreal d, fraction, x, p1, p2, c, d0, d1, len, n0;
    double freqd;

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
    scale = (xreal)length * scale;
    noiseStep = Q_ftol((xreal)div * 128.0f * 65536.0);
    noiseIndex = 0;
    for (i = 0; i <= segments; i++) {
        freqd = freq;
        fraction = (xreal)i * div;
        x = (fraction + fraction) * M_PI;
        point[0] = R_sin(x) * freqd * delta[2] + source[0];
        p1 = R_cos(x) * freqd * delta[2] + source[1];
        c = (xreal)scale * rgNoise[noiseIndex >> 16];
        factor = c;
        point[0] = (xreal)vup[0] * c + point[0];
        point[1] = (xreal)vup[1] * c + p1;
        p2 = (xreal)vup[2] * c + source[2];
        c = R_cos(fraction * (double)0x1.2d97c7f3321d2p+3 /* 3 pi */ + freqd) * factor;
        point[0] = (xreal)vright[0] * c + point[0];
        point[1] = (xreal)vright[1] * c + point[1];
        point[2] = (xreal)vright[2] * c + p2;
        ScreenTransform(point, screen);
        if (i != 0) {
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
            nwidth = -width;
            last2[0] = n0 * nwidth + point[0];
            last2[1] = (xreal)n1f * nwidth + point[1];
            last2[2] = (xreal)n2f * nwidth + point[2];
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
    }
}

/* 0887D0: R_DrawDisk: a flat disk of radius freq * delta[2] around source (TRI_QUAD_STRIP by the caller): every
 * segment a vertex at the centre and one on the rim. */
void R_DrawDisk(const float *source, const float *delta, float freq, float speed, int segments)
{
    float vStep, vLast, div, fraction;
    vec3_t point;
    int i;
    xreal d, length, x;
    double w;

    if (segments < 2)
        return;
    if (segments > NOISE_DIVISIONS)
        segments = NOISE_DIVISIONS;
    length = R_sqrt((xreal)delta[0] * delta[0] + (xreal)delta[1] * delta[1] + (xreal)delta[2] * delta[2]) * 0.01;
    if (length < 0.5)
        length = 0.5f;
    d = 1.0 / (xreal)(segments - 1);
    div = d;
    vStep = d * length;
    vLast = fmod((xreal)freq * speed, 1.0);
    w = (xreal)freq * delta[2];
    for (i = 0; i < segments; i++) {
        fraction = (xreal)i * div;
        point[0] = source[0];
        point[1] = source[1];
        point[2] = source[2];
        W43_TRI->Brightness(1.0f);
        W43_TRI->TexCoord2f(1.0f, vLast);
        W43_TRI->Vertex3fv(point);
        x = ((xreal)fraction + fraction) * M_PI;
        point[2] = source[2];
        point[0] = R_sin(x) * w + source[0];
        point[1] = R_cos(x) * w + source[1];
        W43_TRI->Brightness(1.0f);
        W43_TRI->TexCoord2f(0, vLast);
        W43_TRI->Vertex3fv(point);
        vLast = fmod((xreal)vLast + vStep, 1.0);
    }
}

/* 088950: R_DrawCylinder: a cylinder of radius freq * delta[2] around source, width high (TRI_QUAD_STRIP by the
 * caller): dark at the bottom (source z + width), bright at the top (radius freq * (width + delta[2]), z - width). */
void R_DrawCylinder(const float *source, const float *delta, float width, float freq, float speed, int segments)
{
    float vStep, vLast, div;
    vec3_t point;
    int i;
    xreal d, length, x, w2;
    double freqd, s, c;

    if (segments < 2)
        return;
    if (segments > NOISE_DIVISIONS)
        segments = NOISE_DIVISIONS;
    length = R_sqrt((xreal)delta[0] * delta[0] + (xreal)delta[1] * delta[1] + (xreal)delta[2] * delta[2]) * 0.01;
    if (length < 0.5)
        length = 0.5f;
    d = 1.0 / (xreal)(segments - 1);
    div = d;
    vStep = d * length;
    vLast = fmod((xreal)freq * speed, 1.0);
    freqd = freq;
    for (i = 0; i < segments; i++) {
        x = ((xreal)i * div + (xreal)i * div) * M_PI;
        s = R_sin(x);
        point[0] = (xreal)freqd * delta[2] * s + source[0];
        x = R_cos(x);
        c = x;
        point[1] = x * freqd * delta[2] + source[1];
        point[2] = (xreal)width + source[2];
        W43_TRI->Brightness(0);
        W43_TRI->TexCoord2f(1.0f, vLast);
        W43_TRI->Vertex3fv(point);
        w2 = (xreal)width + delta[2];
        point[0] = freqd * w2 * s + source[0];
        point[1] = w2 * c * freqd + source[1];
        point[2] = (xreal)source[2] - width;
        W43_TRI->Brightness(1.0f);
        W43_TRI->TexCoord2f(0, vLast);
        W43_TRI->Vertex3fv(point);
        vLast = fmod((xreal)vLast + vStep, 1.0);
    }
}
