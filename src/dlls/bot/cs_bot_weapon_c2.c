/* cs_bot_weapon_c2.c - CCSBot, choosing, aiming and firing weapons (decompiled from default.xbe; ReGameDLL cs_bot_weapon.cpp) */
#include "cs_bot_c2.h"

/* 1734D0: CCSBot_ReloadCheck - reload the weapon if it is a good time for it */
void CCSBot_ReloadCheck(CCSBot *self)
{
    if (CBot_GetEnemiesRemaining(self) == 0 || self->m_state == &self->m_defuseBombState) return;
    CBasePlayerWeapon *weapon = ActiveWeapon(self);
    if (weapon && (weapon->m_fInReload || weapon->m_fInSpecialReload)) return;

    if (weapon && weapon->m_iClip == 0) {
        /* out of ammo: high-skill players switch to their pistol during a fight instead of reloading */
        if (self->m_skill > 0.5f && self->m_isAttacking && !IsSecondaryWeaponItem((CBasePlayerItem *)weapon) && !CCSBot_IsPistolEmpty(self)) {
            CCSBot_EquipPistol(self);
            return;
        }
    } else {
        const float safeReloadTime = 3.0f, reloadAmmoRatio = 0.6f;
        if (!(gpGlobals->time - self->m_lastSawEnemyTimestamp > safeReloadTime)) return;
        if (!(CBot_GetActiveWeaponAmmoRatio((CBot *)self) <= reloadAmmoRatio)) return;
        if (self->m_skill > 0.5f && self->m_isAttacking) return;
    }
    /* the AWP is never reloaded before it is empty: it takes too long */
    if (weapon && weapon->m_iId == WEAPON_AWP && !CBot_IsActiveWeaponClipEmpty((CBot *)self)) return;
    V_CBot_Reload(self);

    /* move to cover to reload if there are enemies nearby */
    if (self->m_nearbyEnemyCount == 0) return;
    float hideChance = self->m_skill * 100.0f + 25.0f;
    if (self->m_state == &self->m_hideState) return;
    if (g_engfuncs.pfnRandomFloat(0, 100.0f) < hideChance && gpGlobals->time - self->m_lastSawEnemyTimestamp < 5.0f) {
        CBot_PrintIfWatched(self, "Retreating to a safe spot to reload!\n");
        const float *spot = FindNearbyRetreatSpot(self, 1000.0f);
        if (spot) {
            CountdownTimer_Start(&self->m_ignoreEnemiesTimer, 10.0f);
            V_CBot_Run(self);
            V_CBot_StandUp(self);
            CCSBot_HideAtSpot(self, spot, 0, false);
        }
    }
}

/* trace a long line along the view; returns our gun position at the second call */
static inline void TraceWeaponSight(CCSBot *self, TraceResult *result)
{
    vec3_t aim, target, gun;
    VectorAdd(self->pev->v_angle, self->pev->punchangle, aim);
    UTIL_MakeVectors(aim);
    for (int i = 0; i < 3; i++) aim[i] = gpGlobals->v_forward[i] * 10000.0f;
    VectorAdd((float *)V_CBasePlayer_GetGunPosition(self, gun), aim, target);
    UTIL_TraceLine(V_CBasePlayer_GetGunPosition(self, gun), target, dont_ignore_monsters | ignore_glass, ENT(self->pev), result);
}

/* 175EB0: CCSBot_IsFriendInLineOfFire */
bool CCSBot_IsFriendInLineOfFire(CCSBot *self)
{
    TraceResult result;
    TraceWeaponSight(self, &result);
    if (!result.pHit) return false;
    CBasePlayer *hit = result.pHit->pvPrivateData;
    return hit && V_CBaseEntity_IsPlayer(hit) && V_CBaseEntity_IsAlive(hit) && hit->m_iTeam == self->m_iTeam;
}

/* 175FE0: CCSBot_ComputeWeaponSightRange - distance to the obstacle in front of the gun */
float CCSBot_ComputeWeaponSightRange(CCSBot *self)
{
    TraceResult result;
    vec3_t gun;
    TraceWeaponSight(self, &result);
    return Distance(V_CBasePlayer_GetGunPosition(self, gun), result.vecEndPos);
}

/* 1764E0: CCSBot_SetAimOffset - choose a new error added to the aim spot (accuracy 1 = perfect) */
void CCSBot_SetAimOffset(CCSBot *self, float accuracy)
{
    /* if we are less than perfect, accuracy improves while the view rests on the target */
    if (accuracy < 1.0f) {
        if (CCSBot_IsViewMoving(self, 100.0f)) self->m_aimSpreadTimestamp = gpGlobals->time;
        xreal focusTime = (1.0f - (xreal)accuracy) * 5.0f;
        if (!(focusTime > 2.0f)) focusTime = 2.0f;
        xreal focusAccuracy = ((xreal)gpGlobals->time - self->m_aimSpreadTimestamp) / focusTime;
        if (focusAccuracy > 0.75f) focusAccuracy = 0.75f;
        if (accuracy <= focusAccuracy) accuracy = focusAccuracy;
    }
    CBot_PrintIfWatched(self, "Accuracy = %4.3f\n", accuracy);

    xreal range = Distance(self->m_lastEnemyPosition, self->pev->origin) * (self->m_iFOV * (float)(1.0f / 90.0f));
    float maxOffset = (1.0f - (xreal)accuracy) * (range * 0.1f) * cv_bot_aim_error.value;
    self->m_aimOffsetGoal[0] = g_engfuncs.pfnRandomFloat(-maxOffset, maxOffset);
    self->m_aimOffsetGoal[1] = g_engfuncs.pfnRandomFloat(-maxOffset, maxOffset);
    self->m_aimOffsetGoal[2] = g_engfuncs.pfnRandomFloat(-maxOffset, maxOffset);
    self->m_aimOffsetTimestamp = g_engfuncs.pfnRandomFloat(0.25f, 1.0f) + gpGlobals->time;
}

/* 176650: CCSBot_UpdateAimOffset */
void CCSBot_UpdateAimOffset(CCSBot *self)
{
    if (gpGlobals->time >= self->m_aimOffsetTimestamp) CCSBot_SetAimOffset(self, self->m_skill);
    for (int i = 0; i < 3; i++) self->m_aimOffset[i] += ((xreal)self->m_aimOffsetGoal[i] - self->m_aimOffset[i]) * 0.1f;
}

/* 176E60: CCSBot_FireWeaponAtEnemy - fire at the enemy if the aim is good enough */
void CCSBot_FireWeaponAtEnemy(CCSBot *self)
{
    float toAimSpot[2];
    CBasePlayer *enemy = CCSBot_GetEnemy(self);
    if (!enemy) return;
    if (CCSBot_IsUsingSniperRifle(self) && !CCSBot_IsNotMoving(self)) return;
    if (!(gpGlobals->time > self->m_fireWeaponTimestamp)) return;
    float sinceAcquired = gpGlobals->time - self->m_currentEnemyAcquireTimestamp;
    if (!(sinceAcquired >= self->m_attackDelay) || !(CCSBot_GetSurpriseDelay(self) <= sinceAcquired)) return;
    self->m_surpriseDelay = 0;
    self->m_surpriseTimestamp = 0;

    if (CBasePlayer_IsProtectedByShield(enemy) && CBot_IsPlayerFacingMe(self, enemy)) return;
    if (CBot_IsActiveWeaponReloading((CBot *)self) || CBot_IsActiveWeaponClipEmpty((CBot *)self) || !self->m_isEnemyVisible) return;

    /* is the aim spot within a small angle of the view direction? */
    toAimSpot[0] = self->m_aimSpot[0] - self->pev->origin[0];
    toAimSpot[1] = self->m_aimSpot[1] - self->pev->origin[1];
    float range = Vector2D_NormalizeInPlace(toAimSpot);
    xreal yaw = self->pev->v_angle[YAW] * (M_PI / 180.0);
    xreal aimDot = sin(yaw) * toAimSpot[1] + cos(yaw) * toAimSpot[0];
    xreal halfSize = CCSBot_IsUsingSniperRifle(self) ? 16.0f : 32.0f;
    if (!(aimDot > cos(atan2(halfSize / range, 1.0)))) return;

    if (!(CCSBotManager_AllowFriendlyFireDamage() && CCSBot_IsFriendInLineOfFire(self))) {
        if (!CCSBot_IsUsingKnife(self)) V_CBot_PrimaryAttack(self);
        else if (CCSBot_IsUsingKnife(self) && range < 75.0f) {
            /* stab in the back, else slash or (a third) stab */
            if (!CBot_IsPlayerFacingMe(self, enemy)) V_CBot_SecondaryAttack(self);
            else if (g_engfuncs.pfnRandomFloat(0, 100.0f) < 33.3f) V_CBot_SecondaryAttack(self);
            else V_CBot_PrimaryAttack(self);
        }
    }

    /* time of the next shot: automatic fire at close range, single shots otherwise */
    if (CCSBot_IsUsingPistol(self)) {
        if (self->m_skill > 0.75f && range < 999999.9f) {
            self->m_isRapidFiring = true;
            self->m_fireWeaponTimestamp = 0;
        } else self->m_fireWeaponTimestamp = g_engfuncs.pfnRandomFloat(0.15f, 0.4f);
    } else if (self->m_skill < 0.5f || range < 400.0f || CCSBot_IsUsingMachinegun(self)) self->m_fireWeaponTimestamp = 0;
    else if (!CCSBot_IsUsingSniperRifle(self) && range > 800.0f) self->m_fireWeaponTimestamp = g_engfuncs.pfnRandomFloat(0.3f, 0.7f);
    else self->m_fireWeaponTimestamp = g_engfuncs.pfnRandomFloat(0.15f, 0.5f);
    self->m_fireWeaponTimestamp -= g_flBotFullThinkInterval;
    self->m_fireWeaponTimestamp += gpGlobals->time;
}

/* 1775D0: CCSBot_AdjustZoom - zoom to suit the range; returns true if the zoom level changed */
bool CCSBot_AdjustZoom(CCSBot *self, float range)
{
    bool wrongZoom;
    if (!CCSBot_IsUsingSniperRifle(self)) wrongZoom = self->m_iFOV <= 60.0f;
    else if (range <= 300.0f) wrongZoom = self->m_iFOV <= 60.0f;
    else if (range < 1500.0f) wrongZoom = CCSBot_GetZoomLevel(self) != LOW_ZOOM;
    else wrongZoom = CCSBot_GetZoomLevel(self) != HIGH_ZOOM;
    if (!wrongZoom) return false;
    V_CBot_SecondaryAttack(self);
    return true;
}

/* 178290: IsSniperRifle */
bool IsSniperRifle(CBasePlayerItem *item)
{
    if (!item) return false;
    switch (item->m_iId) {
    case WEAPON_SCOUT:
    case WEAPON_SG550:
    case WEAPON_AWP:
    case WEAPON_G3SG1:
        return true;
    }
    return false;
}

/* 1782E0: CCSBot_IsUsingSniperRifle */
bool CCSBot_IsUsingSniperRifle(CCSBot *self) { return self->m_pActiveItem && IsSniperRifle(self->m_pActiveItem); }

/* 178300: CCSBot_IsSniper - do we carry a sniper rifle? */
bool CCSBot_IsSniper(CCSBot *self)
{
    for (int i = 0; i < 6; i++)
        for (CBasePlayerItem *item = self->m_rgpPlayerItems[i]; item; item = item->m_pNext)
            switch (item->m_iId) {
            case WEAPON_SCOUT:
            case WEAPON_SG550:
            case WEAPON_AWP:
            case WEAPON_G3SG1:
                return true;
            }
    return false;
}

/* 178370: CCSBot_IsSniping */
bool CCSBot_IsSniping(CCSBot *self) { return self->m_task == MOVE_TO_SNIPER_SPOT || self->m_task == SNIPING; }

/* 178390: CCSBot_IsUsingMachinegun */
bool CCSBot_IsUsingMachinegun(CCSBot *self) { return ActiveWeaponIs(self, WEAPON_M249); }

static inline bool HasAnyAmmo(CCSBot *self, CBasePlayerWeapon *weapon) { return weapon->m_iClip != 0 || self->m_rgAmmo[weapon->m_iPrimaryAmmoType] > 0; }
static inline void SelectWeapon(CCSBot *self, CBasePlayerWeapon *weapon) { CBasePlayer_SelectItem(self, STRING(weapon->pev->classname)); }

/* 178B50: CCSBot_IsPrimaryWeaponEmpty - missing or without any ammo */
bool CCSBot_IsPrimaryWeaponEmpty(CCSBot *self)
{
    CBasePlayerWeapon *weapon = self->m_rgpPlayerItems[WEAPON_SLOT_PRIMARY];
    return !weapon || !HasAnyAmmo(self, weapon);
}

/* 178B80: CCSBot_IsPistolEmpty */
bool CCSBot_IsPistolEmpty(CCSBot *self)
{
    CBasePlayerWeapon *weapon = self->m_rgpPlayerItems[WEAPON_SLOT_PISTOL];
    return !weapon || !HasAnyAmmo(self, weapon);
}

/* 178BB0: CCSBot_DoEquip */
bool CCSBot_DoEquip(CCSBot *self, CBasePlayerWeapon *weapon)
{
    if (!weapon || !HasAnyAmmo(self, weapon)) return false;
    SelectWeapon(self, weapon);
    return true;
}

/* 178BF0: CCSBot_EquipBestWeapon */
void CCSBot_EquipBestWeapon(CCSBot *self)
{
    CBasePlayerWeapon *primary = self->m_rgpPlayerItems[WEAPON_SLOT_PRIMARY];
    if (primary && HasAnyAmmo(self, primary)) {
        SelectWeapon(self, primary);
        return;
    }
    if (cv_bot_allow_pistols.value > 0 && CCSBot_DoEquip(self, self->m_rgpPlayerItems[WEAPON_SLOT_PISTOL])) return;
    CCSBot_EquipKnife(self);
}

/* 178C80: CCSBot_EquipPistol */
void CCSBot_EquipPistol(CCSBot *self)
{
    if (cv_bot_allow_pistols.value > 0 && !CCSBot_IsUsingPistol(self)) CCSBot_DoEquip(self, self->m_rgpPlayerItems[WEAPON_SLOT_PISTOL]);
}

/* 178CD0: CCSBot_EquipKnife */
void CCSBot_EquipKnife(CCSBot *self)
{
    if (CCSBot_IsUsingKnife(self)) return;
    CBasePlayerWeapon *knife = self->m_rgpPlayerItems[WEAPON_SLOT_KNIFE];
    if (knife) SelectWeapon(self, knife);
}

/* 178D00: CCSBot_EquipGrenade - returns false if we have none (snipers never use them) */
bool CCSBot_EquipGrenade(CCSBot *self, bool noSmoke)
{
    if (CCSBot_IsSniper(self)) return false;
    if (CCSBot_IsUsingGrenade(self)) return true;
    CBasePlayerWeapon *grenade = self->m_rgpPlayerItems[WEAPON_SLOT_GRENADE];
    if (!grenade || (noSmoke && grenade->m_iId == WEAPON_SMOKEGRENADE)) return false;
    SelectWeapon(self, grenade);
    return true;
}

/* 178D60: CCSBot_IsUsingKnife */
bool CCSBot_IsUsingKnife(CCSBot *self) { return ActiveWeaponIs(self, WEAPON_KNIFE); }

/* 178D80: CCSBot_IsUsingPistol */
bool CCSBot_IsUsingPistol(CCSBot *self)
{
    if (!self->m_pActiveItem) return false;
    switch (ActiveWeapon(self)->m_iId) {
    case WEAPON_P228:
    case WEAPON_ELITE:
    case WEAPON_FIVESEVEN:
    case WEAPON_USP:
    case WEAPON_GLOCK18:
    case WEAPON_DEAGLE:
        return true;
    }
    return false;
}

/* 178DC0: CCSBot_IsUsingGrenade */
bool CCSBot_IsUsingGrenade(CCSBot *self) { return ActiveWeaponIs(self, WEAPON_FLASHBANG) || ActiveWeaponIs(self, WEAPON_SMOKEGRENADE) || ActiveWeaponIs(self, WEAPON_HEGRENADE); }

/* 178DF0: CCSBot_ThrowGrenade - look at the target and let go */
void CCSBot_ThrowGrenade(CCSBot *self, const float *target)
{
    if (!CCSBot_IsUsingGrenade(self)) return;
    CCSBot_SetLookAt(self, "GrenadeThrow", target, PRIORITY_HIGH, 1.5f, true, 2.0f);
    V_CBot_ClearPrimaryAttack(self);
}
