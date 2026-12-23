/* gl_draw_w39.c - 2D drawing (GoldSrc gl_draw.c), agent w39 */
#define W39_DEFINES_Draw_FillBox
#include "r_w39.h"

/* 055FF0: Draw_FillBox (eax = color, esi = rect): an untextured opaque quad of colour rgb (alpha test on, blend off),
 * then texturing back on */
void Draw_FillBox(vrect_t *rect, const byte *color)
{
    qglDisable(GL_TEXTURE_2D);
    qglEnable(GL_BLEND);
    qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    qglEnable(GL_ALPHA_TEST);
    qglAlphaFunc(0x204 /* GL_GREATER */, 0.05f);
    qglColor4f(color[0] * (double)(1.0 / 255), color[1] * (double)(1.0 / 255), color[2] * (double)(1.0 / 255), 1.0f);
    qglDisable(GL_DEPTH_TEST);
    qglBegin(GL_QUADS);
    qglVertex2f(rect->x, rect->y);
    qglVertex2f(rect->x + rect->width, rect->y);
    qglVertex2f(rect->x + rect->width, rect->y + rect->height);
    qglVertex2f(rect->x, rect->y + rect->height);
    qglEnd();
    qglDisable(GL_ALPHA_TEST);
    qglEnable(GL_DEPTH_TEST);
    qglColor3f(1.0f, 1.0f, 1.0f);
    qglEnable(GL_TEXTURE_2D);
    qglDisable(GL_BLEND);
}
