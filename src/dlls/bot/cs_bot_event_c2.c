/* cs_bot_event_c2.c - CCSBot, reacting to game events (decompiled from default.xbe; ReGameDLL cs_bot_event.cpp) */
#include "cs_bot_c2.h"

static inline void IncreaseMorale(CCSBot *self) { if (self->m_morale < MORALE_EXCELLENT) self->m_morale++; }
static inline void DecreaseMorale(CCSBot *self) { if (self->m_morale > MORALE_TERRIBLE) self->m_morale--; }

/* a player died (player: the victim) */
static inline void OnPlayerDied(CCSBot *self, CBasePlayer *player, CBaseEntity *pOther)
{
    CBaseEntity *killer = V_CBaseEntity_IsPlayer(pOther) ? pOther : NULL;
    if ((void *)killer == self) self->m_lastVictimID = ENTINDEX_Entity(player);
    if (player->m_iTeam != self->m_iTeam) return;

    /* a friend: reconsider what we are doing */
    if (self->m_state == &self->m_huntState) {
        CBot_PrintIfWatched(self, "Rethinking hunt due to teammate death\n");
        CCSBot_Idle(self);
    } else if (self->m_state == &self->m_moveToState) {
        CBot_PrintIfWatched(self, "Rethinking move-to due to teammate death\n");
        CCSBot_Idle(self);
    } else if (self->m_isAttacking && gpGlobals->time - self->m_lastSawEnemyTimestamp > 1.0f) {
        CBot_PrintIfWatched(self, "Rethinking my attack due to teammate death\n");
        CountdownTimer_Start(&self->m_ignoreEnemiesTimer, 1.0f);
        CCSBot_SetTask(self, MOVE_TO_LAST_KNOWN_ENEMY_POSITION, CCSBot_GetEnemy(self));
        CCSBot_MoveTo(self, self->m_lastEnemyPosition, SAFEST_ROUTE);
    }
}

/* range and priority of the noise an event makes; returns false if we do not listen to it */
static inline bool GetNoiseOfEvent(CCSBot *self, int event, CBasePlayer *player, float *range, int *priority)
{
    const float infinite = 99999.0f;
    switch (event) {
    case EVENT_WEAPON_FIRED: {
        CBasePlayerWeapon *weapon = player->m_pActiveItem;
        if (!weapon) return false;
        *priority = PRIORITY_HIGH;
        switch (weapon->m_iId) {
        case 2:
        case WEAPON_HEGRENADE:
        case WEAPON_C4:
        case WEAPON_SMOKEGRENADE:
        case WEAPON_FLASHBANG:
            return false;
        case WEAPON_KNIFE: *range = 1000.0f; return true;
        case WEAPON_AWP: *range = infinite; return true;
        default: *range = 2000.0f; return true;
        }
    }
    case EVENT_HE_GRENADE_EXPLODED: *range = infinite; *priority = PRIORITY_HIGH; return true;
    case EVENT_FLASHBANG_GRENADE_EXPLODED:
    case EVENT_SMOKE_GRENADE_EXPLODED: *range = 1000.0f; *priority = PRIORITY_LOW; return true;
    case EVENT_GRENADE_BOUNCED: *range = 500.0f; *priority = PRIORITY_LOW; return true;
    case EVENT_DOOR:
    case EVENT_BREAK_GLASS:
    case EVENT_BREAK_WOOD:
    case EVENT_BREAK_METAL:
    case EVENT_BREAK_FLESH:
    case EVENT_BREAK_CONCRETE: *range = 1100.0f; *priority = PRIORITY_MEDIUM; return true;
    case EVENT_WEAPON_RELOADED:
    case EVENT_PLAYER_FOOTSTEP:
    case EVENT_PLAYER_LANDED_FROM_HEIGHT: *range = 1100.0f; *priority = PRIORITY_LOW; return true;
    case EVENT_HOSTAGE_USED: {
        /* CTs are taking a hostage: terrorists care */
        vec3_t toPlayer;
        if (self->m_iTeam != TERRORIST) return false;
        *range = 1200.0f;
        *priority = PRIORITY_MEDIUM;
        VectorSubtract(player->pev->origin, self->pev->origin, toPlayer);
        if (Vector_Length(toPlayer) >= 1200.0f) return false;
        if (CCSBot_GetClosestFreeHostage(self, true) || self->m_task == GUARD_HOSTAGE_RESCUE_ZONE) return true;
        /* our hostages are gone: guard an escape zone or chase them */
        if (g_engfuncs.pfnRandomFloat(0, 100.0f) < 33.3f && CCSBot_GuardRandomZone(self, 500.0f)) {
            CCSBot_SetTask(self, GUARD_HOSTAGE_RESCUE_ZONE, NULL);
            CBot_PrintIfWatched(self, "Trying to beat them to an escape zone!\n");
        } else {
            CCSBot_SetTask(self, SEEK_AND_DESTROY, NULL);
            V_CBot_StandUp(self);
            V_CBot_Run(self);
            CCSBot_MoveTo(self, player->pev->origin, FASTEST_ROUTE);
        }
        return true;
    }
    }
    return false;
}

/* 175340: CCSBot_OnEvent */
void CCSBot_OnEvent(CCSBot *self, int event, CBaseEntity *pEntity, CBaseEntity *pOther)
{
    vec3_t delta;

    /* morale adjustments happen even for dead players */
    switch (event) {
    case EVENT_TERRORISTS_WIN:
        if (self->m_iTeam == CT) DecreaseMorale(self);
        else IncreaseMorale(self);
        return;
    case EVENT_CTS_WIN:
        if (self->m_iTeam == CT) IncreaseMorale(self);
        else DecreaseMorale(self);
        return;
    case EVENT_ROUND_DRAW:
        return;
    }
    if (!V_CBaseEntity_IsAlive(self)) return;
    CBasePlayer *player = pEntity && V_CBaseEntity_IsPlayer(pEntity) ? (CBasePlayer *)pEntity : NULL;

    /* if we saw our friend die, attack the killer */
    if (!self->m_isAttacking && (CCSBot_GetDisposition(self) == ENGAGE_AND_INVESTIGATE || CCSBot_GetDisposition(self) == OPPORTUNITY_FIRE) && event == EVENT_PLAYER_DIED) {
        CBasePlayer *killer = (CBasePlayer *)pOther;
        if (player->m_iTeam == self->m_iTeam && killer && V_CBaseEntity_IsPlayer(killer) && killer->m_iTeam != self->m_iTeam && CCSBot_IsVisible(self, player->pev->origin, false)) {
            CBot_PrintIfWatched(self, "Attacking our friend's killer!\n");
            CCSBot_Attack(self, killer);
            return;
        }
    }

    switch (event) {
    case EVENT_PLAYER_DIED:
        OnPlayerDied(self, player, pOther);
        return;

    case EVENT_BOMB_PLANTED:
        if (self->m_iTeam == CT) CCSBot_Idle(self);
        V_CBot_OnEvent(self, EVENT_BOMB_BEEP, pOther, NULL);        /* the planting is heard like the first beep */
        return;

    case EVENT_BOMB_BEEP:
        VectorSubtract(self->pev->origin, pEntity->pev->origin, delta);
        if (Vector_LengthSquared(delta) < 1000.0f * 1000.0f && !self->m_plantedBomb) self->m_plantedBomb = pEntity;
        return;

    case EVENT_BOMB_DEFUSE_ABORTED:
        CBot_PrintIfWatched(self, "BOMB DEFUSE ABORTED\n");
        return;

    case EVENT_BOMB_DEFUSED:
    case EVENT_BOMB_EXPLODED:
        self->m_plantedBomb = NULL;
        return;
    }

    /* radio messages of our team */
    if (player && player->m_iTeam == self->m_iTeam && event > EVENT_START_RADIO_1 && event < EVENT_END_RADIO) {
        if (event == EVENT_RADIO_AFFIRMATIVE || event == EVENT_RADIO_NEGATIVE || event == EVENT_RADIO_REPORTING_IN) return;
        self->m_lastRadioCommand = event;
        self->m_lastRadioRecievedTimestamp = gpGlobals->time;
        EHANDLE_Set(&self->m_radioSubject, player);
        VectorCopy(player->pev->origin, self->m_radioPosition);
        return;
    }

    /* the rest are noises made by enemies */
    float range;
    int priority;
    if (!pEntity || !player || !CBot_IsEnemy(self, player)) return;
    if (!GetNoiseOfEvent(self, event, player, &range, &priority)) return;
    VectorSubtract(self->pev->origin, player->pev->origin, delta);
    float newNoiseDist = Vector_Length(delta);
    if (!(newNoiseDist < range)) return;

    if ((CBot_IsLocalPlayerWatchingMe(self) && cv_bot_debug.value == 3) || cv_bot_debug.value == 4)
        CBot_PrintIfWatched(self, "Heard noise (%sfrom %s, pri %s, time %3.1f)\n", event == EVENT_WEAPON_FIRED ? "Weapon fire " : "", STRING(player->pev->netname),
                            priority == PRIORITY_HIGH ? "HIGH" : priority == PRIORITY_MEDIUM ? "MEDIUM" : "LOW", gpGlobals->time);

    /* a sniper switches to the pistol if somebody comes close */
    if (event == EVENT_PLAYER_FOOTSTEP && CCSBot_IsUsingSniperRifle(self) && newNoiseDist < 300.0f) CCSBot_EquipPistol(self);

    /* a recent noise is only replaced by a closer one of at least the same priority */
    if (self->m_noiseTimestamp > 0 && gpGlobals->time - self->m_noiseTimestamp < 3.0f) {
        if (priority < self->m_noisePriority) return;
        VectorSubtract(self->pev->origin, self->m_noisePosition, delta);
        if (Vector_Length(delta) <= newNoiseDist) return;
    }
    CNavArea *area = CNavAreaGrid_GetNavArea(&TheNavAreaGrid, player->pev->origin, 120.0f);
    if (!area) {
        area = CNavAreaGrid_GetNearestNavArea(&TheNavAreaGrid, player->pev->origin, false);
        if (!area) {
            CBot_PrintIfWatched(self, "  *** Noise occurred off the nav mesh - ignoring!\n");
            return;
        }
    }
    self->m_noiseArea = area;
    self->m_noisePriority = priority;
    /* the farther away, the less exactly we can tell the position */
    float errorRadius = newNoiseDist * 0.2f;
    self->m_noisePosition[0] = g_engfuncs.pfnRandomFloat(-errorRadius, errorRadius) + player->pev->origin[0];
    self->m_noisePosition[1] = g_engfuncs.pfnRandomFloat(-errorRadius, errorRadius) + player->pev->origin[1];
    CNavArea_GetClosestPointOnArea(self->m_noiseArea, self->m_noisePosition, self->m_noisePosition);
    self->m_noiseTimestamp = gpGlobals->time;
}
