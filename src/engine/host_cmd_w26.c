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

/* 05C460: SV_BroadcastPrintf (to every connected client but the bots) */
void SV_BroadcastPrintf(const char *fmt, ...)
{
    char string[1024];
    __builtin_va_list ap;
    w26_client_t *cl;
    int i, len;
    __builtin_va_start(ap, fmt);
    vsnprintf(string, sizeof string, fmt, ap);
    __builtin_va_end(ap);
    for (i = 0; i < svs_maxclients; i++) {
        cl = SVS_CL(i);
        if ((cl->active || cl->spawned) && !cl->fakeclient) {
            *(byte *)SZ_GetSpace(&cl->netchan_message, 1) = 8;   /* svc_print */
            len = strlen(string) + 1;                             /* MSG_WriteString, inlined */
            Q_memcpy(SZ_GetSpace(&cl->netchan_message, len), string, len);
        }
    }
}

/* 05C540: Host_ClientCommands (stuffs a command into host_client, unless it is a bot) */
void Host_ClientCommands(const char *fmt, ...)
{
    char string[1024];
    __builtin_va_list ap;
    if (host_client->fakeclient)
        return;
    __builtin_va_start(ap, fmt);
    vsnprintf(string, sizeof string, fmt, ap);
    __builtin_va_end(ap);
    *(byte *)SZ_GetSpace(&host_client->netchan_message, 1) = 9;   /* svc_stufftext */
    MSG_WriteString(&host_client->netchan_message, string);
}

/* 05C5C0: SV_KickUserID (ebx = userId) */
void SV_KickUserID(int userId)
{
    int i;
    w26_client_t *cl;
    for (i = 0, cl = SVS_CL(0); i < svs_maxclients; i++, cl++) {
        if (cl->userid == userId)
            SV_DropClient(cl, 0, "Quit");
    }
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

/* 0644E0: Host_NextDemo (plays the next demo of the startdemos loop) */
void Host_NextDemo(void)
{
    char str[1024];
    if (cls_demonum == -1)
        return;
    SCR_BeginLoadingPlaque();
    if (!cls_demos[cls_demonum][0] || cls_demonum == MAX_DEMOS) {
        cls_demonum = 0;
        if (!cls_demos[0][0]) {
            host_6CE278 = 0;   /* scr_disabled_for_loading */
            Con_Printf("No demos listed with startdemos\n");
            cls_demonum = -1;
            return;
        }
    }
    Q_snprintf(str, sizeof str, "playdemo %s\n", cls_demos[cls_demonum]);
    Cbuf_InsertText(str);
    cls_demonum++;
}

/* 0645A0: Host_Startdemos_f */
void Host_Startdemos_f(void)
{
    int i, c;
    if (!cls_state) {
        if (!sv_active)
            Con_Printf("Cannot play demos on a dedicated server.\n");
        return;
    }
    c = Cmd_Argc() - 1;
    if (c > MAX_DEMOS) {
        Con_Printf("Max %i demos in demoloop\n", MAX_DEMOS);
        c = MAX_DEMOS;
    }
    Con_Printf("%i demo(s) in loop\n", c);
    for (i = 1; i < c + 1; i++) {
        const char *src = Cmd_Argv(i);
        char *dst = cls_demos[i - 1];
        int count = 15;
        while (*src && count--)   /* Q_strncpy, inlined */
            *dst++ = *src++;
        if (count > 0)
            *dst = 0;
        cls_demos[i - 1][15] = 0;
    }
    if (!sv_active && cls_demonum != -1 && !cls_demoplayback) {
        cls_demonum = 0;
        Host_NextDemo();
    } else {
        cls_demonum = -1;
    }
}

/* 0646C0: Host_Demos_f */
void Host_Demos_f(void)
{
    if (!cls_state)
        return;
    if (cls_demonum == -1)
        cls_demonum = 0;
    CL_Disconnect();
    if (sv_active)
        Host_ShutdownServer(0);
    Host_NextDemo();
}

/* 064700: Host_Stopdemo_f */
void Host_Stopdemo_f(void)
{
    if (!cls_state || !cls_demoplayback)
        return;
    CL_StopPlayback();
    CL_Disconnect();
}

/* 0649D0: Host_VoiceRecordStart_f (+voicerecord) */
void Host_VoiceRecordStart_f(void)
{
    const char *pUncompressedFile = 0, *pDecompressedFile = 0, *pInputFile = 0;
    if (cls_state != 5)   /* ca_active */
        return;
    if (Q_ftol(voice_recordtofile.value)) {
        pUncompressedFile = "voice_micdata.wav";
        pDecompressedFile = "voice_decompressed.wav";
    }
    if (Q_ftol(voice_inputfromfile.value))
        pInputFile = "voice_input.wav";
    Voice_RecordStart(pUncompressedFile, pDecompressedFile, pInputFile);
}

/* 064A20: Host_VoiceRecordStop_f (-voicerecord) */
void Host_VoiceRecordStop_f(void)
{
    if (cls_state != 5)
        return;
    if (g_bVoiceRecording && !g_bInTweakMode) {   /* Voice_IsRecording */
        CL_AddVoiceToDatagram(1);
        Voice_RecordStop();
    }
}

/* 064B90: Host_GetCertificate_f (getcertificate) */
void Host_GetCertificate_f(void)
{
    Con_Printf("Trying to authenticate with WON servers\n");
    if (!g_pfn5EF15C())
        Con_Printf("Failed to authenticate\n");
    else
        Con_Printf("WON Authentication successful\n");
}

/* 064BD0: Host_SetRenderer_f (_setrenderer: the arguments are checked, nothing is done with them on the Xbox) */
void Host_SetRenderer_f(void)
{
    if (!cls_state)
        return;
    if (Cmd_Argc() != 2 && Cmd_Argc() != 3)
        return;
    if (stricmp(Cmd_Argv(1), "software") && stricmp(Cmd_Argv(1), "gl"))
        stricmp(Cmd_Argv(1), "d3d");
    if (Cmd_Argc() == 3)
        stricmp(Cmd_Argv(2), "windowed");
}

/* 064D00: Host_SetVideoMode_f (_setvideomode: likewise) */
void Host_SetVideoMode_f(void)
{
    if (!cls_state)
        return;
    if (Cmd_Argc() != 3 && Cmd_Argc() != 4)
        return;
    Cmd_Argv(1);
    Cmd_Argv(2);
    if (Cmd_Argc() == 4)
        Cmd_Argv(3);
}

/* 0647F0: Host_SoundFade_f (soundfade <percent> <hold> [<out> <in>]) */
void Host_SoundFade_f(void)
{
    int percent, holdTime, outTime = 0, inTime = 0;
    if (Cmd_Argc() != 3 && Cmd_Argc() != 5) {
        Con_Printf("soundfade <percent> <hold> [<out> <int>]\n");
        return;
    }
    percent = Q_atoi(Cmd_Argv(1));
    if (percent > 100)
        percent = 100;
    if (percent < 0)
        percent = 0;
    holdTime = Q_atoi(Cmd_Argv(2));
    if (holdTime > 255)
        holdTime = 255;
    if (Cmd_Argc() == 5) {
        outTime = Q_atoi(Cmd_Argv(3));
        if (outTime > 255)
            outTime = 255;
        inTime = Q_atoi(Cmd_Argv(4));
        if (inTime > 255)
            inTime = 255;
    }
    cls_soundfade.soundFadeOutTime = outTime;
    cls_soundfade.soundFadeStartTime = realtime;
    cls_soundfade.soundFadeInTime = inTime;
    cls_soundfade.nStartPercent = percent;
    cls_soundfade.soundFadeHoldTime = holdTime;
}

/* 064980: Host_ShutdownServer_f (shutdownserver) */
void Host_ShutdownServer_f(void)
{
    if (cls_state) {
        CL_Disconnect();
        if (sv_active)
            Host_ShutdownServer(0);
        return;
    }
    if (sv_active) {
        Host_ShutdownServer(0);
        if (cls_state)
            NET_Config(0);
    }
}

/* 063500: Host_Version_f (version) */
void Host_Version_f(void)
{
    Con_Printf("Protocol version %i\nExe version %s\n", 46, gpszVersionString);
    Con_Printf("Exe build: 14:46:16 Oct 21 2003 (%i)\n", build_number());
}

/* 05E1E0: Host_Motd_f (prints the message of the day file) */
void Host_Motd_f(void)
{
    w20_FileHandle_t fh;
    int length;
    char *buf, *now, *next;
    fh = FS20(Open, motdfile.string, "rb", 0);
    if (!fh) {
        Con_Printf("Unable to open %s\n", motdfile.string);
        return;
    }
    length = FS20(Size, fh);
    if (length) {
        buf = malloc(length + 1);
        if (buf) {
            FS20(Read, buf, length, fh);
            buf[length] = 0;
            Con_Printf("motd:");
            now = buf;
            while (strchr(now, '\n')) {
                next = strchr(now, '\n');
                *next = 0;
                Con_Printf("%s\n", now);
                now = next + 1;
            }
            if (now)
                Con_Printf("%s\n", now);
            free(buf);
        }
    }
    FS20(Close, fh);
}

/* 05E2D0: Host_Motd_Write_f (motd_write <text>: "\\n" becomes a new line) */
void Host_Motd_Write_f(void)
{
    char newText[2048];
    const char *src;
    char *dst;
    int count;
    unsigned int i;
    w20_FileHandle_t fh = FS26(Open, motdfile.string, "wb+", 0);
    if (!fh) {
        Con_Printf("Unable to open %s\n", motdfile.string);
        return;
    }
    src = cmd_args;   /* Q_strncpy(newText, Cmd_Args(), sizeof newText), inlined */
    dst = newText;
    count = sizeof newText;
    while (*src && count--)
        *dst++ = *src++;
    if (count > 0)
        *dst = 0;
    for (i = 0; i < strlen(newText); i++) {
        if (newText[i] == '\\' && newText[i + 1] == 'n') {
            newText[i] = '\n';
            strcpy(&newText[i + 1], &newText[i + 2]);
        }
    }
    FS26(Write, newText, strlen(newText), fh);
    FS26(Close, fh);
    Con_Printf("Done.\n");
}

/* 05F4B0: Host_Ping_f */
void Host_Ping_f(void)
{
    int i;
    w26_client_t *client;
    if (cmd_source == 1) {
        Cmd_ForwardToServerInternal(&cls_netchan_message);
        return;
    }
    SV_ClientPrintf("Client ping times:\n");
    for (i = 0, client = SVS_CL(0); i < svs_maxclients; i++, client++) {
        if (!client->active)
            continue;
        SV_ClientPrintf("%4i %s\n", SV_CalcPing(client), client->name);
    }
}

/* 0639A0: Host_Tell_f (tell <name> <text>: the message is built and the client found, but nothing is sent) */
void Host_Tell_f(void)
{
    char text[64];
    char *p, *tmp;
    int j;
    w26_client_t *save, *client;
    int i;
    if (cmd_source == 1) {
        Cmd_ForwardToServerInternal(&cls_netchan_message);
        return;
    }
    if (Cmd_Argc() < 3)
        return;
    p = cmd_args;
    if (!p)
        return;
    Q_snprintf(text, sizeof text, "%s TELL: ", host_client->name);
    if (*p == '"') {
        p++;
        p[Q_strlen(p) - 1] = 0;
    }
    j = sizeof text - 2 - strlen(text);
    if ((int)strlen(p) > j)
        p[j] = 0;
    tmp = strstr(p, Cmd_Argv(1));
    if (tmp)
        Q_strcat(text, tmp + Q_strlen(Cmd_Argv(1)));
    else
        Q_strcat(text, p);
    Q_strcat(text, "\n");
    save = host_client;
    for (i = 0, client = SVS_CL(0); i < svs_maxclients; i++, client++) {
        if (!client->active || !client->spawned || client->fakeclient)
            continue;
        if (!Q_strncasecmp(Cmd_Argv(1), client->name, 99999))
            break;
    }
    host_client = save;
}

