/* cs_bot_states_c2.c - the other behaviour states of CCSBot (decompiled from default.xbe; ReGameDLL states/cs_bot_*.cpp) */
#include "cs_bot_c2.h"

static inline bool IsSneakingWithKnife(CCSBot *me) { return ActiveWeaponIs(me, WEAPON_KNIFE) && CCSBot_IsWellPastSafe(me) && !CCSBot_IsHurrying(me); }
static inline void HideNear(CCSBot *me, CNavArea *area) { CCSBot_HideNearArea(me, area, -1.0f, 750.0f, false); }
static inline CNavArea *GetNavArea(const float *pos) { return CNavAreaGrid_GetNavArea(&TheNavAreaGrid, pos, 120.0f); }

/* --- InvestigateNoise */
/* 185CD0: InvestigateNoiseState_AttendCurrentNoise */
void InvestigateNoiseState_AttendCurrentNoise(InvestigateNoiseState *self, CCSBot *me)
{
    if (!CCSBot_IsNoiseHeard(me)) return;
    VectorCopy(CCSBot_GetNoisePosition(me), self->m_checkNoisePosition);
    CBot_PrintIfWatched(me, "Attending to noise...\n");
    CCSBot_ComputePath(me, me->m_noiseArea, self->m_checkNoisePosition, SAFEST_ROUTE);
    me->m_noiseTimestamp = 0;
}

/* 185D60: InvestigateNoiseState_OnEnter */
void InvestigateNoiseState_OnEnter(InvestigateNoiseState *self, CCSBot *me) { InvestigateNoiseState_AttendCurrentNoise(self, me); }

/* 185D70: InvestigateNoiseState_OnUpdate */
void InvestigateNoiseState_OnUpdate(InvestigateNoiseState *self, CCSBot *me)
{
    float newNoiseDist;
    const float *noise = self->m_checkNoisePosition;
    if (CCSBot_ShouldInvestigateNoise(me, &newNoiseDist)) {
        /* attend to it if it is closer than the one we are going to */
        const float *origin = me->pev->origin;
        xreal x = (xreal)noise[0] - origin[0], y = (xreal)noise[1] - origin[1], z = (xreal)noise[2] - origin[2], range = (xreal)newNoiseDist + 100.0f;
        if (range * range < z * z + y * y + x * x) InvestigateNoiseState_AttendCurrentNoise(self, me);
    }
    if (me->m_pathLength) {
        CCSBot_UpdateLookAround(me);
        float range = Distance(noise, me->pev->origin);
        if (ActiveWeaponIs(me, WEAPON_KNIFE)) {
            if (CCSBot_IsHurrying(me)) V_CBot_Run(me);
            else V_CBot_Walk(me);
        } else if (range < 1500.0f && CBot_GetFriendsRemaining(me) <= 2 && !CCSBot_IsHurrying(me)) V_CBot_Walk(me);
        else V_CBot_Run(me);

        if (range < 200.0f && CCSBot_IsLookingAtPosition(me, noise, 20.0f) && CCSBot_IsVisible(me, noise, false)) {
            CBot_PrintIfWatched(me, "Noise location is clear.\n");
            CCSBot_Idle(me);
            return;
        }
        if (CCSBot_UpdatePathMovement(me, true) == PROGRESSING) return;
    }
    CCSBot_Idle(me);
}

/* 185F20: InvestigateNoiseState_OnExit */
void InvestigateNoiseState_OnExit(InvestigateNoiseState *self, CCSBot *me) { V_CBot_Run(me); }

/* --- MoveTo */
/* 185F30: MoveToState_OnEnter */
void MoveToState_OnEnter(MoveToState *self, CCSBot *me)
{
    if (IsSneakingWithKnife(me)) V_CBot_Walk(me);
    else V_CBot_Run(me);
    int route = SAFEST_ROUTE;
    switch (me->m_task) {
    case FIND_TICKING_BOMB:
    case DEFUSE_BOMB:
    case MOVE_TO_LAST_KNOWN_ENEMY_POSITION:
        route = FASTEST_ROUTE;
    }
    CCSBot_ComputePath(me, GetNavArea(self->m_goalPosition), self->m_goalPosition, route);
    self->m_radioedPlan = false;
}

/* 185FE0: MoveToState_OnUpdate */
void MoveToState_OnUpdate(MoveToState *self, CCSBot *me)
{
    vec3_t pos, to;
    if (me->m_task == MOVE_TO_LAST_KNOWN_ENEMY_POSITION) {
        CBasePlayer *victim = (CBasePlayer *)EHandle_Get(&me->m_taskEntity);
        if (!victim || !V_CBaseEntity_IsAlive(victim)) {
            CBot_PrintIfWatched(me, "The enemy I was chasing was killed - giving up.\n");
            CCSBot_Idle(me);
            return;
        }
    }
    CCSBot_UpdateLookAround(me);

    CCSBotManager *bots = TheBots;
    if (bots->m_gameScenario == SCENARIO_DEFUSE_BOMB) {
        if (me->m_iTeam != CT) {
            if (me->m_task == PLANT_BOMB && CBot_GetFriendsRemaining(me) && !self->m_radioedPlan && CCSBot_GetPathDistanceRemaining(me) < 750.0f) {
                CCSBot_SendRadioMessage(me, EVENT_RADIO_COVER_ME);
                self->m_radioedPlan = true;
            }
        } else if (bots->m_isBombPlanted) {
            if (me->m_task == DEFUSE_BOMB) {
                if (CCSBot_CanSeePlantedBomb(me) && bots->m_bombDefuser) {      /* somebody is at it already */
                    CCSBot_SetTask(me, GUARD_BOMB_DEFUSER, NULL);
                    CCSBot_Idle(me);
                    return;
                }
            } else if (me->m_task != FIND_TICKING_BOMB || CCSBot_GetPlantedBombPosition(me)) {
                CCSBot_Idle(me);                            /* found */
                return;
            } else {
                /* in a zone and still not found: it is clear */
                int zoneCount = bots->m_zoneCount;
                for (int i = 0; i < zoneCount; i++) {
                    if (!(me->m_zoneClearTimestamp[i] < TheBots->m_bombPlantTimestamp)) continue;
                    CBaseEntity *entity = bots->m_zone[i].m_entity;
                    Extent zone;
                    VectorCopy(entity->pev->absmin, zone.lo);
                    VectorCopy(entity->pev->absmax, zone.hi);
                    if (Extent_Contains(&zone, me->pev->origin)) {
                        me->m_zoneClearTimestamp[i] = gpGlobals->time;
                        CCSBot_SendRadioMessage(me, EVENT_RADIO_SECTOR_CLEAR);
                        CCSBot_Idle(me);
                        return;
                    }
                }
            }
        }
    } else if (bots->m_gameScenario == SCENARIO_RESCUE_HOSTAGES) {
        if (me->m_task == COLLECT_HOSTAGES) {
            CHostage *hostage = (CHostage *)CCSBot_GetGoalEntity(me);
            if (!hostage || !IsNotDead((CBaseEntity *)hostage) || CHostage_IsFollowingSomeone(hostage)) {
                CCSBot_Idle(me);
                return;
            }
            if (!me->m_pathLadder) {
                VectorSet(pos, hostage->pev->origin[0], hostage->pev->origin[1], hostage->pev->origin[2] + 54.0f);
                VectorSubtract(pos, me->pev->origin, to);
                if (Vector_IsLengthLessThan(to, 100.0f)) {
                    CCSBot_SetLookAt(me, "Hostage", pos, PRIORITY_LOW, 0.5f, false, 5.0f);
                    /* move around randomly, they may be behind something */
                    switch (g_engfuncs.pfnRandomLong(0, 3)) {
                    case FORWARD: V_CBot_MoveForward(me); break;
                    case RIGHT: V_CBot_StrafeRight(me); break;
                    case BACKWARD: V_CBot_MoveBackward(me); break;
                    case LEFT: V_CBot_StrafeLeft(me); break;
                    }
                    if (Vector_IsLengthLessThan(to, 50.0f)) {
                        CCSBot_UseEntity(me, CCSBot_GetGoalEntity(me));
                        return;
                    }
                }
            }
        } else if (me->m_task == RESCUE_HOSTAGES && !me->m_hostageEscortCount) {
            CCSBot_Idle(me);
            return;
        }
    }

    if (CCSBot_UpdatePathMovement(me, true) == PROGRESSING) return;
    /* we are there */
    if (me->m_task == PLANT_BOMB) {
        if (IsInBombZone(me) && me->m_bHasC4) {
            CCSBot_SetState(me, &me->m_plantBombState);
            return;
        }
    } else if (me->m_task == DEFUSE_BOMB) {
        if (CBot_IsActiveWeaponReloading((CBot *)me)) return;
        const float *bomb = CCSBot_GetPlantedBombPosition(me);
        if (bomb) {
            VectorSet(to, bomb[0] - me->pev->origin[0], bomb[1] - me->pev->origin[1], (xreal)bomb[2] - FeetZ(me));
            if (Vector_IsLengthLessThan(to, 100.0f)) {
                CCSBot_SetState(me, &me->m_defuseBombState);
                return;
            }
        }
    }
    CCSBot_Idle(me);
}

/* 1865B0: MoveToState_OnExit */
void MoveToState_OnExit(MoveToState *self, CCSBot *me)
{
    V_CBot_Run(me);
    SetDisposition(me, ENGAGE_AND_INVESTIGATE);
}

/* --- FetchBomb */
/* 1865E0: FetchBombState_OnEnter */
void FetchBombState_OnEnter(void *self, CCSBot *me) { DestroyPath(me); }

/* 186600: FetchBombState_OnUpdate */
void FetchBombState_OnUpdate(void *self, CCSBot *me)
{
    CBaseEntity *bomb = CCSBotManager_GetLooseBomb(TheBots);
    if (!bomb) CBot_PrintIfWatched(me, "Bomb not loose\n");
    else {
        if (!me->m_pathLength) {
            const float *pos = bomb->pev->origin;
            if (!CCSBot_ComputePath(me, GetNavArea(pos), pos, SAFEST_ROUTE)) {
                CBot_PrintIfWatched(me, "Fetch bomb pathfind failed\n");
                CCSBot_Idle(me);
            }
        }
        CCSBot_UpdateLookAround(me);
        if (CCSBot_UpdatePathMovement(me, true) == PROGRESSING) return;
    }
    CCSBot_Idle(me);
}

/* --- PlantBomb */
/* 1866C0: PlantBombState_OnEnter */
void PlantBombState_OnEnter(void *self, CCSBot *me)
{
    vec3_t pos;
    V_CBot_Crouch(me);
    SetDisposition(me, SELF_DEFENSE);
    const entvars_t *pev = me->pev;
    float yaw = pev->v_angle[YAW];
    float dirX = BotCOS(yaw), dirY = BotCOS(yaw - 90.0f);
    VectorSet(pos, (xreal)dirX * 10.0f + pev->origin[0], (xreal)dirY * 10.0f + pev->origin[1], FeetZ(me));
    CCSBot_SetLookAt(me, "Plant bomb on floor", pos, PRIORITY_HIGH, -1.0f, false, 5.0f);
}

/* 1867B0: PlantBombState_OnUpdate */
void PlantBombState_OnUpdate(void *self, CCSBot *me)
{
    CBasePlayerWeapon *weapon = ActiveWeapon(me);
    if (weapon && FStrEq(STRING(weapon->pev->classname), "weapon_c4")) V_CBot_PrimaryAttack(me);
    else CBasePlayer_SelectItem(me, "weapon_c4");
    if (!me->m_bHasC4) {                                    /* planted */
        CCSBot_SetTask(me, GUARD_TICKING_BOMB, NULL);
        HideNear(me, NULL);
    }
    if (gpGlobals->time - me->m_stateTimestamp > 5.0f) CCSBot_Idle(me);     /* it takes too long */
}

/* 186870: PlantBombState_OnExit */
void PlantBombState_OnExit(void *self, CCSBot *me)
{
    CCSBot_EquipBestWeapon(me);
    V_CBot_StandUp(me);
    CCSBot_ResetStuckMonitor(me);
    SetDisposition(me, ENGAGE_AND_INVESTIGATE);
    ClearLookAt(me);
}

/* --- DefuseBomb */
/* 1868B0: DefuseBombState_OnEnter */
void DefuseBombState_OnEnter(void *self, CCSBot *me)
{
    V_CBot_Crouch(me);
    SetDisposition(me, SELF_DEFENSE);
}

/* 1868E0: DefuseBombState_OnUpdate */
void DefuseBombState_OnUpdate(void *self, CCSBot *me)
{
    const float *bomb = CCSBot_GetPlantedBombPosition(me);
    if (!bomb) {
        CBot_PrintIfWatched(me, "In Defuse state, but don't know where the bomb is!\n");
        CCSBot_Idle(me);
        return;
    }
    CCSBot_SetLookAt(me, "Defuse bomb", bomb, PRIORITY_HIGH, -1.0f, false, 5.0f);
    V_CBot_UseEnvironment(me);
    if (gpGlobals->time - me->m_stateTimestamp > 1.0f) {
        if (!TheBots->m_bombDefuser) {
            CBot_PrintIfWatched(me, "Failed to start defuse, giving up\n");
            CCSBot_Idle(me);
            return;
        }
        if ((void *)TheBots->m_bombDefuser != me) {
            CBot_PrintIfWatched(me, "Someone else started defusing, givin up\n");
            CCSBot_Idle(me);
            return;
        }
    }
    if (!TheBots->m_isBombPlanted) CCSBot_Idle(me);         /* done */
}

/* 1869C0: DefuseBombState_OnExit */
void DefuseBombState_OnExit(void *self, CCSBot *me)
{
    V_CBot_StandUp(me);
    CCSBot_ResetStuckMonitor(me);
    CCSBot_SetTask(me, SEEK_AND_DESTROY, NULL);
    SetDisposition(me, ENGAGE_AND_INVESTIGATE);
    ClearLookAt(me);
}

/* --- Hide */
/* 186A10: HideState_OnEnter */
void HideState_OnEnter(HideState *self, CCSBot *me)
{
    self->m_isAtSpot = false;
    if (self->m_duration < 0) self->m_duration = g_engfuncs.pfnRandomFloat(30.0f, 60.0f);
    if (g_engfuncs.pfnRandomFloat(0, 100.0f) < 50.0f) self->m_isHoldingPosition = true;     /* don't leave for the first noise */
    if (self->m_isHoldingPosition) self->m_holdPositionTime = g_engfuncs.pfnRandomFloat(3.0f, 10.0f);
    else self->m_holdPositionTime = 0;
    self->m_heardEnemy = false;
    self->m_firstHeardEnemyTime = 0;
    self->m_retry = 0;
}

/* look for the direction with the longest view from the spot */
static inline void FaceOutwards(CCSBot *me)
{
    float outAngle = 0, outAngleRange = 0;
    for (float angle = 0; angle < 360.0f; angle += 45.0f) {
        TraceResult result;
        vec3_t to;
        edict_t *skip = ENT(me->pev);
        xreal dirX = BotCOS(angle) * 1000.0f;
        float dirY = BotCOS(angle - 90.0f) * 1000.0f;
        const float *eye = CCSBot_GetEyePosition(me);
        VectorSet(to, dirX + eye[0], (xreal)dirY + eye[1], eye[2]);
        UTIL_TraceLine(CCSBot_GetEyePosition(me), to, ignore_monsters | ignore_glass, skip, &result);
        if (result.flFraction > outAngleRange) {
            outAngleRange = result.flFraction;
            outAngle = angle;
        }
    }
    me->m_lookAheadAngle = outAngle;
}

/* 186AA0: HideState_OnUpdate */
void HideState_OnUpdate(HideState *self, CCSBot *me)
{
    CCSBotManager *bots = TheBots;
    if (!CBot_IsActiveWeaponReloading((CBot *)me)) {
        if (gpGlobals->time - me->m_stateTimestamp > self->m_duration) {
            /* long enough: guard from another spot */
            if (me->m_task == GUARD_LOOSE_BOMB) {
                HideNear(me, bots->m_looseBombArea);
                return;
            }
            if (me->m_task == GUARD_BOMB_ZONE) {
                BotZone *zone = CCSBotManager_GetClosestZone(bots, me->pev->origin);
                CNavArea *area = zone ? BotZone_GetRandomArea(zone) : NULL;
                if (area) {
                    HideNear(me, area);
                    return;
                }
            }
            CCSBot_Idle(me);
            return;
        }

        if (bots->m_gameScenario == SCENARIO_DEFUSE_BOMB) {
            if (me->m_iTeam == CT) {
                bool done = (me->m_task == HOLD_POSITION && bots->m_isBombPlanted && bots->m_bombPlantTimestamp > me->m_stateTimestamp)
                         || (me->m_task == GUARD_BOMB_DEFUSER && !bots->m_bombDefuser)
                         || (me->m_task == GUARD_LOOSE_BOMB && !CCSBotManager_GetLooseBomb(bots))
                         || (me->m_task == GUARD_BOMB_ZONE && (CCSBotManager_GetLooseBomb(bots) || bots->m_isBombPlanted));
                if (done) {
                    CCSBot_Idle(me);
                    return;
                }
            } else if (bots->m_bombDefuser) {
                vec3_t toDefuser;
                VectorSubtract(bots->m_bombDefuser->pev->origin, me->pev->origin, toDefuser);
                if (Vector_IsLengthLessThan(toDefuser, 2000.0f)) {
                    if (CCSBot_CanSeePlantedBomb(me)) CCSBot_Attack(me, bots->m_bombDefuser);
                    else {
                        CCSBot_MoveTo(me, bots->m_bombDefuser->pev->origin, FASTEST_ROUTE);
                        me->m_inhibitLookAroundTimestamp = gpGlobals->time + 10.0f;
                    }
                    return;
                }
            }
        }

        /* leave the spot if we hear enemies, but not a sniper's */
        bool isSniping = CCSBot_IsSniper(me) && self->m_isAtSpot;
        if (!CBot_IsActiveWeaponReloading((CBot *)me) && !isSniping && CCSBot_GetDisposition(me) == ENGAGE_AND_INVESTIGATE) {
            if (self->m_isHoldingPosition && self->m_heardEnemy && (xreal)gpGlobals->time - self->m_firstHeardEnemyTime > self->m_holdPositionTime) {
                CCSBot_SetState(me, &me->m_investigateNoiseState);      /* they had enough time to come to us */
                return;
            }
            if (CCSBot_ShouldInvestigateNoise(me, NULL)) {
                if (!self->m_isAtSpot || !self->m_isHoldingPosition) {
                    CCSBot_SetState(me, &me->m_investigateNoiseState);
                    return;
                }
                if (!self->m_heardEnemy) {
                    self->m_heardEnemy = true;
                    self->m_firstHeardEnemyTime = gpGlobals->time;
                    CBot_PrintIfWatched(me, "Heard enemy, holding position for %f2.1 seconds...\n", self->m_holdPositionTime);
                }
            }
        }
    }

    CCSBot_UpdateLookAround(me);
    if (self->m_isAtSpot) {
        V_CBot_Crouch(me);
        if (HasShield(me) && !CBasePlayer_IsProtectedByShield((CBasePlayer *)me)) V_CBot_SecondaryAttack(me);
        /* somebody we do not see shoots at us */
        if (!me->m_isEnemyVisible && gpGlobals->time - me->m_attackedTimestamp < 1.0f) CCSBot_Idle(me);
        return;
    }

    /* on our way: is the spot taken? */
    float range;
    CBasePlayer *closest = UTIL_GetClosestPlayer(self->m_hidingSpot, &range);
    if (closest && (void *)closest != me && range < 50.0f && CCSBot_IsPlayerVisible(me, closest, true, NULL)) {
        CBot_PrintIfWatched(me, "Someone's in my hiding spot - picking another...\n");
        if (self->m_retry++ >= 3) {
            CBot_PrintIfWatched(me, "Can't find a free hiding spot, giving up.\n");
            CCSBot_Idle(me);
            return;
        }
        HideNear(me, GetNavArea(self->m_hidingSpot));
        return;
    }

    const float *origin = me->pev->origin;
    xreal x = (xreal)self->m_hidingSpot[0] - origin[0], y = (xreal)self->m_hidingSpot[1] - origin[1], z = (xreal)self->m_hidingSpot[2] - FeetZ(me);
    xreal exactRange = xsqrt(z * z + y * y + x * x);
    float rangeToSpot = exactRange;
    if (exactRange < 200.0f) V_CBot_Crouch(me);
    if (rangeToSpot < 20.0f) {
        self->m_isAtSpot = true;
        CCSBot_ComputeApproachPoints(me);
        CCSBot_EquipBestWeapon(me);
        SetDisposition(me, OPPORTUNITY_FIRE);
        if (me->m_task == GUARD_LOOSE_BOMB && CBot_GetFriendsRemaining(me) && (xreal)gpGlobals->time - bots->m_radioMsgTimestamp[EVENT_RADIO_HOLD_THIS_POSITION - EVENT_START_RADIO_1][me->m_iTeam - 1] > 20.0f)
            CCSBot_SendRadioMessage(me, EVENT_RADIO_HOLD_THIS_POSITION);
        if (me->m_task == MOVE_TO_SNIPER_SPOT) CCSBot_SetTask(me, SNIPING, NULL);
        FaceOutwards(me);
    }

    if (CCSBot_UpdatePathMovement(me, true) == PROGRESSING || self->m_isAtSpot) return;
    CBot_PrintIfWatched(me, "Can't get to my hiding spot - finding another...\n");
    const float *spot = FindNearbyHidingSpot(me, self->m_hidingSpot, self->m_searchFromArea, self->m_range, CCSBot_IsSniper(me), false);
    if (spot) VectorCopy(spot, self->m_hidingSpot);
    else {
        CBot_PrintIfWatched(me, "No available hiding spots - hiding where I'm at.\n");
        self->m_hidingSpot[0] = me->pev->origin[0];
        self->m_hidingSpot[0] = me->pev->origin[1];         /* (a mistake of the original) */
        self->m_hidingSpot[2] = FeetZ(me);
    }
    if (!CCSBot_ComputePath(me, GetNavArea(self->m_hidingSpot), self->m_hidingSpot, FASTEST_ROUTE)) {
        CBot_PrintIfWatched(me, "Can't pathfind to hiding spot\n");
        CCSBot_Idle(me);
    }
}

/* 187350: HideState_OnExit */
void HideState_OnExit(HideState *self, CCSBot *me)
{
    self->m_isHoldingPosition = false;
    V_CBot_StandUp(me);
    CCSBot_ResetStuckMonitor(me);
    ClearLookAt(me);
    me->m_approachPointCount = 0;
    if (HasShield(me) && CBasePlayer_IsProtectedByShield((CBasePlayer *)me)) V_CBot_SecondaryAttack(me);
}

/* --- EscapeFromBomb */
/* 1873E0: EscapeFromBombState_OnEnter */
void EscapeFromBombState_OnEnter(void *self, CCSBot *me)
{
    V_CBot_StandUp(me);
    V_CBot_Run(me);
    DestroyPath(me);
    CCSBot_EquipKnife(me);
}

/* 187440: EscapeFromBombState_OnUpdate */
void EscapeFromBombState_OnUpdate(void *self, CCSBot *me)
{
    if (!CCSBot_GetPlantedBombPosition(me)) {
        CCSBot_Idle(me);
        return;
    }
    CCSBot_UpdateLookAround(me);
    if (CCSBot_UpdatePathMovement(me, true) == PROGRESSING) return;
    FarAwayFromPositionFunctor func = {CCSBot_GetPlantedBombPosition(me)};
    CCSBot_ComputePath(me, FindMinimumCostArea_FarAway(&func), NULL, FASTEST_ROUTE);
}

/* 1874E0: EscapeFromBombState_OnExit */
void EscapeFromBombState_OnExit(void *self, CCSBot *me) { CCSBot_EquipBestWeapon(me); }

/* --- Follow */
/* 1874F0: FollowState_OnEnter */
void FollowState_OnEnter(FollowState *self, CCSBot *me)
{
    V_CBot_StandUp(me);
    V_CBot_Run(me);
    DestroyPath(me);
    self->m_isStopped = false;
    self->m_stoppedTimestamp = 0;
}

/* 187530: FollowState_OnUpdate */
void FollowState_OnUpdate(FollowState *self, CCSBot *me)
{
    if (!EHandle_IsValid(&self->m_leader) || !V_CBaseEntity_IsAlive(EHandle_Get(&self->m_leader))) {
        CCSBot_Idle(me);
        return;
    }
    CCSBot_UpdateLookAround(me);

    /* stop near the leader */
    xreal range = Distance(me->pev->origin, EHandle_Get(&self->m_leader)->pev->origin);
    if (range < 100.0f) {
        if (!self->m_isStopped) {
            self->m_isStopped = true;
            self->m_stoppedTimestamp = gpGlobals->time;
        }
    } else if (range > 150.0f) {
        self->m_isStopped = false;
        CCSBot_ResetStuckMonitor(me);
    }

    /* standing around at the bomb site: rather guard the bomb */
    if (TheBots->m_gameScenario == SCENARIO_DEFUSE_BOMB && me->m_iTeam == TERRORIST && self->m_isStopped
        && (xreal)gpGlobals->time - self->m_stoppedTimestamp > (xreal)me->m_aggression + me->m_aggression + 3.0f && !me->m_isRogue && TheBots->m_isBombPlanted && CCSBot_GetPlantedBombPosition(me)) {
        CCSBot_SetTask(me, GUARD_TICKING_BOMB, NULL);
        HideNear(me, GetNavArea(CCSBot_GetPlantedBombPosition(me)));
        return;
    }

    bool leaderMoved = false;
    if (me->m_pathLength) {
        vec3_t delta;
        VectorSubtract(EHandle_Get(&self->m_leader)->pev->origin, me->m_path[me->m_pathLength - 1].pos, delta);
        leaderMoved = Vector_IsLengthGreaterThan(delta, 200.0f);
    }
    if ((self->m_isStopped || CCSBot_UpdatePathMovement(me, false) == PROGRESSING) && !leaderMoved) return;
    const float *goal = EHandle_Get(&self->m_leader)->pev->origin;
    if (!CCSBot_ComputePath(me, GetNavArea(EHandle_Get(&self->m_leader)->pev->origin), goal, SAFEST_ROUTE)) CBot_PrintIfWatched(me, "Pathfind to leader failed.\n");
}

/* --- UseEntity */
/* 1877E0: UseEntityState_OnUpdate */
void UseEntityState_OnUpdate(UseEntityState *self, CCSBot *me)
{
    vec3_t pos;
    if (me->m_stateTimestamp - gpGlobals->time > 5.0f) {    /* (meant as a timeout, but the wrong way round) */
        CCSBot_Idle(me);
        return;
    }
    const entvars_t *pev = EHandle_Get(&self->m_entity)->pev;
    VectorSet(pos, pev->origin[0], pev->origin[1], pev->origin[2] + 54.0f);
    CCSBot_SetLookAt(me, "Use entity", pos, PRIORITY_HIGH, -1.0f, false, 5.0f);
    if (!CCSBot_IsLookingAtPosition(me, pos, 20.0f)) return;
    if (TheBots->m_gameScenario == SCENARIO_RESCUE_HOSTAGES && me->m_iTeam == CT && me->m_task == COLLECT_HOSTAGES) me->m_hostageEscortCount++;
    V_CBot_UseEnvironment(me);
    CCSBot_Idle(me);
}

/* 1878F0: UseEntityState_OnExit */
void UseEntityState_OnExit(UseEntityState *self, CCSBot *me)
{
    ClearLookAt(me);
    CCSBot_ResetStuckMonitor(me);
}
