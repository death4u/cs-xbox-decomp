/* multiplay_gamerules_c2.c - CHalfLifeMultiplay: rounds, teams, VIPs, scores (decompiled from default.xbe; ReGameDLL multiplay_gamerules.cpp) */
#include "gamerules_c2.h"

GLOBAL(void *, CHalfLifeMultiplay_vtbl[]);  /* 34E588 */
GLOBAL(void *, CVoiceGameMgr_vtbl[]);       /* 343220 */
GLOBAL(char, g_GameMgrHelper);              /* 5622F4: IVoiceGameMgrHelper */
GLOBAL(int, g_nRoundsPlayed);               /* 552ACC: rounds since the scores were last reset */
GLOBAL(int, g_iHostageNumber);               /* 552B4C */
GLOBAL(CHostageManager *, g_pHostages);                /* 552B08 */
GLOBAL(void *, HostageManager_vtbl[]);      /* 351F10 */
GLOBAL(unsigned char, g_iRoundWinReason);   /* 552AC9: 1 bomb defused or hostages rescued, 2 target bombed; sent with gmsgRoundWin */
GLOBAL(unsigned char, g_bShowRoundEnd);     /* 37CA84: cleared while the game commences */
GLOBAL(unsigned char, g_bRoundEndPending);  /* 552AC0 */
GLOBAL(float, g_flRoundEndTime);            /* 552AC4 */
GLOBAL(unsigned char, g_bStatsReported);
GLOBAL(int, g_x37CA8C);
GLOBAL(unsigned char, g_x55234C);
GLOBAL(float, g_flTimeLimit);               /* 552A94 */
GLOBAL(float, g_flResetTime);               /* 552A98 */
GLOBAL(unsigned char, g_bNoRoundEndDelay);  /* 552A9C */
GLOBAL(void *, g_pGameEvents);              /* 552A78: listeners for game events (training) */
GLOBAL(cvar_c2_t *, g_pcvAutoCrosshair);    /* 5BDA54 */
GLOBAL(cvar_c2_t *, g_pcvFlashlight);       /* 5BDA50 */
GLOBAL(cvar_c2_t *, g_psv_accelerate);      /* 552AEC */
GLOBAL(cvar_c2_t *, g_psv_friction);        /* 552AF0 */
GLOBAL(cvar_c2_t *, g_psv_stopspeed);       /* 552AF4 */
GLOBAL(int, g_iRoundSecondsLeft);           /* 37CA88: -1 without a round timer */
GLOBAL(unsigned char, g_bWasOnlineRanked);  /* 561690 */
GLOBAL(float, g_flWeaponCheat);             /* 5425DC */
GLOBAL(char, com_token[1500]);              /* 537B40 */
GLOBAL(const char *, g_pszMapCycle[21]);    /* 3A4828: the maps of the disc */
GLOBAL(mapcycle_t, g_CountMapCycle);        /* 5CBBDC */
GLOBAL(mapcycle_t, g_VoteMapCycle);         /* 5CC5C0 */
GLOBAL(mapcycle_t, g_MapCycle);             /* 5CC438 */
GLOBAL(char, g_szPreviousMapCycleFile[256]);/* 5CC440 */
GLOBAL(int, g_iTrainingTeam);               /* 548740 */
GLOBAL(char, g_VoiceManager);               /* 553ED8 */
/* how the Xbox session was started */
GLOBAL(int, g_bSystemLink);                 /* 552084 */
GLOBAL(int, g_bLive);                       /* 552080 */
GLOBAL(int, g_iGameType);                   /* 5259E0: 2 training mission, 3 single player */

void InstallBotControl(void);
void CVoiceGameMgr_Init(CVoiceGameMgr *self, void *pHelper, int maxClients);
BOOL Xbox_IsSinglePlayer(void);
BOOL Xbox_IsTraining(void);
void Xbox_StartRoundEndFade(int iWinStatus, float flTime);
void NetGame_SendRoundEnd(void *self);
void GameEvents_Fire(void *self, int event);
void VoiceManager_Update(void *self);
char *Xbox_GetMapPath(char *buffer, int size);
void Xbox_PlayMapAmbience(const char *map);
void NetGame_SendRoundStart(void *self);
void ClearBodyQue(void);
void CHostage_RePosition(CBaseEntity *self);
void CLIENT_PlaybackEvent(int flags, edict_t *invoker, int eventindex, float delay, const float *origin, const float *angles, float f1, float f2, int i1, int i2, int b1, int b2);
void GameEvents_OnCTsWin(void);
void CVoiceGameMgr_ClientConnected(edict_t *pEdict);
byte CVoiceGameMgr_ClientCommand(CVoiceGameMgr *self, CBasePlayer *pPlayer, const char *pcmd);
void CVoiceGameMgr_UpdateMasks(CVoiceGameMgr *self);
float CHalfLifeMultiplay_GetRoundRemainingTime(CHalfLifeMultiplay *self);
byte Xbox_StatsAvailable(void);
void Xbox_StatsStart(void);
void Xbox_GetConfigString(char *buffer, const char *key);
void Xbox_LoadRandomMap(const char *map);
void NetGame_ChangeMap(void *self, int x, const char *map);
void Training_OnHostagesNotRescuedInTime(void);
void Training_OnTargetSaved(void);
char *strstr(const char *, const char *);
void Training_OnTargetBombed(void);
void Training_OnCTsWin(void);
void Training_OnTerroristsWin(void);
void Training_OnHostagesRescued(void);
void Training_OnHostagesNotRescued(void);

/* 143700: CGameRules_GetTeamIndex */
int CGameRules_GetTeamIndex(CHalfLifeMultiplay *self, const char *pTeamName) { return -1; }

/* 143710: CGameRules_GetTeamID (also GetIndexedTeamName, SetDefaultPlayerTeam: folded) */
const char *CGameRules_GetTeamID(CHalfLifeMultiplay *self, void *pEntity) { return ""; }

/* 143720: CHalfLifeMultiplay_EndMultiplayerGame */
void CHalfLifeMultiplay_EndMultiplayerGame(CHalfLifeMultiplay *self) { V_CHalfLifeMultiplay_GoToIntermission(self); }

/* 143730: HostRestartMap (the host restarts the match: scores and money are reset) */
void HostRestartMap(void)
{
    CHalfLifeMultiplay *rules = g_pGameRules;
    UTIL_ClientPrintAll(HUD_PRINTCENTER, "#Host_Restarted_Map", NULL, NULL);
    rules->m_bCompleteReset = TRUE;
    V_CHalfLifeMultiplay_RestartRound(rules);
    MESSAGE_BEGIN(MSG_ALL, gmsgMatchReset, NULL, NULL);
    MESSAGE_END();
}

/* 143840: CMultiplayGameMgrHelper_CanPlayerHearPlayer */
byte CMultiplayGameMgrHelper_CanPlayerHearPlayer(void *self, CBasePlayer *pListener, CBasePlayer *pSender)
{
    if (!V_CBaseEntity_IsPlayer(pSender) || pListener->m_iTeam != pSender->m_iTeam) return FALSE;
    int bListenerAlive = V_CBaseEntity_IsAlive(pListener), bSenderAlive = V_CBaseEntity_IsAlive(pSender);
    if (pListener->pev->iuser1) return TRUE;   /* observers hear everybody of their team */
    return !bListenerAlive || bListenerAlive == bSenderAlive;   /* the dead hear everybody, the living only the living */
}

/* 143920: Broadcast (plays a radio sentence for everybody) */
void Broadcast(const char *sentence)
{
    char text[32] = "%!MRAD_";
    if (!sentence) return;
    const char *src = UTIL_VarArgs("%s", sentence);
    strcpy_(text + strlen_(text), src);
    MESSAGE_BEGIN(MSG_BROADCAST, gmsgSendAudio, NULL, NULL);
    WRITE_BYTE(0);
    WRITE_STRING(text);
    MESSAGE_END();
}

/* 1439C0: GetTeam */
const char *GetTeam(int team)
{
    switch (team) {
    case TERRORIST: return "TERRORIST";
    case CT: return "CT";
    case SPECTATOR: return "SPECTATOR";
    default: return "";
    }
}

/* 1439F0: EndRoundMessage */
void EndRoundMessage(const char *sentence, int event)
{
    CHalfLifeMultiplay *rules = g_pGameRules;
    const char *team = NULL, *name = sentence + 1;   /* without the '#' */
    UTIL_ClientPrintAll(HUD_PRINTCENTER, sentence, NULL, NULL);
    switch (event) {
    case ROUND_TARGET_BOMB:
    case ROUND_VIP_ASSASSINATED:
    case ROUND_TERRORISTS_ESCAPED:
    case ROUND_TERRORISTS_WIN:
    case ROUND_HOSTAGE_NOT_RESCUED:
    case ROUND_VIP_NOT_ESCAPED:
        team = GetTeam(TERRORIST);
        V_CBotManager_OnEvent(TheBots, EVENT_TERRORISTS_WIN, NULL, NULL);
        break;
    case ROUND_VIP_ESCAPED:
    case ROUND_CTS_PREVENT_ESCAPE:
    case ROUND_ESCAPING_TERRORISTS_NEUTRALIZED:
    case ROUND_BOMB_DEFUSED:
    case ROUND_CTS_WIN:
    case ROUND_ALL_HOSTAGES_RESCUED:
    case ROUND_TARGET_SAVED:
    case ROUND_TERRORISTS_NOT_ESCAPED:
        team = GetTeam(CT);
        V_CBotManager_OnEvent(TheBots, EVENT_CTS_WIN, NULL, NULL);
        break;
    default:
        V_CBotManager_OnEvent(TheBots, EVENT_ROUND_DRAW, NULL, NULL);
        break;
    }
    if (rules) {
        if (team) UTIL_LogPrintf("Team \"%s\" triggered \"%s\" (CT \"%i\") (T \"%i\")\n", team, name, rules->m_iNumCTWins, rules->m_iNumTerroristWins);
        else UTIL_LogPrintf("World triggered \"%s\" (CT \"%i\") (T \"%i\")\n", name, rules->m_iNumCTWins, rules->m_iNumTerroristWins);
    }
    UTIL_LogPrintf("World triggered \"Round_End\"\n");
}

/* 143B00: CHalfLifeMultiplay_ReadMultiplayCvars */
void CHalfLifeMultiplay_ReadMultiplayCvars(CHalfLifeMultiplay *self)
{
    self->m_iRoundTime = (int)((xreal)g_engfuncs.pfnCVarGetFloat("mp_roundtime") * 60);
    self->m_iC4Timer = (int)g_engfuncs.pfnCVarGetFloat("mp_c4timer");
    self->m_iIntroRoundTime = (int)g_engfuncs.pfnCVarGetFloat("mp_freezetime");
    self->m_iLimitTeams = (int)g_engfuncs.pfnCVarGetFloat("mp_limitteams");
    self->m_iBombsExplode = (int)g_engfuncs.pfnCVarGetFloat("mp_bombsexplode");
    self->m_iNumberOfBombers = (int)g_engfuncs.pfnCVarGetFloat("mp_numberofbombers");
    self->m_iBombMagnitude = (int)g_engfuncs.pfnCVarGetFloat("mp_bombmagnitude");
    self->m_iAutoBalance = (int)g_engfuncs.pfnCVarGetFloat("mp_autobalance");
    if (self->m_iRoundTime > 540) {
        g_engfuncs.pfnCVarSetFloat("mp_roundtime", 9);
        self->m_iRoundTime = 540;
    } else if (self->m_iRoundTime < 60) {
        g_engfuncs.pfnCVarSetFloat("mp_roundtime", 1);
        self->m_iRoundTime = 60;
    }
    if (self->m_iIntroRoundTime > 60) {
        g_engfuncs.pfnCVarSetFloat("mp_freezetime", 60);
        self->m_iIntroRoundTime = 60;
    } else if (self->m_iIntroRoundTime < 0) {
        g_engfuncs.pfnCVarSetFloat("mp_freezetime", 0);
        self->m_iIntroRoundTime = 0;
    }
    if (self->m_iC4Timer > 90) {
        g_engfuncs.pfnCVarSetFloat("mp_c4timer", 90);
        self->m_iC4Timer = 90;
    } else if (self->m_iC4Timer < 10) {
        g_engfuncs.pfnCVarSetFloat("mp_c4timer", 10);
        self->m_iC4Timer = 10;
    }
    if (self->m_iLimitTeams > 20) {
        g_engfuncs.pfnCVarSetFloat("mp_limitteams", 20);
        self->m_iLimitTeams = 20;
    } else if (self->m_iLimitTeams < 1) {
        g_engfuncs.pfnCVarSetFloat("mp_limitteams", 0);
        self->m_iLimitTeams = 20;
    }
}

static int ReadLimit(const char *cvar, int *limit)
{
    *limit = (int)g_engfuncs.pfnCVarGetFloat(cvar);
    if (*limit >= 0) return *limit;
    *limit = 0;
    g_engfuncs.pfnCVarSetFloat(cvar, 0);
    return 0;
}

static void ExecuteConfig(const char *cvar, const char *message)
{
    const char *cfgfile = g_engfuncs.pfnCVarGetString(cvar);
    if (cfgfile && *cfgfile) {
        char szCommand[256];
        g_engfuncs.pfnAlertMessage(AT_CONSOLE, message);
        sprintf(szCommand, "exec %s\n", cfgfile);
        g_engfuncs.pfnServerCommand(szCommand);
    }
}

/* 143CB0: CHalfLifeMultiplay_CHalfLifeMultiplay */
CHalfLifeMultiplay *CHalfLifeMultiplay_CHalfLifeMultiplay(CHalfLifeMultiplay *self)
{
    self->vtbl = CHalfLifeMultiplay_vtbl;
    self->m_VoiceGameMgr.vtbl = CVoiceGameMgr_vtbl;
    self->m_VoiceGameMgr.m_UpdateInterval = 0;
    self->m_VoiceGameMgr.m_nMaxPlayers = 0;
    CVoiceGameMgr_Init(&self->m_VoiceGameMgr, &g_GameMgrHelper, gpGlobals->maxClients);
    CHalfLifeMultiplay_RefreshSkillData(self);
    self->m_flIntermissionEndTime = 0;
    self->m_flIntermissionStartTime = 0;
    self->m_flRestartRoundTime = 0;
    self->m_iAccountCT = 0;
    self->m_iAccountTerrorist = 0;
    self->m_iHostagesRescued = 0;
    self->m_iRoundWinStatus = WINSTATUS_NONE;
    self->m_iNumCTWins = 0;
    self->m_iNumTerroristWins = 0;
    self->m_pVIP = NULL;
    self->m_iNumCT = 0;
    self->m_iNumTerrorist = 0;
    self->m_iNumSpawnableCT = 0;
    self->m_iNumSpawnableTerrorist = 0;
    self->m_bMapHasCameras = 2;
    g_fGameOver = 0;
    self->m_iLoserBonus = REWARD_LOSER_BONUS_DEFAULT;
    self->m_iNumConsecutiveCTLoses = 0;
    self->m_iNumConsecutiveTerroristLoses = 0;
    self->m_iC4Guy = 0;
    self->m_bBombDefused = FALSE;
    self->m_bTargetBombed = FALSE;
    self->m_bFreezePeriod = TRUE;
    self->m_bLevelInitialized = FALSE;
    self->m_tmNextPeriodicThink = 0;
    self->m_bGameStarted = FALSE;
    self->m_bCompleteReset = FALSE;
    self->m_flRequiredEscapeRatio = 0.5;
    self->m_iNumEscapers = 0;
    self->m_bCTCantBuy = FALSE;   /* by default everyone can buy */
    self->m_bTCantBuy = FALSE;
    self->m_flBombRadius = 500;
    self->m_iTotalGunCount = 0;
    self->m_iTotalGrenadeCount = 0;
    self->m_iTotalArmourCount = 0;
    self->m_iConsecutiveVIP = 0;
    self->m_iUnBalancedRounds = 0;
    self->m_iNumEscapeRounds = 0;
    self->m_bRoundTerminating = FALSE;
    g_iHostageNumber = 0;
    self->m_flTerroristScale = 1;
    self->m_flCTScale = 1;
    self->m_flMatchOverTime = -1;
    g_iRoundWinReason = 0;
    ReadLimit("mp_maxrounds", &self->m_iMaxRounds);
    self->m_iTotalRoundsPlayed = 0;
    g_nRoundsPlayed = 0;
    ReadLimit("mp_winlimit", &self->m_iMaxRoundsWon);
    memset(self->m_iMapVotes, 0, sizeof(self->m_iMapVotes));
    self->m_iLastPick = 1;
    self->m_bMapHasEscapeZone = FALSE;
    self->m_iMapHasVIPSafetyZone = 0;
    self->m_bMapHasBombZone = FALSE;
    self->m_bMapHasRescueZone = FALSE;
    self->m_iStoredSpectValue = (int)cv_allow_spectators.value;
    for (int j = 0; j < 5; j++) self->m_pVIPQueue[j] = NULL;
    g_engfuncs.pfnCVarSetFloat("cl_himodels", 0);
    CHalfLifeMultiplay_ReadMultiplayCvars(self);
    self->m_fMaxIdlePeriod = self->m_iRoundTime * 2;
    self->m_iIntroRoundTime += 2;
    self->m_iRoundTimeSecs = self->m_iIntroRoundTime;
    if (g_engfuncs.pfnIsDedicatedServer()) ExecuteConfig("servercfgfile", "Executing dedicated server config file\n");
    else if (Xbox_IsSinglePlayer()) ExecuteConfig("spservercfgfile", "Executing single-player server config file\n");
    else ExecuteConfig("lservercfgfile", "Executing listen server config file\n");
    self->m_fRoundStartTime = 0;
    self->m_fRoundStartTimeReal = 0;
    InstallBotControl();
    if (!g_pHostages) {   /* InstallHostageManager */
        CHostageManager *manager = malloc(0x54);
        if (manager) {
            manager->vtbl = HostageManager_vtbl;
            manager->m_hostageCount = 0;
        }
        g_pHostages = manager;
    }
    return self;
}

/* 144070: CHalfLifeMultiplay_RefreshSkillData */
void CHalfLifeMultiplay_RefreshSkillData(CHalfLifeMultiplay *self)
{
    CGameRules_RefreshSkillData(self);   /* load all default values, then override some for multiplay */
    gSkillData.suitchargerCapacity = 30;
    gSkillData.plrDmgCrowbar = 25;
    gSkillData.plrDmg9MM = 12;
    gSkillData.plrDmg357 = 40;
    gSkillData.plrDmgMP5 = 12;
    gSkillData.plrDmgM203Grenade = 100;
    gSkillData.plrDmgBuckshot = 20;
    gSkillData.plrDmgCrossbowClient = 20;
    gSkillData.plrDmgRPG = 120;
    gSkillData.plrDmgEgonWide = 20;
    gSkillData.plrDmgEgonNarrow = 10;
    gSkillData.plrDmgHandGrenade = 100;
    gSkillData.plrDmgSatchel = 120;
    gSkillData.plrDmgTripmine = 150;
    gSkillData.plrDmgHornet = 10;
}

/* 144110: CHalfLifeMultiplay_RemoveGuns */
void CHalfLifeMultiplay_RemoveGuns(CHalfLifeMultiplay *self)
{
    CBaseEntity *toremove = NULL;
    while ((toremove = UTIL_FindEntityByClassname(toremove, "weaponbox"))) CWeaponBox_Kill(toremove);
}

/* 1441A0: CHalfLifeMultiplay_UpdateAutoBalance (Xbox, mp_autobalance: the winners get weaker, then the losers stronger).  winner: 0 CTs, 1 Terrorists */
void CHalfLifeMultiplay_UpdateAutoBalance(CHalfLifeMultiplay *self, int winner)
{
    if (!g_pGameRules->m_iAutoBalance) {
        self->m_flCTScale = 1;
        self->m_flTerroristScale = 1;
    } else if (winner == 0) {
        if (self->m_flCTScale > 1) self->m_flCTScale = (xreal)self->m_flCTScale - 0.1f;
        else self->m_flTerroristScale = (xreal)self->m_flTerroristScale + 0.1f;
    } else if (winner == 1) {
        if (self->m_flTerroristScale > 1) self->m_flTerroristScale = (xreal)self->m_flTerroristScale - 0.1f;
        else self->m_flCTScale = (xreal)self->m_flCTScale + 0.1f;
    }
}

/* 144240: CHalfLifeMultiplay_UpdateTeamScores */
void CHalfLifeMultiplay_UpdateTeamScores(CHalfLifeMultiplay *self)
{
    MESSAGE_BEGIN(MSG_ALL, gmsgTeamScore, NULL, NULL);
    WRITE_STRING(GetTeam(CT));
    WRITE_SHORT(self->m_iNumCTWins);
    MESSAGE_END();
    MESSAGE_BEGIN(MSG_ALL, gmsgTeamScore, NULL, NULL);
    WRITE_STRING(GetTeam(TERRORIST));
    WRITE_SHORT(self->m_iNumTerroristWins);
    MESSAGE_END();
}

static void RestartOther(const char *szClassname)
{
    CBaseEntity *pEntity = NULL;
    while ((pEntity = UTIL_FindEntityByClassname(pEntity, szClassname))) V_CBaseEntity_Restart(pEntity);
}

static void RemoveOther(const char *szClassname, int nRemoveCount)
{
    CBaseEntity *pEntity = UTIL_FindEntityByClassname(NULL, szClassname);
    for (int i = 0; pEntity && (nRemoveCount == 0 || i < nRemoveCount); i++) {
        UTIL_Remove(pEntity);
        pEntity = UTIL_FindEntityByClassname(pEntity, szClassname);
    }
}

GLOBAL(unsigned short, g_usResetDecals);   /* 5283E8 */

/* 1442A0: CHalfLifeMultiplay_CleanUpMap */
void CHalfLifeMultiplay_CleanUpMap(CHalfLifeMultiplay *self)
{
    /* recreate all the map entities from the map data */
    RestartOther("light");
    RestartOther("func_breakable");
    RestartOther("func_door");
    RestartOther("func_water");
    RestartOther("func_door_rotating");
    RestartOther("func_tracktrain");
    RestartOther("func_vehicle");
    RestartOther("func_train");
    RestartOther("armoury_entity");
    RestartOther("ambient_generic");
    RestartOther("env_sprite");
    /* remove grenades and defuse kits */
    RemoveOther("grenade", 20);
    RemoveOther("item_thighpack", 0);
    V_CHalfLifeMultiplay_RemoveGuns(self);
    if (g_fClientSide) CLIENT_PlaybackEvent(FEV_GLOBAL_RELIABLE, NULL, g_usResetDecals, 0, g_vecZero, g_vecZero, 0, 0, 0, 0, 0, 0);
    else g_engfuncs.pfnPlaybackEvent(FEV_GLOBAL_RELIABLE, NULL, g_usResetDecals, 0, g_vecZero, g_vecZero, 0, 0, 0, 0, 0, 0);
}

/* queues a hint for the player's screen (at most 8) */
static void HintMessage(CBasePlayer *player, const char *message, BOOL bIfAlive)
{
    if ((bIfAlive && !V_CBaseEntity_IsAlive(player)) || !player->m_bShowHints || player->m_iHintCount >= 8) return;
    player->m_pszHints[player->m_iHintTail] = message;
    player->m_iHintTail = (player->m_iHintTail + 1) % 8;
    player->m_iHintCount++;
}

static void GiveC4To(CBasePlayer *player)
{
    player->m_bHasC4 = TRUE;
    CBasePlayer_GiveNamedItem(player, "weapon_c4");
    CBasePlayer_SetBombIcon(player, FALSE);
    player->pev->body = 1;
    player->m_flDisplayHistory |= DHF_BOMB_RETRIEVED;
    HintMessage(player, "#Hint_you_have_the_bomb", TRUE);
    edict_t *ed = ENT(player->pev);
    const char *authId = g_engfuncs.pfnGetPlayerAuthId(ed);
    int userId = g_engfuncs.pfnGetPlayerUserId(ed);
    UTIL_LogPrintf("\"%s<%i><%s><TERRORIST>\" triggered \"Spawned_With_The_Bomb\"\n", STRING(player->pev->netname), userId, authId);
}

/* 144960: CHalfLifeMultiplay_GiveC4 */
void CHalfLifeMultiplay_GiveC4(CHalfLifeMultiplay *self)
{
    /* the terrorists take turns */
    self->m_iC4Guy++;
    if (self->m_iC4Guy > self->m_iNumTerrorist) self->m_iC4Guy = 1;
    int iTemp = 0;
    FOR_EACH_PLAYER_ENTITY(pEntity) {
        if (!V_CBaseEntity_IsPlayer(pEntity) || pEntity->pev->flags == DORMANT_ONLY) continue;
        CBasePlayer *player = GetClassPtr_CBasePlayer(pEntity->pev);
        if (player->pev->deadflag != DEAD_NO || player->m_iTeam != TERRORIST) continue;
        if (++iTemp == self->m_iC4Guy) GiveC4To(player);
    }
    if (IsThereABomber()) return;
    /* nobody got it: start again with the first one */
    self->m_iC4Guy = 0;
    FOR_EACH_PLAYER_ENTITY(pEntity) {
        if (!V_CBaseEntity_IsPlayer(pEntity) || pEntity->pev->flags == DORMANT_ONLY) continue;
        CBasePlayer *player = GetClassPtr_CBasePlayer(pEntity->pev);
        if (player->pev->deadflag == DEAD_NO && player->m_iTeam == TERRORIST) {
            GiveC4To(player);
            return;
        }
    }
}

/* 144D30: TerminateRound */
void TerminateRound(int iWinStatus, float tmDelay)
{
    CHalfLifeMultiplay *rules = g_pGameRules;
    rules->m_iRoundWinStatus = iWinStatus;
    rules->m_bRoundTerminating = TRUE;
    rules->m_flRestartRoundTime = (xreal)tmDelay + gpGlobals->time;
    if (g_bShowRoundEnd) {
        char szDebug[256];
        Xbox_StartRoundEndFade(iWinStatus, 5);
        MESSAGE_BEGIN(MSG_ALL, gmsgRoundWin, NULL, NULL);
        WRITE_SHORT(iWinStatus);
        WRITE_BYTE((signed char)g_iRoundWinReason);
        MESSAGE_END();
        g_flRoundEndTime = (xreal)gpGlobals->time + 4;
        g_bRoundEndPending = TRUE;
        sprintf(szDebug, "                                                                TerminateRound %d\n", iWinStatus);   /* left over from debugging */
    }
    if (g_pGameEvents) {
        switch (iWinStatus) {
        case WINSTATUS_CTS: GameEvents_Fire(g_pGameEvents, 13); break;
        case WINSTATUS_TERRORISTS: GameEvents_Fire(g_pGameEvents, 14); break;
        case WINSTATUS_DRAW: GameEvents_Fire(g_pGameEvents, 15); break;
        }
    }
    NetGame_SendRoundEnd(&g_NetGame);
}

/* pays the winners, counts the win (unless too few players are there), shows the message and ends the round */
static void TeamWins(CHalfLifeMultiplay *self, int team, int bNeededPlayers, int iAccount, const char *sentence, int event)
{
    Broadcast(team == CT ? "ctwin" : "terwin");
    if (team == CT) self->m_iAccountCT = iAccount;
    else self->m_iAccountTerrorist = iAccount;
    if (!bNeededPlayers) {
        if (team == CT) self->m_iNumCTWins++;
        else self->m_iNumTerroristWins++;
        CHalfLifeMultiplay_UpdateAutoBalance(self, team == CT ? 0 : 1);
        CHalfLifeMultiplay_UpdateTeamScores(self);
    }
    EndRoundMessage(sentence, event);
}

/* 144E20: CHalfLifeMultiplay_CheckWinConditions (ends the round when a team has won; also starts the game when both teams have players) */
void CHalfLifeMultiplay_CheckWinConditions(CHalfLifeMultiplay *self)
{
    /* if a winner has already been determined, then get the heck out of here */
    if (self->m_iRoundWinStatus != WINSTATUS_NONE) return;

    /* InitializePlayerCounts */
    int bNeededPlayers = FALSE, NumDeadCT = 0, NumDeadTerrorist = 0, NumAliveCT = 0, NumAliveTerrorist = 0;
    self->m_iNumSpawnableCT = 0;
    self->m_iNumSpawnableTerrorist = 0;
    self->m_iNumCT = 0;
    self->m_iNumTerrorist = 0;
    self->m_iHaveEscaped = 0;
    FOR_EACH_PLAYER_ENTITY(pEntity) {
        CBasePlayer *player = GetClassPtr_CBasePlayer(pEntity->pev);
        if (pEntity->pev->flags == DORMANT_ONLY) continue;
        if (player->m_iTeam == CT) {
            self->m_iNumCT++;
            if (player->m_iMenu != Menu_ChooseAppearance) self->m_iNumSpawnableCT++;
            if (player->pev->deadflag != DEAD_NO) NumDeadCT++;
            else NumAliveCT++;
        } else if (player->m_iTeam == TERRORIST) {
            self->m_iNumTerrorist++;
            if (player->m_iMenu != Menu_ChooseAppearance) self->m_iNumSpawnableTerrorist++;
            if (player->pev->deadflag != DEAD_NO) NumDeadTerrorist++;
            else NumAliveTerrorist++;
            if (player->m_bEscaped == TRUE) self->m_iHaveEscaped++;
        }
    }
    char szDebug[256];
    sprintf(szDebug, "CT=%d,T=%d,DCT=%d,DT=%d\n", self->m_iNumCT, self->m_iNumTerrorist, NumDeadCT, NumDeadTerrorist);   /* left over from debugging */

    /* other player's check */
    if ((!self->m_iNumSpawnableTerrorist || !self->m_iNumSpawnableCT) && !Xbox_IsSinglePlayer()) {
        UTIL_ClientPrintAll(HUD_PRINTCONSOLE, "#Game_scoring", NULL, NULL);
        bNeededPlayers = TRUE;
        self->m_bGameStarted = FALSE;
    }
    if (!self->m_bGameStarted && self->m_iNumSpawnableTerrorist && self->m_iNumSpawnableCT && NumAliveTerrorist && NumAliveCT) {
        /* start the round immediately when the first person joins */
        UTIL_LogPrintf("World triggered \"Game_Commencing\"\n");
        self->m_bFreezePeriod = FALSE;   /* make sure we are not on the FreezePeriod */
        self->m_bCompleteReset = TRUE;
        EndRoundMessage("#Game_Commencing", ROUND_GAME_COMMENCE);
        g_bShowRoundEnd = FALSE;
        TerminateRound(WINSTATUS_DRAW, Xbox_IsSinglePlayer() ? 0 : 3);
        self->m_bGameStarted = TRUE;
        g_bShowRoundEnd = TRUE;
        return;
    }
    if ((xreal)gpGlobals->time - self->m_fRoundStartTime < 5) return;

    /* assassination / VIP scenario */
    if (self->m_iMapHasVIPSafetyZone == 1 && self->m_pVIP) {
        if (self->m_pVIP->m_bEscaped == TRUE) {
            Broadcast("ctwin");
            self->m_iAccountCT += REWARD_VIP_ESCAPED;
            if (!bNeededPlayers) {
                self->m_iNumCTWins++;
                CHalfLifeMultiplay_UpdateAutoBalance(self, 0);
                CHalfLifeMultiplay_UpdateTeamScores(self);
            }
            MESSAGE_BEGIN(MSG_SPEC, SVC_DIRECTOR, NULL, NULL);
            WRITE_BYTE(9);   /* command length in bytes */
            WRITE_BYTE(DRC_CMD_EVENT);
            WRITE_SHORT(g_engfuncs.pfnIndexOfEdict(ENT(self->m_pVIP->pev)));
            WRITE_SHORT(0);
            WRITE_LONG(15 | DRC_FLAG_FINAL);   /* event of high priority */
            MESSAGE_END();
            EndRoundMessage("#VIP_Escaped", ROUND_VIP_ESCAPED);
            TerminateRound(WINSTATUS_CTS, 5);
            return;
        }
        if (self->m_pVIP->pev->deadflag != DEAD_NO) {
            TeamWins(self, TERRORIST, bNeededPlayers, self->m_iAccountTerrorist + REWARD_VIP_ASSASSINATED, "#VIP_Assassinated", ROUND_VIP_ASSASSINATED);
            TerminateRound(WINSTATUS_TERRORISTS, 5);
            return;
        }
    }

    /* prison escape */
    if (self->m_bMapHasEscapeZone == TRUE) {
        xreal ratio = (xreal)self->m_iHaveEscaped / self->m_iNumEscapers;
        float flEscapeRatio = ratio;   /* not a number when nobody could escape: counts as less, and pays 0 (hence the 64-bit conversions) */
        if (ratio >= self->m_flRequiredEscapeRatio) {
            TeamWins(self, TERRORIST, bNeededPlayers, self->m_iAccountTerrorist + REWARD_TERRORISTS_ESCAPED, "#Terrorists_Escaped", ROUND_TERRORISTS_ESCAPED);
            TerminateRound(WINSTATUS_TERRORISTS, 5);
            return;
        }
        if (NumAliveTerrorist == 0) {
            if (flEscapeRatio < self->m_flRequiredEscapeRatio) {
                TeamWins(self, CT, bNeededPlayers, (int)(long long)(((xreal)1 - flEscapeRatio) * REWARD_CTS_PREVENT_ESCAPE + self->m_iAccountCT), "#CTs_PreventEscape", ROUND_CTS_PREVENT_ESCAPE);
                TerminateRound(WINSTATUS_CTS, 5);
                return;
            }
            if (NumDeadTerrorist != 0 && self->m_iNumSpawnableCT > 0) {
                TeamWins(self, CT, bNeededPlayers, (int)(long long)(((xreal)1 - flEscapeRatio) * REWARD_ESCAPING_TERRORISTS_NEUTRALIZED + self->m_iAccountCT),
                    "#Escaping_Terrorists_Neutralized", ROUND_ESCAPING_TERRORISTS_NEUTRALIZED);
                TerminateRound(WINSTATUS_CTS, 5);
                return;
            }
        }
    }

    /* bomb */
    if (self->m_bTargetBombed == TRUE && self->m_bMapHasBombTarget == TRUE) {
        TeamWins(self, TERRORIST, bNeededPlayers, self->m_iAccountTerrorist + REWARD_TARGET_BOMB, "#Target_Bombed", ROUND_TARGET_BOMB);
        g_iRoundWinReason = 2;
        TerminateRound(WINSTATUS_TERRORISTS, 5);
        Training_OnTargetBombed();
        return;
    }
    if (self->m_bBombDefused == TRUE && self->m_bMapHasBombTarget == TRUE) {
        TeamWins(self, CT, bNeededPlayers, self->m_iAccountCT + REWARD_BOMB_DEFUSED, "#Bomb_Defused", ROUND_BOMB_DEFUSED);
        g_iRoundWinReason = 1;
        TerminateRound(WINSTATUS_CTS, 5);
        return;
    }

    /* team extermination */
    if (self->m_iNumCT > 0 && self->m_iNumSpawnableCT > 0 && self->m_iNumTerrorist > 0 && self->m_iNumSpawnableTerrorist > 0) {
        if (NumAliveTerrorist == 0 && NumDeadTerrorist != 0) {
            int bActiveBomb = FALSE;
            CBaseEntity *pBomb = NULL;
            while ((pBomb = UTIL_FindEntityByClassname(pBomb, "grenade")))
                if (((CGrenade *)pBomb)->m_bIsC4 == TRUE && !((CGrenade *)pBomb)->m_bJustBlew) bActiveBomb = TRUE;
            if (bActiveBomb) return;   /* the bomb still has to be defused */
            TeamWins(self, CT, bNeededPlayers, self->m_iAccountCT + (self->m_bMapHasBombTarget ? REWARD_BOMB_EXPLODED_ELIMINATION : REWARD_ELIMINATION), "#CTs_Win", ROUND_CTS_WIN);
            TerminateRound(WINSTATUS_CTS, g_bNoRoundEndDelay ? 0 : 5);
            GameEvents_OnCTsWin();
            return;
        }
        if (NumAliveCT == 0 && NumDeadCT != 0) {
            TeamWins(self, TERRORIST, bNeededPlayers, self->m_iAccountTerrorist + (self->m_bMapHasBombTarget ? REWARD_BOMB_EXPLODED_ELIMINATION : REWARD_ELIMINATION),
                "#Terrorists_Win", ROUND_TERRORISTS_WIN);
            TerminateRound(WINSTATUS_TERRORISTS, g_bNoRoundEndDelay ? 0 : 5);
            return;
        }
    } else if (NumAliveCT == 0 && NumAliveTerrorist == 0) {
        if (!Xbox_IsTraining()) {
            EndRoundMessage("#Round_Draw", ROUND_END_DRAW);
            Broadcast("rounddraw");
            TerminateRound(WINSTATUS_DRAW, g_bNoRoundEndDelay ? 0 : 5);
            return;
        }
        if (g_iTrainingTeam == 1) {
            Broadcast("ctwin");
            EndRoundMessage("#CTs_Win", ROUND_CTS_WIN);
            TerminateRound(WINSTATUS_CTS, 5);
            Training_OnCTsWin();
        } else if (g_iTrainingTeam == 2) {
            Broadcast("terwin");
            EndRoundMessage("#Terrorists_Win", ROUND_TERRORISTS_WIN);
            TerminateRound(WINSTATUS_TERRORISTS, 5);
            Training_OnTerroristsWin();
        }
    }

    /* hostage rescue */
    int nHostages = 0, bHostageAlive = FALSE;
    CBaseEntity *hostage = NULL;
    while ((hostage = UTIL_FindEntityByClassname(hostage, "hostage_entity"))) {
        nHostages++;
        if (hostage->pev->takedamage == DAMAGE_YES) bHostageAlive = TRUE;   /* neither rescued nor dead */
    }
    if (bHostageAlive || nHostages <= 0) return;
    if (self->m_iHostagesRescued >= nHostages * 0.5) {
        TeamWins(self, CT, bNeededPlayers, self->m_iAccountCT + REWARD_ALL_HOSTAGES_RESCUED, "#All_Hostages_Rescued", ROUND_ALL_HOSTAGES_RESCUED);
        g_iRoundWinReason = 1;
        TerminateRound(WINSTATUS_CTS, 5);
        Training_OnHostagesRescued();
    } else if (Xbox_IsTraining()) {
        Broadcast("terwin");
        EndRoundMessage("#Terrorists_Win", ROUND_TERRORISTS_WIN);
        TerminateRound(WINSTATUS_TERRORISTS, 5);
        Training_OnHostagesNotRescued();
    }
}

/* 145E60: CHalfLifeMultiplay_SwapAllPlayers */
void CHalfLifeMultiplay_SwapAllPlayers(CHalfLifeMultiplay *self)
{
    FOR_EACH_PLAYER_ENTITY(pEntity)
        if (pEntity->pev->flags != DORMANT_ONLY) CBasePlayer_SwitchTeam(GetClassPtr_CBasePlayer(pEntity->pev));
    short iTemp = self->m_iNumCTWins;   /* swap the team wins */
    self->m_iNumCTWins = self->m_iNumTerroristWins;
    self->m_iNumTerroristWins = iTemp;
    CHalfLifeMultiplay_UpdateTeamScores(self);
}

/* 145F30: CHalfLifeMultiplay_BalanceTeams */
void CHalfLifeMultiplay_BalanceTeams(CHalfLifeMultiplay *self)
{
    int iTeamToSwap, iNumToSwap;
    if (self->m_iMapHasVIPSafetyZone == 1) {
        /* the ratio of teams for assassination maps: 55 % CTs */
        int iTotal = self->m_iNumCT + self->m_iNumTerrorist, iDesiredNumCT;
        if (iTotal % 2 != 0) iDesiredNumCT = 1 - (int)((xreal)iTotal * -0.55);   /* uh oh, odd number of players */
        else iDesiredNumCT = iTotal / 2;
        int iDesiredNumTerrorist = iTotal - iDesiredNumCT;
        if (self->m_iNumCT < iDesiredNumCT) {
            iTeamToSwap = TERRORIST;
            iNumToSwap = iDesiredNumCT - self->m_iNumCT;
        } else if (self->m_iNumTerrorist < iDesiredNumTerrorist) {
            iTeamToSwap = CT;
            iNumToSwap = iDesiredNumTerrorist - self->m_iNumTerrorist;
        } else
            return;
    } else {
        if (self->m_iNumTerrorist < self->m_iNumCT) {
            iTeamToSwap = CT;
            iNumToSwap = (self->m_iNumCT - self->m_iNumTerrorist) / 2;
        } else if (self->m_iNumTerrorist > self->m_iNumCT) {
            iTeamToSwap = TERRORIST;
            iNumToSwap = (self->m_iNumTerrorist - self->m_iNumCT) / 2;
        } else
            return;
    }
    if (iNumToSwap > 4) iNumToSwap = 4;   /* don't swap more than 4 players at a time */
    for (int i = 1; i <= iNumToSwap; i++) {
        /* last person to join the server */
        int iHighestUserID = 0;
        CBasePlayer *toSwap = NULL;
        FOR_EACH_PLAYER_ENTITY(pEntity) {
            if (pEntity->pev->flags == DORMANT_ONLY) continue;
            CBasePlayer *player = GetClassPtr_CBasePlayer(pEntity->pev);
            if (player->m_iTeam == iTeamToSwap && g_engfuncs.pfnGetPlayerUserId(ENT(player->pev)) > iHighestUserID && self->m_pVIP != player) {
                iHighestUserID = g_engfuncs.pfnGetPlayerUserId(ENT(player->pev));
                toSwap = player;
            }
        }
        if (toSwap) CBasePlayer_SwitchTeam(toSwap);
    }
    self->m_iNumCT = CountTeamPlayers(CT, FALSE);
    self->m_iNumTerrorist = CountTeamPlayers(TERRORIST, FALSE);
    if (!self->m_bGameStarted) {
        self->m_iRoundWinStatus = WINSTATUS_NONE;
        V_CHalfLifeMultiplay_CheckWinConditions(self);
    }
}

/* 146150: CHalfLifeMultiplay_CheckMapConditions (which objectives does this map have) */
void CHalfLifeMultiplay_CheckMapConditions(CHalfLifeMultiplay *self)
{
    if (UTIL_FindEntityByClassname(NULL, "func_bomb_target")) {
        self->m_bMapHasBombTarget = TRUE;
        self->m_bMapHasBombZone = TRUE;
    } else {
        self->m_bMapHasBombTarget = UTIL_FindEntityByClassname(NULL, "info_bomb_target") != NULL;
        self->m_bMapHasBombZone = FALSE;
    }
    self->m_bMapHasRescueZone = UTIL_FindEntityByClassname(NULL, "func_hostage_rescue") != NULL;
    self->m_bMapHasBuyZone = UTIL_FindEntityByClassname(NULL, "func_buyzone") != NULL;
    self->m_bMapHasEscapeZone = UTIL_FindEntityByClassname(NULL, "func_escapezone") != NULL;
    self->m_iMapHasVIPSafetyZone = UTIL_FindEntityByClassname(NULL, "func_vip_safetyzone") ? 1 : 2;
}

/* the raw private data of client slot i, NULL for a free slot */
static CBasePlayer *ClientBySlot(int i)
{
    if (i <= 0 || i > gpGlobals->maxClients) return NULL;
    edict_t *pent = g_engfuncs.pfnPEntityOfEntIndex(i);
    return pent && !EDICT_FREE(pent) ? pent->pvPrivateData : NULL;
}

/* InfoMapBuyParam::m_iBuyingStatus */
enum { BUYING_EVERYONE, BUYING_ONLY_CTS, BUYING_ONLY_TERRORISTS, BUYING_NO_ONE };

/* 1462B0: CHalfLifeMultiplay_RestartRound */
void CHalfLifeMultiplay_RestartRound(CHalfLifeMultiplay *self)
{
    char ambience[260];
    self->m_iTotalRoundsPlayed++;
    g_nRoundsPlayed++;
    g_x37CA8C = 4000;
    self->m_flMatchOverTime = -1;
    g_x55234C = 0;
    VoiceManager_Update(&g_VoiceManager);
    Xbox_PlayMapAmbience(Xbox_GetMapPath(ambience, sizeof(ambience)));
    NetGame_SendRoundStart(&g_NetGame);
    ClearBodyQue();
    /* hardlock the player accelaration to 5.0 */
    g_engfuncs.pfnCVarSetFloat("sv_accelerate", 5);
    g_engfuncs.pfnCVarSetFloat("sv_friction", 4);
    g_engfuncs.pfnCVarSetFloat("sv_stopspeed", 75);
    /* tabulate the number of players on each team */
    self->m_iNumCT = CountTeamPlayers(CT, FALSE);
    self->m_iNumTerrorist = CountTeamPlayers(TERRORIST, FALSE);
    /* reset the dropped bomb on everyone's radar */
    if (self->m_bMapHasBombTarget) {
        MESSAGE_BEGIN(MSG_ALL, gmsgBombPickup, NULL, NULL);
        MESSAGE_END();
    }
    /* reset all players health for HLTV */
    MESSAGE_BEGIN(MSG_SPEC, gmsgHLTV, NULL, NULL);
    WRITE_BYTE(0);   /* 0 = all players */
    WRITE_BYTE(100 | DRC_FLAG_FACEPLAYER);
    MESSAGE_END();
    /* reset all players FOV for HLTV */
    MESSAGE_BEGIN(MSG_SPEC, gmsgHLTV, NULL, NULL);
    WRITE_BYTE(0);
    WRITE_BYTE(0);
    MESSAGE_END();
    if (g_engfuncs.pfnCVarGetFloat("mp_autoteambalance") != 0 && self->m_iUnBalancedRounds >= 1) {
        if (!self->m_iNumCT || !self->m_iNumTerrorist) self->m_bCompleteReset = TRUE;
        CHalfLifeMultiplay_BalanceTeams(self);
    }
    if (self->m_iNumCT - self->m_iNumTerrorist >= 2 || self->m_iNumTerrorist - self->m_iNumCT >= 2) self->m_iUnBalancedRounds++;
    else self->m_iUnBalancedRounds = 0;
    /* warn the players of an impending auto-balance next round */
    if (g_engfuncs.pfnCVarGetFloat("mp_autoteambalance") != 0 && self->m_iUnBalancedRounds == 1)
        UTIL_ClientPrintAll(HUD_PRINTCENTER, "#Auto_Team_Balance_Next_Round", NULL, NULL);

    if (self->m_bCompleteReset) {
        if (cv_mp_timelimit.value < 0) g_engfuncs.pfnCVarSetFloat("mp_timelimit", 0);
        /* reset timelimit */
        g_flResetTime = gpGlobals->time;
        if (cv_mp_timelimit.value != 0) g_flTimeLimit = (xreal)cv_mp_timelimit.value * 60 + gpGlobals->time;
        /* reset total # of rounds played */
        self->m_iTotalRoundsPlayed = 0;
        g_nRoundsPlayed = 0;
        ReadLimit("mp_maxrounds", &self->m_iMaxRounds);
        ReadLimit("mp_winlimit", &self->m_iMaxRoundsWon);
        /* reset score info */
        self->m_iNumTerroristWins = 0;
        self->m_iNumCTWins = 0;
        self->m_iNumConsecutiveTerroristLoses = 0;
        self->m_iNumConsecutiveCTLoses = 0;
        self->m_flCTScale = 1;
        self->m_flTerroristScale = 1;
        CHalfLifeMultiplay_UpdateTeamScores(self);
        /* reset the player stats */
        for (int i = 1; i <= gpGlobals->maxClients; i++) {
            CBasePlayer *player = ClientBySlot(i);
            if (player && player->pev && !FNullEnt(ENT(player->pev))) CBasePlayer_Reset(player);
        }
    }
    self->m_bFreezePeriod = TRUE;
    self->m_bRoundTerminating = FALSE;
    CHalfLifeMultiplay_ReadMultiplayCvars(self);
    self->m_fMaxIdlePeriod = self->m_iRoundTime * 2;
    self->m_iRoundTimeSecs = self->m_iIntroRoundTime;

    /* check to see if there's a mapping info parameter entity */
    CMapInfo *mi = (CMapInfo *)UTIL_FindEntityByClassname(NULL, "info_map_parameters");
    if (mi) {
        switch (mi->m_iBuyingStatus) {
        case BUYING_EVERYONE:
            self->m_bCTCantBuy = FALSE;
            self->m_bTCantBuy = FALSE;
            g_engfuncs.pfnAlertMessage(AT_CONSOLE, "EVERYONE CAN BUY!\n");
            break;
        case BUYING_ONLY_CTS:
            self->m_bCTCantBuy = FALSE;
            self->m_bTCantBuy = TRUE;
            g_engfuncs.pfnAlertMessage(AT_CONSOLE, "Only CT's can buy!!\n");
            break;
        case BUYING_ONLY_TERRORISTS:
            self->m_bCTCantBuy = TRUE;
            self->m_bTCantBuy = FALSE;
            g_engfuncs.pfnAlertMessage(AT_CONSOLE, "Only T's can buy!!\n");
            break;
        case BUYING_NO_ONE:
            self->m_bCTCantBuy = TRUE;
            self->m_bTCantBuy = TRUE;
            g_engfuncs.pfnAlertMessage(AT_CONSOLE, "No one can buy!!\n");
            break;
        default:
            self->m_bCTCantBuy = FALSE;
            self->m_bTCantBuy = FALSE;
            break;
        }
        self->m_flBombRadius = mi->m_flBombRadius;
    }
    /* CheckMapConditions, with what a new round changes */
    if (UTIL_FindEntityByClassname(NULL, "func_bomb_target")) {
        self->m_bMapHasBombTarget = TRUE;
        self->m_bMapHasBombZone = TRUE;
    } else {
        self->m_bMapHasBombTarget = UTIL_FindEntityByClassname(NULL, "info_bomb_target") != NULL;
        self->m_bMapHasBombZone = FALSE;
    }
    self->m_bMapHasRescueZone = UTIL_FindEntityByClassname(NULL, "func_hostage_rescue") != NULL;
    self->m_bMapHasBuyZone = UTIL_FindEntityByClassname(NULL, "func_buyzone") != NULL;
    if (UTIL_FindEntityByClassname(NULL, "func_escapezone")) {
        /* swap teams after a set number of rounds */
        self->m_bMapHasEscapeZone = TRUE;
        self->m_iHaveEscaped = 0;
        self->m_iNumEscapers = 0;
        if (self->m_iNumEscapeRounds >= 3) {
            CHalfLifeMultiplay_SwapAllPlayers(self);
            self->m_iNumEscapeRounds = 0;
        }
        self->m_iNumEscapeRounds++;   /* increment the number of rounds played... after 8 rounds, the players will do a whole sale switch.. */
    } else
        self->m_bMapHasEscapeZone = FALSE;
    if (UTIL_FindEntityByClassname(NULL, "func_vip_safetyzone")) {
        CHalfLifeMultiplay_PickNextVIP(self);
        self->m_iConsecutiveVIP++;
        self->m_iMapHasVIPSafetyZone = 1;
    } else
        self->m_iMapHasVIPSafetyZone = 2;

    /* tally the hostages that are alive: the CTs get money for them */
    int acct_tmp = 0;
    CBaseEntity *hostage = NULL;
    while ((hostage = UTIL_FindEntityByClassname(hostage, "hostage_entity"))) {
        if (acct_tmp >= 2000) break;
        if (hostage->pev->solid != SOLID_NOT) {
            acct_tmp += REWARD_HOSTAGE_ALIVE;
            if (hostage->pev->deadflag == DEAD_DEAD) hostage->pev->deadflag = DEAD_RESPAWNABLE;
        }
        CHostage_RePosition(hostage);
    }

    /* scale up the loser bonus when teams fall into losing streaks */
    if (self->m_iRoundWinStatus == WINSTATUS_TERRORISTS) {
        /* check to see if they just broke a losing streak */
        if (self->m_iNumConsecutiveTerroristLoses > 1) self->m_iLoserBonus = REWARD_LOSER_BONUS_MIN;
        self->m_iNumConsecutiveTerroristLoses = 0;
        self->m_iNumConsecutiveCTLoses++;
    } else if (self->m_iRoundWinStatus == WINSTATUS_CTS) {
        if (self->m_iNumConsecutiveCTLoses > 1) self->m_iLoserBonus = REWARD_LOSER_BONUS_MIN;
        self->m_iNumConsecutiveCTLoses = 0;
        self->m_iNumConsecutiveTerroristLoses++;
    }
    /* check if the losing team is in a losing streak & that the loser bonus hasn't maxed out */
    if (self->m_iNumConsecutiveTerroristLoses > 1 && self->m_iLoserBonus < REWARD_LOSER_BONUS_MAX) self->m_iLoserBonus += REWARD_LOSER_BONUS_ADD;
    else if (self->m_iNumConsecutiveCTLoses > 1 && self->m_iLoserBonus < REWARD_LOSER_BONUS_MAX) self->m_iLoserBonus += REWARD_LOSER_BONUS_ADD;
    /* assign the wining and losing bonuses */
    if (self->m_iRoundWinStatus == WINSTATUS_TERRORISTS) {
        self->m_iAccountTerrorist += acct_tmp;
        self->m_iAccountCT += self->m_iLoserBonus;
    } else if (self->m_iRoundWinStatus == WINSTATUS_CTS) {
        self->m_iAccountCT += acct_tmp;
        if (!self->m_bMapHasEscapeZone) self->m_iAccountTerrorist += self->m_iLoserBonus;   /* only give them the bonus if this isn't an escape map */
    }
    /* update CT account based on number of hostages rescued */
    self->m_iAccountCT += self->m_iHostagesRescued * REWARD_RESCUED_HOSTAGE;
    g_bStatsReported = 0;
    g_iRoundWinReason = 0;
    self->m_fRoundStartTime = gpGlobals->time;
    self->m_fRoundStartTimeReal = gpGlobals->time;
    if (self->m_bCompleteReset) {
        /* we are starting fresh, so it's like no one has ever won or lost */
        self->m_iAccountCT = 0;
        self->m_iAccountTerrorist = 0;
        self->m_iNumTerroristWins = 0;
        self->m_iNumCTWins = 0;
        self->m_iNumConsecutiveTerroristLoses = 0;
        self->m_iNumConsecutiveCTLoses = 0;
        self->m_iLoserBonus = REWARD_LOSER_BONUS_DEFAULT;
    }
    V_CBotManager_RestartRound(TheBots);

    /* respawn all players */
    FOR_EACH_PLAYER_ENTITY(pEntity) {
        if (pEntity->pev->flags == DORMANT_ONLY) continue;
        CBasePlayer *player = GetClassPtr_CBasePlayer(pEntity->pev);
        player->m_iNumSpawns = 0;
        player->m_bReceivesNoMoneyNextRound = FALSE;
        if (player->m_iTeam == CT) CBasePlayer_AddAccount(player, self->m_iAccountCT, TRUE);
        else if (player->m_iTeam == TERRORIST) {
            /* add another potential escaper to the mix */
            self->m_iNumEscapers++;
            CBasePlayer_AddAccount(player, self->m_iAccountTerrorist, TRUE);
            /* if it's a prison scenario then don't give the Ts their guns */
            if (self->m_bMapHasEscapeZone == TRUE) player->m_bNotKilled = FALSE;
        }
        if (player->m_iTeam != UNASSIGNED && player->m_iTeam != SPECTATOR) {
            /* drop the C4 if the player is carrying it */
            if (player->m_bHasC4 == TRUE) CBasePlayer_DropPlayerItem(player, "weapon_c4", FALSE);
            CBasePlayer_RoundRespawn(player);
        }
    }
    /* respawn entities (glass, doors, etc..) */
    V_CHalfLifeMultiplay_CleanUpMap(self);
    /* give the C4 to the players */
    if (self->m_bMapHasBombTarget == TRUE) {
        int nBombers = g_pGameRules->m_iNumberOfBombers;
        if (nBombers > self->m_iNumTerrorist) nBombers = self->m_iNumTerrorist;
        while (nBombers-- > 0) V_CHalfLifeMultiplay_GiveC4(self);
    }
    /* reset game variables */
    self->m_flIntermissionEndTime = 0;
    self->m_flIntermissionStartTime = 0;
    self->m_flRestartRoundTime = 0;
    self->m_iAccountTerrorist = 0;
    self->m_iAccountCT = 0;
    self->m_iHostagesRescued = 0;
    self->m_iHostagesTouched = 0;
    self->m_iRoundWinStatus = WINSTATUS_NONE;
    self->m_bBombDefused = FALSE;
    self->m_bTargetBombed = FALSE;
    self->m_bLevelInitialized = FALSE;
    self->m_bCompleteReset = FALSE;
}

/* 146C50: IsThereABomber */
BOOL IsThereABomber(void)
{
    FOR_EACH_PLAYER_ENTITY(pEntity) {
        CBasePlayer *player = (CBasePlayer *)pEntity;
        if (player->m_iTeam != CT && V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules) && player->m_bHasC4) return TRUE;
    }
    return FALSE;
}

/* 146D30: IsThereABomb */
BOOL IsThereABomb(void)
{
    CBaseEntity *pC4 = NULL;
    while ((pC4 = UTIL_FindEntityByClassname(pC4, "grenade")))
        if (((CGrenade *)pC4)->m_bIsC4) return TRUE;
    return UTIL_FindEntityByClassname(NULL, "weapon_c4") != NULL;
}

/* 146E00: CHalfLifeMultiplay_TeamFull */
BOOL CHalfLifeMultiplay_TeamFull(CHalfLifeMultiplay *self, int team_id)
{
    switch (team_id) {
    case TERRORIST: return self->m_iNumTerrorist >= self->m_iSpawnPointCount_Terrorist;
    case CT: return self->m_iNumCT >= self->m_iSpawnPointCount_CT;
    }
    return FALSE;
}

/* 146E30: CHalfLifeMultiplay_TeamStacked (checks to see if the desired team is stacked, returns TRUE if it is) */
BOOL CHalfLifeMultiplay_TeamStacked(CHalfLifeMultiplay *self, int newTeam_id, int curTeam_id)
{
    if (newTeam_id == curTeam_id) return FALSE;   /* players are allowed to change to their own team */
    switch (newTeam_id) {
    case TERRORIST:
        if (curTeam_id != UNASSIGNED && curTeam_id != SPECTATOR) return self->m_iNumTerrorist + 1 > self->m_iNumCT + self->m_iLimitTeams - 1;
        return self->m_iNumTerrorist + 1 > self->m_iNumCT + self->m_iLimitTeams;
    case CT:
        if (curTeam_id != UNASSIGNED && curTeam_id != SPECTATOR) return self->m_iNumCT + 1 > self->m_iNumTerrorist + self->m_iLimitTeams - 1;
        return self->m_iNumCT + 1 > self->m_iNumTerrorist + self->m_iLimitTeams;
    }
    return FALSE;
}

/* 146EB0: CHalfLifeMultiplay_StackVIPQueue (closes the gaps in the queue) */
void CHalfLifeMultiplay_StackVIPQueue(CHalfLifeMultiplay *self)
{
    for (int i = 3; i > 0; i--) {
        if (!self->m_pVIPQueue[i - 1]) {
            self->m_pVIPQueue[i - 1] = self->m_pVIPQueue[i];
            self->m_pVIPQueue[i] = self->m_pVIPQueue[i + 1];
            self->m_pVIPQueue[i + 1] = NULL;
        } else if (!self->m_pVIPQueue[i]) {
            self->m_pVIPQueue[i] = self->m_pVIPQueue[i + 1];
            self->m_pVIPQueue[i + 1] = NULL;
        }
    }
}

/* 146EE0: CHalfLifeMultiplay_IsVIPQueueEmpty */
byte CHalfLifeMultiplay_IsVIPQueueEmpty(CHalfLifeMultiplay *self)
{
    for (int i = 0; i < 5; i++) {
        CBasePlayer *toCheck = self->m_pVIPQueue[i];
        if (toCheck && toCheck->m_iTeam != CT) self->m_pVIPQueue[i] = NULL;
    }
    CHalfLifeMultiplay_StackVIPQueue(self);
    for (int i = 0; i < 5; i++)
        if (self->m_pVIPQueue[i]) return FALSE;
    return TRUE;
}

/* 146FC0: CHalfLifeMultiplay_AddToVIPQueue */
byte CHalfLifeMultiplay_AddToVIPQueue(CHalfLifeMultiplay *self, CBasePlayer *toAdd)
{
    CHalfLifeMultiplay_IsVIPQueueEmpty(self);
    if (toAdd->m_iTeam != CT) return FALSE;
    for (int i = 0; i < 5; i++)
        if (self->m_pVIPQueue[i] == toAdd) {
            ClientPrint(toAdd->pev, HUD_PRINTCENTER, "#Game_in_position", UTIL_dtos1(i + 1), NULL);
            return FALSE;
        }
    for (int i = 0; i < 5; i++)
        if (!self->m_pVIPQueue[i]) {
            self->m_pVIPQueue[i] = toAdd;
            CHalfLifeMultiplay_StackVIPQueue(self);
            ClientPrint(toAdd->pev, HUD_PRINTCENTER, "#Game_added_position", UTIL_dtos1(i + 1), NULL);
            return TRUE;
        }
    ClientPrint(toAdd->pev, HUD_PRINTCENTER, "#All_VIP_Slots_Full", NULL, NULL);
    return FALSE;
}

/* 147150: CHalfLifeMultiplay_ResetCurrentVIP (the VIP becomes an ordinary CT again) */
void CHalfLifeMultiplay_ResetCurrentVIP(CHalfLifeMultiplay *self)
{
    char *infobuffer = g_engfuncs.pfnGetInfoKeyBuffer(ENT(self->m_pVIP->pev));
    const char *model;
    switch (g_engfuncs.pfnRandomLong(0, 3)) {
    case 1: self->m_pVIP->m_iModelName = MODEL_GSG9; model = "gsg9"; break;
    case 2: self->m_pVIP->m_iModelName = MODEL_SAS; model = "sas"; break;
    case 3: self->m_pVIP->m_iModelName = MODEL_GIGN; model = "gign"; break;
    default: self->m_pVIP->m_iModelName = MODEL_URBAN; model = "urban"; break;
    }
    g_engfuncs.pfnSetClientKeyValue(g_engfuncs.pfnIndexOfEdict(ENT(self->m_pVIP->pev)), infobuffer, "model", model);
    self->m_pVIP->m_bIsVIP = FALSE;
    self->m_pVIP->m_bNotKilled = FALSE;
}

/* 147240: CHalfLifeMultiplay_PickNextVIP */
void CHalfLifeMultiplay_PickNextVIP(CHalfLifeMultiplay *self)
{
    if (CHalfLifeMultiplay_IsVIPQueueEmpty(self) != TRUE) {
        /* remove the current VIP from his VIP status and make him a regular CT */
        if (self->m_pVIP) CHalfLifeMultiplay_ResetCurrentVIP(self);
        for (int i = 0; i < 5; i++)
            if (self->m_pVIPQueue[i]) {
                self->m_pVIP = self->m_pVIPQueue[i];
                CBasePlayer_MakeVIP(self->m_pVIP);
                self->m_pVIPQueue[i] = NULL;   /* remove this player from the VIP queue */
                CHalfLifeMultiplay_StackVIPQueue(self);
                self->m_iConsecutiveVIP = 0;
                return;
            }
    } else if (self->m_iConsecutiveVIP >= 3) {   /* if it's been the same VIP for 3 rounds already.. then randomly pick a new one */
        self->m_iLastPick++;
        if (self->m_iLastPick > self->m_iNumCT) self->m_iLastPick = 1;
        int iCount = 1;
        CBasePlayer *pLastPlayer = NULL;
        FOR_EACH_PLAYER_ENTITY(pEntity) {
            if (pEntity->pev->flags & FL_DORMANT) continue;
            CBasePlayer *player = GetClassPtr_CBasePlayer(pEntity->pev);
            if (player->m_iTeam == CT && iCount == self->m_iLastPick) {
                if (player == self->m_pVIP && pLastPlayer) player = pLastPlayer;
                if (self->m_pVIP) CHalfLifeMultiplay_ResetCurrentVIP(self);
                CBasePlayer_MakeVIP(player);
                self->m_iConsecutiveVIP = 0;
                return;
            }
            if (player->m_iTeam == CT) iCount++;
            if (player->m_iTeam != SPECTATOR) pLastPlayer = player;
        }
    } else if (!self->m_pVIP) {   /* there is no VIP and there is no one waiting to be the VIP.. just pick the first CT player we can find */
        FOR_EACH_PLAYER_ENTITY(pEntity) {
            if (pEntity->pev->flags == DORMANT_ONLY) continue;
            CBasePlayer *player = GetClassPtr_CBasePlayer(pEntity->pev);
            if (player->m_iTeam == CT) {
                CBasePlayer_MakeVIP(player);
                self->m_iConsecutiveVIP = 0;
                return;
            }
        }
    }
}

/* 1474A0: CHalfLifeMultiplay_ResetAllMapVotes (the Xbox build only visits the players) */
void CHalfLifeMultiplay_ResetAllMapVotes(void)
{
    FOR_EACH_PLAYER_ENTITY(pEntity)
        if (pEntity->pev->flags != DORMANT_ONLY) GetClassPtr_CBasePlayer(pEntity->pev);
}

/* 147550: CHalfLifeMultiplay_ResetAllPlayers (scores, money and weapons for the next match) */
void CHalfLifeMultiplay_ResetAllPlayers(void)
{
    FOR_EACH_PLAYER_ENTITY(pEntity)
        if (pEntity->pev->flags != DORMANT_ONLY) {
            CBasePlayer *player = GetClassPtr_CBasePlayer(pEntity->pev);
            CBasePlayer_Reset(player);
            CBasePlayer_GiveDefaultItems(player);
        }
    NetGame_SendRoundEnd(&g_NetGame);
}

/* keeps mp_chattime between 1 and 120 seconds */
static void ClampChatTime(void)
{
    int time = (int)g_engfuncs.pfnCVarGetFloat("mp_chattime");
    if (time < 1) g_engfuncs.pfnCVarSetString("mp_chattime", "1");
    else if (time > 120) g_engfuncs.pfnCVarSetString("mp_chattime", UTIL_dtos1(120));
}

/* the score board is up: changes the map when the chat time is over */
static void CheckGameOver(CHalfLifeMultiplay *self)
{
    ClampChatTime();
    xreal flEndTime = (xreal)cv_mp_chattime.value + self->m_flIntermissionStartTime;
    self->m_flIntermissionEndTime = flEndTime;
    /* check to see if we should change levels now */
    if (!(flEndTime < gpGlobals->time)) return;
    if (UTIL_HumansInGame(FALSE) && !self->m_iEndIntermissionButtonHit                       /* check that someone has pressed a key, or */
        && !((xreal)self->m_flIntermissionStartTime + 120 < gpGlobals->time)) return;      /* the max intermission time is over */
    char map[64] = "";
    Xbox_GetConfigString(map, "map");
    if (strstr(map, "random")) Xbox_LoadRandomMap(map);
    else NetGame_ChangeMap(&g_NetGame, 0, map);
    V_CHalfLifeMultiplay_ChangeLevel(self);   /* intermission is over */
    self->m_flIntermissionEndTime = gpGlobals->time;
    self->m_flIntermissionStartTime = gpGlobals->time;
    self->m_iTotalRoundsPlayed = 0;
    g_nRoundsPlayed = 0;
    self->m_iNumTerroristWins = 0;
    self->m_iNumCTWins = 0;
    CHalfLifeMultiplay_UpdateTeamScores(self);
    MESSAGE_BEGIN(MSG_ALL, SVC_INTERMISSION, NULL, NULL);
    MESSAGE_END();
    CHalfLifeMultiplay_ResetAllPlayers();
    g_fGameOver = FALSE;
    V_CHalfLifeMultiplay_RestartRound(self);
    g_fGameOver = FALSE;
    self->m_iTotalRoundsPlayed = 0;
    g_nRoundsPlayed = 0;
    CHalfLifeMultiplay_ResetAllMapVotes();
}

/* the freeze time is over: "go go go", start of the round timer */
static void CheckFreezePeriodExpired(CHalfLifeMultiplay *self)
{
    if (CHalfLifeMultiplay_GetRoundRemainingTime(self) > 0) return;
    char CT_sentence[40], T_sentence[40];
    UTIL_LogPrintf("World triggered \"Round_Start\"\n");
    self->m_bFreezePeriod = FALSE;   /* freeze period expired: kill the flag */
    switch (g_engfuncs.pfnRandomLong(0, 3)) {
    case 0:
        strcpy_(CT_sentence, "%!MRAD_MOVEOUT");
        strcpy_(T_sentence, "%!MRAD_MOVEOUT");
        break;
    case 1:
        strcpy_(CT_sentence, "%!MRAD_LETSGO");
        strcpy_(T_sentence, "%!MRAD_LETSGO");
        break;
    case 2:
        strcpy_(CT_sentence, "%!MRAD_LOCKNLOAD");
        strcpy_(T_sentence, "%!MRAD_LOCKNLOAD");
        break;
    default:
        strcpy_(CT_sentence, "%!MRAD_GO");
        strcpy_(T_sentence, "%!MRAD_GO");
        break;
    }
    /* more specific radio commands for the new scenarios: prison & assassination */
    if (self->m_bMapHasEscapeZone == TRUE) {
        strcpy_(CT_sentence, "%!MRAD_ELIM");
        strcpy_(T_sentence, "%!MRAD_GETOUT");
    } else if (self->m_iMapHasVIPSafetyZone == 1) {
        strcpy_(CT_sentence, "%!MRAD_VIP");
        strcpy_(T_sentence, "%!MRAD_LOCKNLOAD");
    }
    /* reset the round time */
    self->m_fRoundStartTime = gpGlobals->time;
    self->m_iRoundTimeSecs = self->m_iRoundTime;
    int bCTPlayed = FALSE, bTPlayed = FALSE;
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex(i);
        if (!player || player->pev->flags == DORMANT_ONLY) continue;
        if (player->m_iJoiningState == JOINED) {
            if (player->m_iTeam == CT && !bCTPlayed) {
                CBasePlayer_Radio(player, CT_sentence, NULL, FALSE);
                bCTPlayed = TRUE;
            } else if (player->m_iTeam == TERRORIST && !bTPlayed) {
                CBasePlayer_Radio(player, T_sentence, NULL, FALSE);
                bTPlayed = TRUE;
            }
            if (player->m_iTeam != SPECTATOR) {
                V_CBasePlayer_ResetMaxSpeed(player);
                player->m_bCanShoot = TRUE;
            }
        }
        CBasePlayer_SyncRoundTimer(player, TRUE);
    }
}

static void AwardWin(CHalfLifeMultiplay *self, int team)
{
    CHalfLifeMultiplay_UpdateAutoBalance(self, team == CT ? 0 : 1);
    CHalfLifeMultiplay_UpdateTeamScores(self);
}

/* the round time is over: the team that had to do something has lost */
static void CheckRoundTimeExpired(CHalfLifeMultiplay *self)
{
    enum { REWARD_TIME_UP = 2000 };
    if (CHalfLifeMultiplay_GetRoundRemainingTime(self) > 0 || self->m_iRoundWinStatus != WINSTATUS_NONE) return;
    UTIL_FindEntityByClassname(NULL, "grenade");   /* the result is not used */
    if (!self->m_bGameStarted && !Xbox_IsTraining()) {
        EndRoundMessage("#Round_Draw", ROUND_END_DRAW);
        Broadcast("rounddraw");
        TerminateRound(WINSTATUS_DRAW, 5);
    } else if (self->m_bMapHasBombTarget == TRUE) {
        Broadcast("ctwin");
        self->m_iAccountCT += REWARD_TIME_UP;
        self->m_iNumCTWins++;
        EndRoundMessage("#Target_Saved", ROUND_TARGET_SAVED);
        g_iRoundWinReason = 1;
        TerminateRound(WINSTATUS_CTS, 5);
        AwardWin(self, CT);
        Training_OnTargetSaved();
    } else if (UTIL_FindEntityByClassname(NULL, "hostage_entity")) {
        Broadcast("terwin");
        self->m_iAccountTerrorist += REWARD_TIME_UP;
        self->m_iNumTerroristWins++;
        EndRoundMessage("#Hostages_Not_Rescued", ROUND_HOSTAGE_NOT_RESCUED);
        g_iRoundWinReason = 2;
        TerminateRound(WINSTATUS_TERRORISTS, 5);
        AwardWin(self, TERRORIST);
        Training_OnHostagesNotRescuedInTime();
    } else if (self->m_bMapHasEscapeZone == TRUE) {
        Broadcast("ctwin");
        self->m_iNumCTWins++;
        EndRoundMessage("#Terrorists_Not_Escaped", ROUND_TERRORISTS_NOT_ESCAPED);
        TerminateRound(WINSTATUS_CTS, 5);
        AwardWin(self, CT);
    } else if (self->m_iMapHasVIPSafetyZone == 1) {
        Broadcast("terwin");
        self->m_iAccountTerrorist += REWARD_TIME_UP;
        self->m_iNumTerroristWins++;
        EndRoundMessage("#VIP_Not_Escaped", ROUND_VIP_NOT_ESCAPED);
        TerminateRound(WINSTATUS_TERRORISTS, 5);
        AwardWin(self, TERRORIST);
    }
    self->m_fRoundStartTime = (xreal)gpGlobals->time + 60;   /* checks for "round time expired" are off until the restart */
}

static void LogTeamScores(CHalfLifeMultiplay *rules)
{
    UTIL_LogPrintf("Team \"CT\" scored \"%i\" with \"%i\" players\n", rules->m_iNumCTWins, rules->m_iNumCT);
    UTIL_LogPrintf("Team \"TERRORIST\" scored \"%i\" with \"%i\" players\n", rules->m_iNumTerroristWins, rules->m_iNumTerrorist);
}

/* sv_restartround / sv_restart: the server admin restarts the match */
static void CheckRestartRound(CHalfLifeMultiplay *self)
{
    int iRestartDelay = (int)cv_sv_restartround.value;
    if (!iRestartDelay) iRestartDelay = (int)cv_sv_restart.value;
    if (iRestartDelay <= 0) return;
    if (iRestartDelay > 10) iRestartDelay = 10;
    /* log the restart */
    UTIL_LogPrintf("World triggered \"Restart_Round_(%i_%s)\"\n", iRestartDelay, iRestartDelay == 1 ? "second" : "seconds");
    if (g_pGameRules) LogTeamScores(g_pGameRules);
    /* let the players know */
    UTIL_ClientPrintAll(HUD_PRINTCENTER, "#Game_will_restart_in", UTIL_dtos1(iRestartDelay), iRestartDelay == 1 ? "SECOND" : "SECONDS");
    UTIL_ClientPrintAll(HUD_PRINTCONSOLE, "#Game_will_restart_in", UTIL_dtos1(iRestartDelay), iRestartDelay == 1 ? "SECOND" : "SECONDS");
    self->m_flRestartRoundTime = (xreal)iRestartDelay + gpGlobals->time;
    self->m_bCompleteReset = TRUE;
    g_engfuncs.pfnCVarSetFloat("sv_restartround", 0);
    g_engfuncs.pfnCVarSetFloat("sv_restart", 0);
}

static int ClampLimit(const cvar_c2_t *cvar, const char *name, int *limit)
{
    *limit = (int)cvar->value;
    if (*limit < 0) {
        *limit = 0;
        g_engfuncs.pfnCVarSetFloat(name, 0);
    }
    return *limit;
}

/* 147620: CHalfLifeMultiplay_Think */
void CHalfLifeMultiplay_Think(CHalfLifeMultiplay *self)
{
    /* CVoiceGameMgr::Update */
    CVoiceGameMgr *voice = &self->m_VoiceGameMgr;
    voice->m_UpdateInterval += gpGlobals->frametime;
    if (voice->m_UpdateInterval >= 0.3) CVoiceGameMgr_UpdateMasks(voice);

    if ((int)g_engfuncs.pfnCVarGetFloat("sv_clienttrace") != 1) g_engfuncs.pfnCVarSetFloat("sv_clienttrace", 1);
    if (self->m_fRoundStartTime == 0) {
        self->m_fRoundStartTime = gpGlobals->time;
        self->m_fRoundStartTimeReal = gpGlobals->time;
    }
    /* Xbox Live statistics count from the 22nd second of a round on */
    if (!g_bStatsReported && (xreal)self->m_fRoundStartTime + 22 < gpGlobals->time) {
        int bAvailable = Xbox_StatsAvailable(), bWasAvailable = g_bWasOnlineRanked;
        g_bWasOnlineRanked = bAvailable;
        if (bAvailable && !bWasAvailable) Xbox_StatsStart();
        MESSAGE_BEGIN(MSG_ALL, gmsgReportStats, NULL, NULL);
        WRITE_BYTE(bAvailable != 0);
        MESSAGE_END();
        g_bStatsReported = TRUE;
    }
    if (g_bRoundEndPending && g_flRoundEndTime != 0 && g_flRoundEndTime <= gpGlobals->time) {
        MESSAGE_BEGIN(MSG_ALL, gmsgRoundEnd, NULL, NULL);
        MESSAGE_END();
        V_CHostageManager_OnRoundEnd(g_pHostages);
        g_bRoundEndPending = FALSE;
        g_flRoundEndTime = 0;
    }
    if (g_fGameOver) {   /* someone else quit the game already */
        CheckGameOver(self);
        return;
    }
    g_iRoundSecondsLeft = -1;
    if (self->m_iRoundTime > 0) g_iRoundSecondsLeft = (int)CHalfLifeMultiplay_GetRoundRemainingTime(self);

    /* time limit */
    float flTimeLimit = cv_mp_timelimit.value;
    if (flTimeLimit < 0) {
        flTimeLimit = 0;
        g_engfuncs.pfnCVarSetFloat("mp_timelimit", 0);
    }
    /* five seconds after the match has been decided the score board comes up */
    if (self->m_flMatchOverTime >= 0 && (xreal)self->m_flMatchOverTime + 5 < gpGlobals->time) {
        V_CHalfLifeMultiplay_GoToIntermission(self);
        self->m_flMatchOverTime = -1;
        return;
    }
    if (self->m_flMatchOverTime >= 0) return;
    if (flTimeLimit != 0) {
        g_flTimeLimit = (xreal)flTimeLimit * 60 + g_flResetTime;
        if (gpGlobals->time >= g_flTimeLimit) {
            g_engfuncs.pfnAlertMessage(AT_CONSOLE, "Changing maps because time limit has been met\n");
            self->m_flMatchOverTime = gpGlobals->time;
            return;
        }
    }
    /* round limit */
    if (self->m_iMaxRounds != 0 && self->m_iTotalRoundsPlayed >= self->m_iMaxRounds) {
        g_engfuncs.pfnAlertMessage(AT_CONSOLE, "Changing maps due to maximum rounds have been met\n");
        V_CHalfLifeMultiplay_GoToIntermission(self);
        return;
    }
    /* win limit */
    if (self->m_iMaxRoundsWon != 0 && (self->m_iNumCTWins >= self->m_iMaxRoundsWon || self->m_iNumTerroristWins >= self->m_iMaxRoundsWon)) {
        g_engfuncs.pfnAlertMessage(AT_CONSOLE, "Changing maps...one team has won the specified number of rounds\n");
        self->m_flMatchOverTime = gpGlobals->time;
        return;
    }
    if (self->m_iStoredSpectValue != cv_allow_spectators.value) {
        self->m_iStoredSpectValue = (int)cv_allow_spectators.value;
        MESSAGE_BEGIN(MSG_ALL, gmsgAllowSpec, NULL, NULL);
        WRITE_BYTE((int)cv_allow_spectators.value);
        MESSAGE_END();
    }
    if (V_CHalfLifeMultiplay_IsFreezePeriod(self)) CheckFreezePeriodExpired(self);
    else CheckRoundTimeExpired(self);
    if (self->m_flRestartRoundTime != 0 && self->m_flRestartRoundTime <= gpGlobals->time) V_CHalfLifeMultiplay_RestartRound(self);

    if (!self->m_bLevelInitialized) {
        /* count the number of spawn points for each team: this determines the maximum number of players allowed on each */
        CBaseEntity *ent = NULL;
        self->m_iSpawnPointCount_Terrorist = 0;
        self->m_iSpawnPointCount_CT = 0;
        while ((ent = UTIL_FindEntityByClassname(ent, "info_player_deathmatch"))) self->m_iSpawnPointCount_Terrorist++;
        while ((ent = UTIL_FindEntityByClassname(ent, "info_player_start"))) self->m_iSpawnPointCount_CT++;
        self->m_bLevelInitialized = TRUE;
    }
    if (gpGlobals->time > self->m_tmNextPeriodicThink) {
        CheckRestartRound(self);
        self->m_tmNextPeriodicThink = (xreal)gpGlobals->time + 1;
        /* make sure that certain movement variables stay as they are */
        if (g_psv_accelerate->value != 5) g_engfuncs.pfnCVarSetFloat("sv_accelerate", 5);
        if (g_psv_friction->value != 4) g_engfuncs.pfnCVarSetFloat("sv_friction", 4);
        if (g_psv_stopspeed->value != 75) g_engfuncs.pfnCVarSetFloat("sv_stopspeed", 75);
        ClampLimit(&cv_mp_maxrounds, "mp_maxrounds", &self->m_iMaxRounds);
        ClampLimit(&cv_mp_winlimit, "mp_winlimit", &self->m_iMaxRoundsWon);
    }
}

/* 148630: CHalfLifeMultiplay_IsCoOp */
BOOL CHalfLifeMultiplay_IsCoOp(CHalfLifeMultiplay *self) { return (int)gpGlobals->coop; }

/* 148640: CHalfLifeMultiplay_FShouldSwitchWeapon */
BOOL CHalfLifeMultiplay_FShouldSwitchWeapon(CHalfLifeMultiplay *self, CBasePlayer *pPlayer, CBasePlayerItem *pWeapon)
{
    if (!V_CBasePlayerItem_CanDeploy(pWeapon)) return FALSE;      /* that weapon can't deploy anyway */
    CBasePlayerItem *active = pPlayer->m_pActiveItem;
    if (!active) return TRUE;                                       /* player doesn't have an active item! */
    if (!pPlayer->m_iAutoWepSwitch) return FALSE;
    if (!V_CBasePlayerItem_CanHolster(active)) return FALSE;      /* can't put away the active item */
    active = pPlayer->m_pActiveItem;
    return g_ItemInfoArray[pWeapon->m_iId].iWeight > g_ItemInfoArray[active->m_iId].iWeight;
}

/* 1486D0: CHalfLifeMultiplay_GetNextBestWeapon */
BOOL CHalfLifeMultiplay_GetNextBestWeapon(CHalfLifeMultiplay *self, CBasePlayer *pPlayer, CBasePlayerItem *pCurrentWeapon)
{
    int iBestWeight = -1;             /* no weapon lower than -1 can be autoswitched to */
    CBasePlayerItem *pBest = NULL;   /* this will be used in the event that we don't find a weapon in the same category */
    if (!V_CBasePlayerItem_CanHolster(pCurrentWeapon)) return FALSE;   /* can't put this gun away right now, so can't switch */
    for (int i = 0; i < 6; i++)
        for (CBasePlayerItem *pCheck = pPlayer->m_rgpPlayerItems[i]; pCheck; pCheck = pCheck->m_pNext)
            if (g_ItemInfoArray[pCheck->m_iId].iWeight > iBestWeight && pCheck != pCurrentWeapon && V_CBasePlayerItem_CanDeploy(pCheck)) {
                iBestWeight = g_ItemInfoArray[pCheck->m_iId].iWeight;   /* if this weapon is useable, flag it as the best */
                pBest = pCheck;
            }
    if (!pBest) return FALSE;
    CBasePlayer_SwitchWeapon(pPlayer, pBest);
    return TRUE;
}

/* 148780: CHalfLifeMultiplay_ClientCommand_DeadOrAlive */
BOOL CHalfLifeMultiplay_ClientCommand_DeadOrAlive(CHalfLifeMultiplay *self, CBasePlayer *pPlayer, const char *pcmd)
{
    return CVoiceGameMgr_ClientCommand(&self->m_VoiceGameMgr, pPlayer, pcmd) != 0;
}

/* 1487A0: CHalfLifeMultiplay_ClientConnected */
BOOL CHalfLifeMultiplay_ClientConnected(CHalfLifeMultiplay *self, edict_t *pEntity, const char *pszName, const char *pszAddress, char *szRejectReason)
{
    CVoiceGameMgr_ClientConnected(pEntity);
    MESSAGE_BEGIN(MSG_ONE, gmsgTeamScore, NULL, pEntity);
    WRITE_STRING(GetTeam(CT));
    WRITE_SHORT(self->m_iNumCTWins);
    MESSAGE_END();
    MESSAGE_BEGIN(MSG_ONE, gmsgTeamScore, NULL, pEntity);
    WRITE_STRING(GetTeam(TERRORIST));
    WRITE_SHORT(self->m_iNumTerroristWins);
    MESSAGE_END();
    return TRUE;
}

/* 148820: CHalfLifeMultiplay_UpdateGameMode */
void CHalfLifeMultiplay_UpdateGameMode(CHalfLifeMultiplay *self, CBasePlayer *pPlayer)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgGameMode, NULL, ENT(pPlayer->pev));
    WRITE_BYTE(0);   /* game mode none */
    MESSAGE_END();
}

static const char *GetTeamName(int team)
{
    switch (team) {
    case CT: return "CT";
    case TERRORIST: return "TERRORIST";
    case SPECTATOR: return "SPECTATOR";
    default: return "UNASSIGNED";
    }
}

/* 148860: CHalfLifeMultiplay_InitHUD (tells a new client about everybody) */
void CHalfLifeMultiplay_InitHUD(CHalfLifeMultiplay *self, CBasePlayer *pl)
{
    edict_t *ed = ENT(pl->pev);
    const char *authId = g_engfuncs.pfnGetPlayerAuthId(ed);
    int userId = g_engfuncs.pfnGetPlayerUserId(ed);
    UTIL_LogPrintf("\"%s<%i><%s><>\" entered the game\n", STRING(pl->pev->netname), userId, authId);
    V_CHalfLifeMultiplay_UpdateGameMode(self, pl);
    if (g_flWeaponCheat == 0) {
        MESSAGE_BEGIN(MSG_ONE, gmsgViewMode, NULL, ENT(pl->pev));
        MESSAGE_END();
    }
    /* sending just one score makes the hud scoreboard active; otherwise it is just disabled for single play */
    MESSAGE_BEGIN(MSG_ONE, gmsgScoreInfo, NULL, ENT(pl->pev));
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(pl->pev)));
    WRITE_SHORT(0);
    WRITE_SHORT(0);
    WRITE_SHORT(0);
    WRITE_SHORT(pl->m_iTeam);
    MESSAGE_END();
    CHalfLifeMultiplay_SendMOTDToClient(ENT(pl->pev));
    /* loop through all active players and send their score info to the new client */
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBasePlayer *plr = ClientBySlot(i);
        if (!plr) continue;
        MESSAGE_BEGIN(MSG_ONE, gmsgScoreInfo, NULL, ENT(pl->pev));
        WRITE_BYTE(i);   /* client number */
        WRITE_SHORT((int)plr->pev->frags);
        WRITE_SHORT(plr->m_iDeaths);
        WRITE_SHORT(0);
        WRITE_SHORT(plr->m_iTeam);
        MESSAGE_END();
    }
    MESSAGE_BEGIN(MSG_ONE, gmsgTeamScore, NULL, ENT(pl->pev));
    WRITE_STRING("TERRORIST");
    WRITE_SHORT(self->m_iNumTerroristWins);
    MESSAGE_END();
    MESSAGE_BEGIN(MSG_ONE, gmsgTeamScore, NULL, ENT(pl->pev));
    WRITE_STRING("CT");
    WRITE_SHORT(self->m_iNumCTWins);
    MESSAGE_END();
    MESSAGE_BEGIN(MSG_ONE, gmsgAllowSpec, NULL, ENT(pl->pev));
    WRITE_BYTE((int)cv_allow_spectators.value);
    MESSAGE_END();
    if (g_fGameOver) {
        MESSAGE_BEGIN(MSG_ONE, SVC_INTERMISSION, NULL, ENT(pl->pev));
        MESSAGE_END();
    }
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBasePlayer *plr = ClientBySlot(i);
        if (!plr) continue;
        MESSAGE_BEGIN(MSG_ONE, gmsgTeamInfo, NULL, ENT(pl->pev));
        WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(plr->pev)));
        WRITE_STRING(GetTeamName(plr->m_iTeam));
        MESSAGE_END();
        CBasePlayer_SetScoreboardAttributes(plr, pl);
    }
}

/* 148BD0: CHalfLifeMultiplay_ClientDisconnected */
void CHalfLifeMultiplay_ClientDisconnected(CHalfLifeMultiplay *self, edict_t *pClient)
{
    CBasePlayer *pPlayer = pClient ? pClient->pvPrivateData : NULL;
    if (pPlayer) {
        pPlayer->m_bHasDisconnected = TRUE;
        pPlayer->pev->deadflag = DEAD_DEAD;
        CBasePlayer_SetScoreboardAttributes(pPlayer, NULL);
        if (pPlayer->m_bHasC4 == TRUE) CBasePlayer_DropPlayerItem(pPlayer, "weapon_c4", TRUE);
        if (pPlayer->m_bHasDefuser == TRUE) CBasePlayer_DropPlayerItem(pPlayer, "item_thighpack", TRUE);
        if (pPlayer->m_bIsVIP == TRUE) self->m_pVIP = NULL;
        pPlayer->m_iCurrentKickVote = 0;
        if (pPlayer->m_iMapVote) {
            self->m_iMapVotes[pPlayer->m_iMapVote - 1]--;
            if (self->m_iMapVotes[pPlayer->m_iMapVote - 1] < 0) self->m_iMapVotes[pPlayer->m_iMapVote - 1] = 0;
            NetGame_SendMapVote(&g_NetGame, 0, pPlayer->m_iMapVote);
        }
        FireTargets("game_playerleave", pPlayer, pPlayer, USE_TOGGLE, 0);
        edict_t *ed = ENT(pPlayer->pev);
        const char *authId = g_engfuncs.pfnGetPlayerAuthId(ed);
        int userId = g_engfuncs.pfnGetPlayerUserId(ed);
        UTIL_LogPrintf("\"%s<%i><%s><%s>\" disconnected\n", STRING(pPlayer->pev->netname), userId, authId, GetTeam(pPlayer->m_iTeam));
        CBasePlayer_RemoveAllItems(pPlayer, TRUE);   /* destroy all of the players weapons and items */
        if (pPlayer->m_pObserverCorpse) CBaseEntity_SUB_Remove(pPlayer->m_pObserverCorpse);
        /* spectators that were watching this player have to look at somebody else */
        FOR_EACH_PLAYER_ENTITY(pEntity) {
            CBasePlayer *pObserver = (CBasePlayer *)pEntity;
            if (!pObserver->pev || pObserver == pPlayer) continue;
            if (EHANDLE_Get(&pObserver->m_hObserverTarget) == (CBaseEntity *)pPlayer) {
                int iMode = pObserver->pev->iuser1;
                pObserver->pev->iuser1 = 0;
                CBasePlayer_Observer_SetMode(pObserver, iMode);
            }
        }
    }
    V_CHalfLifeMultiplay_CheckWinConditions(self);
}

/* 148DE0: CHalfLifeMultiplay_FlPlayerFallDamage */
float CHalfLifeMultiplay_FlPlayerFallDamage(CHalfLifeMultiplay *self, CBasePlayer *pPlayer)
{
    enum { PLAYER_MAX_SAFE_FALL_SPEED = 500 };
    xreal flFall = (xreal)pPlayer->m_flFallVelocity - PLAYER_MAX_SAFE_FALL_SPEED;
    pPlayer->m_flFallVelocity = flFall;
    return flFall * (100.0f / (1100.0f - 500.0f)) * 1.25;
}

/* 148E10: CHalfLifeMultiplay_FPlayerCanTakeDamage */
BOOL CHalfLifeMultiplay_FPlayerCanTakeDamage(CHalfLifeMultiplay *self, CBasePlayer *pPlayer, CBaseEntity *pAttacker)
{
    if (!pAttacker || V_CHalfLifeMultiplay_PlayerRelationship(self, pPlayer, pAttacker) != GR_TEAMMATE) return TRUE;
    /* my teammate hit me: only with friendly fire, or when I did it myself */
    return g_engfuncs.pfnCVarGetFloat("mp_friendlyfire") != 0 || pAttacker == (CBaseEntity *)pPlayer;
}

/* 148E60: CHalfLifeMultiplay_PlayerThink */
void CHalfLifeMultiplay_PlayerThink(CHalfLifeMultiplay *self, CBasePlayer *pPlayer)
{
    if (g_fGameOver) {
        /* check for button presses */
        if (pPlayer->m_afButtonPressed & (IN_DUCK | IN_ATTACK | IN_ATTACK2 | IN_USE | IN_JUMP)) self->m_iEndIntermissionButtonHit = TRUE;
        /* clear attack/use commands from player */
        pPlayer->m_afButtonPressed = 0;
        pPlayer->pev->button = 0;
        pPlayer->m_afButtonReleased = 0;
    }
    if (!pPlayer->m_bCanShoot && !V_CHalfLifeMultiplay_IsFreezePeriod(self)) pPlayer->m_bCanShoot = TRUE;
    if (pPlayer->m_pActiveItem && V_CBasePlayerItem_IsWeapon(pPlayer->m_pActiveItem)) {
        CBasePlayerWeapon *pWeapon = V_CBasePlayerItem_GetWeaponPtr(pPlayer->m_pActiveItem);
        if (pWeapon->m_iWeaponState & WPNSTATE_SHIELD_DRAWN) pPlayer->m_bCanShoot = FALSE;
    }
    if (pPlayer->m_iMenu != Menu_ChooseTeam && pPlayer->m_iJoiningState == SHOWTEAMSELECT) {
        enum { VGUI_Menu_Team = 2, MENU_KEY_1 = 1, MENU_KEY_2 = 2, MENU_KEY_5 = 0x10, MENU_KEY_6 = 0x20 };
        if (cv_allow_spectators.value != 0) ShowVGUIMenu(pPlayer, MENU_KEY_1 | MENU_KEY_2 | MENU_KEY_5 | MENU_KEY_6, VGUI_Menu_Team, "#Team_Select_Spect");
        else ShowVGUIMenu(pPlayer, MENU_KEY_1 | MENU_KEY_2 | MENU_KEY_5, VGUI_Menu_Team, "#Team_Select");
        pPlayer->m_iMenu = Menu_ChooseTeam;
        pPlayer->m_iJoiningState = PICKINGTEAM;
    }
}

/* 148F50: CHalfLifeMultiplay_PlayerSpawn */
void CHalfLifeMultiplay_PlayerSpawn(CHalfLifeMultiplay *self, CBasePlayer *pPlayer)
{
    if (pPlayer->m_bJustConnected) return;
    pPlayer->pev->weapons |= 1 << WEAPON_SUIT;
    BOOL addDefault = TRUE;
    CBaseEntity *pWeaponEntity = NULL;
    while ((pWeaponEntity = UTIL_FindEntityByClassname(pWeaponEntity, "game_player_equip"))) {
        V_CBaseEntity_Touch(pWeaponEntity, pPlayer);
        addDefault = FALSE;
    }
    if (pPlayer->m_bNotKilled == TRUE) addDefault = FALSE;
    if (addDefault || pPlayer->m_bIsVIP) CBasePlayer_GiveDefaultItems(pPlayer);
    CBasePlayer_SetPlayerModel(pPlayer);
}

/* 149000: CHalfLifeMultiplay_FPlayerCanRespawn */
BOOL CHalfLifeMultiplay_FPlayerCanRespawn(CHalfLifeMultiplay *self, CBasePlayer *pPlayer)
{
    /* player cannot respawn twice in a round */
    if (pPlayer->m_iNumSpawns > 0) return FALSE;
    if (!self->m_bGameStarted) return TRUE;
    /* player cannot respawn until next round if more than 20 seconds in; tabulate the number of players on each team */
    self->m_iNumCT = CountTeamPlayers(CT, FALSE);
    self->m_iNumTerrorist = CountTeamPlayers(TERRORIST, FALSE);
    if (self->m_iNumTerrorist > 0 && self->m_iNumCT > 0 && (xreal)self->m_fRoundStartTime + 20 < gpGlobals->time) {
        /* if this player just connected and fadetoblack is on, then make sure the server fades his screen to black */
        if (cv_mp_fadetoblack.value != 0) {
            float black[3] = { 0, 0, 0 };
            UTIL_ScreenFade((CBaseEntity *)pPlayer, black, 3, 3, 255, FFADE_OUT | FFADE_STAYOUT);
        }
        return FALSE;
    }
    /* player cannot respawn while in the Choose Appearance menu */
    return pPlayer->m_iMenu != Menu_ChooseAppearance;
}

/* 1490E0: CHalfLifeMultiplay_FlPlayerSpawnTime */
float CHalfLifeMultiplay_FlPlayerSpawnTime(CHalfLifeMultiplay *self, CBasePlayer *pPlayer) { return gpGlobals->time; }

/* value of a server variable that is looked up once */
static BOOL CachedCvar(cvar_c2_t **cvar, const char *name)
{
    if (!*cvar) *cvar = g_engfuncs.pfnCVarGetPointer(name);
    return *cvar && (*cvar)->value != 0;
}

/* 1490F0: CHalfLifeMultiplay_AllowAutoTargetCrosshair */
BOOL CHalfLifeMultiplay_AllowAutoTargetCrosshair(CHalfLifeMultiplay *self) { return CachedCvar(&g_pcvAutoCrosshair, "mp_autocrosshair"); }

static void SendScoreInfo(int dest, CBasePlayer *player)
{
    MESSAGE_BEGIN(dest, gmsgScoreInfo, NULL, NULL);
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(player->pev)));
    WRITE_SHORT((int)player->pev->frags);
    WRITE_SHORT(player->m_iDeaths);
    WRITE_SHORT(0);
    WRITE_SHORT(player->m_iTeam);
    MESSAGE_END();
}

/* 149130: CHalfLifeMultiplay_PlayerKilled (someone/something killed this player) */
void CHalfLifeMultiplay_PlayerKilled(CHalfLifeMultiplay *self, CBasePlayer *pVictim, entvars_t *pKiller, entvars_t *pInflictor)
{
    V_CHalfLifeMultiplay_DeathNotice(self, pVictim, pKiller, pInflictor);
    int userId = g_engfuncs.pfnGetPlayerUserId(ENT(pVictim->pev)), team = pVictim->m_iTeam;
    NetGame_SetPlayer(&g_NetGame, userId, pVictim);
    NetGame_SendPlayerState(&g_NetGame, userId, team, DEAD_DEAD);
    pVictim->m_afPhysicsFlags &= ~PFLAG_ONTRAIN;
    pVictim->m_iDeaths++;
    pVictim->m_bNotKilled = FALSE;
    pVictim->m_bEscaped = FALSE;
    pVictim->m_iTrain = TRAIN_NEW_OFF;
    g_engfuncs.pfnSetView(ENT(pVictim->pev), ENT(pVictim->pev));

    CBasePlayer *peKiller = NULL;
    CBaseEntity *ktmp = CBaseEntity_InstanceEdict(ENT(pKiller));
    if (ktmp) {
        if (V_CBaseEntity_Classify(ktmp) == CLASS_PLAYER) peKiller = (CBasePlayer *)ktmp;
        else if (V_CBaseEntity_Classify(ktmp) == CLASS_VEHICLE) {
            CBasePlayer *pDriver = (CBasePlayer *)((CFuncVehicle *)ktmp)->m_pDriver;
            if (pDriver) {   /* the driver gets the blame */
                ktmp = (CBaseEntity *)pDriver;
                pKiller = pDriver->pev;
                peKiller = pDriver;
            }
        }
    }
    FireTargets("game_playerdie", pVictim, pVictim, USE_TOGGLE, 0);

    if (pVictim->pev != pKiller && ktmp && V_CBaseEntity_IsPlayer(ktmp)) {
        /* if a player dies in a deathmatch game and the killer is a client, award the killer some points */
        CBasePlayer *killer = GetClassPtr_CBasePlayer(pKiller);
        if (killer->m_iTeam == pVictim->m_iTeam) {
            /* if a player dies by from teammate */
            enum { TEAMKILL_PENALTY = -3300 };
            pKiller->frags = (xreal)pKiller->frags - V_CHalfLifeMultiplay_IPointsForKill(self, peKiller, pVictim);
            CBasePlayer_AddAccount(killer, TEAMKILL_PENALTY, TRUE);
            killer->m_iTeamKills++;
            killer->m_bJustKilledTeammate = TRUE;
            ClientPrint(killer->pev, HUD_PRINTCENTER, "#Killed_Teammate", NULL, NULL);
            ClientPrint(killer->pev, HUD_PRINTCONSOLE, "#Game_teammate_kills", NULL, NULL);
            if (killer->m_iTeamKills == 3 && g_engfuncs.pfnCVarGetFloat("mp_tkpunish") != 0 && !V_CBasePlayer_IsBot(killer)) {
                ClientPrint(killer->pev, HUD_PRINTCONSOLE, "#Banned_For_Killing_Teamates", NULL, NULL);
                int iUserID = g_engfuncs.pfnGetPlayerUserId(ENT(killer->pev));
                if (iUserID != -1) g_engfuncs.pfnServerCommand(UTIL_VarArgs("kick # %d\n", iUserID));
            }
            if (!(killer->m_flDisplayHistory & DHF_FRIEND_KILLED)) {
                killer->m_flDisplayHistory |= DHF_FRIEND_KILLED;
                HintMessage(killer, "#Hint_careful_around_teammates", TRUE);
            }
        } else {
            /* if a player dies in a deathmatch game and the killer is a client, award the killer some points */
            pKiller->frags = (xreal)pKiller->frags + V_CHalfLifeMultiplay_IPointsForKill(self, peKiller, pVictim);
            if (pVictim->m_bIsVIP == TRUE) {
                HintMessage(killer, "#Hint_reward_for_killing_vip", FALSE);
                CBasePlayer_AddAccount(killer, 2500, TRUE);
                MESSAGE_BEGIN(MSG_SPEC, SVC_DIRECTOR, NULL, NULL);
                WRITE_BYTE(9);
                WRITE_BYTE(DRC_CMD_EVENT);
                WRITE_SHORT(g_engfuncs.pfnIndexOfEdict(ENT(pVictim->pev)));
                WRITE_SHORT(g_engfuncs.pfnIndexOfEdict(ENT(pInflictor)));
                WRITE_LONG(15 | DRC_FLAG_DRAMATIC | DRC_FLAG_FINAL);
                MESSAGE_END();
                edict_t *ed = ENT(killer->pev);
                const char *authId = g_engfuncs.pfnGetPlayerAuthId(ed);
                int iKillerId = g_engfuncs.pfnGetPlayerUserId(ed);
                UTIL_LogPrintf("\"%s<%i><%s><TERRORIST>\" triggered \"Assassinated_The_VIP\"\n", STRING(killer->pev->netname), iKillerId, authId);
            } else
                CBasePlayer_AddAccount(killer, 300, TRUE);
            if (!(killer->m_flDisplayHistory & DHF_ENEMY_KILLED)) {
                killer->m_flDisplayHistory |= DHF_ENEMY_KILLED;
                HintMessage(killer, "#Hint_win_round_by_killing_enemy", TRUE);
            }
        }
        FireTargets("game_playerkill", ktmp, ktmp, USE_TOGGLE, 0);
    } else
        pKiller->frags = (xreal)pKiller->frags - 1;   /* killed by himself, or by the world */

    /* update the scores: killed scores, then killers score, if it's a player */
    SendScoreInfo(MSG_BROADCAST, pVictim);
    CBasePlayer *PK = (CBasePlayer *)CBaseEntity_InstanceEdict(ENT(pKiller));
    if (PK && V_CBaseEntity_Classify(PK) == CLASS_PLAYER) {
        SendScoreInfo(MSG_ALL, PK);
        PK->m_flNextDecalTime = gpGlobals->time;   /* let the killer paint another decal as soon as he'd like */
    }
}

/* 149740: CHalfLifeMultiplay_DeathNotice */
void CHalfLifeMultiplay_DeathNotice(CHalfLifeMultiplay *self, CBasePlayer *pVictim, entvars_t *pKiller, entvars_t *pevInflictor)
{
    CBaseEntity_InstanceEdict(ENT(pKiller));   /* the result is not used */
    const char *killer_weapon_name = "world";   /* by default, the player is killed by the world */
    int killer_index = 0;
    if (pKiller->flags & FL_CLIENT) {
        killer_index = g_engfuncs.pfnIndexOfEdict(ENT(pKiller));
        if (pevInflictor) {
            if (pevInflictor == pKiller) {
                /* if the inflictor is the killer, then it must be their current weapon doing the damage */
                CBasePlayer *pAttacker = (CBasePlayer *)CBaseEntity_InstanceEdict(ENT(pKiller));
                if (pAttacker && pAttacker->m_pActiveItem) killer_weapon_name = g_ItemInfoArray[((CBasePlayerItem *)pAttacker->m_pActiveItem)->m_iId].pszName;
            } else
                killer_weapon_name = STRING(pevInflictor->classname);   /* it's just that easy */
        }
    } else
        killer_weapon_name = STRING(pevInflictor->classname);
    /* strip the monster_* or weapon_* from the inflictor's classname */
    if (!strncmp(killer_weapon_name, "weapon_", 7)) killer_weapon_name += 7;
    else if (!strncmp(killer_weapon_name, "monster_", 8)) killer_weapon_name += 8;
    else if (!strncmp(killer_weapon_name, "func_", 5)) killer_weapon_name += 5;
    int iGotHeadshot = pVictim->m_bHeadshotKilled == TRUE;
    MESSAGE_BEGIN(MSG_ALL, gmsgDeathMsg, NULL, NULL);
    WRITE_BYTE(killer_index);                                               /* the killer */
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(pVictim->pev)));              /* the victim */
    WRITE_BYTE(iGotHeadshot);                                               /* is killed headshot */
    WRITE_BYTE(g_bNoRoundEndDelay != 0);
    WRITE_STRING(killer_weapon_name);                                       /* what they were killed by (should this be a string?) */
    MESSAGE_END();
    /* this weapons from HL isn't it? */
    if (!strcmp_(killer_weapon_name, "egon")) killer_weapon_name = "gluon gun";
    else if (!strcmp_(killer_weapon_name, "gauss")) killer_weapon_name = "tau_cannon";

    const char *VictimTeam = GetTeam(pVictim->m_iTeam);
    edict_t *victim = ENT(pVictim->pev);
    if (pVictim->pev == pKiller) {   /* killed self */
        const char *authId = g_engfuncs.pfnGetPlayerAuthId(victim);
        int userId = g_engfuncs.pfnGetPlayerUserId(victim);
        UTIL_LogPrintf("\"%s<%i><%s><%s>\" committed suicide with \"%s\"\n", STRING(pVictim->pev->netname), userId, authId, VictimTeam, killer_weapon_name);
    } else if (pKiller->flags & FL_CLIENT) {
        CBasePlayer *pAttacker = (CBasePlayer *)CBaseEntity_InstanceEdict(ENT(pKiller));
        const char *KillerTeam = GetTeam(pAttacker->m_iTeam);
        edict_t *killer = ENT(pKiller);
        const char *victimAuthId = g_engfuncs.pfnGetPlayerAuthId(victim);
        int victimUserId = g_engfuncs.pfnGetPlayerUserId(victim);
        const char *killerAuthId = g_engfuncs.pfnGetPlayerAuthId(killer);
        int killerUserId = g_engfuncs.pfnGetPlayerUserId(killer);
        UTIL_LogPrintf("\"%s<%i><%s><%s>\" killed \"%s<%i><%s><%s>\" with \"%s\"\n", STRING(pKiller->netname), killerUserId, killerAuthId, KillerTeam,
            STRING(pVictim->pev->netname), victimUserId, victimAuthId, VictimTeam, killer_weapon_name);
    } else {   /* killed by the world */
        const char *authId = g_engfuncs.pfnGetPlayerAuthId(victim);
        int userId = g_engfuncs.pfnGetPlayerUserId(victim);
        UTIL_LogPrintf("\"%s<%i><%s><%s>\" committed suicide with \"%s\" (world)\n", STRING(pVictim->pev->netname), userId, authId, VictimTeam, killer_weapon_name);
    }
    V_CHalfLifeMultiplay_CheckWinConditions(self);
    MESSAGE_BEGIN(MSG_SPEC, SVC_DIRECTOR, NULL, NULL);
    WRITE_BYTE(9);                                                                 /* command length in bytes */
    WRITE_BYTE(DRC_CMD_EVENT);                                                     /* player killed */
    WRITE_SHORT(g_engfuncs.pfnIndexOfEdict(ENT(pVictim->pev)));                    /* index number of primary entity */
    WRITE_SHORT(g_engfuncs.pfnIndexOfEdict(ENT(pevInflictor ? pevInflictor : pKiller)));   /* index number of secondary entity */
    WRITE_LONG(iGotHeadshot ? 9 | DRC_FLAG_DRAMATIC | DRC_FLAG_SLOWMOTION : 7 | DRC_FLAG_DRAMATIC);   /* eventflags (priority and flags) */
    MESSAGE_END();
}

/* 149B40: CHalfLifeMultiplay_FlWeaponRespawnTime (also FlAmmoRespawnTime: folded) */
float CHalfLifeMultiplay_FlWeaponRespawnTime(CHalfLifeMultiplay *self, CBasePlayerItem *pWeapon) { return (xreal)gpGlobals->time + 20; }

/* 149B50: CHalfLifeMultiplay_FlWeaponTryRespawn (returns 0 if the weapon can respawn now, otherwise the time at which it can try again) */
float CHalfLifeMultiplay_FlWeaponTryRespawn(CHalfLifeMultiplay *self, CBasePlayerItem *pWeapon)
{
    enum { ENTITY_INTOLERANCE = 100 };   /* when we are within this close to running out of entities, items marked with ITEM_FLAG_LIMITINWORLD will delay their respawn */
    if (pWeapon && pWeapon->m_iId && (g_ItemInfoArray[pWeapon->m_iId].iFlags & ITEM_FLAG_LIMITINWORLD)) {
        if (g_engfuncs.pfnNumberOfEntities() < gpGlobals->maxEntities - ENTITY_INTOLERANCE) return 0;
        return V_CHalfLifeMultiplay_FlWeaponRespawnTime(self, pWeapon);   /* we're past the entity tolerance level, so delay the respawn */
    }
    return 0;
}

/* 149BB0: CHalfLifeMultiplay_VecWeaponRespawnSpot (also VecItemRespawnSpot, VecAmmoRespawnSpot: folded) */
float *CHalfLifeMultiplay_VecWeaponRespawnSpot(CHalfLifeMultiplay *self, float *result, CBaseEntity *pWeapon)
{
    SetVec(result, pWeapon->pev->origin);
    return result;
}

/* 149BE0: CHalfLifeMultiplay_WeaponShouldRespawn */
int CHalfLifeMultiplay_WeaponShouldRespawn(CHalfLifeMultiplay *self, CBasePlayerItem *pWeapon)
{
    return pWeapon->pev->spawnflags & SF_NORESPAWN ? GR_WEAPON_RESPAWN_NO : GR_WEAPON_RESPAWN_YES;
}

/* 149C00: CHalfLifeMultiplay_CanHavePlayerItem */
BOOL CHalfLifeMultiplay_CanHavePlayerItem(CHalfLifeMultiplay *self, CBasePlayer *pPlayer, CBasePlayerItem *pItem) { return CGameRules_CanHavePlayerItem(self, pPlayer, pItem); }

/* 149C10: CHalfLifeMultiplay_CanHaveItem (also ShouldAutoAim, IPointsForKill: folded) */
BOOL CHalfLifeMultiplay_CanHaveItem(CHalfLifeMultiplay *self, CBasePlayer *pPlayer, CBaseEntity *pItem) { return TRUE; }

/* 149C20: CHalfLifeMultiplay_ItemShouldRespawn */
int CHalfLifeMultiplay_ItemShouldRespawn(CHalfLifeMultiplay *self, CBaseEntity *pItem)
{
    return pItem->pev->spawnflags & SF_NORESPAWN ? GR_ITEM_RESPAWN_NO : GR_ITEM_RESPAWN_YES;
}

/* 149C40: CHalfLifeMultiplay_FlItemRespawnTime */
float CHalfLifeMultiplay_FlItemRespawnTime(CHalfLifeMultiplay *self, CBaseEntity *pItem) { return (xreal)gpGlobals->time + 30; }

/* 149C50: CHalfLifeMultiplay_IsAllowedToSpawn (also IsValidTeam: folded) */
BOOL CHalfLifeMultiplay_IsAllowedToSpawn(CHalfLifeMultiplay *self, CBaseEntity *pEntity) { return TRUE; }

/* 149C60: CHalfLifeMultiplay_AmmoShouldRespawn */
int CHalfLifeMultiplay_AmmoShouldRespawn(CHalfLifeMultiplay *self, CBaseEntity *pAmmo)
{
    return pAmmo->pev->spawnflags & SF_NORESPAWN ? GR_AMMO_RESPAWN_NO : GR_AMMO_RESPAWN_YES;
}

/* 149C80: CHalfLifeMultiplay_FlHealthChargerRechargeTime */
float CHalfLifeMultiplay_FlHealthChargerRechargeTime(CHalfLifeMultiplay *self) { return 60; }

/* 149C90: CHalfLifeMultiplay_FlHEVChargerRechargeTime */
float CHalfLifeMultiplay_FlHEVChargerRechargeTime(CHalfLifeMultiplay *self) { return 30; }

/* 149CA0: CHalfLifeMultiplay_DeadPlayerWeapons */
int CHalfLifeMultiplay_DeadPlayerWeapons(CHalfLifeMultiplay *self, CBasePlayer *pPlayer) { return GR_PLR_DROP_GUN_ACTIVE; }

/* 149CB0: CHalfLifeMultiplay_DeadPlayerAmmo */
int CHalfLifeMultiplay_DeadPlayerAmmo(CHalfLifeMultiplay *self, CBasePlayer *pPlayer) { return GR_PLR_DROP_AMMO_ACTIVE; }

/* 149CC0: CHalfLifeMultiplay_GetPlayerSpawnSpot */
edict_t *CHalfLifeMultiplay_GetPlayerSpawnSpot(CHalfLifeMultiplay *self, CBasePlayer *pPlayer)
{
    edict_t *pentSpawnSpot = CGameRules_GetPlayerSpawnSpot(self, pPlayer);   /* gat the spawn spot, and fire its target */
    if (V_CHalfLifeMultiplay_IsMultiplayer(self) && pentSpawnSpot->v.target) FireTargets(STRING(pentSpawnSpot->v.target), pPlayer, pPlayer, USE_TOGGLE, 0);
    return pentSpawnSpot;
}

/* 149D10: CHalfLifeMultiplay_PlayerRelationship */
int CHalfLifeMultiplay_PlayerRelationship(CHalfLifeMultiplay *self, CBasePlayer *pPlayer, CBaseEntity *pTarget)
{
    if (!pPlayer || !pTarget || !V_CBaseEntity_IsPlayer(pTarget)) return GR_NOTTEAMMATE;
    CBasePlayer *player = GetClassPtr_CBasePlayer(pPlayer->pev), *target = GetClassPtr_CBasePlayer(pTarget->pev);
    return player->m_iTeam == target->m_iTeam ? GR_TEAMMATE : GR_NOTTEAMMATE;
}

/* 149D70: CHalfLifeMultiplay_FAllowFlashlight */
BOOL CHalfLifeMultiplay_FAllowFlashlight(CHalfLifeMultiplay *self) { return CachedCvar(&g_pcvFlashlight, "mp_flashlight"); }

/* 149DB0: CHalfLifeMultiplay_FAllowMonsters */
BOOL CHalfLifeMultiplay_FAllowMonsters(CHalfLifeMultiplay *self) { return g_engfuncs.pfnCVarGetFloat("mp_allowmonsters") != 0; }

/* 149DE0: CHalfLifeMultiplay_GoToIntermission */
void CHalfLifeMultiplay_GoToIntermission(CHalfLifeMultiplay *self)
{
    if (g_fGameOver) return;
    if (g_pGameRules) LogTeamScores(g_pGameRules);
    MESSAGE_BEGIN(MSG_ALL, SVC_INTERMISSION, NULL, NULL);
    MESSAGE_END();
    ClampChatTime();
    self->m_flIntermissionEndTime = (xreal)(int)cv_mp_chattime.value + gpGlobals->time;
    self->m_flIntermissionStartTime = gpGlobals->time;
    g_fGameOver = TRUE;
    self->m_iEndIntermissionButtonHit = FALSE;
}

/* 149ED0: DestroyMapCycle (clean up memory used by mapcycle when switching it) */
void DestroyMapCycle(mapcycle_t *cycle)
{
    mapcycle_item_t *start = cycle->items;
    if (start) {
        mapcycle_item_t *p = start->next, *n;
        while (p != start) {
            n = p->next;
            free(p);
            p = n;
        }
        if (cycle->items) free(cycle->items);
    }
    cycle->items = NULL;
    cycle->next_item = NULL;
}

static BOOL IsSingleCharToken(int c) { return c == '{' || c == '}' || c == ')' || c == '(' || c == '\'' || c == ','; }

/* 149F10: COM_Parse (parse a token out of a string) */
const char *COM_Parse(const char *data)
{
    int len = 0;
    const signed char *p = (const signed char *)data;
    com_token[0] = 0;
    if (!p) return NULL;
    for (;;) {
        while (*p <= ' ') {   /* skip whitespace */
            if (*p == 0) return NULL;   /* end of file */
            p++;
        }
        if (p[0] != '/' || p[1] != '/') break;
        while (*p && *p != '\n') p++;   /* skip // comments till the next line */
    }
    int c = *p;
    if (c == '"') {   /* handle quoted strings specially */
        p++;
        while ((c = *p++) != '"' && c) com_token[len++] = c;
        com_token[len] = 0;
        return (const char *)p;
    }
    if (IsSingleCharToken(c)) {
        com_token[0] = c;
        com_token[1] = 0;
        return (const char *)p + 1;
    }
    do {   /* parse a regular word */
        com_token[len++] = c;
        c = *++p;
    } while (!IsSingleCharToken(c) && c > ' ');
    com_token[len] = 0;
    return (const char *)p;
}

/* 149FF0: ReloadMapCycleFile (the Xbox build does not read mapcycle.txt: the cycle is the list of maps on the disc) */
int ReloadMapCycleFile(mapcycle_t *cycle)
{
    mapcycle_item_t *last = NULL;
    cycle->items = NULL;
    cycle->next_item = NULL;
    for (int i = 0; i < 21; i++) {
        mapcycle_item_t *item = malloc(sizeof(mapcycle_item_t));
        strcpy_(item->mapname, g_pszMapCycle[i]);
        item->maxplayers = 0;
        item->minplayers = 0;
        memset(item->rulebuffer, 0, sizeof(item->rulebuffer));
        item->next = NULL;
        if (!cycle->items) {
            cycle->items = item;
            cycle->next_item = item;
        }
        if (i == 20) item->next = cycle->items;   /* a ring */
        if (last) last->next = item;
        last = item;
    }
    return TRUE;
}

/* 14A070: CountPlayers (determine the current # of active players on the server for map cycling logic) */
int CountPlayers(void)
{
    int num = 0;
    for (int i = 1; i <= gpGlobals->maxClients; i++)
        if (ClientBySlot(i)) num++;
    return num;
}

/* 14A0D0: ExtractCommandString (parses the \key\value\key\value... rules into "key value" command lines) */
void ExtractCommandString(const char *s, char *szCommand)
{
    char pkey[512], value[512];
    if (*s == '\\') s++;
    for (;;) {
        char *o = pkey;
        while (*s != '\\') {
            if (!*s) return;
            *o++ = *s++;
        }
        *o = 0;
        s++;
        o = value;
        while (*s != '\\' && *s) *o++ = *s++;
        *o = 0;
        strcat_(szCommand, pkey);
        if (strlen_(value) > 0) {
            strcat_(szCommand, " ");
            strcat_(szCommand, value);
        }
        strcat_(szCommand, "\n");
        if (!*s) return;
        s++;
    }
}

/* 14A210: GetMapCount */
int GetMapCount(void)
{
    int nMaps = 0;
    g_engfuncs.pfnCVarGetString("mapcyclefile");
    DestroyMapCycle(&g_CountMapCycle);
    ReloadMapCycleFile(&g_CountMapCycle);
    int done = FALSE;
    for (mapcycle_item_t *item = g_CountMapCycle.next_item; item && !done; item = item->next) {
        if (item->next == g_CountMapCycle.next_item) done = TRUE;
        nMaps++;
    }
    return nMaps;
}

/* 14A270: CHalfLifeMultiplay_DisplayMaps (lists the maps with their votes; a map number changes to that map) */
void CHalfLifeMultiplay_DisplayMaps(CHalfLifeMultiplay *self, CBasePlayer *player, int iVote)
{
    const char *szNextMap = NULL;
    int iCount = 0, done = FALSE;
    g_engfuncs.pfnCVarGetString("mapcyclefile");
    DestroyMapCycle(&g_VoteMapCycle);
    ReloadMapCycleFile(&g_VoteMapCycle);
    for (mapcycle_item_t *item = g_VoteMapCycle.next_item; item && !done; item = item->next) {
        if (item->next == g_VoteMapCycle.next_item) done = TRUE;
        iCount++;
        if (player) {
            int votes = self->m_iMapVotes[iCount - 1];
            const char *sVotes = UTIL_dtos2(votes), *sNumber = UTIL_dtos1(iCount);
            ClientPrint3(player->pev, HUD_PRINTCONSOLE, votes == 1 ? "#Vote" : "#Votes", sNumber, item->mapname, sVotes);
        }
        if (iCount == iVote) szNextMap = item->mapname;
    }
    if (szNextMap && iVote) g_engfuncs.pfnChangeLevel(szNextMap, NULL);
}

/* 14A420: CHalfLifeMultiplay_ProcessMapVote */
void CHalfLifeMultiplay_ProcessMapVote(CHalfLifeMultiplay *self, CBasePlayer *player, int iVote)
{
    int iValidVotes = 0, iNumPlayers = 0, iOldVote = player->m_iMapVote;
    if (iOldVote) {
        self->m_iMapVotes[iOldVote - 1]--;
        if (self->m_iMapVotes[player->m_iMapVote - 1] < 0) self->m_iMapVotes[player->m_iMapVote - 1] = 0;
    }
    player->m_iMapVote = iVote;
    FOR_EACH_PLAYER_ENTITY(pEntity) {
        CBasePlayer *pTempPlayer = GetClassPtr_CBasePlayer(pEntity->pev);
        if (pTempPlayer->m_iTeam == UNASSIGNED || V_CBasePlayer_IsBot(pTempPlayer)) continue;
        iNumPlayers++;
        if (pTempPlayer->m_iMapVote == iVote) iValidVotes++;
    }
    self->m_iMapVotes[iVote - 1] = iValidVotes;
    NetGame_SendMapVote(&g_NetGame, iVote, iOldVote);
    float ratio = cv_mp_mapvoteratio.value;
    if (ratio > 1.0) {
        ratio = 1;
        g_engfuncs.pfnCVarSetString("mp_mapvoteratio", "1.0");
    } else if (ratio < 0.35) {
        ratio = 0.35f;
        g_engfuncs.pfnCVarSetString("mp_mapvoteratio", "0.35");
    }
    int iRequiredVotes = 2;
    if (iNumPlayers > 2) iRequiredVotes = (int)((xreal)iNumPlayers * ratio + 0.5);
    if (iValidVotes >= iRequiredVotes) {
        CHalfLifeMultiplay_DisplayMaps(self, NULL, iVote);
        return;
    }
    UTIL_ClientPrintAll(HUD_PRINTCENTER, "#Game_someone_voted", NULL, NULL);
    CHalfLifeMultiplay_DisplayMaps(self, player, 0);
    ClientPrint(player->pev, HUD_PRINTCONSOLE, "#Game_required_votes", UTIL_dtos1(iRequiredVotes), NULL);
}

/* 14A690: CHalfLifeMultiplay_ChangeLevel (server is changing to a new level, check the map cycle for the map name and setup info) */
void CHalfLifeMultiplay_ChangeLevel(CHalfLifeMultiplay *self)
{
    char szNextMap[32], szFirstMapInList[32], szCommands[1500], szRules[1500];
    int minplayers = 0, maxplayers = 0;
    szNextMap[0] = 0;   /* not set in the original: an empty map cycle ends in the default level either way */
    strcpy_(szFirstMapInList, "hldm1");   /* the absolute default level is hldm1 */
    const char *mapcfile = g_engfuncs.pfnCVarGetString("mapcyclefile");
    szCommands[0] = 0;
    szRules[0] = 0;
    int curplayers = CountPlayers(), do_cycle = TRUE;
    /* has the map cycle filename changed? */
    if (stricmp(mapcfile, g_szPreviousMapCycleFile)) {
        strcpy_(g_szPreviousMapCycleFile, mapcfile);
        DestroyMapCycle(&g_MapCycle);
        if (!ReloadMapCycleFile(&g_MapCycle) || !g_MapCycle.items) {
            g_engfuncs.pfnAlertMessage(AT_CONSOLE, "Unable to load map cycle file %s\n", mapcfile);
            do_cycle = FALSE;
        }
    }
    if (do_cycle && g_MapCycle.items) {
        BOOL found = FALSE;
        /* assume current map */
        strcpy_(szNextMap, STRING(gpGlobals->mapname));
        strcpy_(szFirstMapInList, STRING(gpGlobals->mapname));
        /* traverse the list, looking for a map whose player limits fit */
        mapcycle_item_t *next_item = g_MapCycle.next_item, *item;
        for (item = next_item; item->next != next_item; item = item->next) {
            BOOL keeplooking = FALSE;
            if (item->minplayers) {
                if (curplayers >= item->minplayers) {
                    found = TRUE;
                    minplayers = item->minplayers;
                } else
                    keeplooking = TRUE;
            }
            if (item->maxplayers) {
                if (curplayers <= item->maxplayers) {
                    found = TRUE;
                    maxplayers = item->maxplayers;
                } else
                    keeplooking = TRUE;
            }
            if (!keeplooking) {
                found = TRUE;
                break;
            }
        }
        if (!found) item = next_item;
        g_MapCycle.next_item = item->next;   /* increment next item pointer */
        strcpy_(szNextMap, item->mapname);
        ExtractCommandString(item->rulebuffer, szCommands);
        strcpy_(szRules, item->rulebuffer);
    }
    if (!g_engfuncs.pfnIsMapValid(szNextMap)) strcpy_(szNextMap, szFirstMapInList);
    g_fGameOver = TRUE;
    g_engfuncs.pfnAlertMessage(AT_CONSOLE, "CHANGE LEVEL: %s\n", szNextMap);
    if (minplayers || maxplayers)
        g_engfuncs.pfnAlertMessage(AT_CONSOLE, "PLAYER COUNT:  min %i max %i current %i\n", minplayers, maxplayers, curplayers);
    if (strlen_(szRules) > 0) g_engfuncs.pfnAlertMessage(AT_CONSOLE, "RULES:  %s\n", szRules);
    g_engfuncs.pfnChangeLevel(szNextMap, NULL);
    if (strlen_(szCommands) > 0) g_engfuncs.pfnServerCommand(szCommands);
}

/* 14A910: CHalfLifeMultiplay_SendMOTDToClient */
void CHalfLifeMultiplay_SendMOTDToClient(edict_t *client)
{
    enum { MAX_MOTD_CHUNK = 60, MAX_MOTD_LENGTH = 1536 };
    int length, char_count = 0;
    char *aFileList, *pFileList;
    pFileList = aFileList = (char *)g_engfuncs.pfnLoadFileForMe(g_engfuncs.pfnCVarGetString("motdfile"), &length);
    /* send the server name */
    MESSAGE_BEGIN(MSG_ONE, gmsgServerName, NULL, client);
    WRITE_STRING(g_engfuncs.pfnCVarGetString("hostname"));
    MESSAGE_END();
    /* send the message of the day: read it chunk by chunk, and send it in parts */
    while (pFileList && *pFileList && char_count < MAX_MOTD_LENGTH) {
        char chunk[MAX_MOTD_CHUNK + 1];
        if (strlen_(pFileList) < MAX_MOTD_CHUNK) strcpy_(chunk, pFileList);
        else {
            strncpy(chunk, pFileList, MAX_MOTD_CHUNK);
            chunk[MAX_MOTD_CHUNK] = 0;   /* strncpy doesn't always append the null terminator */
        }
        char_count += strlen_(chunk);
        if (char_count < MAX_MOTD_LENGTH) pFileList = aFileList + char_count;
        else *pFileList = 0;
        MESSAGE_BEGIN(MSG_ONE, gmsgMOTD, NULL, client);
        WRITE_BYTE(*pFileList ? FALSE : TRUE);   /* FALSE means there is still more message to come */
        WRITE_STRING(chunk);
        MESSAGE_END();
    }
    g_engfuncs.pfnFreeFile(aFileList);
}

/* 14AA60: CHalfLifeMultiplay_ClientUserInfoChanged */
void CHalfLifeMultiplay_ClientUserInfoChanged(CHalfLifeMultiplay *self, CBasePlayer *pPlayer, const char *infobuffer)
{
    CBasePlayer_SetPlayerModel(pPlayer);
    CBasePlayer_SetPrefsFromUserinfo(pPlayer, infobuffer);
}
