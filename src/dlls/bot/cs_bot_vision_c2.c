/* cs_bot_vision_c2.c - CCSBot, seeing and looking (decompiled from default.xbe; ReGameDLL cs_bot_vision.cpp) */
#include "cs_bot_c2.h"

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

/* 174830: CCSBot_IsPlayerVisible - do we see any part of the player?  visParts gets the visible parts */
bool CCSBot_IsPlayerVisible(CCSBot *self, CBasePlayer *pPlayer, bool testFOV, unsigned char *visParts)
{
    unsigned char testVisParts = 0;
    vec3_t spot;
    float side[2];

    if (CCSBot_IsVisible(self, pPlayer->pev->origin, testFOV)) testVisParts |= CHEST;
    VectorSet(spot, pPlayer->pev->origin[0], pPlayer->pev->origin[1], pPlayer->pev->origin[2] + 27.0f);
    if (CCSBot_IsVisible(self, spot, testFOV)) testVisParts |= HEAD;
    spot[2] = pPlayer->pev->origin[2] + ((pPlayer->pev->flags & FL_DUCKING) ? -14.0f : -34.0f);
    if (CCSBot_IsVisible(self, spot, testFOV)) testVisParts |= FEET;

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
    VectorSet(spot, pPlayer->pev->origin[0] + side[0], pPlayer->pev->origin[1] + side[1], pPlayer->pev->origin[2]);
    if (CCSBot_IsVisible(self, spot, testFOV)) testVisParts |= LEFT_SIDE;
    spot[0] = pPlayer->pev->origin[0] - side[0];
    spot[1] = pPlayer->pev->origin[1] - side[1];
    if (CCSBot_IsVisible(self, spot, testFOV)) testVisParts |= RIGHT_SIDE;

    if (visParts) *visParts = testVisParts;
    return testVisParts != 0;
}

/* 175C30: CCSBot_FindMostDangerousThreat - the closest visible enemy; counts nearby friends and enemies */
CBasePlayer *CCSBot_FindMostDangerousThreat(CCSBot *self)
{
    CBasePlayer *threat = NULL;
    float closeDistSq = 1.0e9f;
    self->m_nearbyEnemyCount = 0;
    self->m_nearbyFriendCount = 0;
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

/* 1774B0: CCSBot_UpdatePeripheralVision - note the encounter spots that come into view */
void CCSBot_UpdatePeripheralVision(CCSBot *self)
{
    const float peripheralUpdateInterval = 0.29f;
    if (gpGlobals->time - self->m_peripheralTimestamp < peripheralUpdateInterval) return;
    self->m_peripheralTimestamp = gpGlobals->time;
    if (!self->m_spotEncounter) return;
    for (SpotOrder *order = self->m_spotEncounter->m_spotListBegin; order != self->m_spotEncounter->m_spotListEnd; order++) {
        HidingSpot *spot = order->spot;
        vec3_t pos;
        VectorSet(pos, spot->m_pos[0], spot->m_pos[1], spot->m_pos[2] + 36.0f);
        if (CCSBot_IsVisible(self, pos, true)) CCSBot_SetHidingSpotCheckTimestamp(self, spot);
    }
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
