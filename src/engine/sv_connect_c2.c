/* sv_connect_c2.c - connections (GoldSrc sv_main.c): the client commands new / sendres / spawn, connectionless packets (challenge,
 * connect, info queries, rcon), bans, received packets and timeouts.  098200-09C900. */
#include "server_c2.h"
#define PROTOCOL_VERSION 46
GLOBAL(int, cls_state);                     /* 7812E0 */
GLOBAL(int, cls_demoplayback);              /* 785458 */
GLOBAL(cvar_t, sv_minupdaterate);           /* 379650 */
GLOBAL(cvar_t, sv_maxupdaterate);           /* 37963C */
GLOBAL(cvar_t, sv_minrate);                 /* 379678 */
GLOBAL(cvar_t, sv_maxrate);                 /* 37968C */
GLOBAL(cvar_t, sv_filterban);               /* 379664 */
GLOBAL(cvar_t, sv_contact);                 /* 379628 */
GLOBAL(cvar_t, sv_lan);                     /* 3797B8 */
GLOBAL(cvar_t, sv_password);                /* 3797A4 */
GLOBAL(cvar_t, sv_proxies);                 /* 3797E0 */
GLOBAL(cvar_t, sv_timeout);                 /* 379768 */
GLOBAL(cvar_t, sv_logrelay);                /* 3796A0 */
GLOBAL(cvar_t, sv_visiblemaxplayers);       /* 37995C */
GLOBAL(cvar_t, rcon_password);              /* 379600 */
GLOBAL(int, g_authFailed);                  /* 551FCC */
GLOBAL(int, noip);                          /* 551E1C */
GLOBAL(int, g_userid);                      /* 3791E8 */
GLOBAL(int, g_bSecureServer);               /* 636DC8 */

/* the authentication handshakes in progress (one per address) */
typedef struct { int inuse; netadr_t adr; byte _x18[0x20]; } auth_session_t;
_Static_assert(sizeof(auth_session_t) == 0x38, "auth_session_t");
GLOBAL(auth_session_t, g_authSessions[128]);    /* 5E13E0 */
int Auth_FindSession(int type, const netadr_t *adr);        /* 0B69F0: -1: none */
void Auth_ClearState(void *p);              /* 0B6ED0 (ebx) */
void Auth_Init(void);                       /* 03FF60 */
int Auth_IsAuthPacket(char c);              /* 0B68C0 (al) */
void Auth_ServerPacket(int c);              /* 0B6B90 */
int Auth_CheckCertificate(const void *certificate, const netadr_t *adr, int *pUserid);  /* 0B68E0 (edx, ecx) */
void CL_Packet_N(void);                     /* 0B2890 */
void SV_ExecuteClientMessage(client_t *cl); /* 0ABEC0 (esi) */
int SV_CompareUserID(const USERID_t *id1, const USERID_t *id2);     /* 0A29B0 (ecx, edx) */
void SV_ClearResourceLists(client_t *cl);   /* 0A7760 (esi) */
void SV_MoveToOnHandList(resource_t *pResource);            /* 0A7AE0 (eax) */
int COM_CreateCustomization(customization_t *pListHead, resource_t *pResource, int playernumber, int flags, customization_t **ppCustom, int *nLumps);
void COM_HexConvert(const char *pszInput, int nInputLength, byte *pOutput);     /* 03DE60 (ebx, edi, eax) */
void COM_UnMunge2(byte *data, int len, int seq);            /* 040330 (eax = len) */
void HPAK_AddToQueue(const char *pakname, resource_t *pResource, void *pData, void *fpSource);      /* 059500 (eax) */
int Host_IsServerLan(void);                 /* 05CF10 */
byte GameSession_SetUserIdByAddress(int userId, byte a, byte b, byte c, byte d);    /* 0EF8D0 */
int IsIdleKickExempt(const char *playerName);               /* 0EFD80 */
void *GameSession_WaitForAddress(void);     /* 0E9120: the console's XNADDR */
int RandomLong(int low, int high);          /* 07AB40 */

/* 098200: SV_New_f: "new": the client starts to connect; sends the server info */
void SV_New_f(void)
{
    byte data[0x10000];
    char szRejectReason[128], szAddress[256], szName[64];
    sizebuf_t msg;
    client_t *client;
    edict_t *ent;
    UserMsg *pMsg;
    int i;
    memset(&msg, 0, sizeof(msg));
    msg.buffername = "New Connection";
    msg.data = data;
    msg.maxsize = sizeof(data);
    msg.cursize = 0;
    if (cmd_source == src_command) return;
    if (host_client->spawned && !host_client->active) return;
    ent = host_client->edict;
    host_client->connected = 1;
    host_client->connection_started = realtime;
    SZ_Clear_inl(&host_client->netchan.message);
    SZ_Clear_inl(&host_client->datagram);
    Netchan_Clear(&host_client->netchan);
    SV_SendServerinfo(&msg, host_client);
    if (sv_gpUserMsgs) {
        pMsg = sv_gpNewUserMsgs;
        sv_gpNewUserMsgs = sv_gpUserMsgs;
        SV_SendUserReg(&msg);
        sv_gpNewUserMsgs = pMsg;
    }
    host_client->hasusrmsgs = 1;
    if ((host_client->active || host_client->spawned) && host_client->edict) gEntityInterface.pfnClientDisconnect(host_client->edict);
    _snprintf(szName, sizeof(szName), "%s", host_client->name);
    _snprintf(szAddress, sizeof(szAddress), "%s", NET_AdrToString(host_client->netchan.remote_address));
    _snprintf(szRejectReason, sizeof(szRejectReason), "Connection rejected by game\n");
    if (!gEntityInterface.pfnClientConnect(ent, szName, szAddress, szRejectReason)) {
        MSG_WriteByte(&host_client->netchan.message, svc_stufftext);
        MSG_WriteString(&host_client->netchan.message, va("echo %s\n", szRejectReason));
        SV_DropClient(host_client, 0, "Server refused connection because:  %s", szRejectReason);
        return;
    }
    MSG_WriteByte(&msg, svc_stufftext);
    MSG_WriteString(&msg, va("fullserverinfo \"%s\"\n", serverinfo));
    for (i = 0, client = svs.clients; i < svs.maxclients; i++, client++)
        if (client == host_client || CLIENT_IN_USE(client)) SV_FullClientUpdate(client, &msg);
    Netchan_CreateFragments(&host_client->netchan, &msg);
    Netchan_FragSend(&host_client->netchan);
}

/* 098520: SV_SendRes_f: "sendres" */
void SV_SendRes_f(void)
{
    byte data[0x10000];
    sizebuf_t msg;
    memset(&msg, 0, sizeof(msg));
    msg.data = data;
    msg.buffername = "SendResources";
    msg.maxsize = sizeof(data);
    msg.cursize = 0;
    if (cmd_source == src_command) return;
    if (host_client->spawned && !host_client->active) return;
    SV_SendResources(&msg);
    Netchan_CreateFragments(&host_client->netchan, &msg);
    Netchan_FragSend(&host_client->netchan);
}

/* 098610: SV_Spawn_f: "spawn <spawncount> <crc of the map>" */
void SV_Spawn_f(void)
{
    byte data[0x10000];
    sizebuf_t msg;
    memset(&msg, 0, sizeof(msg));
    msg.buffername = "Spawning";
    msg.data = data;
    msg.cursize = 0;
    msg.maxsize = sizeof(data);
    if (Cmd_Argc_inl() != 3) {
        Con_Printf("spawn is not valid\n");
        return;
    }
    host_client->crcValue = atol(Cmd_Argv_inl(2));
    COM_UnMunge2((byte *)&host_client->crcValue, sizeof(host_client->crcValue), (-1 - svs.spawncount) & 0xFF);
    if (cmd_source == src_command) {
        Con_Printf("spawn is not valid from the console\n");
        return;
    }
    if (!cls_demoplayback && Q_atoi(Engine_CmdArgv(1)) != svs.spawncount) {
        SV_New_f();                         /* the level has changed */
        return;
    }
    SZ_Write(&msg, sv.signon.data, sv.signon.cursize);
    SV_WriteSpawn(&msg);
    Netchan_CreateFragments(&host_client->netchan, &msg);
    Netchan_FragSend(&host_client->netchan);
}

/* 098800: SV_CheckUpdateRate: seconds between two messages, limited by the cvars */
void SV_CheckUpdateRate(double_a8 *rate)
{
    if (*rate == 0.0) {
        *rate = 0.05;
        return;
    }
    if (sv_maxupdaterate.value <= 0.001f && sv_maxupdaterate.value != 0.0) Cvar_Set_inl("sv_maxupdaterate", "30.0");
    if (sv_minupdaterate.value <= 0.001f && sv_minupdaterate.value != 0.0) Cvar_Set_inl("sv_minupdaterate", "1.0");
    if (sv_maxupdaterate.value != 0.0) {
        xreal interval = 1.0 / (xreal)sv_maxupdaterate.value;
        if (interval > *rate) *rate = interval;
    }
    if (sv_minupdaterate.value != 0.0) {
        xreal interval = 1.0 / (xreal)sv_minupdaterate.value;
        if (interval < *rate) *rate = interval;
    }
}

/* an out-of-band packet of one letter and a text */
static inline void SV_SendReject(const netadr_t *adr, char type, const char *text)
{
    SZ_Clear_inl(&net_message);
    MSG_WriteLong(&net_message, -1);
    MSG_WriteByte(&net_message, type);
    MSG_WriteString(&net_message, text);
    NET_SendPacket(NS_SERVER, net_message.cursize, net_message.data, *adr);
    SZ_Clear_inl(&net_message);
}
static inline void SV_ForgetAuthSession(const netadr_t *adr)
{
    int i = Auth_FindSession(0, adr);
    if (i != -1) Auth_ClearState(&g_authSessions[i]);
}

/* 098910: SV_RejectConnection */
void SV_RejectConnection(const netadr_t *adr, const char *fmt, ...)
{
    char text[1024];
    __builtin_va_list argptr;
    __builtin_va_start(argptr, fmt);
    vsnprintf(text, sizeof(text), fmt, argptr);
    __builtin_va_end(argptr);
    SV_SendReject(adr, '9', text);
    SV_ForgetAuthSession(adr);
}

/* 098A40: SV_RejectConnectionForPassword */
void SV_RejectConnectionForPassword(const netadr_t *adr)
{
    SV_SendReject(adr, '8', "BADPASSWORD");
    SV_ForgetAuthSession(adr);
}

/* 098B20: SV_GetFragmentSize: Netchan's block size for a client */
int SV_GetFragmentSize(void *state)
{
    client_t *cl = state;
    int size;
    const char *val;
    if (cl->active && cl->spawned && cl->connected && cl->fully_connected) {
        val = Info_ValueForKey(cl->userinfo, "cl_dlmax");
        if (!Q_strlen(val)) return 128;
        size = Q_atoi(val);
        if (size < 64) return 64;
        if (size <= 1024) return size;
    }
    return 1024;
}

typedef struct { USERID_t userid; int _x18[2]; float banEndTime, banTime; } userfilter_t;
_Static_assert(sizeof(userfilter_t) == 0x28, "userfilter_t");
GLOBAL(userfilter_t, userfilters[]);        /* 639C00 */
GLOBAL(int, numuserfilters);                /* 551F38 */
typedef struct { unsigned int mask, compare; float banEndTime, banTime; } ipfilter_t;
GLOBAL(ipfilter_t, ipfilters[]);            /* 6391C0 */
GLOBAL(int, numipfilters);                  /* 6391A0 */

/* 098B90: SV_FilterUser: whether a player is banned (sv_filterban 0: the list holds those who may play) */
int SV_FilterUser(USERID_t *userid)
{
    int i, j;
    for (i = numuserfilters - 1; i >= 0; i--) {
        userfilter_t *filter = &userfilters[i];
        if (filter->banEndTime == 0.0f || filter->banEndTime > realtime) {
            if (SV_CompareUserID(userid, &filter->userid)) return Q_ftol(sv_filterban.value);
        } else {                            /* over */
            for (j = i + 1; j < numuserfilters; j++) userfilters[j - 1] = userfilters[j];
            numuserfilters--;
        }
    }
    return sv_filterban.value == 0.0f;
}

/* 098C60: SV_CheckProtocol */
int SV_CheckProtocol(const netadr_t *adr, int nProtocol)
{
    const char *contact;
    if (!adr) {
        Sys_Error("SV_CheckProtocol:  Null address\n");
        return 0;
    }
    if (nProtocol == PROTOCOL_VERSION) return 1;
    if (nProtocol > PROTOCOL_VERSION) {
        contact = sv_contact.string;
        if (strlen_(contact) <= 0) contact = "(no email address specified)";
        SV_RejectConnection(adr, "This server is using an older protocol ( %i ) than your client ( %i ).  If you believe this server is outdated, you can contact the server administrator at %s\n",
                            PROTOCOL_VERSION, nProtocol, contact);
    } else
        SV_RejectConnection(adr, "This server is using a newer protocol ( %i ) than your client ( %i ).  You should check for updates to your client\n",
                            PROTOCOL_VERSION, nProtocol);
    return 0;
}

/* 098CE0: SV_CheckIPRestrictions: (the PC game lets only near addresses join a LAN server; the result is not used here) */
int SV_CheckIPRestrictions(const netadr_t *adr)
{
    if (!adr) {
        Sys_Error("SV_CheckIPRestrictions:  Null address\n");
        return 0;
    }
    if (!COM_CheckParm("-steam") && (g_authFailed || sv_lan.value != 0.0f) && adr->type == NA_IP && !NET_CompareClassBAdr(*adr, net_local_adr))
        NET_IsReservedAdr(*adr);
    return 1;
}

static inline int SV_IsBanned(int wonid)
{
    USERID_t id;
    id.idtype = AUTH_IDTYPE_WON;
    id.m_SteamID = wonid;
    return SV_FilterUser(&id);
}

/* 098DD0: SV_FinishCertificateCheck */
int SV_FinishCertificateCheck(const netadr_t *adr, int nAuthProtocol, const char *szRawCertificate, int clientUserid)
{
    int nReturnedId = -1;
    if (nAuthProtocol == 2) return 1;
    if (!Auth_CheckCertificate(szRawCertificate, adr, &nReturnedId)) {
        SV_RejectConnection(adr, "Invalid authentication information.\n");
        return 0;
    }
    if (nReturnedId != clientUserid) {
        SV_RejectConnection(adr, "Invalid authentication userid.\n");
        return 0;
    }
    if (nReturnedId != -1 && SV_IsBanned(nReturnedId)) {
        SV_RejectConnection(adr, "You have been banned from this server.\n");
        return 0;
    }
    return 1;
}

/* 098E70: SV_CheckKeyInfo: the authentication part of a connect packet */
int SV_CheckKeyInfo(const netadr_t *adr, const char *protinfo, unsigned short *port, int *pAuthProtocol, int *pUserid, char *pszRawCertificate, char *cdkey)
{
    int nAuthProtocol = Q_atoi(Info_ValueForKey(protinfo, "prot"));
    const char *s, *key;
    if (nAuthProtocol <= 0 || nAuthProtocol > 3) {
        SV_RejectConnection(adr, "Invalid connection.\n");
        return 0;
    }
    s = Info_ValueForKey(protinfo, "unique");
    if (strlen_(s) <= 0) return 0;
    *pUserid = Q_atoi(s);
    if (*pUserid != -1 && SV_IsBanned(*pUserid)) {
        SV_RejectConnection(adr, "You have been banned from this server.\n");
        return 0;
    }
    s = Info_ValueForKey(protinfo, "raw");
    if (strlen_(s) <= 0 || (nAuthProtocol == 2 && Q_strlen(s) != 32)) {
        SV_RejectConnection(adr, "Invalid authentication certificate length.\n");
        return 0;
    }
    Q_strcpy(pszRawCertificate, s);
    if (nAuthProtocol == 2)
        key = s;
    else {
        key = Info_ValueForKey(protinfo, "cdkey");
        if (Q_strlen(key) != 32) {
            SV_RejectConnection(adr, "Invalid hashed CD key.\n");
            return 0;
        }
    }
    _snprintf(cdkey, 64, "%s", key);
    *port = Q_atoi("1000");
    *pAuthProtocol = nAuthProtocol;
    return 1;
}

/* 099000: SV_FindClientByWonID: the slot of a connected player; -1: none */
int SV_FindClientByWonID(int wonid)
{
    client_t *cl;
    int i;
    for (i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++)
        if (cl->connected && !cl->fakeclient && cl->network_userid.idtype == AUTH_IDTYPE_WON && cl->network_userid.m_SteamID == wonid) return i;
    return -1;
}

#define MAX_CLIENT_SLOTS 17
/* 099060: SV_CheckForDuplicateNames: gives a new player another name when somebody has it */
int SV_CheckForDuplicateNames(char *userinfo, qboolean bIsReconnecting, int nExcludeSlot)
{
    char newname[32], *val, *p;
    client_t *client;
    int i, dupc = 1, changed = 0;
    val = Info_ValueForKey(userinfo, "name");
    while (1) {
        for (i = 0, client = svs.clients; i < MAX_CLIENT_SLOTS; i++, client++) {
            if (bIsReconnecting && i == nExcludeSlot) continue;
            if (client->connected && !Q_strcasecmp(client->name, val)) break;
        }
        if (i >= MAX_CLIENT_SLOTS) return changed;
        p = val;
        if (val[0] == '(') {
            if (val[2] == ')') p = val + 3;
            else if (val[3] == ')') p = val + 4;
        }
        _snprintf(newname, sizeof(newname), "(%d)%-0.*s", dupc++, 28, p);
        Info_SetValueForKey_inl(userinfo, "name", newname, 256);
        val = Info_ValueForKey(userinfo, "name");
        changed = 1;
    }
}

/* 0991D0: SV_CheckUserInfo: password, name and proxy slots */
int SV_CheckUserInfo(const netadr_t *adr, char *userinfo, qboolean bIsReconnecting, int iReconnectSlot, char *name)
{
    char newname[32], *p;
    const char *s;
    int i, proxies;
    if (adr->type != NA_LOOPBACK && *sv_password.string && Q_strcasecmp("none", sv_password.string)
        && Q_strcmp(sv_password.string, Info_ValueForKey(userinfo, "password"))) {
        Con_Printf("%s:  password failed\n", NET_AdrToString(*adr));
        SV_RejectConnectionForPassword(adr);
        return 0;
    }
    Info_RemoveKey(userinfo, "password");
    s = Info_ValueForKey(userinfo, "name");
    if (s) Q_strncpy(newname, s, sizeof(newname));
    else strcpy_(newname, "unnamed");
    for (p = newname; *p; p++)
        if (*p == '%') *p = ' ';
    TrimSpace(newname, name);
    Info_SetValueForKey_inl(userinfo, "name", name, 256);
    if (SV_CheckForDuplicateNames(userinfo, bIsReconnecting, iReconnectSlot)) Q_strncpy(name, Info_ValueForKey(userinfo, "name"), 32);
    s = Info_ValueForKey(userinfo, "*hltv");
    if (s) {
        i = Q_atoi(s);
        if (i == 0) return 1;
        if (i == 3) {
            SV_RejectConnection(adr, "Please connect to HLTV master proxy.\n");
            return 0;
        }
        if (i != 1) {
            SV_RejectConnection(adr, "Unknown HLTV client type.\n");
            return 0;
        }
        SV_CountProxies(&proxies);
        if (proxies >= sv_proxies.value && !bIsReconnecting) {
            SV_RejectConnection(adr, "Proxy slots are full.\n");
            return 0;
        }
    }
    return 1;
}

/* 099470: SV_FindEmptySlot */
int SV_FindEmptySlot(const netadr_t *adr, int *pslot, client_t **ppClient)
{
    client_t *client;
    int slot;
    for (slot = 0, client = svs.clients; slot < svs.maxclients; slot++, client++) {
        if (CLIENT_IN_USE(client)) continue;
        *pslot = slot;
        *ppClient = client;
        return 1;
    }
    SV_RejectConnection(adr, "Server is full.\n");
    return 0;
}

typedef void (*connecthook_t)(int slot);
GLOBAL(connecthook_t, g_pfnConnectHook);    /* 43EB6C */
typedef void (*rconpackethook_t)(byte *data, int length);
GLOBAL(rconpackethook_t, g_pfnPstatHook);   /* 43EB74 */

/* 0994D0: SV_ConnectClient: "connect <protocol> <challenge> <authentication info> <user info>" */
void SV_ConnectClient(void)
{
    netadr_t adr = net_from;
    char szRawCertificate[512], userinfo[1024], hashedcdkey[64], name[32];
    client_t *client = 0;
    int nAuthProtocol = -1, nUserid = -1, nClientSlot = 0;
    unsigned short port;
    qboolean reconnect = 0;
    if (Cmd_Argc_inl() < 5) {
        SV_RejectConnection(&adr, "Insufficient connection info\n");
        return;
    }
    if (!SV_CheckProtocol(&adr, Q_atoi(Cmd_Argv_inl(1)))) return;
    Cmd_Argv_inl(2);                        /* sic: the challenge is not checked */
    if (!SV_CheckIPRestrictions(&adr)) return;
    memset(szRawCertificate, 0, sizeof(szRawCertificate));
    Q_strncpy(userinfo, Engine_CmdArgv(3), sizeof(userinfo));
    if (!SV_CheckKeyInfo(&adr, userinfo, &port, &nAuthProtocol, &nUserid, szRawCertificate, hashedcdkey)) return;
    Q_strncpy(userinfo, Engine_CmdArgv(4), sizeof(userinfo));
    if (!Host_IsServerLan() && nAuthProtocol != 2 && nUserid != -1 && nUserid != 0 && nAuthProtocol != 3) {
        nClientSlot = SV_FindClientByWonID(nUserid);
        if (nClientSlot != -1) {
            qboolean samename, sameadr;
            client = &svs.clients[nClientSlot];
            samename = Q_strcasecmp(client->name, Info_ValueForKey(userinfo, "name")) == 0;
            sameadr = NET_CompareAdr(adr, client->netchan.remote_address);
            if ((sv.active && cls_state && nClientSlot == 0) || (!samename && !sameadr)) {
                SV_RejectConnection(&adr, "CD key already in use.\n");
                return;
            }
            reconnect = 1;
        } else
            nClientSlot = port;             /* sic: only a reconnecting player's slot is used */
    } else {
        for (nClientSlot = 0; nClientSlot < svs.maxclients; nClientSlot++) {
            client = &svs.clients[nClientSlot];
            if (NET_CompareAdr(adr, client->netchan.remote_address)) {
                reconnect = 1;
                break;
            }
        }
    }
    if (!SV_CheckUserInfo(&adr, userinfo, reconnect, nClientSlot, name)) return;
    if (!SV_FinishCertificateCheck(&adr, nAuthProtocol, szRawCertificate, nUserid)) return;
    if (!reconnect) {
        if (!SV_FindEmptySlot(&adr, &nClientSlot, &client)) return;
    } else {
        if ((client->active || client->spawned) && client->edict) gEntityInterface.pfnClientDisconnect(client->edict);
        Con_Printf("%s:reconnect\n", NET_AdrToString(adr));
    }
    host_client = client;
    host_client->network_userid.idtype = AUTH_IDTYPE_WON;
    host_client->network_userid.m_SteamID = nUserid;
    SV_ClearResourceLists(host_client);
    SV_ClearFrames(&host_client->frames);
    host_client->frames = Mem_ZeroMalloc(SV_UPDATE_BACKUP * sizeof(client_frame_t));
    host_client->resourcesneeded.pPrev = &host_client->resourcesneeded;
    host_client->resourcesneeded.pNext = host_client->resourcesneeded.pPrev;
    host_client->resourcesonhand.pPrev = &host_client->resourcesonhand;
    host_client->resourcesonhand.pNext = host_client->resourcesonhand.pPrev;
    host_client->edict = EDICT_NUM(nClientSlot + 1);
    if (g_pfnConnectHook) g_pfnConnectHook(nClientSlot);
    Netchan_Setup(NS_SERVER, &host_client->netchan, adr, client - svs.clients, client, SV_GetFragmentSize);
    host_client->next_messageinterval = 0.05;
    host_client->next_messagetime = realtime + host_client->next_messageinterval;
    host_client->delta_sequence = -1;
    memset(&host_client->lastcmd, 0, sizeof(host_client->lastcmd));
    host_client->nextping = -1.0;
    if (host_client->netchan.remote_address.type != NA_LOOPBACK) NET_AdrToString(host_client->netchan.remote_address);
    Q_strncpy(host_client->hashedcdkey, hashedcdkey, 33);
    host_client->active = 0;
    host_client->spawned = 0;
    host_client->connected = 1;
    host_client->uploading = 0;
    host_client->fully_connected = 0;
    host_client->userid = g_userid++;
    GameSession_SetUserIdByAddress(host_client->userid, host_client->netchan.remote_address.ip[0], host_client->netchan.remote_address.ip[1],
                                   host_client->netchan.remote_address.ip[2], host_client->netchan.remote_address.ip[3]);
    {
        const char *address = NET_AdrToString(host_client->netchan.remote_address);
        Netchan_OutOfBandPrint(NS_SERVER, adr, "%c %s %i \"%s\"", 'B', SV_GetClientIDString(host_client), host_client->userid, address);
        address = NET_AdrToString(host_client->netchan.remote_address);
        Log_Printf("\"%s<%i><%s><>\" connected, address \"%s\"\n", name, host_client->userid, SV_GetClientIDString(host_client), address);
    }
    Q_strncpy(host_client->userinfo, userinfo, sizeof(host_client->userinfo));
    SV_ExtractFromUserinfo(host_client);
    host_client->datagram.flags = FSB_ALLOWOVERFLOW;
    host_client->datagram.data = host_client->datagram_buf;
    host_client->datagram.maxsize = sizeof(host_client->datagram_buf);
    host_client->datagram.buffername = host_client->name;
    host_client->sendinfo_time = 0;
}

/* 099D10: SVC_Ping: answers "j" */
void SVC_Ping(void)
{
    byte data[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 'j', 0 };
    NET_SendPacket(NS_SERVER, sizeof(data), data, net_from);
}

/* the numbers given to addresses that want to connect */
typedef struct { netadr_t adr; int challenge, time; } challenge_t;
#define MAX_CHALLENGES 1024
GLOBAL(challenge_t, g_rg_sv_challenges[MAX_CHALLENGES]);    /* 63B0C0 */
static inline int SV_NewChallenge(int i)
{
    int high = RandomLong(0, 0xFFFF);
    g_rg_sv_challenges[i].challenge = (high << 16) | RandomLong(0, 0xFFFF);
    g_rg_sv_challenges[i].adr = net_from;
    g_rg_sv_challenges[i].time = Q_ftol(realtime);
    return i;
}

/* 099D90: SVC_GetChallenge */
void SVC_GetChallenge(void)
{
    char data[1024];
    int i, oldest = 0, oldestTime = 0x7FFFFFFF, authprotocol;
    if (Cmd_Argc_inl() == 2) Cmd_Argv_inl(1);
    for (i = 0; i < MAX_CHALLENGES; i++) {
        if (NET_CompareBaseAdr_inl(&net_from, &g_rg_sv_challenges[i].adr)) break;
        if (g_rg_sv_challenges[i].time < oldestTime) {
            oldestTime = g_rg_sv_challenges[i].time;
            oldest = i;
        }
    }
    if (i == MAX_CHALLENGES) i = SV_NewChallenge(oldest);
    if (!sv.active || svs.maxclients < 2 || sv_lan.value != 0.0f) {
        g_authFailed = 1;
        authprotocol = 2;
    } else {
        Auth_Init();
        authprotocol = g_authFailed ? 2 : 1;
    }
    _snprintf(data, sizeof(data), "%c%c%c%c%c00000000 %u %i\n", 255, 255, 255, 255, 'A', g_rg_sv_challenges[i].challenge, authprotocol);
    NET_SendPacket(NS_SERVER, strlen_(data) + 1, data, net_from);
}

/* 09A150: SVC_ServiceChallenge: "challenge rcon" */
void SVC_ServiceChallenge(void)
{
    char data[128];
    const char *type;
    int i, oldest = 0, oldestTime = 0x7FFFFFFF;
    if (Cmd_Argc_inl() != 2) return;
    type = Cmd_Argv_inl(1);
    if (!type || !*type || Q_strcasecmp(type, "rcon")) return;
    for (i = 0; i < MAX_CHALLENGES; i++) {
        if (NET_CompareBaseAdr(net_from, g_rg_sv_challenges[i].adr)) break;
        if (g_rg_sv_challenges[i].time < oldestTime) {
            oldestTime = g_rg_sv_challenges[i].time;
            oldest = i;
        }
    }
    if (i == MAX_CHALLENGES) i = SV_NewChallenge(oldest);
    _snprintf(data, sizeof(data), "%c%c%c%cchallenge %s %u\n", 255, 255, 255, 255, type, g_rg_sv_challenges[i].challenge);
    NET_SendPacket(NS_SERVER, strlen_(data) + 1, data, net_from);
}

/* what liblist.gam says about the game */
typedef struct {
    int bIsMod;
    char szInfo[256], szDL[256], szHLVersion[32];
    int version, size, svonly, cldll;       /* 224 */
} modinfo_t;
CHECKOFF(modinfo_t, version, 0x224);
GLOBAL(modinfo_t, gmodinfo);                /* 5EF280 */

/* 09A3A0: SV_GetModInfo */
int SV_GetModInfo(char *pszInfo, char *pszDL, char *pszHLVersion, int *version, int *size, int *svonly, int *cldll)
{
    if (gmodinfo.bIsMod) {
        strcpy_(pszInfo, gmodinfo.szInfo);
        strcpy_(pszDL, gmodinfo.szDL);
        strcpy_(pszHLVersion, gmodinfo.szHLVersion);
        *version = gmodinfo.version;
        *size = gmodinfo.size;
        *svonly = gmodinfo.svonly;
        *cldll = gmodinfo.cldll;
    } else {
        *pszInfo = 0;
        *pszDL = 0;
        *pszHLVersion = 0;
        *version = 1;
        *size = 0;
        *svonly = 1;
        *cldll = 0;
    }
    return gmodinfo.bIsMod;
}

GLOBAL(byte, g_SessionKeyId[16]);           /* 5542F0: XNKID (8 bytes), then the first half of the XNKEY */
/* the console session as strings.  sic: raw bytes, so they end at the first 0, and the byte after the data is not set;
 * the "key" is read from the address of the key id */
typedef struct { byte data[40]; } session_text_t;
static inline char *SV_SessionText(session_text_t *t, const void *data, int size)
{
    memcpy(t->data, data, size);
    t->data[size + 1] = 0;
    return (char *)t->data;
}
static inline qboolean SV_HasPassword(void) { return strlen_(sv_password.string) > 0 && Q_strcasecmp("none", sv_password.string); }

/* 09A480: SVC_InfoString: all about the server as an info string */
void SVC_InfoString(void)
{
    enum { MAX_INFO = 2048 };
    byte data[1400];
    char info[MAX_INFO], address[256], gamedir[260], os[2];
    session_text_t text;
    sizebuf_t buf;
    client_t *client;
    int i, max, count = 0, proxy = 0;
    qboolean password;
    buf.data = data;
    buf.buffername = "SVC_InfoString";
    buf.maxsize = sizeof(data);
    buf.cursize = 0;
    buf.flags = FSB_ALLOWOVERFLOW;
    if (noip || !sv.active || svs.maxclients <= 1) return;
    for (i = 0, client = svs.clients; i < svs.maxclients; i++, client++) {
        if (!CLIENT_IN_USE(client)) continue;
        if (client->proxy) proxy++;
        count++;
    }
    address[0] = 0;
    Q_strncpy(address, NET_AdrToString(net_local_adr), sizeof(address));
    password = *sv_password.string && Q_strcasecmp("none", sv_password.string);
    strcpy_(os, "w");
    info[0] = 0;
    Info_SetValueForStarKey(info, "protocol", va("%i", PROTOCOL_VERSION), MAX_INFO);
    Info_SetValueForStarKey(info, "address", address, MAX_INFO);
    Info_SetValueForStarKey(info, "players", va("%i", count), MAX_INFO);
    if (proxy >= 0) Info_SetValueForStarKey(info, "proxytarget", va("%i", proxy), MAX_INFO);
    Info_SetValueForStarKey(info, "lan", va("%i", Host_IsServerLan() != 0), MAX_INFO);
    max = Q_ftol(sv_visiblemaxplayers.value);
    if (max < 0) max = svs.maxclients;
    Info_SetValueForStarKey(info, "max", va("%i", max), MAX_INFO);
    COM_FileBase(com_gamedir, gamedir);
    Info_SetValueForStarKey(info, "gamedir", gamedir, MAX_INFO);
    Info_SetValueForStarKey(info, "description", gEntityInterface.pfnGetGameDescription(), MAX_INFO);
    Info_SetValueForKey_inl(info, "hostname", Cvar_VariableString_inl("hostname"), MAX_INFO);
    Info_SetValueForStarKey(info, "map", sv.name, MAX_INFO);
    Info_SetValueForStarKey(info, "type", cls_state ? "l" : "d", MAX_INFO);
    Info_SetValueForKey_inl(info, "password", va("%i", password), MAX_INFO);
    Info_SetValueForStarKey(info, "os", os, MAX_INFO);
    Info_SetValueForStarKey(info, "secure", g_bSecureServer ? "1" : "0", MAX_INFO);
    Info_SetValueForStarKey(info, "xbox_key_id", SV_SessionText(&text, g_SessionKeyId, 8), MAX_INFO);
    Info_SetValueForStarKey(info, "xbox_key", SV_SessionText(&text, g_SessionKeyId, 16), MAX_INFO);
    Info_SetValueForStarKey(info, "xbox_host_address", SV_SessionText(&text, GameSession_WaitForAddress(), 36), MAX_INFO);
    if (gmodinfo.bIsMod) {
        Info_SetValueForStarKey(info, "mod", va("%i", 1), MAX_INFO);
        Info_SetValueForStarKey(info, "modversion", va("%i", gmodinfo.version), MAX_INFO);
        Info_SetValueForStarKey(info, "svonly", va("%i", gmodinfo.svonly), MAX_INFO);
        Info_SetValueForStarKey(info, "cldll", va("%i", gmodinfo.cldll), MAX_INFO);
    }
    MSG_WriteLong(&buf, -1);
    MSG_WriteString(&buf, "infostringresponse");
    MSG_WriteString(&buf, info);
    NET_SendPacket(NS_SERVER, buf.cursize, buf.data, net_from);
}

/* 09AA80: SVC_Info: "details" or "info" */
void SVC_Info(qboolean bDetailed)
{
    byte data[1400];
    char gd[260], szModURL_Info[512], szModURL_DL[512], szHLVersion[32];
    session_text_t text;
    int mod_version, mod_size, svonly, cldll;
    sizebuf_t buf;
    int i, count = 0;
    buf.data = data;
    buf.buffername = "SVC_Info";
    buf.maxsize = sizeof(data);
    buf.cursize = 0;
    buf.flags = FSB_ALLOWOVERFLOW;
    if (!sv.active || svs.maxclients <= 1) return;
    for (i = 0; i < svs.maxclients; i++)
        if (CLIENT_IN_USE(&svs.clients[i])) count++;
    MSG_WriteLong(&buf, -1);
    MSG_WriteByte(&buf, bDetailed ? 'm' : 'C');
    MSG_WriteString(&buf, noip ? "LOOPBACK" : NET_AdrToString(net_local_adr));
    MSG_WriteString(&buf, Cvar_VariableString_inl("hostname"));
    MSG_WriteString(&buf, sv.name);
    COM_FileBase(com_gamedir, gd);
    MSG_WriteString(&buf, gd);
    MSG_WriteString(&buf, gEntityInterface.pfnGetGameDescription());
    MSG_WriteByte(&buf, count);
    MSG_WriteByte(&buf, svs.maxclients);
    MSG_WriteByte(&buf, PROTOCOL_VERSION);
    if (bDetailed) {
        MSG_WriteByte(&buf, cls_state ? 'l' : 'd');
        MSG_WriteByte(&buf, 'w');
        MSG_WriteByte(&buf, SV_HasPassword() ? 1 : 0);
        MSG_WriteString(&buf, SV_SessionText(&text, g_SessionKeyId, 8));
        MSG_WriteString(&buf, SV_SessionText(&text, g_SessionKeyId, 16));
        MSG_WriteString(&buf, SV_SessionText(&text, GameSession_WaitForAddress(), 36));
        if (SV_GetModInfo(szModURL_Info, szModURL_DL, szHLVersion, &mod_version, &mod_size, &svonly, &cldll)) {
            MSG_WriteByte(&buf, 1);
            MSG_WriteString(&buf, szModURL_Info);
            MSG_WriteString(&buf, szModURL_DL);
            MSG_WriteString(&buf, "");
            MSG_WriteLong(&buf, mod_version);
            MSG_WriteLong(&buf, mod_size);
            MSG_WriteByte(&buf, svonly);
            MSG_WriteByte(&buf, cldll);
        } else
            MSG_WriteByte(&buf, 0);
        MSG_WriteByte(&buf, g_bSecureServer != 0);
    }
    NET_SendPacket(NS_SERVER, buf.cursize, buf.data, net_from);
}

/* 09AFB0: SVC_PlayerInfo */
void SVC_PlayerInfo(void)
{
    byte data[2048];
    sizebuf_t buf;
    client_t *client;
    int i, count = 0;
    buf.data = data;
    buf.buffername = "SVC_PlayerInfo";
    buf.maxsize = sizeof(data);
    buf.cursize = 0;
    buf.flags = FSB_ALLOWOVERFLOW;
    if (!sv.active || svs.maxclients <= 1) return;
    MSG_WriteLong(&buf, -1);
    MSG_WriteByte(&buf, 'D');
    for (i = 0; i < svs.maxclients; i++)
        if (svs.clients[i].active) count++;
    MSG_WriteByte(&buf, count);
    count = 0;
    for (i = 0, client = svs.clients; i < svs.maxclients; i++, client++) {
        if (!client->active) continue;
        count++;
        MSG_WriteByte(&buf, count);
        MSG_WriteString(&buf, client->name);
        MSG_WriteLong(&buf, Q_ftol(client->edict->v.frags));
        MSG_WriteFloat(&buf, realtime - client->netchan.connect_time);
    }
    NET_SendPacket(NS_SERVER, buf.cursize, buf.data, net_from);
}

/* 09B230: SVC_RuleInfo: the server cvars; of a protected one only whether it is set */
void SVC_RuleInfo(void)
{
    byte data[2048];
    sizebuf_t buf;
    cvar_t *var;
    int nNumRules = 0;
    buf.data = data;
    buf.buffername = "SVC_RuleInfo";
    buf.maxsize = sizeof(data);
    buf.cursize = 0;
    buf.flags = FSB_ALLOWOVERFLOW;
    if (!sv.active || svs.maxclients <= 1) return;
    for (var = cvar_vars; var; var = var->next)
        if (var->flags & FCVAR_SERVER) nNumRules++;
    if (nNumRules <= 0) return;
    MSG_WriteLong(&buf, -1);
    MSG_WriteByte(&buf, 'E');
    MSG_WriteShort(&buf, nNumRules);
    for (var = cvar_vars; var; var = var->next) {
        if (!(var->flags & FCVAR_SERVER)) continue;
        MSG_WriteString(&buf, var->name);
        if (var->flags & FCVAR_PROTECTED)
            MSG_WriteString(&buf, strlen_(var->string) > 0 && Q_strcasecmp("none", var->string) ? "1" : "0");
        else
            MSG_WriteString(&buf, var->string);
    }
    NET_SendPacket(NS_SERVER, buf.cursize, buf.data, net_from);
}

/* the master servers */
typedef struct master_s {
    int heartbeatwaiting;                   /* 00 */
    float heartbeatwaitingtime;
    int heartbeatchallenge;                 /* 08 */
    double last_heartbeat;                  /* 10 */
    netadr_t adr;                           /* 18 */
    struct master_s *next;                  /* 2C */
} master_t;
GLOBAL(master_t *, g_masterServers);        /* 551D80 */

/* 09B3C0: SVC_HeartbeatChallenge: a master server answers a heartbeat with a number */
void SVC_HeartbeatChallenge(void)
{
    master_t *p;
    for (p = g_masterServers; p; p = p->next)
        if (NET_CompareAdr_inl(&p->adr, &net_from)) break;
    if (!p) return;
    p->heartbeatwaiting = 0;
    p->heartbeatchallenge = MSG_ReadLong();
}

/* 09B480: SVC_GameDllQuery: gives an unknown packet to the game DLL */
int SVC_GameDllQuery(const char *s)
{
    struct { int header; byte data[2044]; } packet;
    int len, valid;
    if (!sv.active || svs.maxclients <= 1) return 0;
    memset(&packet, 0, sizeof(packet));
    len = sizeof(packet.data);
    valid = gEntityInterface.pfnConnectionlessPacket(&net_from, s, (char *)packet.data, &len);
    if (len && (unsigned int)len <= sizeof(packet.data)) {
        packet.header = -1;
        NET_SendPacket(NS_SERVER, len + 4, &packet, net_from);
    }
    return valid;
}

/* console output for a remote command or a client goes into a buffer */
enum { RD_NONE, RD_CLIENT, RD_PACKET };
GLOBAL(int, sv_redirected);                 /* 6391A4 */
GLOBAL(netadr_t, sv_redirectto);            /* 636DE0 */
GLOBAL(char, outputbuf[]);                  /* 637C20 */

/* 09B570: SV_FlushRedirect */
void SV_FlushRedirect(void)
{
    byte data[1425];
    sizebuf_t buf;
    if (sv_redirected == RD_PACKET) {
        buf.data = data;
        buf.buffername = "Redirected Text";
        buf.maxsize = sizeof(data);
        buf.cursize = 0;
        buf.flags = FSB_ALLOWOVERFLOW;
        MSG_WriteLong(&buf, -1);
        MSG_WriteByte(&buf, 'l');
        MSG_WriteString(&buf, outputbuf);
        MSG_WriteByte(&buf, 0);
        NET_SendPacket(NS_SERVER, buf.cursize, buf.data, sv_redirectto);
    } else if (sv_redirected == RD_CLIENT) {
        MSG_WriteByte(&host_client->netchan.message, svc_print);
        MSG_WriteString(&host_client->netchan.message, outputbuf);
    }
    outputbuf[0] = 0;
}

/* addresses that send wrong rcon passwords */
#define MAX_RCON_FAILURES 20
#define MAX_RCON_FAILURES_STORAGE 32
typedef struct {
    qboolean active, shouldreject;
    netadr_t adr;                           /* 08 */
    int num_failures;                       /* 1C */
    float last_update;
    float failure_times[MAX_RCON_FAILURES]; /* 24 */
} rcon_failure_t;
_Static_assert(sizeof(rcon_failure_t) == 0x74, "rcon_failure_t");
GLOBAL(rcon_failure_t, g_rgRconFailures[MAX_RCON_FAILURES_STORAGE]);        /* 4DF588 */
GLOBAL(cvar_t, sv_rcon_minfailures);        /* 37997C */
GLOBAL(cvar_t, sv_rcon_maxfailures);        /* 379990 */
GLOBAL(cvar_t, sv_rcon_minfailuretime);     /* 3799A4 */
GLOBAL(cvar_t, sv_rcon_banpenalty);         /* 3799B8 */

/* 09B6B0: SV_AddFailedRcon */
void SV_AddFailedRcon(const netadr_t *adr)
{
    float bestfound = -99999.0f, time;
    rcon_failure_t *r = g_rgRconFailures;
    int i, best = 0, failed = 0;
    qboolean found = 0;
    sv_rcon_minfailures.value = Q_ftol(sv_rcon_minfailures.value);
    sv_rcon_maxfailures.value = Q_ftol(sv_rcon_maxfailures.value);
    sv_rcon_minfailuretime.value = Q_ftol(sv_rcon_minfailuretime.value);
    if (sv_rcon_minfailures.value < 1.0f) Cvar_SetValue("sv_rcon_minfailures", 1.0f);
    if (sv_rcon_minfailures.value > 20.0f) Cvar_SetValue("sv_rcon_minfailures", 20.0f);
    if (sv_rcon_maxfailures.value < 1.0f) Cvar_SetValue("sv_rcon_maxfailures", 1.0f);
    if (sv_rcon_maxfailures.value > 20.0f) Cvar_SetValue("sv_rcon_maxfailures", 20.0f);
    if (sv_rcon_maxfailures.value < sv_rcon_minfailures.value) {
        float temp = sv_rcon_maxfailures.value;
        Cvar_SetValue("sv_rcon_maxfailures", sv_rcon_minfailures.value);
        Cvar_SetValue("sv_rcon_minfailures", temp);
    }
    if (sv_rcon_minfailuretime.value < 1.0f) Cvar_SetValue("sv_rcon_minfailuretime", 1.0f);
    for (i = 0; i < MAX_RCON_FAILURES_STORAGE; i++) {
        r = &g_rgRconFailures[i];
        if (!r->active) break;
        if (NET_CompareAdr(*adr, r->adr)) {
            found = 1;
            break;
        }
        if (realtime - r->last_update > bestfound) {    /* the one that was quiet for longest */
            bestfound = realtime - r->last_update;
            best = i;
        }
    }
    if (i >= MAX_RCON_FAILURES_STORAGE) r = &g_rgRconFailures[best];
    if (found && r->shouldreject) return;
    time = realtime;
    r->last_update = time;
    r->active = 1;
    r->shouldreject = 0;
    r->adr = *adr;
    if (!found) r->num_failures = 0;
    if (r->num_failures >= sv_rcon_maxfailures.value) {
        for (i = 1; i < sv_rcon_maxfailures.value; i++) r->failure_times[i - 1] = r->failure_times[i];
        r->num_failures--;
    }
    r->failure_times[r->num_failures] = time;
    r->num_failures++;
    for (i = 0; i < r->num_failures; i++)
        if (realtime - r->failure_times[i] < sv_rcon_minfailuretime.value) failed++;
    if (failed >= sv_rcon_minfailures.value) {
        Con_Printf("User %s will be banned for rcon hacking\n", NET_AdrToString(*adr));
        r->shouldreject = 1;
    }
}

/* 09B9F0: SV_CheckRconFailure */
qboolean SV_CheckRconFailure(const netadr_t *adr)
{
    int i;
    for (i = 0; i < MAX_RCON_FAILURES_STORAGE; i++)
        if (g_rgRconFailures[i].active && NET_CompareAdr(*adr, g_rgRconFailures[i].adr) && g_rgRconFailures[i].shouldreject) return 1;
    return 0;
}

/* 09BA70: SV_Rcon_Validate: 0: right password, 1: wrong, 3: banned */
int SV_Rcon_Validate(void)
{
    if (Cmd_Argc_inl() < 3 || strlen_(rcon_password.string) == 0) return 1;
    if (sv_rcon_banpenalty.value < 0.0f) Cvar_SetValue("sv_rcon_banpenalty", 0.0f);
    if (SV_CheckRconFailure(&net_from)) {
        Con_Printf("Banning %s for rcon hacking attempts\n", NET_AdrToString(net_from));
        Cbuf_AddText(va("addip %i %s\n", Q_ftol(sv_rcon_banpenalty.value), NET_BaseAdrToString(net_from)));
        return 3;
    }
    Engine_CmdArgv(1);                      /* sic: the challenge is not checked */
    if (Q_strcmp(Engine_CmdArgv(2), rcon_password.string)) {
        SV_AddFailedRcon(&net_from);
        return 1;
    }
    return 0;
}

/* 09BBC0: SV_Rcon: "rcon <challenge> <password> <command>" from another machine */
void SV_Rcon(const netadr_t *net_from_)
{
    char remaining[512], rcon_buff[1024];
    int invalid = SV_Rcon_Validate();
    int len = net_message.cursize - strlen_("rcon");
    char *data;
    if (len <= 0 || len >= (int)sizeof(remaining) - 1) return;
    memcpy(remaining, &net_message.data[strlen_("rcon")], len);
    remaining[len] = 0;
    if (invalid) {
        Con_Printf("Bad Rcon from %s:\n%s\n", NET_AdrToString(*net_from_), remaining);
        Log_Printf("Bad Rcon: \"%s\" from \"%s\"\n", remaining, NET_AdrToString(*net_from_));
    } else {
        Con_Printf("Rcon from %s:\n%s\n", NET_AdrToString(*net_from_), remaining);
        Log_Printf("Rcon: \"%s\" from \"%s\"\n", remaining, NET_AdrToString(*net_from_));
    }
    sv_redirectto = *net_from_;             /* SV_BeginRedirect */
    sv_redirected = RD_PACKET;
    outputbuf[0] = 0;
    if (invalid) {
        if (invalid != 2 && strlen_(rcon_password.string) == 0) Con_Printf("Bad rcon_password.\nNo password set for this server.\n");
        else Con_Printf("Bad rcon_password.\n");
    } else {
        data = eng_COM_Parse(eng_COM_Parse(eng_COM_Parse(remaining)));
        if (!data) {
            Con_Printf("Empty rcon\n");     /* sic: the redirection stays on */
            return;
        }
        Q_strncpy(rcon_buff, data, sizeof(rcon_buff));
        Cmd_ExecuteString(rcon_buff, src_command);
    }
    SV_FlushRedirect();                     /* SV_EndRedirect */
    sv_redirected = RD_NONE;
}

static inline void MSG_BeginReading_inl(void) { msg_readcount = 0; msg_badread = 0; }
static inline qboolean IsLetter(const char *c, char letter) { return c[0] == letter && (c[1] == 0 || c[1] == '\n'); }

/* 09BE50: SV_ConnectionlessPacket */
void SV_ConnectionlessPacket(void)
{
    char *args, *c;
    MSG_BeginReading_inl();
    MSG_ReadLong();                         /* skip the -1 */
    args = MSG_ReadStringLine();
    Cmd_TokenizeString(args);
    c = Cmd_Argv_inl(0);
    if (!strcmp_(c, "ping") || IsLetter(c, 'i')) SVC_Ping();
    else if (c[0] == 'l') {
        MSG_BeginReading_inl();
        MSG_ReadLong();
        MSG_ReadByte();
        Con_Printf("%s\n", MSG_ReadString());
    } else if (IsLetter(c, 'j')) Con_Printf("A2A_ACK from %s\n", NET_AdrToString(net_from));
    else if (IsLetter(c, 's')) SVC_HeartbeatChallenge();
    else if (IsLetter(c, 'K')) CL_Packet_N();
    else if (!Q_strcasecmp("log", c)) {
        if (sv_logrelay.value != 0.0f && args && Q_strlen(args) > 4) {
            const char *s = args + strlen_("log ");
            if (s && *s) Con_Printf("%s\n", s);
        }
    } else if (Auth_IsAuthPacket(c[0])) Auth_ServerPacket(c[0]);
    else if (!Q_strcmp(c, "getchallenge")) SVC_GetChallenge();
    else if (!Q_strcasecmp("challenge", c)) SVC_ServiceChallenge();
    else if (!Q_strcasecmp("info", c)) SVC_Info(0);
    else if (!Q_strcasecmp("details", c)) SVC_Info(1);
    else if (!Q_strcasecmp("infostring", c)) SVC_InfoString();
    else if (!Q_strcasecmp("players", c)) SVC_PlayerInfo();
    else if (!Q_strcasecmp("rules", c)) SVC_RuleInfo();
    else if (!Q_strcmp(c, "connect")) SV_ConnectClient();
    else if (!Q_strcmp(c, "pstat")) {
        if (g_pfnPstatHook) g_pfnPstatHook(net_message.data, net_message.cursize);
    } else if (!Q_strcmp(c, "rcon")) SV_Rcon(&net_from);
    else if (!SVC_GameDllQuery(args)) NET_AdrToString(net_from);        /* sic: bad connectionless packet, the message is gone */
}

/* 09C1E0: SV_CheckRate */
void SV_CheckRate(client_t *cl)
{
    if (sv_maxrate.value > 0.0f && sv_maxrate.value < cl->netchan.rate) cl->netchan.rate = sv_maxrate.value < 20000.0f ? sv_maxrate.value : 20000.0f;
    if (sv_minrate.value > 0.0f && sv_minrate.value > cl->netchan.rate) cl->netchan.rate = sv_minrate.value > 1000.0f ? sv_minrate.value : 1000.0f;
}

static inline int MD5_Equal(const byte *a, const byte *b)
{
    int i;
    for (i = 15; i >= 0; i--)
        if (a[i] != b[i]) return 0;
    return 1;
}
/* HPAK_AddLump(TRUE, pakname, ...), inlined: checks the MD5 of a customization and queues it for the .hpk file */
static inline void HPAK_AddLump_inl(const char *pakname, resource_t *pResource, void *pData)
{
    MD5Context_t ctx;
    byte md5[16];
    if (!pData) {
        Con_Printf("HPAK_AddLump called with invalid arguments:  no file handle\n");
        return;
    }
    if (pResource->nDownloadSize < 1024 || pResource->nDownloadSize > 0x20000) {
        Con_Printf("HPAK_AddLump called with bogus lump, size:  %i\n", pResource->nDownloadSize);
        return;
    }
    memset(&ctx, 0, sizeof(ctx));
    MD5Init(&ctx);
    MD5Update(&ctx, pData, pResource->nDownloadSize);
    MD5Final(md5, &ctx);
    if (!MD5_Equal(pResource->rgucMD5_hash, md5)) {
        Con_Printf("HPAK_AddLump called with bogus lump, md5 mismatch\n");
        Con_Printf("Purported:  %s\n", MD5_Print(pResource->rgucMD5_hash));
        Con_Printf("Actual   :  %s\n", MD5_Print(md5));
        Con_Printf("Ignoring lump addition\n");
        return;
    }
    HPAK_AddToQueue(pakname, pResource, pData, 0);
}
#define FCUST_ALL 7                         /* FCUST_FROMHPAK | FCUST_WIPEDATA | FCUST_IGNOREINIT */

/* 09C280: SV_ProcessFile: a client has uploaded its spray ("!MD5<32 hex digits>") */
void SV_ProcessFile(client_t *cl, const char *filename)
{
    customization_t *pList;
    resource_t *resource;
    byte md5[16];
    if (filename[0] != '!') {
        Con_Printf("Ignoring non-customization file upload of %s\n", filename);
        return;
    }
    COM_HexConvert(filename + 4, 32, md5);
    for (resource = cl->resourcesneeded.pNext; resource != &cl->resourcesneeded; resource = resource->pNext)
        if (MD5_Equal(resource->rgucMD5_hash, md5)) break;
    if (resource == &cl->resourcesneeded) {
        Con_Printf("SV_ProcessFile:  Unrequested decal\n");
        return;
    }
    if (resource->nDownloadSize != cl->netchan.tempbuffersize) {
        Con_Printf("SV_ProcessFile:  Downloaded %i bytes for purported %i byte file\n", cl->netchan.tempbuffersize, resource->nDownloadSize);
        return;
    }
    HPAK_AddLump_inl("custom.hpk", resource, cl->netchan.tempbuffer);
    resource->ucFlags &= ~RES_WASMISSING;
    SV_MoveToOnHandList(resource);
    for (pList = cl->customdata.pNext; pList; pList = pList->pNext)
        if (MD5_Equal(pList->resource.rgucMD5_hash, resource->rgucMD5_hash)) return;    /* has it already */
    if (!COM_CreateCustomization(&cl->customdata, resource, -1, FCUST_ALL, 0, 0)) Con_Printf("Error parsing custom decal from %s\n", cl->name);
}

/* 09C4D0: SV_FilterPacket: whether net_from is banned */
int SV_FilterPacket(void)
{
    unsigned int ip = *(unsigned int *)net_from.ip;
    int i, j;
    for (i = numipfilters - 1; i >= 0; i--) {
        ipfilter_t *f = &ipfilters[i];
        if (f->compare == 0xFFFFFFFF || f->banEndTime == 0.0f || f->banEndTime > realtime) {
            if ((ip & f->mask) == f->compare) return Q_ftol(sv_filterban.value);
        } else {
            for (j = i + 1; j < numipfilters; j++) ipfilters[j - 1] = ipfilters[j];
            numipfilters--;
        }
    }
    return sv_filterban.value == 0.0f;
}

/* 09C590: SV_SendBan */
void SV_SendBan(void)
{
    char szMessage[64];
    _snprintf(szMessage, sizeof(szMessage), "You have been banned from this server.\n");
    SV_SendReject(&net_from, 'l', szMessage);
}

/* 09C680: SV_ReadPackets */
void SV_ReadPackets(void)
{
    client_t *cl;
    int i, stream;
    while (NET_GetPacket(NS_SERVER)) {
        if (SV_FilterPacket()) {
            SV_SendBan();
            continue;
        }
        if (*(int *)net_message.data == -1) {
            SV_ConnectionlessPacket();
            continue;
        }
        for (i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++) {
            if (!CLIENT_IN_USE(cl) || !NET_CompareAdr_inl(&net_from, &cl->netchan.remote_address)) continue;
            if (Netchan_Process(&cl->netchan)) {
                if (svs.maxclients == 1) cl->send_message = 1;
                if (!cl->active || !cl->spawned || !cl->fully_connected) cl->send_message = 1;
                SV_ExecuteClientMessage(cl);
                gGlobalVariables.frametime = host_frametime;
            }
            for (stream = 0; stream < MAX_STREAMS; stream++)        /* Netchan_IncomingReady */
                if (cl->netchan.incomingready[stream]) break;
            if (stream < MAX_STREAMS) {
                if (Netchan_CopyNormalFragments(&cl->netchan)) {
                    MSG_BeginReading_inl();
                    SV_ExecuteClientMessage(cl);
                }
                if (Netchan_CopyFileFragments(&cl->netchan)) {
                    host_client = cl;
                    SV_ProcessFile(cl, cl->netchan.incomingfilename);
                }
            }
        }
    }
}

/* 09C860: SV_CheckTimeouts */
void SV_CheckTimeouts(void)
{
    float droptime = realtime - sv_timeout.value;
    client_t *cl;
    int i;
    for (i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++) {
        if (cl->fakeclient || IsIdleKickExempt(cl->name)) continue;
        if (CLIENT_IN_USE(cl) && cl->netchan.last_received < droptime) {
            SV_BroadcastPrintf("%s timed out\n", cl->name);
            SV_DropClient(cl, 0, "Timed out");
        }
    }
}
