/* cs_bot_idle_c2.c - behaviour states Idle (decide what to do next) and Hunt (decompiled from default.xbe; ReGameDLL states/cs_bot_idle.cpp, cs_bot_hunt.cpp) */
#include "cs_bot_c2.h"

static inline bool Chance(float percent) { return g_engfuncs.pfnRandomFloat(0, 100.0f) < percent; }
/* the lower our morale, the more likely we stay and guard something */
static inline bool IsMoraleLowEnoughToGuard(CCSBot *me) { return g_engfuncs.pfnRandomFloat(0, 100.0f) < (xreal)me->m_morale * -34.0f; }
static inline CNavArea *AreaOf(void *entity) { return CNavAreaGrid_GetNearestNavArea(&TheNavAreaGrid, ((CBaseEntity *)entity)->pev->origin, false); }
/* a knife out well after the start: walk, to be quiet */
static inline bool IsSneakingWithKnife(CCSBot *me) { return ActiveWeaponIs(me, WEAPON_KNIFE) && CCSBot_IsWellPastSafe(me) && !CCSBot_IsHurrying(me); }

static inline void GuardPlantedBomb(CCSBot *me, int task)
{
    CCSBot_SetTask(me, task, NULL);
    CCSBot_HideNearArea(me, CNavAreaGrid_GetNavArea(&TheNavAreaGrid, CCSBot_GetPlantedBombPosition(me), 120.0f), -1.0f, 750.0f, false);
}
static inline void GuardLooseBomb(CCSBot *me)
{
    CCSBot_SetTask(me, GUARD_LOOSE_BOMB, NULL);
    CCSBot_HideNearArea(me, TheBots->m_looseBombArea, -1.0f, 750.0f, false);
}

/* 1833A0: IdleState_OnEnter */
void IdleState_OnEnter(IdleState *self, CCSBot *me)
{
    DestroyPath(me);
    if (CCSBot_GetEnemy(me)) CCSBot_SetEnemy(me, NULL);
    if (IsSneakingWithKnife(me)) V_CBot_Walk(me);
    CCSBot_SetTask(me, SEEK_AND_DESTROY, NULL);
    SetDisposition(me, ENGAGE_AND_INVESTIGATE);
}

static inline void Hunt(CCSBot *me) { CCSBot_SetState(me, &me->m_huntState); }

static inline void SnipeAround(CCSBot *me)
{
    CCSBot_SetTask(me, MOVE_TO_SNIPER_SPOT, NULL);
    CNavArea *area = me->m_lastKnownArea;
    CCSBot_HideNearArea(me, area, g_engfuncs.pfnRandomFloat(10.0f, 30.0f), 2000.0f, false);
    SetDisposition(me, OPPORTUNITY_FIRE);
    CBot_PrintIfWatched(me, "Sniping!\n");
}
/* a sniper at a random spot of a zone; false if there is none */
static inline bool SnipeNearZone(CCSBot *me, const char *message)
{
    BotZone *zone = CCSBotManager_GetRandomZone(TheBots);
    CNavArea *area = zone ? BotZone_GetRandomArea(zone) : NULL;
    if (!area) return false;
    CCSBot_SetTask(me, MOVE_TO_SNIPER_SPOT, NULL);
    CCSBot_HideNearArea(me, area, -1.0f, 2000.0f, false);
    SetDisposition(me, OPPORTUNITY_FIRE);
    CBot_PrintIfWatched(me, message);
    return true;
}
static inline bool IsLoneSniperNow(CCSBot *me) { return CBot_GetFriendsRemaining(me) && CCSBot_IsSniper(me) && Chance(10.0f); }

/* ask the team to follow us, twice a minute at most */
static inline void SayFollowMe(CCSBot *me)
{
    if (CBot_GetFriendsRemaining(me) && GetRadioMessageInterval(me, EVENT_RADIO_FOLLOW_ME) > 30.0f) CCSBot_SendRadioMessage(me, EVENT_RADIO_FOLLOW_ME);
}

/* run to a random place of the closest (or, early in the round, of any) zone */
static inline bool RunToZone(CCSBot *me, BotZone *zone, int task)
{
    float *pos = zone ? BotZone_GetRandomPosition(zone) : NULL;
    if (!pos) return false;
    CCSBot_SetTask(me, task, NULL);
    V_CBot_Run(me);
    CCSBot_MoveTo(me, pos, SAFEST_ROUTE);
    SayFollowMe(me);
    return true;
}

static void IdleTerroristBomb(CCSBot *me, CCSBotManager *bots)
{
    if (me->m_bHasC4) {
        if (IsInBombZone(me)) {
            CCSBot_SetTask(me, PLANT_BOMB, NULL);
            CCSBot_SetState(me, &me->m_plantBombState);
            if (CBot_GetFriendsRemaining(me)) CCSBot_SendRadioMessage(me, EVENT_RADIO_COVER_ME);
            return;
        }
        if (!CCSBotManager_IsBombPlantTime(bots) || !RunToZone(me, CCSBotManager_GetClosestZoneByTravel(bots, me->m_lastKnownArea, me, SAFEST_ROUTE), PLANT_BOMB)) Hunt(me);
        return;
    }
    if (IsLoneSniperNow(me)) SnipeAround(me);
    else if (CCSBot_NoticeLooseBomb(me)) CCSBot_SetState(me, &me->m_fetchBombState);
    else if (!me->m_isRogue && bots->m_isBombPlanted && CCSBot_GetPlantedBombPosition(me)) GuardPlantedBomb(me, GUARD_TICKING_BOMB);
    else Hunt(me);
}

static void IdleCounterTerroristBomb(CCSBot *me, CCSBotManager *bots)
{
    if (bots->m_isBombPlanted) {
        const float *bomb = CCSBot_GetPlantedBombPosition(me);
        if (!bomb) {
            /* look at the zones that we have not cleared yet, each bot starting with another one */
            for (;;) {
                for (int i = 0; i < bots->m_zoneCount; i++) {
                    unsigned z = (unsigned)(me->m_id + i) % (unsigned)bots->m_zoneCount;
                    if (!(me->m_zoneClearTimestamp[z] < bots->m_bombPlantTimestamp)) continue;
                    const float *pos = BotZone_GetRandomPosition(&bots->m_zone[z]);
                    if (pos) {
                        CCSBot_SetTask(me, FIND_TICKING_BOMB, NULL);
                        CCSBot_MoveTo(me, pos, SAFEST_ROUTE);
                        return;
                    }
                }
                for (int i = 0; i < bots->m_zoneCount; i++) me->m_zoneClearTimestamp[i] = 0;    /* all clear, but it is somewhere: again */
            }
        }
        if (!bots->m_bombDefuser) {
            CCSBot_SetTask(me, DEFUSE_BOMB, NULL);
            SetDisposition(me, OPPORTUNITY_FIRE);
            CCSBot_MoveTo(me, bomb, SAFEST_ROUTE);
            return;
        }
        if (!me->m_isRogue) {
            GuardPlantedBomb(me, GUARD_BOMB_DEFUSER);
            return;
        }
    } else if (!me->m_isRogue && CCSBot_CanSeeLooseBomb(me)) {
        GuardLooseBomb(me);
        return;
    }

    if (CCSBot_IsSniper(me) && g_engfuncs.pfnRandomFloat(0, 100.0f) <= 75.0f && SnipeNearZone(me, "Sniping near bombsite\n")) return;
    if (!me->m_isRogue && !bots->m_isDefenseRushing && (CCSBot_IsSafe(me) || CCSBot_HasNotSeenEnemyForLongTime(me)) && IsMoraleLowEnoughToGuard(me)) {
        float guardRange = (xreal)(me->m_morale - MORALE_TERRIBLE) * 100.0f + 500.0f;
        BotZone *zone = CCSBotManager_GetRandomZone(bots);
        CNavArea *area = zone ? BotZone_GetRandomArea(zone) : NULL;
        if (area) {
            CBot_PrintIfWatched(me, "I'm guarding a bombsite\n");
            CCSBot_SetTask(me, GUARD_BOMB_ZONE, NULL);
            CCSBot_HideNearArea(me, area, -1.0f, guardRange, false);
            SetDisposition(me, OPPORTUNITY_FIRE);
            return;
        }
    }
    Hunt(me);
}

static void IdleTerroristHostages(CCSBot *me, CCSBotManager *bots)
{
    if (CCSBot_IsSniper(me) && g_engfuncs.pfnRandomFloat(0, 100.0f) <= 75.0f) {
        bool guardHostages = CCSBot_IsSafe(me) || g_engfuncs.pfnRandomFloat(0, 100.0f) <= 80.0f;
        CHostage *hostage = GetRandomFreeHostage();
        if (hostage && guardHostages) {
            CCSBot_SetTask(me, MOVE_TO_SNIPER_SPOT, NULL);
            CBot_PrintIfWatched(me, "Sniping near hostages\n");
            CCSBot_HideNearArea(me, AreaOf(hostage), -1.0f, 2000.0f, false);
            SetDisposition(me, OPPORTUNITY_FIRE);
            return;
        }
        if (CCSBot_GuardRandomZone(me, 2000.0f)) {
            CCSBot_SetTask(me, MOVE_TO_SNIPER_SPOT, NULL);
            CBot_PrintIfWatched(me, "Sniping near a rescue zone\n");
            SetDisposition(me, OPPORTUNITY_FIRE);
            return;
        }
    }
    if (me->m_isRogue || bots->m_isDefenseRushing) {
        Hunt(me);
        return;
    }

    CHostage *found = CCSBot_GetClosestFreeHostage(me, true);
    if (!CCSBot_IsSafe(me) && found) {
        CCSBot_SetTask(me, GUARD_HOSTAGES, NULL);
        CCSBot_HideNearArea(me, AreaOf(found), -1.0f, 750.0f, false);
        CBot_PrintIfWatched(me, "I'm guarding hostages I found\n");
        return;
    }
    CHostage *hostage = GetRandomFreeHostage();
    bool guardZone;
    if (!hostage) guardZone = Chance(40.0f);
    else {
        if ((!CCSBot_IsSafe(me) && !CCSBot_HasNotSeenEnemyForLongTime(me)) || !IsMoraleLowEnoughToGuard(me)) {
            Hunt(me);
            return;
        }
        if (Chance(90.0f)) {
            CCSBot_SetTask(me, GUARD_HOSTAGES, NULL);
            CBot_PrintIfWatched(me, "I'm guarding hostages\n");
            float guardRange = (xreal)(me->m_morale - MORALE_TERRIBLE) * 250.0f + 750.0f;
            CCSBot_HideNearArea(me, AreaOf(hostage), -1.0f, guardRange, false);
            SetDisposition(me, OPPORTUNITY_FIRE);
            return;
        }
        guardZone = true;
    }
    if (guardZone && CCSBot_GuardRandomZone(me, 500.0f)) {
        CCSBot_SetTask(me, GUARD_HOSTAGE_RESCUE_ZONE, NULL);
        CBot_PrintIfWatched(me, "I'm guarding a rescue zone\n");
        SetDisposition(me, OPPORTUNITY_FIRE);
        return;
    }
    Hunt(me);
}

static void IdleCounterTerroristHostages(CCSBot *me, CCSBotManager *bots)
{
    if (!me->m_hostageEscortCount && IsLoneSniperNow(me)) {
        SnipeAround(me);
        return;
    }
    if (!me->m_hostageEscortCount && CBot_GetFriendsRemaining(me) && (me->m_isRogue || Chance(33.3f))) {
        Hunt(me);
        return;
    }

    CHostage *hostage = CCSBot_GetClosestFreeHostage(me, false);
    BotZone *zone = NULL;
    CCSBot_SetGoalEntity(me, NULL);
    if (me->m_hostageEscortCount) zone = CCSBotManager_GetClosestZoneByTravel(bots, me->m_lastKnownArea, me, FASTEST_ROUTE);
    if (hostage) {
        /* escorting some already: get another one only if it is closer than the rescue zone */
        bool collect = true;
        if (me->m_hostageEscortCount && zone) {
            PathCost cost = {me, FASTEST_ROUTE}, cost2 = {me, FASTEST_ROUTE};
            float toZone = NavAreaTravelDistance(me->m_lastKnownArea, zone->m_area[0], &cost);
            CNavArea *here = me->m_lastKnownArea;
            float toHostage = NavAreaTravelDistance(here, AreaOf(hostage), &cost2);
            collect = !(toHostage < 0) && !(toZone < toHostage);
        }
        if (collect) {
            CCSBot_SetTask(me, COLLECT_HOSTAGES, NULL);
            V_CBot_Run(me);
            CCSBot_SetGoalEntity(me, hostage);
            CCSBot_MoveTo(me, hostage->pev->origin, SAFEST_ROUTE);
            CBot_PrintIfWatched(me, "I'm collecting hostages\n");
            return;
        }
    } else if (!zone) {
        Hunt(me);
        return;
    }
    CCSBot_SetTask(me, RESCUE_HOSTAGES, NULL);
    V_CBot_Run(me);
    SetDisposition(me, SELF_DEFENSE);
    CCSBot_MoveTo(me, BotZone_GetRandomPosition(zone), FASTEST_ROUTE);
    CBot_PrintIfWatched(me, "I'm rescuing hostages\n");
}

/* 183460: IdleState_OnUpdate - what to do now?  This state is only for one update; everything else leads back here */
void IdleState_OnUpdate(IdleState *self, CCSBot *me)
{
    if (!me->m_lastKnownArea && !CCSBot_StayOnNavMesh(me)) return;
    if (cv_bot_zombie.value > 0) {
        CCSBot_ResetStuckMonitor(me);
        return;
    }
    CCSBotManager *bots = TheBots;
    if (CCSBot_IsSafe(me) && !CCSBot_EquipGrenade(me, false) && me->m_skill > 0.33f) CCSBot_EquipKnife(me);     /* faster */

    switch (bots->m_gameScenario) {
    case SCENARIO_DEFUSE_BOMB:
        if (me->m_iTeam == TERRORIST) IdleTerroristBomb(me, bots);
        else IdleCounterTerroristBomb(me, bots);
        return;

    case SCENARIO_RESCUE_HOSTAGES:
        if (me->m_iTeam == TERRORIST) IdleTerroristHostages(me, bots);
        else IdleCounterTerroristHostages(me, bots);
        return;

    case SCENARIO_ESCORT_VIP:
        if (me->m_iTeam == TERRORIST) {
            if (CCSBot_IsSniper(me) && g_engfuncs.pfnRandomFloat(0, 100.0f) <= 75.0f && SnipeNearZone(me, "Sniping near escape zone\n")) return;
            if (!me->m_isRogue && !bots->m_isDefenseRushing && IsMoraleLowEnoughToGuard(me)) {
                BotZone *zone = CCSBotManager_GetRandomZone(bots);
                CNavArea *area = zone ? BotZone_GetRandomArea(zone) : NULL;
                if (area) {
                    CCSBot_SetTask(me, GUARD_VIP_ESCAPE_ZONE, NULL);
                    CBot_PrintIfWatched(me, "I'm guarding an escape zone\n");
                    CCSBot_HideNearArea(me, area, -1.0f, (xreal)(me->m_morale - MORALE_TERRIBLE) * 250.0f + 750.0f, false);
                    SetDisposition(me, OPPORTUNITY_FIRE);
                    return;
                }
            }
            Hunt(me);
            return;
        }
        if (me->m_bIsVIP) {
            BotZone *zone = GetElapsedRoundTime() < 20.0f ? CCSBotManager_GetRandomZone(bots) : CCSBotManager_GetClosestZoneByTravel(bots, me->m_lastKnownArea, me, SAFEST_ROUTE);
            if (!RunToZone(me, zone, VIP_ESCAPE)) Hunt(me);
            return;
        }
        break;
    }
    if (IsLoneSniperNow(me)) SnipeAround(me);
    else Hunt(me);
}

/* 184390: HuntState_OnEnter */
void HuntState_OnEnter(HuntState *self, CCSBot *me)
{
    if (IsSneakingWithKnife(me)) V_CBot_Walk(me);
    else V_CBot_Run(me);
    V_CBot_StandUp(me);
    SetDisposition(me, ENGAGE_AND_INVESTIGATE);
    CCSBot_SetTask(me, SEEK_AND_DESTROY, NULL);
    DestroyPath(me);
}

/* 184430: HuntState_OnUpdate - roam the map; the area our team has not been in for the longest time first */
void HuntState_OnUpdate(HuntState *self, CCSBot *me)
{
    CCSBotManager *bots = TheBots;
    if (gpGlobals->time - me->m_stateTimestamp > 30.0f) {
        CBot_PrintIfWatched(me, "Giving up hunting, and being a rogue\n");
        me->m_isRogue = false;
        CCSBot_Idle(me);
        return;
    }
    if (bots->m_gameScenario == SCENARIO_DEFUSE_BOMB) {
        if (me->m_iTeam == TERRORIST) {
            if (me->m_bHasC4 && (CCSBotManager_IsBombPlantTime(bots) || (IsInBombZone(me) && gpGlobals->time - me->m_lastSawEnemyTimestamp > 3.0f))) {
                CCSBot_Idle(me);
                return;
            }
            if (CCSBot_NoticeLooseBomb(me)) {
                CCSBot_SetState(me, &me->m_fetchBombState);
                return;
            }
            if (!me->m_isRogue && bots->m_isBombPlanted && CCSBot_GetPlantedBombPosition(me)) {
                GuardPlantedBomb(me, GUARD_TICKING_BOMB);
                return;
            }
        } else {
            if (!me->m_isRogue && CCSBot_CanSeeLooseBomb(me)) {
                GuardLooseBomb(me);
                return;
            }
            if (bots->m_isBombPlanted && (!me->m_isRogue || !bots->m_bombDefuser)) {
                CCSBot_Idle(me);
                return;
            }
        }
    } else if (bots->m_gameScenario == SCENARIO_RESCUE_HOSTAGES && me->m_iTeam == TERRORIST) {
        if (!GetRandomFreeHostage() && CCSBot_GuardRandomZone(me, 500.0f)) {
            CCSBot_SetTask(me, GUARD_HOSTAGE_RESCUE_ZONE, NULL);
            CBot_PrintIfWatched(me, "Trying to beat them to an escape zone!\n");
            SetDisposition(me, OPPORTUNITY_FIRE);
            return;
        }
        CHostage *hostage = CCSBot_GetClosestFreeHostage(me, true);
        if (!me->m_isRogue && !CCSBot_IsSafe(me) && hostage) {
            CCSBot_SetTask(me, GUARD_HOSTAGES, NULL);
            CCSBot_HideNearArea(me, AreaOf(hostage), -1.0f, 750.0f, false);
            CBot_PrintIfWatched(me, "I'm guarding hostages\n");
            return;
        }
    }

    if (CCSBot_ShouldInvestigateNoise(me, NULL)) {
        CCSBot_SetState(me, &me->m_investigateNoiseState);
        return;
    }
    CCSBot_UpdateLookAround(me);
    if (me->m_lastKnownArea != self->m_huntArea && CCSBot_UpdatePathMovement(me, true) == PROGRESSING) return;

    /* at the end of the path: next area */
    self->m_huntArea = NULL;
    float oldest = 0;
    int areaCount = 0;
    for (CNavArea *area = TheNavAreaListBegin; area != TheNavAreaListEnd; area++) {
        areaCount++;
        if (area->m_hi[0] - area->m_lo[0] < 150.0f || area->m_hi[1] - area->m_lo[1] < 150.0f) continue;
        xreal age = (xreal)gpGlobals->time - area->m_clearedTimestamp[me->m_iTeam - 1];
        if (age > oldest) {
            oldest = age;
            self->m_huntArea = area;
        }
    }
    /* (the original means to do this only if none is found: the area is in fact always random) */
    int which = g_engfuncs.pfnRandomLong(0, areaCount - 1);
    for (CNavArea *area = TheNavAreaListBegin; area != TheNavAreaListEnd; area++) {
        self->m_huntArea = area;
        if (which-- == 0) break;
    }
    CCSBot_ComputePath(me, self->m_huntArea, NULL, SAFEST_ROUTE);
}
