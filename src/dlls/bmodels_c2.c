/* bmodels_c2.c - spinning, sliding and disappearing walls (decompiled from default.xbe; ReGameDLL bmodels.cpp; the rest of the pendulum is at 160030) */
#include "gamerules_c2.h"

GLOBAL(TYPEDESCRIPTION, CFuncRotating_m_SaveData[5]);   /* 37FCE8 */
GLOBAL(TYPEDESCRIPTION, CPendulum_m_SaveData[8]);       /* 37FD38 */
enum { FL_WORLDBRUSH = 1 << 25, FL_CONVEYOR = 4, FL_MONSTERCLIP = 1 << 23, CONTENTS_EMPTY = -1, DMG_CRUSH_ = 1, FANPITCHMIN = 30, FANPITCHMAX = 100 };
enum { SF_WALL_START_OFF = 1, SF_CONVEYOR_VISUAL = 1, SF_CONVEYOR_NOTSOLID = 2, SF_BRUSH_ROTATE_INSTANT = 1, SF_BRUSH_ROTATE_BACKWARDS = 2, SF_BRUSH_ROTATE_Z_AXIS = 4, SF_BRUSH_ROTATE_X_AXIS = 8, SF_BRUSH_ACCDCC = 16,
    SF_BRUSH_HURT = 32, SF_ROTATING_NOT_SOLID = 64, SF_BRUSH_ROTATE_SMALLRADIUS = 128, SF_BRUSH_ROTATE_MEDIUMRADIUS = 256, SF_BRUSH_ROTATE_LARGERADIUS = 512, SF_PENDULUM_SWING = 2, SF_PENDULUM_PASSABLE = 8,
    SF_PENDULUM_AUTO_RETURN = 16, SF_DOOR_ROTATE_Z = 64, SF_DOOR_ROTATE_X = 128 };
enum { SND_STOP = 1 << 5, SND_CHANGE_VOL = 1 << 6, SND_CHANGE_PITCH = 1 << 7 };
CBaseEntity *GetClassPtr_CFuncWall(entvars_t *pev);
CBaseEntity *GetClassPtr_CFuncWallToggle(entvars_t *pev);
CBaseEntity *GetClassPtr_CFuncConveyor(entvars_t *pev);
CBaseEntity *GetClassPtr_CFuncIllusionary(entvars_t *pev);
CBaseEntity *GetClassPtr_CFuncMonsterClip(entvars_t *pev);
CFuncRotating *GetClassPtr_CFuncRotating(entvars_t *pev);
CPendulum *GetClassPtr_CPendulum(entvars_t *pev);
void CBaseEntity_SUB_CallUseToggle(CBaseEntity *self);
void CFuncWallToggle_TurnOff(CBaseEntity *self);
void CFuncWallToggle_TurnOn(CBaseEntity *self);
void CFuncConveyor_UpdateSpeed(CBaseEntity *self, float speed);
void CFuncRotating_HurtTouch(CFuncRotating *self, CBaseEntity *pOther);
void CFuncRotating_RotatingUse(CFuncRotating *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value);
void CFuncRotating_SpinUp(CFuncRotating *self);
void CFuncRotating_SpinDown(CFuncRotating *self);
void CFuncRotating_Rotate(CFuncRotating *self);
void CPendulum_PendulumUse(CPendulum *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value);
void CPendulum_Stop(CPendulum *self);
void CPendulum_Swing(CPendulum *self);
void CPendulum_RopeTouch(CPendulum *self, CBaseEntity *pOther);

static inline xreal fabs_(xreal x) { return x < 0 ? -x : x; }
static BOOL IsZero(const float *v) { return v[0] == g_vecZero[0] && v[1] == g_vecZero[1] && v[2] == g_vecZero[2]; }
static void SetModel(entvars_t *pev) { if (!g_fClientSide) g_engfuncs.pfnSetModel(ENT(pev), STRING(pev->model)); }
static void SetOrigin(entvars_t *pev) { if (!g_fClientSide) g_engfuncs.pfnSetOrigin(ENT(pev), pev->origin); }
static BOOL ShouldToggle(int useType, BOOL currentState)
{
    return !((currentState && useType == USE_ON) || (!currentState && useType == USE_OFF));
}

/* 15E9D0: VecBModelOrigin (calculates origin of a bmodel from absmin/size because all bmodel origins are 0 0 0) */
float *VecBModelOrigin(entvars_t *pev, float *result)
{
    float x = (xreal)pev->size[0] * 0.5f, y = (xreal)pev->size[1] * 0.5f;
    result[2] = (xreal)pev->size[2] * 0.5f + pev->absmin[2];
    result[1] = (xreal)y + pev->absmin[1];
    result[0] = (xreal)x + pev->absmin[0];
    return result;
}

/* 15EA30: func_wall */
void func_wall(entvars_t *pev) { GetClassPtr_CFuncWall(pev); }

/* 15EA40: CFuncWall_Spawn (this is just a solid wall if not inhibited) */
void CFuncWall_Spawn(CBaseEntity *self)
{
    entvars_t *pev = self->pev;
    SetVec(pev->angles, g_vecZero);
    pev->movetype = MOVETYPE_PUSH;   /* so it doesn't get pushed by anything */
    pev->solid = SOLID_BSP;
    SetModel(pev);
    pev->flags |= FL_WORLDBRUSH;     /* if it can't move/go away, it's really part of the world */
}

/* 15EAC0: CFuncWall_Use */
void CFuncWall_Use(CBaseEntity *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value)
{
    if (ShouldToggle(useType, (int)self->pev->frame)) self->pev->frame = 1 - (xreal)self->pev->frame;
}

/* 15EB10: func_wall_toggle */
void func_wall_toggle(entvars_t *pev) { GetClassPtr_CFuncWallToggle(pev); }

/* 15EB20: CFuncWallToggle_Spawn */
void CFuncWallToggle_Spawn(CBaseEntity *self)
{
    CFuncWall_Spawn(self);
    if (self->pev->spawnflags & SF_WALL_START_OFF) CFuncWallToggle_TurnOff(self);
}

/* 15EB70: CFuncWallToggle_TurnOff */
void CFuncWallToggle_TurnOff(CBaseEntity *self)
{
    self->pev->solid = SOLID_NOT;
    self->pev->effects |= EF_NODRAW;
    SetOrigin(self->pev);
}

/* 15EBB0: CFuncWallToggle_TurnOn */
void CFuncWallToggle_TurnOn(CBaseEntity *self)
{
    self->pev->solid = SOLID_BSP;
    self->pev->effects &= ~EF_NODRAW;
    SetOrigin(self->pev);
}

/* 15EBF0: CFuncWallToggle_Use */
void CFuncWallToggle_Use(CBaseEntity *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value)
{
    BOOL status = self->pev->solid != SOLID_NOT;   /* IsOn */
    if (!ShouldToggle(useType, status)) return;
    if (status) CFuncWallToggle_TurnOff(self);
    else CFuncWallToggle_TurnOn(self);
}

/* 15EC40: func_conveyor */
void func_conveyor(entvars_t *pev) { GetClassPtr_CFuncConveyor(pev); }

/* 15EC50: CFuncConveyor_Spawn */
void CFuncConveyor_Spawn(CBaseEntity *self)
{
    entvars_t *pev = self->pev;
    SetMovedir(pev);
    CFuncWall_Spawn(self);
    if (!(pev->spawnflags & SF_CONVEYOR_VISUAL)) pev->flags |= FL_CONVEYOR;
    /* HACKHACK - This is to allow for some special effects */
    if (pev->spawnflags & SF_CONVEYOR_NOTSOLID) {
        pev->solid = SOLID_NOT;
        pev->skin = 0;   /* don't want the engine thinking we've got special contents on this brush */
    }
    if (pev->speed == 0) pev->speed = 100;
    CFuncConveyor_UpdateSpeed(self, pev->speed);
}

/* 15ECD0: CFuncConveyor_UpdateSpeed (HACKHACK -- This is ugly, but encode the speed in the rendercolor to avoid adding more data to the network stream) */
void CFuncConveyor_UpdateSpeed(CBaseEntity *self, float speed)
{
    int speedCode = fabs_(speed) * 16.0;   /* encode it as an integer with 4 fractional bits */
    self->pev->rendercolor[0] = speed < 0 ? 1 : 0;
    self->pev->rendercolor[1] = speedCode >> 8;
    self->pev->rendercolor[2] = speedCode & 0xFF;
}

/* 15ED40: CFuncConveyor_Use */
void CFuncConveyor_Use(CBaseEntity *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value)
{
    self->pev->speed = -self->pev->speed;
    CFuncConveyor_UpdateSpeed(self, self->pev->speed);
}

/* 15ED70: func_illusionary */
void func_illusionary(entvars_t *pev) { GetClassPtr_CFuncIllusionary(pev); }

/* 15ED80: CFuncIllusionary_KeyValue */
void CFuncIllusionary_KeyValue(CBaseEntity *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "skin")) {   /* skin is used for content type */
        self->pev->skin = atof(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else
        CBaseToggle_KeyValue((CBaseToggle *)self, pkvd);
}

/* 15EDE0: CFuncIllusionary_Spawn (a simple entity that looks solid but lets you walk through it) */
void CFuncIllusionary_Spawn(CBaseEntity *self)
{
    entvars_t *pev = self->pev;
    SetVec(pev->angles, g_vecZero);
    pev->movetype = MOVETYPE_NONE;
    pev->solid = SOLID_NOT;   /* always solid_not */
    SetModel(pev);
}

/* 15EE40: func_monsterclip */
void func_monsterclip(entvars_t *pev) { GetClassPtr_CFuncMonsterClip(pev); }

/* 15EE50: CFuncMonsterClip_Spawn (monster only clip brush.  This brush will be solid for any entity who has the FL_MONSTERCLIP flag set in pev->flags) */
void CFuncMonsterClip_Spawn(CBaseEntity *self)
{
    CFuncWall_Spawn(self);
    if (g_engfuncs.pfnCVarGetFloat("showtriggers") == 0) self->pev->effects = EF_NODRAW;
    self->pev->flags |= FL_MONSTERCLIP;
}

static int SaveBase(void *selfp, CSave *save)
{
    CBaseEntity *self = selfp;
    return CSave_WriteFields(save, "ENTVARS", self->pev, gEntvarsDescription, 87) && CSave_WriteFields(save, "BASE", self, CBaseEntity_m_SaveData, 5);
}

/* 15EEA0: CFuncRotating_Save */
int CFuncRotating_Save(CFuncRotating *self, CSave *save) { return SaveBase(self, save) ? CSave_WriteFields(save, "CFuncRotating", self, CFuncRotating_m_SaveData, 5) : FALSE; }

/* 15EF00: CFuncRotating_Restore */
int CFuncRotating_Restore(CFuncRotating *self, CRestore *restore)
{
    return CBaseEntity_Restore(self, restore) ? CRestore_ReadFields(restore, "CFuncRotating", self, CFuncRotating_m_SaveData, 5) : FALSE;
}

/* 15EF30: func_rotating */
void func_rotating(entvars_t *pev) { GetClassPtr_CFuncRotating(pev); }

/* 15EF40: CFuncRotating_KeyValue */
void CFuncRotating_KeyValue(CFuncRotating *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "fanfriction")) {
        self->m_flFanFriction = atof(pkvd->szValue) * 0.01;
        pkvd->fHandled = TRUE;
    } else if (FStrEq(pkvd->szKeyName, "Volume")) {
        self->m_flVolume = atof(pkvd->szValue) * 0.1;
        if (self->m_flVolume > 1.0) self->m_flVolume = 1;
        if (self->m_flVolume < 0.0) self->m_flVolume = 0;
        pkvd->fHandled = TRUE;
    } else if (FStrEq(pkvd->szKeyName, "spawnorigin")) {
        float tmp[3];
        UTIL_StringToVector(tmp, pkvd->szValue);
        if (!IsZero(tmp)) SetVec(self->pev->origin, tmp);
    } else if (FStrEq(pkvd->szKeyName, "sounds")) {
        self->m_sounds = atol(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else
        pkvd->fHandled = FALSE;   /* CBaseEntity::KeyValue */
}

/* 15F0A0: CFuncRotating_Spawn (you need to have an origin brush as part of this entity.  The center of that brush will be the point around which it is rotated.  It
 * will rotate around the Z axis by default.  You can check either the X_AXIS or Y_AXIS box to change that) */
void CFuncRotating_Spawn(CFuncRotating *self)
{
    entvars_t *pev = self->pev;
    int flags = pev->spawnflags;
    /* set final pitch.  Must not be PITCH_NORM, since we plan on pitch shifting later */
    self->m_pitch = 100 - 1;
    /* maintain compatibility with previous maps */
    if (self->m_flVolume == 0) self->m_flVolume = 1;
    /* if the designer didn't set a sound attenuation, default to one */
    self->m_flAttenuation = 0.8f;
    if (flags & SF_BRUSH_ROTATE_SMALLRADIUS) self->m_flAttenuation = 2;
    else if (flags & SF_BRUSH_ROTATE_MEDIUMRADIUS) self->m_flAttenuation = 1.25f;
    else if (flags & SF_BRUSH_ROTATE_LARGERADIUS) self->m_flAttenuation = 0.8f;
    /* prevent divide by zero if level designer forgets friction! */
    if (self->m_flFanFriction == 0) self->m_flFanFriction = 1;
    BOOL z = (flags & SF_BRUSH_ROTATE_Z_AXIS) != 0, x = !z && (flags & SF_BRUSH_ROTATE_X_AXIS);
    pev->movedir[0] = x ? 1 : 0;
    pev->movedir[1] = !x && !z ? 1 : 0;   /* y-axis */
    pev->movedir[2] = z ? 1 : 0;
    /* check for reverse rotation */
    if (flags & SF_BRUSH_ROTATE_BACKWARDS) for (int i = 0; i < 3; i++) pev->movedir[i] = -pev->movedir[i];
    pev->movetype = MOVETYPE_PUSH;
    /* some rotating objects like fake volumetric lights will not be solid */
    if (flags & SF_ROTATING_NOT_SOLID) {
        pev->solid = SOLID_NOT;
        pev->skin = CONTENTS_EMPTY;
    } else
        pev->solid = SOLID_BSP;
    SetOrigin(pev);
    SetModel(pev);
    self->m_pfnUse = CFuncRotating_RotatingUse;
    /* did level designer forget to assign speed? */
    if (pev->speed <= 0) pev->speed = 0;
    /* instant-use brush? */
    if (flags & SF_BRUSH_ROTATE_INSTANT) {
        self->m_pfnThink = CBaseEntity_SUB_CallUseToggle;
        pev->nextthink = pev->ltime + 1.5;   /* leave a magic delay for client to start up */
    }
    /* can this brush inflict pain? */
    if (flags & SF_BRUSH_HURT) self->m_pfnTouch = CFuncRotating_HurtTouch;
    V_CBaseEntity_Precache(self);
}

/* 15F2F0: CFuncRotating_Precache */
void CFuncRotating_Precache(CFuncRotating *self)
{
    static const char *const fans[] = { "fans/fan1.wav", "fans/fan2.wav", "fans/fan3.wav", "fans/fan4.wav", "fans/fan5.wav" };
    entvars_t *pev = self->pev;
    const char *szSoundFile = NULL;
    /* set up fan sounds */
    if (pev->message && *STRING(pev->message)) szSoundFile = STRING(pev->message);   /* if a path is set for a wave, use it */
    else if (self->m_sounds >= 1 && self->m_sounds <= 5) szSoundFile = fans[self->m_sounds - 1];   /* otherwise use preset sound */
    if (szSoundFile && !g_fClientSide) g_engfuncs.pfnPrecacheSound(szSoundFile);
    pev->noise3 = g_engfuncs.pfnAllocString(szSoundFile ? szSoundFile : "common/null.wav");
    /* if fan was spinning, and we went through transition or save/restore, make sure we restart the sound.  1.5 sec delay is magic number. KDB */
    if (!IsZero(pev->avelocity)) {
        self->m_pfnThink = CFuncRotating_SpinUp;
        pev->nextthink = pev->ltime + 1.5;
    }
}

/* 15F4F0: CFuncRotating_HurtTouch (will hurt others based on how fast the brush is spinning) */
void CFuncRotating_HurtTouch(CFuncRotating *self, CBaseEntity *pOther)
{
    entvars_t *pevOther = pOther->pev, *pev = self->pev;
    const float *a = pev->avelocity;
    float center[3], dir[3], vecNew[3];
    /* we can't hurt this thing, so we're not concerned with it */
    if (pevOther->takedamage == 0) return;
    /* calculate damage based on rotation speed */
    pev->dmg = sqrt((xreal)a[0] * a[0] + (xreal)a[1] * a[1] + (xreal)a[2] * a[2]) * 0.1f;
    V_CBaseEntity_TakeDamage(pOther, pev, pev, pev->dmg, DMG_CRUSH_);
    VecBModelOrigin(pev, center);
    for (int i = 0; i < 3; i++) dir[i] = (xreal)pevOther->origin[i] - center[i];
    float dmg = pev->dmg;
    Vector_Normalize(dir, vecNew);
    for (int i = 0; i < 3; i++) pevOther->velocity[i] = (xreal)dmg * vecNew[i];
}

static void FanSound(CFuncRotating *self, float volume, float attenuation, int flags, int pitch)
{
    EMIT_SOUND_DYN(STRING(self->pev->noise3), ENT(self->pev), CHAN_STATIC, volume, attenuation, flags, pitch);
}

/* the component on the axis of the rotation */
static float FirstNonZero(const float *v) { return v[0] != 0 ? v[0] : v[1] != 0 ? v[1] : v[2]; }

/* 15F5F0: CFuncRotating_RampPitchVol (ramp pitch and volume up to final values, based on difference between how fast we're going vs how fast we plan to go) */
void CFuncRotating_RampPitchVol(CFuncRotating *self)
{
    entvars_t *pev = self->pev;
    /* calc volume and pitch as % of maximum vol and pitch */
    xreal fpct = fabs_(FirstNonZero(pev->avelocity)) / fabs_((xreal)FirstNonZero(pev->movedir) * pev->speed);
    float fvol = fpct * self->m_flVolume;   /* slowdown volume ramps down to 0 */
    int pitch = fpct * (FANPITCHMAX - FANPITCHMIN) + FANPITCHMIN;
    if (pitch == 100) pitch = 100 - 1;
    /* change the fan's vol and pitch */
    FanSound(self, fvol, self->m_flAttenuation, SND_CHANGE_PITCH | SND_CHANGE_VOL, pitch);
}

/* the change of the rotation in one think */
static void SpinStep(CFuncRotating *self, int sign)
{
    entvars_t *pev = self->pev;
    xreal f = (xreal)pev->speed * self->m_flFanFriction;
    float y = f * pev->movedir[1], z = f * pev->movedir[2];
    pev->nextthink = pev->ltime + 0.1;
    pev->avelocity[0] = pev->avelocity[0] + sign * (f * pev->movedir[0]);
    pev->avelocity[1] = pev->avelocity[1] + sign * (xreal)y;
    pev->avelocity[2] = pev->avelocity[2] + sign * (xreal)z;
}

/* 15F6E0: CFuncRotating_SpinUp (accelerates a non-moving func_rotating up to it's speed) */
void CFuncRotating_SpinUp(CFuncRotating *self)
{
    entvars_t *pev = self->pev;
    float *a = pev->avelocity;
    SpinStep(self, 1);
    /* if we've met or exceeded target speed, set target speed and stop thinking */
    for (int i = 0; i < 3; i++)
        if (!(fabs_(a[i]) >= fabs_((xreal)pev->movedir[i] * pev->speed))) {
            CFuncRotating_RampPitchVol(self);
            return;
        }
    for (int i = 0; i < 3; i++) a[i] = (xreal)pev->speed * pev->movedir[i];   /* set speed in case we overshot */
    FanSound(self, self->m_flVolume, self->m_flAttenuation, SND_CHANGE_PITCH | SND_CHANGE_VOL, FANPITCHMAX);
    self->m_pfnThink = CFuncRotating_Rotate;
    CFuncRotating_Rotate(self);
}

/* 15F880: CFuncRotating_SpinDown (decelerates a moving func_rotating to a standstill) */
void CFuncRotating_SpinDown(CFuncRotating *self)
{
    entvars_t *pev = self->pev;
    float *a = pev->avelocity;
    SpinStep(self, -1);
    float vecdir = FirstNonZero(pev->movedir);
    /* if we've met or exceeded target speed, set target speed and stop thinking (note: must check for movedir > 0 or < 0) */
    if ((vecdir > 0 && a[0] <= 0 && a[1] <= 0 && a[2] <= 0) || (vecdir < 0 && a[0] >= 0 && a[1] >= 0 && a[2] >= 0)) {
        SetVec(a, g_vecZero);   /* set speed in case we overshot */
        FanSound(self, 0, 0, SND_STOP, (int)self->m_pitch);   /* stop sound, we're done */
        self->m_pfnThink = CFuncRotating_Rotate;
        CFuncRotating_Rotate(self);
    } else
        CFuncRotating_RampPitchVol(self);
}

/* 15FA50: CFuncRotating_Rotate */
void CFuncRotating_Rotate(CFuncRotating *self) { self->pev->nextthink = (xreal)self->pev->ltime + 10; }

/* 15FA70: CFuncRotating_RotatingUse (when a rotating brush is triggered) */
void CFuncRotating_RotatingUse(CFuncRotating *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value)
{
    entvars_t *pev = self->pev;
    if (!IsZero(pev->avelocity)) {   /* it spins, so stop it */
        self->m_pfnThink = CFuncRotating_SpinDown;
        pev->nextthink = pev->ltime + 0.1;
    } else if (pev->spawnflags & SF_BRUSH_ACCDCC) {   /* a brush that accelerates and decelerates when turned on/off (fan) */
        self->m_pfnThink = CFuncRotating_SpinUp;
        FanSound(self, 0.01f, self->m_flAttenuation, 0, FANPITCHMIN);
        pev->nextthink = pev->ltime + 0.1;
    } else {
        FanSound(self, self->m_flVolume, self->m_flAttenuation, 0, FANPITCHMAX);
        for (int i = 0; i < 3; i++) pev->avelocity[i] = (xreal)pev->speed * pev->movedir[i];
        self->m_pfnThink = CFuncRotating_Rotate;
        CFuncRotating_Rotate(self);
    }
}

/* 15FBC0: CFuncRotating_Blocked (an entity has blocked the brush) */
void CFuncRotating_Blocked(CFuncRotating *self, CBaseEntity *pOther) { V_CBaseEntity_TakeDamage(pOther, self->pev, self->pev, self->pev->dmg, DMG_CRUSH_); }

/* 15FBE0: func_pendulum */
void func_pendulum(entvars_t *pev) { GetClassPtr_CPendulum(pev); }

/* 15FBF0: CPendulum_Save */
int CPendulum_Save(CPendulum *self, CSave *save) { return SaveBase(self, save) ? CSave_WriteFields(save, "CPendulum", self, CPendulum_m_SaveData, 8) : FALSE; }

/* 15FC50: CPendulum_Restore */
int CPendulum_Restore(CPendulum *self, CRestore *restore) { return CBaseEntity_Restore(self, restore) ? CRestore_ReadFields(restore, "CPendulum", self, CPendulum_m_SaveData, 8) : FALSE; }

/* 15FC80: CPendulum_KeyValue */
void CPendulum_KeyValue(CPendulum *self, KeyValueData *pkvd)
{
    if (FStrEq(pkvd->szKeyName, "distance")) {
        self->m_distance = atof(pkvd->szValue);
        pkvd->fHandled = TRUE;
    } else if (FStrEq(pkvd->szKeyName, "damp")) {
        self->m_damp = atof(pkvd->szValue) * 0.001;
        pkvd->fHandled = TRUE;
    } else
        pkvd->fHandled = FALSE;   /* CBaseEntity::KeyValue */
}

/* 15FD10: CPendulum_Spawn */
void CPendulum_Spawn(CPendulum *self)
{
    entvars_t *pev = self->pev;
    CBaseToggle_AxisDir(pev);
    pev->solid = pev->spawnflags & SF_PENDULUM_PASSABLE ? SOLID_NOT : SOLID_BSP;
    pev->movetype = MOVETYPE_PUSH;
    SetOrigin(pev);
    SetModel(pev);
    if (self->m_distance == 0) return;
    if (pev->speed == 0) pev->speed = 100;
    /* calculate constant acceleration from speed and distance */
    self->m_accel = (xreal)pev->speed * pev->speed / (2 * fabs_(self->m_distance));
    self->m_maxSpeed = pev->speed;
    SetVec(self->m_start, pev->angles);
    xreal half = self->m_distance * (xreal)0.5;
    float y = half * pev->movedir[1], z = half * pev->movedir[2];
    self->m_center[0] = half * pev->movedir[0] + pev->angles[0];
    self->m_center[1] = (xreal)y + pev->angles[1];
    self->m_center[2] = (xreal)z + pev->angles[2];
    if (pev->spawnflags & SF_BRUSH_ROTATE_INSTANT) {
        self->m_pfnThink = CBaseEntity_SUB_CallUseToggle;
        pev->nextthink = gpGlobals->time + 0.1;
    }
    pev->speed = 0;
    self->m_pfnUse = CPendulum_PendulumUse;
    if (pev->spawnflags & SF_PENDULUM_SWING) self->m_pfnTouch = CPendulum_RopeTouch;
}

/* 15FED0: CPendulum_PendulumUse */
void CPendulum_PendulumUse(CPendulum *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value)
{
    entvars_t *pev = self->pev;
    if (pev->speed == 0) {
        pev->nextthink = pev->ltime + 0.1;   /* start the pendulum moving */
        self->m_time = gpGlobals->time;      /* save time to calculate dt */
        self->m_pfnThink = CPendulum_Swing;
        self->m_dampSpeed = self->m_maxSpeed;
    } else if (pev->spawnflags & SF_PENDULUM_AUTO_RETURN) {   /* pendulum is moving, stop it and auto-return if necessary */
        /* AxisDelta */
        int axis = pev->spawnflags & SF_DOOR_ROTATE_Z ? 2 : pev->spawnflags & SF_DOOR_ROTATE_X ? 0 : 1;
        xreal delta = (xreal)pev->angles[axis] - self->m_start[axis];
        for (int i = 0; i < 3; i++) pev->avelocity[i] = (xreal)self->m_maxSpeed * pev->movedir[i];
        pev->nextthink = delta / self->m_maxSpeed + pev->ltime;
        self->m_pfnThink = CPendulum_Stop;
    } else {
        pev->speed = 0;   /* dead stop */
        self->m_pfnThink = NULL;
        SetVec(pev->avelocity, g_vecZero);
    }
}

/* 15FFE0: CPendulum_Stop */
void CPendulum_Stop(CPendulum *self)
{
    SetVec(self->pev->angles, self->m_start);
    self->pev->speed = 0;
    self->m_pfnThink = NULL;
    SetVec(self->pev->avelocity, g_vecZero);
}

/* 160040: CPendulum_Swing (agent p4) - the think while it swings: accelerate towards the centre, clamp to the maximum
 * speed, the angular velocity, and with damping the swing dies down (stops below 30) */
void CPendulum_Swing(CPendulum *self)
{
    entvars_t *pev = self->pev;
    xreal delta, damp;
    float dt, time;
    int flags = pev->spawnflags;
    if (flags & 0x40) delta = (xreal)pev->angles[2] - self->m_center[2];          /* CBaseToggle::AxisDelta: SF_DOOR_ROTATE_Z */
    else if (flags & 0x80) delta = (xreal)pev->angles[0] - self->m_center[0];     /* SF_DOOR_ROTATE_X */
    else delta = (xreal)pev->angles[1] - self->m_center[1];
    time = gpGlobals->time;
    dt = (xreal)time - self->m_time;
    self->m_time = time;
    if (delta > 0 && self->m_accel > 0)
        pev->speed = (xreal)pev->speed - (xreal)dt * self->m_accel;
    else
        pev->speed = (xreal)dt * self->m_accel + pev->speed;
    pev = self->pev;
    if (pev->speed > self->m_maxSpeed)
        pev->speed = self->m_maxSpeed;
    else if (-(xreal)self->m_maxSpeed > pev->speed)
        pev->speed = -self->m_maxSpeed;
    pev = self->pev;
    pev->avelocity[0] = (xreal)pev->speed * pev->movedir[0];
    pev->avelocity[1] = (xreal)pev->speed * pev->movedir[1];
    pev->avelocity[2] = (xreal)pev->speed * pev->movedir[2];
    pev->nextthink = pev->ltime + 0.1;
    if (self->m_damp == 0) return;
    damp = (xreal)self->m_dampSpeed - (xreal)self->m_dampSpeed * self->m_damp * dt;
    self->m_dampSpeed = damp;
    if (damp < 30.0) {
        pev = self->pev;
        pev->angles[0] = self->m_center[0];
        pev->angles[1] = self->m_center[1];
        pev->angles[2] = self->m_center[2];
        self->pev->speed = 0;
        self->m_pfnThink = NULL;
        pev = self->pev;
        pev->avelocity[0] = g_vecZero[0];
        pev->avelocity[1] = g_vecZero[1];
        pev->avelocity[2] = g_vecZero[2];
        return;
    }
    pev = self->pev;
    if (damp < pev->speed) pev->speed = damp;
    else if (-damp > pev->speed) pev->speed = -damp;
}
