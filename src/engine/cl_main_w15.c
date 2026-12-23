/* cl_main_w15.c - client main (cl_main.c 0x026AB0-0x02BA10), agent w15 (after w11) */
#include "cl_w15.h"

/* 026AB0: CL_ParseMOTD - a master server's message of the day (only from a known master): printed line by line, a
 * lone '\r' after the second character becoming "\n\r" */
void CL_ParseMOTD(void)
{
    master_t *m;
    char buf[4096];
    char *s, *p, *o;

    if (!g_masterServers)
        return;
    for (m = g_masterServers; !NET_CompareBaseAdrInline(&net_from, &m->adr); m = m->next)
        if (!m->next)
            return;
    Con_Printf("---- MOTD -----\n");
    for (;;) {
        s = MSG_ReadString();
        o = buf;
        for (p = s; *p; p++) {
            if (*p == '\r' && p - 1 > s && p[-1] != '\n') {
                *o++ = '\n';
                *o = '\r';
            } else
                *o = *p;
            o++;
        }
        *o = 0;
        if (!buf[0])
            break;
        Con_Printf("%s", buf);
    }
    Con_Printf("\n---------------\n");
}

/* 026BF0: CL_ParseServerList - a master server's list (after a byte not used): "address" "ping"-like pairs until
 * end-of-list; on more-in-list the next block is asked for, from the last address */
void CL_ParseServerList(void)
{
    char last[256];
    char req[128];
    char *s, *a, *b;
    int count = 0;
    int n;

    if (msg_readcount + 1 > net_message.cursize)
        msg_badread = 1;
    else
        msg_readcount++;
    last[0] = 0;
    s = MSG_ReadString();
    while (s && *s) {
        if (!Q_strcasecmp(s, "end-of-list") || !Q_strcasecmp(s, "more-in-list"))
            break;
        Q_strncpyInline(last, s, 255);
        last[255] = 0;
        a = MSG_ReadString();
        n = Q_atoi(a);
        b = MSG_ReadString();
        count++;
        if (a && b)
            Con_Printf("%3i %5i %s\n", n, Q_atoi(b), last);
        s = MSG_ReadString();
    }
    Con_Printf("%i servers\n", count);
    if (s && *s && !Q_strcasecmp("more-in-list", s)) {
        Q_snprintf(req, sizeof(req), "%c\r\n%s\r\n", 'x', last);
        NET_AdrToString(net_from);
        NET_SendPacket(NS_CLIENT, Q_strlenInline(req) + 1, req, net_from);
    } else
        Con_Printf("Done.\n");
}
