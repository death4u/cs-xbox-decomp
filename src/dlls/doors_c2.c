/* doors_c2.c - sliding, rotating and momentary doors (decompiled from default.xbe; ReGameDLL doors.cpp) */
#include "basedll_c22.h"

#define SF_DOOR_START_OPEN 1
#define SF_DOOR_ROTATE_BACKWARDS 2
#define SF_DOOR_PASSABLE 8
#define SF_DOOR_ONEWAY 16
#define SF_DOOR_NO_AUTO_RETURN 32
#define SF_DOOR_USE_ONLY 256
#define SF_DOOR_SILENT 0x80000000
enum { TS_AT_TOP, TS_AT_BOTTOM, TS_GOING_UP, TS_GOING_DOWN };
enum { EVENT_DOOR = 11 };                         /* CBotManager::OnEvent */
#define SND_STOP 0x20
#define DMG_CRUSH 1
#define DEAD_NO 0
GLOBAL(CBotManager *, TheBots);                   /* 552A8C */
double sqrt(double);

int UTIL_IsMasterTriggered(string_t sMaster, void *pActivator);
void FireTargets(const char *targetName, void *pActivator, void *pCaller, int useType, float value);
void CBaseDelay_SUB_UseTargets(void *self, void *pActivator, int useType, float value);
void CBaseToggle_KeyValue(void *self, KeyValueData *pkvd);
void CBaseToggle_LinearMove(void *self, float destx, float desty, float destz, float flSpeed);
void CBaseToggle_AngularMove(void *self, float destx, float desty, float destz, float flSpeed);
void CBaseToggle_AxisDir(entvars_t *pev);
int SENTENCEG_PlaySequentialSz(edict_t *entity, const char *szgroupname, float volume, float attenuation, int ipick, int freset, int flags, int pitch);
const char *ButtonSound(int sound);
void *GetClassPtr_CBaseDoor(entvars_t *pev);
void PlayLockSounds(entvars_t *pev, locksound_t *pls, int flocked, int fbutton);
int CBaseDoor_DoorActivate(CBaseDoor *self);
void CBaseDoor_DoorGoUp(CBaseDoor *self);
void CBaseDoor_DoorGoDown(CBaseDoor *self);
void CBaseDoor_DoorHitTop(CBaseDoor *self);
void CBaseDoor_DoorHitBottom(CBaseDoor *self);
void CBaseDoor_DoorTouch(CBaseDoor *self, CBaseEntity *pOther);
static const char *const doorMoveSounds[] = {
    "common/null.wav", "doors/doormove1.wav", "doors/doormove2.wav", "doors/doormove3.wav", "doors/doormove4.wav", "doors/doormove5.wav",
    "doors/doormove6.wav", "doors/doormove7.wav", "doors/doormove8.wav", "doors/doormove9.wav", "doors/doormove10.wav",
};
static const char *const doorStopSounds[] = {
    "common/null.wav", "doors/doorstop1.wav", "doors/doorstop2.wav", "doors/doorstop3.wav", "doors/doorstop4.wav", "doors/doorstop5.wav",
    "doors/doorstop6.wav", "doors/doorstop7.wav", "doors/doorstop8.wav",
};

/* precache one of the sounds (0 and unknown numbers: silence) and return it as a string */
static string_t DoorSound(const char *const *sounds, int number, int count)
{
    const char *name = number > 0 && number < count ? sounds[number] : sounds[0];
    if (name != sounds[0]) PRECACHE_SOUND(name);
    return g_engfuncs.pfnAllocString(name);
}

/* 134350: FClassnameIs_edict */
int FClassnameIs_edict(edict_t *pent, const char *name) { return FStrEq(STRING((pent ? VARS(pent) : (entvars_t *)NULL)->classname), name); }

GLOBAL(TYPEDESCRIPTION, CBaseDoor_m_SaveData[7]);

/* 1343C0: CBaseDoor_Save */
int CBaseDoor_Save(CBaseDoor *self, void *save)
{
    if (!CBaseMonster_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CBaseDoor", self, CBaseDoor_m_SaveData, 7);
}

/* 1343F0: CBaseDoor_Restore */
int CBaseDoor_Restore(CBaseDoor *self, void *restore)
{
    if (!CBaseToggle_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CBaseDoor", self, CBaseDoor_m_SaveData, 7);
}

/* 1343B0: CBaseDoor_ObjectCaps */
int CBaseDoor_ObjectCaps(CBaseDoor *self) { return self->pev->spawnflags & SF_DOOR_USE_ONLY ? 8 : 0; }     /* FCAP_IMPULSE_USE */

/* 134440: PlayLockSounds (doors and buttons: the sounds of a locked or unlocked door) */
void PlayLockSounds(entvars_t *pev, locksound_t *pls, int flocked, int fbutton)
{
    float flsoundwait = fbutton ? 0.5f : 3.0f;
    if (flocked) {
        int fplaysound = pls->sLockedSound && gpGlobals->time > pls->flwaitSound;
        int fplaysentence = pls->sLockedSentence && !pls->bEOFLocked && gpGlobals->time > pls->flwaitSentence;
        float fvol = fplaysound && fplaysentence ? 0.25f : 1.0f;
        if (fplaysound) {
            EMIT_SOUND(ENT(pev), CHAN_ITEM, STRING(pls->sLockedSound), fvol, ATTN_NORM);
            pls->flwaitSound = (xreal)flsoundwait + gpGlobals->time;
        }
        if (fplaysentence) {
            int iprev = pls->iLockedSentence;
            pls->iLockedSentence = SENTENCEG_PlaySequentialSz(ENT(pev), STRING(pls->sLockedSentence), 0.85f, ATTN_NORM, iprev, FALSE, 0, 100);
            pls->iUnlockedSentence = 0;
            pls->bEOFLocked = iprev == pls->iLockedSentence;    /* only one sentence left: stop */
            pls->flwaitSentence = gpGlobals->time + 6;
        }
    } else {
        int fplaysound = pls->sUnlockedSound && gpGlobals->time > pls->flwaitSound;
        int fplaysentence = pls->sUnlockedSentence && !pls->bEOFUnlocked && gpGlobals->time > pls->flwaitSentence;
        float fvol = fplaysound && fplaysentence ? 0.25f : 1.0f;
        if (fplaysound) {
            EMIT_SOUND(ENT(pev), CHAN_ITEM, STRING(pls->sUnlockedSound), fvol, ATTN_NORM);
            pls->flwaitSound = (xreal)flsoundwait + gpGlobals->time;
        }
        if (fplaysentence) {
            int iprev = pls->iUnlockedSentence;
            pls->iUnlockedSentence = SENTENCEG_PlaySequentialSz(ENT(pev), STRING(pls->sUnlockedSentence), 0.85f, ATTN_NORM, iprev, FALSE, 0, 100);
            pls->iLockedSentence = 0;
            pls->bEOFUnlocked = iprev == pls->iUnlockedSentence;
            pls->flwaitSentence = gpGlobals->time + 6;
        }
    }
}

/* 134670: CBaseDoor_KeyValue */
void CBaseDoor_KeyValue(CBaseDoor *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "skin")) self->pev->skin = (int)atof(pkvd->szValue);          /* contents */
    else if (FStrEq(pkvd->szKeyName, "movesnd")) self->m_bMoveSnd = (int)atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "stopsnd")) self->m_bStopSnd = (int)atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "healthvalue")) self->m_bHealthValue = (int)atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "locked_sound")) self->m_bLockedSound = (int)atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "locked_sentence")) self->m_bLockedSentence = (int)atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "unlocked_sound")) self->m_bUnlockedSound = (int)atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "unlocked_sentence")) self->m_bUnlockedSentence = (int)atof(pkvd->szValue);
    else if (FStrEq(pkvd->szKeyName, "WaveHeight")) self->pev->scale = (xreal)atof(pkvd->szValue) * (1.0 / 8.0);
    else {
        CBaseToggle_KeyValue(self, pkvd);
        return;
    }
    pkvd->fHandled = TRUE;
}

static inline xreal fabs_(xreal x) { return x < 0 ? -x : x; }

/* the closed and the open position of a sliding door: it moves by its size, less the lip */
static void SetSlidingPositions(CBaseToggle *self)
{
    entvars_t *pev = self->pev;
    VectorCopy(pev->origin, self->m_vecPosition1);
    xreal distance = fabs_(((xreal)pev->size[2] - 2) * pev->movedir[2]) + fabs_(((xreal)pev->size[1] - 2) * pev->movedir[1]) +
                     fabs_(((xreal)pev->size[0] - 2) * pev->movedir[0]) - self->m_flLip;
    for (int i = 0; i < 3; i++) self->m_vecPosition2[i] = distance * pev->movedir[i] + self->m_vecPosition1[i];
    if (pev->spawnflags & SF_DOOR_START_OPEN) {     /* swap pos1 and pos2, put the door at pos2 */
        SET_ORIGIN(ENT(pev), self->m_vecPosition2);
        VectorCopy(self->m_vecPosition1, self->m_vecPosition2);
        VectorCopy(self->pev->origin, self->m_vecPosition1);
    }
}

/* 134890: CBaseDoor_Spawn */
void CBaseDoor_Spawn(CBaseDoor *self)
{
    V_CBaseEntity_Precache(self);
    SetMovedir(self->pev);
    if (self->pev->skin == 0) {                     /* a normal door */
        self->pev->solid = self->pev->spawnflags & SF_DOOR_PASSABLE ? SOLID_NOT : SOLID_BSP;
    } else {                                        /* special contents (water) */
        self->pev->solid = SOLID_NOT;
        self->pev->spawnflags |= SF_DOOR_SILENT;
    }
    self->pev->movetype = MOVETYPE_PUSH;
    SET_ORIGIN(ENT(self->pev), self->pev->origin);
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));
    if (self->pev->speed == 0) self->pev->speed = 100;
    SetSlidingPositions((CBaseToggle *)self);
    self->m_toggle_state = TS_AT_BOTTOM;
    self->m_pfnTouch = self->pev->spawnflags & SF_DOOR_USE_ONLY ? NULL : CBaseDoor_DoorTouch;
    self->m_lastBlockedTimestamp = 0;
}

/* 134AA0: CBaseDoor_Restart */
void CBaseDoor_Restart(CBaseDoor *self)
{
    SetMovedir(self->pev);
    self->m_toggle_state = TS_AT_BOTTOM;
    CBaseDoor_DoorGoDown(self);
    self->m_pfnTouch = self->pev->spawnflags & SF_DOOR_USE_ONLY ? NULL : CBaseDoor_DoorTouch;
}

/* 134AE0: CBaseDoor_SetToggleState */
void CBaseDoor_SetToggleState(CBaseDoor *self, int state)
{
    SET_ORIGIN(ENT(self->pev), state == TS_AT_TOP ? self->m_vecPosition2 : self->m_vecPosition1);
}

/* 134B20: CBaseDoor_Precache */
void CBaseDoor_Precache(CBaseDoor *self)
{
    static const char *const locked[] = { "NA", "ND", "NF", "NFIRE", "NCHEM", "NRAD", "NCON", "NH", "NG" };
    static const char *const unlocked[] = { "EA", "ED", "EF", "EFIRE", "ECHEM", "ERAD", "ECON", "EH" };
    self->pev->noise1 = DoorSound(doorMoveSounds, self->m_bMoveSnd, 11);
    self->pev->noise2 = DoorSound(doorStopSounds, self->m_bStopSnd, 9);

    if (self->m_bLockedSound) {
        const char *name = ButtonSound(self->m_bLockedSound);
        PRECACHE_SOUND(name);
        self->m_ls.sLockedSound = g_engfuncs.pfnAllocString(name);
    }
    if (self->m_bUnlockedSound) {
        const char *name = ButtonSound(self->m_bUnlockedSound);
        PRECACHE_SOUND(name);
        self->m_ls.sUnlockedSound = g_engfuncs.pfnAllocString(name);
    }
    /* sentence groups: access denied, security lockout, ... */
    int n = self->m_bLockedSentence;
    self->m_ls.sLockedSentence = n >= 1 && n <= 9 ? g_engfuncs.pfnAllocString(locked[n - 1]) : 0;
    n = self->m_bUnlockedSentence;
    self->m_ls.sUnlockedSentence = n >= 1 && n <= 8 ? g_engfuncs.pfnAllocString(unlocked[n - 1]) : 0;
}

/* 135140: CBaseDoor_DoorTouch */
void CBaseDoor_DoorTouch(CBaseDoor *self, CBaseEntity *pOther)
{
    if (pOther->pev->deadflag != DEAD_NO) return;
    if (self->m_sMaster && !UTIL_IsMasterTriggered(self->m_sMaster, pOther)) PlayLockSounds(self->pev, &self->m_ls, TRUE, FALSE);
    /* a door with a name is opened by something else */
    if (self->pev->targetname) {
        PlayLockSounds(self->pev, &self->m_ls, TRUE, FALSE);
        return;
    }
    EHANDLE_Set(&self->m_hActivator, pOther);
    if (CBaseDoor_DoorActivate(self)) self->m_pfnTouch = NULL;      /* no more touches while it moves */
}

/* 1351E0: CBaseDoor_Use */
void CBaseDoor_Use(CBaseDoor *self, void *activator, void *caller, int useType, float value)
{
    EHANDLE_Set(&self->m_hActivator, activator);
    if (self->m_toggle_state == TS_AT_BOTTOM || (self->pev->spawnflags & SF_DOOR_NO_AUTO_RETURN && self->m_toggle_state == TS_AT_TOP))
        CBaseDoor_DoorActivate(self);
}

/* 135240: CBaseDoor_DoorActivate */
int CBaseDoor_DoorActivate(CBaseDoor *self)
{
    if (!UTIL_IsMasterTriggered(self->m_sMaster, EHANDLE_Get(&self->m_hActivator))) return FALSE;
    if (self->pev->spawnflags & SF_DOOR_NO_AUTO_RETURN && self->m_toggle_state == TS_AT_TOP) {
        CBaseDoor_DoorGoDown(self);
        return TRUE;
    }
    /* health doors: give the opener some */
    if (EHANDLE_IsValid(&self->m_hActivator) && V_CBaseEntity_IsPlayer(EHANDLE_Get(&self->m_hActivator)))
        V_CBaseEntity_TakeHealth(EHANDLE_Get(&self->m_hActivator), self->m_bHealthValue, 0);
    PlayLockSounds(self->pev, &self->m_ls, FALSE, FALSE);
    CBaseDoor_DoorGoUp(self);
    return TRUE;
}

/* the door starts to move */
static void MoveSound(CBaseDoor *self)
{
    EMIT_SOUND(ENT(self->pev), CHAN_STATIC, STRING(self->pev->noise1), 1, ATTN_NORM);
    V_CBotManager_OnEvent(TheBots, EVENT_DOOR, EHANDLE_Get(&self->m_hActivator), NULL);
}

/* the door has stopped */
static void StopSound(CBaseDoor *self)
{
    if (self->pev->spawnflags & SF_DOOR_SILENT) return;
    EMIT_SOUND_DYN(STRING(self->pev->noise1), ENT(self->pev), CHAN_STATIC, 0, 0, SND_STOP, 100);
    EMIT_SOUND(ENT(self->pev), CHAN_STATIC, STRING(self->pev->noise2), 1, ATTN_NORM);
}

/* the direction in which a rotating door opens: away from the activator */
static float RotationSign(entvars_t *pev, entvars_t *pevActivator)
{
    xreal x = pevActivator->origin[0], y = pevActivator->origin[1];
    xreal loX = (xreal)pev->mins[0] + pev->origin[0];
    float loY = (xreal)pev->mins[1] + pev->origin[1], hiX = (xreal)pev->maxs[0] + pev->origin[0], hiY = (xreal)pev->maxs[1] + pev->origin[1];
    float armX = x - pev->origin[0], armY = y - pev->origin[1];

    if (loX > x) {
        if (y < loY) return fabs_(armY) > fabs_(armX) ? (armY < 0 ? 1 : -1) : (armX > 0 ? 1 : -1);
        if (y > hiY) return fabs_(armY) > fabs_(armX) ? (armY < 0 ? 1 : -1) : (armX < 0 ? 1 : -1);
        return armY < 0 ? 1 : -1;
    }
    if (x > hiX) {
        if (y < loY) return fabs_(armY) > fabs_(armX) ? (armY > 0 ? 1 : -1) : (armX > 0 ? 1 : -1);
        if (y > hiY) return fabs_(armY) > fabs_(armX) ? (armY > 0 ? 1 : -1) : (armX < 0 ? 1 : -1);
        return armY > 0 ? 1 : -1;
    }
    if (y < loY) return armX > 0 ? 1 : -1;
    if (y > hiY) return armX < 0 ? 1 : -1;
    return 1;
}

/* 135330: CBaseDoor_DoorGoUp */
void CBaseDoor_DoorGoUp(CBaseDoor *self)
{
    int isReversing = self->m_toggle_state == TS_GOING_DOWN;
    if (!isReversing && !(self->pev->spawnflags & SF_DOOR_SILENT)) MoveSound(self);

    self->m_toggle_state = TS_GOING_UP;
    self->m_pfnCallWhenMoveDone = CBaseDoor_DoorHitTop;
    entvars_t *pev = self->pev;
    if (FStrEq(STRING(pev->classname), "func_door_rotating")) {
        float sign = 1;
        if (EHANDLE_IsValid(&self->m_hActivator)) {
            entvars_t *pevActivator = ((CBaseEntity *)EHANDLE_Get(&self->m_hActivator))->pev;
            if (!(pev->spawnflags & SF_DOOR_ONEWAY) && pev->movedir[1] != 0) {      /* y axis rotation: move away from the player */
                sign = RotationSign(pev, pevActivator);
                if (isReversing) sign = -sign;
            }
        }
        CBaseToggle_AngularMove(self, self->m_vecAngle2[0] * sign, self->m_vecAngle2[1] * sign, self->m_vecAngle2[2] * sign, pev->speed);
    } else
        CBaseToggle_LinearMove(self, self->m_vecPosition2[0], self->m_vecPosition2[1], self->m_vecPosition2[2], pev->speed);
}

/* 135650: CBaseDoor_DoorHitTop */
void CBaseDoor_DoorHitTop(CBaseDoor *self)
{
    StopSound(self);
    self->m_toggle_state = TS_AT_TOP;
    if (self->pev->spawnflags & SF_DOOR_NO_AUTO_RETURN) {       /* re-instate the touch */
        if (!(self->pev->spawnflags & SF_DOOR_USE_ONLY)) self->m_pfnTouch = CBaseDoor_DoorTouch;
    } else {                                                    /* close again after a while */
        self->pev->nextthink = (xreal)self->pev->ltime + self->m_flWait;
        self->m_pfnThink = CBaseDoor_DoorGoDown;
        if (self->m_flWait == -1) self->pev->nextthink = -1;
    }
    /* fire the close target (if any): the door started open and is closed now */
    if (self->pev->netname && self->pev->spawnflags & SF_DOOR_START_OPEN)
        FireTargets(STRING(self->pev->netname), EHANDLE_Get(&self->m_hActivator), self, USE_TOGGLE, 0);
    CBaseDelay_SUB_UseTargets(self, EHANDLE_Get(&self->m_hActivator), USE_TOGGLE, 0);
}

/* 1357A0: CBaseDoor_DoorGoDown */
void CBaseDoor_DoorGoDown(CBaseDoor *self)
{
    if (self->m_toggle_state != TS_GOING_UP && !(self->pev->spawnflags & SF_DOOR_SILENT)) MoveSound(self);
    self->m_toggle_state = TS_GOING_DOWN;
    self->m_pfnCallWhenMoveDone = CBaseDoor_DoorHitBottom;
    if (FStrEq(STRING(self->pev->classname), "func_door_rotating"))
        CBaseToggle_AngularMove(self, self->m_vecAngle1[0], self->m_vecAngle1[1], self->m_vecAngle1[2], self->pev->speed);
    else
        CBaseToggle_LinearMove(self, self->m_vecPosition1[0], self->m_vecPosition1[1], self->m_vecPosition1[2], self->pev->speed);
}

/* 1358C0: CBaseDoor_DoorHitBottom */
void CBaseDoor_DoorHitBottom(CBaseDoor *self)
{
    StopSound(self);
    self->m_toggle_state = TS_AT_BOTTOM;
    self->m_pfnTouch = self->pev->spawnflags & SF_DOOR_USE_ONLY ? NULL : CBaseDoor_DoorTouch;
    CBaseDelay_SUB_UseTargets(self, EHANDLE_Get(&self->m_hActivator), USE_TOGGLE, 0);
    if (self->pev->netname && !(self->pev->spawnflags & SF_DOOR_START_OPEN))
        FireTargets(STRING(self->pev->netname), EHANDLE_Get(&self->m_hActivator), self, USE_TOGGLE, 0);
}

static int VectorEqual(const float *a, const float *b) { return a[0] == b[0] && a[1] == b[1] && a[2] == b[2]; }

/* 1359D0: CBaseDoor_Blocked */
void CBaseDoor_Blocked(CBaseDoor *self, CBaseEntity *pOther)
{
    if (self->pev->dmg != 0) V_CBaseEntity_TakeDamage(pOther, self->pev, self->pev, self->pev->dmg, DMG_CRUSH);
    if ((xreal)gpGlobals->time - self->m_lastBlockedTimestamp < 0.25f) return;
    self->m_lastBlockedTimestamp = gpGlobals->time;

    /* a door with a negative wait would never come back if blocked: let it just squash the object to death */
    if (self->m_flWait >= 0) {
        if (self->m_toggle_state == TS_GOING_DOWN) CBaseDoor_DoorGoUp(self);
        else CBaseDoor_DoorGoDown(self);
    }

    /* block all door pieces with the same name here */
    if (!self->pev->targetname) return;
    edict_t *target = NULL;
    for (;;) {
        target = g_engfuncs.pfnFindEntityByString(target, "targetname", STRING(self->pev->targetname));
        if ((target ? VARS(target) : NULL) == self->pev) continue;
        if (ENT_IS_NULL(target)) return;
        if (!FClassnameIs_edict(target, "func_door") && !FClassnameIs_edict(target, "func_door_rotating")) continue;
        CBaseDoor *door = GetClassPtr_CBaseDoor(VARS(target));
        if (!(door->m_flWait >= 0)) continue;
        /* the same speed: align it (the original compares its avelocity with our velocity) */
        if (VectorEqual(self->pev->velocity, door->pev->velocity) && VectorEqual(self->pev->velocity, door->pev->avelocity)) {
            if (FClassnameIs_edict(target, "func_door")) {
                VectorCopy(self->pev->origin, door->pev->origin);
                VectorCopy(g_vecZero, door->pev->velocity);
            } else {
                VectorCopy(self->pev->angles, door->pev->angles);
                VectorCopy(g_vecZero, door->pev->avelocity);
            }
        }
        if (door->m_toggle_state == TS_GOING_DOWN) CBaseDoor_DoorGoUp(door);
        else CBaseDoor_DoorGoDown(door);
    }
}

/* --- func_door_rotating --- */

static void NegateMovedir(entvars_t *pev)
{
    for (int i = 0; i < 3; i++) pev->movedir[i] *= -1;
}

/* start open; m_vecAngle1 was meant to get the open angles, but the original (like HLSDK) copies the closed ones back */
static void SwapAngles(CBaseDoor *self)
{
    VectorCopy(self->m_vecAngle2, self->pev->angles);
    VectorCopy(self->m_vecAngle1, self->m_vecAngle2);
    NegateMovedir(self->pev);
}

/* 135C10: CRotDoor_Restart */
void CRotDoor_Restart(CBaseDoor *self)
{
    CBaseToggle_AxisDir(self->pev);
    if (self->pev->spawnflags & SF_DOOR_ROTATE_BACKWARDS) NegateMovedir(self->pev);
    if (self->pev->speed == 0) self->pev->speed = 100;
    if (self->pev->spawnflags & SF_DOOR_START_OPEN) SwapAngles(self);
    self->m_toggle_state = TS_AT_BOTTOM;
    CBaseDoor_DoorGoDown(self);
}

/* 135D60: CRotDoor_Spawn */
void CRotDoor_Spawn(CBaseDoor *self)
{
    V_CBaseEntity_Precache(self);
    CBaseToggle_AxisDir(self->pev);
    if (self->pev->spawnflags & SF_DOOR_ROTATE_BACKWARDS) NegateMovedir(self->pev);
    VectorCopy(self->pev->angles, self->m_vecAngle1);
    for (int i = 0; i < 3; i++) self->m_vecAngle2[i] = (xreal)self->m_flMoveDistance * self->pev->movedir[i] + self->pev->angles[i];
    self->pev->solid = self->pev->spawnflags & SF_DOOR_PASSABLE ? SOLID_NOT : SOLID_BSP;
    self->pev->movetype = MOVETYPE_PUSH;
    SET_ORIGIN(ENT(self->pev), self->pev->origin);
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));
    if (self->pev->speed == 0) self->pev->speed = 100;
    if (self->pev->spawnflags & SF_DOOR_START_OPEN) SwapAngles(self);
    self->m_toggle_state = TS_AT_BOTTOM;
    self->m_pfnTouch = self->pev->spawnflags & SF_DOOR_USE_ONLY ? NULL : CBaseDoor_DoorTouch;
}

/* 135FA0: CRotDoor_SetToggleState */
void CRotDoor_SetToggleState(CBaseDoor *self, int state)
{
    VectorCopy(state == TS_AT_TOP ? self->m_vecAngle2 : self->m_vecAngle1, self->pev->angles);
    SET_ORIGIN(ENT(self->pev), self->pev->origin);
}

/* --- momentary_door: follows a momentary_rot_button --- */
GLOBAL(TYPEDESCRIPTION, CMomentaryDoor_m_SaveData[1]);

/* 136020: CMomentaryDoor_Save */
int CMomentaryDoor_Save(CMomentaryDoor *self, void *save)
{
    if (!CBaseMonster_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CMomentaryDoor", self, CMomentaryDoor_m_SaveData, 1);
}

/* 136050: CMomentaryDoor_Restore */
int CMomentaryDoor_Restore(CMomentaryDoor *self, void *restore)
{
    if (!CBaseToggle_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CMomentaryDoor", self, CMomentaryDoor_m_SaveData, 1);
}

/* 1360A0: CMomentaryDoor_Spawn */
void CMomentaryDoor_Spawn(CMomentaryDoor *self)
{
    SetMovedir(self->pev);
    self->pev->solid = SOLID_BSP;
    self->pev->movetype = MOVETYPE_PUSH;
    SET_ORIGIN(ENT(self->pev), self->pev->origin);
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));
    if (self->pev->speed == 0) self->pev->speed = 100;
    if (self->pev->dmg == 0) self->pev->dmg = 2;
    SetSlidingPositions((CBaseToggle *)self);
    self->m_pfnTouch = NULL;
    V_CBaseEntity_Precache(self);
}

/* 136270: CMomentaryDoor_Precache */
void CMomentaryDoor_Precache(CMomentaryDoor *self) { self->pev->noise1 = DoorSound(doorMoveSounds, self->m_bMoveSnd, 9); }

/* 136460: CMomentaryDoor_KeyValue */
void CMomentaryDoor_KeyValue(CMomentaryDoor *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "movesnd")) self->m_bMoveSnd = (int)atof(pkvd->szValue);
    else if (!FStrEq(pkvd->szKeyName, "stopsnd") && !FStrEq(pkvd->szKeyName, "healthvalue")) {
        CBaseToggle_KeyValue(self, pkvd);
        return;
    }
    pkvd->fHandled = TRUE;
}

/* 1364E0: CMomentaryDoor_Use (value: how far it shall open, 0..1) */
void CMomentaryDoor_Use(CMomentaryDoor *self, void *activator, void *caller, int useType, float value)
{
    if (useType != USE_SET) return;
    if (value > 1.0) value = 1;
    vec3_t move;
    for (int i = 0; i < 3; i++) move[i] = FloatStore(((xreal)self->m_vecPosition2[i] - self->m_vecPosition1[i]) * value) + (xreal)self->m_vecPosition1[i];
    xreal d[3];
    for (int i = 0; i < 3; i++) d[i] = (xreal)move[i] - self->pev->origin[i];
    float speed = sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) * (xreal)10;
    if (speed == 0) return;
    /* only play the sound when it was at rest */
    if (self->pev->nextthink < self->pev->ltime || self->pev->nextthink == 0) EMIT_SOUND(ENT(self->pev), CHAN_STATIC, STRING(self->pev->noise1), 1, ATTN_NORM);
    CBaseToggle_LinearMove(self, move[0], move[1], move[2], speed);
}

/* entity factories and GetClassPtr<T> */
GLOBAL(void *, CBaseDoor_vtbl[]);
GLOBAL(void *, CRotDoor_vtbl[]);
GLOBAL(void *, CMomentaryDoor_vtbl[]);

/* 136650: GetClassPtr_CBaseDoor */
void *GetClassPtr_CBaseDoor(entvars_t *pev) { return GetClassPtr(pev, 0x160, CBaseDoor_vtbl); }

/* 134880: func_door (also func_water) */
void func_door(entvars_t *pev) { GetClassPtr_CBaseDoor(pev); }

/* 1366A0: GetClassPtr_CRotDoor */
void *GetClassPtr_CRotDoor(entvars_t *pev) { return GetClassPtr(pev, 0x160, CRotDoor_vtbl); }

/* 135C00: func_door_rotating */
void func_door_rotating(entvars_t *pev) { GetClassPtr_CRotDoor(pev); }

/* 1366F0: GetClassPtr_CMomentaryDoor */
void *GetClassPtr_CMomentaryDoor(entvars_t *pev) { return GetClassPtr(pev, 0x134, CMomentaryDoor_vtbl); }

/* 136010: momentary_door */
void momentary_door(entvars_t *pev) { GetClassPtr_CMomentaryDoor(pev); }
