/* gl_screen_w39.c - SCR_UpdateScreen (GoldSrc gl_screen.c), agent w39 */
#include "r_w39.h"
#undef SCR_UpdateScreen                     /* (w36 redirects it to the original) */

/* 055E10: SCR_UpdateScreen: one frame of the screen: the 3D view is drawn by the client frame (V_RenderView through
 * VGui_Paint's panels); here the 2D layers on top (centre texts, console, the Xbox UI, net graph, fps, connect
 * message), then the launcher presents the frame.  drawUI: run the Xbox UI's frame too. */
void SCR_UpdateScreen(int drawUI)
{
    V_CheckGamma();
    if (g_551FC8 || scr_skipupdate)
        return;
    if (scr_skiponeupdate) {
        scr_skiponeupdate = 0;
        return;
    }
    scr_copytop = 0;
    if (host_6CE278) {                      /* scr_disabled_for_loading */
        if (realtime - scr_disabled_time <= 60.0)
            return;
        host_6CE278 = 0;
        Con_Printf("load failed.\n");
    }
    if (!cls_state || !scr_initialized || !con_initialized)
        return;
    if (scr_preUpdateHook)
        scr_preUpdateHook();
    V_UpdatePalette();
    GL_BeginRendering(&glx, &gly, &glwidth, &glheight);
    if (vid_recalc_refdef)
        SCR_CalcRefdef();
    if (cls_state == ca_active)
        DynamicGamma_BeginFrame();
    GL_Set2D();
    VGui_Paint(1);
    GL_Finish2D();
    GL_Set2D();
    SCR_TileClear();
    GameSession_PollAddress(g_GameSession);
    Movie_Idle();
    if (HUD_IsDrawn() && !host_6CE288) {    /* (scr_drawloading) */
        if (cl_intermission == 1) {
            if (!key_dest_menu)
                goto ui;
        } else if ((cl_intermission == 2 || cl_intermission == 3) && !key_dest_menu) {
            SCR_CheckDrawCenterString();
            goto ui;
        }
        GL_Bind(r_notexture_mip->gl_texturenum);
        SCR_CheckDrawCenterString();
        if (cls_state != ca_active)
            Con_DrawConsole();
    }
ui:
    if (drawUI)
        UI_Frame();
    if (!g_bUIPausesGame)
        Live_Render(g_XOnline5616D0);
    SCR_NetGraph();
    SCR_DrawFPS();
    SCR_DrawConnectMsg();
    if (cls_state == ca_active)
        DynamicGamma_EndFrame();
    GL_Finish2D();
    if (scr_postUpdateHook)
        scr_postUpdateHook();
    ((void (*)(void))g_pfnLauncher5EF674)();
    scr_lastUpdateTime = Sys_FloatTime();
}
