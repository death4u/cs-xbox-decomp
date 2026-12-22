/* cs_bot_statemachine_c2.c - CCSBot, changing between the behaviour states (decompiled from default.xbe; ReGameDLL cs_bot_statemachine.cpp) */
#include "cs_bot_c2.h"

static inline void StopAttacking(CCSBot *self)
{
    CBot_PrintIfWatched(self, "ATTACK END\n");
    V_BotState_OnExit((BotState *)&self->m_attackState, self);
    self->m_isAttacking = false;
}

/* 176800: CCSBot_SetState */
void CCSBot_SetState(CCSBot *self, void *state)
{
    BotState *old = self->m_state, *new = state;
    const char *oldName = old ? V_BotState_GetName(old) : "NULL";
    CBot_PrintIfWatched(self, "SetState: %s -> %s\n", oldName, V_BotState_GetName(new));
    if (self->m_isAttacking) StopAttacking(self);
    if (self->m_state) V_BotState_OnExit((BotState *)self->m_state, self);
    V_BotState_OnEnter(new, self);
    self->m_state = new;
    self->m_stateTimestamp = gpGlobals->time;
}

/* 176890: CCSBot_Idle */
void CCSBot_Idle(CCSBot *self)
{
    CCSBot_SetTask(self, SEEK_AND_DESTROY, NULL);
    CCSBot_SetState(self, &self->m_idleState);
}

/* 1768C0: CCSBot_EscapeFromBomb */
void CCSBot_EscapeFromBomb(CCSBot *self)
{
    CCSBot_SetTask(self, ESCAPE_FROM_BOMB, NULL);
    CCSBot_SetState(self, &self->m_escapeFromBombState);
}

/* 1768F0: CCSBot_Follow */
void CCSBot_Follow(CCSBot *self, void *player)
{
    CCSBot_SetTask(self, FOLLOW, NULL);
    EHandle_Set(&self->m_followState.m_leader, player);
    CCSBot_SetState(self, &self->m_followState);
}

/* 176950: CCSBot_UseEntity */
void CCSBot_UseEntity(CCSBot *self, void *entity)
{
    EHandle_Set(&self->m_useEntityState.m_entity, entity);
    CCSBot_SetState(self, &self->m_useEntityState);
}

/* 1769A0: CCSBot_HideNearArea - look for a hiding spot around the area (or around ourselves) */
void CCSBot_HideNearArea(CCSBot *self, CNavArea *searchFromArea, float duration, float hideRange, bool holdPosition)
{
    vec3_t source;
    DestroyPath(self);
    if (searchFromArea) VectorCopy(searchFromArea->m_center, source);
    else {
        searchFromArea = self->m_lastKnownArea;
        VectorCopy(self->pev->origin, source);
    }
    if (!searchFromArea) {
        CBot_PrintIfWatched(self, "Hide from area is NULL.\n");
        CCSBot_Idle(self);
        return;
    }
    self->m_hideState.m_searchFromArea = searchFromArea;
    self->m_hideState.m_range = hideRange;
    self->m_hideState.m_duration = duration;
    self->m_hideState.m_isHoldingPosition = holdPosition;

    const float *spot = FindNearbyHidingSpot(self, source, searchFromArea, hideRange, CCSBot_IsSniper(self), false);
    if (!spot) {
        CBot_PrintIfWatched(self, "No available hiding spots.\n");
        spot = self->pev->origin;       /* hide at our current position */
    }
    VectorCopy(spot, self->m_hideState.m_hidingSpot);
    if (!CCSBot_ComputePath(self, CNavAreaGrid_GetNavArea(&TheNavAreaGrid, spot, 120.0f), spot, FASTEST_ROUTE)) {
        CBot_PrintIfWatched(self, "Can't pathfind to hiding spot\n");
        CCSBot_Idle(self);
        return;
    }
    CCSBot_SetState(self, &self->m_hideState);
}

/* 176AE0: CCSBot_HideAtSpot */
void CCSBot_HideAtSpot(CCSBot *self, const float *hidingSpot, float duration, bool holdPosition)
{
    CNavArea *hideArea = CNavAreaGrid_GetNearestNavArea(&TheNavAreaGrid, hidingSpot, false);
    if (!hideArea) {
        CBot_PrintIfWatched(self, "Hiding spot off nav mesh\n");
        CCSBot_Idle(self);
        return;
    }
    DestroyPath(self);
    self->m_hideState.m_searchFromArea = hideArea;
    self->m_hideState.m_range = 750.0f;
    self->m_hideState.m_duration = duration;
    self->m_hideState.m_isHoldingPosition = holdPosition;
    VectorCopy(hidingSpot, self->m_hideState.m_hidingSpot);
    if (!CCSBot_ComputePath(self, hideArea, hidingSpot, FASTEST_ROUTE)) {
        CBot_PrintIfWatched(self, "Can't pathfind to hiding spot\n");
        CCSBot_Idle(self);
        return;
    }
    CCSBot_SetState(self, &self->m_hideState);
}

/* 176BD0: CCSBot_TryToRetreat */
bool CCSBot_TryToRetreat(CCSBot *self)
{
    const float *spot = FindNearbyRetreatSpot(self, 1000.0f);
    if (!spot) return false;
    CountdownTimer_Start(&self->m_ignoreEnemiesTimer, 10.0f);
    float hideTime = g_engfuncs.pfnRandomFloat(3.0f, 15.0f);
    V_CBot_StandUp(self);
    V_CBot_Run(self);
    CCSBot_HideAtSpot(self, spot, hideTime, false);
    CBot_PrintIfWatched(self, "Retreating to a safe spot!\n");
    return true;
}

/* 176C60: CCSBot_Attack */
void CCSBot_Attack(CCSBot *self, CBasePlayer *victim)
{
    vec3_t toEnemy, idealAngle;
    if (!victim || CBot_IsActiveWeaponReloading((CBot *)self)) return;
    if (!self->m_isAttacking) self->m_firstSawEnemyTimestamp = gpGlobals->time;
    CCSBot_SetEnemy(self, victim);
    if (self->m_isAttacking) return;

    /* if we are at a hiding spot, crouch there and hold it */
    if (CCSBot_IsAtHidingSpot(self)) self->m_attackState.m_crouchAndHold = g_engfuncs.pfnRandomFloat(0, 100.0f) < 60.0f;
    else self->m_attackState.m_crouchAndHold = false;
    CBot_PrintIfWatched(self, "ATTACK BEGIN (reaction time = %g (+ update time), surprise time = %g, attack delay = %g)\n", self->m_reactionTime, self->m_surpriseDelay, self->m_attackDelay);
    self->m_isAttacking = true;
    V_BotState_OnEnter((BotState *)&self->m_attackState, self);

    VectorCopy(victim->pev->origin, self->m_lastEnemyPosition);
    self->m_lastSawEnemyTimestamp = gpGlobals->time;
    self->m_aimSpreadTimestamp = gpGlobals->time;

    /* the farther we have to turn, the worse the first shots are aimed */
    VectorSubtract(victim->pev->origin, self->pev->origin, toEnemy);
    VectorAngles(toEnemy, idealAngle);
    xreal deltaYaw = fabs_((xreal)self->m_lookYaw - idealAngle[YAW]);
    while (deltaYaw > 180.0f) deltaYaw -= 360.0f;
    if (deltaYaw < 0) deltaYaw = -deltaYaw;
    float turn = deltaYaw * (float)(1.0f / 180.0f);
    CCSBot_SetAimOffset(self, self->m_skill / (turn + 1.0f));
    self->m_aimOffsetTimestamp = g_engfuncs.pfnRandomFloat(turn + 0.25f, 1.5f) + gpGlobals->time;
}

/* 177430: CCSBot_IsAtHidingSpot */
bool CCSBot_IsAtHidingSpot(CCSBot *self) { return self->m_state == &self->m_hideState && self->m_hideState.m_isAtSpot; }

/* 177450: CCSBot_MoveTo */
void CCSBot_MoveTo(CCSBot *self, const float *pos, int route)
{
    VectorCopy(pos, self->m_moveToState.m_goalPosition);
    self->m_moveToState.m_routeType = route;
    CCSBot_SetState(self, &self->m_moveToState);
}

/* 17A1D0: CCSBot_GuardRandomZone - pick a random bomb/rescue zone and hide near it */
bool CCSBot_GuardRandomZone(CCSBot *self, float range)
{
    CCSBotManager *bots = TheBots;
    if (!bots->m_zoneCount) return false;
    BotZone *zone = &bots->m_zone[g_engfuncs.pfnRandomLong(0, bots->m_zoneCount - 1)];
    if (!zone || !zone->m_areaCount) return false;
    CNavArea *area = zone->m_area[g_engfuncs.pfnRandomLong(0, zone->m_areaCount - 1)];
    if (!area) return false;
    CCSBot_HideNearArea(self, area, -1.0f, range, false);
    return true;
}
