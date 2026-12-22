/* wpn_p228.c - CP228 (decompiled from default.xbe; regamedll wpn_p228.cpp, without the shield) */
#include "cs_weapons.h"

typedef struct CP228 {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    unsigned short m_usFireP228; /* 164 */
} CP228;
#define WEAPON_P228 1
#define P228_MAX_CLIP 13
#define P228_DEFAULT_GIVE 13
#define P228_WEIGHT 5
#define MAX_AMMO_357SIG 52
enum { P228_IDLE, P228_SHOOT1, P228_SHOOT2, P228_SHOOT3, P228_SHOOT_EMPTY, P228_RELOAD, P228_DRAW };
GLOBAL(void *, CP228_vtable[]);     /* 35C448 */

/* 1C52E0: CP228_Spawn */
void CP228_Spawn(CP228 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_p228");
    Precache(w);
    w->m_iId = WEAPON_P228;
    SET_MODEL(w->pev->pContainingEntity, "models/w_p228.mdl");
    w->m_iDefaultAmmo = P228_DEFAULT_GIVE;
    w->m_flAccuracy = 0.9f;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C5350: CP228_Precache */
void CP228_Precache(CP228 *this)
{
    PRECACHE_MODEL("models/v_p228.mdl");
    PRECACHE_MODEL("models/w_p228.mdl");
    PRECACHE_SOUND("weapons/p228-1.wav");
    PRECACHE_SOUND("weapons/p228_clipout.wav");
    PRECACHE_SOUND("weapons/p228_clipin.wav");
    PRECACHE_SOUND("weapons/p228_sliderelease.wav");
    PRECACHE_SOUND("weapons/p228_slidepull.wav");
    this->m_iShell = PRECACHE_MODEL("models/pshell.mdl");
    this->m_usFireP228 = PRECACHE_EVENT(1, "events/p228.sc");
}

/* 1C5460: CP228_GetItemInfo */
int CP228_GetItemInfo(CP228 *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo1 = "357SIG";
    p->iMaxAmmo1 = MAX_AMMO_357SIG;
    p->pszAmmo2 = 0;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = P228_MAX_CLIP;
    p->iSlot = 1;
    p->iPosition = 3;
    p->iFlags = 0;
    p->iId = this->base.m_iId = WEAPON_P228;
    p->iWeight = P228_WEIGHT;
    return 1;
}

/* 1C54C0: CP228_Deploy */
int CP228_Deploy(CP228 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.9f;
    w->m_fMaxSpeed = 250.0f;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_p228.mdl", "models/p_p228.mdl", P228_DRAW, "onehanded", UseDecrement(w) != 0);
}

/* 1C5500: CP228_DeployViewModel */
int CP228_DeployViewModel(CP228 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.9f;
    w->m_fMaxSpeed = 250.0f;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_p228.mdl", P228_DRAW, UseDecrement(w) != 0);
}

void CP228_P228Fire(CP228 *this, float flSpread, float flCycleTime);

/* 1C5540: CP228_PrimaryAttack */
void CP228_PrimaryAttack(CP228 *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    xreal inacc = 1.0f - (xreal)w->m_flAccuracy;
    if (!(pev->flags & FL_ONGROUND)) CP228_P228Fire(this, (float)(inacc * 1.5), 0.2f);
    else if (Length2D(pev->velocity) > 0) CP228_P228Fire(this, (float)(inacc * 0.255), 0.2f);
    else if (pev->flags & FL_DUCKING) CP228_P228Fire(this, (float)(inacc * 0.075), 0.2f);
    else CP228_P228Fire(this, (float)(inacc * 0.15), 0.2f);
}

/* 1C55F0: CP228_P228Fire.  Semi-automatic: one shot per trigger pull. */
void CP228_P228Fire(CP228 *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    flCycleTime = (float)(flCycleTime - 0.05);
    W_FireStart(w);
    if (w->m_iShotsFired > 1) return;
    if (w->m_flLastFire == 0.0f) w->m_flLastFire = gpGlobals->time;
    else {
        xreal acc = w->m_flAccuracy - (0.325 - ((xreal)gpGlobals->time - w->m_flLastFire)) * 0.3;
        w->m_flAccuracy = (float)acc;
        if (acc > 0.9) w->m_flAccuracy = 0.9f;
        else if (acc < 0.6) w->m_flAccuracy = 0.6f;
        w->m_flLastFire = gpGlobals->time;
    }
    if (W_ClipEmpty(w, 0.2f)) return;
    W_ShotEffects(w);
    w->m_pPlayer->m_iWeaponVolume = BIG_EXPLOSION_VOLUME;
    w->m_pPlayer->m_iWeaponFlash = DIM_GUN_FLASH;
    W_ShootBulletEx(w, flSpread, 32.0f, 15.0f, 1, 0.8f, this->m_usFireP228, w->m_iClip == 0, 0, 1.0, 4096.0f, 1, 0);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 2.0f;
    if (!g_bClientWeapons) w->m_pPlayer->pev->punchangle[0] -= 2.0f;
}

/* 1C5960: CP228_Reload */
void CP228_Reload(CP228 *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_357sig <= 0) return;
    if (CBasePlayerWeapon_DefaultReload(w, P228_MAX_CLIP, P228_RELOAD, 2.7f)) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
        w->m_flAccuracy = 0.9f;
    }
}

/* 1C59B0: CP228_WeaponIdle */
void CP228_WeaponIdle(CP228 *this)
{
    CBasePlayerWeapon *w = &this->base;
    ResetEmptySound(w);
    if (w->m_flTimeWeaponIdle > 0.0f) return;
    if (w->m_iClip) {
        w->m_flTimeWeaponIdle = 3.0625f;
        SendWeaponAnim(w, P228_IDLE, UseDecrement(w) != 0);
    }
}

/* 1C5A10: weapon_p228 (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_p228(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CP228, CP228_vtable)
}
