/* gl_screen_w39.c - SCR_UpdateScreen (GoldSrc gl_screen.c), agent w39 */
#define W36_DEFINES_SCR_ScreenShot_f
#include "r_w39.h"
#include "plat_svt.h"
#undef SCR_UpdateScreen                     /* (w36 redirects it to the original) */

/* 055E10: SCR_UpdateScreen: one frame of the screen: the 3D view is drawn by the client frame (V_RenderView through
 * VGui_Paint's panels); here the 2D layers on top (centre texts, console, the Xbox UI, net graph, fps, connect
 * message), then the launcher presents the frame.  drawUI: run the Xbox UI's frame too. */
void SCR_UpdateScreen(int drawUI)
{
    PLAT_SVT_SERVER_GATE();          /* server thread (Live/system link messages): after the screen (docs/server_thread.md) */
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

/* 055A90: SCR_ScreenShot_f: the view as screens/<map>/HalfLifeNN.tga (the first free NN of 00..99; uncompressed
 * 24-bit TGA, bottom-up BGR) */
void SCR_ScreenShot_f(void)
{
    char pcxname[80];
    char checkname[0x104];
    const char *map = pr_strings + gGlobalVariables.mapname;
    char *p;
    byte *buffer, t;
    void *f;
    int i, c;

    strcpy(pcxname, "HalfLife__.tga");
    for (i = 0; i <= 99; i++) {
        pcxname[8] = i / 10 + '0';
        pcxname[9] = i % 10 + '0';
        Q_snprintf(checkname, sizeof(checkname), "screens/%s/%s", map, pcxname);
        for (p = checkname; *p; p++)
            if (*p == '/')
                *p = '\\';
        COM_CreatePath(checkname);
        f = W39_FS->vtbl->Open(W39_FS, checkname, "r", 0);
        if (!f)
            break;
        W39_FS->vtbl->Close(W39_FS, f);
    }
    if (i == 100) {
        Con_Printf("SCR_ScreenShot_f: Couldn't create a PCX file\n");
        return;
    }
    buffer = malloc((glheight * glwidth + 6) * 3);
    memset(buffer, 0, 18);
    buffer[2] = 2;                          /* uncompressed true colour */
    buffer[12] = glwidth & 255;
    buffer[13] = glwidth >> 8;
    buffer[14] = glheight & 255;
    buffer[15] = glheight >> 8;
    buffer[16] = 24;
    qglReadPixels(glx, gly, glwidth, glheight, 0x1907, 0x1401, buffer + 18);    /* GL_RGB, GL_UNSIGNED_BYTE */
    c = (glheight * glwidth + 6) * 3;
    for (i = 18; i < c; i += 3) {
        t = buffer[i];
        buffer[i] = buffer[i + 2];
        buffer[i + 2] = t;
    }
    COM_WriteFile(checkname, buffer, (glheight * glwidth + 6) * 3);
    free(buffer);
    Con_Printf("Wrote %s\n", pcxname);
}
