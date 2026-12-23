/* gl_screen2_w36.c - the screen, continued (GoldSrc gl_screen.c), agent w36 */
#include "r_w36.h"

/* 055790: SCR_CheckDrawCenterString: radio and chat texts for 5 s, then the centre text while its time lasts (or
 * through an intermission), unless the menu is up */
void SCR_CheckDrawCenterString(void)
{
    xreal off;

    if (ui_radioTime != 0) {
        if (cl_time - ui_radioTime < 5.0)
            SCR_DrawRadioText();
        else
            ui_radioTime = 0;
    }
    if (ui_chatTime != 0) {
        if (cl_time - ui_chatTime < 5.0)
            SCR_DrawChatText();
        else
            ui_chatTime = 0;
    }
    off = scr_centertime_off - host_frametime;
    scr_centertime_off = off;
    if (off <= 0 && !cl_intermission) {
        scr_centerstringW_prev = 0;
        return;
    }
    if (key_dest_menu)
        return;
    SCR_DrawCenterString();
}
