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

/* 026EB0: CL_ParseUserList - a master's user list (after a byte not used): two longs, then 6-byte entries (IP and a
 * big-endian port) printed while the message lasts; if both longs are set the next block is asked for with them */
void CL_ParseUserList(void)
{
    char addr[128];
    byte req[20];
    int key, key2, n, port, len;
    byte b1, b2, b3, b4;

    memset(addr, 0, sizeof(addr));
    if (msg_readcount + 1 > net_message.cursize)
        msg_badread = 1;
    else
        msg_readcount++;
    key = MSG_ReadLong();
    key2 = MSG_ReadLong();
    for (n = (net_message.cursize - msg_readcount) / 6; n > 0; n--) {
        memset(addr, 0, sizeof(addr));
        b1 = MSG_ReadByteInline();
        b2 = MSG_ReadByteInline();
        b3 = MSG_ReadByteInline();
        b4 = MSG_ReadByteInline();
        Q_snprintf(addr, sizeof(addr), "%i.%i.%i.%i", b1, b2, b3, b4);
        port = MSG_ReadShortInline();
        port = (unsigned short)(((port >> 8) & 0xFF) + ((port & 0xFF) << 8));
        Con_Printf("%4i:  %s:%i\n", g_userCount, addr, port);
        g_userCount++;
    }
    if (key2 && key) {
        Q_strcpyInline((char *)req, "users");
        len = Q_strlenInline("users") + 1;
        *(int *)(req + len) = key;
        len += 4;
        *(int *)(req + len) = key2;
        NET_AdrToString(net_from);
        NET_SendPacket(NS_CLIENT, len + 4, req, net_from);
        return;
    }
    Con_Printf("%i users\n", g_userCount);
    g_userCount = 0;
    Con_Printf("Done.\n");
}
