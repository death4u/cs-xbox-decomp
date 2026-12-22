/* h_cycler_c2.c - test entities that show models, sprites and weapons (decompiled from default.xbe; HLSDK h_cycler.cpp) */
#include "basedll_c22.h"

#define SVC_TEMPENTITY 23
#define TE_SMOKE 5
#define DAMAGE_YES 1.0f
GLOBAL(short, g_sModelIndexSmoke);                /* 5283C8 */
double fmod(double, double);
float CBaseAnimating_StudioFrameAdvance(void *self, float flInterval);
void CBaseAnimating_ResetSequenceInfo(void *self);
void CBaseAnimating_InitBoneControllers(void *self);
void GetSequenceInfo(void *pmodel, entvars_t *pev, float *pflFrameRate, float *pflGroundSpeed);
void CBasePlayerItem_DefaultTouch(void *self, CBaseEntity *other);
void CCycler_InitCycler(CCycler *self);
void CCycler_GenericCyclerSpawn(CCycler *self, const char *modelName, float minx, float miny, float minz, float maxx, float maxy, float maxz);
static inline void GenericCyclerSpawn(CCycler *self, const char *modelName, const float *mins, const float *maxs)
{
    CCycler_GenericCyclerSpawn(self, modelName, mins[0], mins[1], mins[2], maxs[0], maxs[1], maxs[2]);
}
void CCyclerSprite_Animate(CCyclerSprite *self, float frames);

/* --- cycler --- */
GLOBAL(TYPEDESCRIPTION, CCycler_m_SaveData[1]);

/* 1308B0: CCycler_Save */
int CCycler_Save(CCycler *self, void *save)
{
    if (!CBaseMonster_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CCycler", self, CCycler_m_SaveData, 1);
}

/* 1308E0: CCycler_Restore */
int CCycler_Restore(CCycler *self, void *restore)
{
    if (!CBaseToggle_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CCycler", self, CCycler_m_SaveData, 1);
}

/* 130930: CCycler_Spawn (CGenericCycler) */
void CCycler_Spawn(CCycler *self)
{
    vec3_t mins = { -16, -16, 0 }, maxs = { 16, 16, 72 };
    GenericCyclerSpawn(self, STRING(self->pev->model), mins, maxs);
}

/* 1309A0: CCyclerProbe_Spawn */
void CCyclerProbe_Spawn(CCycler *self)
{
    vec3_t mins = { -16, -16, -16 }, maxs = { 16, 16, 16 };
    self->pev->origin[2] += 16;
    GenericCyclerSpawn(self, "models/prdroid.mdl", mins, maxs);
}

/* 130A10: CCycler_GenericCyclerSpawn (mins and maxs by value in the original) */
void CCycler_GenericCyclerSpawn(CCycler *self, const char *modelName, float minx, float miny, float minz, float maxx, float maxy, float maxz)
{
    vec3_t mins = { minx, miny, minz }, maxs = { maxx, maxy, maxz };
    if (!modelName || !*modelName) {
        g_engfuncs.pfnAlertMessage(at_error, "cycler at %.0f %.0f %0.f missing modelname", (double)self->pev->origin[0], (double)self->pev->origin[1], (double)self->pev->origin[2]);
        g_engfuncs.pfnRemoveEntity(ENT(self->pev));
        return;
    }
    self->pev->classname = MAKE_STRING("cycler");
    PRECACHE_MODEL(modelName);
    SET_MODEL(ENT(self->pev), modelName);
    CCycler_InitCycler(self);
    g_engfuncs.pfnSetSize(ENT(self->pev), mins, maxs);
}

/* 130AC0: CCycler_InitCycler (CCycler::Spawn) */
void CCycler_InitCycler(CCycler *self)
{
    CBaseAnimating_InitBoneControllers(self);
    self->pev->solid = SOLID_SLIDEBOX;
    self->pev->movetype = MOVETYPE_NONE;
    self->pev->takedamage = DAMAGE_YES;
    self->pev->effects = 0;
    self->pev->health = 80000;          /* no cycler should die */
    self->pev->yaw_speed = 5;
    self->pev->ideal_yaw = self->pev->angles[1];
    V_CBaseMonster_ChangeYaw(self, 360);
    self->m_flFrameRate = 75;
    self->m_flGroundSpeed = 0;
    self->pev->nextthink += 1.0;
    CBaseAnimating_ResetSequenceInfo(self);

    if (self->pev->sequence != 0 || self->pev->frame != 0) {
        self->m_animate = 0;
        self->pev->framerate = 0;
    } else
        self->m_animate = 1;
}

/* 130BA0: CCycler_Think */
void CCycler_Think(CCycler *self)
{
    self->pev->nextthink = gpGlobals->time + 0.1;
    if (self->m_animate) CBaseAnimating_StudioFrameAdvance(self, 0);

    if (self->m_fSequenceFinished && !self->m_fSequenceLoops) {
        self->pev->animtime = gpGlobals->time;
        self->pev->framerate = 1;
        self->m_fSequenceFinished = FALSE;
        self->m_flLastEventCheck = gpGlobals->time;
        self->pev->frame = 0;
        if (!self->m_animate) self->pev->framerate = 0;
    }
}

/* 130C40: CCycler_Use (starts or stops the animation) */
void CCycler_Use(CCycler *self, void *activator, void *caller, int useType, float value)
{
    self->m_animate = !self->m_animate;
    self->pev->framerate = self->m_animate ? 1 : 0;
}

/* 130C80: CCycler_TakeDamage (a shot shows the next sequence, or the next frame when stopped) */
int CCycler_TakeDamage(CCycler *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float damage, int bitsDamageType)
{
    if (self->m_animate) {
        self->pev->sequence++;
        CBaseAnimating_ResetSequenceInfo(self);
        if (self->m_flFrameRate == 0) {
            self->pev->sequence = 0;
            CBaseAnimating_ResetSequenceInfo(self);
        }
        self->pev->frame = 0;
    } else {
        self->pev->framerate = 1;
        CBaseAnimating_StudioFrameAdvance(self, 0.1f);
        self->pev->framerate = 0;
        g_engfuncs.pfnAlertMessage(at_console, "sequence: %d, frame %.0f\n", self->pev->sequence, (double)self->pev->frame);
    }
    return 0;
}

/* --- cycler_sprite --- */
GLOBAL(TYPEDESCRIPTION, CCyclerSprite_m_SaveData[3]);

/* 130D50: CCyclerSprite_Save */
int CCyclerSprite_Save(CCyclerSprite *self, void *save)
{
    if (!CBaseEntity_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CCyclerSprite", self, CCyclerSprite_m_SaveData, 3);
}

/* 130DB0: CCyclerSprite_Restore */
int CCyclerSprite_Restore(CCyclerSprite *self, void *restore)
{
    if (!CBaseEntity_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CCyclerSprite", self, CCyclerSprite_m_SaveData, 3);
}

/* 130D30: CCyclerSprite_ObjectCaps (FCAP_DONT_SAVE | FCAP_IMPULSE_USE | FCAP_CUSTOMSAVE) */
int CCyclerSprite_ObjectCaps(CCyclerSprite *self) { return FCAP_DONT_SAVE | 0x0A; }

/* 130DE0: CCyclerSprite_Spawn */
void CCyclerSprite_Spawn(CCyclerSprite *self)
{
    self->pev->solid = SOLID_SLIDEBOX;
    self->pev->movetype = MOVETYPE_NONE;
    self->pev->takedamage = DAMAGE_YES;
    self->pev->effects = 0;
    self->pev->frame = 0;
    self->pev->nextthink = gpGlobals->time + 0.1;
    self->m_animate = 1;
    self->m_lastTime = gpGlobals->time;
    PRECACHE_MODEL(STRING(self->pev->model));
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));
    self->m_maxFrame = (xreal)g_engfuncs.pfnModelFrames(self->pev->modelindex) - 1;
}

/* 130ED0: CCyclerSprite_Think */
void CCyclerSprite_Think(CCyclerSprite *self)
{
    if (self->m_animate && self->m_maxFrame > 1.0)
        CCyclerSprite_Animate(self, ((xreal)gpGlobals->time - self->m_lastTime) * self->pev->framerate);
    self->pev->nextthink = gpGlobals->time + 0.1;
    self->m_lastTime = gpGlobals->time;
}

/* 130F30: CCyclerSprite_Use */
void CCyclerSprite_Use(CCyclerSprite *self, void *activator, void *caller, int useType, float value)
{
    self->m_animate = !self->m_animate;
    g_engfuncs.pfnAlertMessage(at_console, "Sprite: %s\n", STRING(self->pev->model));
}

/* 130F70: CCyclerSprite_TakeDamage */
int CCyclerSprite_TakeDamage(CCyclerSprite *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float damage, int bitsDamageType)
{
    if (self->m_maxFrame > 1.0) CCyclerSprite_Animate(self, 1);
    return 1;
}

/* 130FA0: CCyclerSprite_Animate */
void CCyclerSprite_Animate(CCyclerSprite *self, float frames)
{
    self->pev->frame += frames;
    if (self->m_maxFrame > 0) self->pev->frame = fmod(self->pev->frame, self->m_maxFrame);
}

/* --- cycler_weapon --- */

/* 130880: CBasePlayerItem_GetMaxSpeed (the default: 260) */
float CBasePlayerItem_GetMaxSpeed(CBasePlayerItem *self) { return 260; }

/* 130890: CBasePlayerWeapon_AddWeapon */
int CBasePlayerWeapon_AddWeapon(CBasePlayerWeapon *self)
{
    V_CBasePlayerWeapon_ExtractAmmo(self, self);
    return TRUE;
}

/* 1308A0: CBasePlayerWeapon_Slot100 (Xbox: a virtual that forwards to PrimaryAttack) */
void CBasePlayerWeapon_Slot100(CBasePlayerWeapon *self) { V_CBasePlayerWeapon_PrimaryAttack(self); }

/* 131000: CWeaponCycler_Spawn */
void CWeaponCycler_Spawn(CWeaponCycler *self)
{
    static const vec3_t mins = { -16, -16, 0 }, maxs = { 16, 16, 16 };
    self->pev->solid = SOLID_SLIDEBOX;
    self->pev->movetype = MOVETYPE_NONE;
    PRECACHE_MODEL(STRING(self->pev->model));
    SET_MODEL(ENT(self->pev), STRING(self->pev->model));
    self->m_iszModel = self->pev->model;
    self->m_iModel = self->pev->modelindex;
    SET_ORIGIN(ENT(self->pev), self->pev->origin);
    g_engfuncs.pfnSetSize(ENT(self->pev), mins, maxs);
    self->m_pfnTouch = CBasePlayerItem_DefaultTouch;
}

/* 131100: CWeaponCycler_Deploy */
int CWeaponCycler_Deploy(CWeaponCycler *self)
{
    self->m_pPlayer->pev->viewmodel = self->m_iszModel;
    self->m_pPlayer->m_flNextAttack = 1.0f;
    V_CBasePlayerWeapon_SendWeaponAnim(self, 0, 0);
    self->m_iClip = 0;
    return TRUE;
}

/* 131150: CWeaponCycler_Holster (also CKnife_Holster) */
void CWeaponCycler_Holster(CWeaponCycler *self, int skiplocal) { self->m_pPlayer->m_flNextAttack = 0.5f; }

/* 131170: CWeaponCycler_PrimaryAttack */
void CWeaponCycler_PrimaryAttack(CWeaponCycler *self)
{
    V_CBasePlayerWeapon_SendWeaponAnim(self, self->pev->sequence, 0);
    self->m_flNextPrimaryAttack = gpGlobals->time + 0.3;
}

/* 1311A0: CWeaponCycler_SecondaryAttack */
void CWeaponCycler_SecondaryAttack(CWeaponCycler *self)
{
    float flFrameRate, flGroundSpeed;
    self->pev->sequence = (self->pev->sequence + 1) % 8;
    self->pev->modelindex = self->m_iModel;
    void *model = g_engfuncs.pfnGetModelPtr(ENT(self->pev));
    GetSequenceInfo(model, self->pev, &flFrameRate, &flGroundSpeed);
    self->pev->modelindex = 0;
    if (flFrameRate == 0) self->pev->sequence = 0;
    V_CBasePlayerWeapon_SendWeaponAnim(self, self->pev->sequence, 0);
    self->m_flNextSecondaryAttack = gpGlobals->time + 0.3;
}

/* --- cycler_wreckage --- */
GLOBAL(TYPEDESCRIPTION, CWreckage_m_SaveData[1]);

/* 131250: CWreckage_Save */
int CWreckage_Save(CWreckage *self, void *save)
{
    if (!CBaseMonster_Save(self, save)) return 0;
    return CSave_WriteFields(save, "CWreckage", self, CWreckage_m_SaveData, 1);
}

/* 131280: CWreckage_Restore */
int CWreckage_Restore(CWreckage *self, void *restore)
{
    if (!CBaseToggle_Restore(self, restore)) return 0;
    return CRestore_ReadFields(restore, "CWreckage", self, CWreckage_m_SaveData, 1);
}

/* 1312E0: CWreckage_Spawn */
void CWreckage_Spawn(CWreckage *self)
{
    self->pev->solid = SOLID_NOT;
    self->pev->movetype = MOVETYPE_NONE;
    self->pev->takedamage = 0;
    self->pev->effects = 0;
    self->pev->frame = 0;
    self->pev->nextthink = gpGlobals->time + 0.1;
    if (self->pev->model) {
        PRECACHE_MODEL(STRING(self->pev->model));
        SET_MODEL(ENT(self->pev), STRING(self->pev->model));
    }
    self->m_flStartTime = (int)gpGlobals->time;
}

/* 1313A0: CWreckage_Precache */
void CWreckage_Precache(CWreckage *self)
{
    if (self->pev->model) PRECACHE_MODEL(STRING(self->pev->model));
}

/* 1313D0: CWreckage_Think (smokes less and less until dmgtime) */
void CWreckage_Think(CWreckage *self)
{
    CBaseAnimating_StudioFrameAdvance(self, 0);
    self->pev->nextthink = gpGlobals->time + 0.2;
    if (self->pev->dmgtime != 0) {
        if (self->pev->dmgtime < gpGlobals->time) {
            UTIL_RemoveNow(self);
            return;
        }
        if (g_engfuncs.pfnRandomFloat(0, (xreal)self->pev->dmgtime - self->m_flStartTime) > (xreal)self->pev->dmgtime - gpGlobals->time) return;
    }

    vec3_t src;
    for (int i = 0; i < 3; i++) src[i] = g_engfuncs.pfnRandomFloat(self->pev->absmin[i], self->pev->absmax[i]);
    MESSAGE_BEGIN(MSG_PVS, SVC_TEMPENTITY, src, NULL);
    WRITE_BYTE(TE_SMOKE);
    WRITE_COORD(src[0]);
    WRITE_COORD(src[1]);
    WRITE_COORD(src[2]);
    WRITE_SHORT(g_sModelIndexSmoke);
    WRITE_BYTE(g_engfuncs.pfnRandomLong(0, 49) + 50);       /* scale * 10 */
    WRITE_BYTE(g_engfuncs.pfnRandomLong(0, 3) + 8);         /* framerate */
    MESSAGE_END();
}

/* entity factories and GetClassPtr<T> */
GLOBAL(void *, CCycler_vtbl[]);
GLOBAL(void *, CCyclerProbe_vtbl[]);
GLOBAL(void *, CCyclerSprite_vtbl[]);
GLOBAL(void *, CWeaponCycler_vtbl[]);
GLOBAL(void *, CWreckage_vtbl[]);

/* 131550: GetClassPtr_CCycler */
void *GetClassPtr_CCycler(entvars_t *pev) { return GetClassPtr(pev, 0x194, CCycler_vtbl); }

/* 130980: cycler */
void cycler(entvars_t *pev) { GetClassPtr_CCycler(pev); }

/* 1315A0: GetClassPtr_CCyclerProbe */
void *GetClassPtr_CCyclerProbe(entvars_t *pev) { return GetClassPtr(pev, 0x194, CCyclerProbe_vtbl); }

/* 130990: cycler_prdroid */
void cycler_prdroid(entvars_t *pev) { GetClassPtr_CCyclerProbe(pev); }

/* 1315F0: GetClassPtr_CCyclerSprite */
void *GetClassPtr_CCyclerSprite(entvars_t *pev) { return GetClassPtr(pev, 0xA0, CCyclerSprite_vtbl); }

/* 130D40: cycler_sprite */
void cycler_sprite(entvars_t *pev) { GetClassPtr_CCyclerSprite(pev); }

/* 131640: GetClassPtr_CWeaponCycler */
void *GetClassPtr_CWeaponCycler(entvars_t *pev) { return GetClassPtr(pev, 0x168, CWeaponCycler_vtbl); }

/* 130FF0: cycler_weapon */
void cycler_weapon(entvars_t *pev) { GetClassPtr_CWeaponCycler(pev); }

/* 131690: GetClassPtr_CWreckage */
void *GetClassPtr_CWreckage(entvars_t *pev) { return GetClassPtr(pev, 0x194, CWreckage_vtbl); }

/* 1312D0: cycler_wreckage */
void cycler_wreckage(entvars_t *pev) { GetClassPtr_CWreckage(pev); }
