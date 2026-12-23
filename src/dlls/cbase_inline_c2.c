/* cbase_inline_c2.c - out-of-line copies of the small inline functions of util.h, vector.h, enginecallback.h, cbase.h and
 * player.h (decompiled from default.xbe) */
#include "player_c2.h"

/* 1163E0: Vector_Divide (Vector::operator/) */
float *Vector_Divide(const float *vec, float *result, float scale)
{
    float inv = 1.0f / scale;
    for (int i = 0; i < 3; i++) result[i] = vec[i] * inv;
    return result;
}

/* 116410: Vector_Length */
float Vector_Length(const float *vec) { return sqrt((xreal)vec[2] * vec[2] + (xreal)vec[1] * vec[1] + (xreal)vec[0] * vec[0]); }

/* 116440: Vector_Normalize */
float *Vector_Normalize(const float *vec, float *result)
{
    xreal len = sqrt((xreal)vec[2] * vec[2] + (xreal)vec[1] * vec[1] + (xreal)vec[0] * vec[0]);
    if (len == 0) {
        result[0] = 0;
        result[1] = 0;
        result[2] = 1;
        return result;
    }
    float inv = 1.0f / len;
    for (int i = 0; i < 3; i++) result[i] = vec[i] * inv;
    return result;
}

/* 1164C0: VARS_EntOffset (VARS(EOFFSET)) */
entvars_t *VARS_EntOffset(int eoffset)
{
    edict_t *pent = g_engfuncs.pfnPEntityOfEntOffset(eoffset);
    return pent ? VARS(pent) : NULL;
}

/* 1164E0: FNullEnt */
int FNullEnt(edict_t *pent) { return !pent || !g_engfuncs.pfnEntOffsetOfPEntity(pent); }

/* 116500: FStrEq_ (FStrEq) */
int FStrEq_(const char *a, const char *b) { return strcmp_(b, a) == 0; }

/* 116550: FClassnameIs */
int FClassnameIs(entvars_t *pev, const char *name) { return FStrEq(STRING(pev->classname), name); }

/* 1165B0: EMIT_SOUND */
void EMIT_SOUND(edict_t *entity, int channel, const char *sample, float volume, float attenuation)
{
    EMIT_SOUND_DYN(sample, entity, channel, volume, attenuation, 0, PITCH_NORM);
}

/* 1165E0: CBaseEntity_KeyValue */
void CBaseEntity_KeyValue(CBaseEntity *self, KeyValueData *pkvd) { pkvd->fHandled = FALSE; }

/* 1165F0: CBaseEntity_GiveAmmo */
int CBaseEntity_GiveAmmo(CBaseEntity *self, int amount, const char *name, int max) { return -1; }

/* 116600: CBaseEntity_IsMoving */
int CBaseEntity_IsMoving(CBaseEntity *self)
{
    const float *v = self->pev->velocity;
    return !(v[0] == g_vecZero[0] && v[1] == g_vecZero[1] && v[2] == g_vecZero[2]);
}

/* 116660: CBaseEntity_IsBSPModel */
int CBaseEntity_IsBSPModel(CBaseEntity *self) { return self->pev->solid == SOLID_BSP || self->pev->movetype == MOVETYPE_PUSHSTEP; }

/* 116680: CBaseEntity_ReflectGauss */
int CBaseEntity_ReflectGauss(CBaseEntity *self) { return V_CBaseEntity_IsBSPModel(self) && self->pev->takedamage == 0; }

/* 1166C0: CBaseEntity_HasTarget */
int CBaseEntity_HasTarget(CBaseEntity *self, string_t targetname) { return FStrEq(STRING(targetname), STRING(self->pev->targetname)); }

/* 116730: CBaseEntity_TeamID */
const char *CBaseEntity_TeamID(CBaseEntity *self) { return ""; }

/* 116740: CBaseEntity_GetUseMinDot (virtual 46, not in CS 1.6: cosine of the angle within which the use key finds the entity) */
float CBaseEntity_GetUseMinDot(CBaseEntity *self) { return 0.7f; }

/* 116750: CBaseEntity_GetDelay (also virtual 47, GetUseMaxDistance, not in CS 1.6; 0 = any) */
float CBaseEntity_GetDelay(CBaseEntity *self) { return 0; }

/* 116760: CBaseEntity_Think */
void CBaseEntity_Think(CBaseEntity *self)
{
    if (self->m_pfnThink) ((void (THISCALL *)(CBaseEntity *))self->m_pfnThink)(self);
}

/* 116770: CBaseEntity_Touch */
void CBaseEntity_Touch(CBaseEntity *self, CBaseEntity *other)
{
    if (self->m_pfnTouch) ((void (THISCALL *)(CBaseEntity *, CBaseEntity *))self->m_pfnTouch)(self, other);
}

/* 116780: CBaseEntity_Use */
void CBaseEntity_Use(CBaseEntity *self, CBaseEntity *activator, CBaseEntity *caller, int useType, float value)
{
    if (self->m_pfnUse) ((void (THISCALL *)(CBaseEntity *, CBaseEntity *, CBaseEntity *, int, float))self->m_pfnUse)(self, activator, caller, useType, value);
}

/* 116790: CBaseEntity_Blocked */
void CBaseEntity_Blocked(CBaseEntity *self, CBaseEntity *other)
{
    if (self->m_pfnBlocked) ((void (THISCALL *)(CBaseEntity *, CBaseEntity *))self->m_pfnBlocked)(self, other);
}

/* 1167A0: SetKillMe */
void SetKillMe(entvars_t *pev) { pev->flags |= FL_KILLME; }

/* 1167B0: CBaseEntity_InstanceEdict (CBaseEntity::Instance(edict_t *)) */
CBaseEntity *CBaseEntity_InstanceEdict(edict_t *pent)
{
    if (!pent) pent = g_engfuncs.pfnPEntityOfEntOffset(0);
    return pent ? PRIVATE(pent) : NULL;
}

/* 1167D0: CBaseEntity_InstanceVars (CBaseEntity::Instance(entvars_t *)) */
CBaseEntity *CBaseEntity_InstanceVars(entvars_t *pev)
{
    edict_t *pent = ENT(pev);
    if (!pent) pent = g_engfuncs.pfnPEntityOfEntOffset(0);
    return pent ? PRIVATE(pent) : NULL;
}

/* 1167F0: CBaseEntity_Center */
float *CBaseEntity_Center(CBaseEntity *self, float *result)
{
    entvars_t *pev = self->pev;
    for (int i = 0; i < 3; i++) result[i] = ((xreal)pev->absmin[i] + pev->absmax[i]) * 0.5f;
    return result;
}

/* 116880: CBaseEntity_BodyTarget */
float *CBaseEntity_BodyTarget(CBaseEntity *self, float *result, const float *posSrc)
{
    V_CBaseEntity_Center(self, result);
    return result;
}

/* 1168A0: CBaseEntity_Illumination */
int CBaseEntity_Illumination(CBaseEntity *self) { return g_engfuncs.pfnGetEntityIllum(ENT(self->pev)); }

/* 1168C0: CBaseToggle_GetToggleState */
int CBaseToggle_GetToggleState(CBaseToggle *self) { return self->m_toggle_state; }

/* 1168E0: CBaseMonster_IsAlive */
int CBaseMonster_IsAlive(CBaseMonster *self) { return self->pev->deadflag != DEAD_DEAD; }

/* 116900: CBaseMonster_BloodColor */
int CBaseMonster_BloodColor(CBaseMonster *self) { return self->m_bloodColor; }

/* 116910: CGrenade_ObjectCaps */
int CGrenade_ObjectCaps(CGrenade *self) { return self->m_bIsC4 ? FCAP_CONTINUOUS_USE : 0; }

/* 116920: CBasePlayer_BodyTarget */
float *CBasePlayer_BodyTarget(CBasePlayer *self, float *result, const float *posSrc)
{
    float ofs[3], tmp[3];
    for (int i = 0; i < 3; i++) ofs[i] = self->pev->view_ofs[i] * 0.5f;
    float *center = V_CBaseEntity_Center(self, tmp);
    for (int i = 0; i < 3; i++) result[i] = ofs[i] + center[i];
    return result;
}

/* 116990: CBasePlayer_StartSneaking */
void CBasePlayer_StartSneaking(CBasePlayer *self) { self->m_tSneaking = gpGlobals->time - 1.0f; }

/* 1169B0: CBasePlayer_StopSneaking */
void CBasePlayer_StopSneaking(CBasePlayer *self) { self->m_tSneaking = gpGlobals->time + 30.0f; }

/* 1169F0: CBaseEntity_IsAlive (also CBasePlayer) */
int CBaseEntity_IsAlive(CBaseEntity *self) { return self->pev->deadflag == DEAD_NO && self->pev->health > 0; }

/* 116A20: CBasePlayer_IsPlayer */
int CBasePlayer_IsPlayer(CBasePlayer *self) { return (self->pev->flags & FL_SPECTATOR) == 0; }

/* 116A40: CHalfLifeMultiplay_GetRoundRemainingTime */
float CHalfLifeMultiplay_GetRoundRemainingTime(CHalfLifeMultiplay *self)
{
    xreal left = (xreal)self->m_iRoundTimeSecs - gpGlobals->time + self->m_fRoundStartTime;
    if (self->m_bRoundTimerStopped || !(left > 0)) return 0;
    return left;
}

/* 116A80: CCSBot_IsBlind */
byte CCSBot_IsBlind(CCSBot *self) { return gpGlobals->time < self->m_blindUntilTime; }
