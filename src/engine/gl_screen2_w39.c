/* gl_screen2_w39.c - the connect message box (gl_screen.c), agent w39 */
#define W39_DEFINES_SCR_DrawConnectMsg
#include "r_w39.h"

/* 056180: SCR_DrawConnectMsg: the strings of scr_connectmsg, scr_connectmsg1 and scr_connectmsg2 ("0" = none) in a
 * black box near the bottom of the view */
void SCR_DrawConnectMsg(void)
{
    int l0, l1, l2, w, lh, x, y;
    vrect_t rect;
    byte color[4];

    if (scr_connectmsg.string[0] == '0')
        return;
    draw_font = 0;
    l0 = Draw_StringLen(scr_connectmsg.string);
    l1 = Draw_StringLen(scr_connectmsg1.string);
    l2 = Draw_StringLen(scr_connectmsg2.string);
    if (scr_vrect.width <= 270) {
        w = scr_vrect.width - 2;
    } else {
        w = -1;
        if (l0 > -1)
            w = l0;
        if (l1 > w)
            w = l1;
        if (l2 > w)
            w = l2;
        if (w == -1)
            return;
        if (w > scr_vrect.width - 2)
            w = scr_vrect.width - 2;
    }
    lh = scr_vrect.height - 2;
    if (scr_vrect.height > 14)
        lh = 14;
    x = (scr_vrect.width - w) / 2 + scr_vrect.x + 1;
    y = scr_vrect.height - lh * 5 - lh / 2;
    rect.x = x - 5;
    rect.y = y - lh / 2;
    rect.width = w + 10;
    rect.height = lh * 4;
    color[0] = color[1] = color[2] = 0;
    Draw_FillBox(&rect, color);
    draw_font = 0;
    draw_color[0] = draw_color[1] = draw_color[2] = 192.0f;
    Draw_String(x, y, scr_connectmsg.string);
    if (scr_connectmsg1.string[0] != '0') {
        y += lh;
        draw_font = 0;
        draw_color[0] = draw_color[1] = draw_color[2] = 192.0f;
        Draw_String(x, y, scr_connectmsg1.string);
    }
    if (scr_connectmsg2.string[0] != '0') {
        y += lh;
        draw_font = 0;
        draw_color[0] = draw_color[1] = draw_color[2] = 192.0f;
        Draw_String(x, y, scr_connectmsg2.string);
    }
}
