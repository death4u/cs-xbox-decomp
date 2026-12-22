/* cs_bot_c2.c - CCSBot, small queries (decompiled from default.xbe; ReGameDLL cs_bot.h, cs_bot.cpp) */
#include "cs_bot_c2.h"

/* 171E20: CBot_IsActiveWeaponReloading */
bool CBot_IsActiveWeaponReloading(CBot *self)
{
    CBasePlayerWeapon *weapon = self->m_pActiveItem;
    return weapon && (weapon->m_fInReload || weapon->m_fInSpecialReload);
}

static inline void MakePlayerVectors(CBasePlayer *player)
{
    vec3_t angles;
    VectorAdd(player->pev->v_angle, player->pev->punchangle, angles);
    UTIL_MakeVectors(angles);
}

/* 171E50: CBot_IsPlayerFacingMe */
bool CBot_IsPlayerFacingMe(void *self, CBasePlayer *pOther)
{
    CBasePlayer *me = self;
    vec3_t toOther;
    VectorSubtract(pOther->pev->origin, me->pev->origin, toOther);
    MakePlayerVectors(pOther);
    return (xreal)gpGlobals->v_forward[0] * toOther[0] + (xreal)gpGlobals->v_forward[1] * toOther[1] < 0;
}

/* 171F00: CBot_IsPlayerLookingAtMe */
bool CBot_IsPlayerLookingAtMe(void *self, CBasePlayer *pOther)
{
    CBasePlayer *me = self;
    vec3_t toOther;
    VectorSubtract(pOther->pev->origin, me->pev->origin, toOther);
    Vector_NormalizeInPlace(toOther);
    MakePlayerVectors(pOther);
    return (xreal)gpGlobals->v_forward[0] * toOther[0] + (xreal)gpGlobals->v_forward[1] * toOther[1] < -0.9f;
}

/* 1720D0: CCSBot_GetSurpriseDelay */
float CCSBot_GetSurpriseDelay(CCSBot *self) { return gpGlobals->time - self->m_surpriseTimestamp < 5.0f ? self->m_surpriseDelay : 0; }

/* 172100: CCSBot_SetTask */
void CCSBot_SetTask(CCSBot *self, int task, void *pEntity)
{
    self->m_task = task;
    EHandle_Set(&self->m_taskEntity, pEntity);
}

/* 172140: CCSBot_IsNoiseHeard - only after the reaction time */
bool CCSBot_IsNoiseHeard(CCSBot *self) { return self->m_noiseTimestamp > 0 && gpGlobals->time - self->m_noiseTimestamp >= self->m_reactionTime; }

/* 172180: CCSBot_GetEnemy */
CBasePlayer *CCSBot_GetEnemy(CCSBot *self) { return (CBasePlayer *)EHandle_Get(&self->m_enemy); }

/* 1721A0: CCSBot_IsLookingAtSpot - with at least the given priority */
bool CCSBot_IsLookingAtSpot(CCSBot *self, int pri) { return self->m_lookAtSpotState != NOT_LOOKING_AT_SPOT && self->m_lookAtSpotPriority >= pri; }

/* 1721C0: CCSBot_IsViewMoving */
bool CCSBot_IsViewMoving(CCSBot *self, float angleVelThreshold)
{
    if (self->m_lookYawVel < angleVelThreshold && self->m_lookYawVel > -angleVelThreshold && self->m_lookPitchVel < angleVelThreshold && self->m_lookPitchVel > -angleVelThreshold) return false;
    return true;
}

/* 172220: CCSBot_IsEnemyPartVisible */
bool CCSBot_IsEnemyPartVisible(CCSBot *self, byte part) { return self->m_isEnemyVisible && (self->m_visibleEnemyParts & part); }

/* 172250: CCSBot_GetZoomLevel */
int CCSBot_GetZoomLevel(CCSBot *self)
{
    if (self->m_iFOV > 60.0f) return NO_ZOOM;
    if (self->m_iFOV > 25.0f) return LOW_ZOOM;
    return HIGH_ZOOM;
}

/* 172280: CCSBot_GetFeetZ */
float CCSBot_GetFeetZ(CCSBot *self) { return self->pev->origin[2] - (self->m_isCrouching ? 18.0f : 36.0f); }

/* 1722B0: CCSBot_IsAwareOfEnemyDeath - did we notice that our enemy died? */
bool CCSBot_IsAwareOfEnemyDeath(CCSBot *self)
{
    if (!EHandle_IsValid(&self->m_enemy)) return true;
    if (V_CBaseEntity_IsAlive(EHandle_Get(&self->m_enemy))) return false;
    return 1.0f - (xreal)self->m_skill < (xreal)gpGlobals->time - self->m_enemyDeathTimestamp;
}

/* 172320: CCSBot_IsNotMoving */
bool CCSBot_IsNotMoving(CCSBot *self) { return DotProduct(self->pev->velocity, self->pev->velocity) < 100.0f; }

/* 172360: CCSBot_GetEyePosition */
float *CCSBot_GetEyePosition(CCSBot *self)
{
    VectorAdd(self->pev->origin, self->pev->view_ofs, self->m_eyePos);
    return self->m_eyePos;
}
