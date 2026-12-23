/* cs_bot_init_c2.c - CCSBot, construction and upkeep (decompiled from default.xbe; ReGameDLL cs_bot_init.cpp, cs_bot_update.cpp) */
#include "cs_bot_c2.h"

GLOBAL(void *, CCSBot_vtbl[113]);                 /* 358998 */
#define STATE_VTBL(name) GLOBAL(void *, name##_vtbl[4])
STATE_VTBL(IdleState);
STATE_VTBL(HuntState);
STATE_VTBL(AttackState);
STATE_VTBL(InvestigateNoiseState);
STATE_VTBL(BuyState);
STATE_VTBL(MoveToState);
STATE_VTBL(FetchBombState);
STATE_VTBL(PlantBombState);
STATE_VTBL(DefuseBombState);
STATE_VTBL(HideState);
STATE_VTBL(EscapeFromBombState);
STATE_VTBL(FollowState);
STATE_VTBL(UseEntityState);

/* 172000: IdleState_GetName */
const char *IdleState_GetName(void *self) { return "Idle"; }
/* 172010: HuntState_GetName */
const char *HuntState_GetName(void *self) { return "Hunt"; }
/* 172020: AttackState_GetName */
const char *AttackState_GetName(void *self) { return "Attack"; }
/* 172030: InvestigateNoiseState_GetName */
const char *InvestigateNoiseState_GetName(void *self) { return "InvestigateNoise"; }
/* 172040: BuyState_GetName */
const char *BuyState_GetName(void *self) { return "Buy"; }
/* 172050: MoveToState_GetName */
const char *MoveToState_GetName(void *self) { return "MoveTo"; }
/* 172060: FetchBombState_GetName */
const char *FetchBombState_GetName(void *self) { return "FetchBomb"; }
/* 172070: PlantBombState_GetName */
const char *PlantBombState_GetName(void *self) { return "PlantBomb"; }
/* 172080: DefuseBombState_GetName */
const char *DefuseBombState_GetName(void *self) { return "DefuseBomb"; }
/* 172090: HideState_GetName */
const char *HideState_GetName(void *self) { return "Hide"; }
/* 1720A0: EscapeFromBombState_GetName */
const char *EscapeFromBombState_GetName(void *self) { return "EscapeFromBomb"; }
/* 1720B0: FollowState_GetName */
const char *FollowState_GetName(void *self) { return "Follow"; }
/* 1720C0: UseEntityState_GetName */
const char *UseEntityState_GetName(void *self) { return "UseEntity"; }

static inline void InitTimer(CountdownTimer *t)
{
    t->m_timestamp = -1.0f;
    t->m_duration = 0;
}

/* 1725D0: CCSBot_CCSBot */
CCSBot *CCSBot_CCSBot(CCSBot *self)
{
    CBot_CBot((CBot *)self);
    self->vtbl = CCSBot_vtbl;
    self->m_idleState.vtbl = IdleState_vtbl;
    self->m_huntState.vtbl = HuntState_vtbl;
    self->m_attackState.vtbl = AttackState_vtbl;
    InitTimer(&self->m_attackState.m_repathTimer);
    InitTimer(&self->m_attackState.m_retreatTimer);
    self->m_investigateNoiseState.vtbl = InvestigateNoiseState_vtbl;
    self->m_buyState.vtbl = BuyState_vtbl;
    self->m_moveToState.vtbl = MoveToState_vtbl;
    self->m_fetchBombState.vtbl = FetchBombState_vtbl;
    self->m_plantBombState.vtbl = PlantBombState_vtbl;
    self->m_defuseBombState.vtbl = DefuseBombState_vtbl;
    self->m_hideState.vtbl = HideState_vtbl;
    self->m_escapeFromBombState.vtbl = EscapeFromBombState_vtbl;
    self->m_followState.vtbl = FollowState_vtbl;
    self->m_useEntityState.vtbl = UseEntityState_vtbl;
    InitTimer(&self->m_avoidFriendTimer);
    InitTimer(&self->m_politeTimer);
    InitTimer(&self->m_ignoreEnemiesTimer);
    self->m_analyzeIter = NULL;
    self->m_diedLastRound = false;
    self->m_morale = MORALE_POSITIVE;
    CCSBot_ResetValues(self);

    self->m_navNodeList = NULL;
    self->m_currentNode = NULL;
    self->m_skill = 1.0f;
    self->m_aggression = g_engfuncs.pfnRandomFloat(0, 1.0f);
    switch (GetDifficultyLevel()) {
    case BOT_EASY:
        self->m_reactionTime = g_engfuncs.pfnRandomFloat(0.25f, 0.5f);
        self->m_attackDelay = g_engfuncs.pfnRandomFloat(cv_bot_firedelay_easy_min.value, cv_bot_firedelay_easy_max.value);
        break;
    case BOT_NORMAL:
        self->m_reactionTime = g_engfuncs.pfnRandomFloat(0.2f, 0.4f);
        self->m_attackDelay = g_engfuncs.pfnRandomFloat(cv_bot_firedelay_normal_min.value, cv_bot_firedelay_normal_max.value);
        break;
    case BOT_HARD:
        self->m_reactionTime = g_engfuncs.pfnRandomFloat(0.2f, 0.3f);
        self->m_attackDelay = g_engfuncs.pfnRandomFloat(cv_bot_firedelay_hard_min.value, cv_bot_firedelay_hard_max.value);
        break;
    case BOT_EXPERT:
        self->m_reactionTime = g_engfuncs.pfnRandomFloat(0.2f, 0.2f);
        self->m_attackDelay = g_engfuncs.pfnRandomFloat(cv_bot_firedelay_expert_min.value, cv_bot_firedelay_expert_max.value);
        break;
    }
    /* the update interval adds to the reaction time; the queue of seen enemies limits it */
    self->m_reactionTime -= g_flBotFullThinkInterval;
    float maxReactionTime = (xreal)g_flBotFullThinkInterval * MAX_ENEMY_QUEUE - 0.01f;
    if (self->m_reactionTime > maxReactionTime) self->m_reactionTime = maxReactionTime;

    self->m_combatRange = g_engfuncs.pfnRandomFloat(325.0f, 425.0f);
    self->m_name[0] = '\0';
    self->m_processMode = PROCESS_NORMAL;
    return self;
}

/* 172820: CCSBot_ResetValues */
void CCSBot_ResetValues(CCSBot *self)
{
    EHandle_Set(&self->m_avoid, NULL);
    self->m_avoidTimestamp = 0;
    self->m_isStuck = false;
    self->m_stuckTimestamp = 0;
    self->m_wiggleTimestamp = 0;
    self->m_stuckJumpTimestamp = 0;
    self->m_pathLength = 0;
    self->m_pathIndex = 0;
    self->m_areaEnteredTimestamp = 0;
    self->m_currentArea = NULL;
    self->m_lastKnownArea = NULL;
    self->m_avoidFriendTimer.m_timestamp = -1.0f;
    self->m_isFriendInTheWay = false;
    self->m_isWaitingBehindFriend = false;

    self->m_disposition = ENGAGE_AND_INVESTIGATE;
    EHandle_Set(&self->m_enemy, NULL);
    self->m_isEnemyVisible = false;
    self->m_visibleEnemyParts = 0;
    self->m_lastSawEnemyTimestamp = 0;
    self->m_firstSawEnemyTimestamp = 0;
    self->m_currentEnemyAcquireTimestamp = 0;
    self->m_isLastEnemyDead = true;
    self->m_attacker = NULL;
    self->m_attackedTimestamp = 0;
    self->m_enemyDeathTimestamp = 0;
    self->m_lastVictimID = 0;
    self->m_isAimingAtEnemy = false;
    self->m_fireWeaponTimestamp = 0;
    self->m_enemyQueueIndex = 0;
    self->m_enemyQueueCount = 0;
    self->m_nearbyEnemyCount = 0;
    self->m_nearbyFriendCount = 0;

    self->m_lookAroundStateTimestamp = 0;
    self->m_inhibitLookAroundTimestamp = 0;
    self->m_lookPitch = 0;
    self->m_lookPitchVel = 0;
    self->m_lookYaw = 0;
    self->m_lookYawVel = 0;
    self->m_aimOffsetTimestamp = 0;
    self->m_aimSpreadTimestamp = 0;
    self->m_lookAtSpotState = NOT_LOOKING_AT_SPOT;
    self->m_spotEncounter = NULL;
    self->m_spotCheckTimestamp = 0;
    self->m_peripheralTimestamp = 0;
    self->m_avgVelIndex = 0;
    self->m_avgVelCount = 0;
    if (self->pev) VectorCopy(self->pev->origin, self->m_lastOrigin);
    else VectorSet(self->m_lastOrigin, 0, 0, 0);

    self->m_lastRadioCommand = EVENT_INVALID;
    self->m_lastRadioRecievedTimestamp = 0;
    self->m_lastRadioSentTimestamp = 0;
    EHandle_Set(&self->m_radioSubject, NULL);
    self->m_radioResponse = 0;
    self->m_radioResponseTimestamp = 0;

    self->m_plantedBomb = NULL;
    self->m_x22D0 = 0;
    for (int i = 0; i < 4; i++) self->m_zoneClearTimestamp[i] = 0;
    VectorSet(self->m_noisePosition, 0, 0, 0);
    self->m_hostageEscortCount = 0;
    self->m_hostageEscortCountTimestamp = 0;
    self->m_noiseTimestamp = 0;
    self->m_noiseCheckTimestamp = 0;
    self->m_stateTimestamp = 0;
    CCSBot_SetTask(self, SEEK_AND_DESTROY, NULL);
    self->m_approachPointCount = 0;
    VectorSet(self->m_approachPointViewPosition, 0, 0, 0);
    self->m_checkedHidingSpotCount = 0;
    self->m_isJumpCrouching = false;
    V_CBot_StandUp(self);
    V_CBot_Run(self);
    self->m_pathLadder = NULL;
    self->m_huntState.m_huntArea = NULL;

    /* aggressive bots expect trouble later; whoever died last round loses heart */
    self->m_safeTime = self->m_aggression * 5.0f + 15.0f;
    if (self->m_diedLastRound && self->m_morale > MORALE_TERRIBLE) self->m_morale--;
    self->m_diedLastRound = false;

    /* the worse our morale, the likelier we go rogue */
    self->m_isRogue = false;
    if (cv_bot_allow_rogues.value > 0) {
        float rogueChance = self->m_morale * (xreal)6.0f + 30.0f;
        if (rogueChance < 33.3f) rogueChance = 33.3f;
        self->m_isRogue = g_engfuncs.pfnRandomFloat(0, 100.0f) < rogueChance;
    }
    self->m_surpriseDelay = 0;
    self->m_surpriseTimestamp = 0;
    self->m_blindTimestamp = 0;
    EHandle_Set(&self->m_goalEntity, NULL);
    EHandle_Set(&self->m_avoid, NULL);
    EHandle_Set(&self->m_enemy, NULL);

    CBot_PrintIfWatched(self, "ATTACK END\n");
    V_BotState_OnExit((BotState *)&self->m_attackState, self);
    self->m_isAttacking = false;
    CCSBot_Idle(self);
}

/* 172BC0: CCSBot_SpawnBot */
void CCSBot_SpawnBot(CCSBot *self)
{
    CCSBotManager_DetermineMapScenario(TheBots);
    CCSBot_ResetValues(self);
    strcpy_(self->m_name, STRING(self->pev->netname));
    self->m_skill = GetBotNameSkill(STRING(self->pev->netname));
    CCSBot_SetState(self, &self->m_buyState);
    self->m_pfnTouch = CCSBot_BotTouch;
}

/* point our weapon towards our enemy */
static inline void AimAtEnemy(CCSBot *self)
{
    CCSBot_UpdateAimOffset(self);
    if (!EHANDLE_IsValid(&self->m_enemy)) return;
    float feetOffset = self->pev->origin[2] - CCSBot_GetFeetZ(self);
    float *aimSpot = self->m_aimSpot;
    vec3_t to, idealAngle;

    if (self->m_isEnemyVisible) {
        if (self->m_skill > 0.5f) {
            /* lead the target */
            entvars_t *enemy = EHANDLE_Get(&self->m_enemy)->pev;
            vec3_t deltaVel;
            VectorSubtract(enemy->velocity, self->pev->velocity, deltaVel);
            float leadTime = g_flBotCommandInterval * 3.0f;
            for (int i = 0; i < 3; i++) aimSpot[i] = (xreal)deltaVel[i] * leadTime + EHANDLE_Get(&self->m_enemy)->pev->origin[i];
        } else VectorCopy(EHANDLE_Get(&self->m_enemy)->pev->origin, aimSpot);

        if (CCSBot_IsEnemyPartVisible(self, CHEST)) aimSpot[2] -= feetOffset * 0.25f;      /* a bit below the centre */
        else if (CCSBot_IsEnemyPartVisible(self, CHEST)) aimSpot[2] -= feetOffset * 0.5f;
        else if (CCSBot_IsEnemyPartVisible(self, HEAD)) ;                                  /* no change */
        else if (CCSBot_IsEnemyPartVisible(self, LEFT_SIDE) || CCSBot_IsEnemyPartVisible(self, RIGHT_SIDE)) {
            float side = CCSBot_IsEnemyPartVisible(self, LEFT_SIDE) ? 16.0f : -16.0f;
            float dir[2];
            const float *enemyPos = EHANDLE_Get(&self->m_enemy)->pev->origin;
            dir[0] = enemyPos[0] - self->pev->origin[0];
            dir[1] = enemyPos[1] - self->pev->origin[1];
            Vector2D_NormalizeInPlace(dir);
            aimSpot[0] -= dir[1] * side;
            aimSpot[1] += dir[0] * side;
            aimSpot[2] -= feetOffset * 0.5f;
        } else aimSpot[2] -= feetOffset + feetOffset;                                      /* only the feet */
    } else VectorCopy(self->m_lastEnemyPosition, aimSpot);

    /* add the aim error */
    VectorAdd(aimSpot, self->m_aimOffset, aimSpot);
    VectorSubtract(aimSpot, self->pev->origin, to);
    UTIL_VecToAngles(idealAngle, to);
    self->m_lookYaw = idealAngle[YAW];
    self->m_lookPitch = 360.0f - idealAngle[PITCH];
}

/* 172C30: CCSBot_Upkeep - called often: keeps the view on its target */
void CCSBot_Upkeep(CCSBot *self)
{
    if (m_isLearningMap || !V_CBaseEntity_IsAlive(self)) return;
    if (self->m_isRapidFiring) V_CBot_TogglePrimaryAttack(self);

    if (self->m_isAimingAtEnemy) AimAtEnemy(self);
    else {
        if (self->m_lookAtSpotClearIfClose) {
            vec3_t to;
            VectorSubtract(self->m_lookAtSpot, self->pev->origin, to);
            if (Vector_IsLengthLessThan(to, 100.0f)) self->m_lookAtSpotState = NOT_LOOKING_AT_SPOT;
        }
        switch (self->m_lookAtSpotState) {
        case NOT_LOOKING_AT_SPOT:
            self->m_lookYaw = self->m_lookAheadAngle;
            self->m_lookPitch = 0;
            break;
        case LOOK_TOWARDS_SPOT:
            CCSBot_UpdateLookAt(self);
            if (CCSBot_IsLookingAtPosition(self, self->m_lookAtSpot, self->m_lookAtSpotAngleTolerance)) {
                self->m_lookAtSpotState = LOOK_AT_SPOT;
                self->m_lookAtSpotTimestamp = gpGlobals->time;
            }
            break;
        case LOOK_AT_SPOT:
            CCSBot_UpdateLookAt(self);
            if (self->m_lookAtSpotDuration >= 0 && gpGlobals->time - self->m_lookAtSpotTimestamp > self->m_lookAtSpotDuration) self->m_lookAtSpotState = NOT_LOOKING_AT_SPOT;
            break;
        }
        /* the view sways a little, less when looking through a scope */
        float driftAmplitude = CCSBot_IsUsingSniperRifle(self) && CBot_IsUsingScope((CBot *)self) ? 0.5f : 2.0f;
        self->m_lookYaw += BotCOS(gpGlobals->time * 33.0f) * driftAmplitude;
        self->m_lookPitch += BotSIN(gpGlobals->time * 13.0f) * (xreal)driftAmplitude;
    }
    CCSBot_UpdateLookAngles(self);
}
