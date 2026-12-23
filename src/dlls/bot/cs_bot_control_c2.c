/* cs_bot_control_c2.c - CCSBotManager: adding and removing bots, server commands, zones of the map
 * (decompiled from default.xbe; ReGameDLL cs_bot_manager.cpp, bot_manager.cpp, bot.h) */
#include "cs_bot_c2.h"
GLOBAL(int, m_editCmd);                           /* 552B14: EditCommandType, see below */
GLOBAL(float, m_flNextCVarCheck);                 /* 552B18 */
GLOBAL(bool, m_isMapDataLoaded);                  /* 552B12 */
GLOBAL(CNavArea *, m_markedArea);                 /* 552B5C */
GLOBAL(bool, s_areCommandsNew);                   /* 3A4CA0: the server commands are not registered yet */
GLOBAL(const char *, BotNames[26][12]);           /* 37FDC8: by first letter; it stands for the skill */
GLOBAL(char, s_botName[256]);                     /* 3A4BA0 */
GLOBAL(char, g_szNavFilename[256]);               /* 5BE5A0 */
GLOBAL(cvar_t, mp_dedicated_server);              /* 377720 */
GLOBAL(void *, CCSBotManager_vtbl[12]);           /* 354210 */
enum { EDIT_NONE, EDIT_DELETE, EDIT_SPLIT, EDIT_MERGE, EDIT_JOIN, EDIT_UNMARK, EDIT_MARK, EDIT_ATTRIB_CROUCH, EDIT_ATTRIB_JUMP, EDIT_ATTRIB_PRECISE, EDIT_ATTRIB_NO_JUMP,
       EDIT_BEGIN_AREA, EDIT_END_AREA, EDIT_CONNECT, EDIT_DISCONNECT, EDIT_SPLICE };
enum { BOT_TEAM_T, BOT_TEAM_CT, BOT_TEAM_ANY };
enum { SKILL_UNKNOWN, SKILL_NORMAL, SKILL_EXPERT, SKILL_BY_DIFFICULTY };      /* of GetRandomBotName */
enum { MAX_ZONES = 4, MAX_ZONE_NAV_AREAS = 16 };
enum { Menu_ChooseTeam = 1, PICKINGTEAM = 4, DMG_CRUSH = 1 };

int isalpha(int);
void *StdList_BuyHead(void);
void CBotManager_DestroyAllGrenades(void *self);
char *CBotManager_GetNavMapFilename(void);
void CBotManager_OnEvent(void *self, int event, void *pEntity, void *pOther);
void Bot_ServerCommand(void);
CBaseEntity *UTIL_FindEntityByClassname(void *pStartEntity, const char *name);
CBasePlayer *GetClassPtr_CBasePlayer(entvars_t *pev);
int SelectDefaultTeam(void);
void ClientPutInServer(edict_t *pEntity);
void HandleMenu_ChooseAppearance(CBasePlayer *pPlayer, int slot);
BOOL HandleMenu_ChooseTeam(CBasePlayer *pPlayer, int slot);
CCSBot *CCSBot_CCSBot(CCSBot *self);

CCSBot *CreateBot(const char *name);
bool AddBot(int team, const char *name);
static inline bool FakeClient(const entvars_t *pev) { return (pev->flags & FL_FAKECLIENT) != 0; }
static inline int IsNullEnt(edict_t *ed) { return !ed || !g_engfuncs.pfnEntOffsetOfPEntity(ed); }

/* 163230: CCSBotManager_ResetRadioMessageTimestamps */
void CCSBotManager_ResetRadioMessageTimestamps(CCSBotManager *self)
{
    for (int t = 0; t < 2; t++)
        for (int m = 0; m < 24; m++) self->m_radioMsgTimestamp[m][t] = 0;
}

/* 161670: CCSBotManager_CCSBotManager */
CCSBotManager *CCSBotManager_CCSBotManager(CCSBotManager *self)
{
    self->m_activeGrenadeList.head = StdList_BuyHead();
    self->m_activeGrenadeList.size = 0;
    InitBotTrig();
    self->vtbl = CCSBotManager_vtbl;
    self->m_zoneCount = 0;
    self->m_looseBomb.m_pent = NULL;
    self->m_looseBomb.m_serialnumber = 0;
    self->m_looseBombArea = NULL;
    self->m_isBombPlanted = false;
    self->m_bombDefuser = NULL;
    self->m_roundStartTimestamp = 0;
    m_flNextCVarCheck = 0;
    m_isLearningMap = false;
    m_isAnalysisRequested = false;
    m_editCmd = EDIT_NONE;
    return self;
}

/* 161700: CCSBotManager_RestartRound */
void CCSBotManager_RestartRound(CCSBotManager *self)
{
    EHandle_Set(&self->m_looseBomb, NULL);
    self->m_looseBombArea = NULL;
    CBotManager_DestroyAllGrenades(self);
    self->m_isBombPlanted = false;
    self->m_earliestBombPlantTimestamp = (xreal)g_engfuncs.pfnRandomFloat(10.0f, 30.0f) + gpGlobals->time;
    self->m_bombDefuser = NULL;
    CCSBotManager_ResetRadioMessageTimestamps(self);
    self->m_lastSeenEnemyTimestamp = -9999.9f;
    self->m_roundStartTimestamp = (xreal)g_engfuncs.pfnCVarGetFloat("mp_freezetime") + gpGlobals->time;
    self->m_isDefenseRushing = g_engfuncs.pfnRandomFloat(0, 100.0f) <= 33.3f;
}

/* 1617F0: CCSBotManager_ServerActivate */
void CCSBotManager_ServerActivate(CCSBotManager *self)
{
    DestroyNavigationMap();
    m_isMapDataLoaded = false;
    self->m_zoneCount = 0;
    self->m_gameScenario = SCENARIO_DEATHMATCH;
    V_CBotManager_RestartRound((CBotManager *)self);
    m_isLearningMap = false;
    m_isAnalysisRequested = false;
    V_CBotManager_AddServerCommands((CBotManager *)self);
}

/* 161830: CCSBotManager_AddServerCommand */
void CCSBotManager_AddServerCommand(CCSBotManager *self, const char *cmd) { g_engfuncs.pfnAddServerCommand(cmd, Bot_ServerCommand); }

/* 161850: CCSBotManager_AddServerCommands */
void CCSBotManager_AddServerCommands(CCSBotManager *self)
{
    static const char *const commands[] = {
        "bot_about", "bot_add", "bot_add_t", "bot_add_ct", "bot_kill", "bot_kick", "bot_knives_only", "bot_pistols_only", "bot_snipers_only", "bot_all_weapons", "entity_dump",
        "bot_nav_delete", "bot_nav_split", "bot_nav_merge", "bot_nav_mark", "bot_nav_begin_area", "bot_nav_end_area", "bot_nav_connect", "bot_nav_disconnect", "bot_nav_splice",
        "bot_nav_crouch", "bot_nav_jump", "bot_nav_precise", "bot_nav_no_jump", "bot_nav_analyze", "bot_nav_save", "bot_nav_load", "bot_goto_mark",
    };
    if (!s_areCommandsNew) return;
    s_areCommandsNew = false;
    for (unsigned i = 0; i < sizeof(commands) / sizeof(*commands); i++) V_CBotManager_AddServerCommand((CBotManager *)self, commands[i]);
}

/* 1619C0: CCSBotManager_StartFrame */
void CCSBotManager_StartFrame(CCSBotManager *self)
{
    MonitorBotCVars();
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBaseEntity *player = UTIL_PlayerByIndex(i);
        if (player && FakeClient(player->pev)) CBot_BotThink((CBot *)player);
    }
}

/* 161A30: CCSBotManager_ClientDisconnect */
void CCSBotManager_ClientDisconnect(CCSBotManager *self, edict_t *pEntity)
{
    if (FakeClient(VARS(pEntity))) g_engfuncs.pfnFreeEntPrivateData(pEntity);
}

/* 161A60: PrintAllEntities */
void PrintAllEntities(void)
{
    for (int i = 1; i < gpGlobals->maxEntities; i++) {
        edict_t *ed = g_engfuncs.pfnPEntityOfEntIndex(i);
        if (ed && VARS(ed)->classname) CONSOLE_ECHO("  %s\n", STRING(VARS(ed)->classname));
    }
}

/* the cvars that say which weapons bots may buy */
static inline void AllowWeapons(float pistols, float shotguns, float subMachineGuns, float rifles, float machineGuns, float grenades, float snipers)
{
    g_engfuncs.pfnCVarSetFloat("bot_allow_pistols", pistols);
    g_engfuncs.pfnCVarSetFloat("bot_allow_shotguns", shotguns);
    g_engfuncs.pfnCVarSetFloat("bot_allow_sub_machine_guns", subMachineGuns);
    g_engfuncs.pfnCVarSetFloat("bot_allow_rifles", rifles);
    g_engfuncs.pfnCVarSetFloat("bot_allow_machine_guns", machineGuns);
    g_engfuncs.pfnCVarSetFloat("bot_allow_grenades", grenades);
    g_engfuncs.pfnCVarSetFloat("bot_allow_snipers", snipers);
    g_engfuncs.pfnCVarSetFloat("bot_allow_shield", 0);
}
/* "bot_kill" and "bot_kick" without a name or with "all" */
static inline bool IsForAll(void) { return g_engfuncs.pfnCmd_Argc() == 1 || !stricmp(g_engfuncs.pfnCmd_Argv(1), "all"); }
/* the bot in the slot, if the command is meant for it */
static inline CBaseEntity *GetCommandedBot(int i, bool all)
{
    CBaseEntity *player = UTIL_PlayerByIndex(i);
    if (!player || IsNullEnt(player->pev ? ENT(player->pev) : NULL)) return NULL;
    const char *name = STRING(player->pev->netname);
    if (FStrEq(name, "") || !FakeClient(player->pev)) return NULL;
    return all || !stricmp(g_engfuncs.pfnCmd_Argv(1), name) ? player : NULL;
}

/* bot_goto_mark: send the first bot to the marked area */
static inline void GotoMark(void)
{
    CNavArea *area = m_markedArea;
    if (!area) return;
    edict_t *ed = g_engfuncs.pfnFindEntityByString(NULL, "classname", "player");
    CBaseEntity *entity = ed && g_engfuncs.pfnEntOffsetOfPEntity(ed) ? PRIVATE(ed) : NULL;
    for (; entity; entity = UTIL_FindEntityByClassname(entity, "player")) {
        if (IsNullEnt(ENT(entity->pev))) return;
        if (!V_CBaseEntity_IsPlayer(entity) || entity->pev->flags == (int)0x80000000 /* FL_DORMANT */) continue;
        CBasePlayer *player = GetClassPtr_CBasePlayer(entity->pev);
        if (!V_CBasePlayer_IsBot(player)) continue;
        CCSBot_MoveTo((CCSBot *)player, area->m_center, FASTEST_ROUTE);
        return;
    }
}

/* 161AC0: CCSBotManager_ServerCommand */
void CCSBotManager_ServerCommand(CCSBotManager *self, const char *pcmd)
{
    static const struct { const char *name; int cmd; } editCommands[] = {
        {"bot_nav_delete", EDIT_DELETE}, {"bot_nav_split", EDIT_SPLIT}, {"bot_nav_merge", EDIT_MERGE}, {"bot_nav_mark", EDIT_MARK}, {"bot_nav_begin_area", EDIT_BEGIN_AREA},
        {"bot_nav_end_area", EDIT_END_AREA}, {"bot_nav_connect", EDIT_CONNECT}, {"bot_nav_disconnect", EDIT_DISCONNECT}, {"bot_nav_splice", EDIT_SPLICE},
        {"bot_nav_crouch", EDIT_ATTRIB_CROUCH}, {"bot_nav_jump", EDIT_ATTRIB_JUMP}, {"bot_nav_precise", EDIT_ATTRIB_PRECISE}, {"bot_nav_no_jump", EDIT_ATTRIB_NO_JUMP},
    };
    char buffer[400];
    if (FStrEq(pcmd, "bot_about")) {
        sprintf(buffer, "\n--------------------------------------------------------------------------\nThe Official Counter-Strike Bot V%d.%02d\nCreated by Michael S. Booth\n"
                        "Web: www.turtlerockstudios.com\\csbot\nE-mail: csbot@turtlerockstudios.com\n--------------------------------------------------------------------------\n\n", 1, 0);
        CONSOLE_ECHO(buffer);
    } else if (FStrEq(pcmd, "bot_add")) BotAddCommand(BOT_TEAM_ANY);
    else if (FStrEq(pcmd, "bot_add_t")) BotAddCommand(BOT_TEAM_T);
    else if (FStrEq(pcmd, "bot_add_ct")) BotAddCommand(BOT_TEAM_CT);
    else if (FStrEq(pcmd, "bot_kill")) {
        bool killThemAll = IsForAll();
        for (int i = 1; i <= gpGlobals->maxClients; i++) {
            CBaseEntity *bot = GetCommandedBot(i, killThemAll);
            if (bot) V_CBaseEntity_TakeDamage(bot, bot->pev, bot->pev, 9999.9f, DMG_CRUSH);
        }
    } else if (FStrEq(pcmd, "bot_kick")) {
        bool kickThemAll = IsForAll();
        for (int i = 1; i <= gpGlobals->maxClients; i++) {
            CBaseEntity *bot = GetCommandedBot(i, kickThemAll);
            if (!bot) continue;
            g_engfuncs.pfnServerCommand(UTIL_VarArgs("botkick \"%s\"\n", STRING(bot->pev->netname)));
            g_engfuncs.pfnCVarSetFloat("bot_quota", cv_bot_quota.value - 1.0f);
        }
        if (kickThemAll || cv_bot_quota.value < 0) g_engfuncs.pfnCVarSetFloat("bot_quota", 0);
    } else if (FStrEq(pcmd, "bot_knives_only")) AllowWeapons(0, 0, 0, 0, 0, 0, 0);
    else if (FStrEq(pcmd, "bot_pistols_only")) AllowWeapons(1, 0, 0, 0, 0, 0, 0);
    else if (FStrEq(pcmd, "bot_snipers_only")) AllowWeapons(1, 0, 0, 0, 0, 0, 1);
    else if (FStrEq(pcmd, "bot_all_weapons")) AllowWeapons(1, 1, 1, 1, 1, 1, 1);
    else if (FStrEq(pcmd, "entity_dump")) PrintAllEntities();
    else if (FStrEq(pcmd, "bot_nav_analyze")) m_isAnalysisRequested = true;
    else if (FStrEq(pcmd, "bot_nav_save")) {
        sprintf(buffer, "cstrike\\%s", CBotManager_GetNavMapFilename());
        CONSOLE_ECHO("ERROR: Cannot save navigation map '%s'.\n", buffer);
    } else if (FStrEq(pcmd, "bot_nav_load")) CCSBotManager_DetermineMapScenario(self);
    else if (FStrEq(pcmd, "bot_goto_mark")) GotoMark();
    else
        for (unsigned i = 0; i < sizeof(editCommands) / sizeof(*editCommands); i++)
            if (FStrEq(pcmd, editCommands[i].name)) m_editCmd = editCommands[i].cmd;
}

/* 162220: CCSBotManager_ClientCommand - only a check for editing is left, without any effect */
BOOL CCSBotManager_ClientCommand(CCSBotManager *self, CBasePlayer *pPlayer, const char *pcmd)
{
    if (pPlayer && UTIL_GetLocalPlayer()) UTIL_GetLocalPlayer();
    return FALSE;
}

/* 162280: UTIL_IsNameTaken */
bool UTIL_IsNameTaken(const char *name)
{
    edict_t *start = NULL;
    for (;;) {
        edict_t *ed = g_engfuncs.pfnFindEntityByString(start, "classname", "player");
        CBaseEntity *player = ed && g_engfuncs.pfnEntOffsetOfPEntity(ed) ? PRIVATE(ed) : NULL;
        if (!player || IsNullEnt(ENT(player->pev))) return false;
        const char *playerName = STRING(GetClassPtr_CBasePlayer(player->pev)->pev->netname);
        if (playerName && *playerName && strcmp_(name, playerName) == 0) return true;
        start = ENT(player->pev);
    }
}

/* 162390: GetRandomBotName - the first letter makes the skill: A is the best, Z the worst */
char *GetRandomBotName(int skill)
{
    int lo = 0, hi = 0;
    if (skill == SKILL_EXPERT) hi = 7;
    else if (skill == SKILL_NORMAL) { lo = 8; hi = 16; }
    else if (skill == SKILL_UNKNOWN) { lo = 17; hi = 25; }
    else
        switch (GetDifficultyLevel()) {
        case BOT_EASY: lo = 12; hi = 25; break;
        case BOT_NORMAL: lo = 10; hi = 20; break;
        case BOT_HARD: hi = 12; break;
        case BOT_EXPERT: hi = 2; break;
        }
    for (int tries = 0; tries < 30; tries++) {
        const char *const *names = BotNames[g_engfuncs.pfnRandomLong(lo, hi)];
        int count = 0;
        while (names[count]) count++;
        int which = g_engfuncs.pfnRandomLong(0, count - 1);
        if (cv_bot_prefix.string && *cv_bot_prefix.string) sprintf(s_botName, "%s %s", cv_bot_prefix.string, names[which]);
        else strcpy_(s_botName, names[which]);
        if (!UTIL_IsNameTaken(s_botName)) break;
    }
    return s_botName;
}

/* 1624E0: BotAddCommand - bot_add [name]; instead of a name: "!" good, "-" medium, "?" bad */
bool BotAddCommand(int team)
{
    const char *name;
    if (m_isLearningMap) return false;
    if (g_engfuncs.pfnCmd_Argc() == 2) {
        name = g_engfuncs.pfnCmd_Argv(1);
        if (!isalpha((signed char)name[0])) {
            if (name[0] == '!') name = GetRandomBotName(SKILL_EXPERT);
            else if (name[0] == '-') name = GetRandomBotName(SKILL_NORMAL);
            else if (name[0] == '?') name = GetRandomBotName(SKILL_UNKNOWN);
            else return false;
        }
    } else name = GetRandomBotName(SKILL_BY_DIFFICULTY);
    if (AddBot(team, name)) g_engfuncs.pfnCVarSetFloat("bot_quota", cv_bot_quota.value + 1.0f);
    return true;
}

static inline bool IsTeamFull(CHalfLifeMultiplay *mp, int team)
{
    if (team == TERRORIST) return mp->m_iNumTerrorist >= mp->m_iSpawnPointCount_Terrorist;
    if (team == CT) return mp->m_iNumCT >= mp->m_iSpawnPointCount_CT;
    return false;
}

/* 162580: MaintainBotQuota - add or kick a bot until there are bot_quota of them */
void MaintainBotQuota(void)
{
    if (m_isLearningMap) return;
    if (mp_dedicated_server.value == 0 && !UTIL_HumansInGame(false)) return;       /* wait until the player has joined */
    int desiredBotCount = (int)cv_bot_quota.value;
    CHalfLifeMultiplay *mp = g_pGameRules;
    if (cv_bot_quota_match.value != 0) desiredBotCount = UTIL_HumansInGame(true);
    if (cv_bot_join_after_player.value > 0 && !UTIL_HumansInGame(true)) desiredBotCount = 0;
    /* leave room for people */
    if (cv_bot_auto_vacate.value > 0) {
        if (desiredBotCount >= gpGlobals->maxClients - UTIL_HumansInGame(true) - 1) desiredBotCount = -UTIL_HumansInGame(true) + gpGlobals->maxClients - 1;
    } else if (desiredBotCount >= gpGlobals->maxClients - UTIL_HumansInGame(true)) desiredBotCount = -UTIL_HumansInGame(true) + gpGlobals->maxClients;

    if (desiredBotCount > UTIL_BotsInGame()) {
        if (!IsTeamFull(mp, TERRORIST) || !IsTeamFull(mp, CT)) AddBot(BOT_TEAM_ANY, GetRandomBotName(SKILL_BY_DIFFICULTY));
    } else if (desiredBotCount < UTIL_BotsInGame()) {
        /* kick one: first the unassigned, then from the larger team, then from the one that wins, else anybody */
        int team;
        if (UTIL_KickBotFromTeam(UNASSIGNED)) return;
        if (mp->m_iNumTerrorist > mp->m_iNumCT) team = TERRORIST;
        else if (mp->m_iNumTerrorist < mp->m_iNumCT) team = CT;
        else if (mp->m_iNumTerroristWins > mp->m_iNumCTWins) team = TERRORIST;
        else if (mp->m_iNumCTWins > mp->m_iNumTerroristWins) team = CT;
        else team = g_engfuncs.pfnRandomLong(0, 1) ? TERRORIST : CT;
        if (!UTIL_KickBotFromTeam(team)) UTIL_KickBotFromTeam(team == TERRORIST ? CT : TERRORIST);
    }
}

/* 162770: MonitorBotCVars */
void MonitorBotCVars(void)
{
    if (cv_bot_nav_edit.value != 0) {
        Xbox_Error("Attempting to edit navigation areas\n", 1);
        m_editCmd = EDIT_NONE;
    }
    if (gpGlobals->time < m_flNextCVarCheck) return;
    if (cv_bot_show_danger.value != 0) DrawDanger();
    MaintainBotQuota();
    m_flNextCVarCheck = gpGlobals->time + 0.3f;
}

/* 1627F0: CCSBotManager_DetermineMapScenario - load the navigation mesh; bomb sites, rescue and escape zones */
void CCSBotManager_DetermineMapScenario(CCSBotManager *self)
{
    if (m_isMapDataLoaded) return;
    m_isMapDataLoaded = true;
    sprintf(g_szNavFilename, "D:\\cstrike\\maps\\%s.nav", STRING(gpGlobals->mapname));
    if (LoadNavigationMap(g_szNavFilename)) {
        CONSOLE_ECHO("Failed to load navigation map '%s'.\n", g_szNavFilename);
        return;
    }
    CONSOLE_ECHO("Navigation map '%s' loaded.\n", g_szNavFilename);

    self->m_zoneCount = 0;
    self->m_gameScenario = SCENARIO_DEATHMATCH;
    for (int i = 1; i < gpGlobals->maxEntities; i++) {
        static const struct { const char *classname; int scenario; bool isLegacy; } zones[] = {
            {"func_bomb_target", SCENARIO_DEFUSE_BOMB, false}, {"info_bomb_target", SCENARIO_DEFUSE_BOMB, true},
            {"func_hostage_rescue", SCENARIO_RESCUE_HOSTAGES, false}, {"info_hostage_rescue", SCENARIO_RESCUE_HOSTAGES, true}, {"func_vip_safetyzone", SCENARIO_ESCORT_VIP, false},
        };
        edict_t *ed = g_engfuncs.pfnPEntityOfEntIndex(i);
        if (!ed) ed = g_engfuncs.pfnPEntityOfEntOffset(0);
        CBaseEntity *entity = ed ? PRIVATE(ed) : NULL;
        if (!entity) continue;
        unsigned z;
        for (z = 0; z < 5; z++)
            if (FClassnameIs(entity->pev, zones[z].classname)) break;
        if (z == 5) continue;
        self->m_gameScenario = zones[z].scenario;
        if (self->m_zoneCount >= MAX_ZONES) {
            CONSOLE_ECHO("Warning: Too many zones, some will be ignored.\n");
            continue;
        }
        BotZone *zone = &self->m_zone[self->m_zoneCount];
        const entvars_t *pev = entity->pev;
        if (zones[z].isLegacy) VectorCopy(pev->origin, zone->m_center);     /* a point */
        else {
            float sumZ = pev->absmax[2] + pev->absmin[2];
            VectorSet(zone->m_center, ((xreal)pev->absmax[0] + pev->absmin[0]) * 0.5f, ((xreal)pev->absmax[1] + pev->absmin[1]) * 0.5f, sumZ * 0.5f);
        }
        zone->m_isLegacy = zones[z].isLegacy;
        zone->m_index = self->m_zoneCount;
        zone->m_entity = entity;
        self->m_zoneCount++;
    }
    BuildLadders();

    /* the navigation areas in each zone */
    for (int i = 0; i < self->m_zoneCount; i++) {
        BotZone *zone = &self->m_zone[i];
        if (zone->m_isLegacy)
            for (int k = 0; k < 3; k++) {
                zone->m_lo[k] = zone->m_center[k] - 256.0f;
                zone->m_hi[k] = zone->m_center[k] + 256.0f;
            }
        else {
            const entvars_t *pev = ((CBaseEntity *)zone->m_entity)->pev;
            VectorCopy(pev->absmin, zone->m_lo);
            VectorCopy(pev->absmax, zone->m_hi);
        }
        zone->m_areaCount = 0;
        zone->m_lo[2] -= 50.0f;
        zone->m_hi[2] += 50.0f;
        for (CNavArea *area = TheNavAreaListBegin; area != TheNavAreaListEnd; area++) {
            bool overlaps = true;
            for (int k = 0; k < 3; k++)
                if (!(area->m_hi[k] >= zone->m_lo[k] && area->m_lo[k] <= zone->m_hi[k])) overlaps = false;
            if (!overlaps) continue;
            zone->m_area[zone->m_areaCount++] = area;
            if (zone->m_areaCount == MAX_ZONE_NAV_AREAS) break;
        }
    }
}

/* 162B90: AddBot */
bool AddBot(int team, const char *name)
{
    CHalfLifeMultiplay *mp = g_pGameRules;
    int slot = 0;
    if (team == BOT_TEAM_ANY) {
        if (!stricmp(cv_bot_join_team.string, "T")) team = BOT_TEAM_T;
        else if (!stricmp(cv_bot_join_team.string, "CT")) team = BOT_TEAM_CT;
    }
    switch (team) {
    case BOT_TEAM_T: slot = TERRORIST; break;
    case BOT_TEAM_CT: slot = CT; break;
    case BOT_TEAM_ANY: slot = SelectDefaultTeam(); break;
    }
    if (slot == UNASSIGNED || IsTeamFull(mp, slot)) {
        CONSOLE_ECHO("Could not add bot to the game: Team is full\n");
        return false;
    }
    if ((slot == TERRORIST && mp->m_iNumTerrorist + 1 > mp->m_iLimitTeams + mp->m_iNumCT) || (slot == CT && mp->m_iNumCT + 1 > mp->m_iLimitTeams + mp->m_iNumTerrorist)) {
        CONSOLE_ECHO("Could not add bot to the game: Team is stacked (to disable this check, set mp_limitteams and mp_autoteambalance to zero and restart the round).\n");
        return false;
    }
    CCSBot *bot = CreateBot(name);
    if (!bot) return false;
    ClientPutInServer(ENT(bot->pev));
    edict_t *ed = ENT(bot->pev);
    int index = g_engfuncs.pfnIndexOfEdict(ed);
    g_engfuncs.pfnSetClientKeyValue(index, g_engfuncs.pfnGetInfoKeyBuffer(ed), "*bot", "1");
    bot->m_iMenu = Menu_ChooseTeam;
    bot->m_iJoiningState = PICKINGTEAM;
    if (HandleMenu_ChooseTeam((CBasePlayer *)bot, slot)) {
        HandleMenu_ChooseAppearance((CBasePlayer *)bot, 1);
        return true;
    }
    g_engfuncs.pfnServerCommand(UTIL_VarArgs("botkick %s\n", STRING(bot->pev->netname)));
    CONSOLE_ECHO("Could not add bot to the game.\n");
    return false;
}

/* 163010: CCSBotManager_OnEvent - keep track of the round, then tell all bots */
void CCSBotManager_OnEvent(CCSBotManager *self, int event, CBaseEntity *entity, CBaseEntity *other)
{
    switch (event) {
    case EVENT_BOMB_PLANTED:
        self->m_isBombPlanted = true;
        self->m_bombPlantTimestamp = gpGlobals->time;
        break;
    case EVENT_BOMB_DEFUSING: self->m_bombDefuser = (CBasePlayer *)entity; break;
    case EVENT_BOMB_DEFUSE_ABORTED: self->m_bombDefuser = NULL; break;
    case EVENT_BOMB_DEFUSED:
        self->m_isBombPlanted = false;
        self->m_bombPlantTimestamp = 0;
        self->m_bombDefuser = NULL;
        break;
    case EVENT_RADIO_ENEMY_SPOTTED: self->m_lastSeenEnemyTimestamp = gpGlobals->time; break;
    }
    CBotManager_OnEvent(self, event, entity, other);
}

/* 163120: CCSBotManager_IsImportantPlayer - the VIP or the carrier of the bomb */
bool CCSBotManager_IsImportantPlayer(CCSBotManager *self, CBasePlayer *player)
{
    switch (self->m_gameScenario) {
    case SCENARIO_DEFUSE_BOMB: return player->m_iTeam == TERRORIST && V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules) && player->m_bHasC4;
    case SCENARIO_ESCORT_VIP: return player->m_iTeam == CT && player->m_bIsVIP;
    }
    return false;
}

/* 163190: CCSBotManager_GetPlayerPriority - who goes first (0: people); -1: not a player */
unsigned CCSBotManager_GetPlayerPriority(CCSBotManager *self, CBasePlayer *player)
{
    if (!V_CBaseEntity_IsPlayer(player)) return 0xFFFFFFFF;
    if (!V_CBasePlayer_IsBot(player)) return 0;
    CCSBot *bot = (CCSBot *)player;
    switch (self->m_gameScenario) {
    case SCENARIO_DEFUSE_BOMB:
        if (bot->m_iTeam == TERRORIST && bot->m_bHasC4) return 1;
        break;
    case SCENARIO_RESCUE_HOSTAGES:
        if (bot->m_iTeam == CT && bot->m_hostageEscortCount) return 1;
        break;
    case SCENARIO_ESCORT_VIP:
        if (bot->m_iTeam == CT && bot->m_bIsVIP) return 1;
        break;
    }
    return bot->m_id + 1;
}

/* 1632F0: GetClassPtr_CCSBot */
CCSBot *GetClassPtr_CCSBot(entvars_t *pev)
{
    if (!pev) {
        edict_t *ed = g_engfuncs.pfnCreateEntity();
        pev = ed ? VARS(ed) : NULL;
    }
    edict_t *ed = ENT(pev);
    CCSBot *bot = ed ? (CCSBot *)PRIVATE(ed) : NULL;
    if (!bot) {
        bot = g_engfuncs.pfnPvAllocEntPrivateData(ed, 0x27EC);
        if (bot) bot = CCSBot_CCSBot(bot);
        bot->pev = pev;
    }
    return bot;
}

/* 163270: CreateBot */
CCSBot *CreateBot(const char *name)
{
    int maxClients = gpGlobals->maxClients;
    if (UTIL_ClientsInGame() >= maxClients) {
        CONSOLE_ECHO("Unable to create bot: Server is full (%d/%d clients).\n", UTIL_ClientsInGame(), maxClients);
        return NULL;
    }
    edict_t *ed = g_engfuncs.pfnCreateFakeClient(name);
    if (IsNullEnt(ed)) {
        CONSOLE_ECHO("Unable to create bot: pfnCreateFakeClient() returned null.\n");
        return NULL;
    }
    g_engfuncs.pfnFreeEntPrivateData(ed);
    return GetClassPtr_CCSBot(VARS(ed));
}
