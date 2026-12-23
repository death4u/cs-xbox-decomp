/* gl_upload32_w16.c - texture uploads of the Xbox engine (gl_draw.c: GL_Upload32), agent w16.  The qgl* pointers are
 * the Xbox's GL layer over D3D (glTexImage2D, glTexParameterf); the GXM renderer replaces them. */
#define W16_DEFINES_GL_Upload32
#include "model_w10.h"
#include "w16_test_redirect.h"
#define TEX_TYPE_NONE 0
#define TEX_TYPE_ALPHA 1
#define TEX_TYPE_RGBA_RAW 2
#define TEX_TYPE_LUM 3
#define TEX_TYPE_RGBA 4
void GL_Upload32(byte *data, int width, int height, int mipmap, int iType, int filter);

#ifdef DECOMP_TEST
#define GLAPI __attribute__((stdcall))
#else
#define GLAPI
#endif
typedef void (GLAPI *pfnglTexImage2D_t)(int target, int level, int internalformat, int width, int height, int border,
                                         int format, int type, const void *pixels);
typedef void (GLAPI *pfnglTexParameterf_t)(int target, int pname, float param);
GLOBAL(pfnglTexImage2D_t, qglTexImage2D);       /* 6A882C */
GLOBAL(pfnglTexParameterf_t, qglTexParameterf); /* 6A8F30 */
GLOBAL(float, vid_d3d_value);                   /* 37777C: vid_d3d.value */
GLOBAL(float, gl_spriteblend_value);            /* 3774F8: gl_spriteblend.value */
GLOBAL(int, c_texels);                          /* 55197C: "Current uploaded texels" */
GLOBAL(int, c_uploads);                         /* 551978 */
GLOBAL(int, gl_texturememory);                  /* 741F3C */
GLOBAL(int, gl_alphatexture_uploaded);          /* 452808 */
GLOBAL(int, gl_texture_filter_min);             /* 3729B0: min filter of mipmapped textures (mag: gl_texture_filter) */
void GL_ComputeScaledSize(int width, int height, int *scaled_width, int *scaled_height);   /* 047990 (eax, ebx; stack) */
void GL_FillTransparentTexel(unsigned *texel, unsigned *data, int height, int row, int col, int width); /* 047FD0 (edx = col, edi = width) */
void GL_ResampleTexture(unsigned *in, int inwidth, int inheight, unsigned *out, int outwidth, int outheight);   /* 047AE0 */
void GL_ResampleTexture8(unsigned *in, int inwidth, int inheight, unsigned *out, int outwidth, int outheight);  /* 047CB0 */
void GL_MipMap(unsigned *in, int width, int height);       /* 047E90 (ecx = width, eax = height) */
void Q_memcpy(void *dest, const void *src, int count);     /* 03DAA0 (eax, ecx, edx) */

/* 0480F0: GL_Upload32: uploads 32-bit (or 8-bit luminance) texels, resampled to the scaled size, with mip levels */
void GL_Upload32(byte *data_, int width, int height, int mipmap, int iType, int filter)
{
    unsigned *data = (unsigned *)data_;
    int alpha = 0, s, i, samples, format, scaled_width, scaled_height, w, h, miplevel;
    unsigned *scaled = malloc(0x200000);
    float f;

    s = width * height;
    c_texels += s;
    if (vid_d3d_value != 0.0f && (iType == TEX_TYPE_ALPHA || iType == TEX_TYPE_LUM || iType == TEX_TYPE_RGBA)) alpha = 1;
    if (iType != TEX_TYPE_RGBA_RAW) c_texels += s * 2;
    c_uploads++;
    if (gl_spriteblend_value != 0.0f && (iType == TEX_TYPE_ALPHA || iType == TEX_TYPE_LUM || iType == TEX_TYPE_RGBA))
        for (i = 0; i < s; i++)
            if (data[i] == 0) GL_FillTransparentTexel(&data[i], data, height, i / width, i % width, width);
    GL_ComputeScaledSize(width, height, &scaled_width, &scaled_height);
    switch (iType) {
    case TEX_TYPE_NONE: samples = 3; format = 0x1908 /* GL_RGBA */; break;
    case TEX_TYPE_ALPHA: case TEX_TYPE_LUM: case TEX_TYPE_RGBA: samples = 4; format = 0x1908; break;
    case TEX_TYPE_RGBA_RAW: samples = 1; format = 0x1909 /* GL_LUMINANCE */; break;
    default: samples = format = 0; break;   /* uninitialised in the original */
    }
    if (!scaled_width || !scaled_height || (scaled_width == width && scaled_height == height)) {
        w = scaled_width && scaled_height ? scaled_width : width;
        h = scaled_width && scaled_height ? scaled_height : height;
        if (!mipmap) {
            qglTexImage2D(0x0DE1, 0, samples, w, h, 0, format, 0x1401, data);
            goto filters;
        }
        Q_memcpy(scaled, data, iType == TEX_TYPE_RGBA_RAW ? s : s * 4);
    } else {
        w = scaled_width;
        h = scaled_height;
        if (iType == TEX_TYPE_RGBA_RAW) GL_ResampleTexture8(data, width, height, scaled, w, h);
        else GL_ResampleTexture(data, width, height, scaled, w, h);
    }
    gl_texturememory += w * h;
    if (alpha) gl_alphatexture_uploaded = 1;
    qglTexImage2D(0x0DE1, 0, samples, w, h, 0, format, 0x1401, scaled);
    if (!mipmap) goto filters;
    miplevel = 0;
    while (w > 1 || h > 1) {
        GL_MipMap(scaled, w, h);
        w >>= 1;
        h >>= 1;
        if (w < 1) w = 1;
        if (h < 1) h = 1;
        gl_texturememory += w * h;
        miplevel++;
        if (alpha) gl_alphatexture_uploaded = 1;
        qglTexImage2D(0x0DE1, miplevel, samples, w, h, 0, format, 0x1401, scaled);
    }
    qglTexParameterf(0x0DE1, 0x2801 /* GL_TEXTURE_MIN_FILTER */, (float)gl_texture_filter_min);
    f = (float)gl_texture_filter;
    goto mag;
filters:
    f = (float)filter;
    qglTexParameterf(0x0DE1, 0x2801, f);
mag:
    qglTexParameterf(0x0DE1, 0x2800 /* GL_TEXTURE_MAG_FILTER */, f);
    free(scaled);
}
