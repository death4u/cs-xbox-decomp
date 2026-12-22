/* player_spawn_c2.c - CBasePlayer: spawn points, saving, scoreboard attributes, item selection (decompiled from default.xbe;
 * ReGameDLL player.cpp) */
#include "player_c2.h"

GLOBAL(CBaseEntity *, g_pLastSpawn);             /* 527888 */
GLOBAL(CBaseEntity *, g_pLastCTSpawn);           /* 52788C */
GLOBAL(CBaseEntity *, g_pLastTerroristSpawn);    /* 527A98 */
GLOBAL(int, WorldGraph_fGraphPresent);           /* 5425E4 */
GLOBAL(int, WorldGraph_fGraphPointersSet);       /* 5425E8 */
GLOBAL(int, gInitHUD);                           /* 37BAD0 */
GLOBAL(TYPEDESCRIPTION, CBasePlayer_m_playerSaveData[40]);   /* 37BAD8 */
GLOBAL(TYPEDESCRIPTION, CBaseToggle_m_SaveData[19]);         /* 37EB58 */
GLOBAL(cvar_c2_t, cv_mp_startmoney);             /* 37D650 */

/* 11E9F0: IsSpawnPointValid (pDistance: squared distance of the player in the way) */
int IsSpawnPointValid(float *pDistance, CBaseEntity *pPlayer, CBaseEntity *pSpot)
{
    CBaseEntity *pEntity = NULL;
    if (!V_CBaseEntity_IsTriggered(pSpot, pPlayer)) return FALSE;
    while ((pEntity = UTIL_FindEntityInSphere(pEntity, pSpot->pev->origin, 64, pDistance)) != NULL)
        if (V_CBaseEntity_IsPlayer(pEntity) && pEntity != pPlayer) return FALSE;     /* don't spawn on clients */
    return TRUE;
}

/* 11EA70: FNullEnt_Entity (FNullEnt(CBaseEntity *)) */
int FNullEnt_Entity(CBaseEntity *pEntity) { return !pEntity || FNullEnt(ENT(pEntity->pev)); }

/* finds the next free spawn point of this class after pSpot; if all are taken, the one with the most room.  FALSE: the map
 * has none */
static int SelectSpawnSpot(CBasePlayer *pPlayer, const char *className, CBaseEntity *pSpot, CBaseEntity **ppResult)
{
    CBaseEntity *pBest = NULL;
    float flBestDistance = 0, flDistance;
    pSpot = UTIL_FindEntityByClassname(pSpot, className);
    if (FNullEnt_Entity(pSpot)) pSpot = UTIL_FindEntityByClassname(pSpot, className);     /* skip over the null point */
    CBaseEntity *pFirstSpot = pSpot;
    do {
        if (pSpot) {
            if (IsSpawnPointValid(&flDistance, (CBaseEntity *)pPlayer, pSpot)) {
                const float *origin = pSpot->pev->origin;
                if (origin[0] != 0 || origin[1] != 0 || origin[2] != 0) {
                    *ppResult = pSpot;
                    return TRUE;
                }
            } else if (!pBest || flDistance > flBestDistance) {     /* the original sorts a std::vector */
                pBest = pSpot;
                flBestDistance = flDistance;
            }
        }
        pSpot = UTIL_FindEntityByClassname(pSpot, className);
    } while (pSpot != pFirstSpot);
    if (FNullEnt_Entity(pSpot)) return FALSE;
    *ppResult = pBest;      /* NULL if all of them are at 0 0 0 */
    return TRUE;
}

static CBaseEntity *ChooseSpawnPoint(CBasePlayer *pPlayer)
{
    CBaseEntity *pSpot;
    if (V_CHalfLifeMultiplay_IsCoOp(g_pGameRules)) {
        pSpot = UTIL_FindEntityByClassname(g_pLastSpawn, "info_player_coop");
        if (!FNullEnt_Entity(pSpot)) return pSpot;
        pSpot = UTIL_FindEntityByClassname(g_pLastSpawn, "info_player_start");
        if (!FNullEnt_Entity(pSpot)) return pSpot;
    } else if (V_CHalfLifeMultiplay_IsDeathmatch(g_pGameRules) && pPlayer->m_bIsVIP == TRUE) {
        pSpot = UTIL_FindEntityByClassname(NULL, "info_vip_start");
        if (!FNullEnt_Entity(pSpot)) return pSpot;
        if (SelectSpawnSpot(pPlayer, "info_player_start", g_pLastCTSpawn, &pSpot)) return pSpot;
    } else if (V_CHalfLifeMultiplay_IsDeathmatch(g_pGameRules) && pPlayer->m_iTeam == CT) {
        if (SelectSpawnSpot(pPlayer, "info_player_start", g_pLastCTSpawn, &pSpot)) return pSpot;
    } else if (V_CHalfLifeMultiplay_IsDeathmatch(g_pGameRules) && pPlayer->m_iTeam == TERRORIST) {
        if (SelectSpawnSpot(pPlayer, "info_player_deathmatch", g_pLastTerroristSpawn, &pSpot)) return pSpot;
    }

    /* if startspot is set, (re)spawn there */
    const char *startspot = STRING(gpGlobals->startspot);
    edict_t *pent;
    if (gpGlobals->startspot && *startspot) pent = g_engfuncs.pfnFindEntityByString(NULL, "targetname", startspot);
    else pent = g_engfuncs.pfnFindEntityByString(NULL, "classname", "info_player_deathmatch");
    pSpot = FNullEnt(pent) ? NULL : PRIVATE(pent);
    FNullEnt_Entity(pSpot);
    return pSpot;
}

/* 11EAA0: EntSelectSpawnPoint */
edict_t *EntSelectSpawnPoint(CBasePlayer *pPlayer)
{
    CBaseEntity *pSpot = ChooseSpawnPoint(pPlayer);
    if (FNullEnt_Entity(pSpot)) {
        g_engfuncs.pfnAlertMessage(at_error, "PutClientInServer: no info_player_start on level");
        return g_engfuncs.pfnPEntityOfEntIndex(0);
    }
    if (pPlayer->m_iTeam == TERRORIST) g_pLastTerroristSpawn = pSpot;
    else g_pLastCTSpawn = pSpot;
    return ENT(pSpot->pev);
}

/* 11EFB0: CBasePlayer_SendScoreAttrib (who sees the bomb carrier: teammates and spectators) */
void CBasePlayer_SendScoreAttrib(CBasePlayer *self, CBasePlayer *destination)
{
    int state = self->pev->deadflag != DEAD_NO ? EXTRA_SCORE_DEAD : 0;
    if (self->m_bHasC4 && (destination->m_iTeam == self->m_iTeam || destination->m_iTeam == SPECTATOR)) state |= EXTRA_SCORE_BOMB;
    if (self->m_bIsVIP == TRUE) state |= EXTRA_SCORE_VIP;
    if (!gmsgScoreAttrib) return;
    MESSAGE_BEGIN(MSG_ONE, gmsgScoreAttrib, NULL, ENT(destination->pev));
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(self->pev)));
    WRITE_BYTE(state);
    MESSAGE_END();
}

/* 11FD50: CBasePlayer_SetScoreboardAttributes (destination NULL: to everybody) */
void CBasePlayer_SetScoreboardAttributes(CBasePlayer *self, CBasePlayer *destination)
{
    if (destination) {
        CBasePlayer_SendScoreAttrib(self, destination);
        return;
    }
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBasePlayer *pPlayer = UTIL_PlayerByIndex(i);
        if (pPlayer && !FNullEnt(ENT(pPlayer->pev))) CBasePlayer_SendScoreAttrib(self, pPlayer);
    }
}

/* 11FC70: CBasePlayer_Precache */
void CBasePlayer_Precache(CBasePlayer *self)
{
    if (g_bClientDllCall) return;
    /* in the event that the player JUST spawned, and the level node graph was loaded, fix all of the node graph pointers */
    if (WorldGraph_fGraphPresent && !WorldGraph_fGraphPointersSet) g_engfuncs.pfnAlertMessage(at_console, "**Graph pointers were not set!\n");

    /* SOUNDS / MODELS ARE PRECACHED in ClientPrecache() (game specific) */
    self->m_flgeigerRange = 1000;
    self->m_igeigerRangePrev = 1000;
    self->m_bitsDamageType = 0;
    self->m_bitsHUDDamage = -1;
    self->m_iClientBattery = -1;
    self->m_iTrain = TRAIN_NEW;
    LinkUserMessages();
    self->m_iUpdateTime = 5;      /* won't update for 1/2 a second */
    if (gInitHUD) self->m_fInitHUD = TRUE;
}

/* 11FD00: CBasePlayer_Save */
int CBasePlayer_Save(CBasePlayer *self, CSave *save)
{
    if (g_bClientDllCall || !CBaseMonster_Save(self, save)) return 0;
    return CSave_WriteFields(save, "PLAYER", self, CBasePlayer_m_playerSaveData, 40);
}

static void SetPlayerSize(entvars_t *pev)
{
    static const float hullMin[3] = { -16, -16, -36 }, hullMax[3] = { 16, 16, 36 }, duckMin[3] = { -16, -16, -18 }, duckMax[3] = { 16, 16, 32 };
    if (pev->flags & FL_DUCKING) g_engfuncs.pfnSetSize(ENT(pev), duckMin, duckMax);
    else g_engfuncs.pfnSetSize(ENT(pev), hullMin, hullMax);
}

/* 11FDD0: CBasePlayer_Restore */
int CBasePlayer_Restore(CBasePlayer *self, CRestore *restore)
{
    entvars_t *pev = self->pev;
    if (g_bClientDllCall || !CBaseAnimating_Restore(self, restore) ||
        !CRestore_ReadFields(restore, "CBaseToggle", self, CBaseToggle_m_SaveData, 19)) return 0;     /* CBaseMonster::Restore, inlined */
    int status = CRestore_ReadFields(restore, "PLAYER", self, CBasePlayer_m_playerSaveData, 40);

    SAVERESTOREDATA *pSaveData = gpGlobals->pSaveData;
    if (!pSaveData->fUseLandmark) {      /* landmark isn't present */
        g_engfuncs.pfnAlertMessage(at_console, "No Landmark:%s\n", pSaveData->szLandmarkName);
        edict_t *pentSpawnSpot = EntSelectSpawnPoint(self);
        entvars_t *pevSpot = pentSpawnSpot ? VARS(pentSpawnSpot) : NULL;
        pev->origin[0] = pevSpot->origin[0];
        pev->origin[1] = pevSpot->origin[1];
        pev->origin[2] = pevSpot->origin[2] + 1.0f;
        for (int i = 0; i < 3; i++) pev->angles[i] = pevSpot->angles[i];
    }
    pev->v_angle[2] = 0;      /* clear out roll */
    for (int i = 0; i < 3; i++) pev->angles[i] = pev->v_angle[i];
    pev->fixangle = 1;      /* turn this way immediately */
    self->m_bloodColor = BLOOD_COLOR_RED;
    g_ulModelIndexPlayer = pev->modelindex;
    SetPlayerSize(pev);
    self->m_flDisplayHistory &= ~DHF_FORGET_ON_RESTORE;
    CBasePlayer_SetScoreboardAttributes(self, NULL);
    return status;
}

/* 11FFD0: CBasePlayer_Reset */
void CBasePlayer_Reset(CBasePlayer *self)
{
    self->random_seed = -1;
    self->pev->frags = 0;
    self->m_iDeaths = 0;
    self->m_iAccount = 0;
    CBasePlayer_AddAccount(self, -MAX_ACCOUNT, FALSE);
    self->m_bNotKilled = FALSE;

    edict_t *pent = g_engfuncs.pfnFindEntityByString(NULL, "classname", "func_escapezone");
    if (!FNullEnt(pent) && PRIVATE(pent) && self->m_iTeam == CT) g_engfuncs.pfnAlertMessage(at_console, "This map has an escape zone\n");
    else g_engfuncs.pfnAlertMessage(at_console, "This map DOES NOT have an escape zone\n");

    CheckStartMoney();
    CBasePlayer_AddAccount(self, (int)cv_mp_startmoney.value, TRUE);
    MESSAGE_BEGIN(MSG_ALL, gmsgScoreInfo, NULL, NULL);
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(self->pev)));
    WRITE_SHORT(0);
    WRITE_SHORT(0);
    WRITE_SHORT(0);
    WRITE_SHORT(self->m_iTeam);
    MESSAGE_END();
}

/* 1200F0: CBasePlayer_SelectItem */
void CBasePlayer_SelectItem(CBasePlayer *self, const char *pstr)
{
    CBasePlayerItem *pItem = NULL;
    if (g_bClientDllCall || !pstr) return;
    for (int i = 0; i < 6 && !pItem; i++)
        for (pItem = self->m_rgpPlayerItems[i]; pItem && !FStrEq(STRING(pItem->pev->classname), pstr); ) pItem = pItem->m_pNext;
    if (!pItem || pItem == self->m_pActiveItem) return;

    CBasePlayer_ResetAutoaim(self);
    if (self->m_pActiveItem) V_CBasePlayerItem_Holster(self->m_pActiveItem, 0);
    self->m_pLastItem = self->m_pActiveItem;
    self->m_pActiveItem = pItem;
    V_CBasePlayerItem_Deploy(self->m_pActiveItem);
    V_CBasePlayerItem_UpdateItemInfo(self->m_pActiveItem);
    V_CBasePlayer_ResetMaxSpeed(self);
}

/* 120210: CBasePlayer_SelectLastItem */
void CBasePlayer_SelectLastItem(CBasePlayer *self)
{
    if (g_bClientDllCall) {
        ClientSide_SelectLastItem(self);
        return;
    }
    if (!self->m_pLastItem || (self->m_pActiveItem && !V_CBasePlayerItem_CanHolster(self->m_pActiveItem))) return;
    CBasePlayer_ResetAutoaim(self);
    if (self->m_pActiveItem) V_CBasePlayerItem_Holster(self->m_pActiveItem, 0);
    CBasePlayerItem *pTemp = self->m_pActiveItem;
    self->m_pActiveItem = self->m_pLastItem;
    self->m_pLastItem = pTemp;
    V_CBasePlayerItem_Deploy(self->m_pActiveItem);
    V_CBasePlayerItem_UpdateItemInfo(self->m_pActiveItem);
    V_CBasePlayer_ResetMaxSpeed(self);
}

/* 1202A0: CBasePlayer_HasWeapons */
int CBasePlayer_HasWeapons(CBasePlayer *self)
{
    if (g_bClientDllCall) return FALSE;
    for (int i = 0; i < 6; i++)
        if (self->m_rgpPlayerItems[i]) return TRUE;
    return FALSE;
}

/* 1202D0: CBasePlayer_TeamID */
const char *CBasePlayer_TeamID(CBasePlayer *self)
{
    if (g_bClientDllCall || !self->pev) return "";      /* not fully connected yet */
    return self->m_szTeamName;
}

/* 120A90: CBasePlayer_ForceClientDllUpdate */
void CBasePlayer_ForceClientDllUpdate(CBasePlayer *self)
{
    if (g_bClientDllCall) return;
    self->m_iClientHealth = -1;
    self->m_iClientBattery = -1;
    self->m_iTrain |= TRAIN_NEW;      /* force new train message */
    self->m_fWeapon = FALSE;          /* force weapon send */
    self->m_fKnownItem = FALSE;       /* force weaponinit messages */
    self->m_fInitHUD = TRUE;          /* force HUD gmsgResetHUD message */
    V_CBasePlayer_UpdateClientData(self);
}

/* 121BB0: CBasePlayer_ItemPostFrame */
void CBasePlayer_ItemPostFrame(CBasePlayer *self)
{
    if (g_bClientDllCall) return;
    if (self->m_pTank.m_pent && ((edict_t *)self->m_pTank.m_pent)->serialnumber == self->m_pTank.m_serialnumber) return;     /* using a gun */
    if (self->m_flNextAttack > 0) return;
    V_CBasePlayer_ImpulseCommands(self);
    if (self->m_pActiveItem) V_CBasePlayerItem_ItemPostFrame(self->m_pActiveItem);
}

/* 121C00: CBasePlayer_AmmoInventory */
int CBasePlayer_AmmoInventory(CBasePlayer *self, int iAmmoIndex) { return g_bClientDllCall || iAmmoIndex == -1 ? -1 : self->m_rgAmmo[iAmmoIndex]; }

/* 121C30: CBasePlayer_GetAmmoIndex */
int CBasePlayer_GetAmmoIndex(const char *psz)
{
    if (g_bClientDllCall || !psz) return -1;
    for (int i = 1; i < 32; i++)
        if (giAmmoNames[i][0] && !stricmp(psz, giAmmoNames[i][0])) return i;
    return -1;
}

/* 121C80: CBasePlayer_SendAmmoUpdate */
void CBasePlayer_SendAmmoUpdate(CBasePlayer *self)
{
    if (g_bClientDllCall) return;
    for (int i = 0; i < 32; i++) {
        if (self->m_rgAmmo[i] == self->m_rgAmmoLast[i]) continue;
        self->m_rgAmmoLast[i] = self->m_rgAmmo[i];
        MESSAGE_BEGIN(MSG_ONE, gmsgAmmoX, NULL, ENT(self->pev));
        WRITE_BYTE(i);
        WRITE_BYTE(self->m_rgAmmo[i] >= 254 ? 254 : self->m_rgAmmo[i] > 0 ? self->m_rgAmmo[i] : 0);
        MESSAGE_END();
    }
}

GLOBAL(int, g_fOnlineGame);                      /* 552084: Xbox Live */
GLOBAL(int, g_fLinkGame);                        /* 552080: system link */
GLOBAL(int, g_iGameMode);                        /* 5259E0: 2, 3 = local game types */
GLOBAL(int, g_GameSession[]);                    /* 554208: network session object of the Xbox build */
void GameSession_SetPlayer(void *self, int userId, CBasePlayer *player);
void GameSession_SendPlayerState(void *self, int userId, int team, int deadflag);
void GameSession_PlayerSpawned(void *self, int userId);

static void VectorZero(float *v) { v[0] = v[1] = v[2] = 0; }

/* 11F040: CBasePlayer_Spawn */
void CBasePlayer_Spawn(CBasePlayer *self)
{
    self->random_seed = -1;
    if (g_bClientDllCall) {
        V_CBasePlayer_ClientSpawn(self);
        return;
    }
    if (!g_fOnlineGame && !g_fLinkGame && g_iGameMode == 2) self->m_iAccount = MAX_ACCOUNT;

    self->m_iGaitsequence = 0;
    self->m_flGaitframe = 0;
    self->m_flGaityaw = 0;
    self->m_flGaitMovement = 0;
    VectorZero(self->m_prevgaitorigin);

    entvars_t *pev = self->pev;
    pev->classname = MAKE_STRING("player");
    pev->health = (self->m_iTeam == CT ? g_pGameRules->m_flCTHealthScale : g_pGameRules->m_flTerroristHealthScale) * 100.0f;
    if (!self->m_bNotKilled) {
        pev->armorvalue = 0;
        self->m_iKevlar = ARMOR_NONE;
    }
    pev->maxspeed = 1000;
    pev->takedamage = 2;      /* DAMAGE_AIM */
    pev->solid = SOLID_SLIDEBOX;
    pev->movetype = MOVETYPE_WALK;
    pev->max_health = pev->health;
    pev->flags &= FL_CUSTOMENTITY;      /* keep proxy and fakeclient flags set by engine */
    pev->flags |= FL_CLIENT;
    pev->air_finished = gpGlobals->time + 12.0f;
    pev->dmg = 2;      /* initial water damage */
    pev->effects = 0;
    pev->deadflag = DEAD_NO;
    pev->dmg_take = 0;
    pev->dmg_save = 0;
    self->m_bitsHUDDamage = -1;
    self->m_bitsDamageType = 0;
    self->m_afPhysicsFlags = 0;
    self->m_fLongJump = FALSE;      /* no longjump module */
    self->m_iClientFOV = 0;
    self->m_pentCurBombTarget = NULL;
    pev->gamestate = CBasePlayer_HasShield(self) ? 0 : HITGROUP_SHIELD_DISABLED;
    pev->fuser1 = 0;
    pev->friction = 1;
    pev->gravity = 1;
    g_engfuncs.pfnSetPhysicsKeyValue(ENT(pev), "slj", "0");
    g_engfuncs.pfnSetPhysicsKeyValue(ENT(pev), "hl", "1");

    self->m_hintMessageQueue.m_count = 0;
    self->m_hintMessageQueue.m_head = 0;
    self->m_hintMessageQueue.m_tail = 1;
    self->m_hintMessageQueue.m_flNextMessageTime = 0;
    for (int i = 0; i < 8; i++) self->m_hintMessageQueue.m_messages[i] = NULL;
    self->m_flDisplayHistory &= ~DHF_FORGET_ON_SPAWN;

    self->m_flVelocityModifier = 1;
    self->m_iLastZoom = 90;
    self->m_flLastTalk = 0;
    self->m_flIdleCheckTime = 0;
    self->m_flRadioTime = 0;
    self->m_iRadioMessages = 60;
    self->m_bHasC4 = FALSE;
    self->m_bKilledByBomb = FALSE;
    self->m_bKilledByGrenade = FALSE;
    self->m_tmHandleSignals = 0;
    self->m_fCamSwitch = 0;
    self->m_iChaseTarget = 1;
    self->m_bEscaped = FALSE;
    self->m_tmNextRadarUpdate = gpGlobals->time;
    VectorZero(self->m_vLastOrigin);
    self->m_iCurrentKickVote = 0;
    self->m_flNextVoteTime = 0;
    self->m_bJustKilledTeammate = FALSE;
    g_engfuncs.pfnSetView(ENT(pev), ENT(pev));
    self->m_hObserverTarget.m_pent = NULL;
    self->m_hObserverTarget.m_serialnumber = 0;
    pev->iuser1 = pev->iuser2 = pev->iuser3 = 0;
    self->m_flLastFired = -15;
    self->m_bHeadshotKilled = FALSE;
    self->m_bShieldDrawn = FALSE;
    self->m_flRadioFloodTime = 0;

    if (self->m_iObserverC4State) {
        self->m_iObserverC4State = 0;
        MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(pev));
        WRITE_BYTE(STATUSICON_HIDE);
        WRITE_STRING("c4");
        MESSAGE_END();
    }
    if (self->m_bObserverHasDefuser) {
        self->m_bObserverHasDefuser = FALSE;
        MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(pev));
        WRITE_BYTE(STATUSICON_HIDE);
        WRITE_STRING("defuser");
        MESSAGE_END();
    }
    self->m_bCanShoot = !V_CHalfLifeMultiplay_IsFreezePeriod(g_pGameRules);
    self->m_iNumSpawns++;
    self->m_SbarString0[0] = '\0';
    self->m_SbarString1[0] = '\0';
    for (int i = 0; i < 20; i++) VectorZero(self->m_vRecentPath[i]);

    if (self->m_pActiveItem && !pev->viewmodel) {      /* back from the scope */
        switch (((CBasePlayerItem *)self->m_pActiveItem)->m_iId) {
        case WEAPON_AWP: pev->viewmodel = MAKE_STRING("models/v_awp.mdl"); break;
        case WEAPON_G3SG1: pev->viewmodel = MAKE_STRING("models/v_g3sg1.mdl"); break;
        case WEAPON_SCOUT: pev->viewmodel = MAKE_STRING("models/v_scout.mdl"); break;
        case WEAPON_SG550: pev->viewmodel = MAKE_STRING("models/v_sg550.mdl"); break;
        }
    }
    self->m_iFOV = 90;      /* init field of view */
    self->m_flNextDecalTime = 0;      /* let this player decal as soon as he spawns */
    self->m_flTimeStepSound = 0;
    self->m_iStepLeft = 0;
    self->m_flgeigerDelay = gpGlobals->time + 2.0;      /* wait a few seconds until user-defined message registrations are recieved */
    self->m_flFieldOfView = 0.5f;      /* some monsters use this to determine whether or not the player is looking at them */
    self->m_bloodColor = BLOOD_COLOR_RED;
    self->m_flNextAttack = 0;
    V_CBaseEntity_StartSneaking(self);
    self->m_iFlashBattery = 99;
    self->m_flFlashLightTime = 1;      /* force first message */
    pev->body = self->m_bHasDefuser == TRUE ? 1 : 0;
    if (self->m_bMissionBriefing == TRUE) {
        ResetMenu(self);
        self->m_bMissionBriefing = FALSE;
    }
    self->m_flFallVelocity = 0;      /* dont let uninitialized value here hurt the player */
    V_CHalfLifeMultiplay_GetPlayerSpawnSpot(g_pGameRules, self);

    if (!g_bClientDllCall) g_engfuncs.pfnSetModel(ENT(pev), "models/player.mdl");
    g_ulModelIndexPlayer = pev->modelindex;
    pev->sequence = CBaseAnimating_LookupActivity(self, ACT_IDLE);
    SetPlayerSize(pev);
    pev->view_ofs[0] = 0;
    pev->view_ofs[1] = 0;
    pev->view_ofs[2] = 17;
    V_CBaseEntity_Precache(self);
    self->m_HackedGunPos[0] = 0;
    self->m_HackedGunPos[1] = 32;
    self->m_HackedGunPos[2] = 0;
    if (self->m_iPlayerSound == -1) g_engfuncs.pfnAlertMessage(at_console, "Couldn't alloc player sound slot!\n");
    self->m_fNoPlayerSound = FALSE;      /* normal sound behavior */
    self->m_pLastItem = NULL;
    self->m_fWeapon = FALSE;
    self->m_pClientActiveItem = NULL;
    self->m_iClientBattery = -1;
    self->m_fInitHUD = TRUE;
    self->m_iHideHUD &= ~(HIDEHUD_WEAPONS | HIDEHUD_HEALTH | HIDEHUD_TIMER | HIDEHUD_MONEY);
    if (!self->m_bNotKilled) {
        self->m_iClientHideHUD = -1;      /* force this to be recalculated */
        for (int i = 0; i < 32; i++) self->m_rgAmmo[i] = 0;
        self->m_bHasPrimary = FALSE;
        self->m_bHasNightVision = FALSE;
    } else for (int i = 0; i < 32; i++) self->m_rgAmmoLast[i] = -1;

    MESSAGE_BEGIN(MSG_ONE, gmsgNVGToggle, NULL, ENT(pev));
    WRITE_BYTE(0);
    MESSAGE_END();
    self->m_bNightVisionOn = FALSE;
    self->m_lastx = self->m_lasty = 0;
    V_CHalfLifeMultiplay_PlayerSpawn(g_pGameRules, self);
    self->m_bNotKilled = TRUE;
    self->m_bIsDefusing = FALSE;
    V_CBasePlayer_ResetMaxSpeed(self);
    if (!g_bClientDllCall) g_engfuncs.pfnSetOrigin(ENT(pev), pev->origin);
    if (self->m_bIsVIP == TRUE) {
        self->m_iKevlar = ARMOR_VESTHELM;
        pev->armorvalue = 200;
        CBasePlayer_HintMessage(self, "#Hint_you_are_the_vip", TRUE);
    }
    CBasePlayer_SetScoreboardAttributes(self, NULL);
    CBasePlayer_BroadcastTeamAndScore(self);

    if (self->m_bHasChangedName) {      /* a name change waits for the next spawn */
        char *infobuffer = g_engfuncs.pfnGetInfoKeyBuffer(ENT(pev));
        if (!FStrEq(self->m_szNewName, g_engfuncs.pfnInfoKeyValue(infobuffer, "name")))
            g_engfuncs.pfnSetClientKeyValue(g_engfuncs.pfnIndexOfEdict(ENT(pev)), infobuffer, "name", self->m_szNewName);
        self->m_bHasChangedName = FALSE;
        self->m_szNewName[0] = '\0';
    }
    int userId = g_engfuncs.pfnGetPlayerUserId(ENT(pev));
    GameSession_SetPlayer(g_GameSession, userId, self);
    GameSession_SendPlayerState(g_GameSession, userId, self->m_iTeam, pev->deadflag);
    GameSession_PlayerSpawned(g_GameSession, userId);

    static const float black[3] = { 0, 0, 0 };
    ScreenFade fade;
    UTIL_ScreenFadeBuild(&fade, black, 0.001f, 0, 0, 0);
    UTIL_ScreenFadeWrite(&fade, self);
    CBasePlayer_SyncRoundTimer(self, 2);
}
