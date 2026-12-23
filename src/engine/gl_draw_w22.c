/* gl_draw_w22.c - texture helpers and 2D drawing of the renderer (GoldSrc gl_draw.c), agent w22. */
#include "r_w22.h"

/* 047990: GL_ComputeScaledSize (eax = width, ebx = height): the power-of-two texture size for an image, rounded down
 * with gl_round_down, reduced by gl_picmip and clamped to gl_max_size */
void GL_ComputeScaledSize(int width, int height, int *scaled_width, int *scaled_height)
{
    int sw, sh;

    for (sw = 1; sw < width; sw <<= 1)
        ;
    if (gl_round_down.value > 0 && width < sw
        && (gl_round_down.value == 1 || sw - width > (sw >> Q_ftol(gl_round_down.value))))
        sw >>= 1;
    for (sh = 1; sh < height; sh <<= 1)
        ;
    if (gl_round_down.value > 0 && height < sh
        && (gl_round_down.value == 1 || sh - height > (sh >> Q_ftol(gl_round_down.value))))
        sh >>= 1;

    sw >>= Q_ftol(gl_picmip.value);
    sh >>= Q_ftol(gl_picmip.value);
    if (gl_max_size.value == 0)
        gl_max_size.value = 1024;
    if ((xreal)sw > gl_max_size.value)
        sw = Q_ftol(gl_max_size.value);
    if ((xreal)sh > gl_max_size.value)
        sh = Q_ftol(gl_max_size.value);
    if (scaled_width)
        *scaled_width = sw;
    if (scaled_height)
        *scaled_height = sh;
}

/* 047E90: GL_MipMap (ecx = width, eax = height): halves an RGBA image in place (2x2 box filter) */
void GL_MipMap(byte *in, int width, int height)
{
    int i, j;
    byte *out;

    width <<= 2;
    height >>= 1;
    out = in;
    for (i = 0; i < height; i++, in += width) {
        for (j = 0; j < width; j += 8, out += 4, in += 8) {
            out[0] = (in[0] + in[4] + in[width + 0] + in[width + 4]) >> 2;
            out[1] = (in[1] + in[5] + in[width + 1] + in[width + 5]) >> 2;
            out[2] = (in[2] + in[6] + in[width + 2] + in[width + 6]) >> 2;
            out[3] = (in[3] + in[7] + in[width + 3] + in[width + 7]) >> 2;
        }
    }
}

/* 047AE0: GL_ResampleTexture: scales an RGBA image, each texel the mean of four samples */
void GL_ResampleTexture(unsigned *in, int inwidth, int inheight, unsigned *out, int outwidth, int outheight)
{
    int i, j;
    unsigned *inrow, *inrow2;
    unsigned frac, fracstep;
    unsigned p1[1024], p2[1024];
    byte *pix1, *pix2, *pix3, *pix4;

    fracstep = inwidth * 0x10000 / outwidth;
    frac = fracstep >> 2;
    for (i = 0; i < outwidth; i++) {
        p1[i] = 4 * (frac >> 16);
        frac += fracstep;
    }
    frac = 3 * (fracstep >> 2);
    for (i = 0; i < outwidth; i++) {
        p2[i] = 4 * (frac >> 16);
        frac += fracstep;
    }
    for (i = 0; i < outheight; i++, out += outwidth) {
        inrow = in + inwidth * Q_ftol((i + 0.25) * inheight / outheight);
        inrow2 = in + inwidth * Q_ftol((i + 0.75) * inheight / outheight);
        for (j = 0; j < outwidth; j++) {
            pix1 = (byte *)inrow + p1[j];
            pix2 = (byte *)inrow + p2[j];
            pix3 = (byte *)inrow2 + p1[j];
            pix4 = (byte *)inrow2 + p2[j];
            ((byte *)(out + j))[0] = (pix1[0] + pix2[0] + pix3[0] + pix4[0]) >> 2;
            ((byte *)(out + j))[1] = (pix1[1] + pix2[1] + pix3[1] + pix4[1]) >> 2;
            ((byte *)(out + j))[2] = (pix1[2] + pix2[2] + pix3[2] + pix4[2]) >> 2;
            ((byte *)(out + j))[3] = (pix1[3] + pix2[3] + pix3[3] + pix4[3]) >> 2;
        }
    }
}

/* 047CB0: GL_ResampleTexture8: the same over bytes (the row steps by outwidth bytes and every output texel writes four
 * bytes from byte offsets, as the original does) */
void GL_ResampleTexture8(byte *in, int inwidth, int inheight, byte *out, int outwidth, int outheight)
{
    int i, j;
    byte *inrow, *inrow2;
    unsigned frac, fracstep;
    byte p1[1024], p2[1024];
    byte *pix1, *pix2, *pix3, *pix4;

    fracstep = inwidth * 0x10000 / outwidth;
    frac = fracstep >> 2;
    for (i = 0; i < outwidth; i++) {
        p1[i] = frac >> 16;
        frac += fracstep;
    }
    frac = 3 * (fracstep >> 2);
    for (i = 0; i < outwidth; i++) {
        p2[i] = frac >> 16;
        frac += fracstep;
    }
    for (i = 0; i < outheight; i++, out += outwidth) {
        inrow = in + inwidth * Q_ftol((i + 0.25) * inheight / outheight);
        inrow2 = in + inwidth * Q_ftol((i + 0.75) * inheight / outheight);
        for (j = 0; j < outwidth; j++) {
            pix1 = inrow + p1[j];
            pix2 = inrow + p2[j];
            pix3 = inrow2 + p1[j];
            pix4 = inrow2 + p2[j];
            out[j + 0] = (pix1[0] + pix2[0] + pix3[0] + pix4[0]) >> 2;
            out[j + 1] = (pix1[1] + pix2[1] + pix3[1] + pix4[1]) >> 2;
            out[j + 2] = (pix1[2] + pix2[2] + pix3[2] + pix4[2]) >> 2;
            out[j + 3] = (pix1[3] + pix2[3] + pix3[3] + pix4[3]) >> 2;
        }
    }
}

/* 047FD0: GL_FillTransparentTexel (edx = col, edi = width): a transparent texel (data[row * width + col]) takes the
 * mean colour of its opaque neighbours, alpha 0 (so filtering does not bleed black into sprites).  The caller
 * (GL_Upload32) passes col and width in registers: it is the remainder and divisor of the division giving row. */
void GL_FillTransparentTexel(byte *texel, byte *data, int height, int row, int col, int width)
{
    int x, y, k, n = 0, r = 0, g = 0, b = 0;
    byte *pix;

    for (k = 0, x = col - 1; k < 3; k++, x++) {
        if (x < 0)
            continue;
        for (y = row - 1; y <= row + 1; y++) {
            if (x >= width || y < 0 || y >= height)
                continue;
            pix = data + (y * width + x) * 4;
            if (!pix[3])
                continue;
            r += pix[0];
            g += pix[1];
            b += pix[2];
            n++;
        }
    }
    if (!n)
        n = 1;
    texel[3] = 0;
    texel[0] = r / n;
    texel[1] = g / n;
    texel[2] = b / n;
}
