/* sv_main_w18.c - sv_main.c's frame and client functions (agent w18) */
#include "sv_w18.h"

/* 0A1BD0: SV_CheckCmdTimes - once a second, keeps each client's movement clock (connecttime + cmdtime) within
 * clockwindow of realtime */
void SV_CheckCmdTimes(void)
{
    int i;
    xreal dif;
    if ((xreal)realtime - sv_lastcmdtimereset < 1.0)
        return;
    sv_lastcmdtimereset = realtime;
    for (i = 0; i < svs_maxclients; i++) {
        w18_client_t *cl = SVS_CLIENT(i);
        if (!cl->connected || !cl->active)
            continue;
        if (cl->connecttime == 0.0)
            cl->connecttime = realtime;
        dif = (xreal)cl->cmdtime + cl->connecttime - realtime;
        if (dif > clockwindow.value) {
            cl->ignorecmdtime = (xreal)clockwindow.value + realtime;
        } else if (!(dif < -(xreal)clockwindow.value)) {
            continue;
        }
        cl->cmdtime = (xreal)realtime - cl->connecttime;
    }
}
