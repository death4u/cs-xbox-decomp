/* gl_draw_w42.c - 2D drawing helpers (GoldSrc gl_draw.c), agent w42 */
#include "r_w42.h"
#undef Draw_StringLen         /* (w39's lists redirect both names unconditionally) */
#undef Draw_UpdateConColor

/* 0469C0: Draw_StringLen (edx = s): the width of s in the current console font (draw_font) */
int Draw_StringLen(const char *s)
{
    int len = 0;

    if (!s)
        return 0;
    while (*s) {
        len += draw_fonts[draw_font]->fontinfo[(byte)*s].charwidth;
        s++;
    }
    return len;
}

/* 046F40: Draw_UpdateConColor: draw_defaultColor from con_color ("r g b", 0..255 -> 0..1), at most once a second */
void Draw_UpdateConColor(void)
{
    int r, g, b;
    xreal c;

    if (realtime - con_color_lastupdate < 1.0)
        return;
    con_color_lastupdate = realtime;
    if (sscanf(con_color.string, "%i %i %i", &r, &g, &b) != 3)
        return;
    c = r * (xreal)(double)(1.0 / 255);
    if (c < 0.0)
        c = 0.0;
    if (c > 1.0)
        c = 1.0;
    draw_defaultColor[0] = c;
    c = g * (xreal)(double)(1.0 / 255);
    if (c < 0.0)
        c = 0.0;
    if (c > 1.0)
        c = 1.0;
    draw_defaultColor[1] = c;
    c = b * (xreal)(double)(1.0 / 255);
    if (c < 0.0)
        c = 0.0;
    if (c > 1.0)
        c = 1.0;
    draw_defaultColor[2] = c;
}

#undef Draw_FillRGBA          /* (w36's CDECL list redirects it unconditionally) */
/* 0476C0: Draw_FillRGBA: an untextured rectangle blended additively (SRC_ALPHA, ONE) in colour r g b a (0..255) */
void Draw_FillRGBA(int x, int y, int w, int h, int r, int g, int b, int a)
{
    qglDisable(GL_TEXTURE_2D);
    qglEnable(GL_BLEND);
    qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    qglBlendFunc(GL_SRC_ALPHA, GL_ONE);
    qglColor4f(r * (double)(1.0 / 255), g * (double)(1.0 / 255), b * (double)(1.0 / 255), a * (double)(1.0 / 255));
    qglBegin(GL_QUADS);
    qglVertex2f(x, y);
    qglVertex2f(x + w, y);
    qglVertex2f(x + w, y + h);
    qglVertex2f(x, y + h);
    qglEnd();
    qglColor3f(1.0f, 1.0f, 1.0f);
    qglEnable(GL_TEXTURE_2D);
    qglDisable(GL_BLEND);
}

/* 0477F0: Draw_FillRGBABlend (ecx = texture): a rectangle alpha blended (SRC_ALPHA, ONE_MINUS_SRC_ALPHA) in colour
 * r g b a (0..255) with texture bound in the Xbox GL layer's active stage while it is drawn (restored after; both times
 * the layer's stages are marked stale) */
void Draw_FillRGBABlend(void *texture, int x, int y, int w, int h, int r, int g, int b, int a)
{
    void *old = xgl_boundTexture[xgl_activeTexture];

    xgl_boundTexture[xgl_activeTexture] = texture;
    xgl_textureStagesValid = 0;
    qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    qglColor4f(r * (double)(1.0 / 255), g * (double)(1.0 / 255), b * (double)(1.0 / 255), a * (double)(1.0 / 255));
    qglBegin(GL_QUADS);
    qglVertex2f(x, y);
    qglVertex2f(x + w, y);
    qglVertex2f(x + w, y + h);
    qglVertex2f(x, y + h);
    qglEnd();
    qglColor3f(1.0f, 1.0f, 1.0f);
    qglEnable(GL_TEXTURE_2D);
    qglDisable(GL_BLEND);
    xgl_boundTexture[xgl_activeTexture] = old;
    xgl_textureStagesValid = 0;
}
