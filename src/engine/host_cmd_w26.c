/* host_cmd_w26.c - host_cmd.c's console commands (agent w26) */
#include "w26.h"

/* 05C3E0: SV_ClientPrintf (to host_client, unless it is a bot) */
void SV_ClientPrintf(const char *fmt, ...)
{
    char string[1024];
    __builtin_va_list ap;
    if (host_client->fakeclient)
        return;
    __builtin_va_start(ap, fmt);
    vsnprintf(string, sizeof string, fmt, ap);
    __builtin_va_end(ap);
    *(byte *)SZ_GetSpace(&host_client->netchan_message, 1) = 8;   /* svc_print */
    MSG_WriteString(&host_client->netchan_message, string);
}

/* 05E740: Host_Quit_f (quit / exit) */
void Host_Quit_f(void)
{
    if (Cmd_Argc() == 1) {
        giActive = 3;   /* DLL_CLOSE */
        if (cls_state)
            CL_Disconnect();
        Host_ShutdownServer(0);
        giActive = 3;
    } else {
        giActive = 2;   /* DLL_RESTART */
        giStateInfo = 4;
    }
}

/* 05E7A0: Host_Quit_Restart_f (_restart) */
void Host_Quit_Restart_f(void)
{
    giActive = 5;   /* DLL_STATE */
    giStateInfo = 4;
}

/* 05F120: Host_God_f */
void Host_God_f(void)
{
    if (cmd_source == 1) {   /* src_command */
        Cmd_ForwardToServerInternal(&cls_netchan_message);
        return;
    }
    if (gGlobalVariables.deathmatch != 0.0f || !r_allow_drawentities_cheat)
        return;
    sv_player->v.flags ^= FL_GODMODE;
    if (!(sv_player->v.flags & FL_GODMODE))
        SV_ClientPrintf("godmode OFF\n");
    else
        SV_ClientPrintf("godmode ON\n");
}

/* 05F190: Host_Notarget_f */
void Host_Notarget_f(void)
{
    if (cmd_source == 1) {
        Cmd_ForwardToServerInternal(&cls_netchan_message);
        return;
    }
    if (gGlobalVariables.deathmatch != 0.0f)
        return;
    sv_player->v.flags ^= FL_NOTARGET;
    if (!(sv_player->v.flags & FL_NOTARGET))
        SV_ClientPrintf("notarget OFF\n");
    else
        SV_ClientPrintf("notarget ON\n");
}

/* 05F200: FindPassableSpace (esi = pEdict, edi = direction: step along direction until the entity fits) */
int FindPassableSpace(w26_edict_t *pEdict, const float *direction, float step)
{
    int i;
    for (i = 0; i < 100; i++) {
        pEdict->v.origin[0] = step * direction[0] + pEdict->v.origin[0];
        pEdict->v.origin[1] = step * direction[1] + pEdict->v.origin[1];
        pEdict->v.origin[2] = step * direction[2] + pEdict->v.origin[2];
        if (!SV_TestEntityPosition(pEdict)) {
            pEdict->v.oldorigin[0] = pEdict->v.origin[0];
            pEdict->v.oldorigin[1] = pEdict->v.origin[1];
            pEdict->v.oldorigin[2] = pEdict->v.origin[2];
            return 1;
        }
    }
    return 0;
}

/* 05F280: Host_Noclip_f */
void Host_Noclip_f(void)
{
    vec3_t right, up, forward;
    if (cmd_source == 1) {
        Cmd_ForwardToServerInternal(&cls_netchan_message);
        return;
    }
    if (gGlobalVariables.deathmatch != 0.0f || !r_allow_drawentities_cheat)
        return;
    if (sv_player->v.movetype != MOVETYPE_NOCLIP) {
        noclip_anglehack = 1;
        sv_player->v.movetype = MOVETYPE_NOCLIP;
        SV_ClientPrintf("noclip ON\n");
        return;
    }
    noclip_anglehack = 0;
    sv_player->v.movetype = MOVETYPE_WALK;
    sv_player->v.oldorigin[0] = sv_player->v.origin[0];
    sv_player->v.oldorigin[1] = sv_player->v.origin[1];
    sv_player->v.oldorigin[2] = sv_player->v.origin[2];
    SV_ClientPrintf("noclip OFF\n");
    if (SV_TestEntityPosition(sv_player)) {
        AngleVectors(sv_player->v.v_angle, forward, right, up);
        if (!FindPassableSpace(sv_player, forward, 1.0f) && !FindPassableSpace(sv_player, right, 1.0f)
            && !FindPassableSpace(sv_player, right, -1.0f) && !FindPassableSpace(sv_player, up, 1.0f)
            && !FindPassableSpace(sv_player, up, -1.0f))
            FindPassableSpace(sv_player, forward, -1.0f);
        sv_player->v.origin[0] = sv_player->v.oldorigin[0];
        sv_player->v.origin[1] = sv_player->v.oldorigin[1];
        sv_player->v.origin[2] = sv_player->v.oldorigin[2];
    }
}

/* 05F440: Host_Fly_f */
void Host_Fly_f(void)
{
    if (cmd_source == 1) {
        Cmd_ForwardToServerInternal(&cls_netchan_message);
        return;
    }
    if (gGlobalVariables.deathmatch != 0.0f)
        return;
    if (sv_player->v.movetype != MOVETYPE_FLY) {
        sv_player->v.movetype = MOVETYPE_FLY;
        SV_ClientPrintf("flymode ON\n");
    } else {
        sv_player->v.movetype = MOVETYPE_WALK;
        SV_ClientPrintf("flymode OFF\n");
    }
}

/* 063B20: Host_Kill_f */
void Host_Kill_f(void)
{
    if (cmd_source == 1) {
        Cmd_ForwardToServerInternal(&cls_netchan_message);
        return;
    }
    if (sv_player->v.health <= 0.0f) {
        SV_ClientPrintf("Can't suicide -- already dead!\n");
        return;
    }
    gGlobalVariables.time = (float)sv_time;
    gEntityInterface.pfnClientKill(sv_player);
}

/* 063B80: Host_TogglePause_f (pause) */
void Host_TogglePause_f(void)
{
    if (cmd_source == 1) {
        Cmd_ForwardToServerInternal(&cls_netchan_message);
        return;
    }
    if (pausable.value == 0.0f) {
        SV_ClientPrintf("Pause not allowed.\n");
        return;
    }
    sv_paused ^= 1;
    if (sv_paused)
        SV_BroadcastPrintf("%s paused the game\n", pr_strings + sv_player->v.netname);
    else
        SV_BroadcastPrintf("%s unpaused the game\n", pr_strings + sv_player->v.netname);
    *(byte *)SZ_GetSpace(&sv_reliable_datagram, 1) = 24;   /* svc_setpause */
    *(byte *)SZ_GetSpace(&sv_reliable_datagram, 1) = (byte)sv_paused;
}

/* 063C30: Host_Pause_f (setpause) */
void Host_Pause_f(void)
{
    if (!cl_levelname[0])
        return;
    if (cmd_source == 1) {
        Cmd_ForwardToServerInternal(&cls_netchan_message);
        return;
    }
    if (pausable.value == 0.0f)
        return;
    sv_paused = 1;
    *(byte *)SZ_GetSpace(&sv_reliable_datagram, 1) = 24;
    *(byte *)SZ_GetSpace(&sv_reliable_datagram, 1) = (byte)sv_paused;
}

/* 063CA0: Host_Unpause_f (unpause) */
void Host_Unpause_f(void)
{
    if (!cl_levelname[0])
        return;
    if (cmd_source == 1) {
        Cmd_ForwardToServerInternal(&cls_netchan_message);
        return;
    }
    if (pausable.value == 0.0f)
        return;
    sv_paused = 0;
    *(byte *)SZ_GetSpace(&sv_reliable_datagram, 1) = 24;
    *(byte *)SZ_GetSpace(&sv_reliable_datagram, 1) = (byte)sv_paused;
}

/* 0641C0: FindViewthing (the "viewthing" entity of the map) */
w26_edict_t *FindViewthing(void)
{
    int i;
    for (i = 0; i < sv_num_edicts; i++) {
        w26_edict_t *e = &sv_edicts[i];
        if (!Q_strcmp_w26(pr_strings + e->v.classname, "viewthing"))
            return e;
    }
    Con_Printf("No viewthing on map\n");
    return 0;
}

/* 064230: Host_Viewmodel_f */
void Host_Viewmodel_f(void)
{
    w26_edict_t *e = FindViewthing();
    w26_model_t *m;
    if (!e)
        return;
    m = Mod_LoadModel(Mod_FindName(Cmd_Argv(1), 0), 0, 0);   /* Mod_ForName */
    if (!m) {
        Con_Printf("Can't load %s\n", Cmd_Argv(1));
        return;
    }
    e->v.frame = 0;
    cl_model_precache[e->v.modelindex] = m;
}

/* 064300: Host_Viewframe_f */
void Host_Viewframe_f(void)
{
    w26_edict_t *e = FindViewthing();
    w26_model_t *m;
    int f;
    if (!e)
        return;
    m = CL_GetModelByIndex(e->v.modelindex);
    f = Q_atoi(Cmd_Argv(1));
    if (f >= m->numframes)
        f = m->numframes - 1;
    e->v.frame = (float)f;
}

/* 064380: PrintFrameName (edi = m, ebx = frame) */
void PrintFrameName(w26_model_t *m, int frame)
{
    byte *hdr;
    if (!m)
        return;
    hdr = Cache_Check(&m->cache_data);   /* Mod_Extradata */
    if (!hdr) {
        Mod_LoadModel(m, 1, 0);
        if (!m->cache_data)
            Sys_Error("Mod_Extradata: caching failed");
        hdr = m->cache_data;
    }
    if (hdr)
        Con_Printf("frame %i: %s\n", frame, (char *)(hdr + 0xFC + frame * 40));   /* aliashdr frames[frame].name */
}

/* 0643E0: Host_Viewnext_f */
void Host_Viewnext_f(void)
{
    w26_edict_t *e = FindViewthing();
    w26_model_t *m;
    xreal f;
    if (!e)
        return;
    m = CL_GetModelByIndex(e->v.modelindex);
    f = e->v.frame + 1.0f;
    e->v.frame = (float)f;
    if (!(f < (xreal)m->numframes))
        e->v.frame = (float)(m->numframes - 1);
    PrintFrameName(m, Q_ftol(e->v.frame));
}

/* 064450: Host_Viewprev_f */
void Host_Viewprev_f(void)
{
    w26_edict_t *e = FindViewthing();
    w26_model_t *m;
    xreal f;
    if (!e)
        return;
    m = CL_GetModelByIndex(e->v.modelindex);
    f = e->v.frame - 1.0f;
    e->v.frame = (float)f;
    if (f < 0)
        e->v.frame = 0;
    PrintFrameName(m, Q_ftol(e->v.frame));
}

/* 0644B0: Host_Interp_f */
void Host_Interp_f(void)
{
    r_dointerp = !r_dointerp;
    if (r_dointerp)
        Con_Printf("Frame Interpolation ON\n");
    else
        Con_Printf("Frame Interpolation OFF\n");
}
