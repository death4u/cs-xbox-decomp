/* hud_c2.c - the HUD object: the messages of the server and commands of the HUD, set-up, sprites (hlsdk cl_dll/hud.cpp) */
#include "hud_c2.h"
/* a list of client side pieces that live for a fixed time (shells, smoke puffs) */
typedef struct TimedItem { float time; int _x4; struct TimedItem *next; } TimedItem;
typedef struct { int m_nCount, _x4; float m_flLife; void *m_xC; TimedItem *m_pHead, *m_pTail; } TimedList;
GLOBAL(TimedList, g_Shells);                 /* 3A3E84 */
GLOBAL(TimedList, g_SmokePuffs);             /* 3A3E9C */
GLOBAL(CPlayerStats *, g_pPlayerStats);      /* 552C98 */
GLOBAL(byte, g_bRoundEnded);                 /* 5524A0 */
GLOBAL(byte, g_bRoundWon);                   /* 5524A1 */
GLOBAL(byte, g_bWasOnlineRanked);
GLOBAL(byte, g_iRoundWinReason);
GLOBAL(int, g_TeamColors[5][3]);             /* 380B90 */
GLOBAL(cvar_t *, cl_lw);                     /* 552C60 */
GLOBAL(cvar_t *, mat_writerrorfile); GLOBAL(cvar_t *, mat_autocreate); GLOBAL(cvar_t *, cl_righthand); GLOBAL(cvar_t *, cl_minmodels); GLOBAL(cvar_t *, cl_dynamiccrosshair); GLOBAL(cvar_t *, sensitivity);
GLOBAL(float, g_lastFOV); GLOBAL(float, g_demozoom);
GLOBAL(int, cam_thirdperson);
GLOBAL(void *, g_serversThinkActive);        /* 552CA8: the CHudServers object */
GLOBAL(CVoiceStatus, g_ClientVoiceMgr);
GLOBAL(void *, g_VoiceStatusHelper[]);       /* 56D6D8: a CHLVoiceStatusHelper */
GLOBAL(void *, IVoiceStatusHelper_vtbl[]); GLOBAL(void *, CHLVoiceStatusHelper_vtbl[]);
GLOBAL(void *, CHudAmmo_vtbl[]); GLOBAL(void *, CHudHealth_vtbl[]); GLOBAL(void *, CHudSpectator_vtbl[]); GLOBAL(void *, CHudGeiger_vtbl[]); GLOBAL(void *, CHudBattery_vtbl[]); GLOBAL(void *, CHudTrain_vtbl[]);
GLOBAL(void *, CHudFlashlight_vtbl[]); GLOBAL(void *, CHudMessage_vtbl[]); GLOBAL(void *, CHudStatusBar_vtbl[]); GLOBAL(void *, CHudDeathNotice_vtbl[]); GLOBAL(void *, CHudSayText_vtbl[]); GLOBAL(void *, CHudMenu_vtbl[]);
GLOBAL(void *, CHudAmmoSecondary_vtbl[]); GLOBAL(void *, CHudTextMessage_vtbl[]); GLOBAL(void *, CHudStatusIcons_vtbl[]); GLOBAL(void *, CHudAccountBalance_vtbl[]); GLOBAL(void *, CHudRoundTimer_vtbl[]); GLOBAL(void *, CHudProgressBar_vtbl[]); GLOBAL(void *, CHudUseIcon_vtbl[]);
/* hud_msg.cpp */
int CHud_MsgFunc_ResetHUD(CHud *self); int CHud_MsgFunc_InitHUD(CHud *self);
int MsgFunc_BombDrop_(int iSize, void *pbuf); int MsgFunc_HostagePos_(int iSize, void *pbuf); int MsgFunc_HostageK_(int iSize, void *pbuf); int MsgFunc_ReloadSound_(int iSize, void *pbuf);
int CHud_MsgFunc_Concuss(CHud *self, int iSize, void *pbuf);
int CHud_MsgFunc_SetFOV(CHud *self, int iSize, void *pbuf);
int CHud_MsgFunc_HLTV(CHud *self, int iSize, void *pbuf);
/* vgui_TeamFortressViewport.cpp */
void CounterStrikeViewport_ShowCommandMenu(CounterStrikeViewport *self, int menuIndex);
void CounterStrikeViewport_HideCommandMenu(CounterStrikeViewport *self);
int CounterStrikeViewport_MsgFunc_ValClass(CounterStrikeViewport *self, int iSize, void *pbuf); int CounterStrikeViewport_MsgFunc_TeamNames(CounterStrikeViewport *self, int iSize, void *pbuf);
int CounterStrikeViewport_MsgFunc_Feign(CounterStrikeViewport *self, int iSize, void *pbuf); int CounterStrikeViewport_MsgFunc_Detpack(CounterStrikeViewport *self, int iSize, void *pbuf);
int CounterStrikeViewport_MsgFunc_VGUIMenu(CounterStrikeViewport *self, int iSize, void *pbuf); int CounterStrikeViewport_MsgFunc_MOTD(CounterStrikeViewport *self, int iSize, void *pbuf);
int CounterStrikeViewport_MsgFunc_BuildSt(CounterStrikeViewport *self, int iSize, void *pbuf); int CounterStrikeViewport_MsgFunc_ScoreInfo(CounterStrikeViewport *self, int iSize, void *pbuf);
int CounterStrikeViewport_MsgFunc_TeamScore(CounterStrikeViewport *self, int iSize, void *pbuf); int CounterStrikeViewport_MsgFunc_TeamInfo(CounterStrikeViewport *self, int iSize, void *pbuf);
int CounterStrikeViewport_MsgFunc_Spectator(CounterStrikeViewport *self, int iSize, void *pbuf); int CounterStrikeViewport_MsgFunc_AllowSpec(CounterStrikeViewport *self, int iSize, void *pbuf);
CPlayerStats *CreatePlayerStats(void);
void Xbox_StartRoundEndFade(int iWinStatus, float flTime); void Xbox_StatsReport(int bFlush); void Xbox_StatsStart(void);
void Cbuf_AddText(const char *text); void Cbuf_Execute(void);
void CHudServers_Destruct(void *self); void ServersInit(void); void ClientDemo_WriteBuffer(int type, int size, byte *buffer);
int CHud_GetSpriteIndex(CHud *self, const char *SpriteName);
int HUD_IsGame(const char *game);
void HUD_NullCommand(void);
GLOBAL(ProfileOptions, g_ProfileOptions);

/* 1A5B80: CL_ExecLightConfig - the light settings of a map */
void CL_ExecLightConfig(const char *mapname)
{
    char cmd[272];
    _snprintf(cmd, 270, "exec \"%s-light.cfg\"\n", mapname);
    Cbuf_AddText(cmd);
    Cbuf_Execute();
}

/* 1A5C00: TimedList_RemoveOld - drops the items at the head whose time is over */
void TimedList_RemoveOld(TimedList *self, float time)
{
    while (self->m_pHead && (xreal)self->m_pHead->time + self->m_flLife < time) {
        TimedItem *item = self->m_pHead, *next = item->next;
        free(item);
        self->m_pHead = self->m_pTail = next;
        self->m_nCount--;
        if (!next)
            self->m_xC = self->m_pTail = NULL;
    }
}

/* CHLVoiceStatusHelper: what the voice icons need to know of the HUD */
/* 1A5BE0: IVoiceStatusHelper_ScalarDeletingDtor */
void *IVoiceStatusHelper_ScalarDeletingDtor(IVoiceStatusHelper *self, int flags)
{
    self->vtbl = IVoiceStatusHelper_vtbl;
    if (flags & 1) free(self);
    return self;
}

/* 1A5C60: CHLVoiceStatusHelper_GetPlayerTextColor */
void CHLVoiceStatusHelper_GetPlayerTextColor(void *self, int entindex, int *color)
{
    color[0] = color[1] = color[2] = 255;
    if (entindex >= 0 && entindex <= MAX_PLAYERS + 1) {
        int iTeam = g_PlayerExtraInfo[entindex].teamnumber;
        if (iTeam >= 0 && iTeam < 5)
            VectorCopy(g_TeamColors[iTeam], color);
    }
}

/* 1A5CC0: CHLVoiceStatusHelper_GetAckIconHeight - above the ammunition, or lower without the suit */
int CHLVoiceStatusHelper_GetAckIconHeight(void *self)
{
    if (!(gHUD.m_iWeaponBits & 1 << 31))
        return 402 - gHUD.m_iFontHeight * 5;
    return 402 - gHUD.m_iFontHeight * 3;
}

/* 1A5CF0: CHLVoiceStatusHelper_CanShowSpeakerLabels - not over the scoreboard */
int CHLVoiceStatusHelper_CanShowSpeakerLabels(void *self)
{
    if (gViewPort && gViewPort->m_pScoreBoard)
        return !V_Panel_isVisible(gViewPort->m_pScoreBoard);
    return FALSE;
}

/* 1A5D20: CHLVoiceStatusHelper_Construct */
void CHLVoiceStatusHelper_Construct(IVoiceStatusHelper *self) { self->vtbl = CHLVoiceStatusHelper_vtbl; }

/* 1A5D30: IVoiceStatusHelper_Destruct */
void IVoiceStatusHelper_Destruct(IVoiceStatusHelper *self) { self->vtbl = IVoiceStatusHelper_vtbl; }

/* 1A5D40: CHLVoiceStatusHelper_ScalarDeletingDtor */
void *CHLVoiceStatusHelper_ScalarDeletingDtor(IVoiceStatusHelper *self, int flags)
{
    IVoiceStatusHelper_Destruct(self);
    if (flags & 1 && self) free(self);
    return self;
}

/* 1A5D70: GunSmoke_f - command gunsmoke */
void GunSmoke_f(void) { gHUD.m_bGunSmoke = !gHUD.m_bGunSmoke; }

/* the messages of the server.  1A5D80: MsgFunc_Logo */
int MsgFunc_Logo(const char *pszName, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    gHUD.m_iLogo = READ_BYTE();
    return 1;
}

/* 1A5DD0: MsgFunc_ResetHUD */
int MsgFunc_ResetHUD(const char *pszName, int iSize, void *pbuf) { return CHud_MsgFunc_ResetHUD(&gHUD); }

/* 1A5DE0: MsgFunc_ViewMode - back to the first person */
int MsgFunc_ViewMode(const char *pszName, int iSize, void *pbuf)
{
    cam_thirdperson = 0;
    gEngfuncs.Cvar_SetValue("cam_command", 0);
    return 1;
}

/* 1A5E00: MsgFunc_BombDrop */
int MsgFunc_BombDrop(const char *pszName, int iSize, void *pbuf) { MsgFunc_BombDrop_(iSize, pbuf); return 1; }

/* 1A5E20: MsgFunc_BombPickup - the bomb (entry 0) is not shown on the radar any more */
int MsgFunc_BombPickup(const char *pszName, int iSize, void *pbuf)
{
    g_PlayerExtraInfo[0].radarflashon = 0;
    g_PlayerExtraInfo[0].radarflashes = 0;
    g_PlayerExtraInfo[0].radarflash = -1;
    return 1;
}

/* 1A5E40: MsgFunc_MapHasBomb */
int MsgFunc_MapHasBomb(const char *pszName, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    gHUD.m_bMapHasBomb = READ_BYTE() != 0;
    return 1;
}

/* 1A5EA0: MsgFunc_HostagePos */
int MsgFunc_HostagePos(const char *pszName, int iSize, void *pbuf) { MsgFunc_HostagePos_(iSize, pbuf); return 1; }

/* 1A5EC0: MsgFunc_HostageK */
int MsgFunc_HostageK(const char *pszName, int iSize, void *pbuf) { MsgFunc_HostageK_(iSize, pbuf); return 1; }

/* 1A5EE0: MsgFunc_InitHUD */
int MsgFunc_InitHUD(const char *pszName, int iSize, void *pbuf) { CHud_MsgFunc_InitHUD(&gHUD); return 1; }

/* 1A5F00: MsgFunc_SetFOV */
int MsgFunc_SetFOV(const char *pszName, int iSize, void *pbuf) { return CHud_MsgFunc_SetFOV(&gHUD, iSize, pbuf); }

/* 1A5F20: MsgFunc_HLTV */
int MsgFunc_HLTV(const char *pszName, int iSize, void *pbuf) { return CHud_MsgFunc_HLTV(&gHUD, iSize, pbuf); }

/* 1A5F40: MsgFunc_Concuss */
int MsgFunc_Concuss(const char *pszName, int iSize, void *pbuf) { return CHud_MsgFunc_Concuss(&gHUD, iSize, pbuf); }

/* 1A5F60: MsgFunc_GameMode */
int MsgFunc_GameMode(const char *pszName, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    gHUD.m_Teamplay = READ_BYTE();
    return 1;
}

/* 1A5FB0: MsgFunc_ReloadSound */
int MsgFunc_ReloadSound(const char *pszName, int iSize, void *pbuf) { return MsgFunc_ReloadSound_(iSize, pbuf); }

/* 1A5FC0: MsgFunc_StatShot - our shot, for the statistics */
int MsgFunc_StatShot(const char *pszName, int iSize, void *pbuf)
{
    int iHits, iTeamHits, iDamage, iTeamDamage, iWeapon;
    BEGIN_READ(pbuf, iSize);
    iHits = READ_SHORT();
    iTeamHits = READ_SHORT();
    iDamage = READ_BYTE();
    iTeamDamage = READ_BYTE();
    iWeapon = READ_BYTE();
    V_CPlayerStats_OnShot(g_pPlayerStats, iWeapon, iHits, iTeamHits, iDamage, iTeamDamage);
    return 1;
}

/* 1A60D0: MsgFunc_StatDcon */
int MsgFunc_StatDcon(const char *pszName, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    V_CPlayerStats_OnDisconnect(g_pPlayerStats, READ_BYTE());
    return 1;
}

/* 1A6130: MsgFunc_RoundEnd */
int MsgFunc_RoundEnd(const char *pszName, int iSize, void *pbuf)
{
    gEngfuncs.Con_DPrintf("STATS: ROUND END\n");
    g_bRoundEnded = TRUE;
    Xbox_StatsReport(FALSE);
    V_CPlayerStats_FindMostUsed(g_pPlayerStats);
    V_CPlayerStats_ResetRound(g_pPlayerStats);
    Xbox_StartRoundEndFade(9999, 0);
    return 1;
}

/* 1A6180: MsgFunc_MatchReset */
int MsgFunc_MatchReset(const char *pszName, int iSize, void *pbuf)
{
    gEngfuncs.Con_DPrintf("STATS: MATCH RESET\n");
    V_CPlayerStats_ResetMatch(g_pPlayerStats);
    V_CPlayerStats_ResetRound(g_pPlayerStats);
    return 1;
}

/* 1A61B0: MsgFunc_RoundWin */
int MsgFunc_RoundWin(const char *pszName, int iSize, void *pbuf)
{
    int iWinStatus;
    gEngfuncs.Con_DPrintf("STATS: ROUND WIN\n");
    g_bRoundWon = TRUE;
    BEGIN_READ(pbuf, iSize);
    iWinStatus = READ_SHORT();
    g_iRoundWinReason = READ_BYTE();
    Xbox_StartRoundEndFade(iWinStatus, 5);
    return 1;
}

/* 1A6260: MsgFunc_ReportStats */
int MsgFunc_ReportStats(const char *pszName, int iSize, void *pbuf)
{
    byte bReport, bStart;
    BEGIN_READ(pbuf, iSize);
    bReport = READ_BYTE() != 0;
    gEngfuncs.Con_DPrintf("STATS: REPORT STATS=%i\n", bReport != 0);
    bStart = bReport && !g_bWasOnlineRanked;
    g_bWasOnlineRanked = bReport;
    if (bStart) Xbox_StatsStart();
    return 1;
}

/* the viewport's commands.  1A62F0: OpenCommandMenu_f */
void OpenCommandMenu_f(void)
{
    if (gViewPort) CounterStrikeViewport_ShowCommandMenu(gViewPort, gViewPort->m_StandardMenu);
}

/* 1A6310: CloseCommandMenu_f - the key was tapped: the menu stays */
void CloseCommandMenu_f(void)
{
    if (gViewPort && gViewPort->m_pCurrentCommandMenu && (xreal)gViewPort->m_flMenuOpenTime + 0.3 < gHUD.m_flTime)
        CounterStrikeViewport_HideCommandMenu(gViewPort);
}

/* 1A6350: ForceCloseCommandMenu_f */
void ForceCloseCommandMenu_f(void) { if (gViewPort) CounterStrikeViewport_HideCommandMenu(gViewPort); }

/* 1A6370: MsgFunc_ValClass */
int MsgFunc_ValClass(const char *pszName, int iSize, void *pbuf) { return gViewPort ? CounterStrikeViewport_MsgFunc_ValClass(gViewPort, iSize, pbuf) : 0; }

/* 1A6390: MsgFunc_TeamNames */
int MsgFunc_TeamNames(const char *pszName, int iSize, void *pbuf) { return gViewPort ? CounterStrikeViewport_MsgFunc_TeamNames(gViewPort, iSize, pbuf) : 0; }

/* 1A63B0: MsgFunc_Feign */
int MsgFunc_Feign(const char *pszName, int iSize, void *pbuf) { return gViewPort ? CounterStrikeViewport_MsgFunc_Feign(gViewPort, iSize, pbuf) : 0; }

/* 1A63D0: MsgFunc_Detpack */
int MsgFunc_Detpack(const char *pszName, int iSize, void *pbuf) { return gViewPort ? CounterStrikeViewport_MsgFunc_Detpack(gViewPort, iSize, pbuf) : 0; }

/* 1A63F0: MsgFunc_VGUIMenu */
int MsgFunc_VGUIMenu(const char *pszName, int iSize, void *pbuf) { return gViewPort ? CounterStrikeViewport_MsgFunc_VGUIMenu(gViewPort, iSize, pbuf) : 0; }

/* 1A6410: MsgFunc_MOTD */
int MsgFunc_MOTD(const char *pszName, int iSize, void *pbuf) { return gViewPort ? CounterStrikeViewport_MsgFunc_MOTD(gViewPort, iSize, pbuf) : 0; }

/* 1A6430: MsgFunc_BuildSt */
int MsgFunc_BuildSt(const char *pszName, int iSize, void *pbuf) { return gViewPort ? CounterStrikeViewport_MsgFunc_BuildSt(gViewPort, iSize, pbuf) : 0; }

/* 1A6450: MsgFunc_RandomPC */
int MsgFunc_RandomPC(const char *pszName, int iSize, void *pbuf)
{
    CounterStrikeViewport *viewport = gViewPort;
    if (!viewport) return 0;
    BEGIN_READ(pbuf, iSize);
    viewport->m_iRandomPC = READ_BYTE();
    return 1;
}

/* 1A64B0: MsgFunc_ServerName */
int MsgFunc_ServerName(const char *pszName, int iSize, void *pbuf)
{
    CounterStrikeViewport *viewport = gViewPort;
    if (!viewport) return 0;
    BEGIN_READ(pbuf, iSize);
    strncpy(viewport->m_szServerName, READ_STRING(), 32);
    return 1;
}

/* 1A6500: MsgFunc_ScoreInfo */
int MsgFunc_ScoreInfo(const char *pszName, int iSize, void *pbuf) { return gViewPort ? CounterStrikeViewport_MsgFunc_ScoreInfo(gViewPort, iSize, pbuf) : 0; }

/* 1A6520: MsgFunc_TeamScore */
int MsgFunc_TeamScore(const char *pszName, int iSize, void *pbuf) { return gViewPort ? CounterStrikeViewport_MsgFunc_TeamScore(gViewPort, iSize, pbuf) : 0; }

/* 1A6540: MsgFunc_TeamInfo */
int MsgFunc_TeamInfo(const char *pszName, int iSize, void *pbuf) { return gViewPort ? CounterStrikeViewport_MsgFunc_TeamInfo(gViewPort, iSize, pbuf) : 0; }

/* 1A6560: MsgFunc_Spectator */
int MsgFunc_Spectator(const char *pszName, int iSize, void *pbuf) { return gViewPort ? CounterStrikeViewport_MsgFunc_Spectator(gViewPort, iSize, pbuf) : 0; }

/* 1A6580: MsgFunc_AllowSpec */
int MsgFunc_AllowSpec(const char *pszName, int iSize, void *pbuf) { return gViewPort ? CounterStrikeViewport_MsgFunc_AllowSpec(gViewPort, iSize, pbuf) : 0; }

/* the elements of the HUD are not needed any more, or are made anew */
static inline void CHud_FreeHudList(CHud *self)
{
    while (self->m_pHudList) {
        HUDLIST *pList = self->m_pHudList;
        self->m_pHudList = pList->pNext;
        free(pList);
    }
}

#define HOOK_MESSAGE(x) gEngfuncs.pfnHookUserMsg(#x, MsgFunc_##x)
/* 1A65A0: CHud_Init - this is called every time the DLL is loaded */
void CHud_Init(CHud *self)
{
    HOOK_MESSAGE(Logo); HOOK_MESSAGE(ResetHUD); HOOK_MESSAGE(GameMode); HOOK_MESSAGE(InitHUD); HOOK_MESSAGE(ViewMode);
    HOOK_MESSAGE(SetFOV); HOOK_MESSAGE(HLTV); HOOK_MESSAGE(Concuss); HOOK_MESSAGE(ReloadSound);
    HOOK_MESSAGE(BombDrop); HOOK_MESSAGE(BombPickup); HOOK_MESSAGE(MapHasBomb); HOOK_MESSAGE(HostagePos); HOOK_MESSAGE(HostageK);
    HOOK_MESSAGE(StatShot); HOOK_MESSAGE(StatDcon); HOOK_MESSAGE(RoundEnd); HOOK_MESSAGE(RoundWin); HOOK_MESSAGE(MatchReset); HOOK_MESSAGE(ReportStats);
    if (g_pPlayerStats) {
        V_CPlayerStats_ResetRound(g_pPlayerStats);
        Xbox_StartRoundEndFade(9999, 0);
    } else
        g_pPlayerStats = CreatePlayerStats();

    gEngfuncs.pfnAddCommand("+commandmenu", OpenCommandMenu_f);
    gEngfuncs.pfnAddCommand("-commandmenu", CloseCommandMenu_f);
    gEngfuncs.pfnAddCommand("ForceCloseCommandMenu", ForceCloseCommandMenu_f);
    gEngfuncs.pfnAddCommand("special", HUD_NullCommand);
    gEngfuncs.pfnAddCommand("togglebrowser", HUD_NullCommand);
    gEngfuncs.pfnAddCommand("gunsmoke", GunSmoke_f);

    HOOK_MESSAGE(ValClass); HOOK_MESSAGE(TeamNames); HOOK_MESSAGE(Feign); HOOK_MESSAGE(Detpack); HOOK_MESSAGE(MOTD); HOOK_MESSAGE(BuildSt);
    HOOK_MESSAGE(RandomPC); HOOK_MESSAGE(ServerName); HOOK_MESSAGE(ScoreInfo); HOOK_MESSAGE(TeamScore); HOOK_MESSAGE(TeamInfo);
    HOOK_MESSAGE(Spectator); HOOK_MESSAGE(AllowSpec);
    HOOK_MESSAGE(VGUIMenu);                  /* VGUI menus */

    CVAR_CREATE("hud_takesshots", "0", FCVAR_ARCHIVE);       /* controls whether or not to automatically take screenshots at the end of a round */
    self->m_iLogo = 0;
    self->m_iFOV = 0;
    self->m_x1BC4 = 0;

    CVAR_CREATE("zoom_sensitivity_ratio", "1.2", 0);
    CVAR_CREATE("max_shells", "120", 0);
    CVAR_CREATE("max_smokepuffs", "120", 0);
    CVAR_CREATE("fastsprites", "0", FCVAR_ARCHIVE);
    CVAR_CREATE("cl_corpsestay", "60000", FCVAR_ARCHIVE);
    CVAR_CREATE("_cl_autowepswitch", "1", FCVAR_ARCHIVE | FCVAR_USERINFO);
    mat_writerrorfile = CVAR_CREATE("mat_writerrorfile", "0", 0);
    mat_autocreate = CVAR_CREATE("mat_autocreate", "0", 0);
    self->m_pCvarDefaultFOV = CVAR_CREATE("default_fov", "90", 0);
    cl_lw = gEngfuncs.pfnGetCvarPointer("cl_lw");
    self->m_pCvarStealMouse = CVAR_CREATE("hud_capturemouse", "1", FCVAR_ARCHIVE);
    self->m_pCvarDraw = CVAR_CREATE("hud_draw", "1", FCVAR_ARCHIVE);
    self->m_flTexSort = CVAR_GET_FLOAT_CL("gl_texsort");
    if (CVAR_GET_FLOAT_CL("gl_alphamin") == 0)
        self->m_bAlphaMinZero = TRUE;
    self->m_flZMax = CVAR_GET_FLOAT_CL("gl_zmax");
    cl_righthand = CVAR_CREATE("cl_righthand", "1", FCVAR_ARCHIVE);
    cl_minmodels = CVAR_CREATE("cl_minmodels", "1", FCVAR_ARCHIVE);
    cl_dynamiccrosshair = CVAR_CREATE("cl_dynamiccrosshair", "1", FCVAR_ARCHIVE);

    self->m_pSpriteList = NULL;
    CHud_FreeHudList(self);
    self->m_flTime = 1.0f;                   /* in case we get messages before the first update -- time will be valid */

    V_CHudBase_Init(&self->m_Ammo);
    V_CHudBase_Init(&self->m_Health);
    V_CHudBase_Init(&self->m_SayText);
    V_CHudBase_Init(&self->m_Spectator);
    V_CHudBase_Init(&self->m_Geiger);
    V_CHudBase_Init(&self->m_Train);
    V_CHudBase_Init(&self->m_Battery);
    V_CHudBase_Init(&self->m_Flash);
    V_CHudBase_Init(&self->m_Message);
    V_CHudBase_Init(&self->m_StatusBar);
    V_CHudBase_Init(&self->m_DeathNotice);
    V_CHudBase_Init(&self->m_AmmoSecondary);
    V_CHudBase_Init(&self->m_TextMessage);
    V_CHudBase_Init(&self->m_StatusIcons);
    V_CHudBase_Init(&self->m_AccountBalance);
    V_CHudBase_Init(&self->m_RoundTimer);
    V_CHudBase_Init(&self->m_ProgressBar);
    V_CHudBase_Init(&self->m_UseIcon);
    V_CHudBase_Init(&self->m_Menu);
    V_CVoiceStatus_Init(&g_ClientVoiceMgr, g_VoiceStatusHelper, &gViewPort);
    ServersInit();
    CHud_MsgFunc_ResetHUD(self);

    g_Shells.m_flLife = 2;
    g_SmokePuffs.m_flLife = 1;
    self->m_bGunSmoke = FALSE;
    self->m_Teamplay = 1;
    cl_righthand->value = g_ProfileOptions.leftHanded ? 0 : 1;
}

/* 1A6BB0: CHud_Construct */
void CHud_Construct(CHud *self)
{
    self->m_pHudList = NULL;
    self->m_iSpriteCount = 0;
    self->m_Ammo.vtbl = CHudAmmo_vtbl;
    self->m_Health.vtbl = CHudHealth_vtbl;
    self->m_Spectator.vtbl = CHudSpectator_vtbl;
    self->m_Geiger.vtbl = CHudGeiger_vtbl;
    self->m_Battery.vtbl = CHudBattery_vtbl;
    self->m_Train.vtbl = CHudTrain_vtbl;
    self->m_Flash.vtbl = CHudFlashlight_vtbl;
    self->m_Message.vtbl = CHudMessage_vtbl;
    self->m_StatusBar.vtbl = CHudStatusBar_vtbl;
    self->m_DeathNotice.vtbl = CHudDeathNotice_vtbl;
    self->m_SayText.vtbl = CHudSayText_vtbl;
    self->m_Menu.vtbl = CHudMenu_vtbl;
    self->m_AmmoSecondary.vtbl = CHudAmmoSecondary_vtbl;
    self->m_TextMessage.vtbl = CHudTextMessage_vtbl;
    self->m_StatusIcons.vtbl = CHudStatusIcons_vtbl;
    self->m_AccountBalance.vtbl = CHudAccountBalance_vtbl;
    self->m_RoundTimer.vtbl = CHudRoundTimer_vtbl;
    self->m_ProgressBar.vtbl = CHudProgressBar_vtbl;
    self->m_UseIcon.vtbl = CHudUseIcon_vtbl;
}

/* 1A6C80: CHud_Destruct - cleans up memory allocated for sprite rects */
void CHud_Destruct(CHud *self)
{
    void *servers;
    if (self->m_rghSprites) free(self->m_rghSprites);
    if (self->m_rgrcRects) free(self->m_rgrcRects);
    if (self->m_rgszSpriteNames) free(self->m_rgszSpriteNames);
    CHud_FreeHudList(self);
    TimedList_RemoveOld(&g_Shells, 99999);
    servers = g_serversThinkActive;
    if (servers) {
        CHudServers_Destruct(servers);
        free(servers);
        g_serversThinkActive = NULL;
    }
}

/* 1A6D20: CHud_GetSpriteIndex - searches through the sprite list loaded from hud.txt for a name matching SpriteName; -1 if not found */
int CHud_GetSpriteIndex(CHud *self, const char *SpriteName)
{
    int i;
    for (i = 0; i < self->m_iSpriteCount; i++)
        if (!strncmp(SpriteName, self->m_rgszSpriteNames + i * MAX_SPRITE_NAME_LENGTH, MAX_SPRITE_NAME_LENGTH))
            return i;
    return -1;                               /* invalid sprite */
}

/* 1A6D70: CHud_VidInit */
void CHud_VidInit(CHud *self)
{
    char sz[256];
    int j, index;
    client_sprite_t *p;
    self->m_scrinfo.iSize = sizeof(SCREENINFO);
    gEngfuncs.pfnGetScreenInfo(&self->m_scrinfo);
    self->m_hsprLogo = 0;
    self->m_hsprCursor = 0;
    self->m_iRes = 640;                      /* the sprites are those for 640 x 480 */

    if (!self->m_pSpriteList) {              /* only load this once */
        self->m_pSpriteList = gEngfuncs.pfnSPR_GetList("sprites/hud.txt", &self->m_iSpriteCountAllRes);
        if (self->m_pSpriteList) {
            self->m_iSpriteCount = 0;        /* count the number of sprites of the appropriate res */
            p = self->m_pSpriteList;
            for (j = 0; j < self->m_iSpriteCountAllRes; j++, p++)
                if (p->iRes == self->m_iRes)
                    self->m_iSpriteCount++;

            self->m_rghSprites = malloc(self->m_iSpriteCount * sizeof(int));
            self->m_rgrcRects = malloc(self->m_iSpriteCount * sizeof(wrect_t));
            self->m_rgszSpriteNames = malloc(self->m_iSpriteCount * MAX_SPRITE_NAME_LENGTH);

            p = self->m_pSpriteList;
            for (index = j = 0; j < self->m_iSpriteCountAllRes; j++, p++)
                if (p->iRes == self->m_iRes) {
                    sprintf(sz, "sprites/%s.spr", p->szSprite);
                    self->m_rghSprites[index] = gEngfuncs.pfnSPR_Load(sz);
                    self->m_rgrcRects[index] = p->rc;
                    strncpy(self->m_rgszSpriteNames + index * MAX_SPRITE_NAME_LENGTH, p->szName, MAX_SPRITE_NAME_LENGTH);
                    index++;
                }
        }
    } else {                                 /* we have already have loaded the sprite reference from hud.txt, but we need to make sure all the sprites have been loaded (we've gone through a transition, or loaded a save game) */
        p = self->m_pSpriteList;
        for (index = j = 0; j < self->m_iSpriteCountAllRes; j++, p++)
            if (p->iRes == self->m_iRes) {
                sprintf(sz, "sprites/%s.spr", p->szSprite);
                self->m_rghSprites[index] = gEngfuncs.pfnSPR_Load(sz);
                index++;
            }
    }
    self->m_iRes = g_iScreenWidth;

    self->m_HUD_number_0 = CHud_GetSpriteIndex(self, "number_0");    /* assumption: number_1, number_2, etc, are all listed and loaded sequentially */
    self->m_iFontHeight = self->m_rgrcRects[self->m_HUD_number_0].bottom - self->m_rgrcRects[self->m_HUD_number_0].top;

    V_CHudBase_VidInit(&self->m_Ammo);
    V_CHudBase_VidInit(&self->m_Health);
    V_CHudBase_VidInit(&self->m_Spectator);
    V_CHudBase_VidInit(&self->m_Geiger);
    V_CHudBase_VidInit(&self->m_Train);
    V_CHudBase_VidInit(&self->m_Battery);
    V_CHudBase_VidInit(&self->m_Flash);
    V_CHudBase_VidInit(&self->m_Message);
    V_CHudBase_VidInit(&self->m_StatusBar);
    V_CHudBase_VidInit(&self->m_DeathNotice);
    V_CHudBase_VidInit(&self->m_SayText);
    V_CHudBase_VidInit(&self->m_Menu);
    V_CHudBase_VidInit(&self->m_AmmoSecondary);
    V_CHudBase_VidInit(&self->m_TextMessage);
    V_CHudBase_VidInit(&self->m_StatusIcons);
    V_CHudBase_VidInit(&self->m_AccountBalance);
    V_CHudBase_VidInit(&self->m_RoundTimer);
    V_CHudBase_VidInit(&self->m_ProgressBar);
    V_CHudBase_VidInit(&self->m_UseIcon);
    self->m_flFlashTimes[0] = -1;
    self->m_flFlashTimes[1] = -1;
    V_CVoiceStatus_VidInit(&g_ClientVoiceMgr);
}

static inline int IsPathSeparator(char c) { return c == '/' || c == '\\'; }

/* 1A70E0: HUD_FileBase - extracts the base name of a file (no path, no extension, assumes '/' as path separator) */
void HUD_FileBase(const char *in, char *out)
{
    int len = strlen_(in), start = len - 1, end = len - 1;
    while (end && in[end] != '.' && !IsPathSeparator(in[end]))       /* scan backward for '.' */
        end--;
    if (in[end] != '.')
        end = len - 1;                       /* no '.', copy to end */
    else
        end--;                               /* found ',', copy to left of '.' */
    while (start >= 0 && !IsPathSeparator(in[start]))        /* scan backward for '/' */
        start--;
    if (!IsPathSeparator(in[start]))
        start = 0;
    else
        start++;
    len = end - start + 1;                   /* length of new string */
    strncpy(out, &in[start], len);
    out[len] = 0;
}

/* 1A7160: HUD_IsGame */
int HUD_IsGame(const char *game)
{
    char gd[1024];
    const char *gamedir = gEngfuncs.pfnGetGameDirectory();
    if (gamedir && gamedir[0]) {
        HUD_FileBase(gamedir, gd);
        if (!stricmp(gd, game))
            return 1;
    }
    return 0;
}

/* 1A71E0: HUD_GetFOV - returns the last FOV; records it in a demo, plays it back from one */
float HUD_GetFOV(void)
{
    if (gEngfuncs.pDemoAPI->IsRecording()) {
        float buf[25];
        buf[0] = g_lastFOV;
        ClientDemo_WriteBuffer(1, 4, (byte *)buf);
    }
    if (gEngfuncs.pDemoAPI->IsPlayingback())
        g_lastFOV = g_demozoom;
    return g_lastFOV;
}

/* 1A7250: CHud_MsgFunc_SetFOV */
int CHud_MsgFunc_SetFOV(CHud *self, int iSize, void *pbuf)
{
    int newfov, def_fov;
    BEGIN_READ(pbuf, iSize);
    newfov = READ_BYTE();
    def_fov = (int)self->m_pCvarDefaultFOV->value;
    if (HUD_IsGame("tfc") && cl_lw && cl_lw->value)      /* the weapon prediction code (event.cpp) changes the FOV, not the server */
        return 1;
    g_lastFOV = newfov;
    self->m_iFOV = newfov ? newfov : def_fov;
    if (self->m_iFOV == def_fov)
        self->m_flMouseSensitivity = 0;      /* reset to saved sensitivity */
    else                                     /* set a new sensitivity that is proportional to the change from the FOV default */
        self->m_flMouseSensitivity = (xreal)CVAR_GET_FLOAT_CL("zoom_sensitivity_ratio") * ((float)newfov / (xreal)def_fov * sensitivity->value);
    return 1;
}

/* 1A7350: CHud_MsgFunc_HLTV - the health or the field of view of a player (0: of all), for the camera in his eyes */
int CHud_MsgFunc_HLTV(CHud *self, int iSize, void *pbuf)
{
    int i, player, value;
    BEGIN_READ(pbuf, iSize);
    player = READ_BYTE();
    value = READ_BYTE();
    if (!gEngfuncs.IsSpectateOnly()) {
        gEngfuncs.Con_DPrintf("Warning! Received unexpected HLTV user message.\n");
        return 1;
    }
    if (value & 0x80) {                      /* the health */
        value &= 0x7F;
        if (player)
            g_PlayerExtraInfo[player].health = value;
        else
            for (i = 0; i < MAX_PLAYERS + 1; i++)
                g_PlayerExtraInfo[i].health = value;
        return 1;
    }
    if (!value) {
        value = (int)self->m_pCvarDefaultFOV->value;
        if (value <= 90) value = 90;
    }
    if (player)
        self->m_iObserverFOV[player] = value;
    else
        for (i = 0; i < MAX_PLAYERS + 1; i++)
            self->m_iObserverFOV[i] = value;
    return 1;
}

/* 1A7480: HUD_IsDrawn - cvar hud_draw */
int HUD_IsDrawn(void) { return gHUD.m_pCvarDraw && gHUD.m_pCvarDraw->value != 0; }
