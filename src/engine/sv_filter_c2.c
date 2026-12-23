/* sv_filter_c2.c: the ids of the players and the lists of banned ids and addresses (sv_main.c, sv_steam; decompiled from default.xbe) */
#include "sv_filter_c2.h"
GLOBAL(char, idstr[64]);                         /* 4E0408: SV_GetIDString */
GLOBAL(char, clientidstr[64]);                   /* 4E0470: SV_GetClientIDString */
GLOBAL(USERID_t, stringuserid);                  /* 4E04B8: SV_StringToUserID */
static inline float Cmd_ArgvFloat_inl(int arg) { return Q_atof(Cmd_Argv_inl(arg)); }

/* ---- ids */
/* 0A2A90: SV_GetIDString */
char *SV_GetIDString(USERID_t *id)
{
    idstr[0] = 0;
    if (!id) return idstr;
    switch (id->idtype) {
    case AUTH_IDTYPE_WON:
        sprintf(idstr, "%u", id->m_SteamID);
        break;
    case AUTH_IDTYPE_STEAM:
        if (!id->m_SteamID && !id->_padC && !id->m_SteamLocalUserID) {
            strcpy_(idstr, "STEAM_IDPENDING");
        } else {
            _snprintf(idstr, sizeof(idstr) - 1, "STEAM_%u:%I64u", id->m_SteamInstanceID, id->m_SteamLocalUserID);
            idstr[sizeof(idstr) - 1] = 0;
        }
        break;
    default:
        strcpy_(idstr, "UNKNOWN");
        break;
    }
    return idstr;
}

/* 0A2B90: SV_GetClientIDString */
char *SV_GetClientIDString(client_t *cl)
{
    USERID_t *id;
    clientidstr[0] = 0;
    if (!cl) return clientidstr;
    id = &cl->network_userid;
    switch (id->idtype) {
    case AUTH_IDTYPE_WON:
        sprintf(clientidstr, "%u", id->m_SteamID);
        break;
    case AUTH_IDTYPE_STEAM:
        if (cl->netchan.remote_address.type == NA_LOOPBACK) {
            _snprintf(clientidstr, sizeof(clientidstr) - 1, "STEAM_ID_LOOPBACK");
            clientidstr[sizeof(clientidstr) - 1] = 0;
        } else if (!id->m_SteamID && !id->_padC && !id->m_SteamLocalUserID) {
            strcpy_(clientidstr, "STEAM_ID_PENDING");
        } else {
            _snprintf(clientidstr, sizeof(clientidstr) - 1, "STEAM_%u:%I64u", id->m_SteamInstanceID, id->m_SteamLocalUserID);
            clientidstr[sizeof(clientidstr) - 1] = 0;
        }
        break;
    default:
        strcpy_(clientidstr, "UNKNOWN");
        break;
    }
    return clientidstr;
}

/* 0A29B0: SV_CompareUserID */
qboolean SV_CompareUserID(USERID_t *id1, USERID_t *id2)
{
    char szID1[64], szID2[64];
    if (!id1 || !id2 || id1->idtype != id2->idtype) return FALSE;
    switch (id1->idtype) {
    case AUTH_IDTYPE_WON: return id1->m_SteamID == id2->m_SteamID;
    case AUTH_IDTYPE_STEAM:
        strncpy(szID1, SV_GetIDString(id1), sizeof(szID1) - 1);
        szID1[sizeof(szID1) - 1] = 0;
        strncpy(szID2, SV_GetIDString(id2), sizeof(szID2) - 1);
        szID2[sizeof(szID2) - 1] = 0;
        return !stricmp(szID1, szID2);
    }
    return FALSE;
}

/* 0A0890: SV_StringToUserID */
USERID_t *SV_StringToUserID(const char *str)
{
    char szTemp[128];
    memset(&stringuserid, 0, sizeof(stringuserid));
    if (!str || !str[0]) return &stringuserid;
    if (Q_strncasecmp("STEAM_", str, 6)) {
        stringuserid.idtype = AUTH_IDTYPE_WON;
        stringuserid.m_SteamID = Q_atoi(str);
        return &stringuserid;
    }
    strncpy(szTemp, str + 6, sizeof(szTemp) - 1);
    szTemp[sizeof(szTemp) - 1] = 0;
    Cmd_TokenizeString(szTemp);
    stringuserid.idtype = AUTH_IDTYPE_STEAM;
    stringuserid.m_SteamInstanceID = atol(Engine_CmdArgv(0));
    stringuserid.m_SteamLocalUserID = _atoi64(Engine_CmdArgv(2));    /* 0 1 2 = "instance" ":" "number" */
    return &stringuserid;
}

/* the id of a connected player: "#userid" or the id itself */
#define CONNECTED(cl) (CLIENT_IN_USE(cl) && !(cl)->fakeclient)

/* 0A09D0: SV_BanId_f */
void SV_BanId_f(void)
{
    char idstring[64], szTime[256];
    const char *who;
    float banTime;
    qboolean bKick;
    USERID_t *id = NULL;
    int i;
    if (Cmd_Argc_inl() < 3 || Cmd_Argc_inl() > 6) {
        Con_Printf("Usage:  banid <minutes> <uniqueid or #userid> { kick }\n");
        Con_Printf("Use 0 minutes for permanent\n");
        return;
    }
    banTime = Cmd_ArgvFloat_inl(1);
    if (banTime < 0.01) banTime = 0;
    strncpy(idstring, Cmd_Argv_inl(2), sizeof(idstring) - 1);
    idstring[sizeof(idstring) - 1] = 0;
    bKick = Cmd_Argc_inl() >= 4 && !Q_strcasecmp("kick", Engine_CmdArgv(Cmd_Argc_inl() - 1));
    if (idstring[0] == '#') {
        int userid;
        if (strlen_(idstring) == 1) {            /* "# 5" */
            if (Cmd_Argc_inl() < 3) {
                Con_Printf("Insufficient arguments to banid\n");
                return;
            }
            userid = Q_atoi(Engine_CmdArgv(3));
        } else {
            userid = Q_atoi(&idstring[1]);
        }
        for (i = 0; i < svs.maxclients; i++)
            if (CONNECTED(&svs.clients[i]) && svs.clients[i].userid == userid) {
                id = &svs.clients[i].network_userid;
                break;
            }
        if (!id) {
            Con_Printf("SV_BanId_f:  Couldn't find #userid %u\n", userid);
            return;
        }
    } else {
        if (!Q_strncasecmp("STEAM_", idstring, 6)) {     /* the parser takes "STEAM_0:1" apart */
            _snprintf(idstring, sizeof(idstring) - 1, "%s:%s", Engine_CmdArgv(2), Engine_CmdArgv(4));
            idstring[sizeof(idstring) - 1] = 0;
        }
        for (i = 0; i < svs.maxclients; i++)
            if (CONNECTED(&svs.clients[i]) && !Q_strcasecmp(idstring, SV_GetClientIDString(&svs.clients[i]))) {
                id = &svs.clients[i].network_userid;
                break;
            }
        if (!id) id = SV_StringToUserID(idstring);
    }
    for (i = 0; i < numuserfilters; i++)
        if (SV_CompareUserID(&userfilters[i].userid, id)) break;
    if (i >= numuserfilters) {
        if (numuserfilters >= MAX_USERFILTERS) {
            Con_Printf("SV_BanId_f:  User filter list is full\n");
            return;
        }
        numuserfilters++;
    }
    userfilters[i].banTime = banTime;
    userfilters[i].banEndTime = banTime == 0 ? 0 : banTime * (xreal)60.0 + realtime;
    userfilters[i].userid = *id;
    if (banTime == 0) sprintf(szTime, "permanently");
    else _snprintf(szTime, sizeof(szTime), "for %.2f minutes", banTime);
    if (cmd_source == src_command) who = cls_state == 0 ? "Console" : cl_name.string;
    else who = host_client->name;
    if (bKick) {
        client_t *save = host_client;
        for (i = 0; i < svs.maxclients; i++) {
            client_t *cl = &svs.clients[i];
            if (!CONNECTED(cl) || !SV_CompareUserID(&cl->network_userid, id)) continue;
            host_client = cl;
            if (sv_logbans.value != 0)
                Log_Printf("Ban: \"%s<%i><%s><>\" was kicked and banned \"%s\" by \"%s\"\n", host_client->name, host_client->userid, SV_GetClientIDString(cl), szTime, who);
            SV_ClientPrintf("You have been kicked and banned %s by the server op.\n", szTime);
            SV_DropClient(host_client, FALSE, "Kicked and banned");
            break;
        }
        host_client = save;
    } else if (sv_logbans.value != 0) {
        Log_Printf("Ban: \"<><%s><>\" was banned \"%s\" by \"%s\"\n", SV_GetIDString(id), szTime, who);
    }
}

static void RemoveUserFilter(int i)
{
    if (i + 1 < numuserfilters) memmove(&userfilters[i], &userfilters[i + 1], (numuserfilters - i - 1) * sizeof(userfilter_t));
    numuserfilters--;
}

/* 0A0F90: SV_RemoveId_f */
void SV_RemoveId_f(void)
{
    char idstring[64];
    int i;
    if (Cmd_Argc_inl() != 2 && Cmd_Argc_inl() != 4) {
        Con_Printf("Usage:  removeid <uniqueid | #slotnumber>\n");
        return;
    }
    strncpy(idstring, Cmd_Argv_inl(1), sizeof(idstring) - 1);
    idstring[sizeof(idstring) - 1] = 0;
    if (!idstring[0]) {
        Con_Printf("SV_RemoveId_f:  Id string is empty!\n");
        return;
    }
    if (idstring[0] == '#') {
        int slot = Q_atoi(&idstring[1]);
        USERID_t id;
        if (slot <= 0 || slot > numuserfilters) {
            Con_Printf("SV_RemoveId_f:  invalid slot #%i\n", slot);
            return;
        }
        id = userfilters[slot - 1].userid;
        RemoveUserFilter(slot - 1);
        Con_Printf("UserID filter removed for %s, id %s\n", idstring, SV_GetIDString(&id));
        return;
    }
    if (!Q_strncasecmp("STEAM_", idstring, 6)) {
        _snprintf(idstring, sizeof(idstring) - 1, "%s:%s", Engine_CmdArgv(1), Engine_CmdArgv(3));
        idstring[sizeof(idstring) - 1] = 0;
    }
    for (i = 0; i < numuserfilters; i++)
        if (!Q_strcasecmp(idstring, SV_GetIDString(&userfilters[i].userid))) {
            RemoveUserFilter(i);
            Con_Printf("UserID filter removed for %s\n", idstring);
            return;
        }
    Con_Printf("removeid: couldn't find %s\n", idstring);
}

/* 0A11C0: SV_WriteId_f */
void SV_WriteId_f(void)
{
    char name[260];
    void *f;
    _snprintf(name, sizeof(name), "banned.cfg");
    Con_Printf("Writing %s.\n", name);
    f = FS_Open(name, "wt");
    if (!f) {
        Con_Printf("Couldn't open %s\n", name);
        return;
    }
    for (int i = 0; i < numuserfilters; i++)
        if (userfilters[i].banTime == 0) FS_FPrintf(f, "banid 0.0 %s\n", SV_GetIDString(&userfilters[i].userid));
    FS_Close(f);
}

/* 0A12B0: SV_ListId_f */
void SV_ListId_f(void)
{
    if (numuserfilters <= 0) {
        Con_Printf("UserID filter list: empty\n");
        return;
    }
    Con_Printf("UserID filter list: %i entries\n", numuserfilters);
    for (int i = 0; i < numuserfilters; i++) {
        userfilter_t *f = &userfilters[i];
        if (f->banTime != 0) Con_Printf("%i %s : %.3f min\n", i + 1, SV_GetIDString(&f->userid), f->banTime);
        else Con_Printf("%i %s : permanent\n", i + 1, SV_GetIDString(&f->userid));
    }
}

/* ---- addresses */
/* 0A07C0: StringToFilter ("10.0.0" bans the whole net: a 0 matches everything) */
qboolean StringToFilter(const char *s, ipfilter_t *f)
{
    char num[128];
    byte b[4] = { 0 }, m[4] = { 0 };
    for (int i = 0; i < 4; i++) {
        int j = 0;
        if (*s < '0' || *s > '9') {
            Con_Printf("Bad filter address: %s\n", s);
            return FALSE;
        }
        while (*s >= '0' && *s <= '9') num[j++] = *s++;
        num[j] = 0;
        b[i] = Q_atoi(num);
        if (b[i]) m[i] = 255;
        if (!*s) break;
        s++;
    }
    memcpy(&f->mask, m, 4);
    memcpy(&f->compare, b, 4);
    return TRUE;
}

/* 0A1350: SV_AddIP_f */
void SV_AddIP_f(void)
{
    float banTime;
    ipfilter_t tempFilter;
    int i;
    if (Cmd_Argc_inl() != 3) {
        Con_Printf("Usage: addip <minutes> <ipaddress>\nUse 0 minutes for permanent\n");
        return;
    }
    banTime = Cmd_ArgvFloat_inl(1);
    if (!StringToFilter(Cmd_Argv_inl(2), &tempFilter)) {
        Con_Printf("Invalid IP address!\nUsage: addip <minutes> <ipaddress>\nUse 0 minutes for permanent\n");
        return;
    }
    for (i = 0; i < numipfilters; i++)
        if (ipfilters[i].mask == tempFilter.mask && ipfilters[i].compare == tempFilter.compare) {
            ipfilters[i].banTime = banTime;
            ipfilters[i].banEndTime = banTime == 0 ? 0 : banTime * (xreal)60.0 + realtime;
            return;
        }
    if (numipfilters >= MAX_IPFILTERS) {
        Con_Printf("IP filter list is full\n");
        return;
    }
    numipfilters++;
    if (banTime < 0.01f) banTime = 0;
    ipfilters[i].banTime = banTime;
    ipfilters[i].banEndTime = banTime == 0 ? 0 : banTime * (xreal)60.0 + realtime;
    ipfilters[i].mask = tempFilter.mask;
    ipfilters[i].compare = tempFilter.compare;
    for (i = 0, host_client = svs.clients; i < svs.maxclients; i++, host_client++) {
        if (!host_client->connected || !host_client->active || !host_client->spawned || host_client->fakeclient) continue;
        net_from = host_client->netchan.remote_address;
        if (SV_FilterPacket()) {
            SV_ClientPrintf("The server operator has added you to banned list\n");
            SV_DropClient(host_client, FALSE, "Added to banned list");
        }
    }
}

/* 0A15C0: SV_RemoveIP_f */
void SV_RemoveIP_f(void)
{
    ipfilter_t f;
    if (!StringToFilter(Cmd_Argv_inl(1), &f)) return;
    for (int i = 0; i < numipfilters; i++)
        if (ipfilters[i].mask == f.mask && ipfilters[i].compare == f.compare) {
            if (i + 1 < numipfilters) memmove(&ipfilters[i], &ipfilters[i + 1], (numipfilters - i - 1) * sizeof(ipfilter_t));
            numipfilters--;
            memset(&ipfilters[numipfilters], 0, sizeof(ipfilter_t));
            Con_Printf("IP filter removed.\n");
            return;
        }
    Con_Printf("removeip: couldn't find %s.\n", Cmd_Argv_inl(1));
}

/* 0A16E0: SV_ListIP_f */
void SV_ListIP_f(void)
{
    if (numipfilters <= 0) {
        Con_Printf("IP filter list: empty\n");
        return;
    }
    Con_Printf("IP filter list:\n");
    for (int i = 0; i < numipfilters; i++) {
        byte b[4];
        memcpy(b, &ipfilters[i].compare, 4);
        if (ipfilters[i].banTime != 0) Con_Printf("%3i.%3i.%3i.%3i : %.3f min\n", b[0], b[1], b[2], b[3], ipfilters[i].banTime);
        else Con_Printf("%3i.%3i.%3i.%3i : permanent\n", b[0], b[1], b[2], b[3]);
    }
}

/* 0A17A0: SV_WriteIP_f */
void SV_WriteIP_f(void)
{
    char name[260];
    void *f;
    _snprintf(name, sizeof(name), "listip.cfg");
    Con_Printf("Writing %s.\n", name);
    f = FS_Open(name, "wb");
    if (!f) {
        Con_Printf("Couldn't open %s\n", name);
        return;
    }
    for (int i = 0; i < numipfilters; i++) {
        byte b[4];
        memcpy(b, &ipfilters[i].compare, 4);
        if (ipfilters[i].banTime == 0) FS_FPrintf(f, "addip 0.0 %i.%i.%i.%i\n", b[0], b[1], b[2], b[3]);
    }
    FS_Close(f);
}
