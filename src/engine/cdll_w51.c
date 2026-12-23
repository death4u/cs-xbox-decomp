/* cdll_w51.c - cl_enginefunc_t entries of the engine (GoldSrc cl_game.c / cdll_int.c) (agent w51) */
#include "cdll_w51.h"

/* 01BE90: pfnGetScreenInfo */
int pfnGetScreenInfo(w51_screeninfo_t *pscrinfo)
{
    engdst_pfnGetScreenInfo(&pscrinfo);
    if (!pscrinfo || pscrinfo->iSize != (int)sizeof(w51_screeninfo_t)) return 0;
    pscrinfo->iWidth = vid_width;
    pscrinfo->iHeight = vid_height;
    pscrinfo->iFlags = 1;                     /* SCRINFO_SCREENFLASH */
    pscrinfo->iCharHeight = Draw_GetCharWidths(pscrinfo->charWidths);
    return sizeof(w51_screeninfo_t);
}

/* 01BEF0: pfnRegisterVariable (a new HUD cvar: FCVAR_CLIENTDLL is added) */
cvar_t *pfnRegisterVariable(const char *name, const char *value, int flags)
{
    cvar_t *cv;
    engdst_pfnRegisterVariable(&name, &value, &flags);
    g_nZoneAllocs++;
    /* the format wants a file and line first: the original passes only the size and the count */
    Mem_DPrintf(2, "%s(%d): ZONE alloc (%d bytes) - now %d zone allocation(s)\n", 0x14, g_nZoneAllocs);
    cv = malloc(sizeof *cv);
    cv->name = 0; cv->string = 0; cv->flags = 0; cv->value = 0; cv->next = 0;
    cv->name = name;
    cv->string = (char *)value;
    cv->flags = flags;
    cv->flags = flags | 0x10;                 /* FCVAR_CLIENTDLL */
    Cvar_RegisterVariable(cv);
    return cv;
}

/* 01BF70: pfnGetCvarFloat */
float pfnGetCvarFloat(const char *name)
{
    cvar_t *cv;
    engdst_pfnGetCvarFloat(&name);
    cv = Cvar_FindVar(name);
    if (cv) return cv->value;
    return 0.0f;
}

/* 01BFA0: pfnGetCvarString */
char *pfnGetCvarString(const char *name)
{
    cvar_t *cv;
    engdst_pfnGetCvarString(&name);
    cv = Cvar_FindVar(name);
    if (cv) return cv->string;
    return 0;
}

/* 01BFD0: pfnAddCommand */
int pfnAddCommand(const char *name, void (*fn)(void))
{
    engdst_pfnAddCommand(&name, &fn);
    Cmd_AddMallocCommand(name, fn, 1);        /* FCMD_HUD_COMMAND */
    return 1;
}

/* 01C000: pfnServerCmd ("cmd <text>" on the reliable channel) */
int pfnServerCmd(const char *cmd)
{
    char buf[2048];
    engdst_pfnServerCmd(&cmd);
    Q_snprintf(buf, sizeof buf, "cmd %s", cmd);
    Cmd_TokenizeString(buf);
    return Cmd_ForwardToServerInternal(cls_netchan_message);
}

/* 01C070: pfnServerCmdUnreliable (the same through cls.datagram) */
int pfnServerCmdUnreliable(const char *cmd)
{
    char buf[2048];
    engdst_pfnServerCmdUnreliable(&cmd);
    Q_snprintf(buf, sizeof buf, "cmd %s", cmd);
    Cmd_TokenizeString(buf);
    return Cmd_ForwardToServerInternal(cls_datagram);
}

/* 01C0E0: pfnClientCmd */
int pfnClientCmd(const char *cmd)
{
    engdst_pfnClientCmd(&cmd);
    if (!cmd) return 0;
    Cbuf_AddText(cmd);
    Cbuf_AddText("\n");
    return 1;
}

/* 01C120: pfnHookUserMsg */
int pfnHookUserMsg(const char *name, void *pfn)
{
    engdst_pfnHookUserMsg(&name, &pfn);
    return HookServerMsg(name, pfn) != 0;
}

/* 01C150: CL_FindPlayerByUserID (esi = userid): the 1-based slot of the player with that user id, or -1 */
int CL_FindPlayerByUserID(int userid)
{
    int i = 0;
    while (i < cl_maxclients) {
        i++;
        if (w51_cl_players[i - 1].userid == userid) return i;
    }
    return -1;
}

/* 01C180: pfnGetPlayerInfo */
void pfnGetPlayerInfo(int ent_num, w51_hud_player_info_t *pinfo)
{
    w51_player_info_t *pl;
    engdst_pfnGetPlayerInfo(&ent_num, &pinfo);
    if (ent_num > cl_maxclients || ent_num < 1 || !w51_cl_players[ent_num - 1].name[0]) {
        pinfo->name = 0;
        return;
    }
    ent_num--;
    pl = &w51_cl_players[ent_num];
    pinfo->name = pl->name;
    pinfo->ping = (short)pl->ping;
    pinfo->spectator = (unsigned char)pl->spectator;
    pinfo->packetloss = (unsigned char)pl->packet_loss;
    pinfo->thisplayer = ent_num == cl_playernum;
    pinfo->topcolor = (short)pl->topcolor;
    pinfo->bottomcolor = (short)pl->bottomcolor;
    pinfo->model = pl->model;
}

static float w51_clamp_volume(float volume)
{
    xreal v = volume > 0.0 ? (xreal)volume : 0.0;
    if (v >= 1.0) v = 1.0;
    return (float)v;
}

/* 01C2A0: pfnPlaySoundByNameEx (the volume clamped to 0..1; only while sound runs and the 37B100 value is 0) */
void pfnPlaySoundByNameEx(const char *name, float volume, int positional)
{
    void *sfx;
    engdst_pfnPlaySoundByName(&name, &volume);
    volume = w51_clamp_volume(volume);
    if (sound_started && w51_cl_paused_f == 0.0f) {
        sfx = S_FindName(name, 0);
        if (sfx) S_StartDynamicSound(cl_viewentity, 3, sfx, r_origin, volume, 1.0f, 100, positional);
    }
}

/* 01C350: pfnPlaySoundByIndexEx */
void pfnPlaySoundByIndexEx(int index, float volume, int positional)
{
    engdst_pfnPlaySoundByIndex(&index, &volume);
    volume = w51_clamp_volume(volume);
    if (index <= 0x200 && index >= 0)
        S_StartDynamicSound(cl_viewentity, 3, cl_sound_precache[index], r_origin, volume, 1.0f, 100, positional);
}

/* 01C3E0: pfnPlaySoundByName */
void pfnPlaySoundByName(const char *name, float volume)
{
    pfnPlaySoundByNameEx(name, volume, 1);
}

/* 01C400: pfnPlaySoundByIndex */
void pfnPlaySoundByIndex(int index, float volume)
{
    pfnPlaySoundByIndexEx(index, volume, 1);
}

/* 01C420: pfnPlaySoundByNameAtLocation (a sfx_t made on the stack: name, then the cache pointer and servercount) */
void pfnPlaySoundByNameAtLocation(const char *name, float volume, float *origin)
{
    struct { char name[64]; int cache, servercount; } sfx;
    char *d;
    const char *s;
    engdst_pfnPlaySoundByNameAtLocation(&name, &volume, &origin);
    volume = w51_clamp_volume(volume);
    sfx.cache = 0;
    sfx.servercount = 0;
    for (d = sfx.name, s = name; (*d++ = *s++); ) ;
    S_StartDynamicSound(cl_viewentity, 0, (const char *)&sfx, origin, volume, 1.0f, 100, 1);
}

/* 01C4D0: pfnDrawConsoleStringLen (the localized text's extent in font 1) */
void pfnDrawConsoleStringLen(const char *string, int *length, int *height)
{
    const unsigned short *text;
    float a, b;
    int key;
    engdst_pfnDrawConsoleStringLen(&string, &length, &height);
    text = UI_Localize(string);
    key = 1;
    if (!g_bFontsLoaded) LoadFonts();
    Font_GetTextExtent(*FontMap_Index(g_FontMap, &key), text, &a, &b, 1);
    *length = Q_ftol(a);
    key = 1;
    if (!g_bFontsLoaded) LoadFonts();
    Font_GetTextExtent(*FontMap_Index(g_FontMap, &key), text, &b, &a, 1);
    *height = Q_ftol(a);
}

/* 01C590: pfnConsolePrint */
void pfnConsolePrint(const char *string)
{
    engdst_pfnConsolePrint(&string);
    Con_Printf("%s", string);
}

/* 01C5B0: pfnCenterPrint (calls the ConsolePrint hook) */
void pfnCenterPrint(const char *string)
{
    engdst_pfnConsolePrint(&string);
    SCR_CenterPrint(string);
}

/* 01CDD0: COM_ParseFile */
char *COM_ParseFile(char *data, char *token)
{
    char *ret, *s;
    engdst_COM_ParseFile(&data, &token);
    ret = eng_COM_Parse(data);
    for (s = eng_com_token; *s; s++) *token++ = *s;
    *token = 0;
    return ret;
}

/* 01D160: GetWindowCenterX */
int GetWindowCenterX(void)
{
    engdst_GetWindowCenterX();
    return window_center_x;
}

/* 01D170: GetWindowCenterY */
int GetWindowCenterY(void)
{
    engdst_GetWindowCenterY();
    return window_center_y;
}

/* 01D180: GetViewAngles */
void GetViewAngles(float *va)
{
    engdst_GetViewAngles(&va);
    va[0] = cl_viewangles[0];
    va[1] = cl_viewangles[1];
    va[2] = cl_viewangles[2];
}

/* 01D1C0: SetViewAngles */
void SetViewAngles(float *va)
{
    engdst_SetViewAngles(&va);
    cl_viewangles[0] = va[0];
    cl_viewangles[1] = va[1];
    cl_viewangles[2] = va[2];
}

/* 01D1F0: GetMaxClients */
int GetMaxClients(void)
{
    engdst_GetMaxClients();
    return cl_maxclients;
}

/* 01D200: PhysInfo_ValueForKey */
char *PhysInfo_ValueForKey(const char *key)
{
    engdst_PhysInfo_ValueForKey(&key);
    return Info_ValueForKey(cls_physinfo, key);
}

/* 01D220: ServerInfo_ValueForKey */
char *ServerInfo_ValueForKey(const char *key)
{
    engdst_ServerInfo_ValueForKey(&key);
    return Info_ValueForKey(cl_serverinfo, key);
}

/* 01D240: GetMousePosition (no mouse on the Xbox: the centre of 640x480) */
void GetMousePosition(int *mx, int *my)
{
    engdst_GetMousePosition(&mx, &my);
    *mx = 320;
    *my = 240;
}

/* 01D270: IsNoClipping (the local player's movetype in the current frame is MOVETYPE_NOCLIP) */
int IsNoClipping(void)
{
    engdst_IsNoClipping();
    return w51_cl_frames_pm[cl_parsecountmod * 0x1B60 + cl_playernum * 0xFB] == 8;
}

/* 01D2B0: GetLocalPlayer */
void *GetLocalPlayer(void)
{
    engdst_GetLocalPlayer();
    if (!cl_entities) return 0;
    return cl_entities + (cl_playernum + 1) * 0x74C;
}

/* 01D2E0: GetViewModel */
void *GetViewModel(void)
{
    engdst_GetViewModel();
    return cl_viewent;
}

/* 01D2F0: GetEntityByIndex */
void *GetEntityByIndex(int idx)
{
    engdst_GetEntityByIndex(&idx);
    if (idx >= 0 && idx < cl_max_edicts) return cl_entities + idx * 0x74C;
    return 0;
}

/* 01D320: GetClientTime */
double GetClientTime(void)
{
    engdst_GetClientTime();
    return cl_time;
}

/* 01D330: hudGetClientOldTime */
double hudGetClientOldTime(void)
{
    return cl_oldtime;
}

/* 01D340: hudGetServerGravityValue */
float hudGetServerGravityValue(void)
{
    return w51_gravity;
}

/* 01D350: CL_LoadModel (the precached model of that name; Q_strcasecmp inlined) */
void *CL_LoadModel(const char *modelname, int *index)
{
    int i = 1, n;
    const char *s = w51_cl_model_precache[0];
    void *mod;
    engdst_CL_LoadModel(&modelname, &index);
    while (s) {
        const char *a = modelname;
        for (n = 99999; ; ) {
            int c1 = *a++, c2 = *s++;
            n--;
            if (c1 != c2) {
                if (c1 >= 'a' && c1 <= 'z') c1 -= 'a' - 'A';
                if (c2 >= 'a' && c2 <= 'z') c2 -= 'a' - 'A';
                if (c1 != c2) break;
            }
            if (!c1 || !n) {
                mod = CL_GetModelByIndex(i);
                if (index) *index = i;
                return mod;
            }
        }
        s = w51_cl_model_precache[i++];
    }
    if (index) *index = -1;
    return 0;
}

/* 01D410: CL_CreateVisibleEntity (ET_BEAM entities go to the beam list) */
int CL_CreateVisibleEntity(int type, void *ent)
{
    g_bClientDllCall = 1;
    engdst_CL_CreateVisibleEntity(&type, &ent);
    g_bClientDllCall = 0;
    if (type == 3) {
        if (cl_numbeamentities < 0x40) {
            cl_beamentities[cl_numbeamentities++] = ent;
            return 1;
        }
    } else if (cl_numvisedicts < 0x200) {
        g_worldEntities[cl_numvisedicts++] = ent;
        return 1;
    }
    return 0;
}

/* 01D490: GetSpritePointer (the model of HUD sprite handle hspr) */
void *GetSpritePointer(int hspr)
{
    engdst_GetSpritePointer(&hspr);
    hspr--;
    if (hspr >= 0 && hspr < nSprites && gpSprites + hspr * 0xC)
        return *(void **)(gpSprites + hspr * 0xC);
    return 0;
}

/* 01D4D0: pfnPrecacheEvent (the 1-based index of the event script of that name, 0 if not precached) */
unsigned short pfnPrecacheEvent(int type, const char *name)
{
    char **ev = &w51_cl_event_names;
    unsigned short i = 1;
    engdst_pfnPrecacheEvent(&type, &name);
    for (; *ev; ev += 4, i++)
        if (!Q_strncasecmp(name, *ev, 99999)) return i;
    return 0;
}

/* 01D530: pfnPlaybackEvent (a client-side event of the local player: queued, and recorded into a demo) */
void pfnPlaybackEvent(int flags, const void *pInvoker, unsigned short eventindex, float delay, float *origin, float *angles,
    float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2)
{
    w51_event_args_t args;
    engdst_pfnPlaybackEvent(&flags, &pInvoker, &eventindex, &delay, &origin, &angles, &fparam1, &fparam2, &iparam1,
                            &iparam2, &bparam1, &bparam2);
    if (flags & 0x20) return;                 /* FEV_SERVER */
    memset(&args, 0, sizeof args);
    args.origin[0] = origin[0]; args.origin[1] = origin[1]; args.origin[2] = origin[2];
    args.angles[0] = angles[0]; args.angles[1] = angles[1]; args.angles[2] = angles[2];
    args.velocity[0] = cl_simvel[0]; args.velocity[1] = cl_simvel[1]; args.velocity[2] = cl_simvel[2];
    args.fparam1 = fparam1;
    args.fparam2 = fparam2;
    args.bparam1 = bparam1;
    args.bparam2 = bparam2;
    args.entindex = cl_playernum + 1;
    args.iparam1 = iparam1;
    args.ducking = cl_usehull == 1;
    args.iparam2 = iparam2;
    CL_QueueEvent(flags, eventindex, delay, &args);
    if (cls_demorecording) CL_WriteDemoEvent(flags, eventindex, delay, &args);
}

/* 01D6D0: pfnWeaponAnim */
void pfnWeaponAnim(int sequence, int body)
{
    engdst_pfnWeaponAnim(&sequence, &body);
    cl_weaponsequence = sequence;
    cl_weaponstarttime = 0;
    cl_viewent_body = body;
    if (cls_demorecording) CL_WriteDemoWeaponAnim(sequence, body);
}

/* 01D720: GetClientMaxspeed */
float GetClientMaxspeed(void)
{
    engdst_GetClientMaxspeed();
    return cl_maxspeed;
}

/* 01D730: pfnGetGameDirectory */
char *pfnGetGameDirectory(void)
{
    engdst_pfnGetGameDirectory();
    return com_gamedir;
}

/* 01D740: pfnGetLevelName ("" until connected) */
const char *pfnGetLevelName(void)
{
    engdst_pfnGetLevelName();
    return cls_state < 3 ? "" : cl_levelname;
}

/* 01D760: pfnGetScreenFade */
void pfnGetScreenFade(int *fade)
{
    int i;
    engdst_pfnGetScreenFade(&fade);
    for (i = 0; i < 6; i++) fade[i] = cl_sf[i];
}

/* 01D7B0: pfnSetScreenFade */
void pfnSetScreenFade(int *fade)
{
    int i;
    engdst_pfnSetScreenFade(&fade);
    for (i = 0; i < 6; i++) cl_sf[i] = fade[i];
}

/* 01D800: CheckParm (the command line argument after parm, if asked) */
void CheckParm(const char *parm, char **ppnext)
{
    int i;
    engdst_CheckParm(&parm, &ppnext);
    i = COM_CheckParm(parm);
    if (!ppnext) return;
    if (i && i < com_argc - 1) { *ppnext = com_argv[i + 1]; return; }
    *ppnext = 0;
}

/* 01D850: COM_AddAppDirectoryToSearchPath (the Xbox build adds the base directory as "PLATFORM") */
void COM_AddAppDirectoryToSearchPath(const char *basedir, const char *appname)
{
    typedef void (FS_THISCALL *fs_addsearchpath_t)(IFileSystem *fs, const char *path, const char *pathID);
    engdst_COM_AddAppDirectoryToSearchPath(&basedir, &appname);
    ((fs_addsearchpath_t)((void *const *)g_pFileSystem->vtbl)[0x10 / 4])(g_pFileSystem, basedir, "PLATFORM");
}

/* 01D880: pfnCOM_ExpandFilename (cl_enginefunc_t COM_ExpandFilename: the expanded name, '/' turned into '\') */
int pfnCOM_ExpandFilename(const char *filename, char *nameOutBuffer, int nameOutBufferSize)
{
    char buf[512], *s, *d;
    int n;
    engdst_COM_ExpandFilename(&filename, &nameOutBuffer, &nameOutBufferSize);
    d = buf;
    if (*filename) {
        const char *p = filename;
        n = 511;
        do {
            if (n-- == 0) break;
            *d++ = *p++;
        } while (*p);
        if (n < 1) goto copied;
    }
    *d = 0;
copied:
    buf[511] = 0;
    if (!COM_ExpandFilename(buf)) return 0;
    for (s = buf; *s; s++)
        if (*s == '/') *s = '\\';
    s = buf; d = nameOutBuffer; n = nameOutBufferSize;
    while (*s) {
        if (n == 0) break;
        n--;
        *d++ = *s++;
    }
    if (n > 0) *d = 0;
    nameOutBuffer[nameOutBufferSize - 1] = 0;
    return 1;
}

/* 01D9A0: PlayerInfo_ValueForKey */
const char *PlayerInfo_ValueForKey(int playerNum, const char *key)
{
    engdst_PlayerInfo_ValueForKey(&playerNum, &key);
    if (playerNum > cl_maxclients || playerNum < 1 || !w51_cl_players[playerNum - 1].name[0]) return 0;
    return Info_ValueForKey(w51_cl_players[playerNum - 1].userinfo, key);
}

/* 01DA00: PlayerInfo_SetValueForKey (the local user info) */
void PlayerInfo_SetValueForKey(const char *key, const char *value)
{
    engdst_PlayerInfo_SetValueForKey(&key, &value);
    Info_SetValueForStarKey(cls_userinfo, key, value, 0x100);
}

/* 01DA30: GetPlayerUniqueID (the 16-byte hashed CD key of a player) */
int GetPlayerUniqueID(int iPlayer, char playerID[16])
{
    w51_player_info_t *pl;
    engdst_GetPlayerUniqueID(&iPlayer, &playerID);
    iPlayer--;
    if (iPlayer < 0 || iPlayer >= cl_maxclients) return 0;
    pl = &w51_cl_players[iPlayer];
    if (!pl->userinfo[0] || !pl->name[0]) return 0;
    ((int *)playerID)[0] = ((int *)(pl->rest + 0x238 - 0x178))[0];
    ((int *)playerID)[1] = ((int *)(pl->rest + 0x238 - 0x178))[1];
    ((int *)playerID)[2] = ((int *)(pl->rest + 0x238 - 0x178))[2];
    ((int *)playerID)[3] = ((int *)(pl->rest + 0x238 - 0x178))[3];
    return 1;
}

/* 01DAA0: GetTrackerIDForPlayer (no range check) */
int GetTrackerIDForPlayer(int playerSlot)
{
    w51_player_info_t *pl;
    engdst_GetTrackerIDForPlayer(&playerSlot);
    pl = &w51_cl_players[playerSlot - 1];
    if (pl->userinfo[0] && pl->name[0]) return *(int *)(pl->rest + 0x248 - 0x178);
    return 0;
}

/* 01DAE0: GetPlayerForTrackerID (the 1-based slot, 0 if none; the loop ends at 77B9FF, so only the first 17 slots
 * are searched) */
int GetPlayerForTrackerID(int trackerID)
{
    int i;
    engdst_GetPlayerForTrackerID(&trackerID);
    for (i = 0; i < 17; i++) {
        w51_player_info_t *pl = &w51_cl_players[i];
        if (pl->userinfo[0] && pl->name[0] && *(int *)(pl->rest + 0x248 - 0x178) == trackerID) return i + 1;
    }
    return 0;
}

/* 01DB30: GetFirstCvarPtr */
void *GetFirstCvarPtr(void)
{
    return cvar_vars;
}

/* 01DB40: GetFirstCmdFunctionHandle */
void *GetFirstCmdFunctionHandle(void)
{
    return cmd_functions;
}

/* 01DB50: GetNextCmdFunctionHandle */
void *GetNextCmdFunctionHandle(void *cmd)
{
    return ((void **)cmd)[1];
}

/* 01C5D0: ClientDLL_Init (the client DLL is linked in: the path is built and expanded, but nothing is loaded) */
void ClientDLL_Init(void)
{
    char szDllName[512], szDllPath[512], *p;
    int i;
    g_bClientDllCall = 1;
    Q_snprintf(szDllName, sizeof szDllName, "cl_dlls\\client.dll");
    if (g_bShutdownHook) ClientDLL_Shutdown();
    for (p = szDllName; *p; p++)
        if (*p == '/') *p = '\\';
    for (i = 0; (szDllPath[i] = szDllName[i]); i++) ;
    COM_ExpandFilename(szDllPath);
    for (p = szDllPath; *p; p++)
        if (*p == '/') *p = '\\';
    w51_cldll_785794 = 0;
    ClientDLL_LoadFuncs();
    HookServerMsg("ScreenShake", (void *)V_ScreenShake);
    HookServerMsg("ScreenFade", (void *)V_ScreenFade);
    cl_funcs.pInitFunc(cl_enginefuncs, 7);
    if (cl_funcs.pClientMoveInit) cl_funcs.pClientMoveInit(g_clmove);
    CL_InitPlayerHulls();
    g_bClientDllCall = 0;
}

/* 01C6F0: ClientDLL_LoadFuncs (the client DLL's exports, linked statically) */
void ClientDLL_LoadFuncs(void)
{
    void **f = (void **)&cl_funcs;
    w51_cldll_551850 = 0;
    g_bShutdownHook = 1;
    f[0x00 / 4] = (void *)Initialize;
    f[0x08 / 4] = (void *)HUD_VidInit;
    f[0x04 / 4] = (void *)HUD_Init;
    f[0x0C / 4] = (void *)HUD_Redraw;
    f[0x10 / 4] = (void *)HUD_UpdateClientData;
    f[0x14 / 4] = (void *)HUD_Reset;
    f[0x18 / 4] = (void *)HUD_PlayerMove;
    f[0x1C / 4] = (void *)HUD_PlayerMoveInit;
    f[0x20 / 4] = (void *)HUD_PlayerMoveTexture;
    f[0x24 / 4] = (void *)XUI_InGameDoNothing;          /* IN_ActivateMouse */
    f[0x28 / 4] = (void *)ClientDLL_DeactivateMouse;    /* (calls this slot itself) */
    f[0x2C / 4] = (void *)XUI_InGameDoNothing;          /* IN_MouseEvent */
    f[0x30 / 4] = (void *)ClientDLL_ClearStates;
    f[0x34 / 4] = (void *)XUI_InGameDoNothing;          /* IN_Accumulate */
    f[0x38 / 4] = (void *)CL_CreateMove;
    f[0x3C / 4] = (void *)CL_IsThirdPerson;
    f[0x40 / 4] = (void *)CL_CameraOffset;
    f[0x48 / 4] = (void *)CAM_Think;
    f[0x44 / 4] = (void *)KB_Find;
    f[0x4C / 4] = (void *)V_CalcRefdef;
    f[0x50 / 4] = (void *)HUD_AddEntity;
    f[0x54 / 4] = (void *)HUD_CreateEntities;
    f[0x58 / 4] = (void *)HUD_DrawNormalTriangles;
    f[0x5C / 4] = (void *)HUD_DrawTransparentTriangles;
    f[0x60 / 4] = (void *)HUD_StudioEvent;
    f[0x68 / 4] = (void *)HUD_Shutdown;
    f[0x6C / 4] = (void *)HUD_TxferLocalOverrides;
    f[0x70 / 4] = (void *)HUD_ProcessPlayerState;
    f[0x74 / 4] = (void *)HUD_TxferPredictionData;
    f[0x78 / 4] = (void *)Demo_ReadBuffer;
    f[0x7C / 4] = (void *)HUD_ConnectionlessPacket;
    f[0x80 / 4] = (void *)HUD_GetHullBounds;
    f[0x84 / 4] = (void *)HUD_Frame;
    f[0x88 / 4] = (void *)HUD_Key_Event;
    f[0x64 / 4] = (void *)HUD_PostRunCmd;
    f[0x8C / 4] = (void *)HUD_TempEntUpdate;
    f[0x90 / 4] = (void *)stub_PrecacheModel;           /* HUD_GetUserEntity */
    f[0x94 / 4] = (void *)HUD_VoiceStatus;
    f[0x98 / 4] = (void *)HUD_DirectorMessage;
    f[0x9C / 4] = (void *)HUD_GetStudioModelInterface;
}

/* 01C8A0: ClientDLL_PostRunCmd (edx = runfuncs, ecx = random_seed); without the client DLL, client weapons are off */
void ClientDLL_PostRunCmd(void *from, void *to, void *cmd, int runfuncs, double time, unsigned int random_seed)
{
    g_bClientDllCall = 1;
    if (cl_funcs.pPostRunCmd) {
        cl_funcs.pPostRunCmd(from, to, cmd, runfuncs, time, random_seed);
        g_bClientDllCall = 0;
        return;
    }
    if (w51_cl_lw_value != 0.0f) Cvar_SetValue("cl_lw", 0);
    g_bClientDllCall = 0;
}

/* 01C910: ClientDLL_AddEntity (edi = type, esi = ent): the client DLL decides, then (spectators) a PVS check */
int ClientDLL_AddEntity(int type, void *ent)
{
    unsigned char *e = ent;
    unsigned char *mod;
    float mins[3], maxs[3];
    if (!cl_funcs.pAddEntity) return 0;
    mod = *(unsigned char **)(e + 0x70C);
    if (!cl_funcs.pAddEntity(type, ent, mod ? (const char *)mod : "")) return 0;
    g_pfnHook378620();
    if (cls_spectator && !CL_IsDevOverviewMode() && type != 2) {
        if (type == 3) goto beam;
        if (e[0x206] != 0xC) {
            const float *org = (const float *)(e + 0x6C0);
            mins[0] = *(float *)(mod + 0x54) + org[0];
            maxs[0] = *(float *)(mod + 0x60) + org[0];
            mins[1] = *(float *)(mod + 0x58) + org[1];
            maxs[1] = *(float *)(mod + 0x64) + org[1];
            mins[2] = *(float *)(mod + 0x5C) + org[2];
            maxs[2] = *(float *)(mod + 0x68) + org[2];
            if (!PVSNode(*(void **)(cl_worldmodel + 0xA4), mins, maxs)) return 0;
        }
    }
    if (type == 3) {
beam:
        if (cl_numbeamentities >= 0x40) return 0;
        cl_beamentities[cl_numbeamentities++] = ent;
        return 1;
    }
    if (cl_numvisedicts >= 0x200) return 0;
    g_worldEntities[cl_numvisedicts++] = ent;
    return 1;
}

/* 01CA40: ClientDLL_Shutdown */
void ClientDLL_Shutdown(void)
{
    w51_usermsg_t *m, *next;
    int i;
    NetAPI_CancelAllRequests();
    NetAPI_ClearResponses();
    SPR_Shutdown();
    if (cl_funcs.pShutdown) cl_funcs.pShutdown();
    for (i = 0; i < 0x2B; i++) ((void **)&cl_funcs)[i] = 0;
    Cvar_RemoveHudCvars();
    Cmd_RemoveMallocedCommands(1);
    if ((m = gClientUserMsgs)) {
        do {
            next = m->next;
            free(m);
            m = next;
        } while (next);
        gClientUserMsgs = 0;
    }
    g_bShutdownHook = 0;
    w51_cldll_551850 = 0;
}

/* 01CAC0: ClientDLL_HudVidInit (the HUD sprite list is made here the first time) */
void ClientDLL_HudVidInit(void)
{
    int i;
    if (!cl_funcs.pHudVidInitFunc)
        Sys_Error("\\Counter-Strike XBox\\GOLDSRC-XBOX\\engine\\cdll_int.c, line %d: could not link client DLL for HUD Vid initialization", 0x401);
    g_bClientDllCall = 1;
    if (!gpSprites) {
        gCrosshair = 0;
        nSprites = 0x80;
        gpSprites = malloc(0x600);
        for (i = 0; i < 0x180; i++) ((int *)gpSprites)[i] = 0;
        gpSprite = 0;
    }
    cl_funcs.pHudVidInitFunc();
    g_bClientDllCall = 0;
}

/* 01CB40: ClientDLL_HudInit (and the client's studio model interface) */
void ClientDLL_HudInit(void)
{
    if (!cl_funcs.pHudInitFunc)
        Sys_Error("\\Counter-Strike XBox\\GOLDSRC-XBOX\\engine\\cdll_int.c, line %d: could not link client DLL for HUD initialization", 0x416);
    g_bClientDllCall = 1;
    cl_funcs.pHudInitFunc();
    pStudioAPI = w51_studioapi_default;
    if (g_bShutdownHook && cl_funcs.pStudioInterface && !cl_funcs.pStudioInterface(1, &pStudioAPI, w51_studio_engine_api))
        pStudioAPI = w51_studioapi_default;
    r_righthand = Cvar_FindVar("cl_righthand");
    g_bClientDllCall = 0;
}

/* 01CBD0: ClientDLL_Frame */
void ClientDLL_Frame(double time)
{
    if (g_bShutdownHook && cl_funcs.pHudFrame) {
        g_bClientDllCall = 1;
        cl_funcs.pHudFrame(time);
        g_bClientDllCall = 0;
    }
}

/* 01CC10: ClientDLL_UpdateClientData (client_data_t: origin, viewangles, weapon bits, fov; recorded into demos) */
void ClientDLL_UpdateClientData(void)
{
    struct { float origin[3], viewangles[3]; int iWeaponBits; float fov; } cdat, oldcdat;
    if (!g_bLauncherUI && cls_state != 5) return;
    if (cls_demoplayback) return;
    g_bClientDllCall = 1;
    Q_memset(&cdat, 0, sizeof cdat);
    cdat.viewangles[0] = cl_viewangles[0];
    cdat.viewangles[1] = cl_viewangles[1];
    cdat.viewangles[2] = cl_viewangles[2];
    if (cl_entities) {
        const float *org = (const float *)(cl_entities + cl_viewentity * 0x74C + 0x6C0);
        cdat.origin[0] = org[0];
        cdat.origin[1] = org[1];
        cdat.origin[2] = org[2];
    }
    cdat.fov = scr_fov_value;
    cdat.iWeaponBits = cl_weapons;
    if (cls_demorecording) oldcdat = cdat;
    if (cl_funcs.pHudUpdateClientDataFunc && cl_funcs.pHudUpdateClientDataFunc(&cdat, (float)cl_time)) {
        cl_viewangles[0] = cdat.viewangles[0];
        cl_viewangles[1] = cdat.viewangles[1];
        cl_viewangles[2] = cdat.viewangles[2];
        scr_fov_value = cdat.fov;
    }
    if (cls_demorecording) CL_WriteDemoClientData(&oldcdat);
    g_bClientDllCall = 0;
}

/* 01CE10: SPR_GetList (hud.txt-style lists: a count, then name, resolution, sprite, x, y, width, height per entry;
 * COM_LoadFile with usehunk 2 is inlined, its hook included) */
w51_client_sprite_t *SPR_GetList(char *psz, int *piCount)
{
    const char *path;
    int usehunk, *pLength, len, count, i, n;
    FileHandle_t f;
    char base[0x20];
    unsigned char *buf;
    char *data, *d;
    const char *s;
    w51_client_sprite_t *list, *e;
    engdst_pfnSPR_GetList(&psz, &piCount);
    path = psz;
    pLength = 0;
    usehunk = 2;
    g_pfnLoadFileHook(&path, &usehunk, &pLength);
    if (pLength) *pLength = 0;
    f = FS_Open(path, "rb");
    if (!f) return 0;
    len = ((int (FS_THISCALL *)(IFileSystem *, FileHandle_t))((void *const *)g_pFileSystem->vtbl)[0x3C / 4])(g_pFileSystem, f);
    COM_FileBase(path, base);
    switch (usehunk) {
    case 1: buf = Hunk_Alloc(len + 1); break;
    case 2: buf = Hunk_TempAlloc(len + 1); break;
    case 0: buf = Z_Malloc(len + 1); break;
    case 3: buf = Cache_Alloc(loadcache, len + 1); break;
    case 4: buf = len + 1 > loadsize ? Hunk_TempAlloc(len + 1) : loadbuf; break;
    case 5: buf = malloc(len + 1); break;
    default: Sys_Error("COM_LoadFile: bad usehunk"); goto nospace;
    }
    if (!buf) {
nospace:
        Sys_Error("COM_LoadFile: not enough space for %s", path);
        FS_Close(f);
        return 0;
    }
    buf[len] = 0;
    g_pFileSystem->vtbl->Read(g_pFileSystem, buf, len, f);
    FS_Close(f);
    if (pLength) *pLength = len;
    data = eng_COM_Parse((char *)buf);
    count = atol(eng_com_token);
    if (!count) return 0;
    list = malloc(count * sizeof *list);
    memset(list, 0, count * sizeof *list);
    if (!list) return 0;
    for (i = 0, e = list; i < count; i++, e++) {
        data = eng_COM_Parse(data);
        d = e->szName; s = eng_com_token; n = 0x3F;
        if (*s) {
            do {
                if (n-- == 0) break;
                *d++ = *s++;
            } while (*s);
            if (n > 0) *d = 0;
        } else *d = 0;
        e->szName[0x3F] = 0;
        data = eng_COM_Parse(data);
        e->iRes = atol(eng_com_token);
        data = eng_COM_Parse(data);
        d = e->szSprite; s = eng_com_token; n = 0x3F;
        if (*s) {
            do {
                if (n-- == 0) break;
                *d++ = *s++;
            } while (*s);
            if (n > 0) *d = 0;
        } else *d = 0;
        e->szSprite[0x3F] = 0;
        data = eng_COM_Parse(data);
        e->left = atol(eng_com_token);
        data = eng_COM_Parse(data);
        e->top = atol(eng_com_token);
        data = eng_COM_Parse(data);
        e->right = atol(eng_com_token) + e->left;
        data = eng_COM_Parse(data);
        e->bottom = atol(eng_com_token) + e->top;
    }
    if (piCount) *piCount = count;
    return list;
}
