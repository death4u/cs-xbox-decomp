/* sv_init_c2.c - starting a level (GoldSrc sv_main.c): user info, resources, baselines, SV_ActivateServer and SV_SpawnServer.
 * 09E6C0-0A0680. */
#include "server_c2.h"
#define MAX_CLIENT_SLOTS 17                 /* svs.clients has room for them */
#define DEFAULT_RATE_MIN 1000
#define MAX_RATE 20000

/* 09E6C0: SV_ExtractFromUserinfo: a unique player name, and what else the server reads from the user info */
void SV_ExtractFromUserinfo(client_t *cl)
{
    char newname[32], rawname[32];
    char *userinfo = cl->userinfo, *val, *p;
    client_t *client;
    int i, dupc = 1;
    val = Info_ValueForKey(userinfo, "name");
    Q_strncpy(newname, val, sizeof(newname));
    strcpy_(rawname, newname);
    TrimSpace(rawname, newname);
    if (strlen_(newname) < 1 || !Q_strcasecmp(newname, "console")) {
        Info_SetValueForKey_inl(userinfo, "name", "unnamed", 256);
        val = Info_ValueForKey(userinfo, "name");
    } else if (strcmp_(val, newname)) {
        Info_SetValueForKey_inl(userinfo, "name", newname, 256);
        val = Info_ValueForKey(userinfo, "name");
    }
    while (1) {
        for (i = 0, client = svs.clients; i < MAX_CLIENT_SLOTS; i++, client++) {
            if (!client->active || !client->spawned || client == cl) continue;
            if (!Q_strcasecmp(client->name, val)) break;
        }
        if (i >= MAX_CLIENT_SLOTS) break;
        if ((unsigned int)strlen_(val) > sizeof(newname) - 1) val[sizeof(newname) - 4] = 0;
        p = val;
        if (val[0] == '(') {                /* the number it got before */
            if (val[2] == ')') p = val + 3;
            else if (val[3] == ')') p = val + 4;
        }
        _snprintf(newname, sizeof(newname), "(%d)%-0.*s", dupc++, 28, p);
        Info_SetValueForKey_inl(userinfo, "name", newname, 256);
        val = Info_ValueForKey(userinfo, "name");
    }
    gEntityInterface.pfnClientUserInfoChanged(cl->edict, userinfo);
    val = Info_ValueForKey(userinfo, "name");
    Q_strncpy(cl->name, val, sizeof(cl->name));
    val = Info_ValueForKey(userinfo, "rate");
    if (strlen_(val) != 0) {
        i = Q_atoi(val);
        if (i < DEFAULT_RATE_MIN) i = DEFAULT_RATE_MIN;
        else if (i > MAX_RATE) i = MAX_RATE;
        cl->netchan.rate = i;
    }
    val = Info_ValueForKey(userinfo, "topcolor");
    if (strlen_(val) != 0) cl->topcolor = Q_atoi(val);
    val = Info_ValueForKey(userinfo, "bottomcolor");
    if (strlen_(val) != 0) cl->bottomcolor = Q_atoi(val);
    val = Info_ValueForKey(userinfo, "cl_updaterate");
    if (strlen_(val) != 0) {
        i = Q_atoi(val);
        if (i < 10) i = 10;
        cl->next_messageinterval = 1.0 / (xreal)i;
    }
    val = Info_ValueForKey(userinfo, "cl_lw");
    cl->lw = strlen_(val) != 0 ? Q_atoi(val) != 0 : 0;
    val = Info_ValueForKey(userinfo, "cl_lc");
    cl->lc = strlen_(val) != 0 ? Q_atoi(val) != 0 : 0;
    val = Info_ValueForKey(userinfo, "*hltv");
    cl->proxy = strlen_(val) != 0 ? Q_atoi(val) == 1 : 0;
    SV_CheckUpdateRate(&cl->next_messageinterval);
    SV_CheckRate(cl);
}

/* the precache list of the front end (cl_exportprecaches) */
GLOBAL(cvar_t, cv_cl_exportprecaches);         /* 37A5C8 */
GLOBAL(byte, g_ExportPrecacheList[]);              /* 553E78 */
void ExportPrecacheList_AddModel(void *self, const char *name);         /* 0C4FD0 */

/* 09EB30: SV_ModelIndex */
int SV_ModelIndex(const char *name)
{
    int i;
    if (!name || !*name) return 0;
    if (cv_cl_exportprecaches.value != 0.0f) ExportPrecacheList_AddModel(g_ExportPrecacheList, name);
    for (i = 0; i < MAX_PRECACHE && sv.model_precache[i]; i++)
        if (!Q_strcasecmp(sv.model_precache[i], name)) return i;
    return i;                               /* sic: no error for an unknown model */
}

/* 09EB90: SV_AddResource */
void SV_AddResource(int type, const char *name, int size, byte flags, int index)
{
    resource_t *r = &sv.resourcelist[sv.num_resources];
    if (sv.num_resources >= MAX_RESOURCES) Sys_Error("Too many resources on server.");
    sv.num_resources++;
    r->type = type;
    Q_strncpy(r->szFileName, name, sizeof(r->szFileName));
    r->ucFlags = flags;
    r->nDownloadSize = size;
    r->nIndex = index;
}

/* 09EC20: SV_CreateGenericResources: the files that <map>.res asks for */
void SV_CreateGenericResources(void)
{
    static const char *const forbidden[][2] = {
        { ".cfg", "Can't precache .cfg files:  %s\n" }, { ".lst", "Can't precache .lst files:  %s\n" }, { ".exe", "Can't precache .exe files:  %s\n" },
        { ".vbs", "Can't precache .vbs files:  %s\n" }, { ".com", "Can't precache .com files:  %s\n" }, { ".bat", "Can't precache .bat files:  %s\n" },
        { ".dll", "Can't precache .dll files:  %s\n" }
    };
    char filename[256];
    void *buffer;
    char *data;
    int i, nSize;
    COM_StripExtension(sv.modelname, filename);
    COM_DefaultExtension(filename, ".res");
    COM_FixSlashes(filename);
    buffer = COM_LoadFile(filename, 5, &nSize);
    if (!buffer) return;
    sv.num_generic_names = 0;
    data = buffer;
    while (1) {
        data = eng_COM_Parse(data);
        if (strlen_(eng_com_token) <= 0) break;
        if (strstr(eng_com_token, "..")) {
            Con_Printf("Can't precache resource with invalid relative path %s\n", eng_com_token);
            continue;
        }
        if (strstr(eng_com_token, ":")) {
            Con_Printf("Can't precache resource with absolute path %s\n", eng_com_token);
            continue;
        }
        if (strstr(eng_com_token, "\\")) {
            Con_Printf("Can't precache resource with invalid relative path %s\n", eng_com_token);
            continue;
        }
        for (i = 0; i < ARRAYSIZE(forbidden); i++)
            if (strstr(eng_com_token, forbidden[i][0])) break;
        if (i < ARRAYSIZE(forbidden)) {
            Con_Printf(forbidden[i][1], eng_com_token);
            continue;
        }
        Q_strncpy(sv.generic_precache_names[sv.num_generic_names], eng_com_token, sizeof(sv.generic_precache_names[0]));
        PF_precache_generic_I(sv.generic_precache_names[sv.num_generic_names]);
        sv.num_generic_names++;
    }
    g_pfnFreeFileHook(&buffer);
    if (buffer) free(buffer);
}

GLOBAL(int, sv_decalnamecount);             /* 551F24 */
typedef struct { void *_x0[2]; int size; void *_xC[5]; } cachepic_lump_t;    /* 0x20 */
typedef struct { int _x0[4]; cachepic_lump_t *lumps; int lumpcount; } cachewad_t;
GLOBAL(cachewad_t *, decal_wad);            /* 551930 */

/* the size that a client has to download; 0 in a single player game */
static inline int SV_ResourceSize(const char *name)
{
    int size;
    if (svs.maxclients <= 1) return 0;
    size = FS_FileSize(name);
    if (size == 0 && !FS_FileExists(name)) return 0;
    return size == -1 ? 0 : size;
}
enum { t_sound, t_skin, t_model, t_decal, t_generic, t_eventscript };

/* 09F070: SV_CreateResourceList */
void SV_CreateResourceList(void)
{
    qboolean hassentence = 0;
    const char **s;
    event_t *ep;
    int i;
    sv.num_resources = 0;
    for (i = 1, s = &sv.generic_precache[1]; *s; i++, s++) SV_AddResource(t_generic, *s, SV_ResourceSize(*s), RES_FATALIFMISSING, i);
    for (i = 1, s = &sv.sound_precache[1]; *s; i++, s++) {
        if (**s == '!') {                   /* all sentences are in one file */
            if (!hassentence) {
                hassentence = 1;
                SV_AddResource(t_sound, "!", 0, RES_FATALIFMISSING, i);
            }
        } else
            SV_AddResource(t_sound, *s, svs.maxclients > 1 ? SV_ResourceSize(va("sound/%s", *s)) : 0, 0, i);
    }
    for (i = 1, s = &sv.model_precache[1]; *s; i++, s++) SV_AddResource(t_model, *s, SV_ResourceSize(*s), sv.model_precache_flags[i], i);
    for (i = 0; i < sv_decalnamecount; i++)
        SV_AddResource(t_decal, sv_decalnames[i], decal_wad && i < decal_wad->lumpcount ? decal_wad->lumps[i].size : 0, 0, i);
    for (i = 1, ep = &sv.event_precache[1]; i < ARRAYSIZE(sv.event_precache) && ep->pszScript; i++, ep++)
        SV_AddResource(t_eventscript, ep->filename, ep->filesize, RES_FATALIFMISSING, i);
}

/* 09F270: SV_PropagateCustomizations: tells host_client about the sprays of the others */
void SV_PropagateCustomizations(void)
{
    client_t *pHost = host_client, *cl;
    customization_t *pCust;
    resource_t *pResource;
    int i;
    for (i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++) {
        if ((!cl->active && !cl->spawned) || cl->fakeclient) continue;
        host_client = cl;
        for (pCust = cl->customdata.pNext; pCust; pCust = pCust->pNext) {
            if (!pCust->bInUse) continue;
            pResource = &pCust->resource;
            MSG_WriteByte(&pHost->netchan.message, svc_customization);
            MSG_WriteByte(&pHost->netchan.message, i);
            MSG_WriteByte(&pHost->netchan.message, pResource->type);
            MSG_WriteString(&pHost->netchan.message, pResource->szFileName);
            MSG_WriteShort(&pHost->netchan.message, pResource->nIndex);
            MSG_WriteLong(&pHost->netchan.message, pResource->nDownloadSize);
            MSG_WriteByte(&pHost->netchan.message, pResource->ucFlags);
            if (pResource->ucFlags & RES_CUSTOM) MSG_WriteBuf(&pHost->netchan.message, pResource->rgucMD5_hash, 16);
        }
    }
    host_client = pHost;
}

GLOBAL(extra_baselines_t, g_sv_instance_baselines);     /* 4E04D8 */
GLOBAL(int, sv_playermodel);                /* 636DD8 */
GLOBAL(vec3_t, player_mins[4]);             /* 378890 */
GLOBAL(vec3_t, player_maxs[4]);             /* 3788C0 */
GLOBAL(char *, sv_voicecodec);              /* 379CA0: the string of the cvar sv_voicecodec */
#define FL_CUSTOMENTITY (1 << 29)

/* 09F450: SV_CreateBaseline: the state of every entity at the start of the level goes into the signon message */
void SV_CreateBaseline(void)
{
    entity_state_t nullstate;
    edict_t *svent;
    int entnum, i, player;
    sv.instance_baselines = &g_sv_instance_baselines;
    memset(&nullstate, 0, sizeof(nullstate));
    SV_FindModelNumbers();
    for (entnum = 0; entnum < sv.num_edicts; entnum++) {
        svent = &sv.edicts[entnum];
        if (svent->free || (entnum > svs.maxclients && !svent->v.modelindex)) continue;
        player = entnum >= 1 && entnum <= svs.maxclients;
        sv.baselines[entnum].number = entnum;
        sv.baselines[entnum].entityType = ENTITY_NORMAL;
        if (svent->v.flags & FL_CUSTOMENTITY) sv.baselines[entnum].entityType = ENTITY_BEAM;
        gEntityInterface.pfnCreateBaseline(player, entnum, &sv.baselines[entnum], svent, sv_playermodel, player_mins[0], player_maxs[0]);
        sv_lastnum = entnum;
    }
    gEntityInterface.pfnCreateInstancedBaselines();
    MSG_WriteByte(&sv.signon, svc_spawnbaseline);
    MSG_StartBitWriting(&sv.signon);
    for (entnum = 0; entnum < sv.num_edicts; entnum++) {
        qboolean custom;
        svent = &sv.edicts[entnum];
        if (svent->free || (entnum > svs.maxclients && !svent->v.modelindex)) continue;
        MSG_WriteBits(entnum, 11);
        custom = ~sv.baselines[entnum].entityType & ENTITY_NORMAL;
        MSG_WriteBits(sv.baselines[entnum].entityType, 2);
        DELTA_WriteDelta(&nullstate, &sv.baselines[entnum], 1,
                         custom ? g_pcustomentitydelta : entnum >= 1 && entnum <= svs.maxclients ? g_pplayerdelta : g_pentitydelta, 0);
    }
    MSG_WriteBits(0xFFFF, 16);
    MSG_WriteBits(sv.instance_baselines->number, 6);
    for (i = 0; i < sv.instance_baselines->number; i++) DELTA_WriteDelta_inl(&nullstate, &sv.instance_baselines->baseline[i], 1, g_pentitydelta, 0);
    MSG_EndBitWriting_inl();
    MSG_WriteByte(&sv.signon, svc_voiceinit);
    MSG_WriteString(&sv.signon, svs.maxclients > 1 ? sv_voicecodec : "");
}

/* 09F900: SV_BroadcastCommand: a console command for every client */
void SV_BroadcastCommand(const char *fmt, ...)
{
    char string[1024];
    byte buf[128];
    __builtin_va_list argptr;
    sizebuf_t msg;
    client_t *cl;
    int i;
    msg.data = buf;
    msg.buffername = "Broadcast Command";
    msg.cursize = 0;
    msg.maxsize = sizeof(buf);
    msg.flags = FSB_ALLOWOVERFLOW;
    if (!sv.active) return;
    __builtin_va_start(argptr, fmt);
    vsnprintf(string, sizeof(string), fmt, argptr);
    __builtin_va_end(argptr);
    MSG_WriteByte(&msg, svc_stufftext);
    MSG_WriteString(&msg, string);
    if (msg.flags & FSB_OVERFLOWED) {
        Sys_Error("SV_BroadcastCommand:  Overflowed on %s, %i is max size\n", string, msg.maxsize);
        return;
    }
    for (i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++)
        if (CLIENT_IN_USE(cl) && !cl->fakeclient) SZ_Write(&cl->netchan.message, buf, msg.cursize);
}

/* 09FA30: SV_ReconnectClients: (when the anti-cheat module changes) every client has to connect again */
void SV_ReconnectClients(void)
{
    char message[34] = "Server updating Security Module.\n";
    int i;
    for (i = 0, host_client = svs.clients; i < svs.maxclients; i++, host_client++) {
        if ((!host_client->active && !host_client->connected) || host_client->fakeclient) continue;
        Netchan_Clear(&host_client->netchan);
        MSG_WriteByte(&host_client->netchan.message, svc_print);
        MSG_WriteString(&host_client->netchan.message, message);
        MSG_WriteByte(&host_client->netchan.message, svc_stufftext);
        MSG_WriteString(&host_client->netchan.message, "retry\n");
        SV_DropClient(host_client, 0, message);
    }
}

GLOBAL(int, g_eGameType);                   /* 551F64: 1: Counter-Strike */
/* 09FC00: SV_ActivateServer: the level is loaded; runs a few frames and sends the clients to it */
void SV_ActivateServer(int runPhysics)
{
    byte *data = malloc(0x10000);
    UserMsg *pTemp;
    sizebuf_t msg;
    int i;
    msg.buffername = "Activate Server";
    msg.data = data;
    msg.cursize = 0;
    msg.maxsize = 0x10000;
    msg.flags = 0;
    g_eGameType = 0;
    Cvar_Set_inl("sv_newunit", "0");
    gEntityInterface.pfnServerActivate(sv.edicts, sv.num_edicts, svs.maxclients);
    SV_CreateGenericResources();
    sv.active = 1;
    sv.state = SS_ACTIVE;
    if (!runPhysics) {
        host_frametime = 0.001;
        SV_Physics();
    } else if (svs.maxclients <= 1) {
        host_frametime = 0.1;
        SV_Physics();
        SV_Physics();
    } else {
        host_frametime = 0.8;
        for (i = 0; i < 16; i++) SV_Physics();
    }
    SV_CreateBaseline();
    SV_CreateResourceList();
    sv.num_consistency = SV_TransferConsistencyInfo();
    for (i = 0, host_client = svs.clients; i < svs.maxclients; i++, host_client++) {
        if ((!host_client->active && !host_client->connected) || host_client->fakeclient) continue;
        Netchan_Clear(&host_client->netchan);
        if (svs.maxclients > 1) {
            MSG_WriteByte(&host_client->netchan.message, svc_stufftext);
            MSG_WriteString(&host_client->netchan.message, "reconnect\n");
            Netchan_Transmit(&host_client->netchan, 0, 0);
        } else
            SV_SendServerinfo(&msg, host_client);
        if (sv_gpUserMsgs) {
            pTemp = sv_gpNewUserMsgs;
            sv_gpNewUserMsgs = sv_gpUserMsgs;
            SV_SendUserReg(&msg);
            sv_gpNewUserMsgs = pTemp;
        }
        host_client->hasusrmsgs = 1;
        Netchan_CreateFragments(&host_client->netchan, &msg);
        Netchan_FragSend(&host_client->netchan);
        SZ_Clear_inl(&msg);
    }
    HPAK_FlushHostQueue();
    if (!strcmp_(com_gamedir, "cstrike")) g_eGameType = 1;
    Log_Printf("Started map \"%s\" (CRC \"%i\")\n", sv.name, sv.worldmapCRC);
    free(data);
}

/* 09FEC0: SV_ServerDeactivate */
void SV_ServerDeactivate(void)
{
    gGlobalVariables.time = sv.time;
    if (svs.dll_initialized && sv.active) gEntityInterface.pfnServerDeactivate();
}

GLOBAL(int, gl_servercount);                /* 551D98 */
GLOBAL(float, scr_centertime_off);          /* 6CE280 */
GLOBAL(int, current_skill);                 /* 6CDFE8 */
GLOBAL(cvar_t, skill);                      /* 377DE8 */
GLOBAL(char *, pr_null_string);             /* 3791F0 */
GLOBAL(int, loadscreen_count);              /* 37A5B8 */
GLOBAL(char, localmodels[512][5]);          /* 637200: "*1", "*2" ... */
GLOBAL(int, con_visible);                   /* 551910 */
GLOBAL(byte, sv_areanodes[0x400]);          /* 5E0F80 */
GLOBAL(int, sv_numareanodes);               /* 5E1380 */
GLOBAL(edict_t **, g_moved_edict);          /* 5EF7A8 */
GLOBAL(vec3_t *, g_moved_from);             /* 5EF7AC */
#define FATPNTS 2

/* 09FEF0: SV_SpawnServer: starts a level; 0 when its map cannot be loaded */
qboolean SV_SpawnServer(char *server, char *startspot)
{
    char oldname[64];
    client_t *cl;
    const char *hostname;
    edict_t *ent;
    int i;
    if (sv.active && svs.maxclients > 1) {      /* the players leave the old level */
        for (i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++) {
            if (!CLIENT_IN_USE(cl) || !cl->edict || cl->edict->free) continue;
            if (cl->edict->pvPrivateData) gEntityInterface.pfnClientDisconnect(cl->edict);
            else Con_Printf("Skipping reconnect on %s, no pvPrivateData\n", cl->name);
        }
    }
    if (!svs.log.file) Log_Open();
    Log_Printf("Loading map \"%s\"\n", server);
    Log_PrintServerVars();
    NET_Config(svs.maxclients > 1);
    hostname = Cvar_VariableString_inl("hostname");
    if (hostname && !*hostname) Cvar_Set_inl("hostname", "Half-Life");
    scr_centertime_off = 0;
    svs.spawncount++;
    gl_servercount = svs.spawncount;
    if (coop.value != 0.0f) Cvar_SetValue("deathmatch", 0.0f);
    current_skill = Q_ftol(skill.value + 0.5);
    if (current_skill < 0) current_skill = 0;
    else if (current_skill > 3) current_skill = 3;
    Cvar_SetValue("skill", current_skill);
    HPAK_CheckSize("custom");
    oldname[0] = 0;
    Q_strncpy(oldname, sv.name, sizeof(oldname));
    Host_ClearMemory();
    for (i = 0, cl = svs.clients; i < svs.maxclientslimit; i++, cl++) SV_ClearFrames(&cl->frames);
    SV_UPDATE_BACKUP = svs.maxclients == 1 ? 8 : 16;
    SV_UPDATE_MASK = SV_UPDATE_BACKUP - 1;
    SV_AllocClientFrames();
    memset(&sv, 0, sizeof(sv));
    Q_strncpy(sv.oldname, oldname, sizeof(sv.oldname));
    Q_strncpy(sv.name, server, sizeof(sv.name));
    if (startspot) Q_strncpy(sv.startspot, startspot, sizeof(sv.startspot));
    else sv.startspot[0] = 0;
    pr_strings = pr_null_string;
    gGlobalVariables.pStringBase = pr_strings;
    if (svs.maxclients == 1) Cvar_SetValue("sv_clienttrace", 1.0f);
    sv.max_edicts = svs.maxclients * 15 + 785;  /* 800 for one player */
    if (g_moved_edict) free(g_moved_edict);
    if (g_moved_from) free(g_moved_from);
    g_moved_edict = 0;
    g_moved_from = 0;
    SV_ReallocateDynamicData();
    gGlobalVariables.maxEntities = sv.max_edicts;
    sv.edicts = Hunk_Alloc(sv.max_edicts * sizeof(edict_t));
    sv.baselines = Hunk_Alloc(sv.max_edicts * sizeof(entity_state_t));
    sv.datagram.buffername = "Server Datagram";
    sv.datagram.data = sv.datagram_buf;
    sv.datagram.maxsize = sizeof(sv.datagram_buf);
    sv.datagram.cursize = 0;
    sv.reliable_datagram.buffername = "Server Reliable Datagram";
    sv.reliable_datagram.data = sv.reliable_datagram_buf;
    sv.reliable_datagram.maxsize = sizeof(sv.reliable_datagram_buf);
    sv.reliable_datagram.cursize = 0;
    sv.multicast.buffername = "Server Multicast Buffer";
    sv.multicast.data = sv.multicast_buf;
    sv.multicast.maxsize = sizeof(sv.multicast_buf);
    sv.spectator.buffername = "Server Spectator Buffer";
    sv.spectator.data = sv.spectator_buf;
    sv.spectator.maxsize = sizeof(sv.spectator_buf);
    sv.signon.buffername = "Server Signon Buffer";
    sv.signon.data = sv.signon_buf;
    sv.signon.maxsize = sizeof(sv.signon_buf);
    sv.signon.cursize = 0;
    sv.num_edicts = svs.maxclients + 1;
    for (i = 0; i < svs.maxclients; i++) svs.clients[i].edict = &sv.edicts[i + 1];
    gGlobalVariables.maxClients = svs.maxclients;
    sv.state = SS_LOADING;
    sv.paused = 0;
    sv.time = 1.0;
    gGlobalVariables.time = 1.0f;
    _snprintf(sv.modelname, sizeof(sv.modelname), "maps/%s.bsp", server);
    loadscreen_count = 0;
    XPR_LoadMapTextures(server);
    sv.worldmodel = Mod_LoadModel(Mod_FindName(sv.modelname, 0), 0, 0);
    if (!sv.worldmodel) {
        Con_Printf("Couldn't spawn server %s\n", sv.modelname);
        sv.active = 0;
        return 0;
    }
    Sequence_PurgeEntries(0);
    Sequence_ParseFile(server, 0);
    SV_InstallSecurityModules();
    if (svs.maxclients > 1) {
        sv.worldmapCRC = -1;
        CM_CalcPAS(sv.worldmodel);
    } else
        sv.worldmapCRC = 0;
    sv.models[1] = sv.worldmodel;
    SV_InitBoxHull();                       /* SV_ClearWorld */
    memset(sv_areanodes, 0, sizeof(sv_areanodes));
    sv_numareanodes = 0;
    SV_CreateAreaNode(0, sv.worldmodel->mins, sv.worldmodel->maxs);
    sv.sound_precache[0] = pr_strings;
    sv.model_precache[0] = pr_strings;
    sv.model_precache[1] = sv.modelname;
    sv.model_precache_flags[1] |= RES_FATALIFMISSING;
    sv.generic_precache[0] = pr_strings;
    for (i = 1; i < Mod_NumSubmodels(sv.worldmodel); i++) {
        sv.model_precache[i + 1] = localmodels[i];
        sv.models[i + 1] = Mod_LoadModel(Mod_FindName(localmodels[i], 0), 0, 0);
        sv.model_precache_flags[i + 1] |= RES_FATALIFMISSING;
    }
    ent = sv.edicts;                        /* the world */
    memset(&ent->v, 0, sizeof(ent->v));
    ent->free = 0;
    ent->v.model = (char *)sv.worldmodel - pr_strings;
    ent->v.modelindex = 1;
    ent->v.solid = SOLID_BSP;
    ent->v.movetype = MOVETYPE_PUSH;
    if (coop.value != 0.0f) gGlobalVariables.coop = coop.value;
    else gGlobalVariables.deathmatch = deathmatch.value;
    gGlobalVariables.serverflags = svs.serverflags;
    gGlobalVariables.mapname = sv.name - pr_strings;
    gGlobalVariables.startspot = sv.startspot - pr_strings;
    allow_cheats = 0;
    SV_SetMoveVars();
    con_visible = 0;
    return 1;
}
