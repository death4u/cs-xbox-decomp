/* wpn_m4a1.c - CM4A1 (decompiled from default.xbe; regamedll wpn_m4a1.cpp) */
#include "cs_weapons_w7.h"

typedef struct CM4A1 {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    int iShellOn;               /* 164 */
    unsigned short m_usFireM4A1; /* 168 */
} CM4A1;
#define WEAPON_M4A1 22
#define M4A1_MAX_CLIP 30
#define M4A1_DEFAULT_GIVE 30
#define M4A1_WEIGHT 25
#define MAX_AMMO_556NATO 90
enum { M4A1_IDLE, M4A1_SHOOT1, M4A1_SHOOT2, M4A1_SHOOT3, M4A1_RELOAD, M4A1_DRAW, M4A1_ATTACH_SILENCER, M4A1_UNSIL_IDLE,
       M4A1_UNSIL_SHOOT1, M4A1_UNSIL_SHOOT2, M4A1_UNSIL_SHOOT3, M4A1_UNSIL_RELOAD, M4A1_UNSIL_DRAW, M4A1_DETACH_SILENCER };
GLOBAL(void *, CM4A1_vtable[]);     /* 35B358 */

/* 1C7D80: CM4A1_Spawn */
void CM4A1_Spawn(CM4A1 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_m4a1");
    Precache(w);
    w->m_iId = WEAPON_M4A1;
    SET_MODEL(w->pev->pContainingEntity, "models/w_m4a1.mdl");
    w->m_iDefaultAmmo = M4A1_DEFAULT_GIVE;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    w->m_bDelayFire = 1;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C7E00: CM4A1_Precache */
void CM4A1_Precache(CM4A1 *this)
{
    PRECACHE_MODEL("models/v_m4a1.mdl");
    PRECACHE_MODEL("models/w_m4a1.mdl");
    PRECACHE_SOUND("weapons/m4a1-1.wav");
    PRECACHE_SOUND("weapons/m4a1_unsil-1.wav");
    PRECACHE_SOUND("weapons/m4a1_unsil-2.wav");
    PRECACHE_SOUND("weapons/m4a1_clipin.wav");
    PRECACHE_SOUND("weapons/m4a1_clipout.wav");
    PRECACHE_SOUND("weapons/m4a1_boltpull.wav");
    PRECACHE_SOUND("weapons/m4a1_deploy.wav");
    PRECACHE_SOUND("weapons/m4a1_silencer_on.wav");
    PRECACHE_SOUND("weapons/m4a1_silencer_off.wav");
    this->m_iShell = PRECACHE_MODEL("models/rshell.mdl");
    this->m_usFireM4A1 = PRECACHE_EVENT(1, "events/m4a1.sc");
}

/* 1C7F80: CM4A1_GetItemInfo */
int CM4A1_GetItemInfo(CM4A1 *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "556Nato";
    p->iMaxAmmo1 = MAX_AMMO_556NATO;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = M4A1_MAX_CLIP;
    p->iPosition = 6;
    p->iId = this->base.m_iId = WEAPON_M4A1;
    p->iWeight = M4A1_WEIGHT;
    return 1;
}

/* 1C7FE0: CM4A1_Deploy */
int CM4A1_Deploy(CM4A1 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_bDelayFire = 1;
    this->iShellOn = 1;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    if (w->m_iWeaponState & WPNSTATE_M4A1_SILENCED)
        return CBasePlayerWeapon_DefaultDeploy(w, "models/v_m4a1.mdl", "models/p_m4a1.mdl", M4A1_DRAW, "rifle", UseDecrement(w) != 0);
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_m4a1.mdl", "models/p_m4a1.mdl", M4A1_UNSIL_DRAW, "rifle", UseDecrement(w) != 0);
}

/* 1C8060: CM4A1_DeployViewModel */
int CM4A1_DeployViewModel(CM4A1 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_bDelayFire = 1;
    this->iShellOn = 1;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    if (w->m_iWeaponState & WPNSTATE_M4A1_SILENCED)
        return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_m4a1.mdl", M4A1_DRAW, UseDecrement(w) != 0);
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_m4a1.mdl", M4A1_UNSIL_DRAW, UseDecrement(w) != 0);
}

/* 1C80D0: CM4A1_SecondaryAttack: attach / detach the silencer */
void CM4A1_SecondaryAttack(CM4A1 *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (!(w->m_iWeaponState & WPNSTATE_M4A1_SILENCED)) {
        w->m_iWeaponState |= WPNSTATE_M4A1_SILENCED;
        SendWeaponAnim(w, M4A1_ATTACH_SILENCER, UseDecrement(w) != 0);
    } else {
        w->m_iWeaponState &= ~WPNSTATE_M4A1_SILENCED;
        SendWeaponAnim(w, M4A1_DETACH_SILENCER, UseDecrement(w) != 0);
    }
    Q_strcpy(w->m_pPlayer->m_szAnimExtention, "rifle");
    w->m_flNextSecondaryAttack = w->m_flNextPrimaryAttack = w->m_flTimeWeaponIdle = 2.0f;
}

void CM4A1_M4A1Fire(CM4A1 *this, float flSpread, float flCycleTime);

/* 1C8160: CM4A1_PrimaryAttack */
void CM4A1_PrimaryAttack(CM4A1 *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CM4A1_M4A1Fire(this, (float)(w->m_flAccuracy * 0.4 + 0.035), 0.0875f);
    else if (Length2D(pev->velocity) > 140.0f) CM4A1_M4A1Fire(this, (float)(w->m_flAccuracy * 0.07 + 0.035), 0.0875f);
    else if (w->m_iWeaponState & WPNSTATE_M4A1_SILENCED) CM4A1_M4A1Fire(this, (float)(w->m_flAccuracy * 0.025), 0.0875f);
    else CM4A1_M4A1Fire(this, (float)(w->m_flAccuracy * 0.02), 0.0875f);
}

/* 1C8270: CM4A1_M4A1Fire */
void CM4A1_M4A1Fire(CM4A1 *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_iShotsFired++;
    w->m_bDelayFire = 1;
    float autoaim[3];
    CBasePlayer_GetAutoaimVector(w->m_pPlayer, autoaim, (float)(sv_bulletassist.value * AUTOAIM_5DEGREES));
    xreal acc = (xreal)(w->m_iShotsFired * w->m_iShotsFired * w->m_iShotsFired / 220) + 0.3;
    w->m_flAccuracy = (float)acc;
    if (acc > 1.0f) w->m_flAccuracy = 1.0f;
    if (W_ClipEmpty(w, 0.2f)) return;
    W_ShotEffects(w);
    w->m_pPlayer->m_iWeaponVolume = 600;
    w->m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
    int silenced = (w->m_iWeaponState >> 2) & 1;
    if (!silenced) W_ShootBullet(w, flSpread, 32.0f, 12.0f, 2, 0.97f, this->m_usFireM4A1, silenced);
    else W_ShootBullet(w, flSpread, 33.0f, 12.0f, 2, 0.95f, this->m_usFireM4A1, silenced);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 1.5f;
    entvars_t *pev = w->m_pPlayer->pev;
    if (Length2D(pev->velocity) > 0) CBasePlayerWeapon_KickBack(w, 1.0f, 0.45f, 0.28f, 0.045f, 3.75f, 3.0f, 7);
    else if (!(pev->flags & FL_ONGROUND)) CBasePlayerWeapon_KickBack(w, 1.2f, 0.5f, 0.23f, 0.15f, 5.5f, 3.5f, 6);
    else if (pev->flags & FL_DUCKING) CBasePlayerWeapon_KickBack(w, 0.6f, 0.3f, 0.2f, 0.0125f, 3.25f, 2.0f, 7);
    else CBasePlayerWeapon_KickBack(w, 0.65f, 0.35f, 0.25f, 0.015f, 3.5f, 2.25f, 7);
}

/* 1C8820: CM4A1_Reload */
void CM4A1_Reload(CM4A1 *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_556nato <= 0) return;
    int anim = (w->m_iWeaponState & WPNSTATE_M4A1_SILENCED) ? M4A1_RELOAD : M4A1_UNSIL_RELOAD;
    if (!CBasePlayerWeapon_DefaultReload(w, M4A1_MAX_CLIP, anim, 3.05f)) return;
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    w->m_bDelayFire = 0;
}

/* 1C8890: CM4A1_WeaponIdle */
void CM4A1_WeaponIdle(CM4A1 *this)
{
    CBasePlayerWeapon *w = &this->base;
    ResetEmptySound(w);
    if (w->m_flTimeWeaponIdle > 0.0f) return;
    w->m_flTimeWeaponIdle = 20.0f;
    if (w->m_iWeaponState & WPNSTATE_M4A1_SILENCED) SendWeaponAnim(w, M4A1_IDLE, UseDecrement(w) != 0);
    else SendWeaponAnim(w, M4A1_UNSIL_IDLE, UseDecrement(w) != 0);
}

/* 1C8900: weapon_m4a1 (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_m4a1(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CM4A1, CM4A1_vtable)
}
