/* gl_draw2_w42.c - 2D drawing (callers of FORCE-listed functions), agent w42 */
#include "r_w42.h"

/* 047940: Draw_BeginDisc: the loading disc (draw_disc) centred on the screen */
void Draw_BeginDisc(void)
{
    if (draw_disc)
        Draw_Pic(glwidth / 2 - draw_disc->width / 2, glheight / 2 - draw_disc->height / 2, draw_disc);
}
