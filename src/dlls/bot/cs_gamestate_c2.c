/* cs_gamestate_c2.c - what a bot knows about hostages and important enemies (decompiled from default.xbe; compare ReGameDLL cs_gamestate.cpp) */
#include "cs_bot_c2.h"

static inline CHostage *FindNextHostage(CHostage *hostage)
{
    edict_t *ed = g_engfuncs.pfnFindEntityByString(hostage ? ENT(hostage->pev) : NULL, "classname", "hostage_entity");
    return ed && g_engfuncs.pfnEntOffsetOfPEntity(ed) ? (CHostage *)PRIVATE(ed) : NULL;
}
static inline bool IsNullEdict(CHostage *hostage)
{
    edict_t *ed = ENT(hostage->pev);
    return !ed || g_engfuncs.pfnEntOffsetOfPEntity(ed) == 0;
}
static inline bool IsFollowingSomeone(CHostage *hostage) { return EHandle_IsValid(&hostage->m_hTargetEnt) && hostage->m_State == HOSTAGE_FOLLOW; }
static inline bool IsDead(CHostage *hostage) { return hostage->pev->deadflag == DEAD_DEAD || hostage->pev->deadflag == DEAD_RESPAWNABLE; }

/* 179AD0: CCSBot_GetClosestFreeHostage */
CHostage *CCSBot_GetClosestFreeHostage(CCSBot *self, bool mustBeVisible)
{
    CHostage *closest = NULL;
    float closeRange = 999999999.0f;
    for (CHostage *hostage = FindNextHostage(NULL); hostage; hostage = FindNextHostage(hostage)) {
        if (IsNullEdict(hostage)) break;
        if (IsFollowingSomeone(hostage) || IsDead(hostage)) continue;
        vec3_t pos;
        VectorSet(pos, hostage->pev->origin[0], hostage->pev->origin[1], hostage->pev->origin[2] + 54.0f);
        float range = Distance(pos, self->pev->origin);
        if (!(range < closeRange)) continue;
        if (mustBeVisible && !CCSBot_IsVisible(self, hostage->pev->origin, false)) continue;
        closeRange = range;
        closest = hostage;
    }
    return closest;
}

/* 179C60: GetRandomFreeHostage */
CHostage *GetRandomFreeHostage(void)
{
    enum { MAX_HOSTAGES = 4 };
    CHostage *freeHostage[MAX_HOSTAGES];
    int count = 0;
    for (CHostage *hostage = FindNextHostage(NULL); hostage; hostage = FindNextHostage(hostage)) {
        if (IsNullEdict(hostage)) break;
        if (IsFollowingSomeone(hostage) || IsDead(hostage)) continue;
        freeHostage[count++] = hostage;
        if (count == MAX_HOSTAGES) break;
    }
    return count ? freeHostage[g_engfuncs.pfnRandomLong(0, count - 1)] : NULL;
}

/* 179D60: CCSBot_UpdateHostageEscortCount - how many hostages follow us? */
void CCSBot_UpdateHostageEscortCount(CCSBot *self)
{
    if (self->m_hostageEscortCount == 0 || gpGlobals->time - self->m_hostageEscortCountTimestamp < 1.0f) return;
    self->m_hostageEscortCountTimestamp = gpGlobals->time;
    self->m_hostageEscortCount = 0;
    for (CHostage *hostage = FindNextHostage(NULL); hostage; hostage = FindNextHostage(hostage)) {
        if (IsNullEdict(hostage)) break;
        if (!IsDead(hostage) && (void *)EHandle_Get(&hostage->m_hTargetEnt) == self && hostage->m_State == HOSTAGE_FOLLOW) self->m_hostageEscortCount++;
    }
}

/* 179E80: CCSBot_GetImportantEnemy - the closest enemy that matters for the scenario (VIP, bomb carrier, rescuer) */
CBasePlayer *CCSBot_GetImportantEnemy(CCSBot *self, bool checkVisibility)
{
    CBasePlayer *nearEnemy = NULL;
    float nearDistSq = 999999999.0f;
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex(i);
        if (!UTIL_IsValidEntity(player) || FStrEq(STRING(player->pev->netname), "")) continue;
        if (!V_CBaseEntity_IsPlayer(player) || !V_CBaseEntity_IsAlive(player) || player->m_iTeam == self->m_iTeam) continue;
        if (!V_CCSBotManager_IsImportantPlayer(TheBots, player)) continue;
        vec3_t delta;
        VectorSubtract(self->pev->origin, player->pev->origin, delta);
        float distSq = DotProduct(delta, delta);
        if (!(distSq < nearDistSq)) continue;
        if (checkVisibility && !CCSBot_IsPlayerVisible(self, player, true, NULL)) continue;
        nearDistSq = distSq;
        nearEnemy = player;
    }
    return nearEnemy;
}

/* 17A040: CCSBot_IsHurrying - the bomb ticks, or all our hostages are being rescued */
bool CCSBot_IsHurrying(CCSBot *self)
{
    if (TheBots->m_gameScenario == SCENARIO_DEFUSE_BOMB && TheBots->m_isBombPlanted) return true;
    return TheBots->m_gameScenario == SCENARIO_RESCUE_HOSTAGES && self->m_iTeam == TERRORIST && !GetRandomFreeHostage();
}

/* 17A240: RetreatSpotFunctor_Call - collect the hiding spots of the area that no enemy sees; returns false if full */
bool RetreatSpotFunctor_Call(RetreatSpotFunctor *self, CNavArea *area)
{
    enum { MAX_SPOTS = 256 };
    for (HidingSpot **p = area->m_hidingSpotBegin; p != area->m_hidingSpotEnd; p++) {
        if (self->count >= MAX_SPOTS) break;
        float *pos = (*p)->m_pos;
        CCSBot *me = self->me;
        if (self->range > 0) {
            vec3_t delta;
            VectorSubtract(pos, me->pev->origin, delta);
            if ((xreal)self->range * self->range < DotProduct(delta, delta)) continue;
        }
        /* do not use a spot somebody already occupies */
        float distance;
        CBasePlayer *player = UTIL_GetClosestPlayer(pos, &distance);
        if (player && (void *)player != me && distance < 50.0f) continue;
        /* nor one the enemy sees or is closest to */
        vec3_t eye;
        VectorSet(eye, pos[0], pos[1], pos[2] + 36.0f);
        if (UTIL_IsVisibleToTeam(eye, me->m_iTeam == TERRORIST ? CT : TERRORIST)) continue;
        player = UTIL_GetClosestPlayer(pos, NULL);
        if (player && player->m_iTeam != me->m_iTeam) continue;
        self->spot[self->count++] = pos;
    }
    return self->count != MAX_SPOTS;
}

/* 17A390: FindNearbyRetreatSpot */
float *FindNearbyRetreatSpot(CCSBot *me, float maxRange)
{
    if (!me->m_lastKnownArea) return NULL;
    RetreatSpotFunctor collector;
    collector.me = me;
    collector.range = maxRange;
    collector.count = 0;
    SearchSurroundingAreas_Retreat(me->m_lastKnownArea, me->pev->origin, &collector, maxRange);
    if (!collector.count) return NULL;
    return collector.spot[g_engfuncs.pfnRandomLong(0, collector.count - 1)];
}

/* 16F0D0: CHostage_IsFollowingSomeone */
bool CHostage_IsFollowingSomeone(CHostage *self) { return EHandle_IsValid(&self->m_hTargetEnt) && self->m_State == HOSTAGE_FOLLOW; }
