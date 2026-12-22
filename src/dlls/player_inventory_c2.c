/* player_inventory_c2.c - CBasePlayer: impulses, map zones, adding and removing weapons and ammo (decompiled from default.xbe;
 * ReGameDLL player.cpp) */
#include "player_c2.h"

GLOBAL(int, gmsgLogo);                           /* 5529AC */
GLOBAL(float, g_flWeaponCheat);                  /* 5425DC: sv_cheats */
GLOBAL(int, g_fGruntOMatic);                     /* 552974 */
GLOBAL(CGlobalState, gGlobalState);              /* 562318 */
GLOBAL(cvar_c2_t, cv_cl_exportprecaches);        /* 37A5C8 */
GLOBAL(int, g_ExportPrecacheList[]);             /* 553E78 */

/* 120720: CBasePlayer_GiveNamedItem */
void CBasePlayer_GiveNamedItem(CBasePlayer *self, const char *pszName)
{
    edict_t *pent = g_engfuncs.pfnCreateNamedEntity(MAKE_STRING(pszName));
    if (FNullEnt(pent)) {
        g_engfuncs.pfnAlertMessage(at_console, "NULL Ent in GiveNamedItem!\n");
        return;
    }
    for (int i = 0; i < 3; i++) pent->v.origin[i] = self->pev->origin[i];
    pent->v.spawnflags |= SF_NORESPAWN;
    DispatchSpawn(pent);
    DispatchTouch(pent, ENT(self->pev));
}

/* the line from the eyes along v_forward */
static void TraceFromEyes(entvars_t *pev, float distance, float *start, float *end, TraceResult *trace)
{
    const float *forward = gpGlobals->v_forward;
    for (int i = 0; i < 3; i++) {
        start[i] = (xreal)pev->view_ofs[i] + pev->origin[i];
        end[i] = (xreal)pev->view_ofs[i] + pev->origin[i] + (xreal)forward[i] * distance;
    }
    UTIL_TraceLineIgnoring(start, end, TRUE, ENT(pev), trace);
}

/* 120AE0: CBasePlayer_ImpulseCommands */
void CBasePlayer_ImpulseCommands(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    if (g_bClientDllCall) return;
    CBasePlayer_PlayerUse(self);      /* this checks for holding down +USE */

    int iImpulse = pev->impulse, iOn;
    switch (iImpulse) {
    case 20 ... 52:      /* Xbox: buy menu codes */
        XboxUIServer_BuyItemCode(self, iImpulse);
        break;
    case 53: CBasePlayer_AutoShowBuyMenu(self, TRUE); break;
    case 99:      /* show or hide the logo */
        iOn = !gmsgLogo;
        if (iOn) gmsgLogo = g_engfuncs.pfnRegUserMsg("Logo", 1);
        MESSAGE_BEGIN(MSG_ONE, gmsgLogo, NULL, ENT(pev));
        WRITE_BYTE(iOn);
        MESSAGE_END();
        if (!iOn) gmsgLogo = 0;
        break;
    case 100:
        if (CBasePlayer_FlashlightIsOn(self)) CBasePlayer_FlashlightTurnOff(self);
        else CBasePlayer_FlashlightTurnOn(self);
        break;
    case 201:      /* paint decal */
        if (gpGlobals->time >= self->m_flNextDecalTime) {
            TraceResult trace;
            float start[3], end[3];
            UTIL_MakeVectors(pev->v_angle);
            TraceFromEyes(pev, 128, start, end, &trace);
            if (trace.flFraction != 1) {      /* line hit something, so paint a decal */
                self->m_flNextDecalTime = (xreal)g_engfuncs.pfnCVarGetFloat("decalfrequency") + gpGlobals->time;
                CSprayCan_Spawn(GetClassPtr_CSprayCan(NULL), pev);
            }
        }
        break;
    default: CBasePlayer_CheatImpulseCommands(self, iImpulse); break;
    }
    pev->impulse = 0;
}

/* 120E30: CBasePlayer_CheatImpulseCommands */
void CBasePlayer_CheatImpulseCommands(CBasePlayer *self, int iImpulse)
{
    entvars_t *pev = self->pev;
    CBaseEntity *pEntity;
    TraceResult trace;
    float start[3], end[3];
    if (g_bClientDllCall || g_flWeaponCheat == 0) return;

    switch (iImpulse) {
    case 76:
        if (!g_fGruntOMatic) {
            g_fGruntOMatic = TRUE;
            g_engfuncs.pfnAlertMessage(at_console, "You must now restart to use Grunt-o-matic.\n");
        } else {
            float angles[3] = { 0, pev->v_angle[1], 0 };
            UTIL_MakeVectors(angles);
            for (int i = 0; i < 3; i++) end[i] = (xreal)gpGlobals->v_forward[i] * 128.0f + pev->origin[i];
            CBaseEntity_Create("monster_human_grunt", end, pev->angles, NULL);
        }
        break;
    case 101:
        gEvilImpulse101 = TRUE;
        CBasePlayer_AddAccount(self, MAX_ACCOUNT, TRUE);
        g_engfuncs.pfnAlertMessage(at_console, "Crediting %s with $16000\n", STRING(pev->netname));
        break;
    case 102: CGib_SpawnRandomGibs(pev, 1, 1); break;
    case 103:      /* what the hell are you doing? */
        pEntity = FindEntityForward((CBaseEntity *)self);
        if (pEntity) {
            CBaseMonster *pMonster = V_CBaseEntity_MyMonsterPointer(pEntity);
            if (pMonster) V_CBaseMonster_ReportAIState(pMonster);
        }
        break;
    case 104: CGlobalState_DumpGlobals(&gGlobalState); break;
    case 105:      /* player makes no sound for monsters to hear */
        if (self->m_fNoPlayerSound) {
            g_engfuncs.pfnAlertMessage(at_console, "Player is audible\n");
            self->m_fNoPlayerSound = FALSE;
        } else {
            g_engfuncs.pfnAlertMessage(at_console, "Player is silent\n");
            self->m_fNoPlayerSound = TRUE;
        }
        break;
    case 106:      /* give me the classname and targetname of this entity */
        pEntity = FindEntityForward((CBaseEntity *)self);
        if (pEntity) {
            g_engfuncs.pfnAlertMessage(at_console, "Classname: %s", STRING(pEntity->pev->classname));
            if (pEntity->pev->targetname) g_engfuncs.pfnAlertMessage(at_console, " - Targetname: %s\n", STRING(pEntity->pev->targetname));
            else g_engfuncs.pfnAlertMessage(at_console, " - TargetName: No Targetname\n");
            g_engfuncs.pfnAlertMessage(at_console, "Model: %s\n", STRING(pEntity->pev->model));
            if (pEntity->pev->globalname) g_engfuncs.pfnAlertMessage(at_console, "Globalname: %s\n", STRING(pEntity->pev->globalname));
        }
        break;
    case 107: {
        edict_t *pWorld = g_engfuncs.pfnPEntityOfEntIndex(0);
        TraceFromEyes(pev, 1024, start, end, &trace);
        if (trace.pHit) pWorld = trace.pHit;
        const char *pTextureName = g_engfuncs.pfnTraceTexture(pWorld, start, end);
        if (pTextureName) g_engfuncs.pfnAlertMessage(at_console, "Texture: %s\n", pTextureName);
        break;
    }
    case 195: CBaseEntity_Create("node_viewer_fly", pev->origin, pev->angles, NULL); break;      /* show shortest paths for entire level to nearest node */
    case 196: CBaseEntity_Create("node_viewer_large", pev->origin, pev->angles, NULL); break;
    case 197: CBaseEntity_Create("node_viewer_human", pev->origin, pev->angles, NULL); break;
    case 199: g_engfuncs.pfnAlertMessage(at_console, "%d\n", 0); break;      /* nearest node; there is no node graph */
    case 202:      /* random blood splatter */
        UTIL_MakeVectors(pev->v_angle);
        TraceFromEyes(pev, 128, start, end, &trace);
        if (trace.flFraction != 1) CBloodSplat_Spawn(GetClassPtr_CBaseEntity(NULL), pev);
        break;
    case 203:      /* remove creature */
        pEntity = FindEntityForward((CBaseEntity *)self);
        if (pEntity && pEntity->pev->takedamage != 0) pEntity->m_pfnThink = CBaseEntity_SUB_Remove;
        break;
    }
}

/* maps without zone brushes: near one of these point entities the player gets the signal */
static CBaseEntity *FindZonePoint(CBasePlayer *player, const char *className, float radius, int orEqual)
{
    edict_t *pent = NULL;
    for (;;) {
        pent = g_engfuncs.pfnFindEntityByString(pent, "classname", className);
        CBaseEntity *pSpot = FNullEnt(pent) ? NULL : PRIVATE(pent);
        if (!pSpot) return NULL;
        const float *a = pSpot->pev->origin, *b = player->pev->origin;
        float delta[3] = { a[0] - b[0], a[1] - b[1], a[2] - b[2] };
        xreal distance = sqrt((xreal)delta[2] * delta[2] + (xreal)delta[1] * delta[1] + (xreal)delta[0] * delta[0]);
        if (distance < radius || (orEqual && distance == radius)) return pSpot;
        pent = ENT(pSpot->pev);
    }
}

/* 121480: OLD_CheckBuyZone */
void OLD_CheckBuyZone(CBasePlayer *player)
{
    const char *pszSpawnClass;
    if (player->m_iTeam == TERRORIST) pszSpawnClass = "info_player_deathmatch";
    else if (player->m_iTeam == CT) pszSpawnClass = "info_player_start";
    else return;
    if (FindZonePoint(player, pszSpawnClass, 200, TRUE)) player->m_signals.m_flSignal |= SIGNAL_BUY;
}

/* 121560: OLD_CheckBombTarget */
void OLD_CheckBombTarget(CBasePlayer *player)
{
    if (FindZonePoint(player, "info_bomb_target", 256, FALSE)) player->m_signals.m_flSignal |= SIGNAL_BOMB;
}

/* 121630: OLD_CheckRescueZone */
void OLD_CheckRescueZone(CBasePlayer *player)
{
    if (FindZonePoint(player, "info_hostage_rescue", 256, FALSE)) player->m_signals.m_flSignal |= SIGNAL_RESCUE;
}

/* 121700: CBasePlayer_HandleSignals */
void CBasePlayer_HandleSignals(CBasePlayer *self)
{
    if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) {
        CHalfLifeMultiplay *rules = g_pGameRules;
        if (!rules->m_bMapHasBuyZone) OLD_CheckBuyZone(self);
        if (!rules->m_bMapHasBombZone) OLD_CheckBombTarget(self);
        if (!rules->m_bMapHasRescueZone) OLD_CheckRescueZone(self);
    }

    /* CUnifiedSignals::Update */
    int state = self->m_signals.m_flSignal, changed = state ^ self->m_signals.m_flState;
    self->m_signals.m_flState = state;
    self->m_signals.m_flSignal = 0;

    if (changed & SIGNAL_BUY) {
        if (state & SIGNAL_BUY) BuyZoneIcon_Set(self);
        else BuyZoneIcon_Clear(self);
        self->m_bShowBuyMenu = (state & SIGNAL_BUY) != 0;
    }
    if (changed & SIGNAL_BOMB) {
        if (state & SIGNAL_BOMB) BombTargetFlash_Set(self);
        else CBasePlayer_SetBombIcon(self, FALSE);
    }
    if (changed & SIGNAL_RESCUE) {
        if (state & SIGNAL_RESCUE) RescueZoneIcon_Set(self);
        else RescueZoneIcon_Clear(self);
    }
    if (changed & SIGNAL_ESCAPE) {
        if (state & SIGNAL_ESCAPE) EscapeZoneIcon_Set(self);
        else EscapeZoneIcon_Clear(self);
    }
    if (changed & SIGNAL_VIPSAFETY) {
        if (state & SIGNAL_VIPSAFETY) VIP_SafetyZoneIcon_Set(self);
        else VIP_SafetyZoneIcon_Clear(self);
    }
}

/* 121800: CBasePlayer_AddPlayerItem (TRUE: the item is now in the inventory) */
int CBasePlayer_AddPlayerItem(CBasePlayer *self, CBasePlayerItem *pItem)
{
    if (g_bClientDllCall) return FALSE;
    if (cv_cl_exportprecaches.value != 0) ExportPrecacheList_Add(g_ExportPrecacheList, STRING(pItem->pev->classname));

    for (CBasePlayerItem *pInsert = self->m_rgpPlayerItems[V_CBasePlayerItem_iItemSlot(pItem)]; pInsert; pInsert = pInsert->m_pNext) {
        if (!FStrEq(STRING(pInsert->pev->classname), STRING(pItem->pev->classname))) continue;
        if (V_CBasePlayerItem_AddDuplicate(pItem, pInsert)) {
            V_CHalfLifeMultiplay_PlayerGotWeapon(g_pGameRules, self, pItem);
            V_CHalfLifeMultiplay_WeaponShouldRespawn(g_pGameRules, pItem);      /* CheckRespawn */
            V_CBasePlayerItem_UpdateItemInfo(pInsert);
            if (self->m_pActiveItem) V_CBasePlayerItem_UpdateItemInfo(self->m_pActiveItem);
            V_CBasePlayerItem_Kill(pItem);
        } else if (gEvilImpulse101) V_CBasePlayerItem_Kill(pItem);
        return FALSE;
    }

    if (!V_CBasePlayerItem_AddToPlayer(pItem, self)) {
        if (gEvilImpulse101) V_CBasePlayerItem_Kill(pItem);
        return FALSE;
    }
    V_CHalfLifeMultiplay_PlayerGotWeapon(g_pGameRules, self, pItem);
    if (V_CBasePlayerItem_iItemSlot(pItem) == PRIMARY_WEAPON_SLOT) self->m_bHasPrimary = TRUE;
    V_CHalfLifeMultiplay_WeaponShouldRespawn(g_pGameRules, pItem);
    pItem->m_pNext = self->m_rgpPlayerItems[V_CBasePlayerItem_iItemSlot(pItem)];
    self->m_rgpPlayerItems[V_CBasePlayerItem_iItemSlot(pItem)] = pItem;
    if (CBasePlayer_HasShieldFn(self)) self->pev->gamestate = 0;      /* HITGROUP_SHIELD_ENABLED */
    if (V_CHalfLifeMultiplay_FShouldSwitchWeapon(g_pGameRules, self, pItem)) CBasePlayer_SwitchWeapon(self, pItem);
    return TRUE;
}

/* 1219E0: CBasePlayer_RemovePlayerItem */
int CBasePlayer_RemovePlayerItem(CBasePlayer *self, CBasePlayerItem *pItem)
{
    if (g_bClientDllCall) return FALSE;
    if (self->m_pActiveItem == pItem) {
        CBasePlayer_ResetAutoaim(self);
        pItem->pev->nextthink = 0;      /* crowbar may be trying to swing again, etc */
        pItem->m_pfnThink = NULL;
        self->m_pActiveItem = NULL;
        self->pev->viewmodel = 0;
        self->pev->weaponmodel = 0;
    } else if (self->m_pLastItem == pItem) self->m_pLastItem = NULL;

    CBasePlayerItem *pPrev = self->m_rgpPlayerItems[V_CBasePlayerItem_iItemSlot(pItem)];
    if (pPrev == pItem) {
        self->m_rgpPlayerItems[V_CBasePlayerItem_iItemSlot(pItem)] = pItem->m_pNext;
        return TRUE;
    }
    while (pPrev && pPrev->m_pNext != pItem) pPrev = pPrev->m_pNext;
    if (!pPrev) return FALSE;
    pPrev->m_pNext = pItem->m_pNext;
    return TRUE;
}

/* 121AB0: CBasePlayer_GiveAmmo */
int CBasePlayer_GiveAmmo(CBasePlayer *self, int iCount, const char *szName, int iMax)
{
    if (g_bClientDllCall) return 0;
    if (self->pev->flags & FL_SPECTATOR) return -1;
    if (!szName) return -1;      /* no ammo */
    int i = CBasePlayer_GetAmmoIndex(szName);
    if (i < 0 || i >= 32) return -1;
    if (!V_CHalfLifeMultiplay_CanHaveAmmo(g_pGameRules, self, szName, iMax)) {
        if (CBasePlayer_AmmoInventory(self, i) > iMax) self->m_rgAmmo[i] = iMax;
        return -1;
    }
    int iAdd = iCount < iMax - self->m_rgAmmo[i] ? iCount : iMax - self->m_rgAmmo[i];
    if (iAdd < 1) return i;
    self->m_rgAmmo[i] += iAdd;
    if (gmsgAmmoPickup) {      /* send the message that ammo has been picked up */
        MESSAGE_BEGIN(MSG_ONE, gmsgAmmoPickup, NULL, ENT(self->pev));
        WRITE_BYTE(CBasePlayer_GetAmmoIndex(szName));
        WRITE_BYTE(iAdd);
        MESSAGE_END();
    }
    CBasePlayer_TabulateAmmo(self);
    return i;
}

/* 121D00: CBasePlayer_SendHostagePositions */
void CBasePlayer_SendHostagePositions(CBasePlayer *self)
{
    edict_t *pent = NULL;
    for (;;) {
        pent = g_engfuncs.pfnFindEntityByString(pent, "classname", "hostage_entity");
        CHostage *pHostage = FNullEnt(pent) ? NULL : (CHostage *)PRIVATE(pent);
        if (!pHostage) return;
        MESSAGE_BEGIN(MSG_ONE, gmsgHostagePos, NULL, ENT(self->pev));
        WRITE_BYTE(1);
        WRITE_BYTE(pHostage->m_iHostageIndex);
        WRITE_COORD(pHostage->pev->origin[0]);
        WRITE_COORD(pHostage->pev->origin[1]);
        WRITE_COORD(pHostage->pev->origin[2]);
        MESSAGE_END();
        pent = ENT(pHostage->pev);
    }
}

/* 124830: CBasePlayer_HasShieldFn (CBasePlayer::HasShield, the copy that was not inlined) */
byte CBasePlayer_HasShieldFn(CBasePlayer *self) { return CBasePlayer_HasShield(self) != 0; }

/* 124860: CBasePlayer_SwitchWeapon */
int CBasePlayer_SwitchWeapon(CBasePlayer *self, CBasePlayerItem *pWeapon)
{
    if (g_bClientDllCall || !V_CBasePlayerItem_CanDeploy(pWeapon)) return FALSE;
    CBasePlayer_ResetAutoaim(self);
    if (self->m_pActiveItem) V_CBasePlayerItem_Holster(self->m_pActiveItem, 0);
    self->m_pActiveItem = pWeapon;
    V_CBasePlayerItem_Deploy(pWeapon);
    if (pWeapon->m_pPlayer) V_CBasePlayer_ResetMaxSpeed(pWeapon->m_pPlayer);
    return TRUE;
}

/* 1248D0: CBasePlayer_TabulateAmmo (copy the ammo counts for the client-side weapon code) */
void CBasePlayer_TabulateAmmo(CBasePlayer *self)
{
    self->ammo_buckshot = CBasePlayer_AmmoInventory(self, CBasePlayer_GetAmmoIndex("buckshot"));
    self->ammo_9mm = CBasePlayer_AmmoInventory(self, CBasePlayer_GetAmmoIndex("9mm"));
    self->ammo_556nato = CBasePlayer_AmmoInventory(self, CBasePlayer_GetAmmoIndex("556Nato"));
    self->ammo_556natobox = CBasePlayer_AmmoInventory(self, CBasePlayer_GetAmmoIndex("556NatoBox"));
    self->ammo_762nato = CBasePlayer_AmmoInventory(self, CBasePlayer_GetAmmoIndex("762Nato"));
    self->ammo_45acp = CBasePlayer_AmmoInventory(self, CBasePlayer_GetAmmoIndex("45acp"));
    self->ammo_50ae = CBasePlayer_AmmoInventory(self, CBasePlayer_GetAmmoIndex("50AE"));
    self->ammo_338mag = CBasePlayer_AmmoInventory(self, CBasePlayer_GetAmmoIndex("338Magnum"));
    self->ammo_57mm = CBasePlayer_AmmoInventory(self, CBasePlayer_GetAmmoIndex("57mm"));
    self->ammo_357sig = CBasePlayer_AmmoInventory(self, CBasePlayer_GetAmmoIndex("357SIG"));
}
