/* player_client_c2.c - CBasePlayer::UpdateClientData: everything the client's HUD needs (decompiled from default.xbe; ReGameDLL
 * player.cpp) */
#include "player_c2.h"

GLOBAL(int, gInitHUD);                           /* 37BAD0 */
GLOBAL(int, gDisplayTitle);                      /* 5425D0 */
enum { ITEM_FLAG_EXHAUSTIBLE = 16 };

/* the state of the round for a client whose HUD has just been reset */
static void InitClientHUD(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    self->m_fInitHUD = FALSE;
    self->m_signals.m_flState = self->m_signals.m_flSignal;
    self->m_signals.m_flSignal = 0;
    gInitHUD = FALSE;
    MESSAGE_BEGIN(MSG_ONE, gmsgResetHUD, NULL, ENT(pev));
    MESSAGE_END();
    if (!self->m_fGameHUDInitialized) {
        CBasePlayer_SendWeatherInfo(self);
        self->m_bObserverAutoDirector = FALSE;
        MESSAGE_BEGIN(MSG_ONE, gmsgInitHUD, NULL, ENT(pev));
        MESSAGE_END();
        V_CHalfLifeMultiplay_InitHUD(g_pGameRules, self);
        self->m_fGameHUDInitialized = TRUE;
        if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) FireTargets("game_playerjoin", self, self, USE_TOGGLE, 0);
        self->m_iObserverC4State = 0;
        self->m_bObserverHasDefuser = FALSE;
        self->m_iObserverLastMode = OBS_CHASE_FREE;
    }
    FireTargets("game_playerspawn", self, self, USE_TOGGLE, 0);

    MESSAGE_BEGIN(MSG_ONE, gmsgMoney, NULL, ENT(pev));
    WRITE_LONG(self->m_iAccount);
    WRITE_BYTE(FALSE);
    MESSAGE_END();
    CHalfLifeMultiplay *rules = g_pGameRules;
    MESSAGE_BEGIN(MSG_ALL, gmsgMapHasBomb, NULL, NULL);
    WRITE_BYTE(rules->m_bMapHasBombTarget || rules->m_bMapHasBombZone);
    MESSAGE_END();
    if (self->m_bHasDefuser == TRUE) {
        MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(pev));
        WRITE_BYTE(STATUSICON_SHOW);
        WRITE_STRING("defuser");
        WRITE_BYTE(0);
        WRITE_BYTE(160);
        WRITE_BYTE(0);
        MESSAGE_END();
    }
    CBasePlayer_SetBombIcon(self, FALSE);
    CBasePlayer_SyncRoundTimer(self, 3);
    CBasePlayer_SendHostagePositions(self);
    if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) {
        MESSAGE_BEGIN(MSG_ONE, gmsgTeamScore, NULL, ENT(pev));
        WRITE_STRING("CT");
        WRITE_SHORT(g_pGameRules->m_iNumCTWins);
        MESSAGE_END();
        MESSAGE_BEGIN(MSG_ONE, gmsgTeamScore, NULL, ENT(pev));
        WRITE_STRING("TERRORIST");
        WRITE_SHORT(g_pGameRules->m_iNumTerroristWins);
        MESSAGE_END();
    }
}

static void SendDamage(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    float origin[3] = { pev->origin[0], pev->origin[1], pev->origin[2] };      /* comes from inside me if not set */
    CBaseEntity *pInflictor = pev->dmg_inflictor ? PRIVATE(pev->dmg_inflictor) : NULL;
    if (pInflictor) {
        float center[3];
        const float *c = V_CBaseEntity_Center(pInflictor, center);
        for (int i = 0; i < 3; i++) origin[i] = c[i];
    }
    MESSAGE_BEGIN(MSG_ONE, gmsgDamage, NULL, ENT(pev));
    WRITE_BYTE((int)pev->dmg_save);
    WRITE_BYTE((int)pev->dmg_take);
    WRITE_LONG(self->m_bitsDamageType);
    WRITE_COORD(origin[0]);
    WRITE_COORD(origin[1]);
    WRITE_COORD(origin[2]);
    MESSAGE_END();
    pev->dmg_take = 0;
    pev->dmg_save = 0;
    self->m_bitsHUDDamage = self->m_bitsDamageType;
    self->m_bitsDamageType &= DMG_TIMEBASED;      /* clear off non-time-based damage indicators */
}

static void SendWeaponList(CBasePlayer *self)
{
    for (int i = 0; i < 32; i++) {
        const ItemInfo *II = &g_ItemInfoArray[i];
        if (!II->iId) continue;
        const char *pszName = II->pszName ? II->pszName : "Empty";
        MESSAGE_BEGIN(MSG_ONE, gmsgWeaponList, NULL, ENT(self->pev));
        WRITE_STRING(pszName);
        WRITE_BYTE(CBasePlayer_GetAmmoIndex(II->pszAmmo1));
        WRITE_BYTE(II->iMaxAmmo1);
        WRITE_BYTE(CBasePlayer_GetAmmoIndex(II->pszAmmo2));
        WRITE_BYTE(II->iMaxAmmo2);
        WRITE_BYTE(II->iSlot);
        WRITE_BYTE(II->iPosition);
        WRITE_BYTE(II->iId);
        WRITE_BYTE(II->iFlags);
        MESSAGE_END();
    }
}

static int ActiveWeaponIsEmpty(CBasePlayer *self)
{
    CBasePlayerWeapon *pItem = self->m_pActiveItem;
    if (!pItem || !V_CBasePlayerItem_IsWeapon(pItem) || (g_ItemInfoArray[pItem->m_iId].iFlags & ITEM_FLAG_EXHAUSTIBLE) || g_bClientDllCall) return FALSE;
    return pItem->m_iPrimaryAmmoType != -1 && !self->m_rgAmmo[pItem->m_iPrimaryAmmoType] && !pItem->m_iClip;
}

/* the position on the radar of the teammates, once a second and only after moving */
static void SendRadarPosition(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    self->m_tmNextRadarUpdate = gpGlobals->time + 1.0;
    xreal delta[3] = { (xreal)pev->origin[0] - self->m_vLastOrigin[0], (xreal)pev->origin[1] - self->m_vLastOrigin[1], (xreal)pev->origin[2] - self->m_vLastOrigin[2] };
    if (sqrt(delta[2] * delta[2] + delta[1] * delta[1] + delta[0] * delta[0]) >= 64.0f) {
        for (int i = 1; i <= gpGlobals->maxClients; i++) {
            CBaseEntity *pEntity = (CBaseEntity *)UTIL_PlayerByIndex(i);
            if (!pEntity || i == g_engfuncs.pfnIndexOfEdict(ENT(pev))) continue;
            CBasePlayer *pPlayer = GetClassPtr_CBasePlayer(pEntity->pev);
            if (pEntity->pev->flags == FL_DORMANT || pEntity->pev->deadflag != DEAD_NO || pPlayer->m_iTeam != self->m_iTeam) continue;
            MESSAGE_BEGIN(MSG_ONE, gmsgRadar, NULL, ENT(pEntity->pev));
            WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(pev)));
            WRITE_COORD(pev->origin[0]);
            WRITE_COORD(pev->origin[1]);
            WRITE_COORD(pev->origin[2]);
            MESSAGE_END();
        }
    }
    for (int i = 0; i < 3; i++) self->m_vLastOrigin[i] = pev->origin[i];
}

/* 121DE0: CBasePlayer_UpdateClientData */
void CBasePlayer_UpdateClientData(CBasePlayer *self)
{
    entvars_t *pev = self->pev;
    if (g_bClientDllCall) return;
    if (self->m_fInitHUD) InitClientHUD(self);

    if (self->m_iHideHUD != self->m_iClientHideHUD) {
        MESSAGE_BEGIN(MSG_ONE, gmsgHideWeapon, NULL, ENT(pev));
        WRITE_BYTE(self->m_iHideHUD);
        MESSAGE_END();
        self->m_iClientHideHUD = self->m_iHideHUD;
    }
    if (self->m_iFOV != self->m_iClientFOV) {
        pev->fov = self->m_iFOV;
        MESSAGE_BEGIN(MSG_ONE, gmsgSetFOV, NULL, ENT(pev));
        WRITE_BYTE(self->m_iFOV);
        MESSAGE_END();
        MESSAGE_BEGIN(MSG_SPEC, gmsgHLTV, NULL, NULL);
        WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(pev)));
        WRITE_BYTE(self->m_iFOV);
        MESSAGE_END();
    }
    if (gDisplayTitle) {      /* HACKHACK -- send the message to display the game title */
        MESSAGE_BEGIN(MSG_ONE, gmsgGameTitle, NULL, ENT(pev));
        WRITE_BYTE(0);
        MESSAGE_END();
        gDisplayTitle = FALSE;
    }
    if (pev->health != self->m_iClientHealth) {
        MESSAGE_BEGIN(MSG_ONE, gmsgHealth, NULL, ENT(pev));
        WRITE_BYTE((int)pev->health);
        MESSAGE_END();
        self->m_iClientHealth = (int)pev->health;
    }
    if (pev->armorvalue != self->m_iClientBattery) {
        self->m_iClientBattery = (int)pev->armorvalue;
        MESSAGE_BEGIN(MSG_ONE, gmsgBattery, NULL, ENT(pev));
        WRITE_SHORT((int)pev->armorvalue);
        MESSAGE_END();
    }
    if (pev->dmg_take != 0 || pev->dmg_save != 0 || self->m_bitsHUDDamage != self->m_bitsDamageType) SendDamage(self);

    /* update flashlight */
    if (self->m_flFlashLightTime != 0 && self->m_flFlashLightTime <= gpGlobals->time) {
        if (CBasePlayer_FlashlightIsOn(self)) {
            if (self->m_iFlashBattery) {
                self->m_flFlashLightTime = gpGlobals->time + 1.2;
                if (!--self->m_iFlashBattery) CBasePlayer_FlashlightTurnOff(self);
            }
        } else if (self->m_iFlashBattery < 100) {
            self->m_flFlashLightTime = gpGlobals->time + 0.2;
            self->m_iFlashBattery++;
        } else self->m_flFlashLightTime = 0;
        MESSAGE_BEGIN(MSG_ONE, gmsgFlashBat, NULL, ENT(pev));
        WRITE_BYTE(self->m_iFlashBattery);
        MESSAGE_END();
    }
    if (self->m_iTrain & TRAIN_NEW) {
        MESSAGE_BEGIN(MSG_ONE, gmsgTrain, NULL, ENT(pev));
        WRITE_BYTE(self->m_iTrain & 0xF);
        MESSAGE_END();
        self->m_iTrain &= ~TRAIN_NEW;
    }
    if (!self->m_fKnownItem) {      /* new weapon icons, once per level */
        self->m_fKnownItem = TRUE;
        SendWeaponList(self);
    }
    CBasePlayer_SendAmmoUpdate(self);

    for (int i = 0; i < 6; i++)      /* each item updates its own part */
        if (self->m_rgpPlayerItems[i]) V_CBasePlayerItem_UpdateClientData(self->m_rgpPlayerItems[i], self);
    self->m_pClientActiveItem = self->m_pActiveItem;
    self->m_iClientFOV = self->m_iFOV;

    if (self->m_flNextSBarUpdateTime < gpGlobals->time) {
        CBasePlayer_UpdateStatusBar(self);
        self->m_flNextSBarUpdateTime = gpGlobals->time + 0.2;
    }
    if (!(self->m_flDisplayHistory & DHF_AMMO_EXHAUSTED) && ActiveWeaponIsEmpty(self)) {
        self->m_flDisplayHistory |= DHF_AMMO_EXHAUSTED;
        CBasePlayer_HintMessage(self, "#Hint_out_of_ammo", FALSE);
    }
    if (gpGlobals->time > self->m_tmHandleSignals) {
        self->m_tmHandleSignals = gpGlobals->time + 0.5;
        CBasePlayer_HandleSignals(self);
    }
    if (pev->deadflag == DEAD_NO && gpGlobals->time > self->m_tmNextRadarUpdate) SendRadarPosition(self);
}

/* 122840: CBasePlayer_FBecomeProne */
int CBasePlayer_FBecomeProne(CBasePlayer *self)
{
    if (!g_bClientDllCall) self->m_afPhysicsFlags |= PFLAG_ONBARNACLE;
    return TRUE;
}

/* 122860: CBasePlayer_Illumination (the light on the player plus the weapon flash) */
int CBasePlayer_Illumination(CBasePlayer *self)
{
    if (g_bClientDllCall) return 0;
    int iIllum = g_engfuncs.pfnGetEntityIllum(ENT(self->pev)) + self->m_iWeaponFlash;
    return iIllum > 255 ? 255 : iIllum;
}

/* 1228A0: CBasePlayer_ResetMaxSpeed */
void CBasePlayer_ResetMaxSpeed(CBasePlayer *self)
{
    float speed;
    if (g_bClientDllCall) return;
    if (self->pev->iuser1) speed = 900;      /* observer */
    else if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules) && V_CHalfLifeMultiplay_IsFreezePeriod(g_pGameRules)) speed = 1;
    else if (self->m_bIsVIP == TRUE) speed = 227;
    else if (self->m_pActiveItem) speed = V_CBasePlayerItem_GetMaxSpeed(self->m_pActiveItem);
    else speed = 240;
    g_engfuncs.pfnSetClientMaxspeed(ENT(self->pev), speed);
}
