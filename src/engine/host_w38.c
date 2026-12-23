/* host_w38.c - host.c leftovers (agent w38) */
#include "w38.h"

/* 05DDA0: Host_Shutdown (SV_ServerShutdown, Cmd_Shutdown, Cvar_Shutdown, SV_DeallocateDynamicData, Con_Shutdown,
 * CM_FreePAS, Draw_Shutdown, Draw_DecalShutdown, W_Shutdown, Log_Close, DELTA_Shutdown and Key_Shutdown inlined) */
void Host_Shutdown(void)
{
    int i;
    byte *state;

    if (host_shutdown_isdown) {
        printf("recursive shutdown\n");
        return;
    }
    host_shutdown_isdown = 1;
    if (host_initialized)
        Host_WriteConfiguration();
    /* SV_ServerShutdown */
    gGlobalVariables.time = (float)sv_time;
    if (svs_dll_initialized && sv_active)
        gEntityInterface_ServerDeactivate();
    Voice_Deinit();
    host_initialized = 0;
    if (cls_state)
        ClientDLL_Shutdown();
    Cmd_RemoveMallocedCommands(2);
    /* Cmd_Shutdown */
    for (i = 0; i < 80; i++)
        cmd_argv[i] = NULL;
    cmd_functions = NULL;
    cmd_argc = 0;
    cmd_args = NULL;
    /* Cvar_Shutdown */
    cvar_vars = NULL;
    cvar_count = 0;
    HPAK_FlushHostQueue();
    /* SV_DeallocateDynamicData */
    if (g_moved_edict)
        free(g_moved_edict);
    if (g_moved_from)
        free(g_moved_from);
    g_moved_edict = NULL;
    g_moved_from = NULL;
    for (i = 0; i < svs_maxclientslimit; i++)
        SV_ClearFrames(svs_clients + 0x5010 * i + 0x3598);
    SV_Shutdown();
    host_6CE278 = 1;
    NET_Shutdown();
    S_Shutdown();
    con_initialized = 0;
    ReleaseEntityDlls();
    CL_ShutDownClientStatic();
    /* CM_FreePAS */
    if (gPAS)
        free(gPAS);
    if (gPVS)
        free(gPVS);
    gPAS = NULL;
    gPVS = NULL;
    if (wadpath) {
        free(wadpath);
        wadpath = NULL;
    }
    /* Draw_Shutdown */
    if (cls_state && draw_menu_inited) {
        draw_menu_inited = 0;
        Draw_FreeWad(menu_wad);
        if (menu_wad)
            free(menu_wad);
        menu_wad = NULL;
    }
    /* Draw_DecalShutdown */
    Draw_FreeWad(decal_wad);
    if (decal_wad)
        free(decal_wad);
    decal_wad = NULL;
    /* W_Shutdown */
    for (i = 0; i < 2; i++) {
        if (!wads_w38[i].loaded)
            break;
        memset(&wads_w38[i], 0, sizeof wads_w38[i]);
    }
    if (g_pfnAuthStateClear) {
        g_pfnAuthStateClear(g_authState);
        for (state = (byte *)g_5E13E0; state < (byte *)g_5E13E0 + 128 * 0x38; state += 0x38)
            g_pfnAuthStateClear(state);
    }
    Log_Printf("Server shutdown\n");
    /* Log_Close */
    if (svs_log_file) {
        Log_Printf("Log file closed\n");
        FS34_Close(svs_log_file);
    }
    svs_log_file = 0;
    CL_Shutdown();
    DELTA_ClearEncoders();
    DELTA_ClearDefinitions();
    DELTA_ClearRegistrations();
    if (!cls_state)
        g_pfnShutdown5EF12C();
    realtime = 0.0;
    for (i = 0; i < 256; i++)
        keybindings[i] = NULL;
    sv_time = 0.0;
    cl_time = 0.0;
}

/* 065130: V_DrawCrosshair - the crosshair where the view (plus cl_crosshairangle) points, projected to the screen */
void V_DrawCrosshair(void)
{
    float cx, cy;
    vec3_t angles, forward, point, screen;
    int x, y;

    if (!crosshair_enable_37811C)
        return;
    if (g_ggRestart == (xreal)vid_height)   /* (the unsigned value, unrounded) */
        return;
    crosshair_drawn_6CE290 = 1;
    if (crosshair.value == 0.0f)
        return;
    cx = (float)(scr_vrect_w38.x + scr_vrect_w38.width / 2);
    cy = (float)(scr_vrect_w38.y + scr_vrect_w38.height / 2);
    angles[0] = cl_crosshairangle[0] + r_refdef_viewangles[0];
    angles[1] = cl_crosshairangle[1] + r_refdef_viewangles[1];
    angles[2] = cl_crosshairangle[2] + r_refdef_viewangles[2];
    AngleVectors(angles, forward, NULL, NULL);
    point[0] = r_origin[0] + forward[0];
    point[1] = r_origin[1] + forward[1];
    point[2] = r_origin[2] + forward[2];
    ScreenTransform(point, screen);
    y = Q_ftol(((xreal)scr_vrect_w38.height * screen[1] + 1.0) * 0.5 + cy);
    x = Q_ftol(((xreal)scr_vrect_w38.width * screen[0] + 1.0) * 0.5 + cx);
    DrawCrosshair(x, y);
}
