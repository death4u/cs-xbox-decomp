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
        if (*(int *)net_message.data == -1) {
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

/* 09C4D0: SV_FilterPacket - is net_from banned?  Expired bans are removed on the way (the list is walked from
 * the end); returns sv_filterban for a matching filter, else whether sv_filterban is 0 */
int SV_FilterPacket(void)
{
    int i, n;
    unsigned *d, *s;
    for (i = numipfilters - 1; i >= 0; i--) {
        ipfilter_t *f = &ipfilters[i];
        if (f->compare != 0xFFFFFFFF && f->banEndTime != 0.0f && f->banEndTime <= realtime) {
            if (i + 1 < numipfilters) {
                d = (unsigned *)f;
                s = (unsigned *)(f + 1);
                for (n = ((numipfilters - (i + 1)) * 4) & 0x3FFFFFFC; n; n--)
                    *d++ = *s++;
            }
            numipfilters--;
            continue;
        }
        if ((f->mask & *(unsigned *)net_from.ip) == f->compare)
            return Q_ftol(sv_filterban.value);
    }
    return sv_filterban.value == 0.0f;
}

/* 09C590: SV_SendBan - answers a banned address with an out-of-band print */
void SV_SendBan(void)
{
    char szMessage[64];
    Q_snprintf(szMessage, sizeof(szMessage), "You have been banned from this server.\n");
    SZ_ClearInline(&net_message);
    MSG_WriteLongInline(&net_message, -1);
    MSG_WriteByteInline(&net_message, 'l');
    MSG_WriteStringInline(&net_message, szMessage);
    NET_SendPacket(NS_SERVER, net_message.cursize, net_message.data, net_from);
    SZ_ClearInline(&net_message);
}

/* 09C860: SV_CheckTimeouts - drops the clients nothing was heard from for sv_timeout seconds (bots, and players
 * the Xbox session still lists, are kept) */
void SV_CheckTimeouts(void)
{
    int i;
    float droptime = (xreal)realtime - sv_timeout.value;
    for (i = 0; i < svs_maxclients; i++) {
        w18_client_t *cl = SVS_CLIENT(i);
        if (cl->fakeclient)
            continue;
        if (GameSession_HasPlayerName(cl->name))
            continue;
        if (!cl->connected && !cl->active && !cl->spawned)
            continue;
        if (cl->netchan_last_received < droptime) {
            SV_BroadcastPrintf("%s timed out\n", cl->name);
            SV_DropClient(cl, 0, "Timed out");
        }
    }
}
