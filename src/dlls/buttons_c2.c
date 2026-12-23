/* buttons_c2.c - global states, multisources, buttons, momentary wheels and sparks (decompiled from default.xbe; ReGameDLL buttons.cpp) */
#include "basedll_c22.h"

#define SF_GLOBAL_SET 1                 /* set global state to initial state on spawn */
#define SF_MULTI_INIT 1
#define SF_BUTTON_DONTMOVE 1
#define SF_ROTBUTTON_NOTSOLID 1
#define SF_ROTBUTTON_BACKWARDS 2
#define SF_BUTTON_TOGGLE 32             /* button stays pushed until reactivated */
#define SF_BUTTON_SPARK_IF_OFF 64       /* button sparks in OFF state */
#define SF_BUTTON_TOUCH_ONLY 256        /* button only fires as a result of USE key */
#define SF_MOMENTARY_DOOR 1
#define SF_MOMENTARY_RETURN 16
#define SF_SPARK_TOGGLE 32
#define SF_SPARK_START_ON 64
#define SF_DOOR_ROTATE_Z 64
#define SF_DOOR_ROTATE_X 128
#define SF_BTARGET_USE 1
#define SF_BTARGET_ON 2
#define SVC_TEMPENTITY 23
#define TE_SPARKS 9
#define MS_MAX_TARGETS 32
enum { TS_AT_TOP, TS_AT_BOTTOM, TS_GOING_UP, TS_GOING_DOWN };
enum { BUTTON_NOTHING, BUTTON_ACTIVATE, BUTTON_RETURN };
#define FCAP_MASTER 0x80

GLOBAL(TYPEDESCRIPTION, CEnvGlobal_m_SaveData[3]);           /* 3803EC */
GLOBAL(TYPEDESCRIPTION, CMultiSource_m_SaveData[4]);         /* 380420 */
GLOBAL(TYPEDESCRIPTION, CBaseButton_m_SaveData[8]);          /* 380460 */
GLOBAL(TYPEDESCRIPTION, CMomentaryRotButton_m_SaveData[6]);  /* 3804E0 */
GLOBAL(TYPEDESCRIPTION, CEnvSpark_m_SaveData[1]);            /* 380540 */

long atol(const char *);
double sqrt(double);
int UTIL_IsMasterTriggered(string_t sMaster, void *pActivator);
void FireTargets(const char *targetName, void *pActivator, void *pCaller, int useType, float value);
void CBaseEntity_SUB_DoNothing(void *self);
void CBaseDelay_SUB_UseTargets(void *self, void *pActivator, int useType, float value);
void CBaseToggle_KeyValue(void *self, KeyValueData *pkvd);
void CBaseToggle_LinearMove(void *self, float destx, float desty, float destz, float flSpeed);
void CBaseToggle_AngularMove(void *self, float destx, float desty, float destz, float flSpeed);
void CBaseToggle_AxisDir(entvars_t *pev);
void PlayLockSounds(entvars_t *pev, locksound_t *pls, int flocked, int fbutton);
void *GetClassPtr_CEnvGlobal(entvars_t *pev);
void *GetClassPtr_CMultiSource(entvars_t *pev);
void *GetClassPtr_CBaseButton(entvars_t *pev);
void *GetClassPtr_CRotButton(entvars_t *pev);
void *GetClassPtr_CMomentaryRotButton(entvars_t *pev);
void *GetClassPtr_CEnvSpark(entvars_t *pev);
void *GetClassPtr_CButtonTarget(entvars_t *pev);

const char *ButtonSound(int sound);
void CMultiSource_Register(CMultiSource *self);
void CBaseButton_ButtonSpark(CBaseButton *self);
void CBaseButton_ButtonUse(CBaseButton *self, CBaseEntity *pActivator, void *pCaller, int useType, float value);
void CBaseButton_ButtonTouch(CBaseButton *self, CBaseEntity *pOther);
void CBaseButton_ButtonActivate(CBaseButton *self);
void CBaseButton_TriggerAndWait(CBaseButton *self);
void CBaseButton_ButtonReturn(CBaseButton *self);
void CBaseButton_ButtonBackHome(CBaseButton *self);
void CMomentaryRotButton_UpdateAllButtons(CMomentaryRotButton *self, float value, int start);
void CMomentaryRotButton_UpdateSelf(CMomentaryRotButton *self, float value);
void CMomentaryRotButton_UpdateSelfReturn(CMomentaryRotButton *self, float value);
void CMomentaryRotButton_UpdateTarget(CMomentaryRotButton *self, float value);
void CMomentaryRotButton_Off(CMomentaryRotButton *self);
void CMomentaryRotButton_Return(CMomentaryRotButton *self);
void CEnvSpark_SparkThink(CEnvSpark *self);
void CEnvSpark_SparkStart(CEnvSpark *self, void *pActivator, void *pCaller, int useType, float value);
void CEnvSpark_SparkStop(CEnvSpark *self, void *pActivator, void *pCaller, int useType, float value);

static const char *const pSparkSounds[] = { "buttons/spark1.wav", "buttons/spark2.wav", "buttons/spark3.wav", "buttons/spark4.wav", "buttons/spark5.wav", "buttons/spark6.wav" };
static void PrecacheSparks(void) { for (int i = 0; i < 6; i++) PRECACHE_SOUND(pSparkSounds[i]); }
static inline xreal fabs_(xreal x) { return x < 0 ? -x : x; }

/* 165A00: CMultiSource_ObjectCaps */
int CMultiSource_ObjectCaps(CBaseEntity *self) { return FCAP_MASTER; }

/* 165A10: CBaseButton_ObjectCaps (a button that can be shot cannot be used) */
int CBaseButton_ObjectCaps(CBaseButton *self) { return self->pev->takedamage ? 0 : FCAP_IMPULSE_USE; }

/* 165A40: CEnvGlobal_Save */
int CEnvGlobal_Save(CEnvGlobal *self, void *save)
{
    if (!CBaseEntity_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CEnvGlobal", self, CEnvGlobal_m_SaveData, 3);
}

/* 165AA0: CEnvGlobal_Restore */
int CEnvGlobal_Restore(CEnvGlobal *self, void *restore)
{
    if (!CBaseEntity_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CEnvGlobal", self, CEnvGlobal_m_SaveData, 3);
}

/* 165AD0: env_global */
void env_global(entvars_t *pev) { GetClassPtr_CEnvGlobal(pev); }

/* 165AE0: CEnvGlobal_KeyValue */
void CEnvGlobal_KeyValue(CEnvGlobal *self, KeyValueData *pkvd)
{
    pkvd->fHandled = TRUE;
    if (FStrEq(pkvd->szKeyName, "globalstate")) self->m_globalstate = g_engfuncs.pfnAllocString(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "triggermode")) self->m_triggermode = atol(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "initialstate")) self->m_initialstate = atol(pkvd->szValue);
    else pkvd->fHandled = FALSE;
}

/* 165B80: CEnvGlobal_Spawn */
void CEnvGlobal_Spawn(CEnvGlobal *self)
{
    if (!self->m_globalstate) {
        g_engfuncs.pfnRemoveEntity(ENT(self->pev));
        return;
    }
    if (self->pev->spawnflags & SF_GLOBAL_SET && !CGlobalState_Find(&gGlobalState, self->m_globalstate))
        CGlobalState_EntityAdd(&gGlobalState, self->m_globalstate, gpGlobals->mapname, self->m_initialstate);
}

/* 165BF0: CEnvGlobal_Use */
void CEnvGlobal_Use(CEnvGlobal *self, void *pActivator, void *pCaller, int useType, float value)
{
    globalentity_t *entity = CGlobalState_Find(&gGlobalState, self->m_globalstate);
    int oldState = entity ? entity->state : GLOBAL_OFF, newState;
    switch (self->m_triggermode) {
    case 0: newState = GLOBAL_OFF; break;
    case 1: newState = GLOBAL_ON; break;
    case 2: newState = GLOBAL_DEAD; break;
    default:                            /* toggle, unless it is dead */
        if (oldState == GLOBAL_ON) newState = GLOBAL_OFF;
        else if (oldState == GLOBAL_OFF) newState = GLOBAL_ON;
        else newState = oldState;
    }
    if (CGlobalState_Find(&gGlobalState, self->m_globalstate)) {
        entity = CGlobalState_Find(&gGlobalState, self->m_globalstate);
        if (entity) entity->state = newState;
    } else
        CGlobalState_EntityAdd(&gGlobalState, self->m_globalstate, gpGlobals->mapname, newState);
}

/* 165C90: CMultiSource_Save */
int CMultiSource_Save(CMultiSource *self, void *save)
{
    if (!CBaseEntity_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CMultiSource", self, CMultiSource_m_SaveData, 4);
}

/* 165CF0: CMultiSource_Restore */
int CMultiSource_Restore(CMultiSource *self, void *restore)
{
    if (!CBaseEntity_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CMultiSource", self, CMultiSource_m_SaveData, 4);
}

/* 165D20: multisource */
void multisource(entvars_t *pev) { GetClassPtr_CMultiSource(pev); }

/* keys that the level editor writes and nobody reads */
static int IsIgnoredKey(const char *key)
{
    return FStrEq(key, "style") || FStrEq(key, "height") || FStrEq(key, "killtarget") || FStrEq(key, "value1") || FStrEq(key, "value2") || FStrEq(key, "value3");
}

/* 165D30: CMultiSource_KeyValue */
void CMultiSource_KeyValue(CMultiSource *self, KeyValueData *pkvd)
{
    if (IsIgnoredKey(pkvd->szKeyName)) pkvd->fHandled = TRUE;
    else if (FStrEq(pkvd->szKeyName, "globalstate")) {
        self->m_globalstate = g_engfuncs.pfnAllocString(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else
        pkvd->fHandled = FALSE;
}

/* 165DF0: CMultiSource_Spawn */
void CMultiSource_Spawn(CMultiSource *self)
{
    /* set up think for later registration */
    self->pev->solid = SOLID_NOT;
    self->pev->movetype = MOVETYPE_NONE;
    self->pev->nextthink = gpGlobals->time + 0.1;
    self->pev->spawnflags |= SF_MULTI_INIT;     /* until it's initialized */
    self->m_pfnThink = CMultiSource_Register;
}

/* 165E30: CMultiSource_Use */
void CMultiSource_Use(CMultiSource *self, void *pActivator, CBaseEntity *pCaller, int useType, float value)
{
    /* find the entity in our list */
    int i = 0;
    while (i < self->m_iTotal)
        if (EHANDLE_Get(&self->m_rgEntities[i++]) == pCaller) break;
    /* if we didn't find it, report error and leave */
    if (i > self->m_iTotal) {
        g_engfuncs.pfnAlertMessage(at_console, "MultiSrc:Used by non member %s.\n", STRING(pCaller->pev->classname));
        return;
    }
    /* CONSIDER: a Use input to the multisource always toggles.  Could check useType for ON/OFF/TOGGLE */
    self->m_rgTriggered[i - 1] ^= 1;
    if (V_CBaseEntity_IsTriggered(self, pActivator)) {
        g_engfuncs.pfnAlertMessage(at_aiconsole, "Multisource %s enabled (%d inputs)\n", STRING(self->pev->targetname), self->m_iTotal);
        int targetUse = self->m_globalstate ? USE_ON : USE_TOGGLE;
        if (self->pev->target) FireTargets(STRING(self->pev->target), NULL, self, targetUse, 0);     /* SUB_UseTargets */
    }
}

/* 165F30: CMultiSource_IsTriggered */
int CMultiSource_IsTriggered(CMultiSource *self, void *pActivator)
{
    /* still initializing? */
    if (self->pev->spawnflags & SF_MULTI_INIT) return 0;
    /* is everything triggered? */
    int i = 0;
    while (i < self->m_iTotal && self->m_rgTriggered[i]) i++;
    if (i != self->m_iTotal) return 0;
    if (!self->m_globalstate) return 1;
    globalentity_t *entity = CGlobalState_Find(&gGlobalState, self->m_globalstate);
    return entity && entity->state == GLOBAL_ON;
}

/* 165FA0: CMultiSource_Register */
void CMultiSource_Register(CMultiSource *self)
{
    self->m_iTotal = 0;
    memset(self->m_rgEntities, 0, sizeof(self->m_rgEntities));
    self->m_pfnThink = CBaseEntity_SUB_DoNothing;

    /* search for all entities which target this multisource (pev->targetname) */
    edict_t *target = g_engfuncs.pfnFindEntityByString(NULL, "target", STRING(self->pev->targetname));
    while (!ENT_IS_NULL(target) && self->m_iTotal < MS_MAX_TARGETS) {
        if (target->pvPrivateData) EHANDLE_Set(&self->m_rgEntities[self->m_iTotal++], target->pvPrivateData);
        target = g_engfuncs.pfnFindEntityByString(target, "target", STRING(self->pev->targetname));
    }
    /* and the multi_managers that do */
    target = g_engfuncs.pfnFindEntityByString(NULL, "classname", "multi_manager");
    while (!ENT_IS_NULL(target) && self->m_iTotal < MS_MAX_TARGETS) {
        CBaseEntity *entity = target->pvPrivateData;
        if (entity && V_CBaseEntity_HasTarget(entity, self->pev->targetname)) EHANDLE_Set(&self->m_rgEntities[self->m_iTotal++], entity);
        target = g_engfuncs.pfnFindEntityByString(target, "classname", "multi_manager");
    }
    self->pev->spawnflags &= ~SF_MULTI_INIT;
}

/* 1660F0: CBaseButton_Save */
int CBaseButton_Save(CBaseButton *self, void *save)
{
    if (!CBaseToggle_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CBaseButton", self, CBaseButton_m_SaveData, 8);
}

/* 166120: CBaseButton_Restore */
int CBaseButton_Restore(CBaseButton *self, void *restore)
{
    if (!CBaseToggle_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CBaseButton", self, CBaseButton_m_SaveData, 8);
}

/* precache a sound of ButtonSound and return its string */
static string_t PrecacheButtonSound(int sound)
{
    const char *pszSound = ButtonSound(sound);
    PRECACHE_SOUND(pszSound);
    return g_engfuncs.pfnAllocString(pszSound);
}

/* 166170: CBaseButton_Precache */
void CBaseButton_Precache(CBaseButton *self)
{
    static const char *const locked[] = { "NA", "ND", "NF", "NFIRE", "NCHEM", "NRAD", "NCON", "NH", "NG" };
    static const char *const unlocked[] = { "EA", "ED", "EF", "EFIRE", "ECHEM", "ERAD", "ECON", "EH" };
    if (self->pev->spawnflags & SF_BUTTON_SPARK_IF_OFF) PrecacheSparks();
    /* get door button sounds, for doors which require buttons to open */
    if (self->m_bLockedSound) self->m_ls.sLockedSound = PrecacheButtonSound(self->m_bLockedSound);
    if (self->m_bUnlockedSound) self->m_ls.sUnlockedSound = PrecacheButtonSound(self->m_bUnlockedSound);
    /* get sentence group names, for doors which are directly 'touched' to open: access denied, security lockout, ... */
    int n = self->m_bLockedSentence;
    self->m_ls.sLockedSentence = n >= 1 && n <= 9 ? MAKE_STRING(locked[n - 1]) : 0;
    n = self->m_bUnlockedSentence;
    self->m_ls.sUnlockedSentence = n >= 1 && n <= 8 ? MAKE_STRING(unlocked[n - 1]) : 0;
}

/* 166410: CBaseButton_KeyValue (cache user-entity-field values until spawn is called) */
void CBaseButton_KeyValue(CBaseButton *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "changetarget")) self->m_strChangeTarget = g_engfuncs.pfnAllocString(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "locked_sound")) self->m_bLockedSound = (int)atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "locked_sentence")) self->m_bLockedSentence = (int)atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "unlocked_sound")) self->m_bUnlockedSound = (int)atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "unlocked_sentence")) self->m_bUnlockedSentence = (int)atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "sounds")) self->m_sounds = atol(pkvd->szValue);
    else {
        CBaseToggle_KeyValue(self, pkvd);
        return;
    }
    pkvd->fHandled = TRUE;
}

/* 166CA0: CBaseButton_ButtonResponseToTouch */
int CBaseButton_ButtonResponseToTouch(CBaseButton *self)
{
    /* ignore touches if button is moving, or pushed-in and waiting to auto-come-out */
    int state = self->m_toggle_state, toggle = self->pev->spawnflags & SF_BUTTON_TOGGLE;
    if (state == TS_GOING_UP || state == TS_GOING_DOWN || (state == TS_AT_TOP && !self->m_fStayPushed && !toggle)) return BUTTON_NOTHING;
    if (state != TS_AT_TOP) return BUTTON_ACTIVATE;
    return toggle && !self->m_fStayPushed ? BUTTON_RETURN : BUTTON_NOTHING;
}

/* 166570: CBaseButton_TakeDamage */
int CBaseButton_TakeDamage(CBaseButton *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType)
{
    int code = CBaseButton_ButtonResponseToTouch(self);
    if (code == BUTTON_NOTHING) return 0;
    /* temporarily disable the touch function, until movement is finished */
    self->m_pfnTouch = NULL;
    EHANDLE_Set(&self->m_hActivator, Instance(ENT(pevAttacker)));
    if (!EHANDLE_IsValid(&self->m_hActivator)) return 0;
    if (code == BUTTON_RETURN) {
        EMIT_SOUND(ENT(self->pev), CHAN_VOICE, STRING(self->pev->noise), 1, ATTN_NORM);
        /* toggle buttons fire when they get back to their "home" position */
        if (!(self->pev->spawnflags & SF_BUTTON_TOGGLE)) CBaseDelay_SUB_UseTargets(self, EHANDLE_Get(&self->m_hActivator), USE_TOGGLE, 0);
        CBaseButton_ButtonReturn(self);
    } else      /* BUTTON_ACTIVATE */
        CBaseButton_ButtonActivate(self);
    return 0;
}

/* 166690: func_button */
void func_button(entvars_t *pev) { GetClassPtr_CBaseButton(pev); }

/* 1666A0: CBaseButton_Spawn */
void CBaseButton_Spawn(CBaseButton *self)
{
    self->pev->noise = PrecacheButtonSound(self->m_sounds);
    V_CBaseEntity_Precache(self);
    if (self->pev->spawnflags & SF_BUTTON_SPARK_IF_OFF) {       /* this button should spark in OFF state */
        self->m_pfnThink = CBaseButton_ButtonSpark;
        self->pev->nextthink = gpGlobals->time + 0.5;           /* no hurry, make sure everything else spawns */
    }
    SetMovedir(self->pev);
    self->pev->movetype = MOVETYPE_PUSH;
    self->pev->solid = SOLID_BSP;
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));
    if (self->pev->speed == 0) self->pev->speed = 40;
    if (self->pev->health > 0) self->pev->takedamage = 1;
    if (self->m_flWait == 0) self->m_flWait = 1;
    if (self->m_flLip == 0) self->m_flLip = 4;

    self->m_toggle_state = TS_AT_BOTTOM;
    entvars_t *pev = self->pev;
    VectorCopy(pev->origin, self->m_vecPosition1);
    /* subtract 2 from size because the engine expands bboxes by 1 in all directions making the size too big */
    xreal distance = fabs_(((xreal)pev->size[2] - 2) * pev->movedir[2]) + fabs_(((xreal)pev->size[1] - 2) * pev->movedir[1]) +
                     fabs_(((xreal)pev->size[0] - 2) * pev->movedir[0]) - self->m_flLip;
    xreal length2 = 0;
    for (int i = 0; i < 3; i++) {
        self->m_vecPosition2[i] = distance * pev->movedir[i] + self->m_vecPosition1[i];
        xreal d = (xreal)self->m_vecPosition2[i] - self->m_vecPosition1[i];
        length2 += d * d;
    }
    /* is this a non-moving button? */
    if (sqrt(length2) < 1 || pev->spawnflags & SF_BUTTON_DONTMOVE) VectorCopy(self->m_vecPosition1, self->m_vecPosition2);
    self->m_fStayPushed = self->m_flWait == -1;
    self->m_fRotating = FALSE;
    /* if the button is flagged for USE button activation only, take away its touch function and add a use function */
    if (pev->spawnflags & SF_BUTTON_TOUCH_ONLY)
        self->m_pfnTouch = CBaseButton_ButtonTouch;
    else {
        self->m_pfnTouch = NULL;
        self->m_pfnUse = CBaseButton_ButtonUse;
    }
}

/* 166930: ButtonSound (button sound table: also used by CBaseDoor to get 'touched' door lock/unlock sounds) */
const char *ButtonSound(int sound)
{
    switch (sound) {
    case 0: return "common/null.wav";
    case 1: return "buttons/button1.wav";
    case 2: return "buttons/button2.wav";
    case 3: return "buttons/button3.wav";
    case 4: return "buttons/button4.wav";
    case 5: return "buttons/button5.wav";
    case 6: return "buttons/button6.wav";
    case 7: return "buttons/button7.wav";
    case 8: return "buttons/button8.wav";
    case 9: return "buttons/button9.wav";
    case 10: return "buttons/button10.wav";
    case 11: return "buttons/button11.wav";
    case 12: return "buttons/latchlocked1.wav";
    case 13: return "buttons/latchunlocked1.wav";
    case 14: return "buttons/lightswitch2.wav";
    /* next 6 slots reserved for any additional sliding button sounds we may add */
    case 21: return "buttons/lever1.wav";
    case 22: return "buttons/lever2.wav";
    case 23: return "buttons/lever3.wav";
    case 24: return "buttons/lever4.wav";
    case 25: return "buttons/lever5.wav";
    default: return "buttons/button9.wav";
    }
}

/* 166A20: DoSpark (makes flagged buttons spark when turned off) */
void DoSpark(entvars_t *pev, const float *location)
{
    vec3_t tmp;
    for (int i = 0; i < 3; i++) tmp[i] = (xreal)pev->size[i] * 0.5f + location[i];
    MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, tmp, NULL);      /* UTIL_Sparks */
    WRITE_BYTE(TE_SPARKS);
    for (int i = 0; i < 3; i++) WRITE_COORD(tmp[i]);
    MESSAGE_END();
    float flVolume = g_engfuncs.pfnRandomFloat(0.25f, 0.75f) * 0.4;     /* random volume range */
    int sound = (int)((xreal)g_engfuncs.pfnRandomFloat(0, 1) * 6);
    if (sound >= 0 && sound < 6) EMIT_SOUND(ENT(pev), CHAN_VOICE, pSparkSounds[sound], flVolume, ATTN_NORM);
}

/* 166BB0: CBaseButton_ButtonSpark */
void CBaseButton_ButtonSpark(CBaseButton *self)
{
    self->m_pfnThink = CBaseButton_ButtonSpark;
    self->pev->nextthink = g_engfuncs.pfnRandomFloat(0, 1.5f) + 0.1 + gpGlobals->time;      /* spark again at random interval */
    DoSpark(self->pev, self->pev->mins);
}

/* 166BF0: CBaseButton_ButtonUse (button's Use function) */
void CBaseButton_ButtonUse(CBaseButton *self, CBaseEntity *pActivator, void *pCaller, int useType, float value)
{
    /* ignore touches if button is moving, or pushed-in and waiting to auto-come-out */
    if (self->m_toggle_state == TS_GOING_UP || self->m_toggle_state == TS_GOING_DOWN) return;
    EHANDLE_Set(&self->m_hActivator, pActivator);
    if (self->m_toggle_state != TS_AT_TOP) {
        CBaseButton_ButtonActivate(self);
        return;
    }
    if (!self->m_fStayPushed && self->pev->spawnflags & SF_BUTTON_TOGGLE) {
        EMIT_SOUND(ENT(self->pev), CHAN_VOICE, STRING(self->pev->noise), 1, ATTN_NORM);
        CBaseButton_ButtonReturn(self);
    }
}

/* 166D00: CBaseButton_ButtonTouch (touching a button simply "activates" it) */
void CBaseButton_ButtonTouch(CBaseButton *self, CBaseEntity *pOther)
{
    /* ignore touches by anything but players */
    if (!FStrEq(STRING(pOther->pev->classname), "player")) return;
    EHANDLE_Set(&self->m_hActivator, pOther);
    int code = CBaseButton_ButtonResponseToTouch(self);
    if (code == BUTTON_NOTHING) return;
    if (!UTIL_IsMasterTriggered(self->m_sMaster, pOther)) {
        PlayLockSounds(self->pev, &self->m_ls, TRUE, TRUE);     /* play button locked sound */
        return;
    }
    self->m_pfnTouch = NULL;            /* temporarily disable the touch function, until movement is finished */
    if (code == BUTTON_RETURN) {
        EMIT_SOUND(ENT(self->pev), CHAN_VOICE, STRING(self->pev->noise), 1, ATTN_NORM);
        CBaseDelay_SUB_UseTargets(self, EHANDLE_Get(&self->m_hActivator), USE_TOGGLE, 0);
        CBaseButton_ButtonReturn(self);
    } else
        CBaseButton_ButtonActivate(self);
}

/* 166E10: CBaseButton_ButtonActivate (starts the button moving "in/up") */
void CBaseButton_ButtonActivate(CBaseButton *self)
{
    EMIT_SOUND(ENT(self->pev), CHAN_VOICE, STRING(self->pev->noise), 1, ATTN_NORM);
    if (!UTIL_IsMasterTriggered(self->m_sMaster, EHANDLE_Get(&self->m_hActivator))) {
        PlayLockSounds(self->pev, &self->m_ls, TRUE, TRUE);     /* button is locked, play locked sound */
        return;
    }
    PlayLockSounds(self->pev, &self->m_ls, FALSE, TRUE);        /* button is unlocked, play unlocked sound */
    self->m_toggle_state = TS_GOING_UP;
    self->m_pfnCallWhenMoveDone = CBaseButton_TriggerAndWait;
    const float *dest = self->m_fRotating ? self->m_vecAngle2 : self->m_vecPosition2;
    (self->m_fRotating ? CBaseToggle_AngularMove : CBaseToggle_LinearMove)(self, dest[0], dest[1], dest[2], self->pev->speed);
}

/* back to the state in which it waits for the next activation */
static void ResetTouch(CBaseButton *self)
{
    self->m_pfnTouch = self->pev->spawnflags & SF_BUTTON_TOUCH_ONLY ? CBaseButton_ButtonTouch : NULL;
}

/* 166F40: CBaseButton_TriggerAndWait (button has reached the "in/up" position.  Activate its "targets", and pause before "popping out") */
void CBaseButton_TriggerAndWait(CBaseButton *self)
{
    if (!UTIL_IsMasterTriggered(self->m_sMaster, EHANDLE_Get(&self->m_hActivator))) return;
    self->m_toggle_state = TS_AT_TOP;
    /* if button automatically comes back out, start it moving out; else re-instate touch method */
    if (self->m_fStayPushed || self->pev->spawnflags & SF_BUTTON_TOGGLE)
        ResetTouch(self);
    else {
        self->pev->nextthink = (xreal)self->pev->ltime + self->m_flWait;
        self->m_pfnThink = CBaseButton_ButtonReturn;
    }
    self->pev->frame = 1;               /* use alternate textures */
    CBaseDelay_SUB_UseTargets(self, EHANDLE_Get(&self->m_hActivator), USE_TOGGLE, 0);
}

/* 167010: CBaseButton_ButtonReturn (starts the button moving "out/down") */
void CBaseButton_ButtonReturn(CBaseButton *self)
{
    self->m_toggle_state = TS_GOING_DOWN;
    self->m_pfnCallWhenMoveDone = CBaseButton_ButtonBackHome;
    const float *dest = self->m_fRotating ? self->m_vecAngle1 : self->m_vecPosition1;
    (self->m_fRotating ? CBaseToggle_AngularMove : CBaseToggle_LinearMove)(self, dest[0], dest[1], dest[2], self->pev->speed);
    self->pev->frame = 0;               /* use normal textures */
}

/* 1670B0: CBaseButton_ButtonBackHome (button has returned to start state.  Quiesce it) */
void CBaseButton_ButtonBackHome(CBaseButton *self)
{
    self->m_toggle_state = TS_AT_BOTTOM;
    if (self->pev->spawnflags & SF_BUTTON_TOGGLE) CBaseDelay_SUB_UseTargets(self, EHANDLE_Get(&self->m_hActivator), USE_TOGGLE, 0);
    if (self->pev->target) {
        edict_t *pentTarget = NULL;
        while (1) {
            pentTarget = g_engfuncs.pfnFindEntityByString(pentTarget, "targetname", STRING(self->pev->target));
            if (ENT_IS_NULL(pentTarget)) break;
            if (!FStrEq(STRING(VARS(pentTarget)->classname), "multisource")) continue;
            CBaseEntity *pTarget = pentTarget->pvPrivateData;
            if (pTarget) V_CBaseEntity_Use(pTarget, EHANDLE_Get(&self->m_hActivator), self, USE_TOGGLE, 0);
        }
    }
    /* re-instate touch method, movement cycle is complete */
    ResetTouch(self);
    /* reset think for a sparking button */
    if (self->pev->spawnflags & SF_BUTTON_SPARK_IF_OFF) {
        self->m_pfnThink = CBaseButton_ButtonSpark;
        self->pev->nextthink = gpGlobals->time + 0.5;           /* no hurry */
    }
}

/* 1671F0: func_rot_button */
void func_rot_button(entvars_t *pev) { GetClassPtr_CRotButton(pev); }

/* 167200: CRotButton_Spawn */
void CRotButton_Spawn(CRotButton *self)
{
    /* noise for button */
    self->pev->noise = PrecacheButtonSound(self->m_sounds);
    /* set the axis of rotation */
    CBaseToggle_AxisDir(self->pev);
    /* check for clockwise rotation */
    if (self->pev->spawnflags & SF_ROTBUTTON_BACKWARDS) for (int i = 0; i < 3; i++) self->pev->movedir[i] = -self->pev->movedir[i];
    self->pev->movetype = MOVETYPE_PUSH;
    self->pev->solid = self->pev->spawnflags & SF_ROTBUTTON_NOTSOLID ? SOLID_NOT : SOLID_BSP;
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));
    if (self->pev->speed == 0) self->pev->speed = 40;
    if (self->m_flWait == 0) self->m_flWait = 1;
    if (self->pev->health > 0) self->pev->takedamage = 1;

    self->m_toggle_state = TS_AT_BOTTOM;
    VectorCopy(self->pev->angles, self->m_vecAngle1);
    for (int i = 0; i < 3; i++) self->m_vecAngle2[i] = (xreal)self->m_flMoveDistance * self->pev->movedir[i] + self->pev->angles[i];
    self->m_fStayPushed = self->m_flWait == -1;
    self->m_fRotating = TRUE;
    /* if the button is flagged for USE button activation only, take away its touch function and add a use function */
    if (self->pev->spawnflags & SF_BUTTON_TOUCH_ONLY)
        self->m_pfnTouch = CBaseButton_ButtonTouch;
    else {
        self->m_pfnTouch = NULL;
        self->m_pfnUse = CBaseButton_ButtonUse;
    }
}

/* 167410: CMomentaryRotButton_ObjectCaps */
int CMomentaryRotButton_ObjectCaps(CMomentaryRotButton *self) { return self->pev->spawnflags & SF_MOMENTARY_DOOR ? 0 : FCAP_CONTINUOUS_USE; }

/* 167430: CMomentaryRotButton_Save */
int CMomentaryRotButton_Save(CMomentaryRotButton *self, void *save)
{
    if (!CBaseToggle_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CMomentaryRotButton", self, CMomentaryRotButton_m_SaveData, 6);
}

/* 167460: CMomentaryRotButton_Restore */
int CMomentaryRotButton_Restore(CMomentaryRotButton *self, void *restore)
{
    if (!CBaseToggle_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CMomentaryRotButton", self, CMomentaryRotButton_m_SaveData, 6);
}

/* 1674B0: momentary_rot_button */
void momentary_rot_button(entvars_t *pev) { GetClassPtr_CMomentaryRotButton(pev); }

/* 1674C0: CMomentaryRotButton_Spawn */
void CMomentaryRotButton_Spawn(CMomentaryRotButton *self)
{
    CBaseToggle_AxisDir(self->pev);
    if (self->pev->speed == 0) self->pev->speed = 100;
    /* m_start and m_end: the angles at the two ends of the way */
    float *open = self->m_flMoveDistance < 0 ? self->m_start : self->m_end, *closed = self->m_flMoveDistance < 0 ? self->m_end : self->m_start;
    for (int i = 0; i < 3; i++) {
        open[i] = (xreal)self->m_flMoveDistance * self->pev->movedir[i] + self->pev->angles[i];
        closed[i] = self->pev->angles[i];
    }
    if (self->m_flMoveDistance < 0) {
        self->m_direction = 1;          /* this will toggle to -1 on the first use() */
        self->m_flMoveDistance = -self->m_flMoveDistance;
    } else
        self->m_direction = -1;         /* this will toggle to +1 on the first use() */
    self->pev->solid = self->pev->spawnflags & SF_MOMENTARY_DOOR ? SOLID_BSP : SOLID_NOT;
    self->pev->movetype = MOVETYPE_PUSH;
    SET_ORIGIN(ENT(self->pev), self->pev->origin);
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));
    self->pev->noise = PrecacheButtonSound(self->m_sounds);
    self->m_lastUsed = 0;
}

/* 1676B0: CMomentaryRotButton_KeyValue */
void CMomentaryRotButton_KeyValue(CMomentaryRotButton *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "returnspeed")) self->m_returnSpeed = atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "sounds")) self->m_sounds = atol(pkvd->szValue);
    else {
        CBaseToggle_KeyValue(self, pkvd);
        return;
    }
    pkvd->fHandled = TRUE;
}

/* 167730: CMomentaryRotButton_PlaySound */
void CMomentaryRotButton_PlaySound(CMomentaryRotButton *self) { EMIT_SOUND(ENT(self->pev), CHAN_VOICE, STRING(self->pev->noise), 1, ATTN_NORM); }

/* CBaseToggle::AxisDelta: the angle from angle2 to angle1 around the axis of the spawnflags */
static xreal AxisDelta(int flags, const float *angle1, const float *angle2)
{
    if (flags & SF_DOOR_ROTATE_Z) return (xreal)angle1[2] - angle2[2];
    if (flags & SF_DOOR_ROTATE_X) return (xreal)angle1[0] - angle2[0];
    return (xreal)angle1[1] - angle2[1];
}

/* 167770: CMomentaryRotButton_Use (the angle of rotation is stored in ideal_yaw: 0 at the start, 1 at the end) */
void CMomentaryRotButton_Use(CMomentaryRotButton *self, void *pActivator, void *pCaller, int useType, float value)
{
    self->pev->ideal_yaw = AxisDelta(self->pev->spawnflags, self->pev->angles, self->m_start) / self->m_flMoveDistance;
    CMomentaryRotButton_UpdateAllButtons(self, self->pev->ideal_yaw, 1);
    /* calculate destination angle and use it to predict value, this prevents sending target in wrong direction on retriggering */
    CMomentaryRotButton_UpdateTarget(self, self->pev->ideal_yaw);
}

/* 1677E0: CMomentaryRotButton_UpdateAllButtons */
void CMomentaryRotButton_UpdateAllButtons(CMomentaryRotButton *self, float value, int start)
{
    /* NOTE: there is no conceivable reason for a momentary button to be locked: update all rot buttons attached to the same target */
    edict_t *pentTarget = NULL;
    while (1) {
        pentTarget = g_engfuncs.pfnFindEntityByString(pentTarget, "target", STRING(self->pev->target));
        if (ENT_IS_NULL(pentTarget)) break;
        if (!FStrEq(STRING(VARS(pentTarget)->classname), "momentary_rot_button")) continue;
        CMomentaryRotButton *pEntity = pentTarget->pvPrivateData;
        if (!pEntity) continue;
        if (start) CMomentaryRotButton_UpdateSelf(pEntity, value);
        else CMomentaryRotButton_UpdateSelfReturn(pEntity, value);
    }
}

/* it has reached one end of its way */
static void StopAt(CMomentaryRotButton *self, const float *angles)
{
    VectorCopy(g_vecZero, self->pev->avelocity);
    VectorCopy(angles, self->pev->angles);
}

/* 167870: CMomentaryRotButton_UpdateSelf */
void CMomentaryRotButton_UpdateSelf(CMomentaryRotButton *self, float value)
{
    int fplaysound = FALSE;
    if (!self->m_lastUsed) {
        fplaysound = TRUE;
        self->m_direction = -self->m_direction;
    }
    self->m_lastUsed = 1;
    self->pev->nextthink = self->pev->ltime + 0.1;
    if (self->m_direction > 0 && value >= 1.0) {
        StopAt(self, self->m_end);
        return;
    }
    if (self->m_direction < 0 && value <= 0) {
        StopAt(self, self->m_start);
        return;
    }
    if (fplaysound) CMomentaryRotButton_PlaySound(self);
    /* HACKHACK -- if we're going slow, we'll get multiple player packets per frame, bump nexthink on each one to avoid stalling */
    if (self->pev->nextthink < self->pev->ltime) self->pev->nextthink = self->pev->ltime + 0.1;
    else self->pev->nextthink = self->pev->nextthink + 0.1;
    xreal speed = (xreal)self->m_direction * self->pev->speed;
    for (int i = 0; i < 3; i++) self->pev->avelocity[i] = speed * self->pev->movedir[i];
    self->m_pfnThink = CMomentaryRotButton_Off;
}

/* 1679D0: CMomentaryRotButton_UpdateTarget */
void CMomentaryRotButton_UpdateTarget(CMomentaryRotButton *self, float value)
{
    if (!self->pev->target) return;
    edict_t *pentTarget = NULL;
    while (1) {
        pentTarget = g_engfuncs.pfnFindEntityByString(pentTarget, "targetname", STRING(self->pev->target));
        if (ENT_IS_NULL(pentTarget)) break;
        CBaseEntity *pEntity = pentTarget->pvPrivateData;
        if (pEntity) V_CBaseEntity_Use(pEntity, self, self, USE_SET, value);
    }
}

/* 167A40: CMomentaryRotButton_Off */
void CMomentaryRotButton_Off(CMomentaryRotButton *self)
{
    VectorCopy(g_vecZero, self->pev->avelocity);
    self->m_lastUsed = 0;
    if (self->pev->spawnflags & SF_MOMENTARY_RETURN && self->m_returnSpeed > 0) {
        self->m_pfnThink = CMomentaryRotButton_Return;
        self->pev->nextthink = self->pev->ltime + 0.1;
        self->m_direction = -1;
    } else
        self->m_pfnThink = NULL;
}

/* 167AC0: CMomentaryRotButton_Return */
void CMomentaryRotButton_Return(CMomentaryRotButton *self)
{
    float value = AxisDelta(self->pev->spawnflags, self->pev->angles, self->m_start) / self->m_flMoveDistance;
    CMomentaryRotButton_UpdateAllButtons(self, value, 0);       /* this will end up calling UpdateSelfReturn() n times, but it still works right */
    if (value > 0) CMomentaryRotButton_UpdateTarget(self, value);
}

/* 167B30: CMomentaryRotButton_UpdateSelfReturn */
void CMomentaryRotButton_UpdateSelfReturn(CMomentaryRotButton *self, float value)
{
    if (value <= 0) {
        StopAt(self, self->m_start);
        self->pev->nextthink = -1;
        self->m_pfnThink = NULL;
    } else {
        for (int i = 0; i < 3; i++) self->pev->avelocity[i] = -(xreal)self->m_returnSpeed * self->pev->movedir[i];
        self->pev->nextthink = self->pev->ltime + 0.1;
    }
}

/* 167BF0: CEnvSpark_Save */
int CEnvSpark_Save(CEnvSpark *self, void *save)
{
    if (!CBaseEntity_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CEnvSpark", self, CEnvSpark_m_SaveData, 1);
}

/* 167C50: CEnvSpark_Restore */
int CEnvSpark_Restore(CEnvSpark *self, void *restore)
{
    if (!CBaseEntity_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CEnvSpark", self, CEnvSpark_m_SaveData, 1);
}

/* 167C80: env_spark (env_debris too) */
void env_spark(entvars_t *pev) { GetClassPtr_CEnvSpark(pev); }

/* 167C90: CEnvSpark_Spawn */
void CEnvSpark_Spawn(CEnvSpark *self)
{
    self->m_pfnThink = NULL;
    self->m_pfnUse = NULL;
    if (self->pev->spawnflags & SF_SPARK_TOGGLE) {          /* use for on/off */
        if (self->pev->spawnflags & SF_SPARK_START_ON) {
            self->m_pfnThink = CEnvSpark_SparkThink;        /* start sparking */
            self->m_pfnUse = CEnvSpark_SparkStop;           /* set up +USE to stop sparking */
        } else
            self->m_pfnUse = CEnvSpark_SparkStart;
    } else
        self->m_pfnThink = CEnvSpark_SparkThink;
    self->pev->nextthink = g_engfuncs.pfnRandomFloat(0, 1.5f) + 0.1 + gpGlobals->time;
    if (self->m_flDelay <= 0) self->m_flDelay = 1.5f;
    V_CBaseEntity_Precache(self);
}

/* 167D10: CEnvSpark_Precache */
void CEnvSpark_Precache(CEnvSpark *self) { PrecacheSparks(); }

/* 167DA0: CEnvSpark_KeyValue */
void CEnvSpark_KeyValue(CEnvSpark *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "MaxDelay")) {
        self->m_flDelay = atof(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else
        pkvd->fHandled = IsIgnoredKey(pkvd->szKeyName);
}

/* 167E60: CEnvSpark_SparkThink */
void CEnvSpark_SparkThink(CEnvSpark *self)
{
    self->pev->nextthink = (xreal)g_engfuncs.pfnRandomFloat(0, self->m_flDelay) + gpGlobals->time + 0.1;
    DoSpark(self->pev, self->pev->origin);
}

/* 167EA0: CEnvSpark_SparkStart */
void CEnvSpark_SparkStart(CEnvSpark *self, void *pActivator, void *pCaller, int useType, float value)
{
    self->m_pfnUse = CEnvSpark_SparkStop;
    self->m_pfnThink = CEnvSpark_SparkThink;
    self->pev->nextthink = g_engfuncs.pfnRandomFloat(0, self->m_flDelay) + 0.1 + gpGlobals->time;
}

/* 167EE0: CEnvSpark_SparkStop */
void CEnvSpark_SparkStop(CEnvSpark *self, void *pActivator, void *pCaller, int useType, float value)
{
    self->m_pfnUse = CEnvSpark_SparkStart;
    self->m_pfnThink = NULL;
}

/* 167F00: button_target */
void button_target(entvars_t *pev) { GetClassPtr_CButtonTarget(pev); }

/* 167F10: CButtonTarget_Spawn */
void CButtonTarget_Spawn(CBaseEntity *self)
{
    self->pev->movetype = MOVETYPE_PUSH;
    self->pev->solid = SOLID_BSP;
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));
    self->pev->takedamage = 1;
    if (self->pev->spawnflags & SF_BTARGET_ON) self->pev->frame = 1;
}

/* 167F80: CButtonTarget_Use */
void CButtonTarget_Use(CBaseEntity *self, void *pActivator, void *pCaller, int useType, float value)
{
    if (!ShouldToggle(useType, (int)self->pev->frame)) return;
    self->pev->frame = 1 - (xreal)self->pev->frame;
    if (self->pev->target) FireTargets(STRING(self->pev->target), pActivator, self, self->pev->frame ? USE_ON : USE_OFF, 0);     /* SUB_UseTargets */
}
