/* lights_c2.c - switchable lights and the sky light (decompiled from default.xbe; ReGameDLL lights.cpp) */
#include "basedll_c22.h"

#define SF_LIGHT_START_OFF 1
double pow(double, double);
int sscanf(const char *, const char *, ...);
#define SetLightStyle(style, pattern) g_engfuncs.pfnLightStyle(style, pattern)

GLOBAL(TYPEDESCRIPTION, CLight_m_SaveData[2]);

/* 133D20: CLight_Save */
int CLight_Save(CLight *self, void *save)
{
    if (!CBaseEntity_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CLight", self, CLight_m_SaveData, 2);
}

/* 133D80: CLight_Restore */
int CLight_Restore(CLight *self, void *restore)
{
    if (!CBaseEntity_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CLight", self, CLight_m_SaveData, 2);
}

/* 133DB0: CLight_KeyValue */
void CLight_KeyValue(CLight *self, KeyValueData *pkvd)
{
    pkvd->fHandled = TRUE;
    if (FStrEq(pkvd->szKeyName, "style")) self->m_iStyle = atoi(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "pitch")) self->pev->angles[0] = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "pattern")) self->m_iszPattern = g_engfuncs.pfnAllocString(pkvd->szValue);
    else pkvd->fHandled = FALSE;
}

/* the light's own pattern or a steady light */
static const char *OnPattern(CLight *self) { return self->m_iszPattern ? STRING(self->m_iszPattern) : "m"; }

/* 133E60: CLight_Spawn (styles below 32 belong to the engine and never change) */
void CLight_Spawn(CLight *self)
{
    if (!self->pev->targetname) {       /* an inert light: only the map compiler needed it */
        g_engfuncs.pfnRemoveEntity(ENT(self->pev));
        return;
    }
    self->m_iStartedOff = self->pev->spawnflags & SF_LIGHT_START_OFF;
    if (self->m_iStyle >= 32) SetLightStyle(self->m_iStyle, self->pev->spawnflags & SF_LIGHT_START_OFF ? "a" : OnPattern(self));
}

/* 133EE0: CLight_Restart */
void CLight_Restart(CLight *self)
{
    if (self->m_iStyle < 32) return;
    if (self->m_iStartedOff) {
        self->pev->spawnflags |= SF_LIGHT_START_OFF;
        SetLightStyle(self->m_iStyle, "a");
    } else {
        self->pev->spawnflags &= ~SF_LIGHT_START_OFF;
        SetLightStyle(self->m_iStyle, OnPattern(self));
    }
}

/* 133F60: CLight_Use */
void CLight_Use(CLight *self, void *activator, void *caller, int useType, float value)
{
    if (self->m_iStyle < 32 || !ShouldToggle(useType, !(self->pev->spawnflags & SF_LIGHT_START_OFF))) return;
    if (self->pev->spawnflags & SF_LIGHT_START_OFF) {
        SetLightStyle(self->m_iStyle, OnPattern(self));
        self->pev->spawnflags &= ~SF_LIGHT_START_OFF;
    } else {
        SetLightStyle(self->m_iStyle, "a");
        self->pev->spawnflags |= SF_LIGHT_START_OFF;
    }
}

/* 134020: CEnvLight_KeyValue (the light on the sky: gamma corrected, for models under the open sky) */
void CEnvLight_KeyValue(CLight *self, KeyValueData *pkvd)
{
    if (!FStrEq(pkvd->szKeyName, "_light")) {
        CLight_KeyValue(self, pkvd);
        return;
    }
    int r, g, b, v;
    char szColor[64];
    int j = sscanf(pkvd->szValue, "%d %d %d %d\n", &r, &g, &b, &v);
    if (j == 1) g = b = r;
    else if (j == 4) {
        r = (int)(r * ((xreal)v * (double)(1.0 / 255.0)));
        g = (int)(g * ((xreal)v * (double)(1.0 / 255.0)));
        b = (int)(b * ((xreal)v * (double)(1.0 / 255.0)));
    }
    /* simulate qrad direct, ambient, and gamma adjustments, as well as engine scaling */
    r = (int)(pow(r * (double)(1.0 / 114.0), (double)0.6) * 264.0);
    g = (int)(pow(g * (double)(1.0 / 114.0), (double)0.6) * 264.0);
    b = (int)(pow(b * (double)(1.0 / 114.0), (double)0.6) * 264.0);

    pkvd->fHandled = TRUE;
    sprintf(szColor, "%d", r);
    g_engfuncs.pfnCVarSetString("sv_skycolor_r", szColor);
    sprintf(szColor, "%d", g);
    g_engfuncs.pfnCVarSetString("sv_skycolor_g", szColor);
    sprintf(szColor, "%d", b);
    g_engfuncs.pfnCVarSetString("sv_skycolor_b", szColor);
}

/* 1341D0: CEnvLight_Spawn */
void CEnvLight_Spawn(CLight *self)
{
    char szVector[64];
    vec3_t angles = { -self->pev->angles[0], self->pev->angles[1], self->pev->angles[2] };
    g_engfuncs.pfnMakeVectors(angles);
    sprintf(szVector, "%f", (double)gpGlobals->v_forward[0]);
    g_engfuncs.pfnCVarSetString("sv_skyvec_x", szVector);
    sprintf(szVector, "%f", (double)gpGlobals->v_forward[1]);
    g_engfuncs.pfnCVarSetString("sv_skyvec_y", szVector);
    sprintf(szVector, "%f", (double)gpGlobals->v_forward[2]);
    g_engfuncs.pfnCVarSetString("sv_skyvec_z", szVector);
    CLight_Spawn(self);
}

/* entity factories and GetClassPtr<T> */
GLOBAL(void *, CLight_vtbl[]);
GLOBAL(void *, CEnvLight_vtbl[]);

/* 1342B0: GetClassPtr_CLight */
void *GetClassPtr_CLight(entvars_t *pev) { return GetClassPtr(pev, 0xA0, CLight_vtbl); }

/* 133D10: light (also light_spot) */
void light(entvars_t *pev) { GetClassPtr_CLight(pev); }

/* 134300: GetClassPtr_CEnvLight */
void *GetClassPtr_CEnvLight(entvars_t *pev) { return GetClassPtr(pev, 0xA0, CEnvLight_vtbl); }

/* 134010: light_environment */
void light_environment(entvars_t *pev) { GetClassPtr_CEnvLight(pev); }
