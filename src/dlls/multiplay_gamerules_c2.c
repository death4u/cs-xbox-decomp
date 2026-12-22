/* multiplay_gamerules_c2.c - CHalfLifeMultiplay: rounds, teams, VIPs, scores (decompiled from default.xbe; ReGameDLL multiplay_gamerules.cpp) */
#include "gamerules_c2.h"

GLOBAL(cvar_c2_t, cv_allow_spectators);     /* 37D72C */
GLOBAL(cvar_c2_t, cv_timelimit);            /* 37D484 */
GLOBAL(void *, CHalfLifeMultiplay_vtbl[]);  /* 34E588 */
GLOBAL(void *, CVoiceGameMgr_vtbl[]);       /* 343220 */
GLOBAL(char, g_GameMgrHelper);              /* 5622F4: IVoiceGameMgrHelper */
GLOBAL(int, g_iHostageNumber);              /* 5425D4 */
GLOBAL(int, g_nRoundsPlayed);               /* 552ACC: rounds since the scores were last reset */
GLOBAL(int, g_nHostageCount);               /* 552B4C */
GLOBAL(void *, g_pHostages);                /* 552B08 */
GLOBAL(void *, HostageManager_vtbl[]);      /* 351F10 */
GLOBAL(unsigned char, g_iRoundWinReason);   /* 552AC9: 1 bomb defused or hostages rescued, 2 target bombed; sent with gmsgRoundWin */
GLOBAL(unsigned char, g_bShowRoundEnd);     /* 37CA84: cleared while the game commences */
GLOBAL(unsigned char, g_bRoundEndPending);  /* 552AC0 */
GLOBAL(float, g_flRoundEndTime);            /* 552AC4 */
GLOBAL(unsigned char, g_x552AC8);
GLOBAL(int, g_x37CA8C);
GLOBAL(unsigned char, g_x55234C);
GLOBAL(float, g_flTimeLimit);               /* 552A94 */
GLOBAL(float, g_flResetTime);               /* 552A98 */
GLOBAL(unsigned char, g_bNoRoundEndDelay);  /* 552A9C */
GLOBAL(void *, TheCareerTasks);              /* 552A78: listeners for game events (training) */
GLOBAL(int, g_iTrainingTeam);               /* 548740 */
GLOBAL(char, g_NetGame);                    /* 554208: the Xbox session object */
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
void CCareerTaskManager_HandleEvent(void *self, int event);
void VoiceManager_Update(void *self);
char *Xbox_GetMapPath(char *buffer, int size);
void Xbox_PlayMapAmbience(const char *map);
void NetGame_SendRoundStart(void *self);
void ClearBodyQue(void);
void CHostage_RePosition(CBaseEntity *self);
void CLIENT_PlaybackEvent(int flags, edict_t *invoker, int eventindex, float delay, const float *origin, const float *angles, float f1, float f2, int i1, int i2, int b1, int b2);
void GameEvents_OnCTsWin(void);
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
int CMultiplayGameMgrHelper_CanPlayerHearPlayer(void *self, CBasePlayer *pListener, CBasePlayer *pSender)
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
    g_iHostageNumber = 0;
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
    g_nHostageCount = 0;
    self->m_flTerroristScale = 1;
    self->m_flCTScale = 1;
    self->m_x2BC = -1;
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
        void **manager = malloc(0x54);
        if (manager) {
            manager[0] = HostageManager_vtbl;
            manager[1] = NULL;   /* hostage count */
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
static void HintMessage(CBasePlayer *player, const char *message)
{
    if (!V_CBaseEntity_IsAlive(player) || !player->m_bShowHints || player->m_iHintCount >= 8) return;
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
    HintMessage(player, "#Hint_you_have_the_bomb");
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
    if (TheCareerTasks) {
        switch (iWinStatus) {
        case WINSTATUS_CTS: CCareerTaskManager_HandleEvent(TheCareerTasks, 13); break;
        case WINSTATUS_TERRORISTS: CCareerTaskManager_HandleEvent(TheCareerTasks, 14); break;
        case WINSTATUS_DRAW: CCareerTaskManager_HandleEvent(TheCareerTasks, 15); break;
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

/* InfoMapBuyParam::m_iBuyingStatus */
enum { BUYING_EVERYONE, BUYING_ONLY_CTS, BUYING_ONLY_TERRORISTS, BUYING_NO_ONE };

/* 1462B0: CHalfLifeMultiplay_RestartRound */
void CHalfLifeMultiplay_RestartRound(CHalfLifeMultiplay *self)
{
    char ambience[260];
    self->m_iTotalRoundsPlayed++;
    g_nRoundsPlayed++;
    g_x37CA8C = 4000;
    self->m_x2BC = -1;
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
        if (cv_timelimit.value < 0) g_engfuncs.pfnCVarSetFloat("mp_timelimit", 0);
        /* reset timelimit */
        g_flResetTime = gpGlobals->time;
        if (cv_timelimit.value != 0) g_flTimeLimit = (xreal)cv_timelimit.value * 60 + gpGlobals->time;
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
            CBasePlayer *player = NULL;
            edict_t *pent = g_engfuncs.pfnPEntityOfEntIndex(i);
            if (pent && !EDICT_FREE(pent)) player = pent->pvPrivateData;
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
    g_x552AC8 = 0;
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
        player->m_iHostagesKilled = 0;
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
int CHalfLifeMultiplay_IsVIPQueueEmpty(CHalfLifeMultiplay *self)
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
int CHalfLifeMultiplay_AddToVIPQueue(CHalfLifeMultiplay *self, CBasePlayer *toAdd)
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
