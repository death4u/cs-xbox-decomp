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
    Auth_ClearState(g_authState);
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
        cls_challenge = 0;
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

/* 0290D0: CL_Disconnect_f - "disconnect": also stops a local server */
void CL_Disconnect_f(void)
{
    CL_Disconnect();
    if (sv_active)
        Host_ShutdownServer(0);
}

/* 027CE0: CL_ConnectionlessPacket - a packet with the -1 header: its first token says what it is */
void CL_ConnectionlessPacket(void)
{
    char buf[260];
    byte reply[8];
    char *s, *args, *c0;
    byte c = 0;
    int n;

    msg_readcount = 0;
    msg_badread = 0;
    MSG_ReadLong();
    args = s = MSG_ReadStringLine();
    Cmd_TokenizeString(s);
    c0 = Cmd_ArgvInline(0);
    if (c0)
        c = *c0;
    if (!Q_strcasecmp("challenge", c0)) {
        CL_ParseRconChallenge();
        return;
    }
    if (!Q_strcasecmp("get", c0)) {
        CL_ParseCvarQuery();
        return;
    }
    if (c == 'B') {                       /* S2C_CONNECTION */
        CL_ParseConnectionAccepted();
        return;
    }
    if (c == 'G') {                       /* multicast challenge */
        if (cls_state != 2 || Cmd_ArgcInline() != 4)
            return;
        cls_challenge = Q_atoi(Cmd_Argv(1));
        cls_authprotocol = Q_atoi(Cmd_Argv(2));
        cls_785B9C = -1;
        if (cls_authprotocol == 0xFF)
            cls_authprotocol = 2;
        else if (cls_authprotocol != 2) {
            Con_Printf("Invalid multicast authentication type (%i).\n", cls_authprotocol);
            CL_Disconnect_f();
            return;
        }
        CL_ConnectMulticast(Cmd_Argv(3));
        return;
    }
    if (c == 'A') {                       /* S2C_CHALLENGE */
        if (cls_state != 2)
            return;
        if (Cmd_ArgcInline() != 3 && Cmd_ArgcInline() != 5)
            return;
        cls_challenge = Q_atoi(Cmd_Argv(1));
        cls_authprotocol = Q_atoi(Cmd_Argv(2));
        if (cls_authprotocol == 0xFF)
            cls_authprotocol = 2;
        cls_785B9C = -1;
        if (cls_authprotocol != 1) {
            CL_SendConnectPacket();
            return;
        }
        if (Cmd_ArgcInline() != 3)
            return;
        Auth_Init();
        if (g_authFailed) {
            Con_Printf("The server requires that you be validated through WON.net.\nCould not obtain WON authentication.\n");
            CL_Disconnect_f();
            return;
        }
        Auth_Begin(&net_from);
        return;
    }
    if (Auth_IsAuthPacket(c)) {
        Auth_HandlePacket(c);
        return;
    }
    switch (c) {
    case 'l':                             /* A2A_PRINT */
        msg_readcount = 0;
        msg_badread = 0;
        MSG_ReadLong();
        MSG_ReadByte();
        Con_Printf("%s\n", MSG_ReadString());
        return;
    case '8':                             /* S2C_BADPASSWORD */
        if (cls_state != 2)
            return;
        s++;
        if (!Q_strncasecmp("BADPASSWORD", s, Q_strlenInline("BADPASSWORD")))
            s += Q_strlenInline("BADPASSWORD");
        Con_Printf("%s", s);
        COM_ExplainDisconnection(0, "BADPASSWORD");
        Con_Printf("Invalid server password.\n");
        CL_Disconnect();
        Auth_ClearState(g_authState);
        return;
    case 'L':                             /* redirect */
        if (cls_state != 2)
            return;
        s++;
        Q_snprintf(buf, sizeof(buf), "connect %s\n", s);
        Cbuf_AddText(buf);
        Con_Printf("Redirecting connection to %s.\n", s);
        return;
    case '9':                             /* S2C_REJECT */
        if (!COM_CheckParm("-steam") && cls_state != 2)
            return;
        COM_ExplainDisconnection(1, s + 1);
        CL_Disconnect();
        if (!COM_CheckParm("-steam"))
            Auth_ClearState(g_authState);
        return;
    case 'i':                             /* A2A_PING: answer A2A_ACK */
        reply[0] = reply[1] = reply[2] = reply[3] = 0xFF;
        reply[4] = 'j';
        reply[5] = 0;
        NET_SendPacket(NS_CLIENT, 6, reply, net_from);
        return;
    case 'j':
    case 'D':
    case 'E':
    case 'f':
        NET_ServerBrowserPacket();
        return;
    case 'h':                             /* the master's MOTD */
        msg_readcount = 0;
        msg_badread = 0;
        MSG_ReadLong();
        MSG_ReadByte();
        CL_ParseMOTD();
        return;
    case 'y':                             /* the master's server list */
        msg_readcount = 0;
        msg_badread = 0;
        MSG_ReadLong();
        MSG_ReadByte();
        CL_ParseServerList();
        return;
    case 'N':
        CL_Packet_N();
        return;
    }
    if (!Q_strcasecmp("requests", c0)) {
        CL_ParseUserList();
        return;
    }
    n = CL_ClientDllConnectionless(args);
    if (!n)
        Con_Printf("Unknown command:\n%c\n", c);
}

/* 0282E0: CL_PrecacheResources - sounds, models, decal names and event scripts the server listed; 0 (and disconnected)
 * if a resource marked fatal is missing */
int CL_PrecacheResources(void)
{
    resource_t *p, *next;

    if (g_37A5B8 < 0)
        g_37A5B8 = 0;
    sprintf(g_progressText, "PROGRESS BAR: changed status text to %s\n", "#GameUI_PrecacheResources");
    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
    for (p = cl_resourcesonhand.pNext; p && p != &cl_resourcesonhand; p = next) {
        next = p->pNext;
        if (p->ucFlags & RES_PRECACHED)
            continue;
        switch (p->type) {
        case 0:                           /* t_sound */
            if (p->ucFlags & RES_WASMISSING) {
                cl_sound_precache[p->nIndex] = 0;
                break;
            }
            cl_sound_precache[p->nIndex] = S_PrecacheSound(p->szFileName);
            if (!cl_sound_precache[p->nIndex] && (p->ucFlags & RES_FATALIFMISSING)) {
                COM_ExplainDisconnection(1, "Cannot continue without sound %s, disconnecting.", p->szFileName);
                CL_Disconnect();
                return 0;
            }
            break;
        case 2:                           /* t_model */
            if (p->nIndex >= cl_nummodels) {
                cl_nummodels = p->nIndex + 1;
                if (cl_nummodels > 512)
                    cl_nummodels = 512;
            }
            if (p->szFileName[0] == '*')
                break;
            if (fs_lazy_precache.value != 0.0f && Q_strncasecmp("maps", p->szFileName, 4))
                cl_model_precache[p->nIndex] = Mod_FindName(p->szFileName, 1);
            else
                cl_model_precache[p->nIndex] = Mod_LoadModel(Mod_FindName(p->szFileName, 1), 0, 1);
            if (!cl_model_precache[p->nIndex]) {
                if (p->ucFlags)
                    Con_Printf("Model %s not found and not available from server\n", p->szFileName);
                if (p->ucFlags & RES_FATALIFMISSING) {
                    COM_ExplainDisconnection(1, "Cannot continue without model %s, disconnecting.", p->szFileName);
                    CL_Disconnect();
                    return 0;
                }
            }
            if (!Q_strcasecmp("models/player.mdl", p->szFileName))
                cl_playermodel = p->nIndex;
            break;
        case 3:                           /* t_decal */
            if (!(p->ucFlags & RES_CUSTOM))
                Draw_DecalSetName(p->nIndex, p->szFileName);
            break;
        case 5:                           /* t_eventscript: the scripts are not loaded on the Xbox */
            cl_event_precache[p->nIndex].filename = CopyString(p->szFileName);
            cl_event_precache[p->nIndex].pszScript = 0;
            if (!cl_event_precache[p->nIndex].pszScript)
                cl_event_precache[p->nIndex].pszScript = "// Hi :+)\n\r";
            break;
        }
        p->ucFlags |= RES_PRECACHED;
    }
    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
    return 1;
}

/* 028550: CL_MoveToOnHandList (eax = p) */
void CL_MoveToOnHandList(resource_t *p)
{
    if (!p)
        return;
    CL_RemoveFromResourceList(p);
    CL_AddToResourceList(p, &cl_resourcesonhand);
}

/* 028570: CL_AddCustomization (esi = p) - a player's custom decal (from the hpak) unless one with the same MD5 is
 * already in the player's list */
void CL_AddCustomization(resource_t *p)
{
    customization_t *c;
    int i;

    for (c = ((customization_t *)(cl_players + p->playernum * PLAYERINFO_SIZE))->pNext; c; c = c->pNext) {
        for (i = 16; c->resource.rgucMD5_hash[i - 1] == p->rgucMD5_hash[i - 1];)
            if (!--i)
                return;
    }
    if (!COM_CreateCustomization((customization_t *)(cl_players + p->playernum * PLAYERINFO_SIZE), p, p->playernum, 1, 0, 0))
        Con_Printf("Unable to create custom decal for player %i\n", p->playernum);
}

/* 028D00: CL_ClearEventPrecache - frees the event names (from index 1 up to the first unused entry) */
void CL_ClearEventPrecache(void)
{
    event_t *ev;

    for (ev = &cl_event_precache[1]; ev < &cl_event_precache[256]; ev++) {
        if (!ev->pszScript)
            break;
        free((void *)ev->filename);
        memset(ev, 0, sizeof(*ev));
    }
}

/* 028D50: CL_ClearClientState - frees the frames' entity states, both resource lists and the customizations, then
 * clears cl */
void CL_ClearClientState(void)
{
    resource_t *p, *next;
    packet_entities_t *pack;
    int i;

    for (i = 0; i < cl_update_backup; i++) {
        pack = (packet_entities_t *)(FRAME(i) + FRAME_PACKET_ENTITIES);
        if (pack->entities)
            free(pack->entities);
        pack->entities = 0;
        pack->num_entities = 0;
    }
    for (p = cl_resourcesneeded.pNext; p && p != &cl_resourcesneeded; p = next) {
        next = p->pNext;
        CL_RemoveFromResourceList(p);
        free(p);
    }
    cl_resourcesneeded.pPrev = &cl_resourcesneeded;
    cl_resourcesneeded.pNext = &cl_resourcesneeded;
    for (p = cl_resourcesonhand.pNext; p && p != &cl_resourcesonhand; p = next) {
        next = p->pNext;
        CL_RemoveFromResourceList(p);
        free(p);
    }
    cl_resourcesonhand.pPrev = &cl_resourcesonhand;
    cl_resourcesonhand.pNext = &cl_resourcesonhand;
    for (i = 0; i < CL_MAXPLAYERS; i++)
        COM_ClearCustomizationList((customization_t *)(cl_players + i * PLAYERINFO_SIZE), 0);
    CL_ClearEventPrecache();
    memset(cl_state, 0, sizeof(cl_state));
    cl_resourcesonhand.pPrev = &cl_resourcesonhand;
    cl_resourcesonhand.pNext = &cl_resourcesonhand;
    cl_resourcesneeded.pPrev = &cl_resourcesneeded;
    cl_resourcesneeded.pNext = &cl_resourcesneeded;
}

/* 028E60: CL_ClearState - before a new map: client state, the netchan's message, efrags, dlights, lightstyles */
void CL_ClearState(void)
{
    int i;

    if (!sv_active)
        Host_ClearMemory();
    CL_ClearClientState();
    cls_netchan_message.flags &= ~2;
    cls_netchan_message.cursize = 0;
    if (cls_785BA0)
        free(cls_785BA0);
    memset(cl_efrags, 0, sizeof(cl_efrags));
    memset(cl_dlights, 0, sizeof(cl_dlights));
    memset(cl_lightstyles, 0, sizeof(cl_lightstyles));
    cls_785BA0 = 0;
    cls_785BA4 = 0;
    memset(cl_7863E0, 0, sizeof(cl_7863E0));
    CL_TempEntInit();
    cl_free_efrags = cl_efrags;
    for (i = 0; i < 639; i++)
        cl_free_efrags[i].entnext = &cl_free_efrags[i + 1];
    cl_free_efrags[639].entnext = 0;
}

/* 0290F0: CL_ClearFrames - frees the frames' entity states and clears the frames */
void CL_ClearFrames(void)
{
    packet_entities_t *pack;
    int i;

    for (i = 0; i < cl_update_backup; i++) {
        pack = (packet_entities_t *)(FRAME(i) + FRAME_PACKET_ENTITIES);
        if (pack->entities)
            free(pack->entities);
        pack->entities = 0;
    }
    if (cl_update_backup * FRAME_SIZE > 0)
        memset(cl_frames, 0, cl_update_backup * FRAME_SIZE);
}

/* 029170: CL_Retry_f - "retry": connects (or listens, for a multicast) to the last server again */
void CL_Retry_f(void)
{
    char buf[260];

    if (!cls_servername[0]) {
        Con_Printf("Can't retry, no previous connection\n");
        return;
    }
    if (cls_td_unk[0])
        Q_snprintf(buf, sizeof(buf), "listen %s\n", cls_servername);
    else
        Q_snprintf(buf, sizeof(buf), "connect %s\n", cls_servername);
    Cbuf_AddText(buf);
    Con_Printf("Commencing connection retry to %s\n", cls_servername);
}

/* 029220: CL_GetCDKeyHash (untested: it hashes 64 bytes of uninitialized stack, the Xbox has no CD key to put there) -
 * the MD5 of the key buffer as hex */
char *CL_GetCDKeyHash(void)
{
    MD5Context_t ctx;
    byte digest[16];
    char key[65];

    key[64] = 0;
    Q_memset(&ctx, 0, sizeof(ctx));
    Q_memset(digest, 0, sizeof(digest));
    ctx.buf[0] = 0x67452301;              /* MD5Init */
    ctx.buf[1] = 0xEFCDAB89;
    ctx.buf[2] = 0x98BADCFE;
    ctx.buf[3] = 0x10325476;
    ctx.bits[0] = 0;
    ctx.bits[1] = 0;
    MD5Update(&ctx, (byte *)key, 64);
    MD5Final(digest, &ctx);
    Q_memset(cl_hashedcdkey, 0, sizeof(cl_hashedcdkey));
    Q_strncpyInline(cl_hashedcdkey, MD5_Print(digest), 255);
    cl_hashedcdkey[255] = 0;
    return cl_hashedcdkey;
}

/* 029F20: CL_SignonReply - the next signon step: 1 asks for the entities, 2 tells the file systems and the sound
 * which map is up */
void CL_SignonReply(void)
{
    char mapname[256];
    int len;

    switch (cls_signon) {
    case 1:
        MSG_WriteByteInline(&cls_netchan_message, clc_stringcmd);
        MSG_WriteString(&cls_netchan_message, "sendents");
        break;
    case 2:
        host_6CE278 = 0;
        host_6CE240 = 0;
        host_6CE288 = 0;
        sscanf(cl_levelname, "maps/%s.bsp", mapname);
        len = Q_strlenInline(mapname);
        if (len > 4 && Q_memeqInline(mapname + len - 4, ".bsp", 5))
            mapname[len - 4] = 0;
        if (COM_CheckParm("-steam"))
            ((fs_voidfn_t)((void *const *)g_pFileSystem->vtbl)[0xA0 / 4])(g_pFileSystem);
        ((fs_strfn_t)((void *const *)g_pFileSystem->vtbl)[0x9C / 4])(g_pFileSystem, mapname);
        ((xobj_voidfn_t)g_pFileSystemXboxObj->vtbl[3])(g_pFileSystemXboxObj);
        S_LoadMapAmbience(mapname);
        break;
    }
}

#ifdef DECOMP_TEST
/* tests of other modules map the name CL_Disconnect to the original (globals_w5.ld) */
#undef CL_Disconnect
#define CL_Disconnect w15c_CL_Disconnect
#endif
/* 028F20: CL_Disconnect - leaves the server (tells it three times) or stops the demo, and clears the client state */
void CL_Disconnect(void)
{
    byte buf[16];
    int wasconnected = 1;

    cls_connect_time = -99999.0;
    cls_7847C8 = 0;
    S_StopAllSounds(g_553ED8);
    if (cls_demoplayback)
        CL_StopPlayback();
    else if (cls_state == 5 || cls_state == 3 || cls_state == 4 || cls_state == 2) {
        if (cls_demorecording)
            CL_Stop_f();
        FS_ExitGame();
        if (!cls_td_unk[0] && cls_netchan_remote_address.type) {
            buf[0] = clc_stringcmd;
            Q_strcpyInline((char *)buf + 1, "dropclient\n");
            Netchan_Transmit(cls_netchan, 13, buf);
            Netchan_Transmit(cls_netchan, 13, buf);
            Netchan_Transmit(cls_netchan, 13, buf);
        }
        cls_state = 1;
        if (sv_active)
            Host_ShutdownServer(0);
    } else if (cls_state == 1)
        wasconnected = 0;
    cls_timedemo = 0;
    cls_demoplayback = 0;
    cls_signon = 0;
    CL_ClearState();                      /* (the original passes 1, unused) */
    Netchan_Clear(cls_netchan);
    if (cl_entities) {
        free(cl_entities);
        cl_entities = 0;
    }
    if (cl_551EF4) {
        free(cl_551EF4);
        cl_551EF4 = 0;
    }
    cl_551EF0 = 0;
    Auth_ClearState(g_authState);
    g_3776DC = -1.0f;
    g_377D00 = 1.0f;
    if (wasconnected)
        CL_OnDisconnect();
}
