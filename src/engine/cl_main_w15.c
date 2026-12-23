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

/* 0272D0: CL_ParseConnectionAccepted - the server accepted the connection ("B wonid userid trueaddress"): netchan set up,
 * state connected, "new" sent */
void CL_ParseConnectionAccepted(void)
{
    ClearHookedState(g_hookedState);
    if (cls_state == 3)
        return;
    cls_wonid = 0;
    cls_userid = 0;
    cls_trueaddress[0] = 0;
    if (Cmd_ArgcInline() == 4) {
        cls_wonid = Q_atoi(Cmd_ArgvInline(1));
        cls_userid = Q_atoi(Cmd_ArgvInline(2));
        Q_strncpyInline(cls_trueaddress, Cmd_ArgvInline(3), 31);
        cls_trueaddress[31] = 0;
    }
    Netchan_Setup(cls_netchan, 0, net_from, -1, &cls_state, CL_GetFragmentSize);
    if (g_netThreaded[0] && g_netThreaded[1])
        pRtlEnterCriticalSection(g_netCritSec);
    NET_ClearLagData(g_netLagData);
    if (g_netThreaded[0] && g_netThreaded[1])
        pRtlLeaveCriticalSection(g_netCritSec);
    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
    if (g_37A5B8 < 0)
        g_37A5B8 = 0;
    if (Q_strcasecmp(NET_AdrToString(net_from), "loopback"))
        Con_Printf("Connection accepted by %s\n", NET_AdrToString(net_from));
    cls_state = 3;
    MSG_WriteByteInline(&cls_netchan_message, clc_stringcmd);
    MSG_WriteString(&cls_netchan_message, "new");
    cls_connect_time = realtime;
    cls_demonum = -1;
    cls_signon = 0;
    cls_demoplaystart = realtime;
    cl_validsequence = 0;
    cl_771220 = -1;
    cls_demoplayframe = -1;
}

/* 0275C0: CL_ClientDllConnectionless - an unknown connectionless packet goes to the client dll (only while a
 * multiplayer server runs here); its response, if any, is sent back as a connectionless packet */
int CL_ClientDllConnectionless(const char *args)
{
    char buf[2048];
    int size, ret;

    if (!sv_active || svs_maxclients == 1)
        return 0;
    Q_memset(buf, 0, sizeof(buf));
    size = sizeof(buf) - 4;
    if (cl_funcs_pConnectionlessPacket) {
        ret = cl_funcs_pConnectionlessPacket(&net_from, args, buf + 4, &size);
        if (!size || size > (int)sizeof(buf) - 4)
            return ret;
    } else
        ret = 0;                          /* (sends the whole empty buffer) */
    *(int *)buf = -1;
    NET_SendPacket(NS_CLIENT, size + 4, buf, net_from);
    return ret;
}

/* 0276C0: CL_SendRcon (esi = to) - the pending rcon command, sent with the server's challenge (only to the address
 * it was asked from) */
void CL_SendRcon(netadr_t *to, unsigned int challenge)
{
    char buf[1152];

    if (!rcon_message[0]) {
        Con_Printf("Rcon:  Empty rcon string\n");
        return;
    }
    if (!NET_CompareAdr(*to, rcon_address)) {
        Con_Printf("Rcon:  Challenge from spoofed/invalid IP address\n");
        return;
    }
    Q_snprintf(buf, sizeof(buf), "rcon %u \"%s\" %s", challenge, rcon_password.string, rcon_message);
    Netchan_OutOfBandPrint(NS_CLIENT, *to, "%s", buf);
}

/* 0277F0: CL_ParseRconChallenge - "challenge rcon <n>" from the server: the rcon command goes out */
void CL_ParseRconChallenge(void)
{
    char *s;

    if (Cmd_ArgcInline() != 3)
        return;
    s = Cmd_ArgvInline(1);
    if (!s || !*s || Q_strcasecmp("rcon", s))
        return;
    CL_SendRcon(&net_from, Q_atoi(Cmd_Argv(2)));
}

/* 027870: CL_SendCvarValue (esi = to, ecx = name) - the answer to a local cvar query: "name"="value" */
void CL_SendCvarValue(netadr_t *to, const char *name, const char *value)
{
    char buf[1024];

    if (value)
        Q_snprintf(buf, sizeof(buf), "%c%c%c%c\"%s\"=\"%s\"\n", 255, 255, 255, 255, name, value);
    else
        Q_snprintf(buf, sizeof(buf), "%c%c%c%c\"%s\"\n", 255, 255, 255, 255, name);
    NET_SendPacket(NS_CLIENT, Q_strlenInline(buf) + 1, buf, *to);
}

/* 027950: CL_ParseCvarQuery - a query from 127.0.0.1 for a connection value or a cvar's string */
void CL_ParseCvarQuery(void)
{
    char *s;
    cvar_t *var;

    if (net_from.type != 3 || net_from.ip[0] != 127 || net_from.ip[1] || net_from.ip[2] || net_from.ip[3] != 1)
        return;
    if (Cmd_ArgcInline() != 2)
        return;
    s = Cmd_Argv(1);
    if (!s || !*s)
        return;
    if (!Q_strcasecmp(s, "clientaddress"))
        CL_SendCvarValue(&net_from, s, va("%s", cls_trueaddress));
    else if (!Q_strcasecmp(s, "serveraddress"))
        CL_SendCvarValue(&net_from, s, va("%s", NET_AdrToString(cls_netchan_remote_address)));
    else if (!Q_strcasecmp(s, "wonid"))
        CL_SendCvarValue(&net_from, s, va("%u", cls_wonid));
    else if (!Q_strcasecmp(s, "userid"))
        CL_SendCvarValue(&net_from, s, va("%i", cls_userid));
    else if ((var = Cvar_FindVar(s)) != 0)
        CL_SendCvarValue(&net_from, s, va("%s", var->string));
    else
        CL_SendCvarValue(&net_from, s, "unknown variable");
}

/* 027AE0: CL_ConnectMulticast (esi = address) - joins a multicast (class D) address: disconnects, then waits for the
 * stream as if connecting */
void CL_ConnectMulticast(const char *address)
{
    if (!address)
        return;
    NET_StringToAdr(address, &cls_multicast_adr);
    cls_multicast_adr.type = 3;
    if (cls_multicast_adr.ip[0] < 0xE0 || cls_multicast_adr.ip[0] > 0xEF) {
        Con_Printf("%s is not a class D IP.\n", address);
        return;
    }
    if (cls_demoplayback)
        CL_StopPlayback();
    CL_Disconnect();
    Q_memset(cl_7492E0, 0, 256);
    Q_memset(cl_749B20, 0, 256);
    cls_7847C8 = 0;
    g_551F9C = 0;
    if (g_netThreaded[0] && g_netThreaded[1])
        pRtlEnterCriticalSection(g_netCritSec);
    NET_ClearLagData(g_netLagData);
    if (g_netThreaded[0] && g_netThreaded[1])
        pRtlLeaveCriticalSection(g_netCritSec);
    cls_connect_time = realtime;
    cls_signon = 0;
    cl_validsequence = 0;
    cls_demoplaystart = realtime;
    cls_state = 2;
    cls_demonum = -1;
    cl_771220 = -1;
    cls_demoplayframe = -1;
}

/* 027BF0: CL_Listen_f - "listen <IP>" */
void CL_Listen_f(void)
{
    char *s;

    if (Cmd_ArgcInline() < 2) {
        Con_Printf("usage: listen <IP>\n");
        return;
    }
    s = g_listenAddress;
    if (s) {
        cls_7847CC = 0;
        CL_ConnectMulticast(s);
    }
}

/* 027C30: CL_Commentator_f - "commentator [0|1]": the *hltv userinfo key (3 = commentator) */
void CL_Commentator_f(void)
{
    const char *s;

    if (Cmd_ArgcInline() < 2) {
        s = Info_ValueForKey(cls_userinfo, "*hltv");
        if (Q_strlenInline(s) && Q_atoi(s) == 3)
            Con_Printf("HLTV commentator mode enabled.\n");
        else
            Con_Printf("HLTV commentator mode disabled.\n");
        return;
    }
    switch (Q_atoi(g_listenAddress)) {
    case 0:
        Info_SetValueForStarKey(cls_userinfo, "*hltv", va("%i", 0), 256);
        break;
    case 1:
        Info_SetValueForStarKey(cls_userinfo, "*hltv", va("%i", 3), 256);
        break;
    }
}
