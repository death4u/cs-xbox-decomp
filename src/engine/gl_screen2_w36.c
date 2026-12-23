/* gl_screen2_w36.c - the screen, continued (GoldSrc gl_screen.c), agent w36 */
#define W36_DEFINES_SCR_SizeUp_f
#define W36_DEFINES_SCR_SizeDown_f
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

/* 055850: SCR_CalcRefdef: the view rectangle: always the full screen on the Xbox (viewsize 120, no status bar
 * lines); scr_fov kept within 10..170 */
void SCR_CalcRefdef(void)
{
    xreal size;
    int h = glheight;

    scr_fullupdate = 0;
    vid_recalc_refdef = 0;
    scr_viewsize_value = 120;
    if (scr_fov_value < 10)
        scr_fov_value = 10;
    else if (scr_fov_value > 170)
        scr_fov_value = 170;
    sb_lines = 0;
    if (cl_intermission)
        sb_lines = 0;
    size = 1.0f;
    r_refdef_vrect.width = Q_ftol(glwidth);            /* (the compiler folded the "* size") */
    if (r_refdef_vrect.width < 96) {
        size = 96.0 / r_refdef_vrect.width;
        r_refdef_vrect.width = 96;
    }
    r_refdef_vrect.height = Q_ftol(glheight * size);
    if (r_refdef_vrect.height > h)
        r_refdef_vrect.height = h;
    r_refdef_vrect.x = (glwidth - r_refdef_vrect.width) / 2;
    r_refdef_vrect.y = (h - r_refdef_vrect.height) / 2;
    scr_vrect.x = r_refdef_vrect.x;
    scr_vrect.y = r_refdef_vrect.y;
    scr_vrect.width = r_refdef_vrect.width;
    scr_vrect.height = r_refdef_vrect.height;
    scr_vrect.pnext = r_refdef_vrect_pnext;
}

/* 055970: SCR_SizeUp_f */
void SCR_SizeUp_f(void)
{
    if (scr_viewsize_value < 120)
        Cvar_SetValue("viewsize", scr_viewsize_value + 10);
    vid_recalc_refdef = 1;
}

/* 0559B0: SCR_SizeDown_f */
void SCR_SizeDown_f(void)
{
    if (scr_viewsize_value > 30)
        Cvar_SetValue("viewsize", scr_viewsize_value - 10);
    vid_recalc_refdef = 1;
}
