/* training_gamerules_c2.c - the rules of the training maps, func_grencatch and func_weaponcheck (decompiled from default.xbe; ReGameDLL training_gamerules.cpp) */
#include "gamerules_c2.h"

GLOBAL(void *, CHalfLifeTraining_vtbl[]);                /* 352268 */
GLOBAL(void *, CVoiceGameMgr_vtbl[]);                    /* 343220 */
GLOBAL(void *, CBaseGrenCatch_vtbl[]);                   /* 352480 */
GLOBAL(void *, CFuncWeaponCheck_vtbl[]);                 /* 352380 */
GLOBAL(TYPEDESCRIPTION, CBaseGrenCatch_m_SaveData[5]);   /* 37F7D8 */
GLOBAL(TYPEDESCRIPTION, CFuncWeaponCheck_m_SaveData[6]); /* 37F828 */
enum { STATUSICON_SHOW_ = 1, STATUSICON_FLASH_, SIGNAL_BUY_ = 1, FL_WORLDBRUSH = 1 << 25, GRENADETYPE_NONE = 0, GRENADETYPE_SMOKE, GRENADETYPE_FLASH, MAX_ITEM_COUNTS = 32 };
enum { HIDEHUD_WEAPONS_ = 1, HIDEHUD_HEALTH_ = 8, HIDEHUD_TIMER_ = 0x10, HIDEHUD_MONEY_ = 0x20 };
char *strstr(const char *, const char *);
int FClassnameIs(entvars_t *pev, const char *name);
void CBasePlayer_SetProgressBarTime(CBasePlayer *self, int time);
int CBasePlayer_HasNamedPlayerItem(CBasePlayer *self, const char *pszItemName);
int CBasePlayer_GetAmmoIndex(const char *psz);
void CBasePlayer_SetPlayerModel(CBasePlayer *self);
BOOL CBaseEntity_Intersects(CBaseEntity *self, CBaseEntity *pOther);

/* 157940: CHalfLifeTraining_CHalfLifeTraining */
CHalfLifeMultiplay *CHalfLifeTraining_CHalfLifeTraining(CHalfLifeMultiplay *selfp)
{
    CHalfLifeTraining *self = (CHalfLifeTraining *)selfp;
    CHalfLifeMultiplay_CHalfLifeMultiplay(selfp);
    self->vtbl = CHalfLifeTraining_vtbl;
    if (!g_fClientSide) g_engfuncs.pfnPrecacheModel("models/w_weaponbox.mdl");
    return selfp;
}

/* 1579A0: CHalfLifeMultiplay_DestroyVoiceGameMgr (destroys the member again when the constructor fails) */
void CHalfLifeMultiplay_DestroyVoiceGameMgr(void *self) { ((void ***)self)[2] = CVoiceGameMgr_vtbl; }

/* 1579B0: CHalfLifeTraining_HostageDied (the map starts again in three seconds) */
void CHalfLifeTraining_HostageDied(void)
{
    if (!gpGlobals || gpGlobals->maxClients < 1) return;   /* UTIL_PlayerByIndex(1) */
    edict_t *ed = g_engfuncs.pfnPEntityOfEntIndex(1);
    if (!ed || EDICT_FREE(ed)) return;
    CBaseEntity *pPlayer = CBaseEntity_InstanceEdict(ed);
    if (pPlayer) pPlayer->pev->radsuit_finished = gpGlobals->time + 3.0;
}

/* 157A00: CHalfLifeTraining_GetPlayerSpawnSpot */
edict_t *CHalfLifeTraining_GetPlayerSpawnSpot(void *self, CBasePlayer *pPlayer)
{
    CBaseEntity *pSpot = UTIL_FindEntityByClassname(NULL, "info_player_start");
    if (!pSpot || FNullEnt(ENT(pSpot->pev))) {
        g_engfuncs.pfnAlertMessage(AT_ERROR, "PutClientInServer: no info_player_start on level");
        return g_engfuncs.pfnPEntityOfEntIndex(0);
    }
    entvars_t *pev = pPlayer->pev;
    float z = (xreal)pSpot->pev->origin[2] + 1;
    pev->origin[0] = pSpot->pev->origin[0];
    pev->origin[1] = pSpot->pev->origin[1];
    pev->origin[2] = z;
    SetVec(pev->v_angle, g_vecZero);
    SetVec(pev->velocity, g_vecZero);
    SetVec(pev->angles, pSpot->pev->angles);
    SetVec(pev->punchangle, g_vecZero);
    pev->fixangle = 1;
    return ENT(pSpot->pev);
}

static void BuyzoneIcon(CBasePlayer *pPlayer, int status)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(pPlayer->pev));
    WRITE_BYTE(status);
    WRITE_STRING("buyzone");
    WRITE_BYTE(0);
    WRITE_BYTE(160);
    WRITE_BYTE(0);
    MESSAGE_END();
}

/* 157B50: CHalfLifeTraining_PlayerThink */
void CHalfLifeTraining_PlayerThink(CHalfLifeTraining *self, CBasePlayer *pPlayer)
{
    if (pPlayer->pev->radsuit_finished != 0 && pPlayer->pev->radsuit_finished < gpGlobals->time) g_engfuncs.pfnServerCommand("reload\n");
    /* the money and the defuse kit are kept over a level change in fields that the engine saves */
    if (!pPlayer->m_iAccount && pPlayer->pev->scale != 0) pPlayer->m_iAccount = pPlayer->pev->scale;
    if (pPlayer->m_iTeam == UNASSIGNED) {
        CBasePlayer_SetProgressBarTime(pPlayer, 0);
        pPlayer->m_bHasDefuser = pPlayer->pev->ideal_yaw != 0;
    }
    self->m_iHostagesRescued = 0;
    self->m_iRoundTimeSecs = gpGlobals->time + 1.0;
    self->m_bFreezePeriod = FALSE;
    g_fGameOver = FALSE;
    pPlayer->m_iTeam = CT;
    pPlayer->m_bCanShoot = TRUE;
    pPlayer->m_fLastMovement = gpGlobals->time;
    if (pPlayer->m_pActiveItem) pPlayer->m_iHideHUD &= ~HIDEHUD_WEAPONS_;
    else pPlayer->m_iHideHUD |= HIDEHUD_WEAPONS_;
    if (CBasePlayer_HasNamedPlayerItem(pPlayer, "weapon_c4")) {
        if (pPlayer->m_rgAmmo[CBasePlayer_GetAmmoIndex("C4")] <= 0) {
            CBasePlayerItem *pWeapon = pPlayer->m_pActiveItem;
            pPlayer->m_bHasC4 = FALSE;
            if (FClassnameIs(pWeapon->pev, "weapon_c4")) {
                pPlayer->pev->weapons &= ~(1 << pWeapon->m_iId);
                V_CBaseEntity_RemovePlayerItem(pPlayer, pWeapon);
                V_CBasePlayerItem_Drop(pWeapon);
            }
        } else
            pPlayer->m_bHasC4 = TRUE;
    }
    if (!pPlayer->m_bVGUIMenus && self->fVGUIMenus) pPlayer->m_bVGUIMenus = self->fVGUIMenus;
    for (CGrenade *pBomb = NULL; (pBomb = (CGrenade *)UTIL_FindEntityByClassname((CBaseEntity *)pBomb, "grenade"));)
        if (pBomb->m_pentCurBombTarget) {
            pBomb->m_bStartDefuse = TRUE;
            break;
        }
    if (pPlayer->m_signals.m_flState & SIGNAL_BUY_) {
        if (!self->fInBuyArea) {
            self->FillAccountTime = 1;
            if (!self->fVisitedBuyArea) BuyzoneIcon(pPlayer, STATUSICON_FLASH_);
        }
        self->fInBuyArea = TRUE;
        if (pPlayer->m_iAccount < 16000 && self->FillAccountTime == 0) self->FillAccountTime = gpGlobals->time + 5.0;
        if (self->FillAccountTime != 0 && gpGlobals->time > self->FillAccountTime) {
            if (!self->fVisitedBuyArea) {
                MESSAGE_BEGIN(MSG_ONE, gmsgBlinkAcct, NULL, ENT(pPlayer->pev));
                WRITE_BYTE(3);
                MESSAGE_END();
                BuyzoneIcon(pPlayer, STATUSICON_SHOW_);
                self->fVisitedBuyArea = TRUE;
            }
            CBasePlayer_AddAccount(pPlayer, 16000 - pPlayer->m_iAccount, TRUE);
            self->FillAccountTime = 0;
        }
    } else if (self->fInBuyArea && self->fVisitedBuyArea)
        self->fInBuyArea = FALSE;
    pPlayer->pev->scale = pPlayer->m_iAccount;
    pPlayer->pev->ideal_yaw = pPlayer->m_bHasDefuser;
}

/* 157F30: CHalfLifeTraining_PlayerSpawn */
void CHalfLifeTraining_PlayerSpawn(CHalfLifeTraining *self, CBasePlayer *pPlayer)
{
    if (pPlayer->m_bNotKilled) return;
    self->fInBuyArea = TRUE;
    self->fVisitedBuyArea = FALSE;
    self->FillAccountTime = 0;
    pPlayer->m_bNotKilled = TRUE;
    pPlayer->m_iTeam = CT;
    pPlayer->m_iJoiningState = 0;   /* JOINED */
    pPlayer->pev->body = 0;
    pPlayer->m_iModelName = MODEL_URBAN;
    self->fVGUIMenus = pPlayer->m_bVGUIMenus;
    if (!g_fClientSide) g_engfuncs.pfnSetModel(ENT(pPlayer->pev), "models/player.mdl");
    for (CBaseEntity *pWeaponEntity = NULL; (pWeaponEntity = UTIL_FindEntityByClassname(pWeaponEntity, "game_player_equip"));) V_CBaseEntity_Touch(pWeaponEntity, pPlayer);
    CBasePlayer_SetPlayerModel(pPlayer);
    V_CBaseEntity_Spawn(pPlayer);
    pPlayer->m_iHideHUD |= HIDEHUD_WEAPONS_ | HIDEHUD_HEALTH_ | HIDEHUD_TIMER_ | HIDEHUD_MONEY_;
}

/* 158020: CHalfLifeTraining_ItemShouldRespawn */
int CHalfLifeTraining_ItemShouldRespawn(void *self, CBaseEntity *pItem) { return 6; }   /* GR_ITEM_RESPAWN_NO */

/* 158030: CHalfLifeTraining_PlayerKilled */
void CHalfLifeTraining_PlayerKilled(void *self, CBasePlayer *pVictim, entvars_t *pKiller, entvars_t *pInflictor)
{
    g_engfuncs.pfnSetView(ENT(pVictim->pev), ENT(pVictim->pev));
    FireTargets("game_playerdie", pVictim, pVictim, USE_TOGGLE, 0);
}

/* the C4 that just exploded or was defused */
static CGrenade *FindFinishedBomb(void)
{
    CGrenade *pBomb = NULL;
    while ((pBomb = (CGrenade *)UTIL_FindEntityByClassname((CBaseEntity *)pBomb, "grenade")))
        if (pBomb->m_bIsC4 && pBomb->m_bJustBlew) break;
    return pBomb;
}

static void FireBombTarget(CGrenade *pBomb, string_t target)
{
    CBaseEntity *pCaller = CBaseEntity_InstanceEdict(pBomb->pev->owner), *pActivator = CBaseEntity_InstanceEdict(pBomb->pev->owner);
    FireTargets(STRING(target), pActivator, pCaller, USE_TOGGLE, 0);
}

/* 158060: CHalfLifeTraining_CheckWinConditions */
void CHalfLifeTraining_CheckWinConditions(CHalfLifeTraining *self)
{
    if (self->m_bBombDefused) {
        CGrenade *pBomb = FindFinishedBomb();
        if (pBomb) {
            pBomb->m_bJustBlew = FALSE;
            self->m_bBombDefused = FALSE;
            FireBombTarget(pBomb, pBomb->pev->target);
        }
    } else if (self->m_bTargetBombed) {
        CGrenade *pBomb = FindFinishedBomb();
        if (pBomb && pBomb->pev->noise1) {
            pBomb->m_bJustBlew = FALSE;
            self->m_bTargetBombed = FALSE;
            FireBombTarget(pBomb, pBomb->pev->noise1);
        }
    }
    /* a hostage that was rescued fires the target of the rescue area, once */
    CBaseEntity *pHostage = CBaseEntity_InstanceEdict(g_engfuncs.pfnFindEntityByString(NULL, "classname", "hostage_entity"));
    while (pHostage && (pHostage->pev->deadflag != DEAD_RESPAWNABLE || pHostage->pev->noise1)) pHostage = UTIL_FindEntityByClassname(pHostage, "hostage_entity");
    if (!pHostage) return;
    float mins[3] = { -16, -16, 0 }, maxs[3] = { 16, 16, 72 };
    g_engfuncs.pfnSetSize(ENT(pHostage->pev), mins, maxs);
    /* the original has a loop over the areas that tests Intersects, but it always ends at the first area */
    CBaseEntity *pRescueArea = CBaseEntity_InstanceEdict(g_engfuncs.pfnFindEntityByString(NULL, "classname", "func_hostage_rescue"));
    if (pRescueArea) {
        pHostage->pev->noise1 = 1;
        FireTargets(STRING(pRescueArea->pev->target), NULL, NULL, USE_TOGGLE, 0);
    }
}

/* 158400: CBaseGrenCatch_Save */
int CBaseGrenCatch_Save(CBaseGrenCatch *self, CSave *save)
{
    if (!CSave_WriteFields(save, "ENTVARS", self->pev, gEntvarsDescription, 87) || !CSave_WriteFields(save, "BASE", self, CBaseEntity_m_SaveData, 5)) return FALSE;
    return CSave_WriteFields(save, "CBaseGrenCatch", self, CBaseGrenCatch_m_SaveData, 5);
}

/* 158460: CBaseGrenCatch_Restore */
int CBaseGrenCatch_Restore(CBaseGrenCatch *self, CRestore *restore)
{
    return CBaseEntity_Restore(self, restore) ? CRestore_ReadFields(restore, "CBaseGrenCatch", self, CBaseGrenCatch_m_SaveData, 5) : FALSE;
}

/* 158490: func_grencatch */
void func_grencatch(entvars_t *pev) { GetClassPtr_CBaseGrenCatch(pev); }

/* 1584A0: CBaseGrenCatch_Spawn */
void CBaseGrenCatch_Spawn(CBaseGrenCatch *self)
{
    entvars_t *pev = self->pev;
    pev->solid = SOLID_TRIGGER;
    pev->flags |= FL_WORLDBRUSH;
    pev->effects |= EF_NODRAW;
    if (!g_fClientSide) g_engfuncs.pfnSetModel(ENT(pev), STRING(pev->model));
    pev->nextthink = gpGlobals->time + 0.1;
}

/* 158510: CBaseGrenCatch_Touch */
void CBaseGrenCatch_Touch(CBaseGrenCatch *self, CBaseEntity *pOther)
{
    if (pOther && strstr(STRING(pOther->pev->model), "flash")) self->m_fFlashTouched = TRUE;
}

static CBaseEntity *FindEntityByTargetname(CBaseEntity *pStart, string_t name)
{
    const char *target = STRING(name);
    edict_t *ed = g_engfuncs.pfnFindEntityByString(pStart ? ENT(pStart->pev) : NULL, "targetname", target);
    return FNullEnt(ed) ? NULL : PRIVATE_(ed);
}

/* 158550: CBaseGrenCatch_Think (switches entities off as long as a smoke grenade lies in the area, or fires a target when a flashbang came in) */
void CBaseGrenCatch_Think(CBaseGrenCatch *self)
{
    int bSmokeTouchingLastFrame = self->m_fSmokeTouching;
    self->m_fSmokeTouching = FALSE;
    for (CBaseEntity *pGrenade = NULL; (pGrenade = UTIL_FindEntityByClassname(pGrenade, "grenade"));) {
        float vMaxs[3], vMins[3], mins[3] = { -8, -8, 0 }, maxs[3] = { 8, 8, 0 };
        SetVec(vMaxs, pGrenade->pev->maxs);
        SetVec(vMins, pGrenade->pev->mins);
        g_engfuncs.pfnSetSize(ENT(pGrenade->pev), mins, maxs);
        if (CBaseEntity_Intersects(pGrenade, (CBaseEntity *)self) && strstr(STRING(pGrenade->pev->model), "smoke")) {
            const float *v = pGrenade->pev->velocity;
            if (sqrt((xreal)v[0] * v[0] + (xreal)v[1] * v[1] + (xreal)v[2] * v[2]) == 0) self->m_fSmokeTouching = TRUE;
        }
        SetVec(pGrenade->pev->maxs, vMaxs);
        SetVec(pGrenade->pev->mins, vMins);
    }
    if ((self->m_NeedGrenadeType == GRENADETYPE_SMOKE && self->m_fSmokeTouching && !bSmokeTouchingLastFrame) || (self->m_NeedGrenadeType == GRENADETYPE_FLASH && self->m_fFlashTouched)) {
        FireTargets(STRING(self->sTriggerOnGrenade), self, self, USE_TOGGLE, 0);
        if (self->m_NeedGrenadeType == GRENADETYPE_SMOKE)
            for (CBaseEntity *pDisable = NULL; (pDisable = FindEntityByTargetname(pDisable, self->sDisableOnGrenade));) {
                pDisable->pev->team = pDisable->pev->solid;   /* remembered here */
                pDisable->pev->solid = SOLID_NOT;
            }
        else if (self->m_NeedGrenadeType == GRENADETYPE_FLASH) self->pev->flags |= FL_KILLME;
    }
    if (bSmokeTouchingLastFrame && !self->m_fSmokeTouching)
        for (CBaseEntity *pEnable = NULL; (pEnable = FindEntityByTargetname(pEnable, self->sDisableOnGrenade));) {
            pEnable->pev->solid = pEnable->pev->team;
            pEnable->pev->team = 0;
            if (!g_fClientSide) g_engfuncs.pfnSetOrigin(ENT(pEnable->pev), pEnable->pev->origin);
        }
    self->pev->nextthink = gpGlobals->time + 0.1;
}

/* 158880: CBaseGrenCatch_KeyValue (the first two keys end up not handled, as the second test is no "else"; harmless) */
void CBaseGrenCatch_KeyValue(CBaseGrenCatch *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "triggerongrenade")) {
        self->sTriggerOnGrenade = g_engfuncs.pfnAllocString(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else if (FStrEq(pkvd->szKeyName, "disableongrenade")) {
        self->sDisableOnGrenade = g_engfuncs.pfnAllocString(pkvd->szValue);
        pkvd->fHandled = TRUE;
    }
    if (FStrEq(pkvd->szKeyName, "grenadetype")) {
        if (FStrEq(pkvd->szValue, "smoke")) self->m_NeedGrenadeType = GRENADETYPE_SMOKE;
        else if (FStrEq(pkvd->szValue, "flash")) self->m_NeedGrenadeType = GRENADETYPE_FLASH;
        pkvd->fHandled = TRUE;
    } else
        pkvd->fHandled = FALSE;   /* CBaseEntity::KeyValue */
}

/* 158960: CFuncWeaponCheck_Spawn */
void CFuncWeaponCheck_Spawn(CFuncWeaponCheck *self)
{
    entvars_t *pev = self->pev;
    pev->dmgtime = 0;   /* the time of the next message about missing items */
    pev->solid = SOLID_TRIGGER;
    pev->flags |= FL_WORLDBRUSH;
    pev->effects |= EF_NODRAW;
    if (!g_fClientSide) g_engfuncs.pfnSetModel(ENT(pev), STRING(pev->model));
}

/* 1589C0: CFuncWeaponCheck_Save */
int CFuncWeaponCheck_Save(CFuncWeaponCheck *self, CSave *save)
{
    if (!CSave_WriteFields(save, "ENTVARS", self->pev, gEntvarsDescription, 87) || !CSave_WriteFields(save, "BASE", self, CBaseEntity_m_SaveData, 5)) return FALSE;
    return CSave_WriteFields(save, "CFuncWeaponCheck", self, CFuncWeaponCheck_m_SaveData, 6);
}

/* 158A20: CFuncWeaponCheck_Restore */
int CFuncWeaponCheck_Restore(CFuncWeaponCheck *self, CRestore *restore)
{
    return CBaseEntity_Restore(self, restore) ? CRestore_ReadFields(restore, "CFuncWeaponCheck", self, CFuncWeaponCheck_m_SaveData, 6) : FALSE;
}

/* 158A50: func_weaponcheck */
void func_weaponcheck(entvars_t *pev) { GetClassPtr_CFuncWeaponCheck(pev); }

/* 158A60: CFuncWeaponCheck_Touch */
void CFuncWeaponCheck_Touch(CFuncWeaponCheck *self, CBaseEntity *pOther)
{
    if (!UTIL_IsMasterTriggered(self->sMaster, pOther) || !pOther || !V_CBaseEntity_IsPlayer(pOther)) return;
    for (int i = 0; i < self->iItemCount; i++) {
        const char *item = STRING(self->sItemName[i]);
        if (self->iAnyWeapon) {   /* any of the items will do */
            if (CBasePlayer_HasNamedPlayerItem((CBasePlayer *)pOther, item)) break;
        } else if (!CBasePlayer_HasNamedPlayerItem((CBasePlayer *)pOther, item)) {
            entvars_t *pev = self->pev;
            if (pev->dmgtime < gpGlobals->time && pev->speed > -1) {
                FireTargets(STRING(self->sTriggerNoItems), pOther, pOther, USE_TOGGLE, 0);
                pev->dmgtime = (xreal)pev->speed + gpGlobals->time;
                if (pev->speed == 0) pev->speed = -1;   /* only once */
            }
            return;
        }
    }
    FireTargets(STRING(self->sTriggerWithItems), pOther, pOther, USE_TOGGLE, 0);
    CBaseEntity_SUB_Remove(self);
}

/* 158BC0: CFuncWeaponCheck_KeyValue */
void CFuncWeaponCheck_KeyValue(CFuncWeaponCheck *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "trigger_items")) self->sTriggerWithItems = g_engfuncs.pfnAllocString(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "trigger_noitems")) self->sTriggerNoItems = g_engfuncs.pfnAllocString(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "trigger_noitems_delay")) self->pev->speed = atof(pkvd->szValue);
    else if (strstr(pkvd->szKeyName, "item")) {
        if (self->iItemCount < MAX_ITEM_COUNTS) {
            self->sItemName[self->iItemCount] = g_engfuncs.pfnAllocString(pkvd->szValue);
            self->iItemCount++;
        }
    } else if (FStrEq(pkvd->szKeyName, "master")) self->sMaster = g_engfuncs.pfnAllocString(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "any_weapon")) self->iAnyWeapon = atol(pkvd->szValue);
    else {
        pkvd->fHandled = FALSE;   /* CBaseEntity::KeyValue */
        return;
    }
    pkvd->fHandled = TRUE;
}

/* 158D30: GetClassPtr_CBaseGrenCatch */
CBaseGrenCatch *GetClassPtr_CBaseGrenCatch(entvars_t *pev) { return GetClassPtr(pev, 0xA4, CBaseGrenCatch_vtbl); }

/* 158D80: GetClassPtr_CFuncWeaponCheck */
CFuncWeaponCheck *GetClassPtr_CFuncWeaponCheck(entvars_t *pev) { return GetClassPtr(pev, 0x128, CFuncWeaponCheck_vtbl); }
