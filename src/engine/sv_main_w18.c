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

/* 09C680: SV_ReadPackets - every packet on the server socket: banned addresses get SV_SendBan, connectionless
 * ones go to SV_ConnectionlessPacket, the rest to the client whose address sent them */
void SV_ReadPackets(void)
{
    int i, j;
    while (NET_GetPacket(NS_SERVER)) {
        if (SV_FilterPacket()) {
            SV_SendBan();
            continue;
        }
        if (*(int *)net_message_data == -1) {
            SV_ConnectionlessPacket();
            continue;
        }
        for (i = 0; i < svs_maxclients; i++) {
            w18_client_t *cl = SVS_CLIENT(i);
            if (!cl->connected && !cl->active && !cl->spawned)
                continue;
            if (!NET_CompareAdrInline(&net_from, &cl->netchan_remote_address))
                continue;
            if (Netchan_Process(&cl->netchan_sock)) {
                if (svs_maxclients == 1)
                    cl->send_message = 1;
                if (!cl->active || !cl->spawned || !cl->fully_connected)
                    cl->send_message = 1;
                SV_ExecuteClientMessage(cl);
                gGlobalVariables_frametime = host_frametime;
            }
            for (j = 0; j < 2; j++) {
                if (cl->netchan_incomingready[j]) {
                    if (Netchan_CopyNormalFragments(&cl->netchan_sock)) {
                        msg_readcount = 0;
                        msg_badread = 0;
                        SV_ExecuteClientMessage(cl);
                    }
                    if (Netchan_CopyFileFragments(&cl->netchan_sock)) {
                        host_client_w18 = cl;
                        SV_ProcessFile(cl, cl->netchan_incomingfilename);
                    }
                    break;
                }
            }
        }
    }
}
