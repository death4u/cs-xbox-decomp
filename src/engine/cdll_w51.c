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
