/* cbase_entity_c2.c - the engine's entry points into the game DLL and CBaseEntity (decompiled from default.xbe;
 * ReGameDLL cbase.cpp) */
#include "basedll_c22.h"

GLOBAL(void *, gFunctionTable[50]);                      /* 37BDB0: DLL_FUNCTIONS */
GLOBAL(TYPEDESCRIPTION, CBaseEntity_m_SaveData[5]);      /* 37BE78 */
GLOBAL(vec3_t, g_vecAttackDir);                          /* 562304 */
GLOBAL(int, gTouchDisabled);                             /* 552A88 */
#define INTERFACE_VERSION 140

/* 129610: FNullEnt_pev (FNullEnt of an entvars_t pointer) */
int FNullEnt_pev(entvars_t *pev)
{
    return !pev || !g_engfuncs.pfnEntOffsetOfPEntity(ENT(pev));
}

/* 129640: CSaveRestoreBuffer_CSaveRestoreBuffer (also CSave's constructor) */
void CSaveRestoreBuffer_CSaveRestoreBuffer(CSave *self, SAVERESTOREDATA *pdata) { self->m_pdata = pdata; }

/* 129650: CRestore_CRestore */
void CRestore_CRestore(CRestore *self, SAVERESTOREDATA *pdata)
{
    self->m_pdata = pdata;
    self->m_global = FALSE;
    self->m_precache = TRUE;
}

/* 129670: GetEntityAPI */
int GetEntityAPI(void **pFunctionTable, int interfaceVersion)
{
    if (!pFunctionTable || interfaceVersion != INTERFACE_VERSION) return 0;
    for (int i = 0; i < 50; i++) pFunctionTable[i] = gFunctionTable[i];
    return 1;
}

/* 1296A0: DispatchSpawn (-1: the engine shall delete the entity) */
int DispatchSpawn(edict_t *pent)
{
    CBaseEntity *entity = GET_PRIVATE(pent);
    if (!entity) return 0;

    /* entities that never link to the world need something in here */
    for (int i = 0; i < 3; i++) entity->pev->absmin[i] = entity->pev->origin[i] - 1;
    for (int i = 0; i < 3; i++) entity->pev->absmax[i] = entity->pev->origin[i] + 1;
    V_CBaseEntity_Spawn(entity);

    entity = GET_PRIVATE(pent);     /* Spawn may have deleted it */
    if (!entity) return 0;
    if (g_pGameRules && !V_CHalfLifeMultiplay_IsAllowedToSpawn(g_pGameRules, entity)) return -1;
    if (entity->pev->flags & FL_KILLME) return -1;

    if (entity->pev->globalname) {
        globalentity_t *global = CGlobalState_Find(&gGlobalState, entity->pev->globalname);
        if (global) {
            if (global->state == GLOBAL_DEAD) return -1;
            /* not moved to this level yet: wait but stay alive */
            if (!FStrEq(STRING(gpGlobals->mapname), global->levelName)) CBaseEntity_MakeDormant(entity);
        } else
            CGlobalState_EntityAdd(&gGlobalState, entity->pev->globalname, gpGlobals->mapname, GLOBAL_ON);
    }
    return 0;
}

/* 129800: DispatchKeyValue */
void DispatchKeyValue(edict_t *pentKeyvalue, KeyValueData *pkvd)
{
    if (!pkvd || !pentKeyvalue) return;
    EntvarsKeyvalue(VARS(pentKeyvalue), pkvd);
    /* an entity variable, or no class yet: the object may not exist */
    if (pkvd->fHandled || !pkvd->szClassName) return;
    CBaseEntity *entity = GET_PRIVATE(pentKeyvalue);
    if (entity) V_CBaseEntity_KeyValue(entity, pkvd);
}

/* 129840: DispatchTouch */
void DispatchTouch(edict_t *pentTouched, edict_t *pentOther)
{
    if (gTouchDisabled) return;
    CBaseEntity *entity = GET_PRIVATE(pentTouched), *other = GET_PRIVATE(pentOther);
    if (entity && other && !((entity->pev->flags | other->pev->flags) & FL_KILLME)) V_CBaseEntity_Touch(entity, other);
}

/* 1298A0: DispatchUse */
void DispatchUse(edict_t *pentUsed, edict_t *pentOther)
{
    CBaseEntity *entity = GET_PRIVATE(pentUsed), *other = GET_PRIVATE(pentOther);
    if (entity && !(entity->pev->flags & FL_KILLME)) V_CBaseEntity_Use(entity, other, other, USE_TOGGLE, 0);
}

/* 1298E0: DispatchThink */
void DispatchThink(edict_t *pent)
{
    CBaseEntity *entity = GET_PRIVATE(pent);
    if (!entity) return;
    if (entity->pev->flags & FL_DORMANT)
        g_engfuncs.pfnAlertMessage(at_console, "Dormant entity %s is trying to think (ignoring think)!!\n", STRING(entity->pev->classname));
    else
        V_CBaseEntity_Think(entity);
}

/* 129920: DispatchBlocked */
void DispatchBlocked(edict_t *pentBlocked, edict_t *pentOther)
{
    CBaseEntity *entity = GET_PRIVATE(pentBlocked), *other = GET_PRIVATE(pentOther);
    if (entity) V_CBaseEntity_Blocked(entity, other);
}

/* 129950: DispatchSave */
void DispatchSave(edict_t *pent, SAVERESTOREDATA *pSaveData)
{
    CBaseEntity *entity = GET_PRIVATE(pent);
    if (!entity || !pSaveData) return;

    ENTITYTABLE *table = pSaveData->pTable + pSaveData->currentIndex;
    if (table->pent != pent) g_engfuncs.pfnAlertMessage(at_error, "ENTITY TABLE OR INDEX IS WRONG!!!!\n");
    if (V_CBaseEntity_ObjectCaps(entity) & FCAP_DONT_SAVE) return;

    entvars_t *pev = entity->pev;
    if (pev->movetype == MOVETYPE_PUSH) {     /* ltime and nextthink are relative there */
        xreal delta = (xreal)pev->nextthink - pev->ltime;
        pev->ltime = gpGlobals->time;
        pev->nextthink = pev->ltime + delta;
    }
    table->location = pSaveData->size;
    table->classname = pev->classname;

    CSave save;
    CSaveRestoreBuffer_CSaveRestoreBuffer(&save, pSaveData);
    V_CBaseEntity_Save(entity, &save);
    table->size = pSaveData->size - table->location;
}

/* 129A10: FindGlobalEntity */
CBaseEntity *FindGlobalEntity(string_t classname, string_t globalname)
{
    CBaseEntity *entity = Instance(g_engfuncs.pfnFindEntityByString(NULL, "globalname", STRING(globalname)));
    if (!entity) return NULL;
    if (!FStrEq(STRING(entity->pev->classname), STRING(classname))) {
        g_engfuncs.pfnAlertMessage(at_console, "Global entity found %s, wrong class %s\n", STRING(globalname), STRING(entity->pev->classname));
        return NULL;
    }
    return entity;
}

/* 129AA0: DispatchRestore */
int DispatchRestore(edict_t *pent, SAVERESTOREDATA *pSaveData, int globalEntity)
{
    CBaseEntity *entity = GET_PRIVATE(pent);
    if (!entity || !pSaveData) return 0;

    vec3_t oldOffset;
    CRestore restore;
    CRestore_CRestore(&restore, pSaveData);

    if (globalEntity) {
        CRestore tmpRestore;
        entvars_t tmpVars;
        CRestore_CRestore(&tmpRestore, pSaveData);
        tmpRestore.m_precache = FALSE;
        CRestore_ReadFields(&tmpRestore, "ENTVARS", &tmpVars, gEntvarsDescription, ENTVARS_COUNT);

        /* rewind, the real restore follows */
        pSaveData->size = pSaveData->pTable[pSaveData->currentIndex].location;
        pSaveData->pCurrentData = pSaveData->pBaseData + pSaveData->size;

        /* the entity must come from the level where the global was active last, else the update is out of date */
        globalentity_t *global = CGlobalState_Find(&gGlobalState, tmpVars.globalname);
        if (!FStrEq(pSaveData->szCurrentMapName, global->levelName)) return 0;

        VectorCopy(pSaveData->vecLandmarkOffset, oldOffset);
        CBaseEntity *newEntity = FindGlobalEntity(tmpVars.classname, tmpVars.globalname);
        if (!newEntity) return 0;

        /* overlay the global entity of this level with the one from the other level */
        restore.m_global = TRUE;
        for (int i = 0; i < 3; i++)
            pSaveData->vecLandmarkOffset[i] = ((xreal)pSaveData->vecLandmarkOffset[i] - newEntity->pev->mins[i]) + tmpVars.mins[i];
        entity = newEntity;
        pent = ENT(entity->pev);
        CGlobalState_EntityUpdate(&gGlobalState, entity->pev->globalname, gpGlobals->mapname);
    }

    if (V_CBaseEntity_ObjectCaps(entity) & FCAP_MUST_SPAWN) {
        V_CBaseEntity_Restore(entity, &restore);
        V_CBaseEntity_Spawn(entity);
    } else {
        V_CBaseEntity_Restore(entity, &restore);
        V_CBaseEntity_Precache(entity);
    }

    entity = GET_PRIVATE(pent);     /* may have been deleted */
    if (globalEntity) {
        VectorCopy(oldOffset, pSaveData->vecLandmarkOffset);
        if (entity) {
            UTIL_SetOrigin(entity->pev, entity->pev->origin);
            V_CBaseEntity_OverrideReset(entity);
        }
    } else if (entity && entity->pev->globalname) {
        globalentity_t *global = CGlobalState_Find(&gGlobalState, entity->pev->globalname);
        if (global) {
            if (global->state == GLOBAL_DEAD) return -1;
            if (!FStrEq(STRING(gpGlobals->mapname), global->levelName)) CBaseEntity_MakeDormant(entity);
        } else {
            g_engfuncs.pfnAlertMessage(at_error, "Global Entity %s (%s) not in table!!!\n", STRING(entity->pev->globalname), STRING(entity->pev->classname));
            CGlobalState_EntityAdd(&gGlobalState, entity->pev->globalname, gpGlobals->mapname, GLOBAL_ON);
        }
    }
    return 0;
}

/* 129D60: DispatchObjectCollsionBox */
void DispatchObjectCollsionBox(edict_t *pent)
{
    CBaseEntity *entity = GET_PRIVATE(pent);
    if (entity) V_CBaseEntity_SetObjectCollisionBox(entity);
    else SetObjectCollisionBox(VARS(pent));
}

/* 129D80: SaveWriteFields */
void SaveWriteFields(SAVERESTOREDATA *pSaveData, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount)
{
    CSave save;
    CSaveRestoreBuffer_CSaveRestoreBuffer(&save, pSaveData);
    CSave_WriteFields(&save, pname, pBaseData, pFields, fieldCount);
}

/* 129DB0: SaveReadFields */
void SaveReadFields(SAVERESTOREDATA *pSaveData, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount)
{
    CRestore restore;
    CRestore_CRestore(&restore, pSaveData);
    CRestore_ReadFields(&restore, pname, pBaseData, pFields, fieldCount);
}

/* 129DE0: EHANDLE_Get (operator CBaseEntity *) */
void *EHANDLE_Get(const EHANDLE *self)
{
    edict_t *ed = self->m_pent;
    if (ed && ed->serialnumber == self->m_serialnumber) return ed->pvPrivateData;
    return NULL;
}

/* 129E00: EHANDLE_Set (operator =: returns the entity, not the handle) */
void *EHANDLE_Set(EHANDLE *self, void *entity)
{
    if (entity) {
        edict_t *ed = ENT(((CBaseEntity *)entity)->pev);
        self->m_pent = ed;
        if (ed) self->m_serialnumber = ed->serialnumber;
    } else {
        self->m_pent = NULL;
        self->m_serialnumber = 0;
    }
    return entity;
}

/* 129E30: EHANDLE_IsValid (operator int: compares the edict, not the object) */
int EHANDLE_IsValid(const EHANDLE *self)
{
    edict_t *ed = self->m_pent;
    return ed && ed->serialnumber == self->m_serialnumber;
}

/* 129E60: CBaseEntity_TakeHealth */
int CBaseEntity_TakeHealth(CBaseEntity *self, float health, int bitsDamageType)
{
    if (self->pev->takedamage == 0 || self->pev->health >= self->pev->max_health) return 0;
    self->pev->health += health;
    if (self->pev->health > self->pev->max_health) self->pev->health = self->pev->max_health;
    return 1;
}

/* 129EE0: CBaseEntity_TakeDamage */
int CBaseEntity_TakeDamage(CBaseEntity *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float damage, int bitsDamageType)
{
    vec3_t dir, center;
    if (self->pev->takedamage == 0) return 0;

    VecBModelOrigin(self->pev, center);
    for (int i = 0; i < 3; i++) dir[i] = pevInflictor->origin[i] - center[i];
    /* still used for glass and other non-monster killables, and for decals */
    VectorCopy(Vector_Normalize(dir, center), g_vecAttackDir);

    /* push the victim (not when hurt by brushes or other triggers) */
    if (!FNullEnt_pev(pevInflictor)) {
        entvars_t *pev = self->pev;
        if ((pev->movetype == MOVETYPE_WALK || pev->movetype == MOVETYPE_STEP) && pevAttacker->solid != SOLID_TRIGGER) {
            vec3_t push;
            for (int i = 0; i < 3; i++) dir[i] = pev->origin[i] - ((xreal)pevInflictor->absmin[i] + pevInflictor->absmax[i]) * 0.5f;
            VectorCopy(Vector_Normalize(dir, push), dir);
            xreal force = 32 * 32 * 72.0 / ((xreal)pev->size[2] * pev->size[1] * pev->size[0]) * damage * 5.0;
            if (force > 1000.0) force = 1000.0f;
            for (int i = 0; i < 3; i++) push[i] = dir[i] * force;
            for (int i = 0; i < 3; i++) pev->velocity[i] += push[i];
        }
    }

    self->pev->health -= damage;
    if (self->pev->health <= 0) {
        V_CBaseEntity_Killed(self, pevAttacker, 0);
        return 0;
    }
    return 1;
}

/* 12A120: CBaseEntity_Killed */
void CBaseEntity_Killed(CBaseEntity *self, entvars_t *pevAttacker, int iGib)
{
    self->pev->takedamage = 0;
    self->pev->deadflag = 2;            /* DEAD_DEAD */
    CBaseEntity_UpdateOnRemove(self);
    self->pev->flags |= FL_KILLME;
    self->pev->targetname = 0;
}

/* 12A170: CBaseEntity_GetNextTarget */
CBaseEntity *CBaseEntity_GetNextTarget(CBaseEntity *self)
{
    if (!self->pev->target) return NULL;
    edict_t *target = g_engfuncs.pfnFindEntityByString(NULL, "targetname", STRING(self->pev->target));
    if (ENT_IS_NULL(target)) return NULL;
    return target->pvPrivateData;
}

/* 12A1C0: CBaseEntity_Save */
int CBaseEntity_Save(void *entity, void *save)
{
    CBaseEntity *self = entity;
    if (!CSave_WriteFields(save, "ENTVARS", self->pev, gEntvarsDescription, ENTVARS_COUNT)) return 0;
    return CSave_WriteFields(save, "BASE", self, CBaseEntity_m_SaveData, 5);
}

/* 12A210: CBaseEntity_Restore */
int CBaseEntity_Restore(void *entity, void *restore)
{
    CBaseEntity *self = entity;
    int status = CRestore_ReadFields(restore, "ENTVARS", self->pev, gEntvarsDescription, ENTVARS_COUNT);
    if (status) status = CRestore_ReadFields(restore, "BASE", self, CBaseEntity_m_SaveData, 5);

    if (self->pev->modelindex != 0 && self->pev->model != 0) {
        vec3_t mins, maxs;              /* setting the model destroys these */
        VectorCopy(self->pev->mins, mins);
        VectorCopy(self->pev->maxs, maxs);
        PRECACHE_MODEL(STRING(self->pev->model));
        SET_MODEL(ENT(self->pev), STRING(self->pev->model));
        g_engfuncs.pfnSetSize(ENT(self->pev), mins, maxs);
    }
    return status;
}

static inline xreal fabs_(xreal x) { return x < 0 ? -x : x; }

/* 12A320: SetObjectCollisionBox */
void SetObjectCollisionBox(entvars_t *pev)
{
    if (pev->solid == SOLID_BSP && (pev->angles[0] != 0 || pev->angles[1] != 0 || pev->angles[2] != 0)) {
        xreal max = 0;                  /* expand for rotation */
        for (int i = 0; i < 3; i++) {
            if (fabs_(pev->mins[i]) > max) max = fabs_(pev->mins[i]);
            if (fabs_(pev->maxs[i]) > max) max = fabs_(pev->maxs[i]);
        }
        for (int i = 0; i < 3; i++) {
            pev->absmin[i] = pev->origin[i] - max;
            pev->absmax[i] = pev->origin[i] + max;
        }
    } else {
        for (int i = 0; i < 3; i++) pev->absmin[i] = (xreal)pev->origin[i] + pev->mins[i];
        for (int i = 0; i < 3; i++) pev->absmax[i] = (xreal)pev->origin[i] + pev->maxs[i];
    }
    for (int i = 0; i < 3; i++) pev->absmin[i] -= 1;
    for (int i = 0; i < 3; i++) pev->absmax[i] += 1;
}

/* 12A540: CBaseEntity_SetObjectCollisionBox */
void CBaseEntity_SetObjectCollisionBox(CBaseEntity *self) { SetObjectCollisionBox(self->pev); }

/* 12A550: CBaseEntity_Intersects */
int CBaseEntity_Intersects(CBaseEntity *self, CBaseEntity *pOther)
{
    entvars_t *a = pOther->pev, *b = self->pev;
    for (int i = 0; i < 3; i++) if (a->absmin[i] > b->absmax[i]) return 0;
    for (int i = 0; i < 3; i++) if (a->absmax[i] < b->absmin[i]) return 0;
    return 1;
}

/* 12A5E0: CBaseEntity_MakeDormant */
void CBaseEntity_MakeDormant(void *entity)
{
    entvars_t *pev = ((CBaseEntity *)entity)->pev;
    pev->flags |= FL_DORMANT;
    pev->solid = SOLID_NOT;
    pev->movetype = MOVETYPE_NONE;
    pev->effects |= EF_NODRAW;
    pev->nextthink = 0;
    SET_ORIGIN(ENT(pev), pev->origin);  /* relink */
}

/* 12A640: CBaseEntity_IsInWorld */
int CBaseEntity_IsInWorld(CBaseEntity *self)
{
    entvars_t *pev = self->pev;
    for (int i = 0; i < 3; i++) if (pev->origin[i] >= 4096) return 0;
    for (int i = 0; i < 3; i++) if (pev->origin[i] <= -4096) return 0;
    for (int i = 0; i < 3; i++) if (pev->velocity[i] >= 2000) return 0;
    for (int i = 0; i < 3; i++) if (pev->velocity[i] <= -2000) return 0;
    return 1;
}

/* 12A720: CBaseEntity_DamageDecal */
int CBaseEntity_DamageDecal(CBaseEntity *self, int bitsDamageType)
{
    if (self->pev->rendermode == kRenderTransAlpha) return -1;
    if (self->pev->rendermode != kRenderNormal) return 35;      /* DECAL_BPROOF1 */
    return g_engfuncs.pfnRandomLong(3, 4);                      /* DECAL_GUNSHOT4 or 5 */
}

/* 12A750: CBaseEntity_Create (szName must be constant memory: the entity keeps a pointer to it) */
CBaseEntity *CBaseEntity_Create(const char *szName, const float *origin, const float *angles, edict_t *pentOwner)
{
    edict_t *pent = g_engfuncs.pfnCreateNamedEntity(MAKE_STRING(szName));
    if (ENT_IS_NULL(pent)) {
        g_engfuncs.pfnAlertMessage(at_console, "NULL Ent in Create!\n");
        return NULL;
    }
    CBaseEntity *entity = pent->pvPrivateData;
    entity->pev->owner = pentOwner;
    VectorCopy(origin, entity->pev->origin);
    VectorCopy(angles, entity->pev->angles);
    DispatchSpawn(ENT(entity->pev));
    return entity;
}

/* 12A7E0: GiveFnptrsToDll */
void GiveFnptrsToDll(enginefuncs_t *pengfuncsFromEngine, globalvars_t *pGlobals)
{
    void **from = (void **)pengfuncsFromEngine, **to = (void **)&g_engfuncs;
    for (unsigned i = 0; i < sizeof(enginefuncs_t) / sizeof(void *); i++) to[i] = from[i];
    gpGlobals = pGlobals;
}
