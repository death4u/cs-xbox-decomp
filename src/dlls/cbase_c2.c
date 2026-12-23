/* cbase_c2.c - small CBaseEntity / CBaseToggle / CBasePlayer virtuals (decompiled from default.xbe) */
#include "cbase_c2.h"

/* 116850: CBaseEntity_EyePosition (also EarPosition) */
float *CBaseEntity_EyePosition(CBaseEntity *self, float *result)
{
    entvars_t *pev = self->pev;
    for (int i = 0; i < 3; i++) result[i] = pev->origin[i] + pev->view_ofs[i];
    return result;
}

/* 1168D0: CBaseToggle_GetDelay */
float CBaseToggle_GetDelay(CBaseToggle *self) { return self->m_flWait; }

/* 1169D0: CBasePlayer_IsSneaking */
int CBasePlayer_IsSneaking(CBasePlayer *self) { return self->m_tSneaking <= gpGlobals->time; }

/* CBaseEntity_SUB_DoNothing: an empty function, folded with others at 1141E0 */
void CBaseEntity_SUB_DoNothing(void *self) { }
