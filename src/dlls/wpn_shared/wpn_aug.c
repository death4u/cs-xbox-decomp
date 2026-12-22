/* wpn_aug.c - CAUG (decompiled from default.xbe; regamedll wpn_aug.cpp) */
#include "cs_weapons.h"

typedef struct CAUG {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    int iShellOn;               /* 164 */
    unsigned short m_usFireAug; /* 168 */
} CAUG;
#define WEAPON_AUG 8
#define AUG_MAX_CLIP 30
#define AUG_DEFAULT_GIVE 30
#define AUG_WEIGHT 25
#define MAX_AMMO_556NATO 90
enum { AUG_IDLE1, AUG_RELOAD, AUG_DRAW, AUG_SHOOT1, AUG_SHOOT2, AUG_SHOOT3 };
GLOBAL(void *, CAUG_vtable[]);      /* 35C7B0 */

/* 1BFA20: CAUG_Spawn */
void CAUG_Spawn(CAUG *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_aug");
    Precache(w);
    w->m_iId = WEAPON_AUG;
    SET_MODEL(w->pev->pContainingEntity, "models/w_aug.mdl");
    w->m_iDefaultAmmo = AUG_DEFAULT_GIVE;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    CBasePlayerWeapon_FallInit(w);
}

/* 1BFA90: CAUG_Precache */
void CAUG_Precache(CAUG *this)
{
    PRECACHE_MODEL("models/v_aug.mdl");
    PRECACHE_MODEL("models/w_aug.mdl");
    PRECACHE_SOUND("weapons/aug-1.wav");
    PRECACHE_SOUND("weapons/aug_clipout.wav");
    PRECACHE_SOUND("weapons/aug_clipin.wav");
    PRECACHE_SOUND("weapons/aug_boltpull.wav");
    PRECACHE_SOUND("weapons/aug_boltslap.wav");
    PRECACHE_SOUND("weapons/aug_forearm.wav");
    this->m_iShell = PRECACHE_MODEL("models/rshell.mdl");
    this->m_usFireAug = PRECACHE_EVENT(1, "events/aug.sc");
}

/* 1BFBC0: CAUG_GetItemInfo */
int CAUG_GetItemInfo(CAUG *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "556Nato";
    p->iMaxAmmo1 = MAX_AMMO_556NATO;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = AUG_MAX_CLIP;
    p->iPosition = 14;
    p->iId = this->base.m_iId = WEAPON_AUG;
    p->iWeight = AUG_WEIGHT;
    return 1;
}

/* 1BFC20: CAUG_Deploy */
int CAUG_Deploy(CAUG *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_aug.mdl", "models/p_aug.mdl", AUG_DRAW, "carbine", UseDecrement(w) != 0);
}

/* 1BFC70: CAUG_DeployViewModel */
int CAUG_DeployViewModel(CAUG *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_aug.mdl", AUG_DRAW, UseDecrement(w) != 0);
}

/* 1BFCB0: CAUG_SecondaryAttack: the scope */
void CAUG_SecondaryAttack(CAUG *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->m_iFOV == 90) {
        w->m_pPlayer->m_iFOV = 55;
        w->m_pPlayer->pev->fov = 55.0f;
    } else {
        w->m_pPlayer->m_iFOV = 90;
        w->m_pPlayer->pev->fov = 90.0f;
    }
    w->m_flNextSecondaryAttack = 0.3f;
}

void CAUG_AUGFire(CAUG *this, float flSpread, float flCycleTime);

/* 1BFD20: CAUG_PrimaryAttack */
void CAUG_PrimaryAttack(CAUG *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CAUG_AUGFire(this, (float)(w->m_flAccuracy * 0.4 + 0.035), 0.0825f);
    else if (Length2D(pev->velocity) > 140.0f) CAUG_AUGFire(this, (float)(w->m_flAccuracy * 0.07 + 0.035), 0.0825f);
    else if (pev->fov == 90.0f) CAUG_AUGFire(this, (float)(w->m_flAccuracy * 0.02), 0.0825f);
    else CAUG_AUGFire(this, (float)(w->m_flAccuracy * 0.02), 0.135f);
}

/* 1BFDD0: CAUG_AUGFire */
void CAUG_AUGFire(CAUG *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_iShotsFired++;
    w->m_bDelayFire = 1;
    float autoaim[3];
    CBasePlayer_GetAutoaimVector(w->m_pPlayer, autoaim, (float)(sv_bulletassist.value * AUTOAIM_5DEGREES));
    w->m_flAccuracy = (float)((xreal)(w->m_iShotsFired * w->m_iShotsFired * w->m_iShotsFired / 215) + 0.3);
    if (w->m_flAccuracy > 1.0f) w->m_flAccuracy = 1.0f;
    if (W_ClipEmpty(w, 0.2f)) return;
    W_ShotEffects(w);
    w->m_pPlayer->m_iWeaponVolume = 600;
    w->m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
    W_ShootBullet(w, flSpread, 32.0f, 12.0f, 2, 0.96f, this->m_usFireAug, 0);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 1.9f;
    entvars_t *pev = w->m_pPlayer->pev;
    if (Length2D(pev->velocity) > 0) CBasePlayerWeapon_KickBack(w, 1.0f, 0.45f, 0.275f, 0.05f, 4.0f, 2.5f, 7);
    else if (!(pev->flags & FL_ONGROUND)) CBasePlayerWeapon_KickBack(w, 1.25f, 0.45f, 0.22f, 0.18f, 5.5f, 4.0f, 5);
    else if (pev->flags & FL_DUCKING) CBasePlayerWeapon_KickBack(w, 0.575f, 0.325f, 0.2f, 0.011f, 3.25f, 2.0f, 8);
    else CBasePlayerWeapon_KickBack(w, 0.625f, 0.375f, 0.25f, 0.0125f, 3.5f, 2.25f, 8);
}

/* 1C01D0: CAUG_Reload */
void CAUG_Reload(CAUG *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_556nato <= 0) return;
    if (!CBasePlayerWeapon_DefaultReload(w, AUG_MAX_CLIP, AUG_RELOAD, 3.3f)) return;
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
    if (w->m_pPlayer->m_iFOV != 90) SecondaryAttack(w);
    w->m_flAccuracy = 0.0f;
    w->m_iShotsFired = 0;
    w->m_bDelayFire = 0;
}

/* 1C0240: weapon_aug (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_aug(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CAUG, CAUG_vtable)
}
