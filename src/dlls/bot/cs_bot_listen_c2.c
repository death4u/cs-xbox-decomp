/* cs_bot_listen_c2.c - CCSBot, reacting to noises (decompiled from default.xbe; ReGameDLL cs_bot_listen.cpp) */
#include "cs_bot_c2.h"

/* 1783B0: CCSBot_ShouldInvestigateNoise - decide whether to go and look; retNoiseDist gets the distance */
bool CCSBot_ShouldInvestigateNoise(CCSBot *self, float *retNoiseDist)
{
    if (!CCSBot_IsWellPastSafe(self) || CCSBot_GetDisposition(self) != ENGAGE_AND_INVESTIGATE) return false;
    if (!CCSBot_IsNoiseHeard(self)) return false;
    /* only check once in a while */
    if (gpGlobals->time - self->m_noiseCheckTimestamp < 0.25f) return false;
    self->m_noiseCheckTimestamp = gpGlobals->time;

    vec3_t toNoise;
    VectorSubtract(self->m_noisePosition, self->pev->origin, toNoise);
    float noiseDist = Length(toNoise);
    if (fabs_(toNoise[2]) > 120.0f) {
        /* above or below us: the way there may be much longer */
        PathCost cost = {self, SAFEST_ROUTE};
        float travelDist = NavAreaTravelDistance(self->m_lastKnownArea, self->m_noiseArea, &cost);
        if (travelDist < 0 || travelDist > 1500.0f) return false;
        if (noiseDist < travelDist) noiseDist = travelDist;
    }
    /* if we are hiding, only react to close noises */
    if (CCSBot_IsAtHidingSpot(self) && (xreal)self->m_aggression * 400.0f + 100.0f < noiseDist) return false;

    /* the farther away, and the more friends are alive, the less we care */
    float chance = 1.0f - (xreal)noiseDist * 0.0005f;
    if (CBot_GetFriendsRemaining(self) >= 3) {
        xreal friendFactor = CBot_GetFriendsRemaining(self) * (xreal)0.05f;
        if (friendFactor > 0.5f) friendFactor = 0.5f;
        chance -= friendFactor;
    }
    if (!(g_engfuncs.pfnRandomFloat(0, 1.0f) <= chance)) return false;
    if (retNoiseDist) *retNoiseDist = noiseDist;
    return true;
}

/* 1785D0: CCSBot_CanSeeNoisePosition */
bool CCSBot_CanSeeNoisePosition(CCSBot *self)
{
    TraceResult result;
    vec3_t noise;
    VectorSet(noise, self->m_noisePosition[0], self->m_noisePosition[1], self->m_noisePosition[2] + 36.0f);
    UTIL_TraceLine(CCSBot_GetEyePosition(self), noise, ignore_monsters | ignore_glass, ENT(self->pev), &result);
    return result.flFraction == 1.0f;
}

/* 178680: CCSBot_CanHearNearbyEnemyGunfire - within range (0 or less = any range) */
bool CCSBot_CanHearNearbyEnemyGunfire(CCSBot *self, float range)
{
    vec3_t toNoise, toEnemy;
    if (gpGlobals->time - self->m_noiseTimestamp > 0.5f || self->m_noisePriority != PRIORITY_HIGH) return false;
    if (range > 0) {
        VectorSubtract(self->pev->origin, self->m_noisePosition, toNoise);
        if (Vector_IsLengthGreaterThan(toNoise, range)) return false;
    }
    if (!CCSBot_CanSeeNoisePosition(self)) return false;
    /* if we fight already, gunfire only matters if it is closer than our enemy */
    if (self->m_isAttacking && EHANDLE_IsValid(&self->m_enemy)) {
        VectorSubtract(self->m_noisePosition, self->pev->origin, toNoise);
        VectorSubtract(EHANDLE_Get(&self->m_enemy)->pev->origin, self->pev->origin, toEnemy);
        float noiseDistSq = Vector_LengthSquared(toNoise);
        if (Vector_LengthSquared(toEnemy) - 100.0f * 100.0f < noiseDistSq) return false;
    }
    return true;
}
