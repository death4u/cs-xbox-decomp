/* mapinfo_c2.c - info_map_parameters, and the voice manager's helper object of the game rules (decompiled from default.xbe; ReGameDLL mapinfo.cpp, multiplay_gamerules.cpp) */
#include "gamerules_c2.h"

GLOBAL(void *, CMultiplayGameMgrHelper_vtbl[]);   /* 34E474 */
GLOBAL(void *, IVoiceGameMgrHelper_vtbl[]);       /* 34E47C */
GLOBAL(void *, CMapInfo_vtbl[]);                  /* 34E488 */

/* 1436D0: CMultiplayGameMgrHelper_scalar_delete */
void **CMultiplayGameMgrHelper_scalar_delete(void **self, int flags)
{
    *self = IVoiceGameMgrHelper_vtbl;
    if (flags & 1) free(self);
    return self;
}

/* 1437A0: CMapInfo_KeyValue */
void CMapInfo_KeyValue(CMapInfo *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "buying")) {
        self->m_iBuyingStatus = atol(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else if (FStrEq(pkvd->szKeyName, "bombradius")) {
        self->m_flBombRadius = atol(pkvd->szValue);
        if (self->m_flBombRadius > 2048) self->m_flBombRadius = 2048;
        pkvd->fHandled = TRUE;
    }
}

/* 1438D0: IVoiceGameMgrHelper_ctor (CMultiplayGameMgrHelper's constructor) */
void **IVoiceGameMgrHelper_ctor(void **self)
{
    *self = CMultiplayGameMgrHelper_vtbl;
    return self;
}

/* 1438E0: IVoiceGameMgrHelper_dtor */
void **IVoiceGameMgrHelper_dtor(void **self)
{
    *self = IVoiceGameMgrHelper_vtbl;
    return self;
}

/* 1438F0: IVoiceGameMgrHelper_scalar_delete */
void **IVoiceGameMgrHelper_scalar_delete(void **self, int flags)
{
    IVoiceGameMgrHelper_dtor(self);
    if ((flags & 1) && self) free(self);
    return self;
}

/* 14AA80: GetClassPtr_CMapInfo */
CMapInfo *GetClassPtr_CMapInfo(entvars_t *pev)
{
    if (!pev) {
        edict_t *ed = g_engfuncs.pfnCreateEntity();
        if (ed) pev = VARS(ed);
    }
    if (ENT(pev) && ENT(pev)->pvPrivateData) return ENT(pev)->pvPrivateData;
    CMapInfo *p = g_engfuncs.pfnPvAllocEntPrivateData(ENT(pev), 0x9C);
    if (p) p->vtbl = CMapInfo_vtbl;
    p->pev = pev;
    return p;
}

/* 15C210: CMapInfo_Spawn (also weapon_effectspoint: folded) */
void CMapInfo_Spawn(CMapInfo *self)
{
    self->pev->movetype = MOVETYPE_NONE;
    self->pev->solid = SOLID_NOT;
    self->pev->effects |= EF_NODRAW;
}

/* 143830: info_map_parameters */
void info_map_parameters(entvars_t *pev) { GetClassPtr_CMapInfo(pev); }

/* 1436F0: CHalfLifeMultiplay_GetGameDescription */
const char *CHalfLifeMultiplay_GetGameDescription(void *self) { return "Counter-Strike"; }
