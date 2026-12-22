/* wpn_p90.c - CP90 (decompiled from default.xbe; regamedll wpn_p90.cpp) */
#include "cs_weapons_w7.h"

typedef struct CP90 {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    int iShellOn;               /* 164 */
    unsigned short m_usFireP90; /* 168 */
} CP90;
#define WEAPON_P90 30
#define P90_MAX_CLIP 50
#define P90_DEFAULT_GIVE 50
#define P90_WEIGHT 26
#define MAX_AMMO_57MM 100
enum { P90_IDLE1, P90_RELOAD, P90_DRAW, P90_SHOOT1, P90_SHOOT2, P90_SHOOT3 };
GLOBAL(void *, CP90_vtable[]);      /* 35B508 */

/* 1CB360: CP90_Spawn */
void CP90_Spawn(CP90 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_p90");
    Precache(w);
    w->m_iId = WEAPON_P90;
    SET_MODEL(w->pev->pContainingEntity, "models/w_p90.mdl");
    w->m_iDefaultAmmo = P90_DEFAULT_GIVE;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    w->m_bDelayFire = 0;
    CBasePlayerWeapon_FallInit(w);
}

/* 1CB3E0: CP90_Precache */
void CP90_Precache(CP90 *this)
{
    PRECACHE_MODEL("models/v_p90.mdl");
    PRECACHE_MODEL("models/w_p90.mdl");
    PRECACHE_SOUND("weapons/p90-1.wav");
    PRECACHE_SOUND("weapons/p90_clipout.wav");
    PRECACHE_SOUND("weapons/p90_clipin.wav");
    PRECACHE_SOUND("weapons/p90_boltpull.wav");
    PRECACHE_SOUND("weapons/p90_cliprelease.wav");
    this->m_iShell = PRECACHE_MODEL("models/rshell.mdl");
    this->m_usFireP90 = PRECACHE_EVENT(1, "events/p90.sc");
}

/* 1CB4F0: CP90_GetItemInfo */
int CP90_GetItemInfo(CP90 *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "57mm";
    p->iMaxAmmo1 = MAX_AMMO_57MM;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = P90_MAX_CLIP;
    p->iPosition = 8;
    p->iId = this->base.m_iId = WEAPON_P90;
    p->iWeight = P90_WEIGHT;
    return 1;
}

/* 1CB550: CP90_Deploy */
int CP90_Deploy(CP90 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_iShotsFired = 0;
    w->m_bDelayFire = 0;
    w->m_flAccuracy = 0.2f;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_p90.mdl", "models/p_p90.mdl", P90_DRAW, "carbine", UseDecrement(w) != 0);
}

/* 1CB5A0: CP90_DeployViewModel */
int CP90_DeployViewModel(CP90 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_iShotsFired = 0;
    w->m_bDelayFire = 0;
    w->m_flAccuracy = 0.2f;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_p90.mdl", P90_DRAW, UseDecrement(w) != 0);
}

void CP90_P90Fire(CP90 *this, float flSpread, float flCycleTime);

/* 1CB5F0: CP90_PrimaryAttack */
void CP90_PrimaryAttack(CP90 *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CP90_P90Fire(this, (float)(w->m_flAccuracy * 0.3), 0.066f);
    else if (Length2D(pev->velocity) > 170.0f) CP90_P90Fire(this, (float)(w->m_flAccuracy * 0.115), 0.066f);
    else CP90_P90Fire(this, (float)(w->m_flAccuracy * 0.045), 0.066f);
}

/* 1CB680: CP90_P90Fire (no aim assist here: the Xbox build does it in WeaponIdle) */
void CP90_P90Fire(CP90 *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    int n = ++w->m_iShotsFired;
    w->m_bDelayFire = 1;
    xreal acc = (xreal)(n * n / 175) + 0.45;
    w->m_flAccuracy = (float)acc;
    if (acc > 1.0f) w->m_flAccuracy = 1.0f;
    if (W_ClipEmpty(w, 0.2f)) return;
    W_ShotEffects(w);
    w->m_pPlayer->m_iWeaponVolume = 600;
    w->m_pPlayer->m_iWeaponFlash = DIM_GUN_FLASH;
    W_ShootBullet(w, flSpread, 21.0f, 14.0f, 1, 0.885f, this->m_usFireP90, 5);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 2.0f;
    entvars_t *pev = w->m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CBasePlayerWeapon_KickBack(w, 0.9f, 0.45f, 0.35f, 0.04f, 5.25f, 3.5f, 4);
    else if (Length2D(pev->velocity) > 0) CBasePlayerWeapon_KickBack(w, 0.45f, 0.3f, 0.2f, 0.0275f, 4.0f, 2.25f, 7);
    else if (pev->flags & FL_DUCKING) CBasePlayerWeapon_KickBack(w, 0.275f, 0.2f, 0.125f, 0.02f, 3.0f, 1.0f, 9);
    else CBasePlayerWeapon_KickBack(w, 0.3f, 0.225f, 0.125f, 0.02f, 3.25f, 1.25f, 8);
}

/* 1CBA60: CP90_Reload */
void CP90_Reload(CP90 *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_57mm <= 0) return;
    if (CBasePlayerWeapon_DefaultReload(w, P90_MAX_CLIP, P90_RELOAD, 3.4f)) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
        w->m_flAccuracy = 0.2f;
        w->m_iShotsFired = 0;
    }
}

/* 1CBAC0: CP90_WeaponIdle (with the aim assist) */
void CP90_WeaponIdle(CP90 *this)
{
    CBasePlayerWeapon *w = &this->base;
    float autoaim[3];
    ResetEmptySound(w);
    CBasePlayer_GetAutoaimVector(w->m_pPlayer, autoaim, (float)(sv_bulletassist.value * AUTOAIM_5DEGREES));
    if (w->m_flTimeWeaponIdle > 0.0f) return;
    w->m_flTimeWeaponIdle = 20.0f;
    SendWeaponAnim(w, P90_IDLE1, UseDecrement(w) != 0);
}

/* 1CBB30: weapon_p90 (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_p90(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CP90, CP90_vtable)
}
