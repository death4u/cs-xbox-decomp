/* pendulum_c2.c - the rest of CPendulum and the factories of bmodels.cpp and buttons.cpp (decompiled from default.xbe; ReGameDLL bmodels.cpp, buttons.cpp) */
#include "basedll_c22.h"

#define FACTORY(cls, type, size) GLOBAL(void *, cls##_vtbl[]); type *GetClassPtr_##cls(entvars_t *pev) { return GetClassPtr(pev, size, cls##_vtbl); }

/* 1603A0: GetClassPtr_CFuncWall */
FACTORY(CFuncWall, CBaseEntity, 0x94)
/* 1603F0: GetClassPtr_CFuncWallToggle */
FACTORY(CFuncWallToggle, CBaseEntity, 0x94)
/* 160440: GetClassPtr_CFuncConveyor */
FACTORY(CFuncConveyor, CBaseEntity, 0x94)
/* 160490: GetClassPtr_CFuncIllusionary */
FACTORY(CFuncIllusionary, CBaseEntity, 0x130)
/* 1604E0: GetClassPtr_CFuncMonsterClip */
FACTORY(CFuncMonsterClip, CBaseEntity, 0x94)
/* 160530: GetClassPtr_CFuncRotating */
FACTORY(CFuncRotating, CFuncRotating, 0xA8)
/* 160580: GetClassPtr_CPendulum */
FACTORY(CPendulum, CPendulum, 0xC4)
/* 168080: GetClassPtr_CEnvGlobal */
FACTORY(CEnvGlobal, void, 0xA0)
/* 1680D0: GetClassPtr_CMultiSource */
FACTORY(CMultiSource, void, 0x21C)
/* 168120: GetClassPtr_CBaseButton */
FACTORY(CBaseButton, void, 0x168)
/* 168170: GetClassPtr_CRotButton */
FACTORY(CRotButton, void, 0x168)
/* 1681C0: GetClassPtr_CMomentaryRotButton */
FACTORY(CMomentaryRotButton, void, 0x158)
/* 168210: GetClassPtr_CEnvSpark */
FACTORY(CEnvSpark, void, 0x98)
/* 168260: GetClassPtr_CButtonTarget */
FACTORY(CButtonTarget, void, 0x94)

/* 160030: CPendulum_Blocked */
void CPendulum_Blocked(CPendulum *self, CBaseEntity *pOther) { self->m_time = gpGlobals->time; }

/* 160220: CPendulum_Touch - push and hurt */
void CPendulum_Touch(CPendulum *self, CBaseEntity *pOther)
{
    entvars_t *pevOther = pOther->pev;
    vec3_t center, away, dir;
    if (self->pev->dmg <= 0 || pevOther->takedamage == 0) return;
    float damage = (xreal)self->pev->speed * self->pev->dmg * 0.01;     /* the faster, the more */
    if (damage < 0) damage = -damage;
    V_CBaseEntity_TakeDamage(pOther, self->pev, self->pev, damage, 1 /* DMG_CRUSH */);
    VecBModelOrigin(self->pev, center);
    for (int i = 0; i < 3; i++) away[i] = pevOther->origin[i] - center[i];
    Vector_Normalize(away, dir);
    for (int i = 0; i < 3; i++) pevOther->velocity[i] = dir[i] * damage;
}

/* 160320: CPendulum_RopeTouch */
void CPendulum_RopeTouch(CPendulum *self, CBaseEntity *pOther)
{
    entvars_t *pevOther = pOther->pev;
    if (!V_CBaseEntity_IsPlayer(pOther)) {
        g_engfuncs.pfnAlertMessage(at_console, "Not a client\n");
        return;
    }
    if (ENT(pevOther) == self->pev->enemy) return;
    self->pev->enemy = ENT(pOther->pev);
    for (int i = 0; i < 3; i++) pevOther->velocity[i] = g_vecZero[i];
    pevOther->movetype = 0;                                 /* MOVETYPE_NONE */
}

/* 168020: CButtonTarget_ObjectCaps */
int CButtonTarget_ObjectCaps(CBaseEntity *self) { return self->pev->spawnflags & 1 ? 8 /* FCAP_IMPULSE_USE */ : 0; }

/* 168040: CButtonTarget_TakeDamage - a shot uses it */
int CButtonTarget_TakeDamage(CBaseEntity *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType)
{
    V_CBaseEntity_Use(self, Instance(ENT(pevAttacker)), self, 3 /* USE_TOGGLE */, 0);
    return 1;
}

/* 168E50: CHostage_BloodColor */
int CHostage_BloodColor(void *self) { return 247; }         /* BLOOD_COLOR_RED */
