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
