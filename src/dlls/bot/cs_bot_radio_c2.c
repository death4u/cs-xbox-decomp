/* cs_bot_radio_c2.c - CCSBot, obeying radio messages (decompiled from default.xbe; ReGameDLL cs_bot_radio.cpp) */
#include "cs_bot_c2.h"

static inline void ScheduleRadioResponse(CCSBot *self, int event, float delay)
{
    self->m_radioResponse = event;
    self->m_radioResponseTimestamp = gpGlobals->time + delay;
}

/* the radio message says that a bomb zone is clear: note it.  Returns false if it was sent from outside of all zones. */
static inline bool MarkBombZoneClear(CCSBot *self)
{
    const float *pos = self->m_radioPosition;
    if (TheBots->m_gameScenario != SCENARIO_DEFUSE_BOMB || self->m_iTeam != CT || !TheBots->m_isBombPlanted) return false;
    for (int i = 0; i < TheBots->m_zoneCount; i++) {
        CBaseEntity *zone = TheBots->m_zone[i].m_entity;
        const float *lo = zone->pev->absmin, *hi = zone->pev->absmax;
        if (pos[0] >= lo[0] && pos[0] <= hi[0] && pos[1] >= lo[1] && pos[1] <= hi[1] && pos[2] >= lo[2] && pos[2] <= hi[2] && self->m_zoneClearTimestamp[i] < TheBots->m_bombPlantTimestamp) {
            self->m_zoneClearTimestamp[i] = gpGlobals->time;
            if (self->m_task == FIND_TICKING_BOMB) CCSBot_Idle(self);           /* search elsewhere */
            return true;
        }
    }
    return false;
}

/* 174D00: CCSBot_RespondToRadioCommands */
void CCSBot_RespondToRadioCommands(CCSBot *self)
{
    /* send a response we have scheduled */
    if (self->m_radioResponse && self->m_radioResponseTimestamp <= gpGlobals->time) CCSBot_SendRadioMessage(self, self->m_radioResponse);

    int command = self->m_lastRadioCommand;
    if (command == EVENT_INVALID) return;
    /* too busy */
    if (self->m_isAttacking || self->m_state == &self->m_defuseBombState || self->m_task == PLANT_BOMB || self->m_task == RESCUE_HOSTAGES || CCSBot_IsUsingGrenade(self) || CCSBot_IsSniping(self)) goto done;

    /* wait a moment: the less aggressive, the longer */
    xreal respondTime = (1.0f - (xreal)self->m_aggression) * 2.0f + 1.0f;
    if (self->m_isRogue) respondTime += 3.0f;
    if ((xreal)gpGlobals->time - self->m_lastRadioRecievedTimestamp < respondTime) return;

    /* rogues listen to no one */
    if (self->m_isRogue) {
        if (IsRadioCommand(command)) CCSBot_SendRadioMessage(self, EVENT_RADIO_NEGATIVE);
        goto done;
    }
    CBasePlayer *player = (CBasePlayer *)EHANDLE_Get(&self->m_radioSubject);
    if (!player) return;

    switch (command) {
    case EVENT_RADIO_REPORT_IN_TEAM:
        if (gpGlobals->time - self->m_lastSawEnemyTimestamp < 10.0f) ScheduleRadioResponse(self, EVENT_RADIO_ENEMY_SPOTTED, 0);
        else ScheduleRadioResponse(self, EVENT_RADIO_SECTOR_CLEAR, 3.0f);
        goto done;

    case EVENT_RADIO_FOLLOW_ME:
        CCSBot_Follow(self, player);
        break;

    case EVENT_RADIO_COVER_ME:
    case EVENT_RADIO_HOLD_THIS_POSITION:
        CCSBot_SetTask(self, HOLD_POSITION, NULL);
        CCSBot_HideNearArea(self, CNavAreaGrid_GetNearestNavArea(&TheNavAreaGrid, self->m_radioPosition, false), -1.0f, 750.0f, false);
        break;

    case EVENT_RADIO_GO_GO_GO:
    case EVENT_RADIO_STORM_THE_FRONT:
        CCSBot_SetState(self, &self->m_huntState);
        break;

    case EVENT_RADIO_TAKING_FIRE:
    case EVENT_RADIO_NEED_BACKUP:
        CCSBot_MoveTo(self, self->m_radioPosition, FASTEST_ROUTE);
        break;

    case EVENT_RADIO_GET_OUT_OF_THERE:
        if (!TheBots->m_isBombPlanted) goto done;
        CCSBot_EscapeFromBomb(self);
        break;

    case EVENT_RADIO_ENEMY_SPOTTED: {
        /* go there if we have hunted without success for long, are close enough, or few are left */
        xreal huntTime = 20.0f - (xreal)self->m_aggression * 10.0f;
        if (!(self->m_state == &self->m_huntState && (xreal)gpGlobals->time - self->m_stateTimestamp > huntTime)) {
            if (self->m_state == &self->m_hideState && !(g_engfuncs.pfnRandomFloat(0, 100.0f) < 50.0f)) goto done;
            if (CBot_GetEnemiesRemaining(self) != 1 && CBot_GetFriendsRemaining(self) > 2) {
                CNavArea *area = CNavAreaGrid_GetNearestNavArea(&TheNavAreaGrid, self->m_radioPosition, false);
                PathCost cost = {self, SAFEST_ROUTE};
                if (!area || !(NavAreaTravelDistance(self->m_lastKnownArea, area, &cost) < 2500.0f)) goto done;
            } else {
                vec3_t toPlayer;
                VectorSubtract(player->pev->origin, self->pev->origin, toPlayer);
                if (!Vector_IsLengthGreaterThan(toPlayer, 1500.0f)) goto done;
            }
        }
        CCSBot_MoveTo(self, self->m_radioPosition, FASTEST_ROUTE);
        break;
    }
    case EVENT_RADIO_SECTOR_CLEAR:
        if (!MarkBombZoneClear(self)) goto done;
        break;

    default:
        return;
    }

    /* roger that */
    CCSBot_SendRadioMessage(self, EVENT_RADIO_AFFIRMATIVE);
    if (IsRadioCommand(self->m_lastRadioCommand) && CCSBot_IsUsingGrenade(self)) CCSBot_EquipBestWeapon(self);
done:
    self->m_lastRadioCommand = EVENT_INVALID;
}
