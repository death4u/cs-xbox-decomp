/* gl_draw_w39.c - 2D drawing (GoldSrc gl_draw.c), agent w39 */
#define W39_DEFINES_Draw_FillBox
#define W39_DEFINES_Draw_String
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

/* 047060: Draw_String: str (localised by the UI) in the console font, colour draw_color (0..1) with a shadow;
 * draw_color and draw_font go back to their defaults after.  Returns the text's width. */
int Draw_String(int x, int y, const char *str)
{
    const wchar16 *text;
    int key;
    float width, height;
    void *font;

    if (!str)
        return 0;
    text = UI_Localize(str);
    XFont_DrawText(text, 8, x, y, Q_ftol(draw_color[0] * 255.0f), Q_ftol(draw_color[1] * 255.0f),
                   Q_ftol(draw_color[2] * 255.0f), 255, 640, 1);
    Draw_UpdateConColor();
    draw_color[0] = draw_defaultColor[0];
    draw_color[1] = draw_defaultColor[1];
    draw_color[2] = draw_defaultColor[2];
    draw_font = 0;
    key = 1;
    if (!g_bFontsLoaded)
        LoadFonts();
    font = *FontMap_Index(g_FontMap, &key);
    Font_GetTextExtent(font, text, &width, &height, 1);
    return Q_ftol(width);
}
