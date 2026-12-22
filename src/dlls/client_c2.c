/* client.cpp: what clients can do: connect, chat, choose a team, buy, radio (decompiled from default.xbe; ReGameDLL client.cpp) */
#include "gamerules_c2.h"

GLOBAL(unsigned char, g_bUseCommandArgs);       /* 552B2C: the command comes from the game itself (bots, the Xbox menus), not from the engine */
GLOBAL(const char *, g_pszCommandArgs[4]);      /* 552B1C */
GLOBAL(char, g_szConnectedName[128]);           /* 5CC540 */
GLOBAL(void *, CWeaponBox_vtbl[]);              /* 34C528 */
GLOBAL(void *, CArmoury_vtbl[]);                /* 34C428 */
GLOBAL(unsigned char, g_bClientShield);         /* 552BA8: client side prediction: the local player has a shield */
GLOBAL(CHostageManager *, g_pHostages);         /* 552B08 */
char *_itoa(int, char *, int);
int isprint(int);
int isspace(int);

/* the object of an entity, created on first use (pev NULL: a new edict) */
static CBaseEntity *GetClassPtr(entvars_t *pev, int size, void **vtbl)
{
    if (!pev) {
        edict_t *ed = g_engfuncs.pfnCreateEntity();
        if (ed) pev = VARS(ed);
    }
    if (ENT(pev) && PRIVATE_(ENT(pev))) return PRIVATE_(ENT(pev));
    CBaseEntity *p = g_engfuncs.pfnPvAllocEntPrivateData(ENT(pev), size);
    if (p) p->vtbl = vtbl;
    p->pev = pev;
    return p;
}

/* 13A8E0: GetClassPtr_CWeaponBox */
CBaseEntity *GetClassPtr_CWeaponBox(entvars_t *pev) { return GetClassPtr(pev, 0x1B0, CWeaponBox_vtbl); }

/* 13A930: GetClassPtr_CArmoury */
CBaseEntity *GetClassPtr_CArmoury(entvars_t *pev) { return GetClassPtr(pev, 0xA4, CArmoury_vtbl); }

/* 13A980: CMD_ARGC_ */
int CMD_ARGC_(void)
{
    if (!g_bUseCommandArgs) return g_engfuncs.pfnCmd_Argc();
    int i = 0;
    while (i < 4 && g_pszCommandArgs[i]) i++;
    return i;
}

/* 13A9B0: CMD_ARGV_ */
const char *CMD_ARGV_(int i) { return g_bUseCommandArgs ? g_pszCommandArgs[i] : g_engfuncs.pfnCmd_Argv(i); }

static const char *GetTeamName(int team)
{
    switch (team) {
    case CT: return "CT";
    case TERRORIST: return "TERRORIST";
    case SPECTATOR: return "SPECTATOR";
    default: return "UNASSIGNED";
    }
}

/* 13A9D0: TeamChangeUpdate (iTeamId -1: the player's own team) */
void TeamChangeUpdate(CBasePlayer *player, int iTeamId)
{
    int iTeam = iTeamId == -1 ? player->m_iTeam : iTeamId;
    MESSAGE_BEGIN(MSG_ALL, gmsgTeamInfo, NULL, NULL);
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(player->pev)));
    WRITE_STRING(GetTeamName(iTeam));
    MESSAGE_END();
    if (iTeam != UNASSIGNED) CBasePlayer_SetScoreboardAttributes(player, NULL);
    int userId = g_engfuncs.pfnGetPlayerUserId(ENT(player->pev));
    NetGame_SetPlayer(&g_NetGame, userId, player);
    NetGame_SendPlayerState(&g_NetGame, userId, iTeam, player->pev->deadflag);
    NetGame_UpdatePlayer(&g_NetGame, userId);
}

/* 13AAB0: BlinkAccount */
void BlinkAccount(CBasePlayer *player, int numBlinks)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgBlinkAcct, NULL, ENT(player->pev));
    WRITE_BYTE(numBlinks);
    MESSAGE_END();
}

/* 13AAE0: ClientConnect (called when a player connects to a server; returning FALSE rejects the client) */
BOOL ClientConnect(edict_t *pEntity, const char *pszName, const char *pszAddress, char *szRejectReason)
{
    return V_CHalfLifeMultiplay_ClientConnected(g_pGameRules, pEntity, pszName, pszAddress, szRejectReason);
}

/* 13AB00: ClientDisconnect (called when a player disconnects from a server) */
void ClientDisconnect(edict_t *pEntity)
{
    if (g_fGameOver) return;
    UTIL_ClientPrintAll(HUD_PRINTNOTIFY, "#Game_disconnected", STRING(pEntity->v.netname), NULL);
    /* since this client isn't around to think anymore, reset their sound */
    CSound *pSound = CSoundEnt_SoundPointerForIndex(g_engfuncs.pfnIndexOfEdict(pEntity) - 1);
    if (pSound) {
        SetVec(pSound->m_vecOrigin, g_vecZero);
        pSound->m_iType = 0;
        pSound->m_iVolume = 0;
        pSound->m_iNext = -1;
    }
    /* since the edict doesn't get deleted, fix it so it doesn't interfere */
    pEntity->v.takedamage = DAMAGE_NO;
    pEntity->v.solid = SOLID_NOT;
    pEntity->v.flags = DORMANT_ONLY;
    CBasePlayer *pPlayer = pEntity->pvPrivateData;
    if (pPlayer) {
        V_CHostageManager_OnClientDisconnect(g_pHostages, pPlayer);
        pPlayer->m_pfnThink = NULL;
    }
    UTIL_SetOrigin(&pEntity->v, pEntity->v.origin);
    V_CHalfLifeMultiplay_ClientDisconnected(g_pGameRules, pEntity);
    V_CBotManager_ClientDisconnect(TheBots, pEntity);
}

/* 13AC10: respawn (called by ClientKill and DeadThink) */
void respawn(entvars_t *pev, BOOL fCopyCorpse)
{
    if (gpGlobals->coop != 0 || gpGlobals->deathmatch != 0) {
        if (fCopyCorpse) CopyToBodyQue(pev);   /* make a copy of the dead body for appearances sake */
        V_CBaseEntity_Spawn(GetClassPtr_CBasePlayer(pev));   /* respawn player */
    } else if (pev->deadflag > DEAD_NO)
        g_engfuncs.pfnServerCommand("reload\n");
}

/* 13AC70: ClientKill (the player entered the "kill" command) */
void ClientKill(edict_t *pEntity)
{
    CHalfLifeMultiplay *rules = g_pGameRules;
    entvars_t *pev = &pEntity->v;
    CBasePlayer *pl = (CBasePlayer *)CBaseEntity_InstanceEdict(ENT(pev));
    if (pl->pev->iuser1) return;                              /* observers cannot kill themselves */
    if (pl->m_iJoiningState != JOINED) return;
    if (pl->m_fNextSuicideTime > gpGlobals->time) return;     /* prevent suiciding too often */
    pl->m_LastHitGroup = 0;
    pl->m_fNextSuicideTime = (xreal)gpGlobals->time + 1;      /* don't let them suicide for 1 second after suiciding */
    /* have the player kill themself */
    pEntity->v.health = 0;
    V_CBaseEntity_Killed(pl, pev, GIB_NEVER);
    if (rules->m_pVIP == pl) rules->m_iConsecutiveVIP = 10;
}

/* 13AD10: ShowMenu */
void ShowMenu(CBasePlayer *pPlayer, int bitsValidSlots, int nDisplayTime, BOOL fNeedMore, const char *pszText)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgShowMenu, NULL, ENT(pPlayer->pev));
    WRITE_SHORT(bitsValidSlots);
    WRITE_CHAR(nDisplayTime);
    WRITE_BYTE(fNeedMore);
    WRITE_STRING(pszText);
    MESSAGE_END();
}

/* 13AD60: ShowVGUIMenu */
void ShowVGUIMenu(CBasePlayer *pPlayer, int bitsValidSlots, int menuType, const char *oldMenu)
{
    if (pPlayer->m_bVGUIMenus == TRUE) {
        MESSAGE_BEGIN(MSG_ONE, gmsgVGUIMenu, NULL, ENT(pPlayer->pev));
        WRITE_BYTE(menuType);
        WRITE_SHORT(bitsValidSlots);
        WRITE_CHAR(-1);
        WRITE_BYTE(0);
        WRITE_STRING(" ");
        MESSAGE_END();
    } else
        ShowMenu(pPlayer, bitsValidSlots, -1, 0, oldMenu);
}

/* 13ADD0: ListPlayers */
void ListPlayers(CBasePlayer *current)
{
    char message[120] = "", cNumber[12];
    FOR_EACH_PLAYER_ENTITY(pEntity) {
        if (pEntity->pev->flags & FL_DORMANT) continue;
        CBasePlayer *player = GetClassPtr_CBasePlayer(pEntity->pev);
        _itoa(g_engfuncs.pfnGetPlayerUserId(ENT(player->pev)), cNumber, 10);
        strcpy_(message, "\n");
        strcat_(message, cNumber);
        strcat_(message, " : ");
        strcat_(message, STRING(player->pev->netname));
        ClientPrint(current->pev, HUD_PRINTCONSOLE, message, NULL, NULL);
    }
    ClientPrint(current->pev, HUD_PRINTCONSOLE, "\n", NULL, NULL);
}

/* 13AFF0: CountTeamPlayers */
int CountTeamPlayers(int iTeam, int bHumansOnly)
{
    int i = 0;
    FOR_EACH_PLAYER_ENTITY(pEntity) {
        CBasePlayer *player = GetClassPtr_CBasePlayer(pEntity->pev);
        if (!player || (player->pev->flags & FL_DORMANT)) continue;
        if (V_CBasePlayer_IsBot(player) && (bHumansOnly & 0xFF)) continue;
        if (player->m_iTeam == iTeam) i++;
    }
    return i;
}

/* 13B0E0: ProcessKickVote */
void ProcessKickVote(CBasePlayer *pVotingPlayer, CBasePlayer *pKickPlayer)
{
    enum { MIN_VOTES_PLAYERS = 3 };
    if (!pVotingPlayer || !pKickPlayer) return;
    int iVoteID = pVotingPlayer->m_iCurrentKickVote, iValidVotes = 0;
    int iTeamCount = CountTeamPlayers(pVotingPlayer->m_iTeam, TRUE);
    if (iTeamCount < MIN_VOTES_PLAYERS) return;
    FOR_EACH_PLAYER_ENTITY(pEntity) {
        CBasePlayer *pTempPlayer = GetClassPtr_CBasePlayer(pEntity->pev);
        if (!pTempPlayer || pTempPlayer->m_iTeam == UNASSIGNED) continue;
        if (pTempPlayer->m_iTeam == pVotingPlayer->m_iTeam && pTempPlayer->m_iCurrentKickVote == iVoteID) iValidVotes++;
    }
    float fKickPercent = cv_mp_kickpercent.value;
    if (fKickPercent < 0) {
        fKickPercent = 0;
        g_engfuncs.pfnCVarSetString("mp_kickpercent", "0.0");
    } else if (fKickPercent > 1) {
        fKickPercent = 1;
        g_engfuncs.pfnCVarSetString("mp_kickpercent", "1.0");
    }
    int iVotesNeeded = (int)((xreal)iTeamCount * fKickPercent + 0.5);
    if (iValidVotes < iVotesNeeded) return;
    UTIL_ClientPrintAll(HUD_PRINTCENTER, "#Game_kicked", STRING(pKickPlayer->pev->netname), NULL);
    g_engfuncs.pfnServerCommand(UTIL_VarArgs("kick # %d\n", iVoteID));
    FOR_EACH_PLAYER_ENTITY(pEntity) {
        CBasePlayer *pTempPlayer = GetClassPtr_CBasePlayer(pEntity->pev);
        if (!pTempPlayer || pTempPlayer->m_iTeam == UNASSIGNED) continue;
        if (pTempPlayer->m_iTeam == pVotingPlayer->m_iTeam && pTempPlayer->m_iCurrentKickVote == iVoteID) pTempPlayer->m_iCurrentKickVote = 0;
    }
}

/* 13B360: SelectDefaultTeam (the smaller team, or the one that is losing, or any; UNASSIGNED when both are full) */
int SelectDefaultTeam(void)
{
    CHalfLifeMultiplay *rules = g_pGameRules;
    int numTerrorists = CountTeamPlayers(TERRORIST, FALSE), numCTs = CountTeamPlayers(CT, FALSE), team;
    if (numTerrorists < numCTs) team = TERRORIST;
    else if (numTerrorists > numCTs) team = CT;
    else if (rules->m_iNumCTWins > rules->m_iNumTerroristWins) team = TERRORIST;
    else if (rules->m_iNumCTWins < rules->m_iNumTerroristWins) team = CT;
    else team = g_engfuncs.pfnRandomLong(0, 1) ? TERRORIST : CT;
    if (CHalfLifeMultiplay_TeamFull(rules, team)) {
        team = team == TERRORIST ? CT : TERRORIST;   /* pick the opposite team */
        if (CHalfLifeMultiplay_TeamFull(rules, team)) return UNASSIGNED;   /* no choices left */
    }
    return team;
}

/* 13B420: CheckStartMoney */
void CheckStartMoney(void)
{
    int money = (int)cv_mp_startmoney.value;
    if (money > 16000) g_engfuncs.pfnCVarSetFloat("mp_startmoney", 16000);
    else if (money < 800) g_engfuncs.pfnCVarSetFloat("mp_startmoney", 800);
}

/* takes a player out of the world until he has joined the game */
static void MakeInvisible(CBasePlayer *pPlayer)
{
    pPlayer->pev->solid = SOLID_NOT;
    pPlayer->pev->movetype = MOVETYPE_NOCLIP;
    pPlayer->pev->effects = EF_NODRAW;
    pPlayer->pev->effects |= EF_NOINTERP;
    pPlayer->pev->takedamage = DAMAGE_NO;
    pPlayer->pev->deadflag = DEAD_DEAD;
    SetVec(pPlayer->pev->velocity, g_vecZero);
    SetVec(pPlayer->pev->punchangle, g_vecZero);
}

/* 13B470: ClientPutInServer (called each time a player is spawned) */
void ClientPutInServer(edict_t *pEntity)
{
    CHalfLifeMultiplay *rules = g_pGameRules;
    CBasePlayer *pPlayer = GetClassPtr_CBasePlayer(&pEntity->v);
    if (!g_fClientSide) pPlayer->m_iGameStatsId = -1;
    CBasePlayer_SetPrefsFromUserinfo(pPlayer, g_engfuncs.pfnGetInfoKeyBuffer(pEntity));
    if (!V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) {
        V_CBaseEntity_Spawn(pPlayer);
        return;
    }
    pPlayer->m_bNotKilled = TRUE;
    pPlayer->m_iIgnoreGlobalChat = 0;
    pPlayer->m_iTeamKills = 0;
    pPlayer->m_bJustConnected = TRUE;
    V_CBaseEntity_Spawn(pPlayer);
    pPlayer->m_bReceivesNoMoneyNextRound = FALSE;
    pPlayer->m_iNumSpawns = 0;
    CheckStartMoney();
    pPlayer->m_iAccount = (int)cv_mp_startmoney.value;
    pPlayer->m_fGameHUDInitialized = FALSE;
    pPlayer->m_flDisplayHistory &= ~DHF_ROUND_STARTED;
    pPlayer->pev->flags |= FL_SPECTATOR;
    MakeInvisible(pPlayer);
    pPlayer->m_iJoiningState = READINGLTEXT;
    pPlayer->m_iTeam = UNASSIGNED;
    pPlayer->pev->fixangle = 1;
    pPlayer->m_iModelName = MODEL_URBAN;
    pPlayer->m_bMissionBriefing = TRUE;
    pPlayer->m_bHasNightVision = FALSE;
    pPlayer->m_iMapVoteUnused = 0;
    pPlayer->m_iMapVote = 0;
    pPlayer->m_iCurrentKickVote = 0;
    pPlayer->m_fDeadTime = 0;
    pPlayer->m_bHasDisconnected = FALSE;
    pPlayer->m_iMenu = Menu_OFF;
    g_engfuncs.pfnSetClientMaxspeed(ENT(pPlayer->pev), 1);
    if (!g_fClientSide) g_engfuncs.pfnSetModel(ENT(pPlayer->pev), "models/player.mdl");
    pPlayer->m_pfnThink = NULL;

    /* look through the first intro camera of the map */
    pPlayer->m_pIntroCamera = UTIL_FindEntityByClassname(NULL, "trigger_camera");
    if (rules && rules->m_bMapHasCameras == 2) rules->m_bMapHasCameras = pPlayer->m_pIntroCamera != NULL;
    CBaseEntity *Target = NULL;
    if (pPlayer->m_pIntroCamera) {
        edict_t *pent = g_engfuncs.pfnFindEntityByString(NULL, "targetname", STRING(pPlayer->m_pIntroCamera->pev->target));
        Target = FNullEnt(pent) ? NULL : PRIVATE_(pent);
    }
    if (pPlayer->m_pIntroCamera && Target) {
        float vec[3], dir[3], CamAngles[3];
        const entvars_t *camera = pPlayer->m_pIntroCamera->pev;
        for (int i = 0; i < 3; i++) vec[i] = (xreal)Target->pev->origin[i] - camera->origin[i];
        Vector_Normalize(vec, dir);
        VectorAngles(dir, CamAngles);
        CamAngles[0] = -CamAngles[0];
        UTIL_SetOrigin(pPlayer->pev, camera->origin);
        SetVec(pPlayer->pev->angles, CamAngles);
        SetVec(pPlayer->pev->v_angle, pPlayer->pev->angles);
        pPlayer->m_fIntroCamTime = (xreal)gpGlobals->time + 6;
        SetVec(pEntity->v.view_ofs, g_vecZero);
    } else {
        pPlayer->m_iTeam = CT;
        if (rules) V_CHalfLifeMultiplay_GetPlayerSpawnSpot(rules, pPlayer);
        pPlayer->m_iTeam = UNASSIGNED;
        SetVec(pPlayer->pev->v_angle, g_vecZero);
        SetVec(pPlayer->pev->angles, gpGlobals->v_forward);
    }
    pPlayer->m_iJoiningState = SHOWLTEXT;

    strcpy_(g_szConnectedName, STRING(pPlayer->pev->netname));
    for (char *pApersand = g_szConnectedName; *pApersand; pApersand++)
        if (*pApersand == '%') *pApersand = ' ';
    UTIL_ClientPrintAll(HUD_PRINTNOTIFY, "#Game_connected", g_szConnectedName[0] ? g_szConnectedName : "<unconnected>", NULL);
}

/* 13B910: Host_Say (chat; on the Xbox the text only goes to the server's console and log) */
void Host_Say(edict_t *pEntity, BOOL teamonly)
{
    char szTemp[256], text[128], *p;
    const char *pcmd = CMD_ARGV_(0);
    BOOL bSenderDead = FALSE;
    CBasePlayer *player = GetClassPtr_CBasePlayer(&pEntity->v);
    if (player->m_flLastTalk != 0 && (xreal)gpGlobals->time - player->m_flLastTalk < 0.66) return;
    player->m_flLastTalk = gpGlobals->time;
    if (player->pev->deadflag != DEAD_NO) bSenderDead = TRUE;
    /* we can get a raw string now, without the "say " prepended */
    if (CMD_ARGC_() == 0) return;
    if (!stricmp(pcmd, "say") || !stricmp(pcmd, "say_team")) {
        if (CMD_ARGC_() < 2) return;   /* say with a blank message, nothing to do */
        p = (char *)g_engfuncs.pfnCmd_Args();
    } else {   /* raw text, need to prepend argv[0] */
        if (CMD_ARGC_() >= 2) sprintf(szTemp, "%s %s", pcmd, g_engfuncs.pfnCmd_Args());
        else sprintf(szTemp, "%s", pcmd);   /* just a one word command, use the first word...sigh */
        p = szTemp;
    }
    /* remove quotes if present */
    if (*p == '"') {
        p++;
        p[strlen_(p) - 1] = 0;
    }
    /* make sure the text has content */
    const char *pc = p;
    while (pc && *pc && !(isprint(*pc) && !isspace(*pc))) pc++;
    if (pc && !*pc) return;   /* no character found, so say nothing */

    /* turn on color set 2 (color on, no sound) */
    const char *name = STRING(pEntity->v.netname);
    text[0] = 0;   /* the original leaves it unset for a player without a team that uses say_team */
    if (player->m_iTeam == SPECTATOR) sprintf(text, "%c(Spectator) %s :   ", 2, name);
    else if (teamonly == TRUE) {
        if (player->m_iTeam == CT && !bSenderDead) sprintf(text, "%c(Counter-Terrorist) %s :   ", 2, name);
        else if (player->m_iTeam == TERRORIST && !bSenderDead) sprintf(text, "%c(Terrorist) %s :   ", 2, name);
        else if (player->m_iTeam == CT && bSenderDead) sprintf(text, "%c*DEAD*(CT) %s :   ", 2, name);
        else if (player->m_iTeam == TERRORIST && bSenderDead) sprintf(text, "%c*DEAD*(Terrorist) %s :   ", 2, name);
    } else if (!teamonly) {
        if (!bSenderDead) sprintf(text, "%c%s :    ", 2, name);
        else sprintf(text, "%c*DEAD*%s :    ", 2, name);
    }
    int j = sizeof(text) - 2 - strlen_(text);   /* -2 for /n and null terminator */
    if ((int)strlen_(p) > j) p[j] = 0;
    for (char *pApersand = p; pApersand && *pApersand; pApersand++)
        if (*pApersand == '%') *pApersand = ' ';
    strcat_(text, p);
    strcat_(text, "\n");

    /* the message would go to these clients, but nothing is sent */
    CBaseEntity *client = NULL;
    while ((client = UTIL_FindEntityByClassname(client, "player")) && !FNullEnt(ENT(client->pev))) {
        if (!client->pev || ENT(client->pev) == pEntity || !V_CBaseEntity_IsNetClient(client)) continue;
        /* can the receiver hear the sender? or has he muted him? */
        if (gpGlobals->deathmatch != 0 && CVoiceGameMgr_PlayerHasBlockedPlayer(&g_pGameRules->m_VoiceGameMgr, (CBasePlayer *)client, player)) continue;
        if (teamonly && player->m_iTeam != SPECTATOR) V_CHalfLifeMultiplay_PlayerRelationship(g_pGameRules, client, CBaseEntity_InstanceEdict(pEntity));
    }
    /* echo to server console */
    g_engfuncs.pfnServerPrint(text);
    if (g_engfuncs.pfnCVarGetFloat("mp_logmessages") != 0) {
        const char *temp = teamonly == TRUE ? "say_team" : "say";
        const char *deadText = player->m_iTeam != SPECTATOR && bSenderDead ? " (dead)" : "";
        edict_t *ed = ENT(player->pev);
        const char *authId = g_engfuncs.pfnGetPlayerAuthId(ed);
        int userId = g_engfuncs.pfnGetPlayerUserId(ed);
        UTIL_LogPrintf("\"%s<%i><%s><%s>\" %s \"%s\"%s\n", STRING(player->pev->netname), userId, authId, GetTeam(player->m_iTeam), temp, p, deadText);
    }
}

static void DropSlot(CBasePlayer *pPlayer, int slot)
{
    CBasePlayerItem *pItem = pPlayer->m_rgpPlayerItems[slot];
    if (pItem) CBasePlayer_DropPlayerItem(pPlayer, STRING(pItem->pev->classname), TRUE);
}

/* 13BE50: DropSecondary */
void DropSecondary(CBasePlayer *pPlayer) { DropSlot(pPlayer, PISTOL_SLOT); }

/* 13BE70: DropPrimary */
void DropPrimary(CBasePlayer *pPlayer) { DropSlot(pPlayer, PRIMARY_WEAPON_SLOT); }

/* 13BE90: CanBuyMoreWeapons (Xbox: the host can limit the number of weapons per player and team) */
byte CanBuyMoreWeapons(CBasePlayer *pPlayer)
{
    if (CBasePlayer_CanBuyWeapon(pPlayer)) return TRUE;
    ClientPrint(pPlayer->pev, HUD_PRINTCENTER, "#Too_Many_Weapons_Bought", NULL, NULL);
    return FALSE;
}

static BOOL CanBuyHere(CBasePlayer *pPlayer) { return CBasePlayer_CanPlayerBuy(pPlayer, TRUE) && (pPlayer->m_signals & SIGNAL_BUY); }

static void NotEnoughMoney(CBasePlayer *pPlayer)
{
    ClientPrint(pPlayer->pev, HUD_PRINTCENTER, "#Not_Enough_Money", NULL, NULL);
    BlinkAccount(pPlayer, 2);
}

/* a player with two pistols has no hand free for another gun */
static BOOL HasElites(CBasePlayer *pPlayer)
{
    CBasePlayerItem *pItem = pPlayer->m_rgpPlayerItems[PISTOL_SLOT];
    return pItem && pItem->m_iId == WEAPON_ELITE;
}

/* a gun that a team cannot buy, or not on VIP maps (UNASSIGNED: no restriction) */
static BOOL CanBuyThis(CBasePlayer *pPlayer, int forbiddenTeam, int forbiddenTeamOnVIPMaps)
{
    int forbidden = g_pGameRules->m_iMapHasVIPSafetyZone == 1 ? forbiddenTeamOnVIPMaps : forbiddenTeam;
    if (forbidden == UNASSIGNED || pPlayer->m_iTeam != forbidden) return TRUE;
    ClientPrint(pPlayer->pev, HUD_PRINTCENTER, "#Cannot_Buy_This", NULL, NULL);
    return FALSE;
}

static void BuyGun(CBasePlayer *pPlayer, const char *weapon, int cost, int slot)
{
    if (pPlayer->m_iAccount < cost) {
        NotEnoughMoney(pPlayer);
        return;
    }
    if (slot == PISTOL_SLOT) DropSecondary(pPlayer);
    else DropPrimary(pPlayer);
    CBasePlayer_GiveNamedItem(pPlayer, weapon);
    CBasePlayer_AddAccount(pPlayer, -cost, TRUE);
    CBasePlayer_CountBoughtWeapon(pPlayer);
}

static void BuyPrimary(CBasePlayer *pPlayer, const char *weapon, int cost, int forbiddenTeam, int forbiddenTeamOnVIPMaps)
{
    if (!HasElites(pPlayer) && CanBuyThis(pPlayer, forbiddenTeam, forbiddenTeamOnVIPMaps)) BuyGun(pPlayer, weapon, cost, PRIMARY_WEAPON_SLOT);
}

/* 13BEF0: BuyPistol */
void BuyPistol(CBasePlayer *pPlayer, int iSlot)
{
    if (!CanBuyMoreWeapons(pPlayer) || !CanBuyHere(pPlayer) || CBasePlayer_HasShield(pPlayer)) return;
    switch (iSlot) {
    case 1: BuyGun(pPlayer, "weapon_usp", 500, PISTOL_SLOT); break;
    case 2: BuyGun(pPlayer, "weapon_glock18", 400, PISTOL_SLOT); break;
    case 3: BuyGun(pPlayer, "weapon_deagle", 650, PISTOL_SLOT); break;
    case 4: BuyGun(pPlayer, "weapon_p228", 600, PISTOL_SLOT); break;
    case 5:
        if (g_fClientSide ? g_bClientShield : pPlayer->pev && (pPlayer->pev->weapons & 1 << 2)) return;   /* HasShield again, inlined */
        if (!HasElites(pPlayer) && CanBuyThis(pPlayer, CT, CT)) BuyGun(pPlayer, "weapon_elite", 1000, PISTOL_SLOT);
        break;
    case 6:
        if (!HasElites(pPlayer) && CanBuyThis(pPlayer, TERRORIST, TERRORIST)) BuyGun(pPlayer, "weapon_fiveseven", 750, PISTOL_SLOT);
        break;
    }
}

/* 13C2B0: BuyShotgun */
void BuyShotgun(CBasePlayer *pPlayer, int iSlot)
{
    if (!CanBuyMoreWeapons(pPlayer) || !CanBuyHere(pPlayer)) return;
    switch (iSlot) {
    case 1: BuyPrimary(pPlayer, "weapon_m3", 1700, UNASSIGNED, TERRORIST); break;
    case 2: BuyPrimary(pPlayer, "weapon_xm1014", 3000, UNASSIGNED, TERRORIST); break;
    }
}

/* 13C4E0: BuySubMachineGun */
void BuySubMachineGun(CBasePlayer *pPlayer, int iSlot)
{
    if (!CanBuyMoreWeapons(pPlayer) || !CanBuyHere(pPlayer)) return;
    switch (iSlot) {
    case 1: BuyPrimary(pPlayer, "weapon_mp5navy", 1500, UNASSIGNED, TERRORIST); break;
    case 2: BuyPrimary(pPlayer, "weapon_tmp", 1250, TERRORIST, TERRORIST); break;
    case 3: BuyPrimary(pPlayer, "weapon_p90", 2350, UNASSIGNED, TERRORIST); break;
    case 4: BuyPrimary(pPlayer, "weapon_mac10", 1400, CT, CT); break;
    case 5: BuyPrimary(pPlayer, "weapon_ump45", 1700, UNASSIGNED, UNASSIGNED); break;
    }
}

/* 13C9B0: BuyRifle */
void BuyRifle(CBasePlayer *pPlayer, int iSlot)
{
    if (!CanBuyMoreWeapons(pPlayer) || !CanBuyHere(pPlayer)) return;
    BOOL bCT = pPlayer->m_iTeam == CT;
    switch (iSlot) {
    case 1:
        if (bCT) BuyPrimary(pPlayer, "weapon_famas", 2250, UNASSIGNED, UNASSIGNED);
        else BuyPrimary(pPlayer, "weapon_galil", 2000, UNASSIGNED, UNASSIGNED);
        break;
    case 2:
        if (bCT) BuyPrimary(pPlayer, "weapon_m4a1", 3100, UNASSIGNED, UNASSIGNED);
        else BuyPrimary(pPlayer, "weapon_ak47", 2500, UNASSIGNED, UNASSIGNED);
        break;
    case 3:
        if (bCT) BuyPrimary(pPlayer, "weapon_aug", 3500, UNASSIGNED, UNASSIGNED);
        else BuyPrimary(pPlayer, "weapon_sg552", 3500, UNASSIGNED, TERRORIST);
        break;
    case 4: BuyPrimary(pPlayer, "weapon_scout", 2750, UNASSIGNED, CT); break;
    case 5: BuyPrimary(pPlayer, "weapon_awp", 4750, UNASSIGNED, CT); break;
    case 6:
        if (bCT) BuyPrimary(pPlayer, "weapon_sg550", 4200, UNASSIGNED, UNASSIGNED);
        else BuyPrimary(pPlayer, "weapon_g3sg1", 5000, UNASSIGNED, TERRORIST);
        break;
    }
}

/* 13CFA0: BuyMachineGun */
void BuyMachineGun(CBasePlayer *pPlayer, int iSlot)
{
    if (!CanBuyMoreWeapons(pPlayer) || !CanBuyHere(pPlayer)) return;
    if (iSlot == 1) BuyPrimary(pPlayer, "weapon_m249", 5750, UNASSIGNED, TERRORIST);
}

static void BuyGrenade(CBasePlayer *pPlayer, const char *ammo, int max, const char *weapon, int cost)
{
    if (CBasePlayer_AmmoInventory(pPlayer, CBasePlayer_GetAmmoIndex(ammo)) >= max) {
        ClientPrint(pPlayer->pev, HUD_PRINTCENTER, "#Cannot_Carry_Anymore", NULL, NULL);
        return;
    }
    if (pPlayer->m_iAccount < cost) {
        NotEnoughMoney(pPlayer);
        return;
    }
    CBasePlayer_GiveNamedItem(pPlayer, weapon);
    CBasePlayer_AddAccount(pPlayer, -cost, TRUE);
}

/* 13D0F0: BuyItem */
void BuyItem(CBasePlayer *pPlayer, int iSlot)
{
    enum { MENU_SLOT_ITEM_VEST = 1, MENU_SLOT_ITEM_VESTHELM, MENU_SLOT_ITEM_FLASHGREN, MENU_SLOT_ITEM_HEGREN, MENU_SLOT_ITEM_SMOKEGREN, MENU_SLOT_ITEM_DEFUSEKIT,
        MENU_SLOT_ITEM_NVG, MENU_SLOT_ITEM_SHIELD };
    enum { KEVLAR_PRICE = 650, HELMET_PRICE = 350, ASSAULTSUIT_PRICE = 1000, FLASHBANG_PRICE = 200, HEGRENADE_PRICE = 300, SMOKEGRENADE_PRICE = 300, DEFUSEKIT_PRICE = 200,
        NVG_PRICE = 1250, SHIELDGUN_PRICE = 2200 };
    if (!CanBuyHere(pPlayer)) return;
    BOOL bFullArmor, bHaveHelmet;
    int price;
    switch (iSlot) {
    case MENU_SLOT_ITEM_VEST:
        if (pPlayer->pev->armorvalue >= 100) {
            ClientPrint(pPlayer->pev, HUD_PRINTCENTER, "#Already_Have_Kevlar", NULL, NULL);
            return;
        }
        if (pPlayer->m_iAccount < KEVLAR_PRICE) break;
        if (pPlayer->m_iKevlar == ARMOR_VESTHELM) ClientPrint(pPlayer->pev, HUD_PRINTCENTER, "#Already_Have_Helmet_Bought_Kevlar", NULL, NULL);
        CBasePlayer_GiveNamedItem(pPlayer, "item_kevlar");
        CBasePlayer_AddAccount(pPlayer, -KEVLAR_PRICE, TRUE);
        return;
    case MENU_SLOT_ITEM_VESTHELM:
        bFullArmor = pPlayer->pev->armorvalue >= 100;
        bHaveHelmet = pPlayer->m_iKevlar == ARMOR_VESTHELM;
        price = ASSAULTSUIT_PRICE;
        if (bFullArmor && bHaveHelmet) {
            ClientPrint(pPlayer->pev, HUD_PRINTCENTER, "#Already_Have_Kevlar_Helmet", NULL, NULL);
            return;
        }
        if (bFullArmor && !bHaveHelmet && pPlayer->m_iAccount >= HELMET_PRICE) {
            ClientPrint(pPlayer->pev, HUD_PRINTCENTER, "#Already_Have_Kevlar_Bought_Helmet", NULL, NULL);
            price = HELMET_PRICE;
        } else if (!bFullArmor && bHaveHelmet && pPlayer->m_iAccount >= KEVLAR_PRICE) {
            ClientPrint(pPlayer->pev, HUD_PRINTCENTER, "#Already_Have_Helmet_Bought_Kevlar", NULL, NULL);
            price = KEVLAR_PRICE;
        } else if (pPlayer->m_iAccount < ASSAULTSUIT_PRICE)
            break;
        CBasePlayer_GiveNamedItem(pPlayer, "item_assaultsuit");
        CBasePlayer_AddAccount(pPlayer, -price, TRUE);
        return;
    case MENU_SLOT_ITEM_FLASHGREN: BuyGrenade(pPlayer, "Flashbang", 2, "weapon_flashbang", FLASHBANG_PRICE); return;
    case MENU_SLOT_ITEM_HEGREN: BuyGrenade(pPlayer, "HEGrenade", 1, "weapon_hegrenade", HEGRENADE_PRICE); return;
    case MENU_SLOT_ITEM_SMOKEGREN: BuyGrenade(pPlayer, "SmokeGrenade", 1, "weapon_smokegrenade", SMOKEGRENADE_PRICE); return;
    case MENU_SLOT_ITEM_DEFUSEKIT:
        if (pPlayer->m_iTeam != CT || g_pGameRules->m_bMapHasBombTarget != TRUE) return;
        if (pPlayer->m_bHasDefuser == TRUE) {
            ClientPrint(pPlayer->pev, HUD_PRINTCENTER, "#Already_Have_One", NULL, NULL);
            return;
        }
        if (pPlayer->m_iAccount < DEFUSEKIT_PRICE) break;
        pPlayer->m_bHasDefuser = TRUE;
        MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(pPlayer->pev));
        WRITE_BYTE(1);   /* STATUSICON_SHOW */
        WRITE_STRING("defuser");
        WRITE_BYTE(0);
        WRITE_BYTE(160);
        WRITE_BYTE(0);
        MESSAGE_END();
        pPlayer->pev->body = 1;
        CBasePlayer_AddAccount(pPlayer, -DEFUSEKIT_PRICE, TRUE);
        EMIT_SOUND_DYN("items/kevlar.wav", ENT(pPlayer->pev), CHAN_ITEM, 1, 0.8f, 0, 100);
        return;
    case MENU_SLOT_ITEM_NVG:
        if (pPlayer->m_bHasNightVision == TRUE) {
            ClientPrint(pPlayer->pev, HUD_PRINTCENTER, "#Already_Have_One", NULL, NULL);
            return;
        }
        if (pPlayer->m_iAccount < NVG_PRICE) break;
        if (!(pPlayer->m_flDisplayHistory & DHF_NIGHTVISION)) {
            HintMessage(pPlayer, "#Hint_use_nightvision", TRUE);
            pPlayer->m_flDisplayHistory |= DHF_NIGHTVISION;
        }
        EMIT_SOUND_DYN("items/equip_nvg.wav", ENT(pPlayer->pev), CHAN_ITEM, 1, 0.8f, 0, 100);
        pPlayer->m_bHasNightVision = TRUE;
        CBasePlayer_AddAccount(pPlayer, -NVG_PRICE, TRUE);
        return;
    case MENU_SLOT_ITEM_SHIELD:
        if (HasElites(pPlayer) || !CanBuyThis(pPlayer, TERRORIST, TERRORIST)) return;
        if (pPlayer->m_iAccount < SHIELDGUN_PRICE) break;
        DropPrimary(pPlayer);
        DropSecondary(pPlayer);
        CBasePlayer_GiveNamedItem(pPlayer, "weapon_shieldgun");
        pPlayer->pev->gamestate = 0;   /* HITGROUP_SHIELD_ENABLED */
        CBasePlayer_AddAccount(pPlayer, -SHIELDGUN_PRICE, TRUE);
        return;
    default: return;
    }
    NotEnoughMoney(pPlayer);
}

/* 13D8E0: HandleMenu_ChooseAppearance (the Xbox build has one model per team and five skins for it) */
void HandleMenu_ChooseAppearance(CBasePlayer *pPlayer, int slot)
{
    CHalfLifeMultiplay *rules = g_pGameRules;
    int numSkins = 4, modelName = MODEL_UNASSIGNED;
    const char *model = "";   /* not set by the original for a player without a team */
    if (pPlayer->m_iTeam == TERRORIST || pPlayer->m_iTeam == CT) {
        if (slot > numSkins) slot = g_engfuncs.pfnRandomLong(1, numSkins);
        pPlayer->m_iSkin = slot >= 1 && slot <= 4 ? slot - 1 : 4;
        modelName = pPlayer->m_iTeam == CT ? MODEL_SAS : MODEL_ARCTIC;
        model = pPlayer->m_iTeam == CT ? "sas" : "arctic";
    }
    pPlayer->m_iMenu = Menu_OFF;
    /* reset the player's state */
    if (pPlayer->m_iJoiningState == JOINED) V_CHalfLifeMultiplay_CheckWinConditions(rules);
    else if (pPlayer->m_iJoiningState == PICKINGTEAM) pPlayer->m_iJoiningState = GETINTOGAME;
    pPlayer->pev->body = 0;
    pPlayer->m_iModelName = modelName;
    edict_t *ed = ENT(pPlayer->pev);
    int index = g_engfuncs.pfnIndexOfEdict(ed);
    g_engfuncs.pfnSetClientKeyValue(index, g_engfuncs.pfnGetInfoKeyBuffer(ed), "model", model);
    if (rules->m_iMapHasVIPSafetyZone == 0) rules->m_iMapHasVIPSafetyZone = UTIL_FindEntityByClassname(NULL, "func_vip_safetyzone") ? 1 : 2;
    if (rules->m_iMapHasVIPSafetyZone == 1 && !rules->m_pVIP && pPlayer->m_iTeam == CT) CBasePlayer_MakeVIP(pPlayer);
}

/* closes the team menu without a change */
static BOOL TeamMenuRefused(CBasePlayer *player, const char *message)
{
    if (message) ClientPrint(player->pev, HUD_PRINTCENTER, message, NULL, NULL);
    g_engfuncs.pfnClientCommand(ENT(player->pev), "slot10\n");
    return FALSE;
}

static void JoinSpectators(CBasePlayer *player)
{
    CHalfLifeMultiplay *rules = g_pGameRules;
    if (player->m_iTeam != UNASSIGNED && player->pev->deadflag == DEAD_NO) ClientKill(ENT(player->pev));
    CBasePlayer_RemoveAllItems(player, TRUE);
    player->m_bHasC4 = FALSE;
    if (player->m_iTeam != SPECTATOR) {
        const char *team = GetTeam(player->m_iTeam);
        edict_t *ed = ENT(player->pev);
        const char *authId = g_engfuncs.pfnGetPlayerAuthId(ed);
        int userId = g_engfuncs.pfnGetPlayerUserId(ed);
        UTIL_LogPrintf("\"%s<%i><%s><%s>\" joined team \"SPECTATOR\"\n", STRING(player->pev->netname), userId, authId, team);
    }
    player->m_iTeam = SPECTATOR;
    player->m_iJoiningState = JOINED;
    /* reset money */
    player->pev->frags = 0;
    player->m_iAccount = 0;
    MESSAGE_BEGIN(MSG_ONE, gmsgMoney, NULL, ENT(player->pev));
    WRITE_LONG(player->m_iAccount);
    WRITE_BYTE(0);
    MESSAGE_END();
    MESSAGE_BEGIN(MSG_BROADCAST, gmsgScoreInfo, NULL, NULL);
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(player->pev)));
    WRITE_SHORT((int)player->pev->frags);
    WRITE_SHORT(player->m_iDeaths);
    WRITE_SHORT(0);
    WRITE_SHORT(0);
    MESSAGE_END();
    player->m_pIntroCamera = NULL;
    TeamChangeUpdate(player, -1);
    edict_t *pentSpawnSpot = V_CHalfLifeMultiplay_GetPlayerSpawnSpot(rules, player);
    const float *origin = pentSpawnSpot->v.origin, *angles = pentSpawnSpot->v.angles;
    CBasePlayer_StartObserver(player, origin[0], origin[1], origin[2], angles[0], angles[1], angles[2]);
    /* do we have fadetoblack on? (need to fade their screen back in) */
    MESSAGE_BEGIN(MSG_ALL, gmsgSpectator, NULL, NULL);
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(player->pev)));
    WRITE_BYTE(1);
    MESSAGE_END();
}

/* 13DB30: HandleMenu_ChooseTeam */
BOOL HandleMenu_ChooseTeam(CBasePlayer *player, int slot)
{
    enum { MENU_SLOT_TEAM_TERRORIST = 1, MENU_SLOT_TEAM_CT, MENU_SLOT_TEAM_VIP, MENU_SLOT_TEAM_RANDOM = 5, MENU_SLOT_TEAM_SPECT };
    CHalfLifeMultiplay *rules = g_pGameRules;
    /* if this player is a VIP, don't allow him to switch teams/appearances unless the following conditions are met: another TEAM_CT player is in the queue to be a VIP, this TEAM_CT player is dead */
    if (player->m_bIsVIP == TRUE) {
        if (player->pev->deadflag == DEAD_NO) return TeamMenuRefused(player, "#Cannot_Switch_From_VIP");
        if (CHalfLifeMultiplay_IsVIPQueueEmpty(rules) == TRUE) return TeamMenuRefused(player, "#Cannot_Switch_From_VIP");
    }
    int team;
    switch (slot) {
    case MENU_SLOT_TEAM_TERRORIST: team = TERRORIST; break;
    case MENU_SLOT_TEAM_CT: team = CT; break;
    case MENU_SLOT_TEAM_VIP:
        if (rules->m_iMapHasVIPSafetyZone == 1 && player->m_iTeam == CT) {
            CHalfLifeMultiplay_AddToVIPQueue(rules, player);
            return TeamMenuRefused(player, NULL);
        }
        return FALSE;
    case MENU_SLOT_TEAM_RANDOM: {
        int oldTeam = player->m_iTeam;
        player->m_iTeam = UNASSIGNED;   /* does not count for the team sizes */
        team = SelectDefaultTeam();
        player->m_iTeam = oldTeam;
        if (team == UNASSIGNED) {
            ClientPrint(player->pev, HUD_PRINTCENTER, "#All_Teams_Full", NULL, NULL);
            return FALSE;
        }
        break;
    }
    case MENU_SLOT_TEAM_SPECT:
        /* prevent this if the cvar is set */
        if (cv_allow_spectators.value == 0 && !(player->pev->flags & FL_PROXY)) return TeamMenuRefused(player, "#Cannot_Be_Spectator");
        /* are we already dead? then it is okay to become a spectator */
        if (!V_CHalfLifeMultiplay_IsFreezePeriod(rules) && player->pev->deadflag == DEAD_NO) return TeamMenuRefused(player, "#Cannot_Be_Spectator");
        JoinSpectators(player);
        return TRUE;
    default: return FALSE;
    }
    /* if the player is changing from spectator or a team twice in one round: no */
    if (team != SPECTATOR && player->m_iLastTeamChangeRound == rules->m_iTotalRoundsPlayed) {
        ClientPrint(player->pev, HUD_PRINTCENTER, "#Only_1_Team_Change", NULL, NULL);
        return FALSE;
    }
    if (CHalfLifeMultiplay_TeamFull(rules, team)) {
        /* attempt to kick a bot to make room for this player */
        if (!(cv_bot_auto_vacate.value > 0 && !V_CBasePlayer_IsBot(player) && UTIL_KickBotFromTeam(team))) {
            ClientPrint(player->pev, HUD_PRINTCENTER, team == TERRORIST ? "#Terrorists_Full" : "#CTs_Full", NULL, NULL);
            return FALSE;
        }
    }
    if (CHalfLifeMultiplay_TeamStacked(rules, team, player->m_iTeam)) {
        ClientPrint(player->pev, HUD_PRINTCENTER, team == TERRORIST ? "#Too_Many_Terrorists" : "#Too_Many_CTs", NULL, NULL);
        return FALSE;
    }
    if (player->m_iTeam == SPECTATOR && team != SPECTATOR) {
        /* if they're switching into spectator, setup spectator properties.. */
        player->m_bNotKilled = TRUE;
        player->m_iIgnoreGlobalChat = 0;
        player->m_iTeamKills = 0;
        CheckStartMoney();
        player->m_iAccount = (int)cv_mp_startmoney.value;
        MakeInvisible(player);
        player->m_bHasNightVision = FALSE;
        player->m_iMapVoteUnused = 0;
        player->m_fDeadTime = 0;
        player->m_bHasDisconnected = FALSE;
        player->m_iJoiningState = GETINTOGAME;
        g_engfuncs.pfnSetClientMaxspeed(ENT(player->pev), 1);
        SET_MODEL_(ENT(player->pev), "models/player.mdl");
    }
    g_bKilledByTeamChange = TRUE;
    /* if we already died and changed teams once, deny */
    if (player->pev->deadflag == DEAD_NO) ClientKill(ENT(player->pev));
    else player->m_bReceivesNoMoneyNextRound = TRUE;
    g_bKilledByTeamChange = FALSE;
    /* switch their actual team... */
    int oldTeam = player->m_iTeam;
    player->m_iTeam = team;
    TeamChangeUpdate(player, -1);
    const char *szName = player->pev->netname && STRING(player->pev->netname)[0] ? STRING(player->pev->netname) : "<unconnected>";
    UTIL_ClientPrintAll(HUD_PRINTNOTIFY, team == TERRORIST ? "#Game_join_terrorist" : "#Game_join_ct", szName, NULL);
    edict_t *ed = ENT(player->pev);
    const char *newName = GetTeam(team), *oldName = GetTeam(oldTeam);
    const char *authId = g_engfuncs.pfnGetPlayerAuthId(ed);
    int userId = g_engfuncs.pfnGetPlayerUserId(ed);
    UTIL_LogPrintf("\"%s<%i><%s><%s>\" joined team \"%s\"\n", STRING(player->pev->netname), userId, authId, oldName, newName);
    HandleMenu_ChooseAppearance(player, 5);   /* any skin */
    player->m_iLastTeamChangeRound = rules->m_iTotalRoundsPlayed;
    return TRUE;
}

/* a player may send a radio message every 1.5 seconds, 60 a round */
static BOOL RadioAllowed(CBasePlayer *pPlayer)
{
    if (!(pPlayer->m_flRadioTime < gpGlobals->time) || pPlayer->m_iRadioMessages <= 0) return FALSE;
    pPlayer->m_iRadioMessages--;
    pPlayer->m_flRadioTime = (xreal)gpGlobals->time + 1.5;
    return TRUE;
}

/* 13E310: Radio1 */
void Radio1(CBasePlayer *pPlayer, int slot)
{
    if (!RadioAllowed(pPlayer)) return;
    switch (slot) {
    case 1: CBasePlayer_Radio(pPlayer, "%!MRAD_COVERME", "#Cover_me", TRUE); break;
    case 2: CBasePlayer_Radio(pPlayer, "%!MRAD_TAKEPOINT", "#You_take_the_point", TRUE); break;
    case 3: CBasePlayer_Radio(pPlayer, "%!MRAD_POSITION", "#Hold_this_position", TRUE); break;
    case 4: CBasePlayer_Radio(pPlayer, "%!MRAD_REGROUP", "#Regroup_team", TRUE); break;
    case 5: CBasePlayer_Radio(pPlayer, "%!MRAD_FOLLOWME", "#Follow_me", TRUE); break;
    case 6: CBasePlayer_Radio(pPlayer, "%!MRAD_HITASSIST", "#Taking_fire", TRUE); break;
    }
    V_CBotManager_OnEvent(TheBots, EVENT_START_RADIO_1 + slot, pPlayer, NULL);
}

/* 13E3F0: Radio2 */
void Radio2(CBasePlayer *pPlayer, int slot)
{
    if (!RadioAllowed(pPlayer)) return;
    switch (slot) {
    case 1: CBasePlayer_Radio(pPlayer, "%!MRAD_GO", "#Go_go_go", TRUE); break;
    case 2: CBasePlayer_Radio(pPlayer, "%!MRAD_FALLBACK", "#Team_fall_back", TRUE); break;
    case 3: CBasePlayer_Radio(pPlayer, "%!MRAD_STICKTOG", "#Stick_together_team", TRUE); break;
    case 4: CBasePlayer_Radio(pPlayer, "%!MRAD_GETINPOS", "#Get_in_position_and_wait", TRUE); break;
    case 5: CBasePlayer_Radio(pPlayer, "%!MRAD_STORMFRONT", "#Storm_the_front", TRUE); break;
    case 6: CBasePlayer_Radio(pPlayer, "%!MRAD_REPORTIN", "#Report_in_team", TRUE); break;
    }
    V_CBotManager_OnEvent(TheBots, EVENT_START_RADIO_2 + slot, pPlayer, NULL);
}

/* 13E4D0: Radio3 */
void Radio3(CBasePlayer *pPlayer, int slot)
{
    if (!RadioAllowed(pPlayer)) return;
    switch (slot) {
    case 1:
        if (g_engfuncs.pfnRandomLong(0, 1)) CBasePlayer_Radio(pPlayer, "%!MRAD_AFFIRM", "#Affirmative", TRUE);
        else CBasePlayer_Radio(pPlayer, "%!MRAD_ROGER", "#Roger_that", TRUE);
        break;
    case 2: CBasePlayer_Radio(pPlayer, "%!MRAD_ENEMYSPOT", "#Enemy_spotted", TRUE); break;
    case 3: CBasePlayer_Radio(pPlayer, "%!MRAD_BACKUP", "#Need_backup", TRUE); break;
    case 4: CBasePlayer_Radio(pPlayer, "%!MRAD_CLEAR", "#Sector_clear", TRUE); break;
    case 5: CBasePlayer_Radio(pPlayer, "%!MRAD_INPOS", "#In_position", TRUE); break;
    case 6: CBasePlayer_Radio(pPlayer, "%!MRAD_REPRTINGIN", "#Reporting_in", TRUE); break;
    case 7: CBasePlayer_Radio(pPlayer, "%!MRAD_BLOW", "#Get_out_of_there", TRUE); break;
    case 8: CBasePlayer_Radio(pPlayer, "%!MRAD_NEGATIVE", "#Negative", TRUE); break;
    case 9: CBasePlayer_Radio(pPlayer, "%!MRAD_ENEMYDOWN", "#Enemy_down", TRUE); break;
    }
    V_CBotManager_OnEvent(TheBots, EVENT_START_RADIO_3 + slot, pPlayer, NULL);
}
