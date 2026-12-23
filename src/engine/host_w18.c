/* host_w18.c - host.c's frame functions (agent w18): Host_FilterTime, Host_Speeds and their neighbours */
#include "host_w18.h"

/* 05CD00: Host_FilterTime
 * Advances realtime by time (scaled by sys_timescale) and decides whether a frame runs now: returns 0 to wait.
 * Xbox differences from GoldSrc: fps_modem applies whenever no local server runs, the frame limit is
 * sys_timescale / fps (no +0.5), the dedicated server has no -sys_ticrate parameter, and the early-out returns
 * g_bEngineBusy (5EF7C4, sv.paused?) instead of 0. */
int Host_FilterTime(float time)
{
    xreal fps;
    if (host_framerate.value > 0.0f) {
        int single = sv_active ? svs_maxclients == 1 : cl_maxclients == 1;
        if (single || cls_demoplayback) {
            host_frametime = (xreal)sys_timescale.value * host_framerate.value;
            realtime = realtime + host_frametime;
            return 1;
        }
    }
    realtime = (xreal)sys_timescale.value * time + realtime;
    if (isDedicated) {
        fps = sys_ticrate.value;
        if (fps > 0.0) {
            if (1.0 / (fps + 1.0f) > (xreal)realtime - oldrealtime)
                return 0;
        }
    } else {
        if (!sv_active && fps_modem.value > 0.0)
            fps = fps_modem.value;
        else
            fps = fps_max.value;
        if (!sv_active && cls_state != 1 && cls_state != 5)
            fps = 30.0f;
        if (fps < 0.5)
            fps = 0.5;
        if (developer.value == 0.0f && fps > 100.0)
            fps = 100.0;
        if (cl_maxclients > 1 && fps < 20.0)
            fps = 20.0f;
        if (!cls_timedemo) {
            if ((xreal)sys_timescale.value / fps > (xreal)realtime - oldrealtime) {
                host_frametime = 0.0;
                return g_bEngineBusy;
            }
        }
    }
    host_frametime = (xreal)realtime - oldrealtime;
    oldrealtime = realtime;
    if (host_frametime > 0.25) {
        host_frametime = 0.25;
        return 1;
    }
    if (host_frametime < 0.001)
        host_frametime = 0.001;
    return 1;
}

/* 05CFF0: Host_Speeds
 * time[0..5]: the time stamps Host_RunFrame takes around each stage (esi = time) */
void Host_Speeds(double *time)
{
    float pass1, pass2, pass3, pass4, pass5;
    xreal p5, frameTime, fps;
    int i, ent_count;
    pass1 = (time[1] - time[0]) * 1000.0;
    pass2 = (time[2] - time[1]) * 1000.0;
    pass3 = (time[3] - time[2]) * 1000.0;
    pass4 = (time[4] - time[3]) * 1000.0;
    p5 = ((xreal)time[5] - time[4]) * 1000.0;
    pass5 = p5;
    frameTime = (p5 + pass4 + pass3 + pass2 + pass1) * 0.001;
    if (frameTime < 0.0001)
        fps = 999.0;
    else
        fps = 1.0 / frameTime;
    if (host_speeds.value != 0.0f) {
        ent_count = 0;
        for (i = 0; i < sv_num_edicts; i++)
            if (!*(int *)(sv_edicts + i * 0x318))
                ent_count++;
        Con_Printf("%3i fps -- host(%3.0f) sv(%3.0f) cl(%3.0f) gfx(%3.0f) snd(%3.0f) ents(%d)\n", Q_ftol(fps),
                   (double)pass1, (double)pass2, (double)pass3, (double)pass4, (double)pass5, ent_count);
    }
    if (cl_gg.value != 0.0f)
        CL_GGSpeeds((float)time[3]);
}

/* 0A1B00: SV_ConnectionlessPacketIdle - the connectionless packets answered while no server runs:
 * getchallenge, challenge..., rcon */
void SV_ConnectionlessPacketIdle(void)
{
    unsigned int i;
    char *c;
    msg_readcount = 0;
    msg_badread = 0;
    MSG_ReadLong();
    Cmd_TokenizeString(MSG_ReadStringLine());
    i = 0;
    g_pfnCmdArgvHook(&i);
    c = i < cmd_argc ? cmd_argv[i] : cmd_null_string;
    if (Q_streq(c, "getchallenge")) {
        SVC_GetChallenge();
    } else if (!Q_strncasecmp("challenge", c, 99999)) {
        SVC_Challenge_9A150();
    } else if (Q_streq(c, "rcon")) {
        SV_Rcon(net_from);
    }
}

/* 0A1CC0: SV_ReadPacketsIdle - while neither a server nor a client runs (and the game is not paused, giActive 3),
 * the server socket is still drained: banned addresses get SV_SendBan, connectionless packets are answered
 * (Host_RunFrame calls this right after SV_Frame) */
void SV_ReadPacketsIdle(void)
{
    if (sv_active || cls_state || giActive == 3 || !cl_inited)
        return;
    while (NET_GetPacket(NS_SERVER)) {
        if (SV_FilterPacket())
            SV_SendBan();
        else if (*(int *)net_message_data == -1)
            SV_ConnectionlessPacketIdle();
    }
}

/* 0A1D20: SV_Frame
 * The Sys_FloatTime calls between the stages are the remains of a profiler (results unused). */
void SV_Frame(void)
{
    if (!sv_active)
        return;
    Sys_FloatTime();
    gGlobalVariables_frametime = host_frametime;
    sv_oldtime = sv_time;
    SV_CheckCmdTimes();
    Sys_FloatTime();
    SV_ReadPackets();
    Sys_FloatTime();
    if (!g_bEngineBusy && (svs_maxclients > 1 || (!key_dest_menu && (cls_state == 5 || cls_state == 0)))) {
        SV_Physics();
        sv_time = sv_time + host_frametime;
    }
    Sys_FloatTime();
    SV_096DA0();
    Sys_FloatTime();
    SV_RequestMissingResourcesFromClients();
    Sys_FloatTime();
    SV_0B6F20();
    Sys_FloatTime();
    SV_CheckTimeouts();
    Sys_FloatTime();
    SV_0A6FF0();
    Sys_FloatTime();
    SV_SendClientMessages();
    Sys_FloatTime();
    if (!((xreal)realtime - sv_stats_time < 5.0))
        sv_stats_time = realtime;
    Sys_FloatTime();
    SV_094F00();
    Sys_FloatTime();
    Sys_FloatTime();
}
