/* subs_c2.c - frequently used global functions: targets, delayed use, movement of brush entities, hints (decompiled from default.xbe; ReGameDLL subs.cpp, hintmessage.cpp) */
#include "gamerules_c2.h"

GLOBAL(void *, CNullEntity_vtbl[]);        /* 3512F0 */
GLOBAL(void *, CBaseDMStart_vtbl[]);       /* 3513F0 */
GLOBAL(void *, CBaseDelay_vtbl[]);         /* 345EB0 */
GLOBAL(int, WorldGraph_m_cLinks);          /* 5425EC */
GLOBAL(entvars_t **, WorldGraph_m_pLinkEnt);   /* 5425F0: entities that block links of the node graph */
GLOBAL(CGlobalState, gGlobalState);        /* 562318 */
GLOBAL(TYPEDESCRIPTION, gEntvarsDescription[87]);   /* 37CE90 */
GLOBAL(TYPEDESCRIPTION, CBaseEntity_m_SaveData[5]);        /* 37BE78 */
GLOBAL(TYPEDESCRIPTION, CBaseDelay_m_SaveData[2]);         /* 37EB34 */
GLOBAL(TYPEDESCRIPTION, CBaseAnimating_m_SaveData[5]);     /* 37F968 */
GLOBAL(TYPEDESCRIPTION, CBaseToggle_m_SaveData[19]);       /* 37EB58 */
GLOBAL(globalvars_t *, g_pClientGlobals);  /* 552B94 */
extern void (*g_pfnAngleVectors)(const float *angles, float *forward, float *right, float *up);   /* 543148 */
enum { FL_GRAPHED_ = 1 << 16, GLOBAL_DEAD = 2, FCAP_DONT_SAVE = 0x80000000 };
globalentity_t *CGlobalState_Find(CGlobalState *self, string_t globalname);
int CBaseEntity_Restore(void *self, CRestore *restore);
int CBaseAnimating_Restore(void *self, CRestore *restore);

/* 14F960: CHintMessageQueue_Update (shows the next hint every six seconds) */
void CHintMessageQueue_Update(CHintMessageQueue *self, CBaseEntity *client)
{
    float *nextTime = (float *)&self->m_x0C;
    if (!(gpGlobals->time > *nextTime) || !self->m_count) return;
    self->m_messages[self->m_head] = NULL;
    self->m_count--;
    self->m_head = (self->m_head + 1) % 8;
    *nextTime = (xreal)gpGlobals->time + 6;
    if (!self->m_messages[self->m_head]) return;
    MESSAGE_BEGIN(MSG_ONE, gmsgHudText, NULL, ENT(client->pev));
    const char *message = self->m_messages[self->m_head];
    if (strlen_(message) < 500) WRITE_STRING(message);
    else {
        char buf[500];
        strncpy(buf, message, 499);
        buf[499] = 0;
        WRITE_STRING(buf);
    }
    WRITE_BYTE(TRUE);   /* a hint */
    MESSAGE_END();
}

/* 14FA70: CPointEntity_Spawn */
void CPointEntity_Spawn(CBaseEntity *self) { self->pev->solid = SOLID_NOT; }

/* 14FA80: CNullEntity_Spawn (null entity, remove on startup) */
void CNullEntity_Spawn(CBaseEntity *self) { g_engfuncs.pfnRemoveEntity(ENT(self->pev)); }

/* 14FAC0: CBaseDMStart_KeyValue */
void CBaseDMStart_KeyValue(CBaseEntity *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "master")) {
        self->pev->netname = g_engfuncs.pfnAllocString(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else
        pkvd->fHandled = FALSE;   /* CPointEntity::KeyValue */
}

/* 14FB10: CBaseDMStart_IsTriggered */
BOOL CBaseDMStart_IsTriggered(CBaseEntity *self, CBaseEntity *pActivator) { return UTIL_IsMasterTriggered(self->pev->netname, pActivator); }

/* 14FB30: CBaseEntity_UpdateOnRemove (this updates global tables that need to know about entities being removed) */
void CBaseEntity_UpdateOnRemove(CBaseEntity *self)
{
    if (self->pev->flags & FL_GRAPHED_)
        /* this entity was a LinkEnt in the world node graph, so we must remove it from the graph since we are removing it from the world */
        for (int i = 0; i < WorldGraph_m_cLinks; i++)
            if (WorldGraph_m_pLinkEnt[i] == self->pev) WorldGraph_m_pLinkEnt[i] = NULL;   /* if this link has a link ent which is the same ent that is removing itself, remove it! */
    if (self->pev->globalname) {
        globalentity_t *pEnt = CGlobalState_Find(&gGlobalState, self->pev->globalname);
        if (pEnt) pEnt->state = GLOBAL_DEAD;
    }
}

/* 14FBA0: CBaseEntity_SUB_Remove (convenient way to delay removing oneself) */
void CBaseEntity_SUB_Remove(void *selfp)
{
    CBaseEntity *self = selfp;
    CBaseEntity_UpdateOnRemove(self);
    if (self->pev->health > 0) {
        /* this situation can screw up monsters who can't tell their entity pointers are invalid */
        self->pev->health = 0;
        g_engfuncs.pfnAlertMessage(AT_AICONSOLE, "SUB_Remove called on entity with health > 0\n");
    }
    g_engfuncs.pfnRemoveEntity(ENT(self->pev));
}

/* 14FBF0: CBaseDelay_Save */
int CBaseDelay_Save(CBaseDelay *self, CSave *save)
{
    if (!CSave_WriteFields(save, "ENTVARS", self->pev, gEntvarsDescription, 87) || !CSave_WriteFields(save, "BASE", self, CBaseEntity_m_SaveData, 5)) return FALSE;
    return CSave_WriteFields(save, "CBaseDelay", self, CBaseDelay_m_SaveData, 2);
}

/* 14FC50: CBaseDelay_Restore */
int CBaseDelay_Restore(CBaseDelay *self, CRestore *restore)
{
    return CBaseEntity_Restore(self, restore) ? CRestore_ReadFields(restore, "CBaseDelay", self, CBaseDelay_m_SaveData, 2) : FALSE;
}

/* 14FC80: CBaseDelay_KeyValue */
void CBaseDelay_KeyValue(CBaseDelay *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "delay")) {
        self->m_flDelay = atof(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else if (FStrEq(pkvd->szKeyName, "killtarget")) {
        self->m_iszKillTarget = g_engfuncs.pfnAllocString(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else
        pkvd->fHandled = FALSE;   /* CBaseEntity::KeyValue */
}

/* 14FD00: CBaseEntity_SUB_UseTargets (if self->target is set, call the "Use" function of all entities whose targetname matches it) */
void CBaseEntity_SUB_UseTargets(CBaseEntity *self, CBaseEntity *pActivator, int useType, float value)
{
    if (self->pev->target) FireTargets(STRING(self->pev->target), pActivator, self, useType, value);
}

/* 14FD40: FireTargets */
void FireTargets(const char *targetName, void *pActivator, void *pCaller, int useType, float value)
{
    edict_t *pentTarget = NULL;
    if (!targetName) return;
    g_engfuncs.pfnAlertMessage(AT_AICONSOLE, "Firing: (%s)\n", targetName);
    for (;;) {
        pentTarget = g_engfuncs.pfnFindEntityByString(pentTarget, "targetname", targetName);
        if (FNullEnt(pentTarget)) break;
        CBaseEntity *pTarget = PRIVATE_(pentTarget);
        if (pTarget && !(pTarget->pev->flags & FL_KILLME)) {   /* don't use dying ents */
            g_engfuncs.pfnAlertMessage(AT_AICONSOLE, "Found: %s, firing (%s)\n", STRING(pTarget->pev->classname), targetName);
            V_CBaseEntity_Use(pTarget, pActivator, pCaller, useType, value);
        }
    }
}

/* 14FDF0: CBaseDelay_SUB_UseTargets (if self->m_flDelay is set, a DelayedUse entity will be created that will actually do the SUB_UseTargets after that many
 * seconds have passed.  Removes all entities with a targetname that match self->m_iszKillTarget */
void CBaseDelay_SUB_UseTargets(CBaseDelay *self, CBaseEntity *pActivator, int useType, float value)
{
    /* exit immediately if we don't have a target or kill target */
    if (!self->pev->target && !self->m_iszKillTarget) return;
    /* check for a delay */
    if (self->m_flDelay != 0) {
        /* create a temp object to fire at a later time */
        CBaseDelay *pTemp = GetClassPtr_CBaseDelay(NULL);
        pTemp->pev->classname = MAKE_STRING("DelayedUse");
        pTemp->pev->nextthink = (xreal)self->m_flDelay + gpGlobals->time;
        pTemp->m_pfnThink = CBaseDelay_DelayThink;
        /* save the useType */
        pTemp->pev->button = useType;
        pTemp->m_iszKillTarget = self->m_iszKillTarget;
        pTemp->m_flDelay = 0;   /* prevent "recursion" */
        pTemp->pev->target = self->pev->target;
        /* this wasn't in the release build of half-life, but it was in the sdk: only players are remembered, they do not get deleted */
        if (pActivator && V_CBaseEntity_IsPlayer(pActivator)) pTemp->pev->owner = ENT(pActivator->pev);
        else pTemp->pev->owner = NULL;
        return;
    }
    /* kill the killtargets */
    if (self->m_iszKillTarget) {
        g_engfuncs.pfnAlertMessage(AT_AICONSOLE, "KillTarget: %s\n", STRING(self->m_iszKillTarget));
        edict_t *pentKillTarget = g_engfuncs.pfnFindEntityByString(NULL, "targetname", STRING(self->m_iszKillTarget));
        while (!FNullEnt(pentKillTarget)) {
            UTIL_Remove(PRIVATE_(pentKillTarget));
            g_engfuncs.pfnAlertMessage(AT_AICONSOLE, "killing %s\n", STRING(pentKillTarget->v.classname));
            pentKillTarget = g_engfuncs.pfnFindEntityByString(pentKillTarget, "targetname", STRING(self->m_iszKillTarget));
        }
    }
    /* fire targets */
    if (self->pev->target) FireTargets(STRING(self->pev->target), pActivator, self, useType, value);
}

/* 14FFC0: SetMovedir (quakeEd only writes a single float for angles (bad idea), so up and down are just constant angles) */
void SetMovedir(entvars_t *pev)
{
    if (pev->angles[0] == 0 && pev->angles[1] == -1 && pev->angles[2] == 0) {
        pev->movedir[0] = 0;
        pev->movedir[1] = 0;
        pev->movedir[2] = 1;
    } else if (pev->angles[0] == 0 && pev->angles[1] == -2 && pev->angles[2] == 0) {
        pev->movedir[0] = 0;
        pev->movedir[1] = 0;
        pev->movedir[2] = -1;
    } else {
        globalvars_t *globals = g_fClientSide ? g_pClientGlobals : gpGlobals;   /* UTIL_MakeVectors */
        g_pfnAngleVectors(pev->angles, globals->v_forward, globals->v_right, globals->v_up);
        SetVec(pev->movedir, gpGlobals->v_forward);
    }
    SetVec(pev->angles, g_vecZero);
}

/* 1500D0: CBaseDelay_DelayThink */
void CBaseDelay_DelayThink(CBaseDelay *self)
{
    CBaseEntity *pActivator = NULL;
    if (self->pev->owner) pActivator = PRIVATE_(self->pev->owner);   /* a player activated this on delay */
    CBaseDelay_SUB_UseTargets(self, pActivator, self->pev->button, 0);   /* the use type is cached (and stashed) in pev->button */
    g_engfuncs.pfnRemoveEntity(ENT(self->pev));
}

/* 150110: CBaseToggle_Save */
int CBaseToggle_Save(CBaseToggle *self, CSave *save)
{
    if (!CBaseDelay_Save((CBaseDelay *)self, save) || !CSave_WriteFields(save, "CBaseAnimating", self, CBaseAnimating_m_SaveData, 5)) return FALSE;
    return CSave_WriteFields(save, "CBaseToggle", self, CBaseToggle_m_SaveData, 19);
}

/* 150160: CBaseToggle_Restore */
int CBaseToggle_Restore(CBaseToggle *self, CRestore *restore)
{
    return CBaseAnimating_Restore(self, restore) ? CRestore_ReadFields(restore, "CBaseToggle", self, CBaseToggle_m_SaveData, 19) : FALSE;
}

/* 150190: CBaseToggle_KeyValue */
void CBaseToggle_KeyValue(CBaseToggle *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "lip")) self->m_flLip = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "wait")) self->m_flWait = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "master")) self->m_sMaster = g_engfuncs.pfnAllocString(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "distance")) self->m_flMoveDistance = atof(pkvd->szValue);
    else {
        CBaseDelay_KeyValue((CBaseDelay *)self, pkvd);
        return;
    }
    pkvd->fHandled = TRUE;
}

/* the velocity that covers delta in the time given; sets nextthink to the arrival.  The z component was rounded to float by the original */
static void MoveAt(entvars_t *pev, float *velocity, const float *dest, const float *start, float flSpeed)
{
    xreal x = (xreal)dest[0] - start[0], y = (xreal)dest[1] - start[1], z = (xreal)dest[2] - start[2];
    float fz = z;
    /* divide vector length by speed to get time to reach dest */
    xreal flTravelTime = sqrt(z * fz + y * y + x * x) / flSpeed;
    /* set nextthink to trigger a call to the done function when dest is reached */
    pev->nextthink = flTravelTime + pev->ltime;
    float scale = 1 / flTravelTime;
    velocity[0] = scale * x;
    velocity[1] = scale * y;
    velocity[2] = (xreal)scale * fz;
}

/* 150270: CBaseToggle_LinearMove (calculate pev->velocity and pev->nextthink to reach vecDest from pev->origin traveling at flSpeed) */
void CBaseToggle_LinearMove(CBaseToggle *self, float destx, float desty, float destz, float flSpeed)
{
    self->m_vecFinalDest[0] = destx;
    self->m_vecFinalDest[1] = desty;
    self->m_vecFinalDest[2] = destz;
    /* already there? */
    if (destx == self->pev->origin[0] && desty == self->pev->origin[1] && destz == self->pev->origin[2]) {
        CBaseToggle_LinearMoveDone(self);
        return;
    }
    self->m_pfnThink = CBaseToggle_LinearMoveDone;
    MoveAt(self->pev, self->pev->velocity, self->m_vecFinalDest, self->pev->origin, flSpeed);
}

/* 150370: CBaseToggle_LinearMoveDone (after moving, set origin to exact final destination, call "move done" function) */
void CBaseToggle_LinearMoveDone(CBaseToggle *self)
{
    UTIL_SetOrigin(self->pev, self->m_vecFinalDest);
    SetVec(self->pev->velocity, g_vecZero);
    self->pev->nextthink = -1;
    if (self->m_pfnCallWhenMoveDone) ((void (THISCALL *)(CBaseToggle *))self->m_pfnCallWhenMoveDone)(self);
}

/* 1503E0: CBaseToggle_AngularMove (calculate pev->avelocity and pev->nextthink to reach vecDest from pev->angles rotating at flSpeed) */
void CBaseToggle_AngularMove(CBaseToggle *self, float destx, float desty, float destz, float flSpeed)
{
    self->m_vecFinalAngle[0] = destx;
    self->m_vecFinalAngle[1] = desty;
    self->m_vecFinalAngle[2] = destz;
    /* already there? */
    if (destx == self->pev->angles[0] && desty == self->pev->angles[1] && destz == self->pev->angles[2]) {
        CBaseToggle_AngularMoveDone(self);
        return;
    }
    self->m_pfnThink = CBaseToggle_AngularMoveDone;
    MoveAt(self->pev, self->pev->avelocity, self->m_vecFinalAngle, self->pev->angles, flSpeed);
}

/* 1504E0: CBaseToggle_AngularMoveDone (after rotating, set angle to exact final angle, call "move done" function) */
void CBaseToggle_AngularMoveDone(CBaseToggle *self)
{
    SetVec(self->pev->angles, self->m_vecFinalAngle);
    SetVec(self->pev->avelocity, g_vecZero);
    self->pev->nextthink = -1;
    if (self->m_pfnCallWhenMoveDone) ((void (THISCALL *)(CBaseToggle *))self->m_pfnCallWhenMoveDone)(self);
}

/* 150540: CBaseToggle_AxisDir */
void CBaseToggle_AxisDir(entvars_t *pev)
{
    enum { SF_DOOR_ROTATE_Z = 64, SF_DOOR_ROTATE_X = 128 };
    BOOL z = (pev->spawnflags & SF_DOOR_ROTATE_Z) != 0, x = !z && (pev->spawnflags & SF_DOOR_ROTATE_X);
    pev->movedir[0] = x ? 1 : 0;           /* around x-axis */
    pev->movedir[1] = !x && !z ? 1 : 0;    /* around y-axis */
    pev->movedir[2] = z ? 1 : 0;           /* around z-axis */
}

/* the object of an entity, created on first use (pev NULL: a new edict) */
static void *GetClassPtr(entvars_t *pev, int size, void **vtbl)
{
    if (!pev) {
        edict_t *ed = g_engfuncs.pfnCreateEntity();
        if (ed) pev = VARS(ed);
    }
    if (ENT(pev) && ENT(pev)->pvPrivateData) return ENT(pev)->pvPrivateData;
    CBaseEntity *p = g_engfuncs.pfnPvAllocEntPrivateData(ENT(pev), size);
    if (p) p->vtbl = vtbl;
    p->pev = pev;
    return p;
}

/* 1505C0: GetClassPtr_CNullEntity */
CBaseEntity *GetClassPtr_CNullEntity(entvars_t *pev) { return GetClassPtr(pev, 0x94, CNullEntity_vtbl); }

/* 150610: GetClassPtr_CBaseDMStart */
CBaseEntity *GetClassPtr_CBaseDMStart(entvars_t *pev) { return GetClassPtr(pev, 0x94, CBaseDMStart_vtbl); }

/* 150660: GetClassPtr_CBaseDelay */
CBaseDelay *GetClassPtr_CBaseDelay(entvars_t *pev) { return GetClassPtr(pev, 0x9C, CBaseDelay_vtbl); }

/* 1506B0: ObjectCaps_DontSave (CCorpse, CSoundEnt, sparks: folded) */
int ObjectCaps_DontSave(CBaseEntity *self) { return FCAP_DONT_SAVE; }
