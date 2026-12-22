/* wpn_galil.c - CGalil (decompiled from default.xbe; regamedll wpn_galil.cpp) */
#include "cs_weapons_w7.h"

typedef struct CGalil {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    int iShellOn;               /* 164 */
    unsigned short m_usFireGalil; /* 168 */
} CGalil;
#define WEAPON_GALIL 14
#define GALIL_MAX_CLIP 35
#define GALIL_DEFAULT_GIVE 35
#define GALIL_WEIGHT 25
#define MAX_AMMO_556NATO_X 70   /* the Xbox build's GetItemInfo */
enum { GALIL_IDLE1, GALIL_RELOAD, GALIL_DRAW, GALIL_SHOOT1, GALIL_SHOOT2, GALIL_SHOOT3 };
GLOBAL(void *, CGalil_vtable[]);    /* 35AE48 */

/* 1CBB90: CGalil_Spawn */
void CGalil_Spawn(CGalil *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_galil");
    Precache(w);
    w->m_iId = WEAPON_GALIL;
    SET_MODEL(w->pev->pContainingEntity, "models/w_galil.mdl");
    w->m_iDefaultAmmo = GALIL_DEFAULT_GIVE;
    CBasePlayerWeapon_FallInit(w);
}

/* 1CBBF0: CGalil_Precache */
void CGalil_Precache(CGalil *this)
{
    PRECACHE_MODEL("models/v_galil.mdl");
    PRECACHE_MODEL("models/w_galil.mdl");
    PRECACHE_SOUND("weapons/galil-1.wav");
    PRECACHE_SOUND("weapons/galil-2.wav");
    PRECACHE_SOUND("weapons/galil_clipout.wav");
    PRECACHE_SOUND("weapons/galil_clipin.wav");
    PRECACHE_SOUND("weapons/galil_boltpull.wav");
    this->m_iShell = PRECACHE_MODEL("models/rshell.mdl");
    this->m_usFireGalil = PRECACHE_EVENT(1, "events/galil.sc");
}

/* 1CBD00: CGalil_GetItemInfo */
int CGalil_GetItemInfo(CGalil *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "556Nato";
    p->iMaxAmmo1 = MAX_AMMO_556NATO_X;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = GALIL_MAX_CLIP;
    p->iPosition = 17;
    p->iId = this->base.m_iId = WEAPON_GALIL;
    p->iWeight = GALIL_WEIGHT;
    return 1;
}

/* 1CBD60: CGalil_Deploy */
int CGalil_Deploy(CGalil *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_galil.mdl", "models/p_galil.mdl", GALIL_DRAW, "ak47", UseDecrement(w) != 0);
}

/* 1CBDB0: CGalil_DeployViewModel */
int CGalil_DeployViewModel(CGalil *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_galil.mdl", GALIL_DRAW, UseDecrement(w) != 0);
}

void CGalil_GalilFire(CGalil *this, float flSpread, float flCycleTime);

/* 1CBDF0: CGalil_PrimaryAttack */
void CGalil_PrimaryAttack(CGalil *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    if (pev->waterlevel == 3) {
        PlayEmptySound(w);
        w->m_flNextPrimaryAttack = 0.15f;
        return;
    }
    if (!(pev->flags & FL_ONGROUND)) CGalil_GalilFire(this, (float)(w->m_flAccuracy * 0.3 + 0.04), 0.0875f);
    else if (Length2D(pev->velocity) > 140.0f) CGalil_GalilFire(this, (float)(w->m_flAccuracy * 0.07 + 0.04), 0.0875f);
    else CGalil_GalilFire(this, (float)(w->m_flAccuracy * 0.0375), 0.0875f);
}

/* 1CBEB0: CGalil_GalilFire */
void CGalil_GalilFire(CGalil *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_iShotsFired++;
    w->m_bDelayFire = 1;
    float autoaim[3];
    CBasePlayer_GetAutoaimVector(w->m_pPlayer, autoaim, (float)(sv_bulletassist.value * AUTOAIM_5DEGREES));
    w->m_flAccuracy = (float)((xreal)(w->m_iShotsFired * w->m_iShotsFired * w->m_iShotsFired / 200) + 0.35);
    if (w->m_flAccuracy > 1.25) w->m_flAccuracy = 1.25f;
    if (W_ClipEmpty(w, 0.2f)) return;
    W_ShotEffects(w);
    W_ShootBulletP(w, flSpread, 30.0f, 12.0f, 2, 0.98f, this->m_usFireGalil, 0, 0, 10000000.0f);
    w->m_pPlayer->m_iWeaponVolume = 600;
    w->m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 1.28f;
    entvars_t *pev = w->m_pPlayer->pev;
    if (Length2D(pev->velocity) > 0) CBasePlayerWeapon_KickBack(w, 1.0f, 0.45f, 0.28f, 0.045f, 3.75f, 3.0f, 7);
    else if (!(pev->flags & FL_ONGROUND)) CBasePlayerWeapon_KickBack(w, 1.2f, 0.5f, 0.23f, 0.15f, 5.5f, 3.5f, 6);
    else if (pev->flags & FL_DUCKING) CBasePlayerWeapon_KickBack(w, 0.6f, 0.3f, 0.2f, 0.0125f, 3.25f, 2.0f, 7);
    else CBasePlayerWeapon_KickBack(w, 0.65f, 0.35f, 0.25f, 0.015f, 3.5f, 2.25f, 7);
}

/* 1CC2A0: CGalil_Reload */
void CGalil_Reload(CGalil *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_556nato <= 0) return;
    if (!CBasePlayerWeapon_DefaultReload(w, GALIL_MAX_CLIP, GALIL_RELOAD, 2.45f)) return;
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    w->m_bDelayFire = 0;
}

/* 1CC300: weapon_galil (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_galil(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CGalil, CGalil_vtable)
}
