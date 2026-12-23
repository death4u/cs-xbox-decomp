/* cs_bot_attack_c2.c - behaviour state Attack (decompiled from default.xbe; ReGameDLL states/cs_bot_attack.cpp, game_shared/bot/bot.h) */
#include "cs_bot_c2.h"
enum { STEADY_ON, SLIDE_LEFT, SLIDE_RIGHT, JUMP };      /* DodgeStateType */
enum { NUM_ATTACK_STATES = 4, MAX_POSTURE_STACK = 8 };

static inline bool Chance(float percent) { return g_engfuncs.pfnRandomFloat(0, 100.0f) < percent; }

/* 183240: CBasePlayer_IsReloading */
bool CBasePlayer_IsReloading(CBasePlayer *self)
{
    CBasePlayerWeapon *weapon = self->m_pActiveItem;
    return weapon && weapon->m_fInReload;
}

/* 183260: CBot_PushPostureContext - remember if we run and crouch */
void CBot_PushPostureContext(CBot *self)
{
    if (self->m_postureStackIndex == MAX_POSTURE_STACK) {
        if (self->pev) CBot_PrintIfWatched(self, "PushPostureContext() overflow error!\n");
        return;
    }
    self->m_postureStack[self->m_postureStackIndex].isRunning = self->m_isRunning;
    self->m_postureStack[self->m_postureStackIndex].isCrouching = self->m_isCrouching;
    self->m_postureStackIndex++;
}

/* 1832B0: CBot_PopPostureContext */
void CBot_PopPostureContext(CBot *self)
{
    if (self->m_postureStackIndex == 0) {
        if (self->pev) CBot_PrintIfWatched(self, "PopPostureContext() underflow error!\n");
        self->m_isRunning = true;
        self->m_isCrouching = false;
        return;
    }
    self->m_postureStackIndex--;
    self->m_isRunning = self->m_postureStack[self->m_postureStackIndex].isRunning;
    self->m_isCrouching = self->m_postureStack[self->m_postureStackIndex].isCrouching;
}

/* 183330: CCSBot_SetGoalEntity */
void CCSBot_SetGoalEntity(CCSBot *self, void *entity) { EHandle_Set(&self->m_goalEntity, entity); }

/* 183360: CCSBot_GetGoalEntity */
CBaseEntity *CCSBot_GetGoalEntity(CCSBot *self) { return EHandle_Get(&self->m_goalEntity); }

/* 183380: CCSBot_GetNoisePosition - NULL if we hear none */
float *CCSBot_GetNoisePosition(CCSBot *self) { return self->m_noiseTimestamp > 0 ? self->m_noisePosition : NULL; }

/* 1847F0: AttackState_OnEnter */
void AttackState_OnEnter(AttackState *self, CCSBot *me)
{
    CBasePlayer *enemy = CCSBot_GetEnemy(me);
    CBot_PushPostureContext((CBot *)me);
    DestroyPath(me);

    /* sneak up on them with the knife */
    if (enemy && ActiveWeaponIs(me, WEAPON_KNIFE) && !CBot_IsPlayerFacingMe(me, enemy)) V_CBot_Walk(me);
    else V_CBot_Run(me);
    if (me->m_pathLadder) {                                 /* get off the ladder (never: the path is destroyed above) */
        V_CBot_Jump(me, true);
        DestroyPath(me);
    }

    self->m_repathTimer.m_timestamp = -1.0f;
    self->m_haveSeenEnemy = me->m_isEnemyVisible;
    self->m_nextDodgeStateTimestamp = 0;
    self->m_firstDodge = true;
    self->m_isEnemyHidden = false;
    self->m_reacquireTimestamp = 0;
    self->m_pinnedDownTimestamp = (xreal)g_engfuncs.pfnRandomFloat(7.0f, 10.0f) + gpGlobals->time;
    self->m_shieldToggleTimestamp = (xreal)g_engfuncs.pfnRandomFloat(2.0f, 10.0f) + gpGlobals->time;
    self->m_shieldForceOpen = false;
    if ((void *)me->m_state == &me->m_escapeFromBombState) CCSBot_EquipBestWeapon(me);      /* we ran with the knife */

    if (ActiveWeaponIs(me, WEAPON_KNIFE)) {
        self->m_crouchAndHold = false;
        V_CBot_StandUp(me);
    } else {
        if (!self->m_crouchAndHold && enemy) {
            vec3_t toEnemy, origin, eyes;
            float crouchFarRange = 750.0f, crouchChance;
            if (me->m_pActiveItem && IsSniperRifle(me->m_pActiveItem)) crouchChance = 50.0f;
            else {
                VectorSubtract(me->pev->origin, enemy->pev->origin, toEnemy);
                if (Vector_IsLengthGreaterThan(toEnemy, crouchFarRange)) crouchChance = 50.0f;
                else crouchChance = (1.0f - (xreal)me->m_aggression) * 20.0f;
            }
            if (Chance(crouchChance)) {
                /* only if we can still see them then */
                TraceResult result;
                VectorCopy(me->pev->origin, origin);
                if (!me->m_isCrouching) origin[2] -= 20.0f;
                edict_t *skip = ENT(me->pev);
                UTIL_TraceLine(origin, V_CBaseEntity_EyePosition(enemy, eyes), ignore_monsters | ignore_glass, skip, &result);
                if (result.flFraction == 1.0f) self->m_crouchAndHold = true;
            }
        }
        if (self->m_crouchAndHold) {
            V_CBot_Crouch(me);
            CBot_PrintIfWatched(me, "Crouch and hold attack!\n");
        }
    }
    self->m_scopeTimestamp = 0;
    self->m_didAmbushCheck = false;
    self->m_dodge = g_engfuncs.pfnRandomFloat(0, 100.0f) < (xreal)me->m_skill * 80.0f;
    self->m_isCoward = Chance(66.6f);
}

/* 184AD0: CCSBot_StopAttacking */
void CCSBot_StopAttacking(CCSBot *self)
{
    if (self->m_task == SNIPING) {                          /* stay in our sniper's nest */
        CCSBot_HideNearArea(self, self->m_lastKnownArea, -1.0f, 50.0f, false);
        return;
    }
    CBot_PrintIfWatched(self, "ATTACK END\n");
    V_BotState_OnExit((BotState *)&self->m_attackState, self);
    self->m_isAttacking = false;
}

static inline bool ShouldRetreat(AttackState *self, CCSBot *me)
{
    if (gpGlobals->time > self->m_pinnedDownTimestamp) return true;
    if (me->m_nearbyFriendCount >= me->m_nearbyEnemyCount - 1) return false;
    return self->m_isCoward || me->m_nearbyEnemyCount - me->m_nearbyFriendCount - 1 >= 2;       /* outnumbered */
}

static void AttackWithKnife(AttackState *self, CCSBot *me, CBasePlayer *enemy)
{
    vec3_t delta;
    self->m_crouchAndHold = false;
    V_CBot_StandUp(me);
    if (CBot_IsPlayerFacingMe(me, enemy)) V_CBot_Run(me);
    else V_CBot_Walk(me);
    CCSBot_FireWeaponAtEnemy(me);

    /* chase them; a new path if they have moved far from the end of ours */
    bool repath = !me->m_pathLength;
    if (!repath) {
        VectorSubtract(me->m_path[me->m_pathLength - 1].pos, enemy->pev->origin, delta);
        repath = Vector_IsLengthGreaterThan(delta, 100.0f);
    }
    if (repath && CountdownTimer_IsElapsed(&self->m_repathTimer)) {
        const float *goal = enemy->pev->origin;
        CCSBot_ComputePath(me, CNavAreaGrid_GetNearestNavArea(&TheNavAreaGrid, goal, false), goal, FASTEST_ROUTE);
        CountdownTimer_Start(&self->m_repathTimer, 0.5f);
    }
    if (CCSBot_UpdatePathMovement(me, false) != PROGRESSING) DestroyPath(me);
}

/* use the shield while they look at us, but open it now and then to shoot */
static inline void UpdateShield(AttackState *self, CCSBot *me, CBasePlayer *enemy)
{
    bool wantShield = me->m_isEnemyVisible && !self->m_shieldForceOpen && !CBasePlayer_IsReloading(enemy) && !CBasePlayer_IsReloading((CBasePlayer *)me) && CBot_IsPlayerLookingAtMe(me, enemy);
    if (!CBasePlayer_IsProtectedByShield((CBasePlayer *)me) == wantShield) V_CBot_SecondaryAttack(me);
    if (gpGlobals->time > self->m_shieldToggleTimestamp) {
        self->m_shieldToggleTimestamp = (xreal)g_engfuncs.pfnRandomFloat(0.5f, 2.0f) + gpGlobals->time;
        self->m_shieldForceOpen = !self->m_shieldForceOpen;
    }
}

static void Dodge(AttackState *self, CCSBot *me, CBasePlayer *enemy)
{
    float range = Distance2D(enemy->pev->origin, me->pev->origin);
    const float hysteresisRange = 125.0f;
    float minRange = me->m_combatRange - hysteresisRange;
    xreal maxRange = (xreal)me->m_combatRange + hysteresisRange;

    /* keep the best distance (good ones don't move that way while they shoot) */
    if (me->m_skill < 0.66f || !me->m_isEnemyVisible) {
        if (range > maxRange) V_CBot_MoveForward(me);
        else if (range < minRange) V_CBot_MoveBackward(me);
    }

    /* don't dodge if they are far away or not looking */
    if (range > 2000.0f || !CBot_IsPlayerFacingMe(me, enemy)) {
        self->m_dodgeState = STEADY_ON;
        self->m_nextDodgeStateTimestamp = 0;
    } else if (gpGlobals->time >= self->m_nextDodgeStateTimestamp) {
        int next;
        do {
            /* good ones may jump first */
            if (self->m_firstDodge && me->m_skill > 0.5f && Chance(33.3f)) next = g_engfuncs.pfnRandomLong(0, NUM_ATTACK_STATES - 1);
            else next = g_engfuncs.pfnRandomLong(0, NUM_ATTACK_STATES - 2);
        } while (next == self->m_dodgeState);
        self->m_dodgeState = next;
        self->m_nextDodgeStateTimestamp = (xreal)g_engfuncs.pfnRandomFloat(0.3f, 1.0f) + gpGlobals->time;
        self->m_firstDodge = false;
    }
    switch (self->m_dodgeState) {
    case SLIDE_LEFT: V_CBot_StrafeLeft(me); break;
    case SLIDE_RIGHT: V_CBot_StrafeRight(me); break;
    case JUMP:
        if (me->m_isEnemyVisible) V_CBot_Jump(me, false);
    }
}

/* 184B20: AttackState_OnUpdate */
void AttackState_OnUpdate(AttackState *self, CCSBot *me)
{
    vec3_t delta;
    CCSBot_ResetStuckMonitor(me);
    me->m_isRapidFiring = false;
    CBasePlayerWeapon *weapon = ActiveWeapon(me);
    if (weapon && (weapon->m_iId == WEAPON_C4 || weapon->m_iId == WEAPON_HEGRENADE || weapon->m_iId == WEAPON_SMOKEGRENADE || weapon->m_iId == WEAPON_FLASHBANG)) CCSBot_EquipBestWeapon(me);

    CBasePlayer *enemy = CCSBot_GetEnemy(me);
    if (!enemy) {
        CCSBot_StopAttacking(me);
        return;
    }
    if (!self->m_haveSeenEnemy) self->m_haveSeenEnemy = me->m_isEnemyVisible;

    /* pinned down for too long, or too many of them */
    if (CountdownTimer_IsElapsed(&self->m_retreatTimer) && ShouldRetreat(self, me)) {
        CountdownTimer_Start(&self->m_retreatTimer, g_engfuncs.pfnRandomFloat(3.0f, 15.0f));
        if (!CCSBot_TryToRetreat(me)) CBot_PrintIfWatched(me, "I want to retreat, but no safe spots nearby!\n");
    }
    if (ActiveWeaponIs(me, WEAPON_KNIFE)) {
        AttackWithKnife(self, me, enemy);
        return;
    }
    if (HasShield(me)) UpdateShield(self, me, enemy);

    /* sniper rifles are for far, shotguns for near enemies */
    weapon = ActiveWeapon(me);
    if (weapon) {
        bool wrongRange = false;
        if (IsSniperRifle((CBasePlayerItem *)weapon)) {
            VectorSubtract(enemy->pev->origin, me->pev->origin, delta);
            wrongRange = Vector_IsLengthLessThan(delta, 310.0f);
        } else if (weapon->m_iId == WEAPON_XM1014 || weapon->m_iId == WEAPON_M3) {
            VectorSubtract(enemy->pev->origin, me->pev->origin, delta);
            wrongRange = Vector_IsLengthGreaterThan(delta, 1000.0f);
        }
        if (wrongRange) CCSBot_EquipPistol(me);
    }

    /* look through the scope, and wait a moment before the shot */
    if (me->m_pActiveItem && IsSniperRifle(me->m_pActiveItem)) {
        if (me->m_bResumeZoom) {
            self->m_scopeTimestamp = gpGlobals->time;
            return;
        }
        VectorSubtract(me->m_aimSpot, me->pev->origin, delta);
        if (CCSBot_GetZoomLevel(me) == NO_ZOOM && CCSBot_AdjustZoom(me, Length(delta))) self->m_scopeTimestamp = gpGlobals->time;
        if ((xreal)me->m_reactionTime + 0.2f > (xreal)gpGlobals->time - self->m_scopeTimestamp) return;
    }

    if (CCSBot_IsAwareOfEnemyDeath(me)) {
        CCSBot_StopAttacking(me);
        return;
    }

    float notSeenEnemyTime = gpGlobals->time - me->m_lastSawEnemyTimestamp;
    if (!me->m_isEnemyVisible) {
        if (notSeenEnemyTime > 0.5f && CCSBot_CanHearNearbyEnemyGunfire(me, -1.0f)) {
            CCSBot_StopAttacking(me);
            CCSBot_SetLookAt(me, "Nearby enemy gunfire", CCSBot_GetNoisePosition(me), PRIORITY_HIGH, 0, false, 5.0f);
            CBot_PrintIfWatched(me, "Checking nearby threatening enemy gunfire!\n");
            return;
        }
        if (notSeenEnemyTime > 0.25f) self->m_isEnemyHidden = true;
        if (notSeenEnemyTime > 0.1f) {
            if (CCSBot_GetDisposition(me) != ENGAGE_AND_INVESTIGATE) {
                CCSBot_StopAttacking(me);
                return;
            }
            /* we have seen them and they hide: maybe set up an ambush, but only once */
            if (self->m_haveSeenEnemy && !self->m_didAmbushCheck) {
                if (Chance(33.3f)) {
                    float ambushTime = g_engfuncs.pfnRandomFloat(3.0f, 15.0f);
                    const float *spot = FindNearbyRetreatSpot(me, 200.0f);
                    if (spot) {
                        CountdownTimer_Start(&me->m_ignoreEnemiesTimer, 1.0f);
                        V_CBot_Run(me);
                        V_CBot_StandUp(me);
                        CCSBot_HideAtSpot(me, spot, ambushTime, true);
                        return;
                    }
                }
                self->m_didAmbushCheck = true;
            }
        }
    } else {
        self->m_didAmbushCheck = false;
        if (self->m_isEnemyHidden) {                        /* there they are again: it takes a moment to react */
            self->m_reacquireTimestamp = (xreal)me->m_reactionTime + gpGlobals->time;
            self->m_isEnemyHidden = false;
        }
    }

    /* how long to wait before going after them */
    xreal chaseTime = ((1.0f - (xreal)me->m_aggression) + 1.0f) * 2.0f;
    if (me->m_pActiveItem && IsSniperRifle(me->m_pActiveItem)) chaseTime += 3.0f;
    else if (me->m_isCrouching) chaseTime += 1.0f;
    if (!me->m_isEnemyVisible && (notSeenEnemyTime > chaseTime || !self->m_haveSeenEnemy)) {
        if (me->m_task == SNIPING) {
            CCSBot_StopAttacking(me);
            return;
        }
        CCSBot_SetTask(me, MOVE_TO_LAST_KNOWN_ENEMY_POSITION, enemy);
        CCSBot_MoveTo(me, me->m_lastEnemyPosition, SAFEST_ROUTE);
        return;
    }

    /* somebody else hurts us while our enemy is hidden */
    if (!me->m_isEnemyVisible && gpGlobals->time - me->m_attackedTimestamp < 3.0f && CCSBot_GetAttacker(me)) {
        CBasePlayer *attacker = CCSBot_GetAttacker(me);
        if (attacker != CCSBot_GetEnemy(me)) {
            if (CCSBot_IsPlayerVisible(me, CCSBot_GetAttacker(me), true, NULL)) {
                CCSBot_Attack(me, CCSBot_GetAttacker(me));
                CBot_PrintIfWatched(me, "Switching targets to retaliate against new attacker!\n");
            }
            return;
        }
    }

    if (gpGlobals->time > self->m_reacquireTimestamp) CCSBot_FireWeaponAtEnemy(me);
    if (self->m_dodge && !CCSBot_IsUsingSniperRifle(me) && !self->m_crouchAndHold) Dodge(self, me, enemy);
}

/* 185420: AttackState_OnExit */
void AttackState_OnExit(AttackState *self, CCSBot *me)
{
    CBot_PrintIfWatched(me, "AttackState:OnExit()\n");
    self->m_crouchAndHold = false;
    me->m_noiseTimestamp = 0;                               /* forget what we heard: it was our fight */
    CCSBot_ResetStuckMonitor(me);
    CBot_PopPostureContext((CBot *)me);
    if (CBasePlayer_IsProtectedByShield((CBasePlayer *)me)) V_CBot_SecondaryAttack(me);     /* put the shield away */
    me->m_isRapidFiring = false;
    me->m_surpriseDelay = 0;
    me->m_surpriseTimestamp = 0;
}
