/* host_w32.c - host.c (agent w32): Host_EndGame / Host_Error, dropping clients and shutting the server down */
#include "w32.h"
#include "plat_svt.h"

/* 05BC40: Host_EndGame - ends the running game: back to the demo loop (host_enddemo) or to the console (host_abortserver) */
void Host_EndGame(const char *message, ...)
{
    char string[1024];
    int oldn;
    __builtin_va_list ap;
    PLAT_SVT_SERVER_GATE();          /* server thread: after the screen (docs/server_thread.md) */
    __builtin_va_start(ap, message);
    vsnprintf(string, sizeof string, message, ap);
    __builtin_va_end(ap);
    oldn = cls_demonum;
    host_6CE278 = 1;
    if (sv_active)
        Host_ShutdownServer(0);
    cls_demonum = oldn;
    if (!cls_state)
        Sys_Error("Host_EndGame: %s\n", string);
    oldn = cls_demonum;
    if (oldn != -1) {
        CL_Disconnect();
        if (sv_active)
            Host_ShutdownServer(0);
        cls_demonum = oldn;
        Host_NextDemo();
        HOST_LONGJMP(HOST_ENDDEMO);
    }
    host_6CE278 = 0;
    CL_Disconnect();
    Cbuf_AddText("cd stop\n");
    Cbuf_Execute();
    HOST_LONGJMP(HOST_ABORTSERVER);
}

/* 05BD30: Host_Error - an error the engine survives: drops the server and the connection, back to the console */
void Host_Error(const char *error, ...)
{
    char string[1024];
    __builtin_va_list ap;
    PLAT_SVT_SERVER_GATE();          /* server thread: after the screen (docs/server_thread.md) */
    if (host_inerror)
        Sys_Error("Host_Error: recursively entered");
    host_inerror = 1;
    host_6CE278 = 0;
    host_6CE240 = 0;
    host_6CE288 = 0;
    __builtin_va_start(ap, error);
    vsnprintf(string, sizeof string, error, ap);
    __builtin_va_end(ap);
    if (!sv_active && developer.value != 0.0f)
        CL_WriteMessageHistory(0, 0);
    Con_Printf("Host_Error: %s\n", string);
    if (sv_active)
        Host_ShutdownServer(0);
    if (!cls_state)
        Sys_Error("Host_Error: %s\n", string);
    CL_Disconnect();
    cls_demonum = -1;
    host_inerror = 0;
    HOST_LONGJMP(HOST_ABORTSERVER);
}

/* 05C600: SV_DropClient - tells the client why (svc_disconnect), lets the game DLL know, clears the slot */
void SV_DropClient(w26_client_t *cl_, qboolean crash, const char *fmt, ...)
{
    w32_client_t *cl = (w32_client_t *)cl_;
    char string[1024];
    byte final[20];
    int i = 0;
    __builtin_va_list ap;
    __builtin_va_start(ap, fmt);
    vsnprintf(string, sizeof string, fmt, ap);
    __builtin_va_end(ap);
    if (!crash) {
        if (!cl->fakeclient) {
            *(byte *)SZ_GetSpace(&cl->netchan.message, 1) = 2;   /* svc_disconnect */
            final[0] = 2;
            i = 1;
        }
        if (cl->edict && cl->spawned)
            gEntityInterface_ClientDisconnect(cl->edict);
        Con_SafePrintf("Dropped %s from server\nReason:  %s\n", cl->name, string);
        if (!cl->fakeclient)
            Netchan_Transmit(&cl->netchan, i, final);
    }
    {
        xreal connected = realtime - (xreal)cl->netchan.connect_time;
        if (connected > 60.0) {
            svs_num_sessions++;
            svs_cumulative_sessiontime = (float)(svs_cumulative_sessiontime + connected);
        }
    }
    Netchan_Clear(&cl->netchan);
    cl->connection_started = realtime;
    cl->active = 0;
    cl->connected = 0;
    cl->hasusrmsgs = 0;
    cl->fakeclient = 0;
    cl->spawned = 0;
    cl->fully_connected = 0;
    cl->name[0] = 0;
    cl->proxy = 0;
    COM_ClearCustomizationList(cl->customdata, 0);
    cl->edict = NULL;
    memset(cl->userinfo, 0, sizeof cl->userinfo);
    memset(cl->physinfo, 0, sizeof cl->physinfo);
    SV_FullClientUpdate(cl, &sv_reliable_datagram);
    GameSession_DropPlayer(cl->userid, Q_strcmp_w26(string, "Kicked") == 0);
    SV_ClearFrames(&cl->frames);
}

/* 05C7C0: Host_ClearClients - resets the clients' frames and channels (keeping the address); unless bFramesOnly,
 * frees the frames and clears every client slot */
void Host_ClearClients(qboolean bFramesOnly)
{
    int i, j;
    w32_client_t *cl;
    w32_netadr_t save;
    W32_HOST_CLIENT = W32_CL(0);
    for (i = 0; i < svs_maxclients; i++, W32_HOST_CLIENT++) {
        cl = W32_HOST_CLIENT;
        if (cl->frames) {
            for (j = 0; j < SV_UPDATE_BACKUP; j++) {
                byte *frame = W32_HOST_CLIENT->frames + j * CLIENT_FRAME_SIZE;
                SV_ClearPacketEntities(frame);
                *(double *)frame = 0.0;            /* senttime */
                *(float *)(frame + 8) = -1.0f;     /* ping_time */
            }
            cl = W32_HOST_CLIENT;
        }
        if (cl->netchan.remote_address.type) {
            save = cl->netchan.remote_address;
            memset(&cl->netchan, 0, sizeof cl->netchan);   /* netchan_t: 0x2520 bytes */
            Netchan_Setup(&W32_HOST_CLIENT->netchan, 1, save, W32_HOST_CLIENT - W32_CL(0), &host_client, SV_GetFragmentSize);
        }
        COM_ClearCustomizationList(W32_HOST_CLIENT->customdata, 0);
    }
    if (!bFramesOnly) {
        W32_HOST_CLIENT = W32_CL(0);
        for (i = 0; i < svs_maxclientslimit; i++, W32_HOST_CLIENT++)
            SV_ClearFrames(&W32_HOST_CLIENT->frames);
        memset(svs_clients, 0, svs_maxclientslimit * sizeof(w32_client_t));
        SV_AllocClientFrames();
    }
}

/* 05C9D0: Host_ShutdownServer - drops every client and clears the server state */
void Host_ShutdownServer(int crash)
{
    int i;
    w32_event_t *ev;
    if (!sv_active)
        return;
    gGlobalVariables.time = (float)sv_time;
    if (svs_dll_initialized)
        gEntityInterface_ServerDeactivate();
    sv_active = 0;
    if (g_netThreaded && net_thread_initialized)
        W32_ENTER_CS(&g_netCritSec);
    NET_ClearLagData(&g_netLagData[0]);
    NET_ClearLagData(&g_netLagData[1]);
    if (g_netThreaded && net_thread_initialized)
        W32_LEAVE_CS(&g_netCritSec);
    W32_HOST_CLIENT = W32_CL(0);
    for (i = 0; i < svs_maxclients; i++, W32_HOST_CLIENT++) {
        if (W32_HOST_CLIENT->active || W32_HOST_CLIENT->connected)
            SV_DropClient((w26_client_t *)W32_HOST_CLIENT, crash, "Server shutting down");
    }
    CL_Disconnect();
    SV_ClearEntities();
    for (ev = &sv_event_precache[1]; ev < &sv_event_precache[256] && ev->filename; ev++) {   /* SV_ClearCaches */
        ev->filename = NULL;
        ev->pszScript = NULL;
    }
    FreeAllEntPrivateData();
    memset(&sv_active, 0, SV_SIZEOF_SERVER);   /* sv */
    CL_ClearClientState();
    SV_ClearClientStates();
    Host_ClearClients(0);
    W32_HOST_CLIENT = W32_CL(0);
    for (i = 0; i < svs_maxclientslimit; i++, W32_HOST_CLIENT++)
        SV_ClearFrames(&W32_HOST_CLIENT->frames);
    memset(svs_clients, 0, svs_maxclientslimit * sizeof(w32_client_t));
    HPAK_FlushHostQueue();
    Log_Printf("Server shutdown\n");
    if (svs_log_file) {   /* Log_Close */
        Log_Printf("Log file closed\n");
        FS26(Close, svs_log_file);
    }
    svs_log_file = 0;
}

/* 05CBB0: SV_ClearClientStates - every client's customizations and resource lists */
void SV_ClearClientStates(void)
{
    int i;
    w32_client_t *cl = W32_CL(0);
    for (i = 0; i < svs_maxclients; i++, cl++) {
        COM_ClearCustomizationList(cl->customdata, 0);
        if (!cl)   /* SV_ClearResourceLists, inlined */
            Sys_Error("SV_ClearResourceLists with NULL client!");
        SV_ClearResourceList(cl->resourcesneeded);
        SV_ClearResourceList(cl->resourcesonhand);
    }
}

/* 05D120: CL_AddVoiceToDatagram - the compressed microphone data as clc_voicedata in cls.datagram */
void CL_AddVoiceToDatagram(int bFinal)
{
    char data[2048];
    int size;
    byte *p;
    if (cls_state != 5 || !g_bVoiceRecording || g_bInTweakMode)
        return;
    size = Voice_GetCompressedData(data, sizeof data, bFinal);
    if (size && cls_datagram.cursize + size + 3 < cls_datagram.maxsize) {
        *(byte *)SZ_GetSpace(&cls_datagram, 1) = 8;   /* clc_voicedata */
        p = SZ_GetSpace(&cls_datagram, 2);
        p[0] = (byte)(short)size;
        p[1] = (byte)((short)size >> 8);
        Q_memcpy(SZ_GetSpace(&cls_datagram, size), data, size);
    }
}

/* 05E410: Host_UpdateStats - the CPU load (the share of the system time not spent idle) every second */
void Host_UpdateStats(void)
{
    long long now, busy;
    if (!host_stats_starttime)
        host_stats_starttime = Q_ftol(Sys_FloatTime());
    if (!((xreal)host_stats_lasttime + 1.0f < Sys_FloatTime()))
        return;
    GetSystemTimeAsFileTime(&now);
    if (!host_stats_lastsystime)
        host_stats_lastsystime = *(long long *)g_SystemTime;
    busy = now - *(long long *)g_SystemTime;
    host_cpu_percent = (double)((xreal)(busy - host_stats_lastbusy) / (xreal)(now - host_stats_lastsystime));
    if ((xreal)host_stats_lastupdate + 5.0f < Sys_FloatTime()) {
        host_stats_lastsystime = now;
        host_stats_lastbusy = busy;
        host_stats_lastupdate = host_stats_lasttime;
    }
    host_stats_lasttime = (float)Sys_FloatTime();
}

/* 05E530: Host_Stats_f - "stats": CPU, traffic, uptime, users, fps, players */
void Host_Stats_f(void)
{
    xreal in = 0.0f, out = 0.0f;
    int i, players = 0;
    float fin, fout;
    W32_HOST_CLIENT = W32_CL(0);
    for (i = 0; i < svs_maxclients; i++, W32_HOST_CLIENT++) {
        w32_client_t *cl = W32_HOST_CLIENT;
        if ((cl->active || cl->connected || cl->spawned) && !cl->fakeclient) {
            players++;
            in += *(float *)((byte *)cl + 0x253C);    /* netchan.flow[FLOW_INCOMING].avgkbytespersec */
            out += *(float *)((byte *)cl + 0x2324);   /* netchan.flow[FLOW_OUTGOING].avgkbytespersec */
        }
    }
    fin = (float)in;
    fout = (float)out;
    Con_Printf(" CPU   In    Out   Uptime  Users   FPS    Players\n");
    Con_Printf("%5.2f %5.2f %5.2f %7i %5i %7.2f %7i\n", host_cpu_percent * 100.0, (double)fin, (double)fout,
               Q_ftol(Sys_FloatTime() - host_stats_starttime) / 60, g_userid - 1, 1.0 / host_frametime, players);
}

/* 05E7C0: Host_Status_Printf - to the console or to the client asking, and to status.log */
void Host_Status_Printf(qboolean conprint, qboolean log, const char *fmt, ...)
{
    char string[4096];
    char szfile[260];
    __builtin_va_list ap;
    __builtin_va_start(ap, fmt);
    vsnprintf(string, sizeof string, fmt, ap);
    __builtin_va_end(ap);
    if (conprint)
        Con_Printf("%s", string);
    else
        SV_ClientPrintf("%s", string);
    if (log) {
        Q_snprintf(szfile, sizeof szfile, "%s", "status.log");
        COM_Log(szfile, "%s", string);
    }
}

/* 05E880: Host_Status_f - "status [log]": the server and its players */
void Host_Status_f(void)
{
    w32_client_t *cl;
    int j, nClients = 0, seconds, minutes, hours;
    int hltv_specs = 0, hltv_slots = 0, hltv_delay = 0;
    qboolean conprint = 1, log = 0;
    w8_cvar_t *var;
    const char *val;
    char szfile[260];
    if (cmd_source == 1) {
        if (!sv_active) {
            Cmd_ForwardToServerInternal(&cls_netchan_message);   /* Cmd_ForwardToServer */
            return;
        }
    } else
        conprint = 0;
    if (Cmd_Argc() == 2 && !Q_strncasecmp(Cmd_Argv(1), "log", 99999)) {
        Q_snprintf(szfile, sizeof szfile, "%s", "status.log");
        remove(szfile);
        log = 1;
    }
    var = Cvar_FindVar("hostname");
    Host_Status_Printf(conprint, log, "hostname:  %s\n", var ? var->string : cvar_null_string);
    Host_Status_Printf(conprint, log, "version :  %i/%s %d %s\n", 46, gpszVersionString, build_number(),
                       svs_isSecure ? "secure" : "insecure");
    if (!noip)
        Host_Status_Printf(conprint, log, "tcp/ip  :  %s\n", NET_AdrToString(net_local_adr));
    Host_Status_Printf(conprint, log, "map     :  %s at: %d x, %d y, %d z\n", sv_name,
                       Q_ftol(r_origin[0]), Q_ftol(r_origin[1]), Q_ftol(r_origin[2]));
    SV_CountPlayers(&nClients);
    Host_Status_Printf(conprint, log, "players :  %i active (%i max)\n\n", nClients, svs_maxclients);
    Host_Status_Printf(conprint, log, "#      name userid uniqueid frag time ping loss adr\n");
    for (j = 0, cl = W32_CL(0); j < svs_maxclients; j++, cl++) {
        if (!cl->active)
            continue;
        hours = 0;
        seconds = Q_ftol(realtime - cl->netchan.connect_time);
        minutes = seconds / 60;
        if (minutes) {
            seconds -= minutes * 60;
            hours = minutes / 60;
            if (hours)
                minutes -= hours * 60;
        }
        {
            const char *id = SV_GetClientIDString(cl);
            Host_Status_Printf(conprint, log, "#%2i %8s %i %s", j + 1, va("\"%s\"", cl->name), cl->userid, id);
        }
        if (cl->proxy) {
            val = Info_ValueForKey(cl->userinfo, "hltv_specs");
            if (strlen(val))
                hltv_specs = Q_atoi(val);
            val = Info_ValueForKey(cl->userinfo, "hltv_slots");
            if (strlen(val))
                hltv_slots = Q_atoi(val);
            val = Info_ValueForKey(cl->userinfo, "hltv_delay");
            if (strlen(val))
                hltv_delay = Q_atoi(val);
            Host_Status_Printf(conprint, log, " hltv:%u/%u delay:%u", hltv_specs, hltv_slots, hltv_delay);
        } else
            Host_Status_Printf(conprint, log, " %3i", Q_ftol(cl->edict->v.frags));
        if (hours)
            Host_Status_Printf(conprint, log, " %2i:%02i:%02i", hours, minutes, seconds);
        else
            Host_Status_Printf(conprint, log, " %02i:%02i", minutes, seconds);
        if (!cl->proxy) {
            int loss = Q_ftol(*(float *)((byte *)cl + 0x25A4));   /* packet_loss */
            Host_Status_Printf(conprint, log, " %4i  %3i", SV_CalcPing((w26_client_t *)cl), loss);
        }
        if (conprint || cl->proxy)
            Host_Status_Printf(conprint, log, " %s\n", NET_AdrToString(cl->netchan.remote_address));
        else
            Host_Status_Printf(conprint, log, "\n");
    }
    Host_Status_Printf(conprint, log, "%i users\n", nClients);
}

/* 05ED30: Host_Status_Formatted_f - "stat [log]": status as a table */
void Host_Status_Formatted_f(void)
{
    w32_client_t *cl;
    int j, nClients = 0, seconds, minutes, hours;
    qboolean conprint = 1, log = 0;
    w8_cvar_t *var;
    char szfile[260];
    char sztime[32];
    const char *adr, *loss, *ping, *frags, *id, *userid, *name, *idx;
    if (cmd_source == 1) {
        if (!sv_active) {
            Cmd_ForwardToServerInternal(&cls_netchan_message);
            return;
        }
    } else
        conprint = 0;
    if (Cmd_Argc() == 2 && !Q_strncasecmp(Cmd_Argv(1), "log", 99999)) {
        Q_snprintf(szfile, sizeof szfile, "%s", "status.log");
        remove(szfile);
        log = 1;
    }
    var = Cvar_FindVar("hostname");
    Host_Status_Printf(conprint, log, "hostname:  %s\n", var ? var->string : cvar_null_string);
    Host_Status_Printf(conprint, log, "version :  %i/%s %d %s\n", 46, gpszVersionString, build_number(),
                       svs_isSecure ? "secure" : "insecure");
    if (!noip)
        Host_Status_Printf(conprint, log, "tcp/ip  :  %s\n", NET_AdrToString(net_local_adr));
    Host_Status_Printf(conprint, log, "map     :  %s at: %d x, %d y, %d z\n", sv_name,
                       Q_ftol(r_origin[0]), Q_ftol(r_origin[1]), Q_ftol(r_origin[2]));
    SV_CountPlayers(&nClients);
    Host_Status_Printf(conprint, log, "players :  %i active (%i max)\n\n", nClients, svs_maxclients);
    Host_Status_Printf(conprint, log, "%-2.2s\t%-9.9s\t%-7.7s\t%-20.20s\t%-4.4s\t%-8.8s\t%-4.4s\t%-4.4s\t%-21.21s\n",
                       "# ", "name    ", "userid   ", "uniqueid ", "frag", "time    ", "ping", "loss", "adr");
    for (j = 0, cl = W32_CL(0); j < svs_maxclients; j++, cl++) {
        if (!cl->active)
            continue;
        seconds = Q_ftol(realtime - cl->netchan.connect_time);
        minutes = seconds / 60;
        if (minutes) {
            seconds -= minutes * 60;
            hours = minutes / 60;
            if (hours) {
                minutes -= hours * 60;
                Q_snprintf(sztime, sizeof sztime, "%-2i:%02i:%02i", hours, minutes, seconds);
                goto timed;
            }
        }
        Q_snprintf(sztime, sizeof sztime, "%02i:%02i", minutes, seconds);
timed:
        /* the va() buffers are filled in the original's order */
        adr = conprint ? NET_AdrToString(cl->netchan.remote_address) : "";
        loss = va("%-4i", Q_ftol(*(float *)((byte *)cl + 0x25A4)));
        ping = va("%-4i", SV_CalcPing((w26_client_t *)cl));
        frags = va("%-4i", Q_ftol(cl->edict->v.frags));
        id = SV_GetClientIDString(cl);
        userid = va("%-7i", cl->userid);
        name = va("\"%s\"", cl->name);
        idx = va("%-2i", j + 1);
        Host_Status_Printf(conprint, log, "%-2.2s\t%-9.9s\t%-7.7s\t%-20.20s\t%-4.4s\t%-8.8s\t%-4.4s\t%-4.4s\t%-21.21s\n",
                           idx, name, userid, id, frags, sztime, ping, loss, adr);
    }
    Host_Status_Printf(conprint, log, "%i users\n", nClients);
}

/* 05BF00: Info_WriteVars - "setinfo" lines for the userinfo keys that are no cvars */
void Info_WriteVars(w20_FileHandle_t fp)
{
    char pkey[512];
    char value[4][512];
    const char *s;
    char *o;
    info_writevars_index = (info_writevars_index + 1) % 4;
    s = cls_userinfo;
    if (*s == '\\')
        s++;
    for (;;) {
        o = pkey;
        while (*s != '\\') {
            if (!*s)
                return;
            *o++ = *s++;
        }
        *o = 0;
        s++;
        o = value[info_writevars_index];
        while (*s != '\\' && *s)
            *o++ = *s++;
        *o = 0;
        if (!Cvar_FindVar(pkey) && pkey[0] != '*')
            FS_FPrintf((void *)fp, "setinfo \"%s\" \"%s\"\n", pkey, value[info_writevars_index]);
        if (!*s)
            return;
        s++;
    }
}

#define FS_GetLocalPath_w32(name, buf, size) \
    ((void (W8_THISCALL *)(w26_IFileSystem *, const char *, char *, int))((void **)W26_FS->vtbl)[0x7C / 4])(W26_FS, name, buf, size)

/* the end of Host_WriteConfiguration / Host_WriteCustomConfig: bindings, cvars, userinfo, mouse look state */
static void Host_WriteConfigBody_w32(w20_FileHandle_t f)
{
    w32_kbutton_t *ml, *jl;
    FS_FPrintf((void *)f, "unbindall\n");
    Key_WriteBindings(f);
    Cvar_WriteVariables((void *)f);
    Info_WriteVars(f);
    if (g_pfnClientFindKey) {
        ml = g_pfnClientFindKey("in_mlook");
        jl = g_pfnClientFindKey ? g_pfnClientFindKey("in_jlook") : NULL;
    } else
        ml = jl = NULL;
    if (ml && (ml->state & 1))
        FS_FPrintf((void *)f, "+mlook\n");
    if (jl && (jl->state & 1))
        FS_FPrintf((void *)f, "+jlook\n");
    FS26(Close, f);
}

/* 05BFF0: Host_WriteConfiguration - config.cfg (made writable first in developer mode) */
void Host_WriteConfiguration(void)
{
    char szFileName[260];
    w20_FileHandle_t f;
    qboolean bSetFileToReadOnly = 0;
    if (!host_initialized || !cls_state)
        return;
    if (Key_CountBindings() <= 1) {
        Con_Printf("skipping config.cfg output, no keys bound\n");
        return;
    }
    f = FS26(Open, "config.cfg", "w", NULL);
    if (!f) {
        if (developer.value != 0.0f) {
            FS_GetLocalPath_w32("config.cfg", szFileName, sizeof szFileName);
            _chmod(szFileName, 0x180);   /* S_IREAD | S_IWRITE */
            f = FS26(Open, "config.cfg", "w", NULL);
            bSetFileToReadOnly = 1;
        }
        if (!f) {
            Con_Printf("Couldn't write config.cfg.\n");
            return;
        }
    }
    Host_WriteConfigBody_w32(f);
    if (bSetFileToReadOnly) {
        FS_GetLocalPath_w32("config.cfg", szFileName, sizeof szFileName);
        _chmod(szFileName, 0x100);   /* S_IREAD */
    }
}

/* 05C1D0: Host_WriteCustomConfig - "writecfg <name>": <name>.cfg (not over config / autoexec / listenserver / server) */
void Host_WriteCustomConfig(void)
{
    char configname[261];
    w20_FileHandle_t f;
    Q_snprintf(configname, 257, "%s", cmd_args);
    if (strstr(configname, "..") || !Q_strncasecmp("config", configname, 99999) || !Q_strncasecmp("autoexec", configname, 99999)
        || !Q_strncasecmp("listenserver", configname, 99999) || !Q_strncasecmp("server", configname, 99999)) {
        Con_Printf("skipping writecfg output, invalid filename given\n");
        return;
    }
    if (!host_initialized || !cls_state)
        return;
    if (Key_CountBindings() <= 1) {
        Con_Printf("skipping config.cfg output, no keys bound\n");
        return;
    }
    Q_strcat(configname, ".cfg");
    f = FS26(Open, configname, "w", NULL);
    if (!f) {
        Con_Printf("Couldn't write %s.\n", configname);
        return;
    }
    Host_WriteConfigBody_w32(f);
    Con_Printf("%s successfully created!\n", configname);
}

/* 05CC10: Host_ClearClientFrames - frees every client slot's frames */
void Host_ClearClientFrames(void)
{
    int i;
    w32_client_t *cl = W32_CL(0);
    if (!cl)
        return;
    for (i = 0; i < svs_maxclientslimit && cl; i++, cl++) {
        if (cl->frames)
            SV_ClearFrames(&cl->frames);
    }
}

/* 05CC60: Host_ClearMemory - frees the level: PAS/PVS, entities, models, the hunk above host_hunklevel, the server */
void Host_ClearMemory(void)
{
    w32_event_t *ev;
    if (gPAS)
        free(gPAS);
    if (gPVS)
        free(gPVS);
    gPAS = NULL;
    gPVS = NULL;
    SV_ClearEntities();
    Mod_ClearAll();
    if (host_hunklevel) {
        Host_ClearClientFrames();
        Hunk_FreeToLowMark(g_HunkList552324, host_hunklevel);
    }
    cls_signon = 0;
    for (ev = &sv_event_precache[1]; ev < &sv_event_precache[256] && ev->filename; ev++) {   /* SV_ClearCaches */
        ev->filename = NULL;
        ev->pszScript = NULL;
    }
    memset(&sv_active, 0, SV_SIZEOF_SERVER);
    CL_ClearClientState();
    SV_ClearClientStates();
}

/* 05CF10: Host_IsLanGame - no authentication (and not -steam), or sv_lan */
int Host_IsLanGame(void)
{
    if (g_authFailed && !COM_CheckParm("-steam"))
        return 1;
    return sv_lan.value != 0.0f;
}

/* 05CF50: Host_GetHostInfo - fps, players, max players and the map, for the server browser / UI */
void Host_GetHostInfo(float *fps, int *nActive, int *unused, int *nMaxPlayers, char *pszMap)
{
    int clients = 0;
    if (rolling_fps > 0.0)
        *fps = (float)(1.0 / rolling_fps);
    else {
        rolling_fps = 0.0;
        *(int *)fps = 0;
    }
    SV_CountPlayers(&clients);
    *nActive = clients;
    if (unused)
        *unused = 0;
    if (pszMap) {
        if (sv_name[0])
            strcpy(pszMap, sv_name);
        else
            *pszMap = 0;
    }
    *nMaxPlayers = svs_maxclients;
}

/* 05D1E0: Host_UpdateSounds - the listener (the view, once signed on), then the sound manager's update */
void Host_UpdateSounds(void)
{
    if (cls_signon == 2) {
        if (VectorNormalize(vpn) != 0.0f && VectorNormalize(vup) != 0.0f)
            S_SetListener(vpn, s_listener_origin552030, vup);
    } else {
        if (VectorNormalize(vec3_origin) != 0.0f && VectorNormalize(vec3_origin) != 0.0f)
            S_SetListener(vec3_origin, vec3_origin, vec3_origin);
    }
    S_ExtraUpdate(g_553ED8);
}

/* 05D280: Host_CheckConnectionFailure - after 5 frames disconnected with nothing to show, back to the menu */
void Host_CheckConnectionFailure(void)
{
    if (cls_state == 1 && !scr_connectmsg.string[0] && ((giSubState5EF188 & 4) || console.value == 0.0f)) {
        if (host_connectfailframes-- > 0)
            return;
        giActive = 2;   /* DLL_PAUSED */
    }
    host_connectfailframes = 5;
}

/* 05D790: Host_IsSinglePlayerGame */
int Host_IsSinglePlayerGame(void)
{
    return (sv_active ? svs_maxclients : cl_maxclients) == 1;
}

/* 05E060: SV_InitPlayerHulls - the game DLL's hull sizes (pfnGetHullBounds) */
void SV_InitPlayerHulls(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (!(*(int (**)(int, float *, float *))((byte *)&gEntityInterface + 0xB8))(i, player_mins[i], player_maxs[i]))
            break;
    }
}

/* 0650D0: SV_CheckBlendingInterface - a game DLL's own bone setup (Server_GetBlendingInterface), else the engine's */
void SV_CheckBlendingInterface(void)
{
    int i;
    int (*pfn)(int, void **, void *, float (*)[4], float (*)[3][4]);
    g_pSvBlendingAPI = svBlending_engine;
    for (i = 0; i < g_iextdllMac; i++) {
        pfn = GetDispatch("Server_GetBlendingInterface");
        if (pfn) {
            if (pfn(1, &g_pSvBlendingAPI, server_studio_api, rotationmatrix, bonetransform))
                return;
            g_pSvBlendingAPI = svBlending_engine;
        }
    }
}

/* 05E0A0: Host_InitializeGameDLL - loads and starts the game DLL (once) */
void Host_InitializeGameDLL(void)
{
    char szInsecure[10] = "-insecure";
    NET_Config(svs_maxclients > 1);
    if (svs_dll_initialized)
        return;
    svs_dll_initialized = 1;
    LoadEntityDLLs(host_parms.basedir);
    if (!COM_CheckParm(szInsecure) && isDedicated && g_5EF4B4)
        Steam_094DE0();
    gEntityInterface.pfnGameInit();
    if (!pm_initialized552C30) {   /* the game's PM_Init, inlined */
        pmove = g_svmove;
        PM_CreateStuckTable();
        PM_InitTextureTypes();
        pm_initialized552C30 = 1;
    }
    (*(void (**)(void))((byte *)&gEntityInterface + 0xA4))();   /* pfnRegisterEncoders */
    SV_InitEncoders();
    SV_0A7160();
    SV_InitPlayerHulls();
    SV_CheckBlendingInterface();
    Cbuf_Execute();
    if (!COM_CheckParm(szInsecure) && isDedicated && g_5EF4B4) {
        if (svs_isSecure)
            Steam_SecureServer_0A6B50();
        else
            Steam_InsecureServer_0A6D20();
    }
}
