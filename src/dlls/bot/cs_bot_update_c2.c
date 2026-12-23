/* cs_bot_update_c2.c - CCSBot, the "full" update some ten times a second (decompiled from default.xbe; ReGameDLL cs_bot_update.cpp) */
#include "cs_bot_c2.h"

/* bot_traceview: an even number draws something for the bot we watch, the next odd number for all */
static inline bool IsTraceView(CCSBot *self, float mode) { return (cv_bot_traceview.value == mode && CBot_IsLocalPlayerWatchingMe(self)) || cv_bot_traceview.value == mode + 1.0f; }
static inline void DrawLine(const float *from, const float *to, int life, int r, int g, int b) { UTIL_DrawBeamPoints(from[0], from[1], from[2], to[0], to[1], to[2], life, r, g, b); }

static inline void DrawAim(CCSBot *self)
{
    vec3_t angles, dir, gun, target;
    VectorAdd(self->pev->v_angle, self->pev->punchangle, angles);
    UTIL_MakeVectors(angles);
    VectorCopy(gpGlobals->v_forward, dir);
    V_CBasePlayer_GetGunPosition(self, gun);
    if (CCSBot_IsFriendInLineOfFire(self)) return;
    float dx = dir[0] * 2000.0f, dy = dir[1] * 2000.0f;
    VectorSet(target, (xreal)dx + gun[0], (xreal)dy + gun[1], (xreal)dir[2] * 2000.0f + gun[2]);
    if (self->m_iTeam == TERRORIST) DrawLine(gun, target, 1, 255, 0, 0);
    else DrawLine(gun, target, 1, 0, 50, 255);
}

static inline void DrawSpotEncounter(CCSBot *self)
{
    const SpotEncounter *e = self->m_spotEncounter;
    vec3_t dir;
    if (!e) return;
    DrawLine(e->m_pathFrom, e->m_pathTo, 3, 0, 0, 255);
    e = self->m_spotEncounter;
    VectorSubtract(e->m_pathTo, e->m_pathFrom, dir);
    float length = Vector_NormalizeInPlace(dir);
    for (const SpotOrder *order = e->m_spotListBegin; order != self->m_spotEncounter->m_spotListEnd; order++) {
        const float *from = self->m_spotEncounter->m_pathFrom;
        xreal along = (xreal)length * order->t;
        float dx = dir[0] * along, dy = dir[1] * along, dz = dir[2] * along;
        vec3_t pos = {(xreal)dx + from[0], (xreal)dy + from[1], (xreal)dz + from[2]};
        DrawLine(pos, ((HidingSpot *)order->spot)->m_pos, 3, 0, 255, 255);
    }
}

static inline void DrawLookAhead(CCSBot *self)
{
    const float *eye = CCSBot_GetEyePosition(self);
    double angle = self->m_lookAheadAngle * 0.01745329251994444;
    float dy = sin(angle) * 50.0, dx = cos(angle) * 50.0;
    vec3_t to = {(xreal)dx + eye[0], (xreal)dy + eye[1], eye[2]};
    DrawLine(eye, to, 1, 0, 255, 255);
}

/* somebody dangerous is in sight; returns true if we have just thrown a grenade */
static inline bool ReactToThreat(CCSBot *self, CCSBotManager *bots, CBasePlayer *threat)
{
    vec3_t delta;
    bool thrown = false;
    if (gpGlobals->time - bots->m_lastSeenEnemyTimestamp > 30.0f) CCSBot_SendRadioMessage(self, EVENT_RADIO_ENEMY_SPOTTED);
    CCSBot_AdjustSafeTime(self);

    if (CCSBot_IsUsingGrenade(self)) {
        CCSBot_ThrowGrenade(self, threat->pev->origin);
        thrown = true;
    } else if (CCSBot_GetDisposition(self) == IGNORE_ENEMIES) {
        CCSBot_SetEnemy(self, threat);
        self->m_isEnemyVisible = true;
    } else {
        bool ignore = false;
        if (CCSBot_GetDisposition(self) != ENGAGE_AND_INVESTIGATE && CCSBot_GetDisposition(self) != OPPORTUNITY_FIRE && !CBot_IsPlayerLookingAtMe(self, threat)) {
            VectorSubtract(self->pev->origin, threat->pev->origin, delta);
            ignore = !Vector_IsLengthLessThan(delta, 750.0f);
        }
        if (ignore) {
            /* they do not see us: only shoot back */
            if (!self->m_isAttacking && gpGlobals->time - self->m_attackedTimestamp < 1.0f) {
                CCSBot_Attack(self, threat);
                CBot_PrintIfWatched(self, "Ouch! Retaliating!\n");
            } else {
                CCSBot_SetEnemy(self, threat);
                self->m_isEnemyVisible = true;
            }
        } else if (EHANDLE_IsValid(&self->m_enemy) && self->m_isAttacking && self->m_isEnemyVisible) {
            /* busy with another one: switch if this one is much closer */
            VectorSubtract(self->pev->origin, threat->pev->origin, delta);
            float threatDistSq = DotProduct(delta, delta);
            VectorSubtract(self->pev->origin, EHANDLE_Get(&self->m_enemy)->pev->origin, delta);
            if (threatDistSq < DotProduct(delta, delta) - 200.0f * 200.0f) {
                CCSBot_Attack(self, threat);
                CBot_PrintIfWatched(self, "Switching targets to much closer enemy!\n");
            }
        } else CCSBot_Attack(self, threat);
    }
    bots->m_lastSeenEnemyTimestamp = gpGlobals->time;
    return thrown;
}

/* do we still see our enemy, and is it alive? */
static inline void UpdateEnemy(CCSBot *self)
{
    if (EHandle_IsValid(&self->m_enemy) && CCSBot_IsAwareOfEnemyDeath(self)) EHandle_Set(&self->m_enemy, NULL);
    if (EHandle_IsValid(&self->m_enemy)) {
        if (CCSBot_IsPlayerVisible(self, (CBasePlayer *)EHANDLE_Get(&self->m_enemy), false, &self->m_visibleEnemyParts)) {
            self->m_isEnemyVisible = true;
            self->m_lastSawEnemyTimestamp = gpGlobals->time;
            VectorCopy(EHANDLE_Get(&self->m_enemy)->pev->origin, self->m_lastEnemyPosition);
        } else self->m_isEnemyVisible = false;

        if (V_CBaseEntity_IsAlive(EHANDLE_Get(&self->m_enemy))) {
            self->m_enemyDeathTimestamp = 0;
            self->m_isLastEnemyDead = false;
        } else if (self->m_enemyDeathTimestamp == 0) {
            self->m_enemyDeathTimestamp = gpGlobals->time;
            self->m_isLastEnemyDead = true;
        }
    } else self->m_isEnemyVisible = false;
    /* look at them for some more time */
    self->m_isAimingAtEnemy = EHandle_IsValid(&self->m_enemy) && gpGlobals->time - self->m_lastSawEnemyTimestamp < 3.0f;
}

/* a grenade in the hand and nobody there: throw it to where we expect them */
static inline void ThrowGrenadeAhead(CCSBot *self)
{
    vec3_t pos;
    V_CBot_PrimaryAttack(self);                             /* pull the pin */
    if (EHANDLE_IsValid(&self->m_enemy) || !CCSBot_FindApproachPointNearestPath(self, pos)) return;
    if (IsTraceView(self, 6.0f)) {
        vec3_t below = {pos[0], pos[1], pos[2] - 50.0f};
        DrawLine(pos, below, 1, 0, 255, 0);
        DrawLine(self->pev->origin, pos, 1, 0, 255, 0);
    }
    if (CCSBot_IsNoiseHeard(self)) {
        float delta[2] = {self->m_noisePosition[0] - pos[0], self->m_noisePosition[1] - pos[1]};
        if (Vector2D_IsLengthLessThan(delta, 350.0f)) CCSBot_ThrowGrenade(self, pos);
    }
}

static inline void UpdateScenario(CCSBot *self, CCSBotManager *bots)
{
    switch (bots->m_gameScenario) {
    case SCENARIO_DEFUSE_BOMB: {
        /* run from the bomb when it is too late to defuse it */
        float escapeTime = 8.0f - ((xreal)self->m_aggression + self->m_aggression);
        if (self->m_bHasDefuser) escapeTime = escapeTime * 0.66f;
        if ((void *)self->m_state != &self->m_escapeFromBombState && bots->m_isBombPlanted && CCSBot_GetPlantedBombPosition(self) && CCSBotManager_GetBombTimeLeft(bots) < escapeTime
            && (void *)self->m_state != &self->m_defuseBombState && !self->m_isAttacking)
            CCSBot_EscapeFromBomb(self);
        break;
    }
    case SCENARIO_RESCUE_HOSTAGES:
        if (self->m_iTeam == CT) CCSBot_UpdateHostageEscortCount(self);
        break;
    }
}

/* 163100: CCSBotManager_GetBombTimeLeft */
float CCSBotManager_GetBombTimeLeft(CCSBotManager *self) { return g_pGameRules->m_iC4Timer - ((xreal)gpGlobals->time - self->m_bombPlantTimestamp); }

/* 1617B0: CCSBotManager_IsOnOffense */
bool CCSBotManager_IsOnOffense(CCSBotManager *self, CCSBot *me)
{
    bool isOnDefense = false;
    switch (self->m_gameScenario) {
    case SCENARIO_DEFUSE_BOMB: isOnDefense = me->m_iTeam == CT; break;
    case SCENARIO_RESCUE_HOSTAGES:
    case SCENARIO_ESCORT_VIP: isOnDefense = me->m_iTeam == TERRORIST; break;
    }
    return !isOnDefense;
}

/* 1736C0: CCSBot_Update */
void CCSBot_Update(CCSBot *self)
{
    CCSBotManager *bots = TheBots;
    if (m_isAnalysisRequested && self->m_processMode == PROCESS_NORMAL) {
        m_isAnalysisRequested = false;
        CCSBot_StartAnalyzeAlphaProcess(self);
    }
    switch (self->m_processMode) {
    case PROCESS_LEARN: SV_SysError("PROCESS_LEARN called!\n", 1); return;      /* the PC version learns the map by walking */
    case PROCESS_ANALYZE_ALPHA: CCSBot_UpdateAnalyzeAlphaProcess(self); return;
    case PROCESS_ANALYZE_BETA: CCSBot_UpdateAnalyzeBetaProcess(self); return;
    case PROCESS_SAVE: CCSBot_UpdateSaveProcess(self); return;
    }
    if (!V_CBaseEntity_IsAlive(self)) {
        self->m_diedLastRound = true;
        return;
    }

    if (IsTraceView(self, 100.0f)) DrawAim(self);
    if (IsTraceView(self, 2.0f)) CCSBot_DrawApproachPoints(self);
    if (IsTraceView(self, 4.0f)) DrawSpotEncounter(self);
    if (cv_bot_traceview.value == 1.0f && CBot_IsLocalPlayerWatchingMe(self)) DrawLookAhead(self);
    if (cv_bot_stop.value != 0) return;

    CCSBot_StuckCheck(self);
    if (self->m_noiseTimestamp > 0 && gpGlobals->time - self->m_noiseTimestamp > 20.0f) self->m_noiseTimestamp = 0;     /* old noises are forgotten */

    /* where are we? */
    if (!self->m_currentArea || !CNavArea_Contains(self->m_currentArea, self->pev->origin)) self->m_currentArea = CNavAreaGrid_GetNavArea(&TheNavAreaGrid, self->pev->origin, 120.0f);
    if (self->m_currentArea && self->m_currentArea != self->m_lastKnownArea) {
        self->m_lastKnownArea = self->m_currentArea;
        self->m_currentArea->m_clearedTimestamp[self->m_iTeam - 1] = gpGlobals->time;
    }
    const float *view = self->m_approachPointViewPosition, *origin = self->pev->origin;
    xreal x = (xreal)view[0] - origin[0], y = (xreal)view[1] - origin[1], z = (xreal)view[2] - origin[2];
    if (x * x + y * y + z * z > 50.0f * 50.0f) {
        CCSBot_ComputeApproachPoints(self);
        VectorCopy(self->pev->origin, self->m_approachPointViewPosition);
    }
    if (cv_bot_show_nav.value > 0 && self->m_lastKnownArea) CNavArea_DrawConnectedAreas(self->m_lastKnownArea);

    /* blinded: stumble around */
    if (IsBlind(self)) {
        if (!CCSBot_IsAtHidingSpot(self))
            switch (self->m_blindMoveDir) {
            case FORWARD: V_CBot_MoveForward(self); break;
            case RIGHT: V_CBot_StrafeRight(self); break;
            case BACKWARD: V_CBot_MoveBackward(self); break;
            case LEFT: V_CBot_StrafeLeft(self); break;
            default: V_CBot_Crouch(self); break;
            }
        if (self->m_blindFire) V_CBot_PrimaryAttack(self);
        return;
    }

    /* the bomb carrier is at our zone */
    if (self->m_task == GUARD_BOMB_ZONE && (xreal)gpGlobals->time - bots->m_radioMsgTimestamp[EVENT_RADIO_NEED_BACKUP - EVENT_START_RADIO_1][self->m_iTeam - 1] > 10.0f) {
        CBasePlayer *enemy = CCSBot_GetImportantEnemy(self, true);
        if (enemy && IsBombCarrier(enemy)) CCSBot_SendRadioMessage(self, EVENT_RADIO_NEED_BACKUP);
    }

    CBasePlayer *threat = CCSBot_GetRecognizedEnemy(self);
    bool thrown = threat && ReactToThreat(self, bots, threat);
    UpdateEnemy(self);
    if (!(gpGlobals->time > self->m_ignoreEnemiesTimer.m_timestamp) || self->m_disposition == IGNORE_ENEMIES) CCSBot_FireWeaponAtEnemy(self);     /* shoot, though we do not attack */

    /* weapons */
    if (!thrown && CCSBot_IsUsingGrenade(self)) ThrowGrenadeAhead(self);
    if ((void *)self->m_state == &self->m_huntState && CCSBot_IsWellPastSafe(self) && CCSBot_IsUsingGrenade(self)) CCSBot_EquipBestWeapon(self);     /* keep it for later */
    if (!CCSBot_IsSafe(self) && !CCSBot_IsUsingGrenade(self) && (CBot_IsActiveWeaponOutOfAmmo((CBot *)self) || (CCSBot_IsUsingKnife(self) && (void *)self->m_state != &self->m_escapeFromBombState))) CCSBot_EquipBestWeapon(self);
    if (!CBot_IsActiveWeaponReloading((CBot *)self) && CCSBot_IsUsingPistol(self) && !CCSBot_IsPrimaryWeaponEmpty(self) && gpGlobals->time - self->m_lastSawEnemyTimestamp > 5.0f) CCSBot_EquipBestWeapon(self);
    CCSBot_ReloadCheck(self);
    CCSBot_RespondToRadioCommands(self);

    /* make way for others */
    if (gpGlobals->time - self->m_avoidTimestamp < 0.33f && EHANDLE_IsValid(&self->m_avoid)) CCSBot_StrafeAwayFromPosition(self, EHANDLE_Get(&self->m_avoid)->pev->origin);
    else EHandle_Set(&self->m_avoid, NULL);

    /* crouch in the middle of a jump */
    if (self->m_isJumpCrouching) {
        if (!self->m_isJumpCrouched && gpGlobals->time - self->m_jumpCrouchTimestamp > 0.15f) {
            V_CBot_Crouch(self);
            self->m_isJumpCrouched = true;
        }
        if (gpGlobals->time - self->m_jumpCrouchTimestamp > 0.5f) {
            self->m_isJumpCrouching = false;
            self->m_isJumpCrouched = false;
            V_CBot_StandUp(self);
        }
    }

    /* no scope while we walk around */
    if (!CCSBot_IsAtHidingSpot(self) && !self->m_isAttacking && self->m_pActiveItem && IsSniperRifle(self->m_pActiveItem) && CBot_IsUsingScope((CBot *)self)) V_CBot_SecondaryAttack(self);
    CCSBot_UpdatePeripheralVision(self);
    UpdateScenario(self, bots);

    /* low morale: hide at the end of the safe time, when the first enemies come */
    if (self->m_morale < 0 && CCSBot_IsSafe(self) && self->m_safeTime - GetElapsedRoundTime() < 2.0f && (void *)self->m_state == &self->m_huntState) {
        int morale = self->m_morale;
        if (g_engfuncs.pfnRandomFloat(0, 100.0f) < (xreal)morale * -40.0f && (CCSBotManager_IsOnOffense(bots, self) || !bots->m_isDefenseRushing)) {
            SetDisposition(self, OPPORTUNITY_FIRE);
            CNavArea *area = self->m_lastKnownArea;
            CCSBot_HideNearArea(self, area, g_engfuncs.pfnRandomFloat(3.0f, 15.0f), 750.0f, false);
        }
    }

    if (self->m_isAttacking) V_BotState_OnUpdate((BotState *)&self->m_attackState, self);
    else V_BotState_OnUpdate((BotState *)self->m_state, self);
}
