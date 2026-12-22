/* cs_bot_c2.c - CCSBot, small queries (decompiled from default.xbe; ReGameDLL cs_bot.h, cs_bot.cpp) */
#include "cs_bot_c2.h"

/* 171E20: CBot_IsActiveWeaponReloading */
bool CBot_IsActiveWeaponReloading(CBot *self)
{
    CBasePlayerWeapon *weapon = self->m_pActiveItem;
    return weapon && (weapon->m_fInReload || weapon->m_fInSpecialReload);
}

static inline void MakePlayerVectors(CBasePlayer *player)
{
    vec3_t angles;
    VectorAdd(player->pev->v_angle, player->pev->punchangle, angles);
    UTIL_MakeVectors(angles);
}

/* 171E50: CBot_IsPlayerFacingMe */
bool CBot_IsPlayerFacingMe(void *self, CBasePlayer *pOther)
{
    CBasePlayer *me = self;
    vec3_t toOther;
    VectorSubtract(pOther->pev->origin, me->pev->origin, toOther);
    MakePlayerVectors(pOther);
    return (xreal)gpGlobals->v_forward[0] * toOther[0] + (xreal)gpGlobals->v_forward[1] * toOther[1] < 0;
}

/* 171F00: CBot_IsPlayerLookingAtMe */
bool CBot_IsPlayerLookingAtMe(void *self, CBasePlayer *pOther)
{
    CBasePlayer *me = self;
    vec3_t toOther;
    VectorSubtract(pOther->pev->origin, me->pev->origin, toOther);
    Vector_NormalizeInPlace(toOther);
    MakePlayerVectors(pOther);
    return (xreal)gpGlobals->v_forward[0] * toOther[0] + (xreal)gpGlobals->v_forward[1] * toOther[1] < -0.9f;
}

/* 1720D0: CCSBot_GetSurpriseDelay */
float CCSBot_GetSurpriseDelay(CCSBot *self) { return gpGlobals->time - self->m_surpriseTimestamp < 5.0f ? self->m_surpriseDelay : 0; }

/* 172100: CCSBot_SetTask */
void CCSBot_SetTask(CCSBot *self, int task, void *pEntity)
{
    self->m_task = task;
    EHandle_Set(&self->m_taskEntity, pEntity);
}

/* 172140: CCSBot_IsNoiseHeard - only after the reaction time */
bool CCSBot_IsNoiseHeard(CCSBot *self) { return self->m_noiseTimestamp > 0 && gpGlobals->time - self->m_noiseTimestamp >= self->m_reactionTime; }

/* 172180: CCSBot_GetEnemy */
CBasePlayer *CCSBot_GetEnemy(CCSBot *self) { return (CBasePlayer *)EHandle_Get(&self->m_enemy); }

/* 1721A0: CCSBot_IsLookingAtSpot - with at least the given priority */
bool CCSBot_IsLookingAtSpot(CCSBot *self, int pri) { return self->m_lookAtSpotState != NOT_LOOKING_AT_SPOT && self->m_lookAtSpotPriority >= pri; }

/* 1721C0: CCSBot_IsViewMoving */
bool CCSBot_IsViewMoving(CCSBot *self, float angleVelThreshold)
{
    if (self->m_lookYawVel < angleVelThreshold && self->m_lookYawVel > -angleVelThreshold && self->m_lookPitchVel < angleVelThreshold && self->m_lookPitchVel > -angleVelThreshold) return false;
    return true;
}

/* 172220: CCSBot_IsEnemyPartVisible */
bool CCSBot_IsEnemyPartVisible(CCSBot *self, byte part) { return self->m_isEnemyVisible && (self->m_visibleEnemyParts & part); }

/* 172250: CCSBot_GetZoomLevel */
int CCSBot_GetZoomLevel(CCSBot *self)
{
    if (self->m_iFOV > 60.0f) return NO_ZOOM;
    if (self->m_iFOV > 25.0f) return LOW_ZOOM;
    return HIGH_ZOOM;
}

/* 172280: CCSBot_GetFeetZ */
float CCSBot_GetFeetZ(CCSBot *self) { return self->pev->origin[2] - (self->m_isCrouching ? 18.0f : 36.0f); }

/* 1722B0: CCSBot_IsAwareOfEnemyDeath - did we notice that our enemy died? */
bool CCSBot_IsAwareOfEnemyDeath(CCSBot *self)
{
    if (!EHandle_IsValid(&self->m_enemy)) return true;
    if (V_CBaseEntity_IsAlive(EHandle_Get(&self->m_enemy))) return false;
    return 1.0f - (xreal)self->m_skill < (xreal)gpGlobals->time - self->m_enemyDeathTimestamp;
}

/* 172320: CCSBot_IsNotMoving */
bool CCSBot_IsNotMoving(CCSBot *self) { return DotProduct(self->pev->velocity, self->pev->velocity) < 100.0f; }

/* 172360: CCSBot_GetEyePosition */
float *CCSBot_GetEyePosition(CCSBot *self)
{
    VectorAdd(self->pev->origin, self->pev->view_ofs, self->m_eyePos);
    return self->m_eyePos;
}

static inline void DebugSound(CCSBot *self, const char *sample)
{
    if (CBot_IsLocalPlayerWatchingMe(self) && cv_bot_debug.value > 0) EMIT_SOUND_DYN(sample, ENT(self->pev), 3 /* CHAN_ITEM */, 1.0f, 0.8f, 0, 100);
}

/* 173200: CCSBot_ResetStuckMonitor */
void CCSBot_ResetStuckMonitor(CCSBot *self)
{
    if (self->m_isStuck) DebugSound(self, "buttons/bell1.wav");
    self->m_isStuck = false;
    self->m_stuckTimestamp = 0;
    self->m_stuckJumpTimestamp = 0;
    self->m_avgVelIndex = 0;
    self->m_avgVelCount = 0;
    self->m_areaEnteredTimestamp = gpGlobals->time;
}

/* 173290: CCSBot_StuckCheck - are we moving much slower than we should? */
void CCSBot_StuckCheck(CCSBot *self)
{
    if (self->m_isStuck) {
        /* we are stuck: see if we have moved far enough to be considered unstuck */
        vec3_t delta;
        VectorSubtract(self->pev->origin, self->m_stuckSpot, delta);
        if (DotProduct(delta, delta) > 75.0f * 75.0f) {
            CCSBot_ResetStuckMonitor(self);
            CBot_PrintIfWatched(self, "UN-STUCK\n");
        }
    } else {
        /* sample the velocity; vertical movement during a jump does not count */
        vec3_t delta;
        VectorSubtract(self->pev->origin, self->m_lastOrigin, delta);
        if (CBot_IsJumping((CBot *)self)) delta[2] = 0;
        self->m_avgVel[self->m_avgVelIndex++] = Length(delta) / g_flBotFullThinkInterval;
        if (self->m_avgVelIndex == MAX_VEL_SAMPLES) self->m_avgVelIndex = 0;

        if (self->m_avgVelCount < MAX_VEL_SAMPLES) self->m_avgVelCount++;
        else {
            xreal avgVel = 0;
            for (int i = 0; i < self->m_avgVelCount; i++) avgVel += self->m_avgVel[i];
            avgVel /= self->m_avgVelCount;
            if (avgVel < (self->m_pathLadder ? 10.0f : 20.0f)) {
                self->m_stuckTimestamp = gpGlobals->time;
                VectorCopy(self->pev->origin, self->m_stuckSpot);
                self->m_stuckJumpTimestamp = g_engfuncs.pfnRandomFloat(0, 0.5f) + self->m_stuckTimestamp;
                CBot_PrintIfWatched(self, "STUCK\n");
                DebugSound(self, "buttons/button11.wav");
                self->m_isStuck = true;
            }
        }
    }
    VectorCopy(self->pev->origin, self->m_lastOrigin);
}

/* 174760: CCSBot_Jump - no jumping in crouch areas */
bool CCSBot_Jump(CCSBot *self, bool mustJump)
{
    if (self->m_lastKnownArea && (self->m_lastKnownArea->m_attributeFlags & NAV_CROUCH)) return false;
    return CBot_Jump((CBot *)self, mustJump);
}

/* 1749A0: CCSBot_TakeDamage */
int CCSBot_TakeDamage(CCSBot *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType)
{
    CBasePlayer *attacker = (CBasePlayer *)GetClassPtr_CBaseEntity(pevInflictor);
    if (V_CBaseEntity_IsPlayer(attacker) && V_CBaseEntity_IsPlayer(attacker) && V_CBaseEntity_IsAlive(attacker) && attacker->m_iTeam != self->m_iTeam) {
        CBasePlayer *lastAttacker = self->m_attacker;
        float lastAttackedTimestamp = self->m_attackedTimestamp;
        self->m_attacker = attacker;
        self->m_attackedTimestamp = gpGlobals->time;
        CCSBot_AdjustSafeTime(self);

        /* attacked by somebody we do not see: panic, unless busy with a visible enemy */
        if (!IsSurprised(self) && (attacker != lastAttacker || self->m_attackedTimestamp != lastAttackedTimestamp) && !CCSBot_IsPlayerVisible(self, attacker, true, NULL)) {
            bool panic = true;
            if (self->m_isAttacking && self->m_isEnemyVisible) {
                float unskilled = 1.0f - self->m_skill;
                xreal roll = g_engfuncs.pfnRandomFloat(0, 100.0f);
                panic = (xreal)unskilled * unskilled * 50.0f > roll;
            }
            if (panic) CCSBot_Panic(self, self->m_attacker);
        }
    }
    return CBasePlayer_TakeDamage(self, pevInflictor, pevAttacker, flDamage, bitsDamageType);
}

/* 174B00: CCSBot_Killed */
void CCSBot_Killed(CCSBot *self, entvars_t *pevAttacker, int iGib)
{
    CBot_PrintIfWatched(self, "Killed( attacker = %s )\n", STRING(pevAttacker->netname));
    /* remember that people die here */
    IncreaseDangerNearby(self->m_iTeam - 1, 1.0f, self->m_lastKnownArea, self->pev->origin, 500.0f);
    CBasePlayer_Killed(self, pevAttacker, iGib);
}

/* 174B60: CCSBot_BotTouch */
void CCSBot_BotTouch(CCSBot *self, void *pOther)
{
    CBaseEntity *other = pOther;
    if (V_CBaseEntity_IsPlayer(other)) {
        if (self->m_state == &self->m_defuseBombState) return;          /* the defuser is not pushed away */
        /* players of higher priority (smaller number) are avoided */
        unsigned otherPri = V_CCSBotManager_GetPlayerPriority(TheBots, other);
        unsigned myPri = V_CCSBotManager_GetPlayerPriority(TheBots, self);
        if (myPri < otherPri) return;
        if (EHANDLE_IsValid(&self->m_avoid) && (unsigned)V_CCSBotManager_GetPlayerPriority(TheBots, EHandle_Get(&self->m_avoid)) < otherPri) return;
        EHANDLE_Set(&self->m_avoid, other);
        self->m_avoidTimestamp = gpGlobals->time;
        return;
    }
    /* break breakable things in our way */
    if (other->pev->takedamage != 1.0f || self->m_isAttacking) return;
    if (FStrEq_("func_breakable", STRING(other->pev->classname))) {
        vec3_t center;
        for (int i = 0; i < 3; i++) center[i] = ((xreal)other->pev->absmax[i] + other->pev->absmin[i]) * 0.5f;
        CCSBot_SetLookAt(self, "Breakable", center, PRIORITY_HIGH, 0.2f, false, 5.0f);
        if (CCSBot_IsUsingGrenade(self)) CCSBot_ThrowGrenade(self, center);
        else V_CBot_PrimaryAttack(self);
    }
}

/* 174CD0: IsRadioCommand - is the radio message an order (and not just information)? */
bool IsRadioCommand(int event)
{
    switch (event) {
    case EVENT_RADIO_AFFIRMATIVE:
    case EVENT_RADIO_NEGATIVE:
    case EVENT_RADIO_ENEMY_SPOTTED:
    case EVENT_RADIO_SECTOR_CLEAR:
    case EVENT_RADIO_REPORTING_IN:
    case EVENT_RADIO_REPORT_IN_TEAM:
    case EVENT_RADIO_ENEMY_DOWN:
        return false;
    }
    return true;
}

/* 175BB0: CCSBot_SetEnemy */
void CCSBot_SetEnemy(CCSBot *self, void *pEnemy)
{
    if (EHandle_Get(&self->m_enemy) == pEnemy) return;
    EHandle_Set(&self->m_enemy, pEnemy);
    self->m_currentEnemyAcquireTimestamp = gpGlobals->time;
}

/* 177160: CCSBot_Panic - surprised by an enemy: look around in panic */
void CCSBot_Panic(CCSBot *self, CBasePlayer *pEnemy)
{
    if (IsSurprised(self)) return;
    float yaw = self->pev->v_angle[YAW];
    float dir[2], perp[2];
    vec3_t spot;
    dir[0] = BotCOS(yaw);
    dir[1] = BotCOS(yaw - 90.0f);
    perp[0] = -dir[1];
    perp[1] = dir[0];
    const float *origin = self->pev->origin;

    if (self->m_skill < 0.5f) {
        /* inexperienced: turn around and look anywhere */
        xreal shift = g_engfuncs.pfnRandomFloat(-200.0f, 200.0f);
        shift += shift;
        spot[0] = origin[0] - (xreal)dir[0] * 200.0f + perp[0] * shift;
        spot[1] = origin[1] - (xreal)dir[1] * 200.0f + perp[1] * shift;
    } else {
        /* look into the quadrant the attack came from */
        float toEnemy[2] = {pEnemy->pev->origin[0] - origin[0], pEnemy->pev->origin[1] - origin[1]};
        Vector2D_NormalizeInPlace(toEnemy);
        float dot = (xreal)toEnemy[1] * dir[1] + (xreal)toEnemy[0] * dir[0];
        xreal shift = g_engfuncs.pfnRandomFloat(-75.0f, 75.0f);
        if (dot > 0.7071f) {
            /* ahead */
            spot[0] = perp[0] * shift + origin[0] + (xreal)dir[0] * 100.0f;
            spot[1] = perp[1] * shift + origin[1] + (xreal)dir[1] * 100.0f;
        } else if (dot < -0.7071f) {
            /* behind */
            spot[0] = origin[0] - (xreal)dir[0] * 100.0f + perp[0] * shift;
            spot[1] = origin[1] - (xreal)dir[1] * 100.0f + perp[1] * shift;
        } else if ((xreal)toEnemy[0] * perp[0] + (xreal)toEnemy[1] * perp[1] > 0) {
            /* to one side */
            spot[0] = dir[0] * shift + origin[0] + (xreal)perp[0] * 100.0f;
            spot[1] = dir[1] * shift + origin[1] + (xreal)perp[1] * 100.0f;
        } else {
            spot[0] = origin[0] - (xreal)perp[0] * 100.0f + dir[0] * shift;
            spot[1] = origin[1] - (xreal)perp[1] * 100.0f + dir[1] * shift;
        }
    }
    spot[2] = g_engfuncs.pfnRandomFloat(-50.0f, 50.0f) + self->pev->origin[2];
    self->m_surpriseDelay = g_engfuncs.pfnRandomFloat(0.1f, 0.2f);
    self->m_surpriseTimestamp = gpGlobals->time;
    CCSBot_SetLookAt(self, "Panic", spot, PRIORITY_HIGH, 0, false, 5.0f);
    CBot_PrintIfWatched(self, "Aaaah!\n");
}

/* 177490: CCSBot_GetPlantedBombPosition - NULL if unknown to us */
float *CCSBot_GetPlantedBombPosition(CCSBot *self) { return self->m_plantedBomb ? self->m_plantedBomb->pev->origin : NULL; }

/* 179100: CCSBot_SendRadioMessage */
void CCSBot_SendRadioMessage(CCSBot *self, int event)
{
    if (event <= EVENT_START_RADIO_1 || event >= EVENT_END_RADIO) return;
    self->m_voiceFeedbackStartTimestamp = 0;
    if (gpGlobals->time - self->m_lastRadioSentTimestamp < 2.0f) return;
    CBot_PrintIfWatched(self, "%3.1f: SendRadioMessage( %s )\n", gpGlobals->time, g_radioEventNames[event]);
    TheBots->m_radioMsgTimestamp[event - EVENT_START_RADIO_1][self->m_iTeam - 1] = gpGlobals->time;
    self->m_lastRadioSentTimestamp = gpGlobals->time;

    /* the menu slot of the message as text */
    const char *radio;
    char slot[2] = "";
    if (event > EVENT_START_RADIO_1 && event < EVENT_START_RADIO_2) {
        slot[0] = event - EVENT_START_RADIO_1 + '0';
        radio = "radio1";
    } else if (event > EVENT_START_RADIO_2 && event < EVENT_START_RADIO_3) {
        slot[0] = event - EVENT_START_RADIO_2 + '0';
        radio = "radio2";
    } else {
        slot[0] = event - EVENT_START_RADIO_3 + '0';
        radio = "radio3";
    }
    CBot_ClientCommand(self, radio, NULL, NULL, NULL);
    CBot_ClientCommand(self, "menuselect", slot, NULL, NULL);
    CBot_ClientCommand(self, "menuselect", "10", NULL, NULL);
}

static inline xreal GetElapsedRoundTime(void) { return (xreal)gpGlobals->time - TheBots->m_roundStartTimestamp; }

/* 17A080: CCSBot_IsSafe - are we in the early, safe part of the round? */
bool CCSBot_IsSafe(CCSBot *self) { return GetElapsedRoundTime() < self->m_safeTime; }

/* 17A0B0: CCSBot_IsWellPastSafe */
bool CCSBot_IsWellPastSafe(CCSBot *self) { return GetElapsedRoundTime() > (xreal)self->m_safeTime * 1.25f; }

/* 17A0E0: CCSBot_AdjustSafeTime - met an enemy during the safe time: it is shorter than we thought */
void CCSBot_AdjustSafeTime(CCSBot *self)
{
    xreal elapsed = GetElapsedRoundTime();
    if (elapsed < self->m_safeTime) self->m_safeTime = elapsed - 2.0f;
}

/* 17A110: CCSBot_HasNotSeenEnemyForLongTime */
int CCSBot_HasNotSeenEnemyForLongTime(CCSBot *self) { return gpGlobals->time - self->m_lastSawEnemyTimestamp > 30.0f; }

/* 1790D0: CCSBot_GetAttacker - the living enemy that hurt us last */
CBasePlayer *CCSBot_GetAttacker(CCSBot *self) { return self->m_attacker && V_CBaseEntity_IsAlive(self->m_attacker) ? self->m_attacker : NULL; }
