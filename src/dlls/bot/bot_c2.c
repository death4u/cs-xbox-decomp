/* bot_c2.c - CBot, the base class of the bots: movement and weapon commands (decompiled from default.xbe; ReGameDLL bot.cpp) */
#include "bot_c2.h"

GLOBAL(void *, CBot_vtbl[113]);                   /* 355D78 */
GLOBAL(int, g_nextBotID);                         /* 3A4CA4 */
GLOBAL(const char *, BotArgs[4]);                 /* 552B1C: arguments of the client command a bot is executing */
GLOBAL(bool, UseBotArgs);                         /* 552B2C */

/* 1682B0: CBot_TakeDamage */
int CBot_TakeDamage(CBot *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType)
{
    return CBasePlayer_TakeDamage(self, pevInflictor, pevAttacker, flDamage, bitsDamageType);
}

/* 1682C0: CBot_Killed */
void CBot_Killed(CBot *self, entvars_t *pevAttacker, int iGib) { CBasePlayer_Killed(self, pevAttacker, iGib); }

/* 1682D0: CBot_Run */
void CBot_Run(CBot *self) { self->m_isRunning = true; }

/* 1682E0: CBot_Walk */
void CBot_Walk(CBot *self) { self->m_isRunning = false; }

/* 1682F0: CBot_CBot */
CBot *CBot_CBot(CBot *self)
{
    self->m_x3D2 = false;
    self->m_signalFlags = 0;
    self->m_signalState = 0;
    self->m_x5F0 = 0;
    self->m_x5F4 = 0;
    self->m_x5F8 = 1.0f;
    self->vtbl = CBot_vtbl;
    if (g_nextBotID == 0) g_nextBotID = 1;
    self->m_id = g_nextBotID++;
    self->m_postureStackIndex = 0;
    return self;
}

static inline void ResetCommand(CBot *self)
{
    self->m_forwardSpeed = 0;
    self->m_strafeSpeed = 0;
    self->m_verticalSpeed = 0;
    self->m_buttonFlags = 0;
}

/* 168350: CBot_Spawn */
void CBot_Spawn(CBot *self)
{
    CBasePlayer_Spawn(self);
    self->pev->flags |= FL_CLIENT | FL_FAKECLIENT;
    /* bots use their own thinking mechanism */
    self->m_pfnThink = NULL;
    self->pev->nextthink = -1.0f;
    self->m_flNextBotThink = gpGlobals->time + g_flBotCommandInterval;
    self->m_flNextFullBotThink = gpGlobals->time + g_flBotFullThinkInterval;
    self->m_flPreviousCommandTime = gpGlobals->time;
    self->m_isRunning = true;
    self->m_isCrouching = false;
    self->m_postureStackIndex = 0;
    self->m_jumpTimestamp = 0;
    ResetCommand(self);
    V_CBot_SpawnBot(self);
}

/* 1683E0: CBot_GetAutoaimVector */
float *CBot_GetAutoaimVector(CBot *self, float *result, float flDelta)
{
    vec3_t angles;
    VectorAdd(self->pev->v_angle, self->pev->punchangle, angles);
    UTIL_MakeVectors(angles);
    VectorCopy(gpGlobals->v_forward, result);
    return result;
}

/* 168460: CBot_SetModel */
void CBot_SetModel(CBot *self, const char *modelName)
{
    edict_t *me = ENT(self->pev);
    int index = g_engfuncs.pfnIndexOfEdict(me);
    g_engfuncs.pfnSetClientKeyValue(index, g_engfuncs.pfnGetInfoKeyBuffer(me), "model", (char *)modelName);
}

/* 1684A0: CBot_BotThink */
void CBot_BotThink(CBot *self)
{
    if (gpGlobals->time < self->m_flNextBotThink) return;
    self->m_flNextBotThink = gpGlobals->time + g_flBotCommandInterval;
    V_CBot_Upkeep(self);
    if (gpGlobals->time >= self->m_flNextFullBotThink) {
        self->m_flNextFullBotThink = gpGlobals->time + g_flBotFullThinkInterval;
        ResetCommand(self);
        V_CBot_Update(self);
    }
    V_CBot_ExecuteCommand(self);
}

/* current movement speed (walk or run) */
static inline xreal GetMoveSpeed(CBot *self)
{
    if (self->m_isRunning || self->m_isCrouching) return self->pev->maxspeed;
    return self->pev->maxspeed * (xreal)0.4f;
}

/* 168520: CBot_MoveForward */
void CBot_MoveForward(CBot *self)
{
    self->m_forwardSpeed = GetMoveSpeed(self);
    self->m_buttonFlags = (self->m_buttonFlags & ~IN_BACK) | IN_FORWARD;
}

/* 168570: CBot_MoveBackward */
void CBot_MoveBackward(CBot *self)
{
    self->m_forwardSpeed = -GetMoveSpeed(self);
    self->m_buttonFlags = (self->m_buttonFlags & ~IN_FORWARD) | IN_BACK;
}

/* 1685C0: CBot_StrafeLeft */
void CBot_StrafeLeft(CBot *self)
{
    self->m_strafeSpeed = -GetMoveSpeed(self);
    self->m_buttonFlags = (self->m_buttonFlags & ~IN_MOVERIGHT) | IN_MOVELEFT;
}

/* 168620: CBot_StrafeRight */
void CBot_StrafeRight(CBot *self)
{
    self->m_strafeSpeed = GetMoveSpeed(self);
    self->m_buttonFlags = (self->m_buttonFlags & ~IN_MOVELEFT) | IN_MOVERIGHT;
}

/* 168670: CBot_Jump - returns true if the jump was started */
bool CBot_Jump(CBot *self, bool mustJump)
{
    float since = gpGlobals->time - self->m_jumpTimestamp;
    /* still jumping (see CBot_IsJumping) or crouching */
    if (since <= 3.0f && (since < 1.0f || !(self->pev->flags & FL_ONGROUND))) return false;
    if (self->m_isCrouching) return false;
    if (!mustJump && since < 0.9f) return false;    /* minimum jump interval */
    if (since < 0.3f) return false;                 /* sanity interval */
    self->m_buttonFlags |= IN_JUMP;
    self->m_jumpTimestamp = gpGlobals->time;
    return true;
}

/* 168700: CBot_IsJumping */
bool CBot_IsJumping(CBot *self)
{
    xreal since = (xreal)gpGlobals->time - self->m_jumpTimestamp;
    if (since > 3.0f) return false;                 /* long after the last jump */
    if (since < 1.0f) return true;                  /* just jumped */
    return !(self->pev->flags & FL_ONGROUND);       /* until we hit the ground */
}

/* 168740: CBot_Crouch */
void CBot_Crouch(CBot *self) { self->m_isCrouching = true; }

/* 168750: CBot_StandUp */
void CBot_StandUp(CBot *self) { self->m_isCrouching = false; }

/* 168760: CBot_UseEnvironment */
void CBot_UseEnvironment(CBot *self) { self->m_buttonFlags |= IN_USE; }

/* 168770: CBot_PrimaryAttack */
void CBot_PrimaryAttack(CBot *self) { self->m_buttonFlags |= IN_ATTACK; }

/* 168780: CBot_ClearPrimaryAttack */
void CBot_ClearPrimaryAttack(CBot *self) { self->m_buttonFlags &= ~IN_ATTACK; }

/* 168790: CBot_TogglePrimaryAttack */
void CBot_TogglePrimaryAttack(CBot *self)
{
    if (self->m_buttonFlags & IN_ATTACK) self->m_buttonFlags &= ~IN_ATTACK;
    else self->m_buttonFlags |= IN_ATTACK;
}

/* 1687C0: CBot_SecondaryAttack */
void CBot_SecondaryAttack(CBot *self) { self->m_buttonFlags |= IN_ATTACK2; }

/* 1687D0: CBot_Reload */
void CBot_Reload(CBot *self) { self->m_buttonFlags |= IN_RELOAD; }

/* 1687E0: CBot_GetActiveWeaponAmmoRatio - ammo left in the clip (1 = full, 0 = empty) */
float CBot_GetActiveWeaponAmmoRatio(CBot *self)
{
    CBasePlayerWeapon *weapon = self->m_pActiveItem;
    if (!weapon) return 0.0f;
    if (weapon->m_iClip < 0) return 1.0f;           /* weapons without ammo are always full */
    return (xreal)weapon->m_iClip / g_ItemInfoArray[weapon->m_iId].iMaxClip;
}

/* 168820: CBot_IsActiveWeaponClipEmpty */
bool CBot_IsActiveWeaponClipEmpty(CBot *self)
{
    CBasePlayerWeapon *weapon = self->m_pActiveItem;
    return weapon && weapon->m_iClip == 0;
}

/* 168840: CBot_IsActiveWeaponOutOfAmmo */
bool CBot_IsActiveWeaponOutOfAmmo(CBot *self)
{
    CBasePlayerWeapon *weapon = self->m_pActiveItem;
    if (!weapon) return true;
    return weapon->m_iClip == 0 && self->m_rgAmmo[weapon->m_iPrimaryAmmoType] <= 0;
}

/* 168870: CBot_IsUsingScope */
bool CBot_IsUsingScope(CBot *self) { return self->m_iFOV < 90.0f; }

/* 168890: CBot_TurnTowardPoint - face the point, keep the view level */
void CBot_TurnTowardPoint(CBot *self, const float *point)
{
    vec3_t dir, angles;
    self->pev->v_angle[0] = 0;
    VectorSubtract(point, self->pev->origin, dir);
    VectorAngles(dir, angles);
    self->pev->v_angle[1] = angles[1];
    self->pev->v_angle[2] = 0;
}

/* 1688F0: CBot_AimAtPoint - face the point */
void CBot_AimAtPoint(CBot *self, const float *point)
{
    vec3_t dir, angles;
    VectorSubtract(point, self->pev->origin, dir);
    VectorAngles(dir, angles);
    VectorCopy(angles, self->pev->v_angle);
    self->pev->v_angle[0] = 360.0f - self->pev->v_angle[0];
}

/* 168970: CBot_ExecuteCommand */
void CBot_ExecuteCommand(CBot *self)
{
    int msec = (int)(((xreal)gpGlobals->time - self->m_flPreviousCommandTime) * 1000.0f);
    if (msec > 255) msec = 255;

    VectorCopy(self->pev->v_angle, self->pev->angles);
    self->pev->angles[0] = (xreal)self->pev->angles[0] * (-1.0 / 3.0);  /* the player model is "munged" */
    self->m_flPreviousCommandTime = gpGlobals->time;
    if (self->m_isCrouching) self->m_buttonFlags |= IN_DUCK;
    g_engfuncs.pfnRunPlayerMove(ENT(self->pev), self->pev->v_angle, self->m_forwardSpeed, self->m_strafeSpeed, self->m_verticalSpeed, self->m_buttonFlags, 0, msec);
}

/* 168A20: CBot_ClientCommand - run a client command as this player */
void CBot_ClientCommand(void *self, const char *cmd, const char *arg1, const char *arg2, const char *arg3)
{
    CBasePlayer *player = self;
    BotArgs[0] = cmd;
    BotArgs[1] = arg1;
    BotArgs[2] = arg2;
    BotArgs[3] = arg3;
    UseBotArgs = true;
    ClientCommand(ENT(player->pev));
    UseBotArgs = false;
}

/* 168A70: CBot_IsEnemy - only living players of the other team are enemies */
bool CBot_IsEnemy(void *self, void *pEntity)
{
    CBasePlayer *me = self, *other = pEntity;
    return V_CBaseEntity_IsPlayer(other) && V_CBaseEntity_IsAlive(other) && other->m_iTeam != me->m_iTeam;
}

/* 168AB0: CBot_GetEnemiesRemaining */
int CBot_GetEnemiesRemaining(void *self)
{
    CBasePlayer *me = self;
    int count = 0;
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex(i);
        if (!UTIL_IsValidEntity(player) || FStrEq(STRING(player->pev->netname), "")) continue;
        if (!(V_CBaseEntity_IsPlayer(player) && V_CBaseEntity_IsAlive(player) && player->m_iTeam != me->m_iTeam)) continue;
        if (V_CBaseEntity_IsAlive(player)) count++;
    }
    return count;
}

/* 168BB0: CBot_GetFriendsRemaining */
int CBot_GetFriendsRemaining(void *self)
{
    CBasePlayer *me = self;
    int count = 0;
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex(i);
        if (!UTIL_IsValidEntity(player) || FStrEq(STRING(player->pev->netname), "")) continue;
        if (V_CBaseEntity_IsPlayer(player) && V_CBaseEntity_IsAlive(player) && player->m_iTeam != me->m_iTeam) continue;
        if (V_CBaseEntity_IsAlive(player) && player != me) count++;
    }
    return count;
}

/* 168CB0: CBot_IsLocalPlayerWatchingMe */
bool CBot_IsLocalPlayerWatchingMe(void *self)
{
    CBasePlayer *me = self;
    if (!me->pev) return false;
    int myIndex = g_engfuncs.pfnIndexOfEdict(ENT(me->pev));
    if (!gpGlobals || gpGlobals->maxClients < 1) return false;
    edict_t *ed = g_engfuncs.pfnPEntityOfEntIndex(1);
    if (!ed || ed->free) return false;
    CBasePlayer *local = (CBasePlayer *)CBaseEntity_InstanceEdict(ed);
    if (!local) return false;
    if (((local->pev->flags & FL_SPECTATOR) || local->m_iTeam == SPECTATOR) && local->pev->iuser2 == myIndex) {
        switch (local->pev->iuser1) {
        case OBS_CHASE_LOCKED:
        case OBS_CHASE_FREE:
        case OBS_IN_EYE:
            return true;
        }
    }
    return false;
}

/* 168D40: CBot_PrintIfWatched - debug output if the local player observes this bot (bot_debug 1, 3) or always (2, 4) */
void CBot_PrintIfWatched(void *self, const char *format, ...)
{
    CBasePlayer *me = self;
    if (cv_bot_debug.value == 0) return;
    if ((CBot_IsLocalPlayerWatchingMe(me) && (cv_bot_debug.value == 1 || cv_bot_debug.value == 3)) || cv_bot_debug.value == 2 || cv_bot_debug.value == 4) {
        char buffer[1024];
        const char *name = me->pev ? STRING(me->pev->netname) : "(NULL pev)";
        sprintf(buffer, "%s: ", name ? name : "(NULL netname)");
        g_engfuncs.pfnServerPrint(buffer);
        __builtin_va_list args;
        __builtin_va_start(args, format);
        vsprintf(buffer, format, args);
        __builtin_va_end(args);
        g_engfuncs.pfnServerPrint(buffer);
    }
}
