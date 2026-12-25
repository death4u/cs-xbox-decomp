/* cs_bot_vision_c2.c - CCSBot, seeing and looking (decompiled from default.xbe; ReGameDLL cs_bot_vision.cpp) */
#include "cs_bot_c2.h"
#ifdef PLATFORM_VITA
#include <math.h>
/* bot vision on the job workers (docs/jobs.md "Bot vision"): the traces a loop is about to make are computed ahead in
 * parallel (SV_TracePrefetch, world_w1.c); the loop then runs as before and PF_traceline takes the prefetched results
 * in its own order. The prefetches only read: no MakeVectors (it sets gpGlobals->v_forward), no smoke test (it removes
 * expired grenades), no random numbers. A trace not prefetched, or prefetched for a point the loop never reaches
 * (an early exit), only costs time: the serial code still decides everything. */
void SV_TracePrefetch(int n, const float (*starts)[3], const float (*ends)[3], int type, edict_t *pass);
void SV_TracePrefetchEnd(void);
void SV_TracePrefetchAppend(int n, const float (*starts)[3], const float (*ends)[3], int type, edict_t *pass);
int SV_TracePrefetchActive(void);
/* roughly FInViewCone (without MakeVectors): only chooses what to prefetch */
static int InViewConeGuess(CCSBot *self, const float *pos)
{
    float forward[3], right[3], up[3];
    float x = pos[0] - self->pev->origin[0], y = pos[1] - self->pev->origin[1], len = sqrtf(x * x + y * y);
    AngleVectors(self->pev->angles, forward, right, up);
    return !(len > 0 && (forward[0] * x + forward[1] * y) / len <= self->m_flFieldOfView - 0.01f);
}
#endif

/* 1730E0: CCSBot_UpdateLookAt - turn towards the look-at spot */
void CCSBot_UpdateLookAt(CCSBot *self)
{
    vec3_t eye, to, idealAngle;
    VectorAdd(self->pev->view_ofs, self->pev->origin, eye);
    VectorSubtract(self->m_lookAtSpot, eye, to);
    VectorAngles(to, idealAngle);
    self->m_lookYaw = idealAngle[YAW];
    self->m_lookPitch = 360.0f - idealAngle[PITCH];
}

/* 173160: CCSBot_SetLookAt - look at the point for the duration (0 or less = until cleared) */
void CCSBot_SetLookAt(CCSBot *self, const char *desc, const float *pos, int pri, float duration, bool clearIfClose, float angleTolerance)
{
    if (!pos) return;
    if (self->m_lookAtSpotState != NOT_LOOKING_AT_SPOT && self->m_lookAtSpotPriority > pri) return;     /* busy with something more important */

    if (self->m_lookAtSpotState != NOT_LOOKING_AT_SPOT && VectorsAreEqual(pos, self->m_lookAtSpot, 10.0f)) {
        /* already looking there: just renew */
        self->m_lookAtSpotDuration = duration;
        if (self->m_lookAtSpotPriority < pri) self->m_lookAtSpotPriority = pri;
    } else {
        VectorCopy(pos, self->m_lookAtSpot);
        self->m_lookAtSpotState = LOOK_TOWARDS_SPOT;
        self->m_lookAtSpotDuration = duration;
        self->m_lookAtSpotPriority = pri;
    }
    self->m_lookAtSpotAngleTolerance = angleTolerance;
    self->m_lookAtSpotClearIfClose = clearIfClose;
    self->m_lookAtDesc = desc;
}

/* 174780: CCSBot_IsVisible - do we see the point? */
bool CCSBot_IsVisible(CCSBot *self, const float *pos, bool testFOV)
{
    TraceResult result;
    if (IsBlind(self)) return false;
    if (testFOV && !V_CBaseMonster_FInViewCone(self, pos)) return false;
    float *eye = CCSBot_GetEyePosition(self);
    if (CBotManager_IsLineBlockedBySmoke(TheBots, CCSBot_GetEyePosition(self), pos)) return false;
    UTIL_TraceLine(eye, pos, ignore_monsters | ignore_glass, ENT(self->pev), &result);
    return result.flFraction == 1.0f;
}

/* the five points of a player that IsPlayerVisible tests, in its order: chest, head, feet, left side, right side */
static __attribute__((noinline)) void PlayerVisSpots(CCSBot *self, CBasePlayer *pPlayer, float spots[5][3])   /* (one copy: the prefetch computes the same bits) */
{
    float side[2];

    VectorCopy(pPlayer->pev->origin, spots[0]);
    VectorSet(spots[1], pPlayer->pev->origin[0], pPlayer->pev->origin[1], pPlayer->pev->origin[2] + 27.0f);
    VectorSet(spots[2], pPlayer->pev->origin[0], pPlayer->pev->origin[1], pPlayer->pev->origin[2] + ((pPlayer->pev->flags & FL_DUCKING) ? -14.0f : -34.0f));

    /* both sides, 13 units away from the centre as seen from here */
    side[0] = pPlayer->pev->origin[0] - self->pev->origin[0];
    side[1] = pPlayer->pev->origin[1] - self->pev->origin[1];
    xreal len = Length2D(side), nx = 1.0f, ny = 0;
    if (len > 0) {
        float inv = 1.0f / len;
        nx = side[0] * (xreal)inv;
        ny = side[1] * (xreal)inv;
    }
    side[0] = -ny * 13.0f;
    side[1] = nx * 13.0f;
    VectorSet(spots[3], pPlayer->pev->origin[0] + side[0], pPlayer->pev->origin[1] + side[1], pPlayer->pev->origin[2]);
    VectorSet(spots[4], pPlayer->pev->origin[0] - side[0], pPlayer->pev->origin[1] - side[1], pPlayer->pev->origin[2]);
}

/* 174830: CCSBot_IsPlayerVisible - do we see any part of the player?  visParts gets the visible parts */
bool CCSBot_IsPlayerVisible(CCSBot *self, CBasePlayer *pPlayer, bool testFOV, unsigned char *visParts)
{
    static const unsigned char part[5] = { CHEST, HEAD, FEET, LEFT_SIDE, RIGHT_SIDE };
    unsigned char testVisParts = 0;
    float spots[5][3];

    PlayerVisSpots(self, pPlayer, spots);
    for (int k = 0; k < 5; k++)
        if (CCSBot_IsVisible(self, spots[k], testFOV)) testVisParts |= part[k];

    if (visParts) *visParts = testVisParts;
    return testVisParts != 0;
}

#ifdef PLATFORM_VITA
/* the traces of FindMostDangerousThreat's loop (IsPlayerVisible of every live player: 5 points each), prefetched */
static void PrefetchThreatTraces(CCSBot *self)
{
    static float starts[160][3], ends[160][3];
    float eye[3];
    int n = 0;

    if (IsBlind(self)) return;
    VectorAdd(self->pev->origin, self->pev->view_ofs, eye);         /* CCSBot_GetEyePosition, without the store */
    for (int i = 1; i <= gpGlobals->maxClients && n + 5 <= 160; i++) {
        CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex(i);
        float spots[5][3];
        if (!UTIL_IsValidEntity(player) || FStrEq(STRING(player->pev->netname), "")) continue;
        if (!V_CBaseEntity_IsPlayer(player) || !V_CBaseEntity_IsAlive(player)) continue;
        PlayerVisSpots(self, player, spots);
        for (int k = 0; k < 5; k++) {
            if (!InViewConeGuess(self, spots[k])) continue;
            VectorCopy(eye, starts[n]);
            VectorCopy(spots[k], ends[n]);
            n++;
        }
    }
    SV_TracePrefetch(n, (const float (*)[3])starts, (const float (*)[3])ends, ignore_monsters | ignore_glass, ENT(self->pev));
}
#endif

/* 175C30: CCSBot_FindMostDangerousThreat - the closest visible enemy; counts nearby friends and enemies */
CBasePlayer *CCSBot_FindMostDangerousThreat(CCSBot *self)
{
    CBasePlayer *threat = NULL;
    float closeDistSq = 1.0e9f;
    self->m_nearbyEnemyCount = 0;
    self->m_nearbyFriendCount = 0;
#ifdef PLATFORM_VITA
    PrefetchThreatTraces(self);
#endif
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex(i);
        if (!UTIL_IsValidEntity(player) || FStrEq(STRING(player->pev->netname), "")) continue;
        if (!V_CBaseEntity_IsPlayer(player) || !V_CBaseEntity_IsAlive(player)) continue;
        if (!CCSBot_IsPlayerVisible(self, player, true, NULL)) continue;
        if (player->m_iTeam == self->m_iTeam) {
            self->m_nearbyFriendCount++;
            continue;
        }
        self->m_nearbyEnemyCount++;
        const float *me = self->pev->origin, *him = player->pev->origin;
        xreal x = (xreal)me[0] - him[0], y = (xreal)me[1] - him[1], z = (xreal)me[2] - him[2];
        xreal distSq = x * x + y * y + z * z;
        if (distSq < closeDistSq) {
            closeDistSq = distSq;
            threat = player;
        }
    }
#ifdef PLATFORM_VITA
    SV_TracePrefetchEnd();
#endif
    return threat;
}

/* 175DD0: CCSBot_GetRecognizedEnemy - queue the current threat and return the one seen a reaction time ago */
CBasePlayer *CCSBot_GetRecognizedEnemy(CCSBot *self)
{
    if (cv_bot_zombie.value > 0) return NULL;
    CBasePlayer *threat = CCSBot_FindMostDangerousThreat(self);
    int now = self->m_enemyQueueIndex;
    EHandle_Set(&self->m_enemyQueue[now], threat);
    if (++self->m_enemyQueueIndex >= MAX_ENEMY_QUEUE) self->m_enemyQueueIndex = 0;
    if (self->m_enemyQueueCount < MAX_ENEMY_QUEUE) self->m_enemyQueueCount++;

    int i = now - (int)((xreal)self->m_reactionTime / g_flBotFullThinkInterval + 0.5f);
    if (i < 0) i += MAX_ENEMY_QUEUE;
    if (i >= self->m_enemyQueueCount) return NULL;
    return (CBasePlayer *)EHandle_Get(&self->m_enemyQueue[i]);
}

/* 176110: StayOnLadderLine - angle correction to stay on the centre line of the ladder */
float StayOnLadderLine(CCSBot *self, const CNavLadder *ladder)
{
    switch (AngleToDirection(self->pev->v_angle[YAW])) {
    case NORTH: return ladder->m_top[0] - self->pev->origin[0];
    case SOUTH: return -((xreal)ladder->m_top[0] - self->pev->origin[0]);
    case WEST: return -((xreal)ladder->m_top[1] - self->pev->origin[1]);
    case EAST: return ladder->m_top[1] - self->pev->origin[1];
    }
    return 0;
}

/* 176170: CCSBot_UpdateLookAngles - move the view angles towards the desired ones (a damped spring) */
void CCSBot_UpdateLookAngles(CCSBot *self)
{
    const float maxAccel = 2000.0f, ladderPitch = 60.0f;
    float deltaT = g_flBotCommandInterval;
    float stiffness = self->m_isAttacking ? 300.0f : 200.0f, damping = self->m_isAttacking ? 30.0f : 25.0f;
    float useYaw = self->m_lookYaw, usePitch = self->m_lookPitch;

    /* on a ladder the view follows it */
    if (self->m_pathLadder) {
        const CNavLadder *ladder = self->m_pathLadder;
        vec3_t to;
        VectorSubtract(ladder->m_top, self->pev->origin, to);
        float idealYaw = g_engfuncs.pfnVecToYaw(to);
        int faceDir = self->m_pathLadderFaceIn ? OppositeDirection(ladder->m_dir) : ladder->m_dir;
        switch (self->m_pathLadderState) {
        case APPROACH_ASCENDING_LADDER:
        case APPROACH_DESCENDING_LADDER:
            VectorSubtract(self->m_goalPosition, self->pev->origin, to);
            useYaw = idealYaw;
            if (Vector_IsLengthLessThan(to, 100.0f)) usePitch = self->m_pathLadderState == APPROACH_ASCENDING_LADDER ? -ladderPitch : ladderPitch;
            break;
        case FACE_ASCENDING_LADDER:
            useYaw = idealYaw;
            usePitch = -ladderPitch;
            break;
        case FACE_DESCENDING_LADDER:
            useYaw = idealYaw;
            usePitch = ladderPitch;
            break;
        case MOUNT_ASCENDING_LADDER:
        case ASCEND_LADDER: {
            float correction = StayOnLadderLine(self, ladder);
            useYaw = DirectionToAngle(faceDir) + correction;
            usePitch = -ladderPitch;
            break;
        }
        case MOUNT_DESCENDING_LADDER:
        case DESCEND_LADDER: {
            float correction = StayOnLadderLine(self, ladder);
            useYaw = DirectionToAngle(faceDir) + correction;
            usePitch = ladderPitch;
            break;
        }
        case DISMOUNT_ASCENDING_LADDER:
        case DISMOUNT_DESCENDING_LADDER:
            useYaw = DirectionToAngle(faceDir);
            break;
        }
    }

    /* yaw; if almost at the target angle, snap to it */
    xreal angleDiff = NormalizeAngle(useYaw - self->pev->v_angle[YAW]);
    if (angleDiff < 1.0f && angleDiff > -1.0f) {
        self->m_lookYawVel = 0;
        self->pev->v_angle[YAW] = useYaw;
    } else {
        xreal accel = angleDiff * stiffness - (xreal)damping * self->m_lookYawVel;
        if (accel > maxAccel) accel = maxAccel;
        else if (accel < -maxAccel) accel = -maxAccel;
        self->m_lookYawVel = accel * deltaT + self->m_lookYawVel;
        self->pev->v_angle[YAW] = (xreal)self->m_lookYawVel * deltaT + self->pev->v_angle[YAW];
    }

    /* pitch: twice as stiff */
    xreal accel = NormalizeAngle(usePitch - self->pev->v_angle[PITCH]) * (xreal)stiffness * 2.0f - (xreal)damping * self->m_lookPitchVel;
    if (accel > maxAccel) accel = maxAccel;
    else if (accel < -maxAccel) accel = -maxAccel;
    self->m_lookPitchVel = accel * deltaT + self->m_lookPitchVel;
    self->pev->v_angle[PITCH] = (xreal)self->m_lookPitchVel * deltaT + self->pev->v_angle[PITCH];
    if (self->pev->v_angle[PITCH] < -89.0f) self->pev->v_angle[PITCH] = -89.0f;
    else if (self->pev->v_angle[PITCH] > 89.0f) self->pev->v_angle[PITCH] = 89.0f;
    self->pev->v_angle[ROLL] = 0;
}

/* an encounter spot at eye height, as UpdatePeripheralVision tests it (one copy for the loop and the prefetch) */
static __attribute__((noinline)) void SpotEyePoint(const HidingSpot *spot, float *pos)
{
    VectorSet(pos, spot->m_pos[0], spot->m_pos[1], spot->m_pos[2] + 36.0f);
}
#ifdef PLATFORM_VITA
/* the traces of UpdatePeripheralVision's loop (IsVisible of every encounter spot), prefetched; reads only */
static void PrefetchPeripheralTraces(CCSBot *self)
{
    static float starts[128][3], ends[128][3];
    float eye[3];
    int n = 0;
    if (IsBlind(self)) return;
    VectorAdd(self->pev->origin, self->pev->view_ofs, eye);
    for (SpotOrder *order = self->m_spotEncounter->m_spotListBegin; order != self->m_spotEncounter->m_spotListEnd && n < 128; order++) {
        float pos[3];
        SpotEyePoint(order->spot, pos);
        if (!InViewConeGuess(self, pos)) continue;
        VectorCopy(eye, starts[n]);
        VectorCopy(pos, ends[n]);
        n++;
    }
    SV_TracePrefetch(n, (const float (*)[3])starts, (const float (*)[3])ends, ignore_monsters | ignore_glass, ENT(self->pev));
}
#endif

/* 1774B0: CCSBot_UpdatePeripheralVision - note the encounter spots that come into view */
void CCSBot_UpdatePeripheralVision(CCSBot *self)
{
    const float peripheralUpdateInterval = 0.29f;
    if (gpGlobals->time - self->m_peripheralTimestamp < peripheralUpdateInterval) return;
    self->m_peripheralTimestamp = gpGlobals->time;
    if (!self->m_spotEncounter) return;
#ifdef PLATFORM_VITA
    PrefetchPeripheralTraces(self);
#endif
    for (SpotOrder *order = self->m_spotEncounter->m_spotListBegin; order != self->m_spotEncounter->m_spotListEnd; order++) {
        HidingSpot *spot = order->spot;
        vec3_t pos;
        SpotEyePoint(spot, pos);
        if (CCSBot_IsVisible(self, pos, true)) CCSBot_SetHidingSpotCheckTimestamp(self, spot);
    }
#ifdef PLATFORM_VITA
    SV_TracePrefetchEnd();
#endif
}

/* 177B60: CCSBot_IsLookingAtPosition */
bool CCSBot_IsLookingAtPosition(CCSBot *self, const float *pos, float angleTolerance)
{
    vec3_t eye, to, idealAngles;
    VectorAdd(self->pev->view_ofs, self->pev->origin, eye);
    VectorSubtract(pos, eye, to);
    VectorAngles(to, idealAngles);
    idealAngles[PITCH] = 360.0f - idealAngles[PITCH];
    return fabs_(NormalizeAngle(idealAngles[YAW] - self->pev->v_angle[YAW])) < angleTolerance && fabs_(NormalizeAngle(idealAngles[PITCH] - self->pev->v_angle[PITCH])) < angleTolerance;
}

/* 178E40: CCSBot_NoticeLooseBomb - the dropped bomb is near or in view */
bool CCSBot_NoticeLooseBomb(CCSBot *self)
{
    if (TheBots->m_gameScenario != SCENARIO_DEFUSE_BOMB) return false;
    CBaseEntity *bomb = CCSBotManager_GetLooseBomb(TheBots);
    if (!bomb) return false;
    vec3_t toBomb;
    VectorSubtract(bomb->pev->origin, self->pev->origin, toBomb);
    return Vector_IsLengthLessThan(toBomb, 2000.0f) || CCSBot_IsVisible(self, bomb->pev->origin, true);
}

/* 178F40: CCSBot_CanSeeLooseBomb */
bool CCSBot_CanSeeLooseBomb(CCSBot *self)
{
    if (TheBots->m_gameScenario != SCENARIO_DEFUSE_BOMB) return false;
    CBaseEntity *bomb = CCSBotManager_GetLooseBomb(TheBots);
    return bomb && CCSBot_IsVisible(self, bomb->pev->origin, true);
}

/* 179010: CCSBot_CanSeePlantedBomb */
bool CCSBot_CanSeePlantedBomb(CCSBot *self)
{
    if (TheBots->m_gameScenario != SCENARIO_DEFUSE_BOMB) return false;
    const float *bombPos = CCSBot_GetPlantedBombPosition(self);
    return bombPos && CCSBot_IsVisible(self, bombPos, true);
}

/* 17A020: CCSBot_GetDisposition */
int CCSBot_GetDisposition(CCSBot *self) { return CountdownTimer_IsElapsed(&self->m_ignoreEnemiesTimer) ? self->m_disposition : IGNORE_ENEMIES; }

/* 17A140: CCSBot_Blind - blinded by a flashbang */
void CCSBot_Blind(CCSBot *self, float duration)
{
    CBot_PrintIfWatched(self, "I'm blind!\n");
    self->m_blindTimestamp = duration + gpGlobals->time;
    self->m_blindMoveDir = g_engfuncs.pfnRandomLong(1, 5);              /* move in this direction, or (5) not at all */
    self->m_blindFire = g_engfuncs.pfnRandomFloat(0, 100.0f) < 10.0f;
    CCSBot_AdjustSafeTime(self);
}


/* 177680: CCSBot_UpdateLookAround - choose something to look at */
void CCSBot_UpdateLookAround(CCSBot *self)
{
    const float eyeHeight = 36.0f;
    vec3_t pos;
    if (gpGlobals->time < self->m_inhibitLookAroundTimestamp) return;

    /* enemies are shooting nearby: that is most important */
    if (!self->m_isEnemyVisible && CCSBot_CanHearNearbyEnemyGunfire(self, 1000.0f)) {
        VectorSet(pos, self->m_noisePosition[0], self->m_noisePosition[1], self->m_noisePosition[2] + eyeHeight);
        CCSBot_SetLookAt(self, "Check dangerous noise", pos, PRIORITY_HIGH, 0.25f, false, 5.0f);
        self->m_inhibitLookAroundTimestamp = g_engfuncs.pfnRandomFloat(2.0f, 4.0f) + gpGlobals->time;
        return;
    }

    /* we just lost sight of our enemy: watch the place */
    if (!CCSBot_IsLookingAtSpot(self, PRIORITY_MEDIUM) && gpGlobals->time - self->m_lastSawEnemyTimestamp < 0.25f) {
        ClearLookAt(self);
        VectorCopy(self->m_lastEnemyPosition, pos);
        if (GetSimpleGroundHeight(pos, &pos[2], NULL)) {
            pos[2] += eyeHeight;
            CCSBot_SetLookAt(self, "Last Enemy Position", pos, PRIORITY_MEDIUM, g_engfuncs.pfnRandomFloat(2.0f, 3.0f), true, 5.0f);
            return;
        }
    }
    if (CCSBot_UpdateLookAtNoise(self)) return;

    if (CCSBot_IsNotMoving(self)) {
        /* standing still: zoom in and look at the places enemies can come from */
        if (CCSBot_IsUsingSniperRifle(self) && GetDifficultyLevel() != BOT_EASY) {
            if (!CCSBot_IsViewMoving(self, 1.0f)) CCSBot_AdjustZoom(self, CCSBot_ComputeWeaponSightRange(self));
            else if (CCSBot_GetZoomLevel(self) != NO_ZOOM) V_CBot_SecondaryAttack(self);
        }
        if (!self->m_lastKnownArea || gpGlobals->time < self->m_lookAroundStateTimestamp) return;
        self->m_lookAroundStateTimestamp = (CCSBot_IsUsingSniperRifle(self) ? g_engfuncs.pfnRandomFloat(5.0f, 10.0f) : g_engfuncs.pfnRandomFloat(1.0f, 2.0f)) + gpGlobals->time;
        if (self->m_approachPointCount == 0) {
            ClearLookAt(self);
            return;
        }
        const float *point = self->m_approachPoint[g_engfuncs.pfnRandomLong(0, self->m_approachPointCount - 1)];
        VectorSet(pos, point[0], point[1], point[2] + eyeHeight);
        CCSBot_SetLookAt(self, "Approach Point (Hiding)", pos, PRIORITY_LOW, -1.0f, false, 5.0f);
        return;
    }

    /* moving through an area with known danger spots: look at those that have not been checked for a while */
    if (!self->m_spotEncounter || CCSBot_IsSafe(self) || CCSBot_IsLookingAtSpot(self, PRIORITY_LOW) || gpGlobals->time < self->m_spotCheckTimestamp) return;
    float asleep = (1.0f - (xreal)self->m_skill) * (1.0f - (xreal)self->m_skill);
    self->m_spotCheckTimestamp = g_engfuncs.pfnRandomFloat(10.0f, 30.0f) * ((xreal)asleep * asleep) + gpGlobals->time;

    /* how far along the path through the area are we? */
    const SpotEncounter *encounter = self->m_spotEncounter;
    vec3_t delta;
    VectorSubtract(encounter->m_pathTo, encounter->m_pathFrom, delta);
    xreal length = Vector_Length(delta), t;
    if (fabs_(delta[1]) < fabs_(delta[0])) t = ((xreal)self->pev->origin[0] - encounter->m_pathFrom[0]) / delta[0];
    else t = ((xreal)self->pev->origin[1] - encounter->m_pathFrom[1]) / delta[1];
    float leadT = 50.0f / length + t;               /* look a bit ahead */
    if (leadT < 0) leadT = 0;
    else if (leadT > 1.0f) leadT = 1.0f;

    enum { MAX_DANGER_SPOTS = 8 };
    HidingSpot *dangerSpot[MAX_DANGER_SPOTS];
    int dangerSpotCount = 0, dangerIndex = 0;
    for (SpotOrder *order = encounter->m_spotListBegin; order != self->m_spotEncounter->m_spotListEnd; order++) {
        if (gpGlobals->time - CCSBot_GetHidingSpotCheckTimestamp(self, order->spot) <= 10.0f) continue;     /* checked recently */
        if (order->t > leadT) break;
        dangerSpot[dangerIndex++] = order->spot;
        if (dangerIndex >= MAX_DANGER_SPOTS) dangerIndex = 0;
        if (dangerSpotCount < MAX_DANGER_SPOTS) dangerSpotCount++;
    }
    if (dangerSpotCount) {
        HidingSpot *spot = dangerSpot[g_engfuncs.pfnRandomLong(0, dangerSpotCount - 1)];
        VectorSet(pos, spot->m_pos[0], spot->m_pos[1], spot->m_pos[2] + eyeHeight);
        CCSBot_SetLookAt(self, "Encounter Spot", pos, PRIORITY_LOW, 0, true, 10.0f);
        CCSBot_SetHidingSpotCheckTimestamp(self, spot);
    }
}

/* 1787C0: CCSBot_UpdateLookAtNoise - returns true if we decided to look towards the most recent noise */
bool CCSBot_UpdateLookAtNoise(CCSBot *self)
{
    vec3_t spot;
    if (!CCSBot_IsNoiseHeard(self) || gpGlobals->time - self->m_noiseTimestamp > 0.5f) return false;

    /* if an enemy was near a moment ago, do not waste time: look straight at the noise */
    bool nearbyEnemy = false;
    if (gpGlobals->time - self->m_lastSawEnemyTimestamp < 5.0f) {
        VectorSubtract(self->pev->origin, self->m_lastEnemyPosition, spot);
        nearbyEnemy = Vector_IsLengthLessThan(spot, 750.0f);
    }
    if ((CCSBot_IsAtHidingSpot(self) || !nearbyEnemy) && !CCSBot_CanSeeNoisePosition(self)) {
        /* we cannot see the noise: look at the approach point closest to it */
        int nearest = -1;
        xreal nearestDistSq = 9.9999998e10f;
        for (int i = 0; i < self->m_approachPointCount; i++) {
            const float *p = self->m_approachPoint[i], *n = self->m_noisePosition;
            float distSq = ((xreal)p[0] - n[0]) * ((xreal)p[0] - n[0]) + ((xreal)p[1] - n[1]) * ((xreal)p[1] - n[1]) + ((xreal)p[2] - n[2]) * ((xreal)p[2] - n[2]);
            if (distSq < nearestDistSq) {
                nearestDistSq = distSq;
                nearest = i;
            }
        }
        if (nearest < 0 || !CCSBot_BendLineOfSight(self, self->pev->origin, self->m_approachPoint[nearest], spot)) return false;
    } else VectorCopy(self->m_noisePosition, spot);
    spot[2] += 36.0f;

    int pri = self->m_noisePriority == PRIORITY_HIGH ? PRIORITY_HIGH : PRIORITY_MEDIUM;
    xreal duration;
    if (CCSBot_IsAtHidingSpot(self)) {
        if (CBot_GetEnemiesRemaining(self) == 1) duration = g_engfuncs.pfnRandomFloat(5.0f, 15.0f);
        else duration = g_engfuncs.pfnRandomFloat(2.0f, 5.0f);
    } else duration = g_engfuncs.pfnRandomFloat(1.0f, 2.0f);
    CCSBot_SetLookAt(self, "Noise", spot, pri, duration, true, 5.0f);
    return true;
}

static inline void TraceLineIgnoringMonsters(CCSBot *self, const float *start, const float *end, TraceResult *tr)
{
    if (g_fClientSide) ClientSide_TraceLine(start, end, tr);
    else UTIL_TraceLine(start, end, ignore_monsters, ENT(self->pev), tr);
}
static inline xreal CosineOf(xreal angle)
{
    while (angle < 0) angle += 360.0f;
    while (angle >= 360.0f) angle -= 360.0f;
    return cosTable[(int)(angle * (float)(255.0f / 360.0f))];
}

/* the rotated points and the bend points of BendLineOfSight (one copy for the loop and the prefetch: the same bits) */
static __attribute__((noinline)) void BendRotTarget(const float *eye, const float *point, float startAngle, float length, float angle, int side, float *rotPoint, float *rotTarget)
{
    xreal actualAngle = side ? (xreal)angle + startAngle : (xreal)startAngle - angle;
    rotPoint[0] = CosineOf(actualAngle) * length + eye[0];
    rotPoint[1] = CosineOf(actualAngle - 90.0f) * length + eye[1];
    rotPoint[2] = point[2];
    VectorSet(rotTarget, rotPoint[0], rotPoint[1], rotPoint[2] + 36.0f);
}
static __attribute__((noinline)) void BendPointOf(const float *ray, float bendLength, const float *eye, float *bendPoint)
{
    for (int i = 0; i < 3; i++) bendPoint[i] = (xreal)ray[i] * bendLength + eye[i];
}
#ifdef PLATFORM_VITA
/* p2 (round 5, docs/server_cpu_p2.md): BendLineOfSight's traces computed ahead on the job workers (the speculative
 * part of a loop that stops at the first success). The rotated rays go in batches of 8 (4 angles, both sides) just
 * before the loop reaches them; the bend points of one ray once its trace is known (when there are 8 or more). The
 * loop itself runs unchanged and in order; its tracelines find the prefetched traces (SV_TracePrefetchLookup: same
 * start, end, type and pass, bit for bit) or run SV_Move. Nothing moves in between: BendLineOfSight only reads. */
#define BEND_BATCH_ANGLES 4
static void BendPrefetchRotated(CCSBot *self, const float *eye, const float *point, float startAngle, float length, float firstAngle)
{
    float starts[2 * BEND_BATCH_ANGLES][3], ends[2 * BEND_BATCH_ANGLES][3], rp[3];
    int n = 0;
    float angle = firstAngle;
    for (int k = 0; k < BEND_BATCH_ANGLES && angle <= 135.0f; k++, angle += 10.0f)
        for (int side = 0; side < 2; side++) {
            BendRotTarget(eye, point, startAngle, length, angle, side, rp, ends[n]);
            VectorCopy(eye, starts[n]); n++;
        }
    if (n >= 8) SV_TracePrefetchAppend(n, (const float (*)[3])starts, (const float (*)[3])ends, ignore_monsters, ENT(self->pev));
}
static void BendPrefetchBends(CCSBot *self, const float *eye, const float *point, const float *ray, float visibleLength)
{
    float starts[32][3], ends[32][3];
    int n = 0;
    for (float bendLength = 50.0f; bendLength <= visibleLength && n < 32; bendLength += 50.0f) {
        BendPointOf(ray, bendLength, eye, starts[n]);
        VectorSet(ends[n], point[0], point[1], point[2] + 36.0f);
        n++;
    }
    if (n >= 8) SV_TracePrefetchAppend(n, (const float (*)[3])starts, (const float (*)[3])ends, ignore_monsters, ENT(self->pev));
}
#endif

/* 1791F0: CCSBot_BendLineOfSight - find a point visible from the eye that sees the target point (at eye height) */
bool CCSBot_BendLineOfSight(CCSBot *self, const float *eye, const float *point, float *bend)
{
    TraceResult result;
    vec3_t target, to;

    /* directly visible? */
    VectorSet(target, point[0], point[1], point[2] + 36.0f);
    TraceLineIgnoringMonsters(self, eye, target, &result);
    if (result.flFraction == 1.0f && !result.fStartSolid) {
        VectorCopy(point, bend);
        return true;
    }

    /* "bend" the ray to both sides, more and more, until a point of it sees the target */
    VectorSubtract(point, eye, to);
    float startAngle = g_engfuncs.pfnVecToYaw(to);
    float length = Length2D(to);
    const float angleInc = 10.0f, bendStepSize = 50.0f;
#ifdef PLATFORM_VITA
    const int prefetch = !g_fClientSide && !SV_TracePrefetchActive();   /* no window of an enclosing loop is open */
    int batch = 0;
#define BEND_RETURN(v) do { if (prefetch) SV_TracePrefetchEnd(); return (v); } while (0)
#else
#define BEND_RETURN(v) return (v)
#endif
    for (float angle = angleInc; angle <= 135.0f; angle += angleInc) {
#ifdef PLATFORM_VITA
        if (prefetch && batch++ % BEND_BATCH_ANGLES == 0) BendPrefetchRotated(self, eye, point, startAngle, length, angle);
#endif
        for (int side = 0; side < 2; side++) {
            vec3_t rotPoint, rotTarget, ray;
            BendRotTarget(eye, point, startAngle, length, angle, side, rotPoint, rotTarget);
            TraceLineIgnoringMonsters(self, eye, rotTarget, &result);
            if (result.fStartSolid) continue;

            VectorSubtract(rotPoint, eye, ray);
            float visibleLength = Vector_NormalizeInPlace(ray) * result.flFraction;
#ifdef PLATFORM_VITA
            if (prefetch) BendPrefetchBends(self, eye, point, ray, visibleLength);
#endif
            for (float bendLength = bendStepSize; bendLength <= visibleLength; bendLength += bendStepSize) {
                vec3_t bendPoint;
                BendPointOf(ray, bendLength, eye, bendPoint);
                VectorSet(target, point[0], point[1], point[2] + 36.0f);
                TraceLineIgnoringMonsters(self, bendPoint, target, &result);
                if (result.flFraction == 1.0f && !result.fStartSolid) {
                    if (!GetGroundHeight(bendPoint, &bendPoint[2], NULL)) bendPoint[2] = point[2];
                    VectorCopy(bendPoint, bend);
                    BEND_RETURN(true);
                }
            }
        }
    }
    VectorCopy(point, bend);
    BEND_RETURN(false);
#undef BEND_RETURN
}

/* 179660: CCSBot_ComputeApproachPoints - the points where enemies can enter our area's region */
void CCSBot_ComputeApproachPoints(CCSBot *self)
{
    self->m_approachPointCount = 0;
    if (!self->m_lastKnownArea) return;
    vec3_t eye, ap, bend;
    float halfWidth;
    VectorCopy(self->pev->origin, eye);
    for (int i = 0; i < self->m_lastKnownArea->m_approachCount && self->m_approachPointCount < 16; i++) {
        const ApproachInfo *info = &self->m_lastKnownArea->m_approach[i];
        CNavArea *here = info->here;
        if (!here) continue;
        if (info->prevToHereHow <= WEST) {
            CNavArea_ComputePortal(info->prev, here, info->prevToHereHow, ap, &halfWidth);
            ap[2] = CNavArea_GetZ(here, ap);
        } else VectorCopy(here->m_center, ap);          /* ladder or jump: use the area's centre */
        if (CCSBot_BendLineOfSight(self, eye, ap, bend)) {
            VectorCopy(bend, self->m_approachPoint[self->m_approachPointCount]);
            self->m_approachPointCount++;
        }
    }
}

/* 179790: CCSBot_DrawApproachPoints */
void CCSBot_DrawApproachPoints(CCSBot *self)
{
    for (int i = 0; i < self->m_approachPointCount; i++) {
        const float *p = self->m_approachPoint[i];
        UTIL_DrawBeamPoints(p[0], p[1], p[2], p[0], p[1], p[2] + 50.0f, 3, 0, 255, 255);
    }
}

/* the test points of FindApproachPointNearestPath (one copy for the loops and the prefetch) */
static __attribute__((noinline)) void PathEyePoint(const float *p, float *test)
{
    VectorSet(test, p[0], p[1], p[2] + 36.0f);
}
static __attribute__((noinline)) void SegmentEyePoint(const float *dir, float t, const float *prev, float *test)
{
    vec3_t p;
    for (int k = 0; k < 3; k++) p[k] = (xreal)dir[k] * t + prev[k];
    VectorSet(test, p[0], p[1], p[2] + 36.0f);
}
#ifdef PLATFORM_VITA
/* FVisibleVec traces from EyePosition (the virtual: the same bits as FVisibleVec gets) with IGNORE_MONSTERS_GLASS */
static void PrefetchFrom(CCSBot *self, int n, float (*ends)[3])
{
    static float starts[64][3];
    float tmp[3];
    const float *eye = V_CBaseEntity_EyePosition(self, tmp);
    for (int i = 0; i < n; i++) VectorCopy(eye, starts[i]);
    SV_TracePrefetch(n, (const float (*)[3])starts, (const float (*)[3])ends, ignore_monsters | ignore_glass, ENT(self->pev));
}
static void PrefetchPathTraces(CCSBot *self)
{
    static float ends[64][3];
    int n = 0;
    for (int i = self->m_pathIndex; i < self->m_pathLength && n < 64; i++) PathEyePoint(self->m_path[i].pos, ends[n++]);
    PrefetchFrom(self, n, ends);
}
static void PrefetchSegmentTraces(CCSBot *self, const float *dir, const float *prev, float length)
{
    static float ends[64][3];
    int n = 0;
    for (float t = 0; t < length && n < 64; t += 25.0f) SegmentEyePoint(dir, t, prev, ends[n++]);
    PrefetchFrom(self, n, ends);
}
#endif

/* 179800: CCSBot_FindApproachPointNearestPath - the farthest point of our path that we see */
bool CCSBot_FindApproachPointNearestPath(CCSBot *self, float *pos)
{
    vec3_t test, dir, last;
    int i;
    if (!self->m_pathLength) return false;
#ifdef PLATFORM_VITA
    PrefetchPathTraces(self);                       /* speculative: the loop below stops at the first hidden point */
#endif
    for (i = self->m_pathIndex; i < self->m_pathLength; i++) {
        PathEyePoint(self->m_path[i].pos, test);
        if (!V_CBaseEntity_FVisibleVec(self, test)) break;
    }
#ifdef PLATFORM_VITA
    SV_TracePrefetchEnd();
#endif
    if (i == self->m_pathIndex) return false;

    /* walk along the segment that leads out of view (if all is visible, the original uses the entry after the path's end) */
    const float *prev = self->m_path[i - 1].pos;
    VectorSubtract(self->m_path[i].pos, prev, dir);
    float length = Vector_NormalizeInPlace(dir);
    VectorCopy(prev, last);
#ifdef PLATFORM_VITA
    PrefetchSegmentTraces(self, dir, prev, length);
#endif
    for (float t = 0; t < length; t += 25.0f) {
        SegmentEyePoint(dir, t, prev, test);
        if (!V_CBaseEntity_FVisibleVec(self, test)) break;
        VectorCopy(test, last);                     /* (at eye height, unlike the start point) */
    }
#ifdef PLATFORM_VITA
    SV_TracePrefetchEnd();
#endif
    VectorCopy(last, pos);
    return true;
}

/* 1799D0: CCSBot_GetHidingSpotCheckTimestamp - when we last saw the spot */
float CCSBot_GetHidingSpotCheckTimestamp(CCSBot *self, HidingSpot *spot)
{
    for (int i = 0; i < self->m_checkedHidingSpotCount; i++)
        if (((HidingSpot *)self->m_checkedHidingSpot[i].spot)->m_id == spot->m_id) return self->m_checkedHidingSpot[i].timestamp;
    return -999999.9f;
}

/* 179A10: CCSBot_SetHidingSpotCheckTimestamp */
void CCSBot_SetHidingSpotCheckTimestamp(CCSBot *self, HidingSpot *spot)
{
    int leastRecent = 0;
    xreal leastRecentTime = (xreal)gpGlobals->time + 1.0f;
    for (int i = 0; i < self->m_checkedHidingSpotCount; i++) {
        HidingSpotCheckInfo *info = &self->m_checkedHidingSpot[i];
        if (((HidingSpot *)info->spot)->m_id == spot->m_id) {
            info->timestamp = gpGlobals->time;
            return;
        }
        if (info->timestamp < leastRecentTime) {
            leastRecentTime = info->timestamp;
            leastRecent = i;
        }
    }
    /* add it, or replace the least recently checked spot */
    int i = self->m_checkedHidingSpotCount < 64 ? self->m_checkedHidingSpotCount++ : leastRecent;
    self->m_checkedHidingSpot[i].spot = spot;
    self->m_checkedHidingSpot[i].timestamp = gpGlobals->time;
}
