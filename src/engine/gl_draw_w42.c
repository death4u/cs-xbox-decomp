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
