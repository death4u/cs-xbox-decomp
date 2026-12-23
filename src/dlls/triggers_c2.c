/* triggers_c2.c - trigger brushes, multi_manager, level changes, zones, the camera and the weather (decompiled from default.xbe;
 * ReGameDLL triggers.cpp) */
#include "basedll_c22.h"

#define SF_AUTO_FIREONCE 1
#define SF_RELAY_FIREONCE 1
#define SF_MULTIMAN_CLONE 0x80000000
#define SF_MULTIMAN_THREAD 1
#define SF_RENDER_MASKFX 1
#define SF_RENDER_MASKAMT 2
#define SF_RENDER_MASKMODE 4
#define SF_RENDER_MASKCOLOR 8
#define SF_TRIGGER_ALLOWMONSTERS 1          /* monsters allowed to fire this trigger */
#define SF_TRIGGER_NOCLIENTS 2              /* players not allowed to fire this trigger */
#define SF_TRIGGER_PUSHABLES 4              /* only pushables can fire this trigger */
#define SF_TRIGGER_HURT_TARGETONCE 1        /* only fire hurt target once */
#define SF_TRIGGER_HURT_START_OFF 2
#define SF_TRIGGER_HURT_NO_CLIENTS 8        /* spawnflag that makes trigger_hurt ignore clients */
#define SF_TRIGGER_HURT_CLIENTONLYFIRE 16   /* trigger hurt will only fire its target if it is hurting a client */
#define SF_TRIGGER_HURT_CLIENTONLYTOUCH 32  /* only clients may touch this trigger */
#define SPAWNFLAG_NOMESSAGE 1
#define SF_CHANGELEVEL_USEONLY 2
#define SF_TRIGGER_PUSH_ONCE 1
#define SF_TRIGGER_PUSH_START_OFF 2
#define SF_ENDSECTION_USEONLY 1
#define SF_CAMERA_PLAYER_POSITION 1
#define SF_CAMERA_PLAYER_TARGET 2
#define SF_CAMERA_PLAYER_TAKECONTROL 4
#define SF_CORNER_FIREONCE 4
#define FCAP_ACROSS_TRANSITION 2
#define FCAP_FORCE_TRANSITION 0x80
#define FENTTABLE_GLOBAL 0x10000000
#define FENTTABLE_MOVEABLE 0x20000000
#define FL_MONSTER 0x20
#define FL_BASEVELOCITY 0x400000
#define DMG_RADIATION 0x40000
#define CONTENTS_LADDER (-16)
#define MAX_MULTI_TARGETS 16
#define MAX_TRANSITION_ENTITY 512
#define HUD_PRINTCENTER 4
enum { UNASSIGNED, TERRORIST, CT };
enum { SIGNAL_BUY = 1, SIGNAL_BOMB = 2, SIGNAL_RESCUE = 4, SIGNAL_ESCAPE = 8, SIGNAL_VIPSAFETY = 16 };

GLOBAL(TYPEDESCRIPTION, CFrictionModifier_m_SaveData[1]);        /* 380558 */
GLOBAL(TYPEDESCRIPTION, CAutoTrigger_m_SaveData[2]);             /* 380568 */
GLOBAL(TYPEDESCRIPTION, CTriggerRelay_m_SaveData[1]);            /* 380588 */
GLOBAL(TYPEDESCRIPTION, CMultiManager_m_SaveData[5]);            /* 380598 */
GLOBAL(TYPEDESCRIPTION, CChangeLevel_m_SaveData[4]);             /* 3805E8 */
GLOBAL(TYPEDESCRIPTION, CTriggerChangeTarget_m_SaveData[1]);     /* 380628 */
GLOBAL(TYPEDESCRIPTION, CTriggerCamera_m_SaveData[13]);          /* 380638 */
GLOBAL(char, st_szNextMap[32]);                                  /* 542C98 */
GLOBAL(char, st_szNextSpot[32]);                                 /* 542CB8 */

GLOBAL(void *, CFrictionModifier_vtbl[]); /* 357520 */
GLOBAL(void *, CAutoTrigger_vtbl[]); /* 356220 */
GLOBAL(void *, CTriggerRelay_vtbl[]); /* 357120 */
GLOBAL(void *, CMultiManager_vtbl[]); /* 356320 */
GLOBAL(void *, CRenderFxManager_vtbl[]); /* 357B20 */
GLOBAL(void *, CBaseTrigger_vtbl[]); /* 356C20 */
GLOBAL(void *, CTriggerHurt_vtbl[]); /* 356920 */
GLOBAL(void *, CTriggerMonsterJump_vtbl[]); /* 357F20 */
GLOBAL(void *, CTriggerCDAudio_vtbl[]); /* 357020 */
GLOBAL(void *, CTargetCDAudio_vtbl[]); /* 357920 */
GLOBAL(void *, CTriggerMultiple_vtbl[]); /* 357720 */
GLOBAL(void *, CTriggerOnce_vtbl[]); /* 356520 */
GLOBAL(void *, CTriggerCounter_vtbl[]); /* 356F20 */
GLOBAL(void *, CTriggerVolume_vtbl[]); /* 356620 */
GLOBAL(void *, CFireAndDie_vtbl[]); /* 356A20 */
GLOBAL(void *, CChangeLevel_vtbl[]); /* 357220 */
GLOBAL(void *, CLadder_vtbl[]); /* 357E20 */
GLOBAL(void *, CTriggerPush_vtbl[]); /* 357320 */
GLOBAL(void *, CTriggerTeleport_vtbl[]); /* 356420 */
GLOBAL(void *, CBuyZone_vtbl[]); /* 357620 */
GLOBAL(void *, CBombTarget_vtbl[]); /* 356720 */
GLOBAL(void *, CHostageRescue_vtbl[]); /* 357A20 */
GLOBAL(void *, CEscapeZone_vtbl[]); /* 356B20 */
GLOBAL(void *, CVIP_SafetyZone_vtbl[]); /* 356120 */
GLOBAL(void *, CTriggerSave_vtbl[]); /* 357420 */
GLOBAL(void *, CTriggerEndSection_vtbl[]); /* 357820 */
GLOBAL(void *, CTriggerGravity_vtbl[]); /* 356820 */
GLOBAL(void *, CTriggerChangeTarget_vtbl[]); /* 357C20 */
GLOBAL(void *, CTriggerCamera_vtbl[]); /* 357D20 */
GLOBAL(void *, CWeather_vtbl[]); /* 356E20 */
GLOBAL(void *, CRandomWeather_vtbl[]); /* 356D20 */

long atol(const char *);
double sqrt(double);
int UTIL_IsMasterTriggered(string_t sMaster, void *pActivator);
void UTIL_SetOrigin(entvars_t *pev, const float *vecOrigin);
void UTIL_StripToken(const char *pKey, char *pDest);
void UTIL_ShowMessage(const char *pString, void *pEntity);
void UTIL_LogPrintf(const char *fmt, ...);
float UTIL_Approach(float target, float value, float speed);
void VectorAngles(const float *forward, float *angles);
int FClassnameIs(entvars_t *pev, const char *name);
int FClassnameIs_edict(edict_t *pent, const char *name);
void FireTargets(const char *targetName, void *pActivator, void *pCaller, int useType, float value);
void CBaseDelay_SUB_UseTargets(void *self, void *pActivator, int useType, float value);
void CBaseToggle_KeyValue(void *self, KeyValueData *pkvd);
CBaseEntity *CBaseEntity_InstanceEdict(edict_t *pent);
int CBaseEntity_Intersects(CBaseEntity *self, CBaseEntity *pOther);
CBasePlayer *GetClassPtr_CBasePlayer(entvars_t *pev);
void *GetClassPtr_CPointEntity(entvars_t *pev);
void CBasePlayer_Disappear(CBasePlayer *self);
void CBasePlayer_AddAccount(CBasePlayer *self, int amount, unsigned char bTrackChange);
int CSaveRestoreBuffer_EntityIndex(void *self, edict_t *pentLookup);
void CFrictionModifier_ChangeFriction(CFrictionModifier *self, CBaseEntity *pOther);
void CMultiManager_ManagerThink(CMultiManager *self);
void CMultiManager_ManagerUse(CMultiManager *self, CBaseEntity *pActivator, void *pCaller, int useType, float value);
void CTriggerHurt_RadiationThink(CBaseTrigger *self);
void CBaseTrigger_ToggleUse(CBaseTrigger *self, void *pActivator, void *pCaller, int useType, float value);
void CBaseTrigger_HurtTouch(CBaseTrigger *self, CBaseEntity *pOther);
void CBaseTrigger_MultiTouch(CBaseTrigger *self, CBaseEntity *pOther);
void CBaseTrigger_MultiWaitOver(CBaseTrigger *self);
void CChangeLevel_UseChangeLevel(CChangeLevel *self, void *pActivator, void *pCaller, int useType, float value);
void CChangeLevel_ChangeLevelNow(CChangeLevel *self, void *pActivator);
void CChangeLevel_TouchChangeLevel(CChangeLevel *self, CBaseEntity *pOther);
int CChangeLevel_InTransitionVolume(CBaseEntity *pEntity, const char *pVolumeName);
void CBuyZone_BuyTouch(CBaseTrigger *self, CBasePlayer *pOther);
void CBombTarget_BombTargetTouch(CBaseTrigger *self, CBasePlayer *pOther);
void CBombTarget_BombTargetUse(CBaseTrigger *self, void *pActivator, void *pCaller, int useType, float value);
void CHostageRescue_HostageRescueTouch(CBaseTrigger *self, CBaseEntity *pOther);
void CEscapeZone_EscapeTouch(CBaseTrigger *self, CBasePlayer *p);
void CVIP_SafetyZone_VIP_SafetyTouch(CBaseTrigger *self, CBasePlayer *pEscapee);
void CTriggerSave_SaveTouch(CBaseTrigger *self, CBaseEntity *pOther);
void CTriggerEndSection_EndSectionTouch(CBaseTrigger *self, CBaseEntity *pOther);
void CTriggerGravity_GravityTouch(CBaseTrigger *self, CBaseEntity *pOther);
void CTriggerCamera_FollowTarget(CTriggerCamera *self);
void CRandomWeather_ChangeThink(CRandomWeather *self);
void *GetClassPtr_CMultiManager(entvars_t *pev);
void *GetClassPtr_CFireAndDie(entvars_t *pev);
void *GetClassPtr_CChangeLevel(entvars_t *pev);
void trigger(entvars_t *pev);
void trigger_transition(entvars_t *pev);
void fireanddie(entvars_t *pev);
void trigger_changelevel(entvars_t *pev);
void func_buyzone(entvars_t *pev);
void env_rain(entvars_t *pev);
void CBaseTrigger_ActivateMultiTrigger(CBaseTrigger *self, CBaseEntity *pActivator);
void CTriggerCamera_Move(CTriggerCamera *self);

static inline int IsZero(const float *v) { return v[0] == g_vecZero[0] && v[1] == g_vecZero[1] && v[2] == g_vecZero[2]; }
static inline xreal Length(const float *v) { return sqrt((xreal)v[2] * v[2] + (xreal)v[1] * v[1] + (xreal)v[0] * v[0]); }
static inline void VectorScale(const float *in, xreal scale, float *out) { for (int i = 0; i < 3; i++) out[i] = in[i] * scale; }

/* ---- save and restore ---- */

/* 16A470: CFrictionModifier_Save */
int CFrictionModifier_Save(CFrictionModifier *self, void *save)
{
    if (!CBaseEntity_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CFrictionModifier", self, CFrictionModifier_m_SaveData, 1);
}

/* 16A4D0: CFrictionModifier_Restore */
int CFrictionModifier_Restore(CFrictionModifier *self, void *restore)
{
    if (!CBaseEntity_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CFrictionModifier", self, CFrictionModifier_m_SaveData, 1);
}


/* 16A600: CAutoTrigger_Save */
int CAutoTrigger_Save(CAutoTrigger *self, void *save)
{
    if (!CBaseDelay_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CAutoTrigger", self, CAutoTrigger_m_SaveData, 2);
}

/* 16A630: CAutoTrigger_Restore */
int CAutoTrigger_Restore(CAutoTrigger *self, void *restore)
{
    if (!CBaseDelay_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CAutoTrigger", self, CAutoTrigger_m_SaveData, 2);
}


/* 16A7E0: CTriggerRelay_Save */
int CTriggerRelay_Save(CTriggerRelay *self, void *save)
{
    if (!CBaseDelay_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CTriggerRelay", self, CTriggerRelay_m_SaveData, 1);
}

/* 16A810: CTriggerRelay_Restore */
int CTriggerRelay_Restore(CTriggerRelay *self, void *restore)
{
    if (!CBaseDelay_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CTriggerRelay", self, CTriggerRelay_m_SaveData, 1);
}


/* 16A940: CMultiManager_Save */
int CMultiManager_Save(CMultiManager *self, void *save)
{
    if (!CBaseToggle_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CMultiManager", self, CMultiManager_m_SaveData, 5);
}

/* 16A970: CMultiManager_Restore */
int CMultiManager_Restore(CMultiManager *self, void *restore)
{
    if (!CBaseToggle_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CMultiManager", self, CMultiManager_m_SaveData, 5);
}


/* 16C050: CChangeLevel_Save */
int CChangeLevel_Save(CChangeLevel *self, void *save)
{
    if (!CBaseToggle_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CChangeLevel", self, CChangeLevel_m_SaveData, 4);
}

/* 16C080: CChangeLevel_Restore */
int CChangeLevel_Restore(CChangeLevel *self, void *restore)
{
    if (!CBaseToggle_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CChangeLevel", self, CChangeLevel_m_SaveData, 4);
}


/* 16D530: CTriggerChangeTarget_Save */
int CTriggerChangeTarget_Save(CTriggerChangeTarget *self, void *save)
{
    if (!CBaseDelay_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CTriggerChangeTarget", self, CTriggerChangeTarget_m_SaveData, 1);
}

/* 16D560: CTriggerChangeTarget_Restore */
int CTriggerChangeTarget_Restore(CTriggerChangeTarget *self, void *restore)
{
    if (!CBaseDelay_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CTriggerChangeTarget", self, CTriggerChangeTarget_m_SaveData, 1);
}


/* 16D680: CTriggerCamera_Save */
int CTriggerCamera_Save(CTriggerCamera *self, void *save)
{
    if (!CBaseDelay_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CTriggerCamera", self, CTriggerCamera_m_SaveData, 13);
}

/* 16D6B0: CTriggerCamera_Restore */
int CTriggerCamera_Restore(CTriggerCamera *self, void *restore)
{
    if (!CBaseDelay_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CTriggerCamera", self, CTriggerCamera_m_SaveData, 13);
}

/* ---- func_friction ---- */

/* 16A500: CFrictionModifier_Spawn */
void CFrictionModifier_Spawn(CFrictionModifier *self)
{
    self->pev->solid = SOLID_TRIGGER;
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));        /* set size and link into world */
    self->pev->movetype = MOVETYPE_NONE;
    self->m_pfnTouch = CFrictionModifier_ChangeFriction;
}

/* 16A560: CFrictionModifier_ChangeFriction (sets toucher's friction to m_frictionFraction, 1.0 = normal friction) */
void CFrictionModifier_ChangeFriction(CFrictionModifier *self, CBaseEntity *pOther)
{
    if (pOther->pev->movetype != MOVETYPE_BOUNCEMISSILE && pOther->pev->movetype != MOVETYPE_BOUNCE) pOther->pev->friction = self->m_frictionFraction;
}

/* 16A590: CFrictionModifier_KeyValue */
void CFrictionModifier_KeyValue(CFrictionModifier *self, KeyValueData *pkvd)
{
    pkvd->fHandled = FStrEq(pkvd->szKeyName, "modifier");
    if (pkvd->fHandled) self->m_frictionFraction = atof(pkvd->szValue) * 0.01;
}

/* ---- trigger_auto: fires its targets when the level starts ---- */

/* the key "triggerstate" of trigger_auto and trigger_relay */
static int TriggerState(KeyValueData *pkvd)
{
    switch (atol(pkvd->szValue)) {
    case 0: return USE_OFF;
    case 2: return USE_TOGGLE;
    default: return USE_ON;
    }
}

/* 16A680: CAutoTrigger_KeyValue */
void CAutoTrigger_KeyValue(CAutoTrigger *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "globalstate")) self->m_globalstate = g_engfuncs.pfnAllocString(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "triggerstate")) self->triggerType = TriggerState(pkvd);
    else {
        CBaseDelay_KeyValue(self, pkvd);
        return;
    }
    pkvd->fHandled = TRUE;
}

/* 16A740: CAutoTrigger_Precache */
void CAutoTrigger_Precache(CAutoTrigger *self) { self->pev->nextthink = gpGlobals->time + 0.1; }

/* 16A760: CAutoTrigger_Think */
void CAutoTrigger_Think(CAutoTrigger *self)
{
    if (self->m_globalstate) {
        globalentity_t *entity = CGlobalState_Find(&gGlobalState, self->m_globalstate);
        if (!entity || entity->state != GLOBAL_ON) return;
    }
    CBaseDelay_SUB_UseTargets(self, self, self->triggerType, 0);
    if (self->pev->spawnflags & SF_AUTO_FIREONCE) UTIL_RemoveNow(self);
}

/* 16A860: CTriggerRelay_KeyValue */
void CTriggerRelay_KeyValue(CTriggerRelay *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "triggerstate")) {
        self->triggerType = TriggerState(pkvd);
        pkvd->fHandled = TRUE;
    } else
        CBaseDelay_KeyValue(self, pkvd);
}

/* 16A8E0: CTriggerRelay_Use */
void CTriggerRelay_Use(CTriggerRelay *self, void *pActivator, void *pCaller, int useType, float value)
{
    CBaseDelay_SUB_UseTargets(self, self, self->triggerType, 0);
    if (self->pev->spawnflags & SF_RELAY_FIREONCE) UTIL_RemoveNow(self);
}

/* ---- multi_manager: when fired, will fire up to 16 targets at specified times ---- */

static inline int IsClone(CMultiManager *self) { return self->pev->spawnflags & SF_MULTIMAN_CLONE; }

/* 16A9C0: CMultiManager_KeyValue */
void CMultiManager_KeyValue(CMultiManager *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "wait")) {
        self->m_flWait = atof(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else if (self->m_cTargets < MAX_MULTI_TARGETS) {      /* this assumes that additional fields are targetnames and their values are delay values */
        char tmp[128];
        UTIL_StripToken(pkvd->szKeyName, tmp);
        self->m_iTargetName[self->m_cTargets] = g_engfuncs.pfnAllocString(tmp);
        self->m_flTargetDelay[self->m_cTargets] = atof(pkvd->szValue);
        self->m_cTargets++;
        pkvd->fHandled = TRUE;
    }
}

/* 16AA80: CMultiManager_Spawn */
void CMultiManager_Spawn(CMultiManager *self)
{
    self->pev->solid = SOLID_NOT;
    self->m_pfnUse = CMultiManager_ManagerUse;
    self->m_pfnThink = CMultiManager_ManagerThink;
    /* sort targets: quick and dirty bubble sort */
    int swapped = 1;
    while (swapped) {
        swapped = 0;
        for (int i = 1; i < self->m_cTargets; i++) {
            if (self->m_flTargetDelay[i] < self->m_flTargetDelay[i - 1]) {      /* swap out of order elements */
                int name = self->m_iTargetName[i];
                float delay = self->m_flTargetDelay[i];
                self->m_iTargetName[i] = self->m_iTargetName[i - 1];
                self->m_flTargetDelay[i] = self->m_flTargetDelay[i - 1];
                self->m_iTargetName[i - 1] = name;
                self->m_flTargetDelay[i - 1] = delay;
                swapped = 1;
            }
        }
    }
}

/* 16AB00: CMultiManager_Restart */
void CMultiManager_Restart(CMultiManager *self)
{
    edict_t *pentTarget = NULL;     /* (not reset for the next name: the search ends with NULL or the world) */
    for (int i = 0; i < self->m_cTargets; i++) {
        const char *name = STRING(self->m_iTargetName[i]);
        if (!name) continue;
        while (1) {
            pentTarget = g_engfuncs.pfnFindEntityByString(pentTarget, "targetname", name);
            if (ENT_IS_NULL(pentTarget)) break;
            CBaseEntity *pTarget = pentTarget->pvPrivateData;
            if (pTarget && !(pTarget->pev->flags & FL_KILLME)) V_CBaseEntity_Restart(pTarget);
        }
    }
    self->m_pfnThink = NULL;
    if (IsClone(self)) {
        UTIL_RemoveNow(self);
        return;
    }
    self->m_index = 0;
    self->m_pfnUse = CMultiManager_ManagerUse;      /* allow manager re-use */
}

/* 16ABD0: CMultiManager_HasTarget */
int CMultiManager_HasTarget(CMultiManager *self, string_t targetname)
{
    for (int i = 0; i < self->m_cTargets; i++)
        if (FStrEq(STRING(targetname), STRING(self->m_iTargetName[i]))) return TRUE;
    return FALSE;
}

/* 16AC60: CMultiManager_ManagerThink (designers were using this to fire targets that may or may not exist -- so I changed it
 * to use the standard target fire code, made it a little simpler) */
void CMultiManager_ManagerThink(CMultiManager *self)
{
    float time = (xreal)gpGlobals->time - self->m_startTime;
    while (self->m_index < self->m_cTargets && self->m_flTargetDelay[self->m_index] <= time) {
        FireTargets(STRING(self->m_iTargetName[self->m_index]), EHANDLE_Get(&self->m_hActivator), self, USE_TOGGLE, 0);
        self->m_index++;
    }
    if (self->m_index >= self->m_cTargets) {        /* have we fired all targets? */
        self->m_pfnThink = NULL;
        if (IsClone(self)) UTIL_RemoveNow(self);
        else self->m_pfnUse = CMultiManager_ManagerUse;     /* allow manager re-use */
    } else
        self->pev->nextthink = (xreal)self->m_flTargetDelay[self->m_index] + self->m_startTime;
}

/* 16AD70: CMultiManager_Clone */
CMultiManager *CMultiManager_Clone(CMultiManager *self)
{
    CMultiManager *pMulti = GetClassPtr_CMultiManager(NULL);
    edict_t *pEdict = pMulti->pev->pContainingEntity;
    memcpy(pMulti->pev, self->pev, sizeof(*self->pev));
    pMulti->pev->pContainingEntity = pEdict;
    pMulti->pev->spawnflags |= SF_MULTIMAN_CLONE;
    pMulti->m_cTargets = self->m_cTargets;
    memcpy(pMulti->m_iTargetName, self->m_iTargetName, sizeof(self->m_iTargetName));
    memcpy(pMulti->m_flTargetDelay, self->m_flTargetDelay, sizeof(self->m_flTargetDelay));
    return pMulti;
}

/* 16ADE0: CMultiManager_ManagerUse (the USE function builds the time table and starts the entity thinking) */
void CMultiManager_ManagerUse(CMultiManager *self, CBaseEntity *pActivator, void *pCaller, int useType, float value)
{
    /* in multiplayer games, clone the MM and execute in the clone (like a thread) to allow multiple players to trigger any multimanager */
    while (!IsClone(self) && self->pev->spawnflags & SF_MULTIMAN_THREAD) self = CMultiManager_Clone(self);
    EHANDLE_Set(&self->m_hActivator, pActivator);
    self->m_index = 0;
    self->m_startTime = gpGlobals->time;
    self->m_pfnUse = NULL;              /* disable use until all targets have fired */
    self->m_pfnThink = CMultiManager_ManagerThink;
    self->pev->nextthink = gpGlobals->time;
}

/* 16AE80: CRenderFxManager_Use (env_render: copies its render settings to its targets) */
void CRenderFxManager_Use(CBaseEntity *self, void *pActivator, void *pCaller, int useType, float value)
{
    if (!self->pev->target) return;
    edict_t *pentTarget = NULL;
    while (1) {
        pentTarget = g_engfuncs.pfnFindEntityByString(pentTarget, "targetname", STRING(self->pev->target));
        if (ENT_IS_NULL(pentTarget)) return;
        entvars_t *pevTarget = VARS(pentTarget);
        if (!(self->pev->spawnflags & SF_RENDER_MASKFX)) pevTarget->renderfx = self->pev->renderfx;
        if (!(self->pev->spawnflags & SF_RENDER_MASKAMT)) pevTarget->renderamt = self->pev->renderamt;
        if (!(self->pev->spawnflags & SF_RENDER_MASKMODE)) pevTarget->rendermode = self->pev->rendermode;
        if (!(self->pev->spawnflags & SF_RENDER_MASKCOLOR)) VectorCopy(self->pev->rendercolor, pevTarget->rendercolor);
    }
}

/* ---- the common part of the trigger brushes ---- */

/* 16AF70: CBaseTrigger_InitTrigger */
void CBaseTrigger_InitTrigger(void *trigger)
{
    CBaseEntity *self = trigger;
    /* trigger angles are used for one-way touches.  An angle of 0 is assumed to mean no restrictions, so use a yaw of 360 instead */
    if (!IsZero(self->pev->angles)) SetMovedir(self->pev);
    self->pev->solid = SOLID_TRIGGER;
    self->pev->movetype = MOVETYPE_NONE;
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));        /* set size and link into world */
    if (g_engfuncs.pfnCVarGetFloat("showtriggers") == 0) self->pev->effects |= EF_NODRAW;
}

/* 16B030: CBaseTrigger_KeyValue (cache user-entity-field values until spawn is called) */
void CBaseTrigger_KeyValue(CBaseTrigger *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "damage")) self->pev->dmg = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "count")) self->m_cTriggersLeft = (int)atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "damagetype")) self->m_bitsDamageInflict = atol(pkvd->szValue);
    else {
        CBaseToggle_KeyValue(self, pkvd);
        return;
    }
    pkvd->fHandled = TRUE;
}

/* 16B110: CTriggerMonsterJump_Spawn */
void CTriggerMonsterJump_Spawn(CBaseTrigger *self)
{
    SetMovedir(self->pev);
    CBaseTrigger_InitTrigger(self);
    self->pev->nextthink = 0;
    self->pev->speed = 200;
    self->m_flHeight = 150;
    if (self->pev->targetname) {        /* if targetted, spawn turned off */
        self->pev->solid = SOLID_NOT;
        SET_ORIGIN(ENT(self->pev), self->pev->origin);          /* unlink from trigger list */
        self->m_pfnUse = CBaseTrigger_ToggleUse;
    }
}

/* 16B180: CTriggerMonsterJump_Think */
void CTriggerMonsterJump_Think(CBaseTrigger *self)
{
    self->pev->solid = SOLID_NOT;       /* kill the trigger for now !!!UNDONE */
    SET_ORIGIN(ENT(self->pev), self->pev->origin);              /* unlink from trigger list */
    self->m_pfnThink = NULL;
}

/* 16B1C0: CTriggerMonsterJump_Touch */
void CTriggerMonsterJump_Touch(CBaseTrigger *self, CBaseEntity *pOther)
{
    entvars_t *pevOther = pOther->pev;
    if (!(pevOther->flags & FL_MONSTER)) return;                /* touched by a non-monster */
    pevOther->origin[2] = (xreal)pevOther->origin[2] + 1;
    if (pevOther->flags & FL_ONGROUND) pevOther->flags &= ~FL_ONGROUND;         /* clear the onground so physics don't bitch */
    /* toss the monster! */
    VectorScale(self->pev->movedir, self->pev->speed, pevOther->velocity);
    pevOther->velocity[2] = (xreal)pevOther->velocity[2] + self->m_flHeight;
    self->pev->nextthink = gpGlobals->time;
}

/* ---- CD tracks ---- */

/* 16B300: PlayCDTrack */
void PlayCDTrack(int iTrack)
{
    edict_t *pClient = g_engfuncs.pfnPEntityOfEntIndex(1);      /* manually find the single player */
    if (!pClient) return;       /* can't play if the client is not connected! */
    if (iTrack < -1 || iTrack > 30) {
        g_engfuncs.pfnAlertMessage(at_console, "TriggerCDAudio - Track %d out of range\n", iTrack);     /* the original forgot to pass iTrack */
        return;
    }
    if (iTrack == -1)
        g_engfuncs.pfnClientCommand(pClient, "cd pause\n");
    else {
        char string[64];
        sprintf(string, "cd play %3d\n", iTrack);
        g_engfuncs.pfnClientCommand(pClient, string);
    }
}

/* the track is in pev->health */
static void PlayTrack(CBaseEntity *self)
{
    PlayCDTrack((int)self->pev->health);
    self->m_pfnTouch = NULL;
    UTIL_RemoveNow(self);
}

/* 16B260: CTriggerCDAudio_Touch (changes tracks or stops CD when player touches; HACK - overloaded HEALTH to avoid adding new field) */
void CTriggerCDAudio_Touch(CBaseEntity *self, CBaseEntity *pOther)
{
    if (V_CBaseEntity_IsPlayer(pOther)) PlayTrack(self);        /* only clients may trigger these events */
}

/* 16B2B0: CTriggerCDAudio_Spawn (CWeather too) */
void CTriggerCDAudio_Spawn(CBaseEntity *self) { CBaseTrigger_InitTrigger(self); }

/* 16B2C0: CTriggerCDAudio_Use */
void CTriggerCDAudio_Use(CBaseEntity *self, void *pActivator, void *pCaller, int useType, float value) { PlayTrack(self); }

/* 16B3B0: CTargetCDAudio_KeyValue (this plays a CD track when fired or when the player enters its radius) */
void CTargetCDAudio_KeyValue(CBaseEntity *self, KeyValueData *pkvd)
{
    pkvd->fHandled = FStrEq(pkvd->szKeyName, "radius");
    if (pkvd->fHandled) self->pev->scale = atof(pkvd->szValue);
}

/* 16B400: CTargetCDAudio_Spawn */
void CTargetCDAudio_Spawn(CBaseEntity *self)
{
    self->pev->solid = SOLID_NOT;
    self->pev->movetype = MOVETYPE_NONE;
    if (self->pev->scale > 0) self->pev->nextthink = gpGlobals->time + 1.0;
}

/* 16B510: CTargetCDAudio_Play */
void CTargetCDAudio_Play(CBaseEntity *self)
{
    PlayCDTrack((int)self->pev->health);
    UTIL_RemoveNow(self);
}

/* 16B450: CTargetCDAudio_Use */
void CTargetCDAudio_Use(CBaseEntity *self, void *pActivator, void *pCaller, int useType, float value) { CTargetCDAudio_Play(self); }

/* 16B490: CTargetCDAudio_Think (only plays for ONE client, so only use in single play!) */
void CTargetCDAudio_Think(CBaseEntity *self)
{
    edict_t *pClient = g_engfuncs.pfnPEntityOfEntIndex(1);      /* manually find the single player */
    if (!pClient) return;
    self->pev->nextthink = gpGlobals->time + 0.5;
    xreal distance2 = 0;
    for (int i = 0; i < 3; i++) {
        xreal d = (xreal)pClient->v.origin[i] - self->pev->origin[i];
        distance2 += d * d;
    }
    if (sqrt(distance2) <= self->pev->scale) CTargetCDAudio_Play(self);
}

/* ---- trigger_hurt ---- */

/* 16B550: CTriggerHurt_Spawn */
void CTriggerHurt_Spawn(CBaseTrigger *self)
{
    CBaseTrigger_InitTrigger(self);
    self->m_pfnTouch = CBaseTrigger_HurtTouch;
    self->m_pfnUse = self->pev->targetname ? CBaseTrigger_ToggleUse : NULL;
    if (self->m_bitsDamageInflict & DMG_RADIATION) {
        self->m_pfnThink = CTriggerHurt_RadiationThink;
        self->pev->nextthink = (xreal)g_engfuncs.pfnRandomFloat(0, 0.5f) + gpGlobals->time;
    }
    if (self->pev->spawnflags & SF_TRIGGER_HURT_START_OFF) self->pev->solid = SOLID_NOT;    /* if flagged to Start Turned Off, make trigger nonsolid */
    SET_ORIGIN(ENT(self->pev), self->pev->origin);              /* link into the list */
}

/* 16B5F0: CTriggerHurt_RadiationThink (trigger hurt that causes radiation will do a radius check and set the player's geiger counter level
 * according to distance from center of trigger) */
void CTriggerHurt_RadiationThink(CBaseTrigger *self)
{
    /* set origin to center of trigger so that this check works */
    vec3_t origin, view_ofs;
    entvars_t *pev = self->pev;
    VectorCopy(pev->origin, origin);
    VectorCopy(pev->view_ofs, view_ofs);
    for (int i = 0; i < 3; i++) pev->origin[i] = ((xreal)pev->absmax[i] + pev->absmin[i]) * 0.5f;
    for (int i = 0; i < 3; i++) pev->view_ofs[i] = (xreal)pev->view_ofs[i] * 0.0f;
    edict_t *pentPlayer = g_engfuncs.pfnFindClientInPVS(ENT(pev));
    VectorCopy(origin, self->pev->origin);
    VectorCopy(view_ofs, self->pev->view_ofs);

    /* reset origin */
    if (!ENT_IS_NULL(pentPlayer)) {
        entvars_t *pevTarget = VARS(pentPlayer);
        CBasePlayer *pPlayer = GetClassPtr_CBasePlayer(pevTarget);
        /* get range to player */
        vec3_t spot1, spot2, vecRange;
        for (int i = 0; i < 3; i++) {
            spot1[i] = ((xreal)self->pev->absmax[i] + self->pev->absmin[i]) * 0.5f;
            spot2[i] = ((xreal)pevTarget->absmax[i] + pevTarget->absmin[i]) * 0.5f;
            vecRange[i] = (xreal)spot1[i] - spot2[i];
        }
        xreal flRange = Length(vecRange);
        /* if player's current geiger counter range is larger than range to this trigger hurt, reset player's geiger counter range */
        if (flRange <= pPlayer->m_flgeigerRange) pPlayer->m_flgeigerRange = flRange;
    }
    self->pev->nextthink = gpGlobals->time + 0.25;
}

/* 16B8A0: CBaseTrigger_ToggleUse (if this is the USE function for a trigger, its state will toggle every time it's fired) */
void CBaseTrigger_ToggleUse(CBaseTrigger *self, void *pActivator, void *pCaller, int useType, float value)
{
    if (self->pev->solid == SOLID_NOT) {        /* if the trigger is off, turn it on */
        self->pev->solid = SOLID_TRIGGER;
        gpGlobals->force_retouch = (xreal)gpGlobals->force_retouch + 1;         /* force retouch */
    } else
        self->pev->solid = SOLID_NOT;           /* turn the trigger off */
    SET_ORIGIN(ENT(self->pev), self->pev->origin);
}

/* 16B900: CBaseTrigger_HurtTouch (when touched, a hurt trigger does DMG points of damage each half-second) */
void CBaseTrigger_HurtTouch(CBaseTrigger *self, CBaseEntity *pOther)
{
    if (!pOther->pev->takedamage) return;
    if (self->pev->spawnflags & SF_TRIGGER_HURT_CLIENTONLYTOUCH && !V_CBaseEntity_IsPlayer(pOther)) return;     /* this trigger is only allowed to touch clients */
    if (self->pev->spawnflags & SF_TRIGGER_HURT_NO_CLIENTS && V_CBaseEntity_IsPlayer(pOther)) return;

    /* HACKHACK -- in multiplayer, players touch this based on packet receipt.  So the players who send packets later aren't always hurt.
     * Keep track of how much time has passed and whether or not you've touched that player */
    if (V_CHalfLifeMultiplay_IsMultiplayer(g_pGameRules)) {
        if (self->pev->dmgtime > gpGlobals->time) {
            if (gpGlobals->time != self->pev->pain_finished) {      /* too early to hurt again, and not same frame with a different entity */
                if (!V_CBaseEntity_IsPlayer(pOther)) return;
                int playerMask = 1 << (ENTINDEX_short(pOther) - 1);
                /* if I've already touched this player (this time), then bail out */
                if (self->pev->impulse & playerMask) return;
                /* mark this player as touched.  BUGBUG - there can be only 32 players! */
                self->pev->impulse |= playerMask;
            }
        } else {                                                    /* new clock, "un-touch" all players */
            self->pev->impulse = 0;
            if (V_CBaseEntity_IsPlayer(pOther)) self->pev->impulse |= 1 << (ENTINDEX_short(pOther) - 1);
        }
    } else if (self->pev->dmgtime > gpGlobals->time && gpGlobals->time != self->pev->pain_finished)
        return;             /* original code -- single player */

    float fldmg = self->pev->dmg * 0.5;         /* 0.5 seconds worth of damage, pev->dmg is damage/second */
    if (fldmg < 0) V_CBaseEntity_TakeHealth(pOther, -fldmg, self->m_bitsDamageInflict);
    else V_CBaseEntity_TakeDamage(pOther, self->pev, self->pev, fldmg, self->m_bitsDamageInflict);

    self->pev->pain_finished = gpGlobals->time;             /* store pain time so we can get all of the other entities on this frame */
    self->pev->dmgtime = gpGlobals->time + 0.5;             /* apply damage every half second */
    if (self->pev->target) {                                /* trigger has a target it wants to fire */
        if (self->pev->spawnflags & SF_TRIGGER_HURT_CLIENTONLYFIRE && !V_CBaseEntity_IsPlayer(pOther)) return;
        CBaseDelay_SUB_UseTargets(self, pOther, USE_TOGGLE, 0);
        if (self->pev->spawnflags & SF_TRIGGER_HURT_TARGETONCE) self->pev->target = 0;
    }
}

/* ---- trigger_multiple, trigger_once, trigger_counter ---- */

/* 16BAF0: CTriggerMultiple_Spawn */
void CTriggerMultiple_Spawn(CBaseTrigger *self)
{
    if (self->m_flWait == 0) self->m_flWait = 0.2f;
    CBaseTrigger_InitTrigger(self);
    self->m_pfnTouch = CBaseTrigger_MultiTouch;
}

/* 16BB40: CTriggerOnce_Spawn */
void CTriggerOnce_Spawn(CBaseTrigger *self)
{
    self->m_flWait = -1;
    CBaseTrigger_InitTrigger(self);
    self->m_pfnTouch = CBaseTrigger_MultiTouch;
}

/* 16BB60: CBaseTrigger_MultiTouch */
void CBaseTrigger_MultiTouch(CBaseTrigger *self, CBaseEntity *pOther)
{
    entvars_t *pevToucher = pOther->pev;
    /* only touch clients, monsters, or pushables (depending on flags) */
    if ((pevToucher->flags & FL_CLIENT && !(self->pev->spawnflags & SF_TRIGGER_NOCLIENTS)) ||
        (pevToucher->flags & FL_MONSTER && self->pev->spawnflags & SF_TRIGGER_ALLOWMONSTERS) ||
        (self->pev->spawnflags & SF_TRIGGER_PUSHABLES && FClassnameIs(pevToucher, "func_pushable")))
        CBaseTrigger_ActivateMultiTrigger(self, pOther);
}

/* 16BBC0: CBaseTrigger_ActivateMultiTrigger (the trigger was just touched/killed/used: self->enemy should be set to the activator so it can be
 * held through a delay, so wait for the delay time before firing) */
void CBaseTrigger_ActivateMultiTrigger(CBaseTrigger *self, CBaseEntity *pActivator)
{
    if (self->pev->nextthink > gpGlobals->time) return;                 /* still waiting for reset time */
    if (!UTIL_IsMasterTriggered(self->m_sMaster, pActivator)) return;
    if (FClassnameIs(self->pev, "trigger_secret")) {
        if (!self->pev->enemy || !FClassnameIs_edict(self->pev->enemy, "player")) return;
        gpGlobals->found_secrets = (xreal)gpGlobals->found_secrets + 1;
    }
    if (self->pev->noise) EMIT_SOUND(ENT(self->pev), CHAN_VOICE, STRING(self->pev->noise), 1, ATTN_NORM);
    EHANDLE_Set(&self->m_hActivator, pActivator);
    CBaseDelay_SUB_UseTargets(self, EHANDLE_Get(&self->m_hActivator), USE_TOGGLE, 0);
    if (self->pev->message && V_CBaseEntity_IsPlayer(pActivator)) UTIL_ShowMessage(STRING(self->pev->message), pActivator);

    if (self->m_flWait > 0) {
        self->m_pfnThink = CBaseTrigger_MultiWaitOver;
        self->pev->nextthink = (xreal)self->m_flWait + gpGlobals->time;
    } else {        /* we can't just remove (self) here, because this is a touch function called while C code is looping through area links */
        self->m_pfnTouch = NULL;
        self->pev->nextthink = gpGlobals->time + 0.1;
        self->m_pfnThink = CBaseEntity_SUB_Remove;
    }
}

/* 16BD70: CBaseTrigger_MultiWaitOver (the wait time has passed, so set back up for another activation) */
void CBaseTrigger_MultiWaitOver(CBaseTrigger *self) { self->m_pfnThink = NULL; }

/* 16BD80: CBaseTrigger_CounterUse */
void CBaseTrigger_CounterUse(CBaseTrigger *self, CBaseEntity *pActivator, void *pCaller, int useType, float value)
{
    self->m_cTriggersLeft--;
    EHANDLE_Set(&self->m_hActivator, pActivator);
    if (self->m_cTriggersLeft < 0) return;
    int fTellActivator = EHANDLE_IsValid(&self->m_hActivator) && FClassnameIs(((CBaseEntity *)EHANDLE_Get(&self->m_hActivator))->pev, "player") &&
                         !(self->pev->spawnflags & SPAWNFLAG_NOMESSAGE);
    if (self->m_cTriggersLeft != 0) {
        if (!fTellActivator) return;
        /* UNDONE: I don't think we want these Quakesque messages */
        switch (self->m_cTriggersLeft) {
        case 1: g_engfuncs.pfnAlertMessage(at_console, "Only 1 more to go..."); break;
        case 2: g_engfuncs.pfnAlertMessage(at_console, "Only 2 more to go..."); break;
        case 3: g_engfuncs.pfnAlertMessage(at_console, "Only 3 more to go..."); break;
        default: g_engfuncs.pfnAlertMessage(at_console, "There are more to go..."); break;
        }
        return;
    }
    /* !!!UNDONE: I don't think we want these Quakesque messages */
    if (fTellActivator) g_engfuncs.pfnAlertMessage(at_console, "Sequence completed!");
    CBaseTrigger_ActivateMultiTrigger(self, EHANDLE_Get(&self->m_hActivator));
}

/* 16BF00: CTriggerCounter_Spawn */
void CTriggerCounter_Spawn(CBaseTrigger *self)
{
    self->m_flWait = -1;
    if (self->m_cTriggersLeft == 0) self->m_cTriggersLeft = 2;
    self->m_pfnUse = CBaseTrigger_CounterUse;
}

/* 16BF40: CTriggerVolume_Spawn (trigger_transition: derive from point entity so this doesn't move across levels) */
void CTriggerVolume_Spawn(CBaseEntity *self)
{
    self->pev->solid = SOLID_NOT;
    self->pev->movetype = MOVETYPE_NONE;
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));        /* set size and link into world */
    self->pev->model = 0;
    self->pev->modelindex = 0;
}

/* ---- fireanddie: fires a target after level transition and then dies ---- */

/* 16BFA0: CFireAndDie_ObjectCaps */
int CFireAndDie_ObjectCaps(CFireAndDie *self) { return FCAP_ACROSS_TRANSITION | FCAP_FORCE_TRANSITION; }    /* always go across transitions */

/* 16BFC0: CFireAndDie_Spawn */
void CFireAndDie_Spawn(CFireAndDie *self) { self->pev->classname = MAKE_STRING("fireanddie"); }     /* don't call Precache() - it should be called on restore */

/* 16BFE0: CFireAndDie_Precache */
void CFireAndDie_Precache(CFireAndDie *self) { self->pev->nextthink = (xreal)self->m_flDelay + gpGlobals->time; }

/* 16C000: CFireAndDie_Think */
void CFireAndDie_Think(CFireAndDie *self)
{
    CBaseDelay_SUB_UseTargets(self, self, USE_TOGGLE, 0);
    if (self) UTIL_RemoveNow(self);
}

/* ---- trigger_changelevel ---- */

/* a map or landmark name that has to fit into 32 characters */
static void CopyLevelName(char *name, const char *value, const char *error)
{
    if (strlen_(value) >= 32) g_engfuncs.pfnAlertMessage(at_error, error, value);
    strcpy_(name, value);
}

/* 16C0D0: CChangeLevel_KeyValue (cache user-entity-field values until spawn is called) */
void CChangeLevel_KeyValue(CChangeLevel *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "map")) CopyLevelName(self->m_szMapName, pkvd->szValue, "Map name '%s' too long (32 chars)\n");
    else if (FStrEq(pkvd->szKeyName, "landmark")) CopyLevelName(self->m_szLandmarkName, pkvd->szValue, "Landmark name '%s' too long (32 chars)\n");
    else if (FStrEq(pkvd->szKeyName, "changetarget")) self->m_changeTarget = g_engfuncs.pfnAllocString(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "changedelay")) self->m_changeTargetDelay = atof(pkvd->szValue);
    else {
        CBaseTrigger_KeyValue((CBaseTrigger *)self, pkvd);
        return;
    }
    pkvd->fHandled = TRUE;
}

/* 16C230: CChangeLevel_Spawn */
void CChangeLevel_Spawn(CChangeLevel *self)
{
    if (FStrEq(self->m_szMapName, "")) g_engfuncs.pfnAlertMessage(at_console, "a trigger_changelevel doesn't have a map");
    if (FStrEq(self->m_szLandmarkName, "")) g_engfuncs.pfnAlertMessage(at_console, "trigger_changelevel to %s doesn't have a landmark", self->m_szMapName);
    if (self->pev->targetname) self->m_pfnUse = CChangeLevel_UseChangeLevel;
    CBaseTrigger_InitTrigger(self);
    if (!(self->pev->spawnflags & SF_CHANGELEVEL_USEONLY)) self->m_pfnTouch = CChangeLevel_TouchChangeLevel;
}

/* 16C2C0: CChangeLevel_FindLandmark */
edict_t *CChangeLevel_FindLandmark(const char *pLandmarkName)
{
    edict_t *pentLandmark = g_engfuncs.pfnFindEntityByString(NULL, "targetname", pLandmarkName);
    while (!ENT_IS_NULL(pentLandmark)) {
        if (FStrEq(STRING(VARS(pentLandmark)->classname), "info_landmark")) return pentLandmark;        /* found the landmark */
        pentLandmark = g_engfuncs.pfnFindEntityByString(pentLandmark, "targetname", pLandmarkName);
    }
    g_engfuncs.pfnAlertMessage(at_error, "Can't find landmark %s\n", pLandmarkName);
    return NULL;
}

/* 16C340: CChangeLevel_UseChangeLevel (allows level transitions to be triggered by buttons, etc.) */
void CChangeLevel_UseChangeLevel(CChangeLevel *self, void *pActivator, void *pCaller, int useType, float value) { CChangeLevel_ChangeLevelNow(self, pActivator); }

/* 16C350: CChangeLevel_ChangeLevelNow */
void CChangeLevel_ChangeLevelNow(CChangeLevel *self, void *pActivator)
{
    if (V_CHalfLifeMultiplay_IsDeathmatch(g_pGameRules)) return;        /* don't work in deathmatch */
    /* some people are firing these multiple times in a frame, disable */
    if (gpGlobals->time == self->pev->dmgtime) return;
    self->pev->dmgtime = gpGlobals->time;

    CBaseEntity *pPlayer = Instance(g_engfuncs.pfnPEntityOfEntIndex(1));
    if (!CChangeLevel_InTransitionVolume(pPlayer, self->m_szLandmarkName)) {
        g_engfuncs.pfnAlertMessage(at_aiconsole, "Player isn't in the transition volume %s, aborting\n", self->m_szLandmarkName);
        return;
    }
    /* create an entity to fire the changetarget */
    if (self->m_changeTarget) {
        CFireAndDie *pFireAndDie = GetClassPtr_CFireAndDie(NULL);
        if (pFireAndDie) {      /* set target and delay */
            pFireAndDie->pev->target = self->m_changeTarget;
            pFireAndDie->m_flDelay = self->m_changeTargetDelay;
            VectorCopy(pPlayer->pev->origin, pFireAndDie->pev->origin);
            DispatchSpawn(ENT(pFireAndDie->pev));       /* call spawn */
        }
    }
    /* this object will get removed in the call to CHANGE_LEVEL, copy the params into "safe" memory */
    strcpy_(st_szNextMap, self->m_szMapName);
    EHANDLE_Set(&self->m_hActivator, pActivator);
    CBaseDelay_SUB_UseTargets(self, pActivator, USE_TOGGLE, 0);
    st_szNextSpot[0] = 0;       /* init landmark to NULL */
    /* look for a landmark entity */
    edict_t *pentLandmark = CChangeLevel_FindLandmark(self->m_szLandmarkName);
    if (!ENT_IS_NULL(pentLandmark)) {
        strcpy_(st_szNextSpot, self->m_szLandmarkName);
        VectorCopy(VARS(pentLandmark)->origin, gpGlobals->vecLandmarkOffset);
    }
    g_engfuncs.pfnAlertMessage(at_console, "CHANGE LEVEL: %s %s\n", st_szNextMap, st_szNextSpot);
    g_engfuncs.pfnChangeLevel(st_szNextMap, st_szNextSpot);
}

/* 16C520: CChangeLevel_TouchChangeLevel */
void CChangeLevel_TouchChangeLevel(CChangeLevel *self, CBaseEntity *pOther)
{
    if (FStrEq(STRING(pOther->pev->classname), "player")) CChangeLevel_ChangeLevelNow(self, pOther);
}

/* 16C560: CChangeLevel_AddTransitionToList (add a transition to the list, but ignore duplicates: a designer may have placed multiple
 * trigger_changelevels with the same landmark) */
int CChangeLevel_AddTransitionToList(LEVELLIST *pLevelList, int listCount, const char *pMapName, const char *pLandmarkName, edict_t *pentLandmark)
{
    if (!pLevelList || !pMapName || !pLandmarkName || !pentLandmark) return 0;
    for (int i = 0; i < listCount; i++)
        if (pLevelList[i].pentLandmark == pentLandmark && FStrEq(pLevelList[i].mapName, pMapName)) return 0;
    strcpy_(pLevelList[listCount].mapName, pMapName);
    strcpy_(pLevelList[listCount].landmarkName, pLandmarkName);
    pLevelList[listCount].pentLandmark = pentLandmark;
    VectorCopy(VARS(pentLandmark)->origin, pLevelList[listCount].vecLandmarkOrigin);
    return 1;
}

/* 16C650: CChangeLevel_InTransitionVolume */
int CChangeLevel_InTransitionVolume(CBaseEntity *pEntity, const char *pVolumeName)
{
    if (V_CBaseEntity_ObjectCaps(pEntity) & FCAP_FORCE_TRANSITION) return 1;
    /* if you're following another entity, follow it through the transition (weapons follow the player) */
    if (pEntity->pev->movetype == MOVETYPE_FOLLOW && pEntity->pev->aiment) pEntity = pEntity->pev->aiment->pvPrivateData;

    int inVolume = 1;       /* unless we find a trigger_transition, everything is in the volume */
    edict_t *pentVolume = g_engfuncs.pfnFindEntityByString(NULL, "targetname", pVolumeName);
    while (!ENT_IS_NULL(pentVolume)) {
        CBaseEntity *pVolume = pentVolume->pvPrivateData;
        if (pVolume && FStrEq(STRING(pVolume->pev->classname), "trigger_transition")) {
            if (CBaseEntity_Intersects(pVolume, pEntity)) return 1;     /* it touches one, it's in the volume */
            inVolume = 0;       /* found a trigger_transition, but I don't intersect it -- if I don't find another, don't go! */
        }
        pentVolume = g_engfuncs.pfnFindEntityByString(pentVolume, "targetname", pVolumeName);
    }
    return inVolume;
}

/* CSave::EntityIndex of an entity */
static int EntityIndex(CSave *saveHelper, CBaseEntity *pEntity) { return pEntity && pEntity->pev ? CSaveRestoreBuffer_EntityIndex(saveHelper, ENT(pEntity->pev)) : -1; }

/* 16C710: CChangeLevel_ChangeList (this has grown into a complicated beast: we may want to build a list of all transitions, and find all
 * the entities in their PVS that move to the next level) */
int CChangeLevel_ChangeList(LEVELLIST *pLevelList, int maxList)
{
    CBaseEntity *pEntList[MAX_TRANSITION_ENTITY];
    int entityFlags[MAX_TRANSITION_ENTITY];
    int count = 0;

    /* find all of the possible level changes on this BSP */
    edict_t *pentChangelevel = g_engfuncs.pfnFindEntityByString(NULL, "classname", "trigger_changelevel");
    if (ENT_IS_NULL(pentChangelevel)) return 0;
    while (!ENT_IS_NULL(pentChangelevel)) {
        CChangeLevel *pTrigger = GetClassPtr_CChangeLevel(VARS(pentChangelevel));
        if (pTrigger) {
            /* find the corresponding landmark */
            edict_t *pentLandmark = CChangeLevel_FindLandmark(pTrigger->m_szLandmarkName);
            /* build a list of unique transitions */
            if (pentLandmark && CChangeLevel_AddTransitionToList(pLevelList, count, pTrigger->m_szMapName, pTrigger->m_szLandmarkName, pentLandmark))
                if (++count >= maxList) break;      /* FULL!! */
        }
        pentChangelevel = g_engfuncs.pfnFindEntityByString(pentChangelevel, "classname", "trigger_changelevel");
    }

    SAVERESTOREDATA *pSaveData = gpGlobals->pSaveData;
    if (!pSaveData || !pSaveData->pTable) return count;
    CSave saveHelper;
    CSaveRestoreBuffer_CSaveRestoreBuffer(&saveHelper, pSaveData);
    for (int i = 0; i < count; i++) {
        int entityCount = 0;
        /* follow the linked list of entities in the PVS of the transition landmark: build a list of valid entities in this linked list */
        for (edict_t *pent = g_engfuncs.pfnEntitiesInPVS(pLevelList[i].pentLandmark); !ENT_IS_NULL(pent); pent = pent->v.chain) {
            CBaseEntity *pEntity = pent->pvPrivateData;
            if (!pEntity) continue;
            int caps = V_CBaseEntity_ObjectCaps(pEntity);
            if (caps & FCAP_DONT_SAVE) continue;
            int flags = 0;
            /* if this entity can be moved or is global, mark it */
            if (caps & FCAP_ACROSS_TRANSITION) flags |= FENTTABLE_MOVEABLE;
            if (pEntity->pev->globalname && !(pEntity->pev->flags & FL_DORMANT)) flags |= FENTTABLE_GLOBAL;
            if (flags) {
                pEntList[entityCount] = pEntity;
                entityFlags[entityCount] = flags;
                if (++entityCount > MAX_TRANSITION_ENTITY) g_engfuncs.pfnAlertMessage(at_error, "Too many entities across a transition!");
            }
        }
        for (int j = 0; j < entityCount; j++) {
            /* check to make sure the entity isn't screened out by a trigger_transition */
            if (!entityFlags[j] || !CChangeLevel_InTransitionVolume(pEntList[j], pLevelList[i].landmarkName)) continue;
            /* mark entity table with 1<<i */
            int index = EntityIndex(&saveHelper, pEntList[j]);
            if (index >= 0 && index <= pSaveData->tableCount) pSaveData->pTable[index].flags |= entityFlags[j] | (1 << i);     /* flag it with the level number */
        }
    }
    return count;
}

/* ---- func_ladder ---- */

/* 16C9C0: CLadder_KeyValue (CTriggerPush too) */
void CLadder_KeyValue(CBaseTrigger *self, KeyValueData *pkvd) { CBaseTrigger_KeyValue(self, pkvd); }

/* 16C9D0: CLadder_Precache */
void CLadder_Precache(CBaseTrigger *self)
{
    /* do all of this in here because we need to 'convert' old saved games */
    self->pev->solid = SOLID_NOT;
    self->pev->skin = CONTENTS_LADDER;
    if (g_engfuncs.pfnCVarGetFloat("showtriggers") == 0) {
        self->pev->rendermode = kRenderTransTexture;
        self->pev->renderamt = 0;
    }
    self->pev->effects &= ~EF_NODRAW;
}

/* 16CA40: CLadder_Spawn */
void CLadder_Spawn(CBaseTrigger *self)
{
    V_CBaseEntity_Precache(self);
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));        /* set size and link into world */
    self->pev->movetype = MOVETYPE_PUSH;
}

/* ---- trigger_push ---- */

/* 16CAB0: CTriggerPush_Spawn */
void CTriggerPush_Spawn(CBaseTrigger *self)
{
    if (IsZero(self->pev->angles)) self->pev->angles[1] = 360;
    CBaseTrigger_InitTrigger(self);
    if (self->pev->speed == 0) self->pev->speed = 100;
    if (self->pev->spawnflags & SF_TRIGGER_PUSH_START_OFF) self->pev->solid = SOLID_NOT;    /* if flagged to Start Turned Off, make trigger nonsolid */
    self->m_pfnUse = CBaseTrigger_ToggleUse;
    SET_ORIGIN(ENT(self->pev), self->pev->origin);              /* link into the list */
}

/* 16CB60: CTriggerPush_Touch */
void CTriggerPush_Touch(CBaseTrigger *self, CBaseEntity *pOther)
{
    entvars_t *pevToucher = pOther->pev;
    /* UNDONE: is there a better way than health to detect things that have physics? (clients/monsters) */
    switch (pevToucher->movetype) {
    case MOVETYPE_NONE:
    case MOVETYPE_PUSH:
    case MOVETYPE_NOCLIP:
    case MOVETYPE_FOLLOW: return;
    }
    if (pevToucher->solid == SOLID_NOT || pevToucher->solid == SOLID_BSP) return;
    vec3_t vecPush;
    if (self->pev->spawnflags & SF_TRIGGER_PUSH_ONCE) {         /* instant trigger, just transfer velocity and remove */
        VectorScale(self->pev->movedir, self->pev->speed, vecPush);
        for (int i = 0; i < 3; i++) pevToucher->velocity[i] = (xreal)vecPush[i] + pevToucher->velocity[i];
        if (pevToucher->velocity[2] > 0) pevToucher->flags &= ~FL_ONGROUND;
        UTIL_Remove(self);
    } else {                                                    /* push field, transfer to base velocity */
        VectorScale(self->pev->movedir, self->pev->speed, vecPush);
        if (pevToucher->flags & FL_BASEVELOCITY)
            for (int i = 0; i < 3; i++) vecPush[i] = (xreal)vecPush[i] + pevToucher->basevelocity[i];
        VectorCopy(vecPush, pevToucher->basevelocity);
        pevToucher->flags |= FL_BASEVELOCITY;
    }
}

/* 16CCC0: CBaseTrigger_TeleportTouch */
void CBaseTrigger_TeleportTouch(CBaseTrigger *self, CBaseEntity *pOther)
{
    entvars_t *pevToucher = pOther->pev;
    if (!(pevToucher->flags & (FL_CLIENT | FL_MONSTER))) return;        /* only teleport monsters or clients */
    if (!UTIL_IsMasterTriggered(self->m_sMaster, pOther)) return;
    if (!(self->pev->spawnflags & SF_TRIGGER_ALLOWMONSTERS) && pevToucher->flags & FL_MONSTER) return;      /* no monsters allowed! */
    if (self->pev->spawnflags & SF_TRIGGER_NOCLIENTS && V_CBaseEntity_IsPlayer(pOther)) return;             /* no clients allowed */
    edict_t *pentTarget = g_engfuncs.pfnFindEntityByString(NULL, "targetname", STRING(self->pev->target));
    if (ENT_IS_NULL(pentTarget)) return;

    vec3_t tmp;
    VectorCopy(VARS(pentTarget)->origin, tmp);
    xreal z = tmp[2];
    if (V_CBaseEntity_IsPlayer(pOther)) z -= pOther->pev->mins[2];      /* make origin adjustments in case the teleportee is a player (origin in center, not at feet) */
    tmp[2] = z + 1;
    pevToucher->flags &= ~FL_ONGROUND;
    SET_ORIGIN(ENT(pevToucher), tmp);
    VectorCopy(VARS(pentTarget)->angles, pevToucher->angles);
    if (V_CBaseEntity_IsPlayer(pOther)) VectorCopy(VARS(pentTarget)->angles, pevToucher->v_angle);
    pevToucher->fixangle = 1;
    VectorCopy(g_vecZero, pevToucher->basevelocity);
    VectorCopy(pevToucher->basevelocity, pevToucher->velocity);
}

/* 16CE70: CTriggerTeleport_Spawn */
void CTriggerTeleport_Spawn(CBaseTrigger *self)
{
    CBaseTrigger_InitTrigger(self);
    self->m_pfnTouch = CBaseTrigger_TeleportTouch;
}

/* ---- the zones of Counter-Strike: they tell a player in which one he stands ---- */

/* 16CEB0: CBuyZone_Spawn */
void CBuyZone_Spawn(CBaseTrigger *self)
{
    CBaseTrigger_InitTrigger(self);
    self->m_pfnTouch = CBuyZone_BuyTouch;
    if (self->pev->team > CT || self->pev->team < UNASSIGNED) {
        g_engfuncs.pfnAlertMessage(at_console, "Bad team number (%i) in func_buyzone\n", self->pev->team);
        self->pev->team = UNASSIGNED;
    }
}

/* 16CF00: CBuyZone_BuyTouch */
void CBuyZone_BuyTouch(CBaseTrigger *self, CBasePlayer *pOther)
{
    if (!V_CBaseEntity_IsPlayer(pOther)) return;
    if (self->pev->team == UNASSIGNED || self->pev->team == pOther->m_iTeam) pOther->m_signals.m_flSignal |= SIGNAL_BUY;
}

/* 16CF50: CBombTarget_Spawn */
void CBombTarget_Spawn(CBaseTrigger *self)
{
    CBaseTrigger_InitTrigger(self);
    self->m_pfnTouch = CBombTarget_BombTargetTouch;
    self->m_pfnUse = CBombTarget_BombTargetUse;
}

/* 16CF70: CBombTarget_BombTargetTouch */
void CBombTarget_BombTargetTouch(CBaseTrigger *self, CBasePlayer *pOther)
{
    if (!V_CBaseEntity_IsPlayer(pOther) || pOther->m_bHasC4 != TRUE) return;
    pOther->m_signals.m_flSignal |= SIGNAL_BOMB;
    pOther->m_pentCurBombTarget = ENT(self->pev);
}

/* 16CFB0: CBombTarget_BombTargetUse */
void CBombTarget_BombTargetUse(CBaseTrigger *self, void *pActivator, void *pCaller, int useType, float value) { CBaseDelay_SUB_UseTargets(self, NULL, USE_TOGGLE, 0); }

/* 16CFD0: CHostageRescue_Spawn */
void CHostageRescue_Spawn(CBaseTrigger *self)
{
    CBaseTrigger_InitTrigger(self);
    self->m_pfnTouch = CHostageRescue_HostageRescueTouch;
}

/* 16CFF0: CHostageRescue_HostageRescueTouch */
void CHostageRescue_HostageRescueTouch(CBaseTrigger *self, CBaseEntity *pOther)
{
    if (V_CBaseEntity_IsPlayer(pOther)) ((CBasePlayer *)pOther)->m_signals.m_flSignal |= SIGNAL_RESCUE;
    if (FStrEq(STRING(pOther->pev->classname), "hostage_entity")) ((CHostage *)pOther)->m_bRescueMe = TRUE;
}

/* 16D050: CEscapeZone_Spawn */
void CEscapeZone_Spawn(CBaseTrigger *self)
{
    CBaseTrigger_InitTrigger(self);
    self->m_pfnTouch = CEscapeZone_EscapeTouch;
}

/* UTIL_PlayerByIndex */
static CBasePlayer *PlayerByIndex(int i)
{
    if (i <= 0 || i > gpGlobals->maxClients) return NULL;
    edict_t *pent = g_engfuncs.pfnPEntityOfEntIndex(i);
    return pent && !pent->free ? (CBasePlayer *)CBaseEntity_InstanceEdict(pent) : NULL;
}

/* 16D070: CEscapeZone_EscapeTouch */
void CEscapeZone_EscapeTouch(CBaseTrigger *self, CBasePlayer *p)
{
    if (!V_CBaseEntity_IsPlayer(p)) return;
    if (p->m_iTeam == TERRORIST) {
        p->m_bEscaped = TRUE;
        V_CHalfLifeMultiplay_CheckWinConditions(g_pGameRules);
        edict_t *ed = ENT(p->pev);
        const char *authId = g_engfuncs.pfnGetPlayerAuthId(ed);
        int userId = g_engfuncs.pfnGetPlayerUserId(ed);
        UTIL_LogPrintf("\"%s<%i><%s><TERRORIST>\" triggered \"Terrorist_Escaped\"\n", STRING(p->pev->netname), userId, authId);
        for (int i = 1; i <= gpGlobals->maxClients; i++) {
            CBasePlayer *pPlayer = PlayerByIndex(i);
            if (!pPlayer || FNullEnt_pev(pPlayer->pev)) continue;
            if (pPlayer->m_iTeam == p->m_iTeam && !g_bClientDllCall) {      /* ClientPrint */
                MESSAGE_BEGIN(MSG_ONE, gmsgTextMsg, NULL, ENT(pPlayer->pev));
                WRITE_BYTE(HUD_PRINTCENTER);
                WRITE_STRING("#Terrorist_Escaped");
                MESSAGE_END();
            }
        }
    } else if (p->m_iTeam == CT)
        p->m_signals.m_flSignal |= SIGNAL_ESCAPE;
}

/* 16D1E0: CVIP_SafetyZone_Spawn */
void CVIP_SafetyZone_Spawn(CBaseTrigger *self)
{
    CBaseTrigger_InitTrigger(self);
    self->m_pfnTouch = CVIP_SafetyZone_VIP_SafetyTouch;
}

/* 16D200: CVIP_SafetyZone_VIP_SafetyTouch */
void CVIP_SafetyZone_VIP_SafetyTouch(CBaseTrigger *self, CBasePlayer *pEscapee)
{
    if (!V_CBaseEntity_IsPlayer(pEscapee)) return;
    pEscapee->m_signals.m_flSignal |= SIGNAL_VIPSAFETY;
    if (pEscapee->m_bIsVIP != TRUE) return;
    edict_t *ed = ENT(pEscapee->pev);
    const char *authId = g_engfuncs.pfnGetPlayerAuthId(ed);
    int userId = g_engfuncs.pfnGetPlayerUserId(ed);
    UTIL_LogPrintf("\"%s<%i><%s><CT>\" triggered \"Escaped_As_VIP\"\n", STRING(pEscapee->pev->netname), userId, authId);
    pEscapee->m_bEscaped = TRUE;
    CBasePlayer_Disappear(pEscapee);
    CBasePlayer_AddAccount(pEscapee, 2500, TRUE);
}

/* ---- single player: autosave, end of a section, gravity, changetarget ---- */

/* 16D2A0: CTriggerSave_Spawn */
void CTriggerSave_Spawn(CBaseTrigger *self)
{
    if (V_CHalfLifeMultiplay_IsDeathmatch(g_pGameRules)) {
        g_engfuncs.pfnRemoveEntity(ENT(self->pev));
        return;
    }
    CBaseTrigger_InitTrigger(self);
    self->m_pfnTouch = CTriggerSave_SaveTouch;
}

/* 16D2E0: CTriggerSave_SaveTouch */
void CTriggerSave_SaveTouch(CBaseTrigger *self, CBaseEntity *pOther)
{
    if (!UTIL_IsMasterTriggered(self->m_sMaster, pOther)) return;
    if (!V_CBaseEntity_IsPlayer(pOther)) return;        /* only save on clients */
    self->m_pfnTouch = NULL;
    UTIL_RemoveNow(self);
    g_engfuncs.pfnServerCommand("autosave\n");
}

/* 16D350: CTriggerEndSection_EndSectionUse */
void CTriggerEndSection_EndSectionUse(CBaseTrigger *self, CBaseEntity *pActivator, void *pCaller, int useType, float value)
{
    if (pActivator && !V_CBaseEntity_IsNetClient(pActivator)) return;   /* only save on clients */
    self->m_pfnUse = NULL;
    if (self->pev->message) g_engfuncs.pfnEndSection(STRING(self->pev->message));
    UTIL_RemoveNow(self);
}

/* 16D3C0: CTriggerEndSection_Spawn */
void CTriggerEndSection_Spawn(CBaseTrigger *self)
{
    if (V_CHalfLifeMultiplay_IsDeathmatch(g_pGameRules)) {
        g_engfuncs.pfnRemoveEntity(ENT(self->pev));
        return;
    }
    CBaseTrigger_InitTrigger(self);
    self->m_pfnUse = CTriggerEndSection_EndSectionUse;
    if (!(self->pev->spawnflags & SF_ENDSECTION_USEONLY)) self->m_pfnTouch = CTriggerEndSection_EndSectionTouch;    /* if it is a "use only" trigger, then don't set the touch function */
}

/* 16D410: CTriggerEndSection_EndSectionTouch */
void CTriggerEndSection_EndSectionTouch(CBaseTrigger *self, CBaseEntity *pOther)
{
    if (!V_CBaseEntity_IsNetClient(pOther)) return;     /* only save on clients */
    self->m_pfnTouch = NULL;
    if (self->pev->message) g_engfuncs.pfnEndSection(STRING(self->pev->message));
    UTIL_RemoveNow(self);
}

/* 16D470: CTriggerEndSection_KeyValue */
void CTriggerEndSection_KeyValue(CBaseTrigger *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "section")) {
        self->pev->message = g_engfuncs.pfnAllocString(pkvd->szValue);      /* store this in message so we don't have to write save/restore for this ent */
        pkvd->fHandled = TRUE;
    } else
        CBaseTrigger_KeyValue(self, pkvd);
}

/* 16D4D0: CTriggerGravity_Spawn */
void CTriggerGravity_Spawn(CBaseTrigger *self)
{
    CBaseTrigger_InitTrigger(self);
    self->m_pfnTouch = CTriggerGravity_GravityTouch;
}

/* 16D4F0: CTriggerGravity_GravityTouch */
void CTriggerGravity_GravityTouch(CBaseTrigger *self, CBaseEntity *pOther)
{
    if (V_CBaseEntity_IsPlayer(pOther)) pOther->pev->gravity = self->pev->gravity;      /* only save on clients */
}

/* 16D5B0: CTriggerChangeTarget_KeyValue */
void CTriggerChangeTarget_KeyValue(CTriggerChangeTarget *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "m_iszNewTarget")) {
        self->m_iszNewTarget = g_engfuncs.pfnAllocString(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else
        CBaseDelay_KeyValue(self, pkvd);
}

/* 16D600: CTriggerChangeTarget_Use */
void CTriggerChangeTarget_Use(CTriggerChangeTarget *self, void *pActivator, void *pCaller, int useType, float value)
{
    edict_t *pentTarget = g_engfuncs.pfnFindEntityByString(NULL, "targetname", STRING(self->pev->target));
    if (ENT_IS_NULL(pentTarget) || !pentTarget->pvPrivateData) return;
    CBaseEntity *pTarget = pentTarget->pvPrivateData;
    pTarget->pev->target = self->m_iszNewTarget;
    CBaseEntity *pMonster = V_CBaseEntity_MyMonsterPointer(pTarget);
    if (pMonster) pMonster->m_pGoalEnt = NULL;
}

/* ---- trigger_camera ---- */

/* 16D700: CTriggerCamera_Spawn */
void CTriggerCamera_Spawn(CTriggerCamera *self)
{
    self->pev->movetype = MOVETYPE_NOCLIP;
    self->pev->solid = SOLID_NOT;                       /* remove model & collisions */
    self->pev->renderamt = 0;                           /* the engine won't draw this model if this is set to 0 and blending is on */
    self->pev->rendermode = kRenderTransTexture;
    self->m_initialSpeed = self->pev->speed;
    if (self->m_acceleration == 0) self->m_acceleration = 500;
    if (self->m_deceleration == 0) self->m_deceleration = 500;
}

/* 16D780: CTriggerCamera_KeyValue */
void CTriggerCamera_KeyValue(CTriggerCamera *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "wait")) self->m_flWait = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "moveto")) self->m_sPath = g_engfuncs.pfnAllocString(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "acceleration")) self->m_acceleration = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "deceleration")) self->m_deceleration = atof(pkvd->szValue);
    else {
        CBaseDelay_KeyValue(self, pkvd);
        return;
    }
    pkvd->fHandled = TRUE;
}

/* CBasePlayer::EnableControl */
static inline void EnableControl(CBaseEntity *player, int fControl)
{
    if (g_bClientDllCall) return;
    if (fControl) player->pev->flags &= ~FL_FROZEN;
    else player->pev->flags |= FL_FROZEN;
}

/* 16D860: CTriggerCamera_Use */
void CTriggerCamera_Use(CTriggerCamera *self, CBaseEntity *pActivator, void *pCaller, int useType, float value)
{
    if (!ShouldToggle(useType, self->m_state)) return;
    self->m_state = !self->m_state;                     /* toggle state */
    if (self->m_state == 0) {
        self->m_flReturnTime = gpGlobals->time;
        if (V_CBaseEntity_IsPlayer(pActivator)) V_CBasePlayer_ResetMaxSpeed((CBasePlayer *)pActivator);
        return;
    }
    if (!pActivator || !V_CBaseEntity_IsPlayer(pActivator)) pActivator = Instance(g_engfuncs.pfnPEntityOfEntIndex(1));
    EHANDLE_Set(&self->m_hPlayer, pActivator);
    self->m_flReturnTime = (xreal)self->m_flWait + gpGlobals->time;
    self->pev->speed = self->m_initialSpeed;
    self->m_targetSpeed = self->m_initialSpeed;
    if (self->pev->spawnflags & SF_CAMERA_PLAYER_TARGET) self->m_hTarget = self->m_hPlayer;
    else EHANDLE_Set(&self->m_hTarget, V_CBaseEntity_GetNextTarget(self));
    if (!EHANDLE_IsValid(&self->m_hTarget)) return;     /* nothing to look at! */

    if (V_CBaseEntity_IsPlayer(pActivator)) g_engfuncs.pfnSetClientMaxspeed(ENT(pActivator->pev), 0.001f);
    if (self->pev->spawnflags & SF_CAMERA_PLAYER_TAKECONTROL) EnableControl(pActivator, FALSE);
    self->m_pentPath = self->m_sPath ? CBaseEntity_InstanceEdict(g_engfuncs.pfnFindEntityByString(NULL, "targetname", STRING(self->m_sPath))) : NULL;
    self->m_flStopTime = gpGlobals->time;
    if (self->m_pentPath) {
        if (self->m_pentPath->pev->speed != 0) self->m_targetSpeed = self->m_pentPath->pev->speed;
        self->m_flStopTime = (xreal)V_CBaseEntity_GetDelay(self->m_pentPath) + self->m_flStopTime;
    }
    /* copy over player information */
    if (self->pev->spawnflags & SF_CAMERA_PLAYER_POSITION) {
        vec3_t origin;
        for (int i = 0; i < 3; i++) origin[i] = (xreal)pActivator->pev->origin[i] + pActivator->pev->view_ofs[i];
        UTIL_SetOrigin(self->pev, origin);
        self->pev->angles[0] = -pActivator->pev->angles[0];
        self->pev->angles[1] = pActivator->pev->angles[1];
        self->pev->angles[2] = 0;
        VectorCopy(pActivator->pev->velocity, self->pev->velocity);
    } else
        VectorClear(self->pev->velocity);
    g_engfuncs.pfnSetView(ENT(pActivator->pev), ENT(self->pev));
    SET_MODEL(ENT(self->pev), STRING(pActivator->pev->model));
    /* follow the player down */
    self->m_pfnThink = CTriggerCamera_FollowTarget;
    self->pev->nextthink = gpGlobals->time;
    self->m_moveDistance = 0;
    CTriggerCamera_Move(self);
}

/* an angle difference in -180..180 */
static xreal WrapAngle(xreal angle)
{
    if (angle < -180) angle += 360;
    if (angle > 180) angle -= 360;
    return angle;
}

/* 16DBB0: CTriggerCamera_FollowTarget */
void CTriggerCamera_FollowTarget(CTriggerCamera *self)
{
    if (!EHANDLE_IsValid(&self->m_hPlayer)) return;
    if (!EHANDLE_IsValid(&self->m_hTarget) || self->m_flReturnTime < gpGlobals->time) {     /* the camera's time is over */
        CBaseEntity *player = EHANDLE_Get(&self->m_hPlayer);
        if (V_CBaseEntity_IsAlive(player)) {
            g_engfuncs.pfnSetView(ENT(player->pev), ENT(player->pev));
            EnableControl(player, TRUE);
            V_CBasePlayer_ResetMaxSpeed((CBasePlayer *)EHANDLE_Get(&self->m_hPlayer));
        }
        CBaseDelay_SUB_UseTargets(self, self, USE_TOGGLE, 0);
        VectorClear(self->pev->avelocity);
        self->m_state = 0;
        return;
    }
    vec3_t direction, vecGoal;
    const float *target = ((CBaseEntity *)EHANDLE_Get(&self->m_hTarget))->pev->origin;
    for (int i = 0; i < 3; i++) direction[i] = (xreal)target[i] - self->pev->origin[i];
    VectorAngles(direction, vecGoal);
    if (self->pev->angles[1] > 360) self->pev->angles[1] = (xreal)self->pev->angles[1] - 360;
    if (self->pev->angles[1] < 0) self->pev->angles[1] = (xreal)self->pev->angles[1] + 360;
    xreal dx = WrapAngle(-(xreal)vecGoal[0] - self->pev->angles[0]), dy = WrapAngle((xreal)vecGoal[1] - self->pev->angles[1]);
    self->pev->avelocity[0] = dx * gpGlobals->frametime * 40;
    self->pev->avelocity[1] = dy * gpGlobals->frametime * 40;
    if (!(self->pev->spawnflags & SF_CAMERA_PLAYER_TAKECONTROL)) {
        VectorScale(self->pev->velocity, 0.8f, self->pev->velocity);
        if (Length(self->pev->velocity) < 10.0) VectorCopy(g_vecZero, self->pev->velocity);
    }
    self->pev->nextthink = gpGlobals->time;
    CTriggerCamera_Move(self);
}

/* 16DF00: CTriggerCamera_Move */
void CTriggerCamera_Move(CTriggerCamera *self)
{
    if (!self->m_pentPath) return;      /* not moving on a path, return */
    /* subtract movement from the previous frame */
    self->m_moveDistance = self->m_moveDistance - (xreal)self->pev->speed * gpGlobals->frametime;
    /* have we moved enough to reach the target? */
    if (self->m_moveDistance <= 0) {
        /* fire the passtarget if there is one */
        if (self->m_pentPath->pev->message) {
            FireTargets(STRING(self->m_pentPath->pev->message), self, self, USE_TOGGLE, 0);
            if (self->m_pentPath->pev->spawnflags & SF_CORNER_FIREONCE) self->m_pentPath->pev->message = 0;
        }
        /* time to go to the next target */
        self->m_pentPath = V_CBaseEntity_GetNextTarget(self->m_pentPath);
        if (!self->m_pentPath)          /* set up next corner */
            VectorCopy(g_vecZero, self->pev->velocity);
        else {
            if (self->m_pentPath->pev->speed != 0) self->m_targetSpeed = self->m_pentPath->pev->speed;
            vec3_t delta, dir;
            for (int i = 0; i < 3; i++) delta[i] = (xreal)self->m_pentPath->pev->origin[i] - self->pev->origin[i];
            self->m_moveDistance = Length(delta);
            VectorCopy(Vector_Normalize(delta, dir), self->pev->movedir);
            self->m_flStopTime = (xreal)V_CBaseEntity_GetDelay(self->m_pentPath) + gpGlobals->time;
        }
    }
    if (self->m_flStopTime > gpGlobals->time) self->pev->speed = UTIL_Approach(0, self->pev->speed, (xreal)self->m_deceleration * gpGlobals->frametime);
    else self->pev->speed = UTIL_Approach(self->m_targetSpeed, self->pev->speed, (xreal)self->m_acceleration * gpGlobals->frametime);
    xreal fraction = (xreal)gpGlobals->frametime + gpGlobals->frametime;
    for (int i = 0; i < 3; i++)
        self->pev->velocity[i] = (xreal)self->pev->speed * self->pev->movedir[i] * fraction + (1 - fraction) * self->pev->velocity[i];
}

/* ---- env_rain, env_snow and env_randomweather, which switches them on and off (iuser2) ---- */

/* 16E170: CRandomWeather_Spawn */
void CRandomWeather_Spawn(CRandomWeather *self)
{
    self->pev->movetype = MOVETYPE_NONE;
    self->pev->solid = SOLID_NOT;
    self->pev->effects |= EF_NODRAW;
    self->m_flNextChange = (xreal)g_engfuncs.pfnRandomFloat(20, 25) + gpGlobals->time;
    self->m_pfnThink = CRandomWeather_ChangeThink;
    self->pev->nextthink = self->m_flNextChange;
}

/* UTIL_FindEntityByClassname */
static CBaseEntity *FindEntityByClassname(CBaseEntity *pStart, const char *name)
{
    edict_t *pent = g_engfuncs.pfnFindEntityByString(pStart ? ENT(pStart->pev) : NULL, "classname", name);
    return ENT_IS_NULL(pent) ? NULL : pent->pvPrivateData;
}

/* 16E1E0: CRandomWeather_ChangeThink */
void CRandomWeather_ChangeThink(CRandomWeather *self)
{
    static const char *const names[] = { "env_snow", "env_rain" };
    for (int i = 0; i < 2; i++)
        for (CBaseEntity *weather = FindEntityByClassname(NULL, names[i]); weather; weather = FindEntityByClassname(weather, names[i]))
            weather->pev->iuser2 = !weather->pev->iuser2;
    self->m_flNextChange = (xreal)g_engfuncs.pfnRandomFloat(20, 25) + gpGlobals->time;
    self->m_pfnThink = CRandomWeather_ChangeThink;
    self->pev->nextthink = self->m_flNextChange;
}

/* ---- the entities of the map: creation ---- */

/* GetClassPtr of the trigger classes, with their constructor */
static void *GetClassPtr_Trigger(entvars_t *pev, int size, void **vtbl)
{
    if (!pev) {
        edict_t *ed = g_engfuncs.pfnCreateEntity();
        if (ed) pev = VARS(ed);
    }
    edict_t *ed = ENT(pev);
    if (ed && ed->pvPrivateData) return ed->pvPrivateData;
    CBaseTrigger *trigger = g_engfuncs.pfnPvAllocEntPrivateData(ed, size);
    if (trigger) {
        trigger->vtbl = vtbl;
        trigger->m_x234 = 0;
        trigger->m_x238 = 0;
        trigger->m_x23C = 30;
    }
    trigger->pev = pev;
    return trigger;
}

/* 16E340: GetClassPtr_CFrictionModifier */
void *GetClassPtr_CFrictionModifier(entvars_t *pev) { return GetClassPtr(pev, 0x98, CFrictionModifier_vtbl); }

/* 16E390: GetClassPtr_CAutoTrigger */
void *GetClassPtr_CAutoTrigger(entvars_t *pev) { return GetClassPtr(pev, 0xA4, CAutoTrigger_vtbl); }

/* 16E3E0: GetClassPtr_CTriggerRelay */
void *GetClassPtr_CTriggerRelay(entvars_t *pev) { return GetClassPtr(pev, 0xA0, CTriggerRelay_vtbl); }

/* 16E430: GetClassPtr_CMultiManager */
void *GetClassPtr_CMultiManager(entvars_t *pev) { return GetClassPtr(pev, 0x1BC, CMultiManager_vtbl); }

/* 16E480: GetClassPtr_CRenderFxManager */
void *GetClassPtr_CRenderFxManager(entvars_t *pev) { return GetClassPtr(pev, 0x94, CRenderFxManager_vtbl); }

/* 16E4D0: GetClassPtr_CBaseTrigger */
void *GetClassPtr_CBaseTrigger(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CBaseTrigger_vtbl); }

/* 16E540: GetClassPtr_CTriggerHurt */
void *GetClassPtr_CTriggerHurt(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CTriggerHurt_vtbl); }

/* 16E5B0: GetClassPtr_CTriggerMonsterJump */
void *GetClassPtr_CTriggerMonsterJump(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CTriggerMonsterJump_vtbl); }

/* 16E620: GetClassPtr_CTriggerCDAudio */
void *GetClassPtr_CTriggerCDAudio(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CTriggerCDAudio_vtbl); }

/* 16E690: GetClassPtr_CTargetCDAudio */
void *GetClassPtr_CTargetCDAudio(entvars_t *pev) { return GetClassPtr(pev, 0x94, CTargetCDAudio_vtbl); }

/* 16E6E0: GetClassPtr_CTriggerMultiple */
void *GetClassPtr_CTriggerMultiple(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CTriggerMultiple_vtbl); }

/* 16E750: GetClassPtr_CTriggerOnce */
void *GetClassPtr_CTriggerOnce(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CTriggerOnce_vtbl); }

/* 16E7C0: GetClassPtr_CTriggerCounter */
void *GetClassPtr_CTriggerCounter(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CTriggerCounter_vtbl); }

/* 16E830: GetClassPtr_CTriggerVolume */
void *GetClassPtr_CTriggerVolume(entvars_t *pev) { return GetClassPtr(pev, 0x94, CTriggerVolume_vtbl); }

/* 16E880: GetClassPtr_CFireAndDie */
void *GetClassPtr_CFireAndDie(entvars_t *pev) { return GetClassPtr(pev, 0x9C, CFireAndDie_vtbl); }

/* 16E8D0: GetClassPtr_CChangeLevel */
void *GetClassPtr_CChangeLevel(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x288, CChangeLevel_vtbl); }

/* 16E940: GetClassPtr_CLadder */
void *GetClassPtr_CLadder(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CLadder_vtbl); }

/* 16E9B0: GetClassPtr_CTriggerPush */
void *GetClassPtr_CTriggerPush(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CTriggerPush_vtbl); }

/* 16EA20: GetClassPtr_CTriggerTeleport */
void *GetClassPtr_CTriggerTeleport(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CTriggerTeleport_vtbl); }

/* 16EA90: GetClassPtr_CBuyZone */
void *GetClassPtr_CBuyZone(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CBuyZone_vtbl); }

/* 16EB00: GetClassPtr_CBombTarget */
void *GetClassPtr_CBombTarget(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CBombTarget_vtbl); }

/* 16EB70: GetClassPtr_CHostageRescue */
void *GetClassPtr_CHostageRescue(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CHostageRescue_vtbl); }

/* 16EBE0: GetClassPtr_CEscapeZone */
void *GetClassPtr_CEscapeZone(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CEscapeZone_vtbl); }

/* 16EC50: GetClassPtr_CVIP_SafetyZone */
void *GetClassPtr_CVIP_SafetyZone(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CVIP_SafetyZone_vtbl); }

/* 16ECC0: GetClassPtr_CTriggerSave */
void *GetClassPtr_CTriggerSave(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CTriggerSave_vtbl); }

/* 16ED30: GetClassPtr_CTriggerEndSection */
void *GetClassPtr_CTriggerEndSection(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CTriggerEndSection_vtbl); }

/* 16EDA0: GetClassPtr_CTriggerGravity */
void *GetClassPtr_CTriggerGravity(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CTriggerGravity_vtbl); }

/* 16EE10: GetClassPtr_CTriggerChangeTarget */
void *GetClassPtr_CTriggerChangeTarget(entvars_t *pev) { return GetClassPtr(pev, 0xA0, CTriggerChangeTarget_vtbl); }

/* 16EE60: GetClassPtr_CTriggerCamera */
void *GetClassPtr_CTriggerCamera(entvars_t *pev) { return GetClassPtr(pev, 0xD8, CTriggerCamera_vtbl); }

/* 16EEB0: GetClassPtr_CWeather */
void *GetClassPtr_CWeather(entvars_t *pev) { return GetClassPtr_Trigger(pev, 0x240, CWeather_vtbl); }

/* 16EF20: GetClassPtr_CRandomWeather */
void *GetClassPtr_CRandomWeather(entvars_t *pev) { return GetClassPtr(pev, 0x98, CRandomWeather_vtbl); }

/* 16A460: func_friction */
void func_friction(entvars_t *pev) { GetClassPtr_CFrictionModifier(pev); }

/* 16A5F0: trigger_auto */
void trigger_auto(entvars_t *pev) { GetClassPtr_CAutoTrigger(pev); }

/* 16A7D0: trigger_relay */
void trigger_relay(entvars_t *pev) { GetClassPtr_CTriggerRelay(pev); }

/* 16A930: multi_manager */
void multi_manager(entvars_t *pev) { GetClassPtr_CMultiManager(pev); }

/* 16AE70: env_render */
void env_render(entvars_t *pev) { GetClassPtr_CRenderFxManager(pev); }

/* 16AF60: trigger */
void trigger(entvars_t *pev) { GetClassPtr_CBaseTrigger(pev); }

/* 16B0F0: trigger_hurt */
void trigger_hurt(entvars_t *pev) { GetClassPtr_CTriggerHurt(pev); }

/* 16B100: trigger_monsterjump */
void trigger_monsterjump(entvars_t *pev) { GetClassPtr_CTriggerMonsterJump(pev); }

/* 16B250: trigger_cdaudio */
void trigger_cdaudio(entvars_t *pev) { GetClassPtr_CTriggerCDAudio(pev); }

/* 16B3A0: target_cdaudio */
void target_cdaudio(entvars_t *pev) { GetClassPtr_CTargetCDAudio(pev); }

/* 16BAE0: trigger_multiple */
void trigger_multiple(entvars_t *pev) { GetClassPtr_CTriggerMultiple(pev); }

/* 16BB30: trigger_once */
void trigger_once(entvars_t *pev) { GetClassPtr_CTriggerOnce(pev); }

/* 16BEF0: trigger_counter */
void trigger_counter(entvars_t *pev) { GetClassPtr_CTriggerCounter(pev); }

/* 16BF30: trigger_transition */
void trigger_transition(entvars_t *pev) { GetClassPtr_CTriggerVolume(pev); }

/* 16BFB0: fireanddie */
void fireanddie(entvars_t *pev) { GetClassPtr_CFireAndDie(pev); }

/* 16C040: trigger_changelevel */
void trigger_changelevel(entvars_t *pev) { GetClassPtr_CChangeLevel(pev); }

/* 16C9B0: func_ladder */
void func_ladder(entvars_t *pev) { GetClassPtr_CLadder(pev); }

/* 16CAA0: trigger_push */
void trigger_push(entvars_t *pev) { GetClassPtr_CTriggerPush(pev); }

/* 16CE60: trigger_teleport */
void trigger_teleport(entvars_t *pev) { GetClassPtr_CTriggerTeleport(pev); }

/* 16CEA0: func_buyzone */
void func_buyzone(entvars_t *pev) { GetClassPtr_CBuyZone(pev); }

/* 16CF40: func_bomb_target */
void func_bomb_target(entvars_t *pev) { GetClassPtr_CBombTarget(pev); }

/* 16CFC0: func_hostage_rescue */
void func_hostage_rescue(entvars_t *pev) { GetClassPtr_CHostageRescue(pev); }

/* 16D040: func_escapezone */
void func_escapezone(entvars_t *pev) { GetClassPtr_CEscapeZone(pev); }

/* 16D1D0: func_vip_safetyzone */
void func_vip_safetyzone(entvars_t *pev) { GetClassPtr_CVIP_SafetyZone(pev); }

/* 16D290: trigger_autosave */
void trigger_autosave(entvars_t *pev) { GetClassPtr_CTriggerSave(pev); }

/* 16D340: trigger_endsection */
void trigger_endsection(entvars_t *pev) { GetClassPtr_CTriggerEndSection(pev); }

/* 16D4C0: trigger_gravity */
void trigger_gravity(entvars_t *pev) { GetClassPtr_CTriggerGravity(pev); }

/* 16D520: trigger_changetarget */
void trigger_changetarget(entvars_t *pev) { GetClassPtr_CTriggerChangeTarget(pev); }

/* 16D670: trigger_camera */
void trigger_camera(entvars_t *pev) { GetClassPtr_CTriggerCamera(pev); }

/* 16E150: env_rain (func_rain, func_snow and env_snow too) */
void env_rain(entvars_t *pev) { GetClassPtr_CWeather(pev); }

/* 16E160: env_randomweather */
void env_randomweather(entvars_t *pev) { GetClassPtr_CRandomWeather(pev); }

/* 16CE90: info_target (info_player_start, info_landmark, info_teleport_destination, info_hostage_rescue and info_bomb_target too) */
void info_target(entvars_t *pev) { GetClassPtr_CPointEntity(pev); }
