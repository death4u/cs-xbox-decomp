/* host_cmd_w32.c - host_cmd.c (agent w32): the map commands and the Xbox map list */
#include "w32.h"

static const char *const w32_maps[W32_NUMMAPS] = {
    "de_airstrip", "de_aztec", "de_chateau", "de_cbble", "de_corruption", "de_dust", "de_dust2", "de_fastline",
    "cs_havana", "de_inferno", "cs_italy", "cs_miami", "cs_militia", "cs_office", "de_piranesi", "de_prodigy",
    "de_stadium", "de_tides", "de_truth", "de_vostok",
};

/* 05F830: Map_IndexForName - the map's place in the Xbox map list, -1 if it is not there */
int Map_IndexForName(const char *name)
{
    int i;
    if (!name)
        return -1;
    for (i = 0; i < W32_NUMMAPS; i++)
        if (!stricmp(name, w32_maps[i]))
            return i;
    return -1;
}

/* 05FA20: Map_NameForIndex - copies the list's map name (empty when out of range) */
void Map_NameForIndex(char *out, int index)
{
    if ((unsigned)index > W32_NUMMAPS - 1) {
        out[0] = 0;
        return;
    }
    strcpy(out, w32_maps[index]);
}

/* 05FCE0: Map_PickRandom - another map of the list, at random (not cs_office / de_inferno unless available) */
void Map_PickRandom(const char *current, char *out)
{
    int cur = Map_IndexForName(current), i;
    do
        i = Q_ftol((xreal)rand() * (float)(1.0 / 32767) * 20.0f);
    while (i == W32_NUMMAPS || i == cur || (!g_LaunchSetting0 && i == 13) || (!g_LaunchSetting1 && i == 9));
    Map_NameForIndex(out, i);
}

/* 05F750: Host_WriteReleaseMap - restarts the game into the map: "+map <name>" in Z:\releasemap.txt, then a relaunch
 * (launch data type 4) */
void Host_WriteReleaseMap(const char *mapname)
{
    char cmd[256];
    struct { int dwID; byte data[0x200]; int x204; byte rest[0xC00 - 0x208]; } ld;
    w8_FILE *f;
    if (!PF_IsMapValid_I(mapname))
        return;
    remove("T:\\releasemap.txt");
    f = fopen("Z:\\releasemap.txt", "wb");
    Q_snprintf(cmd, sizeof cmd, "+map %s\n", mapname);
    cmd[255] = 0;
    fwrite(cmd, strlen(cmd) + 1, 1, f);
    fclose(f);
    memset(&ld, 0, sizeof ld);
    ld.dwID = 4;
    ld.x204 = 0;
    Sys_RelaunchGame(&ld);
}

/* 05F520: Host_Map - shuts the server down and spawns mapName (loadGame: from the saved state) */
void Host_Map(qboolean bIsDemo, const char *mapstring, const char *mapName, qboolean loadGame)
{
    char *d;
    const char *s;
    int n, i;
    (void)bIsDemo;
    Host_ShutdownServer(0);
    key_dest = 0;   /* key_game */
    SCR_BeginLoadingPlaque();
    LoadScreen_SetText(mapName, 1);
    LoadScreen_Init();
    Unk_0C3E90(mapName);
    if (!loadGame) {
        S_StopAllSounds(g_553ED8);   /* Host_ClearGameState */
        ((void (*)(void))gEntityInterface.pfnResetGlobalState)();
        SV_InactivateClients();
        svs_serverflags = 0;
    }
    d = cls_mapstring;   /* Q_strncpy(cls.mapstring, mapstring, 63), inlined */
    s = mapstring;
    n = 63;
    if (*s) {
        do {
            if (n-- == 0)
                break;
            *d++ = *s++;
        } while (*s);
        if (n > 0)
            *d = 0;
    } else
        *d = 0;
    cls_mapstring[63] = 0;
    if (!SV_SpawnServer(mapName, NULL))
        return;
    if (loadGame) {
        if (!LoadGamestate(mapName, 1))
            ED_LoadFromFile(*(char **)((byte *)sv_worldmodel + 0x180));   /* SV_LoadEntities */
        sv_paused = 1;
        sv_loadgame = 1;
        SV_ActivateServer(0);
    } else {
        ED_LoadFromFile(*(char **)((byte *)sv_worldmodel + 0x180));
        SV_ActivateServer(1);
        if (!sv_active)
            return;
        if (cls_state) {
            cls_spawnparms[0] = 0;
            for (i = 2; i < Cmd_Argc(); i++) {
                strncat(cls_spawnparms, Cmd_Argv(i), sizeof cls_spawnparms - 1 - strlen(cls_spawnparms));
                strncat(cls_spawnparms, " ", sizeof cls_spawnparms - 1 - strlen(cls_spawnparms));
            }
        }
    }
    if (sv_gpNewUserMsgs) {
        if (!sv_gpUserMsgs)
            sv_gpUserMsgs = sv_gpNewUserMsgs;
        else {
            w32_usermsg_t *p = sv_gpUserMsgs;
            while (p->next)
                p = p->next;
            p->next = sv_gpNewUserMsgs;
        }
        sv_gpNewUserMsgs = NULL;
    }
    if (cls_state)
        Cmd_ExecuteString("connect local", 1);
}

/* 05FD50: Host_Map_f - "map <name>|random|random_<name>": starts a new game on the map */
void Host_Map_f(void)
{
    char name[64];
    char mapstring[64];
    char buf[260];
    int i, len;
    if (cmd_source != 1)
        return;
    if (Cmd_Argc() > 1 && strlen(cmd_args) > 54) {
        Con_Printf("map change failed: command string is too long.\n");
        return;
    }
    CL_Disconnect();
    if (COM_CheckParm("-steam") && isDedicated)
        g_551DA0 = 1;
    FS_LogLevelLoadStarted("Map_Common");
    mapstring[0] = 0;
    for (i = 0; i < Cmd_Argc(); i++) {
        strncat(mapstring, Cmd_Argv(i), 62 - strlen(mapstring));
        strncat(mapstring, " ", 62 - strlen(mapstring));
    }
    strcat_w32(mapstring, "\n");
    {   /* Q_strncpy(name, Cmd_Argv(1), 63), inlined */
        const char *s = Cmd_Argv(1);
        char *d = name;
        int n = 63;
        if (*s) {
            do {
                if (n-- == 0)
                    break;
                *d++ = *s++;
            } while (*s);
            if (n > 0)
                *d = 0;
        } else
            *d = 0;
        name[63] = 0;
    }
    if (strstr(name, "random")) {
        if (strstr(name, "random_"))
            strcpy(buf, name + 7);
        else
            Map_PickRandom("", buf);
        strcpy(mapstring, "map ");
        strcat_w32(mapstring, buf);
        strcat_w32(mapstring, "\n");
        strcpy(name, buf);
    }
    len = strlen(name);
    if (len > 4 && !Q_strncasecmp(name + len - 4, ".bsp", 99999))
        name[len - 4] = 0;
    memset(buf, 0, sizeof buf);
    strcpy(buf, "D:\\");
    strcat_w32(buf, name);
    strcat_w32(buf, ".sxwad");
    SXWad_Load(buf);
    if (g_bLauncherUI)
        Host_WriteReleaseMap(name);
    if (!svs_dll_initialized)
        Host_InitializeGameDLL();
    else
        Host_WriteReleaseMap(name);
    FS_LogLevelLoadStarted(name);
    SCR_UpdateScreen(1);
    SCR_UpdateScreen(1);
    if (!PF_IsMapValid_I(name)) {
        Con_Printf("map change failed: '%s' not found on server.\n", name);
        if (COM_CheckParm("-steam") && isDedicated) {
            g_551DA0 = 0;
            Con_SafePrintf("\n");
        }
        return;
    }
    if (svs_maxclients > 1 && sv_lan.value == 0.0f)
        Auth_Init();
    {
        w8_cvar_t *var = Cvar_FindVar("HostMap");
        if (var)
            Cvar_DirectSet(var, name);
    }
    Host_Map(0, mapstring, name, 0);
}

/* 060200: Host_Maps_f - "maps <substring>|*" */
void Host_Maps_f(void)
{
    const char *pszSubString;
    if (Cmd_Argc() != 2) {
        Con_Printf("Usage:  maps <substring>\nmaps * for full listing\n");
        return;
    }
    pszSubString = Cmd_Argv(1);
    if (pszSubString && *pszSubString) {
        if (*pszSubString == '*')
            pszSubString = NULL;
        COM_ListMaps(pszSubString);
    }
}

/* 060270: Host_Changelevel_f - not on the Xbox */
void Host_Changelevel_f(void)
{
    Con_Printf("WARNING: CHANGELEVEL IS NOT SUPPORTED; E3 HACK\n");
}

static void Host_ClearGameState_w32(void)
{
    S_StopAllSounds(g_553ED8);
    ((void (*)(void))gEntityInterface.pfnResetGlobalState)();
    SV_InactivateClients();
}

/* 0604E0: Host_Restart_f - "restart": the current map again */
void Host_Restart_f(void)
{
    char name[260];
    if (cls_demoplayback || !sv_active || cmd_source != 1)
        return;
    if (cls_state)
        cls_state = 1;   /* ca_disconnected */
    Host_ClearGameState_w32();
    {   /* Q_strncpy(name, sv.name, 259), inlined */
        const char *s = sv_name;
        char *d = name;
        int n = 259;
        if (*s) {
            do {
                if (n-- == 0)
                    break;
                *d++ = *s++;
            } while (*s);
            if (n > 0)
                *d = 0;
        } else
            *d = 0;
        name[259] = 0;
    }
    SV_ServerShutdown();
    SV_SpawnServer(name, NULL);
    ED_LoadFromFile(*(char **)((byte *)sv_worldmodel + 0x180));
    SV_ActivateServer(1);
}

/* 0605D0: Host_Reload_f - "reload": the most recent save game, or the map again */
void Host_Reload_f(void)
{
    char name[260];
    const char *pSaveName;
    if (cls_demoplayback || !sv_active || cmd_source != 1)
        return;
    Host_ClearGameState_w32();
    SV_ServerShutdown();
    pSaveName = Host_FindRecentSave(name);
    if (pSaveName && Host_Load(pSaveName))
        return;
    SV_SpawnServer(host_map.string, NULL);
    ED_LoadFromFile(*(char **)((byte *)sv_worldmodel + 0x180));
    SV_ActivateServer(1);
}

/* 060680: Host_Reconnect_f - "reconnect": the signon again (or the multicast stream) */
void Host_Reconnect_f(void)
{
    char cmd[128];
    if (cls_state == 0 || cls_state == 1 || cls_state == 2)
        return;
    if (cls_td_unk[0]) {
        Q_snprintf(cmd, sizeof cmd, "listen %s\n", NET_AdrToString(cls_multicast_adr));
        Cbuf_AddText(cmd);
        return;
    }
    SCR_BeginLoadingPlaque();
    cls_signon = 0;
    cls_state = 3;   /* ca_connected */
    g_377D00 = 1.0f;
    Netchan_Clear(cls_netchan);
    cls_netchan_message.flags &= ~2;   /* FSB_OVERFLOWED */
    cls_netchan_message.cursize = 0;
    *(byte *)SZ_GetSpace(&cls_netchan_message, 1) = 3;   /* clc_stringcmd */
    MSG_WriteString(&cls_netchan_message, "new");
}

/* 063290: Host_Changelevel2_f - "changelevel2 <level> [landmark]": single player level transition */
void Host_Changelevel2_f(void)
{
    char level[64], _startspot[64], oldlevel[64];
    const char *startspot;
    void *pSaveData;
    giActive = 4;   /* DLL_TRANS */
    if (Cmd_Argc() < 2) {
        Con_Printf("changelevel2 <levelname> : continue game on a new level in the unit\n");
        return;
    }
    if (!sv_active || cls_demoplayback || sv_paused) {
        Con_Printf("Only the server may changelevel\n");
        return;
    }
    if (svs_maxclients > 1) {
        Con_Printf("changelevel2 <levelname> : not for use with multiplayer games\n");
        return;
    }
    SCR_BeginLoadingPlaque();
    S_StopAllSounds(g_553ED8);
    Q_strncpy_w32(level, Cmd_Argv(1), 63);
    level[63] = 0;
    if (Cmd_Argc() != 2) {
        Q_strncpy_w32(_startspot, Cmd_Argv(2), 63);
        _startspot[63] = 0;
        startspot = _startspot[0] ? _startspot : NULL;
    } else
        startspot = NULL;
    Q_strncpy_w32(oldlevel, sv_name, 63);
    oldlevel[63] = 0;
    pSaveData = SaveGamestate();
    SV_ServerShutdown();
    FS_LogLevelLoadStarted(level);
    if (!SV_SpawnServer(level, startspot)) {
        Sys_Error("Host_Changelevel2: Couldn't load map %s\n", level);
        return;
    }
    SaveExit(pSaveData);
    if (!LoadGamestate(level, 0))
        SV_LoadEntities();
    LoadAdjacentEntities(oldlevel, startspot);
    gGlobalVariables.time = (float)sv_time;
    sv_paused = 1;
    sv_loadgame = 1;
    SV_ActivateServer(0);
}

/* 063530: Host_FullInfo_f - "fullinfo \\key\\value...": sets the whole info string (the client forwards only the first
 * pair to the server) */
void Host_FullInfo_f(void)
{
    char key[512], value[512];
    const char *s;
    char *o;
    if (Cmd_Argc() != 2) {
        Con_Printf("fullinfo <complete info string>\n");
        return;
    }
    s = Cmd_Argv(1);
    if (*s == '\\')
        s++;
    while (*s) {
        o = key;
        while (*s && *s != '\\')
            *o++ = *s++;
        *o = 0;
        if (!*s) {
            Con_Printf("MISSING VALUE\n");
            return;
        }
        o = value;
        s++;
        while (*s && *s != '\\')
            *o++ = *s++;
        *o = 0;
        if (*s)
            s++;
        if (cmd_source == 1) {
            if (key[0] == '*')
                Con_Printf("Can't set * keys\n");
            else
                Info_SetValueForStarKey(cls_userinfo, key, value, 256);
            Cmd_ForwardToServerInternal(&cls_netchan_message);
            return;
        }
        if (key[0] == '*')
            Con_Printf("Can't set * keys\n");
        else
            Info_SetValueForStarKey(W32_HOST_CLIENT->userinfo, key, value, 256);
        host_client->sendinfo = 1;
    }
}

/* 063700: Host_SetInfo_f - "setinfo [<key> <value>]" */
void Host_SetInfo_f(void)
{
    const char *key, *value;
    if (Cmd_Argc() == 1) {
        Info_Print(cls_userinfo);
        return;
    }
    if (Cmd_Argc() != 3) {
        Con_Printf("usage: setinfo [ <key> <value> ]\n");
        return;
    }
    if (cmd_source == 1) {
        value = Cmd_Argv(2);
        key = Cmd_Argv(1);
        if (*key == '*')
            Con_Printf("Can't set * keys\n");
        else
            Info_SetValueForStarKey(cls_userinfo, key, value, 256);
        Cmd_ForwardToServerInternal(&cls_netchan_message);
        return;
    }
    value = Cmd_Argv(2);
    key = Cmd_Argv(1);
    if (*key == '*') {
        Con_Printf("Can't set * keys\n");
        host_client->sendinfo = 1;
        return;
    }
    Info_SetValueForStarKey(W32_HOST_CLIENT->userinfo, key, value, 256);
    host_client->sendinfo = 1;
}

/* 063800: Host_SayEngine - host_cmd.c's Host_Say (renamed: the game DLL has its own Host_Say); "say" on a listen server: only the console and the log see it (the Xbox build sends it to no
 * client: the loop over the clients is left without its message) */
void Host_SayEngine(qboolean teamonly)
{
    w32_client_t *client, *save;
    char text[128];
    char *p;
    int j;
    w8_cvar_t *var;
    (void)teamonly;
    if (cls_state) {
        if (cmd_source == 1)
            Cmd_ForwardToServerInternal(&cls_netchan_message);
        return;
    }
    if (Cmd_Argc() < 2)
        return;
    p = cmd_args;
    if (!p)
        return;
    save = W32_HOST_CLIENT;
    if (*p == '"') {
        p++;
        p[Q_strlen(p) - 1] = 0;
    }
    var = Cvar_FindVar("hostname");
    Q_snprintf(text, sizeof text, "%c<%s> ", 1, var ? var->string : cvar_null_string);
    if ((int)strlen(p) > 63)
        p[63] = 0;
    j = sizeof text - 2 - strlen(text);
    if ((int)strlen(p) > j)
        p[j] = 0;
    Q_strcat(text, p);
    Q_strcat(text, "\n");
    for (j = 0, client = W32_CL(0); j < svs_maxclients; j++, client++) {
        if (client && client->active && client->spawned && !client->fakeclient)
            W32_HOST_CLIENT = client;
    }
    W32_HOST_CLIENT = save;
    Con_SafePrintf("%s", text + 1);
    Log_Printf("Server say \"%s\"\n", p);
}

/* 063990: Host_Say_f */
void Host_Say_f(void)
{
    Host_SayEngine(0);
}

/* the body of Host_Kick_f / Host_BotKick_f (the compiler made two copies; the kick message is parsed but unused) */
static void Host_KickCommon_w32(qboolean printKicked)
{
    w32_client_t *save;
    const char *p;
    char *message;
    int i, uid;
    qboolean byNumber;
    if (Cmd_Argc() <= 1) {
        Con_Printf("usage:  kick < name > | < # userid >\n");
        return;
    }
    if (cmd_source == 1) {
        if (!sv_active) {
            Cmd_ForwardToServerInternal(&cls_netchan_message);
            return;
        }
    } else if (W32_HOST_CLIENT->netchan.remote_address.type != 1) {   /* NA_LOOPBACK */
        SV_ClientPrintf("You can't 'kick' because you are not a server operator\n");
        return;
    }
    save = W32_HOST_CLIENT;
    p = Cmd_Argv(1);
    if (p && *p == '#') {
        uid = Q_atoi(Cmd_Argc() > 2 ? Cmd_Argv(2) : p + 1);
        for (i = 0, W32_HOST_CLIENT = W32_CL(0); i < svs_maxclients; i++, W32_HOST_CLIENT++) {
            if ((W32_HOST_CLIENT->active || W32_HOST_CLIENT->connected) && W32_HOST_CLIENT->userid == uid)
                break;
        }
        byNumber = 1;
    } else {
        for (i = 0, W32_HOST_CLIENT = W32_CL(0); i < svs_maxclients; i++, W32_HOST_CLIENT++) {
            if ((W32_HOST_CLIENT->active || W32_HOST_CLIENT->connected)
                && !Q_strncasecmp(W32_HOST_CLIENT->name, Cmd_Argv(1), 99999))
                break;
        }
        byNumber = 0;
    }
    if (i < svs_maxclients) {
        if (W32_HOST_CLIENT->netchan.remote_address.type == 1) {
            Con_Printf("The local player cannot be kicked!\n");
            return;   /* host_client is not restored */
        }
        if (Cmd_Argc() > 2) {
            message = eng_COM_Parse(cmd_args);
            if (byNumber) {
                message++;
                while (*message == ' ')
                    message++;
                message += strlen(Cmd_Argv(2));
            }
            while (*message && *message == ' ')
                message++;
        }
        if (printKicked)
            PrintHostKicked(W32_HOST_CLIENT->name);
        SV_DropClient(host_client, 0, "Kicked");
    }
    W32_HOST_CLIENT = save;
}

/* 063D10: Host_Kick_f - "kick <name> | # <userid>" */
void Host_Kick_f(void)
{
    Host_KickCommon_w32(1);
}

/* 063F70: Host_BotKick_f - "botkick": kick without the game's "was kicked" message */
void Host_BotKick_f(void)
{
    Host_KickCommon_w32(0);
}

/* 064A50: Host_BGetMod_f - "bgetmod": asks the master servers for the mod list */
void Host_BGetMod_f(void)
{
    char szCommand[128];
    w32_master_t *p;
    if (net_old_config != 1) {   /* NET_Config(true), inlined */
        net_old_config = 1;
        if (!noip)
            NET_OpenIP();
        if (net_first_config) {
            net_first_config = 0;
            NET_GetLocalAddress();
        }
        net_configured = 1;
    }
    if (gfNoMasterServer || !g_masterServers)
        return;
    Q_snprintf(szCommand, sizeof szCommand, "%c\r\nstart-of-list\r\n", 'x');
    for (p = g_masterServers; p; p = p->next) {
        Con_Printf("Requesting batch mod status from %s\n", NET_AdrToString(p->adr));
        NET_SendPacket(0, strlen(szCommand) + 1, szCommand, p->adr);
    }
}
