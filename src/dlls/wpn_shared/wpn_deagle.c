/* wpn_deagle.c - CDEAGLE (decompiled from default.xbe; regamedll wpn_deagle.cpp, without the shield) */
#include "cs_weapons_w7.h"

typedef struct CDEAGLE {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    unsigned short m_usFireDeagle; /* 164 */
} CDEAGLE;
#define WEAPON_DEAGLE 26
#define DEAGLE_MAX_CLIP 7
#define DEAGLE_DEFAULT_GIVE 7
#define DEAGLE_WEIGHT 7
#define MAX_AMMO_50AE 35
enum { DEAGLE_IDLE1, DEAGLE_SHOOT1, DEAGLE_SHOOT2, DEAGLE_SHOOT_EMPTY, DEAGLE_RELOAD, DEAGLE_DRAW };
GLOBAL(void *, CDEAGLE_vtable[]);   /* 35CB10 */

/* 1C8960: CDEAGLE_Spawn */
void CDEAGLE_Spawn(CDEAGLE *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_deagle");
    Precache(w);
    w->m_iId = WEAPON_DEAGLE;
    SET_MODEL(w->pev->pContainingEntity, "models/w_deagle.mdl");
    w->m_iDefaultAmmo = DEAGLE_DEFAULT_GIVE;
    w->m_flAccuracy = 0.9f;
    w->m_fMaxSpeed = 250.0f;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C89D0: CDEAGLE_Precache */
void CDEAGLE_Precache(CDEAGLE *this)
{
    PRECACHE_MODEL("models/v_deagle.mdl");
    PRECACHE_MODEL("models/w_deagle.mdl");
    PRECACHE_SOUND("weapons/deagle-1.wav");
    PRECACHE_SOUND("weapons/deagle-2.wav");
    PRECACHE_SOUND("weapons/de_clipout.wav");
    PRECACHE_SOUND("weapons/de_clipin.wav");
    PRECACHE_SOUND("weapons/de_deploy.wav");
    this->m_iShell = PRECACHE_MODEL("models/pshell.mdl");
    this->m_usFireDeagle = PRECACHE_EVENT(1, "events/deagle.sc");
}

/* 1C8AE0: CDEAGLE_GetItemInfo */
int CDEAGLE_GetItemInfo(CDEAGLE *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "50AE";
    p->iMaxAmmo1 = MAX_AMMO_50AE;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = DEAGLE_MAX_CLIP;
    p->iSlot = 1;
    p->iPosition = 1;
    p->iId = this->base.m_iId = WEAPON_DEAGLE;
    p->iWeight = DEAGLE_WEIGHT;
    return 1;
}

/* 1C8B40: CDEAGLE_DeployViewModel */
int CDEAGLE_DeployViewModel(CDEAGLE *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.9f;
    w->m_fMaxSpeed = 250.0f;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_deagle.mdl", DEAGLE_DRAW, UseDecrement(w) != 0);
}

/* 1C8B80: CDEAGLE_Deploy */
int CDEAGLE_Deploy(CDEAGLE *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.9f;
    w->m_fMaxSpeed = 250.0f;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_deagle.mdl", "models/p_deagle.mdl", DEAGLE_DRAW, "onehanded", UseDecrement(w) != 0);
}

void CDEAGLE_DEAGLEFire(CDEAGLE *this, float flSpread, float flCycleTime);

/* 1C8BC0: CDEAGLE_PrimaryAttack */
void CDEAGLE_PrimaryAttack(CDEAGLE *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    xreal inacc = 1.0f - (xreal)w->m_flAccuracy;
    if (!(pev->flags & FL_ONGROUND)) CDEAGLE_DEAGLEFire(this, (float)(inacc * 1.5), 0.3f);
    else if (Length2D(pev->velocity) > 0) CDEAGLE_DEAGLEFire(this, (float)(inacc * 0.25), 0.3f);
    else if (pev->flags & FL_DUCKING) CDEAGLE_DEAGLEFire(this, (float)(inacc * 0.115), 0.3f);
    else CDEAGLE_DEAGLEFire(this, (float)(inacc * 0.13), 0.3f);
}

/* 1C8C70: CDEAGLE_DEAGLEFire.  Semi-automatic: one shot per trigger pull. */
void CDEAGLE_DEAGLEFire(CDEAGLE *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    flCycleTime = (float)(flCycleTime - 0.075);
    W_FireStart(w);
    if (w->m_iShotsFired > 1) return;
    if (w->m_flLastFire == 0.0f) w->m_flLastFire = gpGlobals->time;
    else {
        xreal acc = w->m_flAccuracy - (0.4 - ((xreal)gpGlobals->time - w->m_flLastFire)) * 0.35;
        w->m_flAccuracy = (float)acc;
        if (acc > 0.9) w->m_flAccuracy = 0.9f;
        else if (acc < 0.55) w->m_flAccuracy = 0.55f;
        w->m_flLastFire = gpGlobals->time;
    }
    if (W_ClipEmpty(w, 0.2f)) return;
    W_ShotEffects(w);
    w->m_pPlayer->m_iWeaponVolume = BIG_EXPLOSION_VOLUME;
    w->m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
    W_ShootBulletEx(w, flSpread, 54.0f, 13.0f, 2, 0.81f, this->m_usFireDeagle, w->m_iClip == 0, 0, 1.0, 4096.0f, 1, 0);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 1.8f;
    w->m_pPlayer->pev->punchangle[0] -= 2.0f;
}

/* 1C8FE0: CDEAGLE_Reload */
void CDEAGLE_Reload(CDEAGLE *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_50ae <= 0) return;
    if (CBasePlayerWeapon_DefaultReload(w, DEAGLE_MAX_CLIP, DEAGLE_RELOAD, 2.2f)) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
        w->m_flAccuracy = 0.9f;
    }
}

/* 1C9030: CDEAGLE_WeaponIdle */
void CDEAGLE_WeaponIdle(CDEAGLE *this)
{
    CBasePlayerWeapon *w = &this->base;
    ResetEmptySound(w);
    if (w->m_flTimeWeaponIdle > 0.0f) return;
    w->m_flTimeWeaponIdle = 20.0f;
}

/* 1C9060: weapon_deagle (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_deagle(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CDEAGLE, CDEAGLE_vtable)
}
