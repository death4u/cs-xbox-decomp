/* explode_c2.c - explosions and their sparks (decompiled from default.xbe; ReGameDLL explode.cpp) */
#include "gamerules_c2.h"

GLOBAL(void *, CShower_vtbl[]);                          /* 351F60 */
GLOBAL(void *, CEnvExplosion_vtbl[]);                    /* 352060 */
GLOBAL(TYPEDESCRIPTION, CEnvExplosion_m_SaveData[5]);    /* 37F788 */
GLOBAL(short, g_sModelIndexFireball);                    /* 5283D0 */
GLOBAL(short, g_sModelIndexSmoke);                       /* 5283C8 */
enum { SF_ENVEXPLOSION_NODAMAGE = 1, SF_ENVEXPLOSION_REPEATABLE = 2, SF_ENVEXPLOSION_NOFIREBALL = 4, SF_ENVEXPLOSION_NOSMOKE = 8, SF_ENVEXPLOSION_NODECAL = 16, SF_ENVEXPLOSION_NOSPARKS = 32 };
enum { TE_EXPLFLAG_NOSOUND = 4, DMG_BLAST_ = 0x40 };
int sprintf(char *, const char *, ...);
CBaseEntity *CBaseEntity_Create(const char *szName, const float *vecOrigin, const float *vecAngles, edict_t *pentOwner);

/* 156E30: spark_shower */
void spark_shower(entvars_t *pev) { GetClassPtr_CShower(pev); }

/* 156E40: CShower_Spawn (a flying spark) */
void CShower_Spawn(CBaseEntity *self)
{
    entvars_t *pev = self->pev;
    float speed = g_engfuncs.pfnRandomFloat(200, 300);
    for (int i = 0; i < 3; i++) pev->velocity[i] = (xreal)speed * pev->angles[i];
    pev->velocity[0] = (xreal)g_engfuncs.pfnRandomFloat(-100, 100) + pev->velocity[0];
    pev->velocity[1] = (xreal)g_engfuncs.pfnRandomFloat(-100, 100) + pev->velocity[1];
    if (pev->velocity[2] >= 0) pev->velocity[2] = (xreal)pev->velocity[2] + 200;
    else pev->velocity[2] = (xreal)pev->velocity[2] - 200;
    pev->movetype = MOVETYPE_BOUNCE;
    pev->gravity = 0.5f;
    pev->nextthink = gpGlobals->time + 0.1;
    pev->solid = SOLID_NOT;
    if (!g_fClientSide) g_engfuncs.pfnSetModel(ENT(pev), "models/grenade.mdl");   /* need a model, just use the grenade, we don't draw it anyway */
    g_engfuncs.pfnSetSize(ENT(pev), g_vecZero, g_vecZero);
    pev->effects |= EF_NODRAW;
    pev->speed = g_engfuncs.pfnRandomFloat(0.5f, 1.5f);
    SetVec(pev->angles, g_vecZero);
}

/* 156FC0: CShower_Think */
void CShower_Think(CBaseEntity *self)
{
    entvars_t *pev = self->pev;
    MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, pev->origin, NULL);   /* UTIL_Sparks */
    WRITE_BYTE(TE_SPARKS);
    for (int i = 0; i < 3; i++) WRITE_COORD(pev->origin[i]);
    MESSAGE_END();
    pev->speed = pev->speed - 0.1;
    if (pev->speed > 0) pev->nextthink = gpGlobals->time + 0.1;
    else UTIL_Remove(self);
    pev->flags &= ~FL_ONGROUND;
}

/* 157090: CShower_Touch */
void CShower_Touch(CBaseEntity *self, CBaseEntity *pOther)
{
    float *v = self->pev->velocity, scale = self->pev->flags & FL_ONGROUND ? 0.1f : 0.6f;
    for (int i = 0; i < 3; i++) v[i] = (xreal)v[i] * scale;
    if ((xreal)v[0] * v[0] + (xreal)v[1] * v[1] < 10.0) self->pev->speed = 0;
}

/* 157140: CEnvExplosion_Save */
int CEnvExplosion_Save(CEnvExplosion *self, CSave *save)
{
    return CBaseToggle_Save((CBaseToggle *)self, save) ? CSave_WriteFields(save, "CEnvExplosion", self, CEnvExplosion_m_SaveData, 5) : FALSE;
}

/* 157170: CEnvExplosion_Restore */
int CEnvExplosion_Restore(CEnvExplosion *self, CRestore *restore)
{
    return CBaseToggle_Restore((CBaseToggle *)self, restore) ? CRestore_ReadFields(restore, "CEnvExplosion", self, CEnvExplosion_m_SaveData, 5) : FALSE;
}

/* 1571D0: CEnvExplosion_KeyValue */
void CEnvExplosion_KeyValue(CEnvExplosion *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "iMagnitude")) self->m_iMagnitude = atol(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "spritescale")) self->m_spriteScale = atol(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "firesprite")) self->m_iszFireSprite = g_engfuncs.pfnAllocString(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "smokesprite")) self->m_iszSmokeSprite = g_engfuncs.pfnAllocString(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "nosound")) self->m_iExplosionFlags = TE_EXPLFLAG_NOSOUND;
    else {
        pkvd->fHandled = FALSE;   /* CBaseEntity::KeyValue */
        return;
    }
    pkvd->fHandled = TRUE;
}

/* 1572E0: CEnvExplosion_Spawn */
void CEnvExplosion_Spawn(CEnvExplosion *self)
{
    self->pev->solid = SOLID_NOT;
    self->pev->effects = EF_NODRAW;
    self->pev->movetype = MOVETYPE_NONE;
    if (self->m_spriteScale == 0) {
        self->m_spriteScale = ((xreal)self->m_iMagnitude - 50) * 0.6f;
        if (self->m_spriteScale < 10) self->m_spriteScale = 10;
    }
    V_CBaseEntity_Precache(self);
}

static int PrecacheSprite(string_t name, short index) { return !name ? index : g_fClientSide ? 0 : g_engfuncs.pfnPrecacheModel(STRING(name)); }

/* 157350: CEnvExplosion_Precache */
void CEnvExplosion_Precache(CEnvExplosion *self)
{
    self->m_iFireSprite = PrecacheSprite(self->m_iszFireSprite, g_sModelIndexFireball);
    self->m_iSmokeSprite = PrecacheSprite(self->m_iszSmokeSprite, g_sModelIndexSmoke);
}

/* 1573E0: CEnvExplosion_Use */
void CEnvExplosion_Use(CEnvExplosion *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value)
{
    entvars_t *pev = self->pev;
    TraceResult tr;
    float vecSpot[3], vecEnd[3];   /* trace starts here! */
    pev->model = 0;   /* invisible */
    pev->solid = SOLID_NOT;   /* intangible */
    SetVec(vecSpot, pev->origin);
    vecSpot[2] = (xreal)pev->origin[2] + 8;
    SetVec(vecEnd, vecSpot);
    vecEnd[2] = (xreal)vecSpot[2] - 40;
    UTIL_TraceLine(vecSpot, vecEnd, TRUE, ENT(pev), &tr);
    /* pull out of the wall a bit */
    if (tr.flFraction != 1.0) {
        xreal distance = self->m_iMagnitude - 24;
        float y = tr.vecPlaneNormal[1] * distance, z = tr.vecPlaneNormal[2] * distance;
        z = (xreal)z * 0.6f;
        pev->origin[0] = tr.vecPlaneNormal[0] * distance * 0.6f + tr.vecEndPos[0];
        pev->origin[1] = (xreal)y * 0.6f + tr.vecEndPos[1];
        pev->origin[2] = (xreal)z + tr.vecEndPos[2];
    }
    /* draw decal */
    if (!(pev->spawnflags & SF_ENVEXPLOSION_NODECAL)) UTIL_DecalTrace(&tr, g_engfuncs.pfnRandomFloat(0, 1) < 0.5 ? DECAL_SCORCH1 : DECAL_SCORCH2);
    /* draw fireball */
    MESSAGE_BEGIN(MSG_PAS, SVC_TEMPENTITY, pev->origin, NULL);
    WRITE_BYTE(TE_EXPLOSION);
    for (int i = 0; i < 3; i++) WRITE_COORD(pev->origin[i]);
    WRITE_SHORT(self->m_iFireSprite);
    WRITE_BYTE(pev->spawnflags & SF_ENVEXPLOSION_NOFIREBALL ? 0 : self->m_spriteScale & 0xFF);   /* scale * 10 */
    WRITE_BYTE(15);   /* framerate */
    WRITE_BYTE(self->m_iExplosionFlags);
    MESSAGE_END();
    /* do damage */
    if (!(pev->spawnflags & SF_ENVEXPLOSION_NODAMAGE)) CBaseMonster_RadiusDamage((CBaseMonster *)self, pev, pev, self->m_iMagnitude, CLASS_NONE, DMG_BLAST_);
    self->m_pfnThink = CEnvExplosion_Smoke;
    pev->nextthink = gpGlobals->time + 0.3;
    /* draw sparks */
    if (!(pev->spawnflags & SF_ENVEXPLOSION_NOSPARKS))
        for (int sparkCount = g_engfuncs.pfnRandomLong(0, 3); sparkCount > 0; sparkCount--) CBaseEntity_Create("spark_shower", pev->origin, tr.vecPlaneNormal, NULL);
}

/* 1576D0: CEnvExplosion_Smoke */
void CEnvExplosion_Smoke(CEnvExplosion *self)
{
    entvars_t *pev = self->pev;
    if (!(pev->spawnflags & SF_ENVEXPLOSION_NOSMOKE)) {
        MESSAGE_BEGIN(MSG_PAS, SVC_TEMPENTITY, pev->origin, NULL);
        WRITE_BYTE(TE_SMOKE);
        for (int i = 0; i < 3; i++) WRITE_COORD(pev->origin[i]);
        WRITE_SHORT(self->m_iSmokeSprite);
        WRITE_BYTE(self->m_spriteScale & 0xFF);   /* scale * 10 */
        WRITE_BYTE(12);   /* framerate */
        MESSAGE_END();
    }
    if (!(pev->spawnflags & SF_ENVEXPLOSION_REPEATABLE)) UTIL_Remove((CBaseEntity *)self);
}

/* 157780: ExplosionCreate (create a simple explosion at the position; a scale of -1 takes the default) */
void ExplosionCreate(const float *center, const float *angles, edict_t *pOwner, int magnitude, BOOL doDamage, float flScale)
{
    KeyValueData kvd;
    char buf[128];
    CBaseEntity *pExplosion = CBaseEntity_Create("env_explosion", center, angles, pOwner);
    sprintf(buf, "%3d", magnitude);
    kvd.szClassName = NULL;
    kvd.fHandled = FALSE;
    kvd.szKeyName = "iMagnitude";
    kvd.szValue = buf;
    V_CBaseEntity_KeyValue(pExplosion, &kvd);
    if (flScale != -1) {
        char scale[128];
        sprintf(scale, "%.2f", (double)flScale);
        kvd.szKeyName = "spritescale";
        kvd.szValue = scale;
        V_CBaseEntity_KeyValue(pExplosion, &kvd);
    }
    if (!doDamage) pExplosion->pev->spawnflags |= SF_ENVEXPLOSION_NODAMAGE;
    V_CBaseEntity_Spawn(pExplosion);
    V_CBaseEntity_Use(pExplosion, NULL, NULL, USE_TOGGLE, 0);
}

/* 1571C0: env_explosion */
void env_explosion(entvars_t *pev) { GetClassPtr_CEnvExplosion(pev); }

/* 157870: GetClassPtr_CShower */
CBaseEntity *GetClassPtr_CShower(entvars_t *pev) { return GetClassPtr(pev, 0x94, CShower_vtbl); }

/* 1578C0: GetClassPtr_CEnvExplosion */
CEnvExplosion *GetClassPtr_CEnvExplosion(entvars_t *pev)
{
    if (!pev) {
        edict_t *ed = g_engfuncs.pfnCreateEntity();
        if (ed) pev = VARS(ed);
    }
    if (ENT(pev) && ENT(pev)->pvPrivateData) return ENT(pev)->pvPrivateData;
    CEnvExplosion *p = g_engfuncs.pfnPvAllocEntPrivateData(ENT(pev), 0x1AC);
    if (p) {   /* the constructor */
        p->m_iMagnitude = 0;
        p->m_spriteScale = 0;
        p->m_iszFireSprite = 0;
        p->m_iFireSprite = 0;
        p->m_iszSmokeSprite = 0;
        p->m_iSmokeSprite = 0;
        p->m_iExplosionFlags = 0;
        p->vtbl = CEnvExplosion_vtbl;
    }
    p->pev = pev;
    return p;
}
