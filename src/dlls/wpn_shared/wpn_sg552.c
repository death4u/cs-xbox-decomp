/* wpn_sg552.c - CSG552 (decompiled from default.xbe; regamedll wpn_sg552.cpp) */
#include "cs_weapons.h"

typedef struct CSG552 {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    int iShellOn;               /* 164 */
    unsigned short m_usFireSG552; /* 168 */
} CSG552;
#define WEAPON_SG552 27
#define SG552_MAX_CLIP 30
#define SG552_DEFAULT_GIVE 30
#define SG552_WEIGHT 25
#define MAX_AMMO_556NATO 90
enum { SG552_IDLE1, SG552_RELOAD, SG552_DRAW, SG552_SHOOT1, SG552_SHOOT2, SG552_SHOOT3 };
GLOBAL(void *, CSG552_vtable[]);    /* 35AFF8 */

/* 1C3260: CSG552_Spawn */
void CSG552_Spawn(CSG552 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_sg552");
    Precache(w);
    w->m_iId = WEAPON_SG552;
    SET_MODEL(w->pev->pContainingEntity, "models/w_sg552.mdl");
    w->m_iDefaultAmmo = SG552_DEFAULT_GIVE;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C32D0: CSG552_Precache */
void CSG552_Precache(CSG552 *this)
{
    PRECACHE_MODEL("models/v_sg552.mdl");
    PRECACHE_MODEL("models/w_sg552.mdl");
    PRECACHE_SOUND("weapons/sg552-1.wav");
    PRECACHE_SOUND("weapons/sg552-2.wav");
    PRECACHE_SOUND("weapons/sg552_clipout.wav");
    PRECACHE_SOUND("weapons/sg552_clipin.wav");
    PRECACHE_SOUND("weapons/sg552_boltpull.wav");
    this->m_iShell = PRECACHE_MODEL("models/rshell.mdl");
    this->m_usFireSG552 = PRECACHE_EVENT(1, "events/sg552.sc");
}

/* 1C33E0: CSG552_GetItemInfo */
int CSG552_GetItemInfo(CSG552 *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "556Nato";
    p->iMaxAmmo1 = MAX_AMMO_556NATO;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = SG552_MAX_CLIP;
    p->iPosition = 10;
    p->iId = this->base.m_iId = WEAPON_SG552;
    p->iWeight = SG552_WEIGHT;
    return 1;
}

/* 1C3440: CSG552_Deploy */
int CSG552_Deploy(CSG552 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_sg552.mdl", "models/p_sg552.mdl", SG552_DRAW, "mp5", UseDecrement(w) != 0);
}

/* 1C3490: CSG552_DeployViewModel */
int CSG552_DeployViewModel(CSG552 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_sg552.mdl", SG552_DRAW, UseDecrement(w) != 0);
}

void CSG552_SG552Fire(CSG552 *this, float flSpread, float flCycleTime);

/* 1C34D0: CSG552_PrimaryAttack */
void CSG552_PrimaryAttack(CSG552 *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CSG552_SG552Fire(this, (float)(w->m_flAccuracy * 0.45 + 0.035), 0.0825f);
    else if (Length2D(pev->velocity) > 140.0f) CSG552_SG552Fire(this, (float)(w->m_flAccuracy * 0.075 + 0.035), 0.0825f);
    else if (pev->fov == 90.0f) CSG552_SG552Fire(this, (float)(w->m_flAccuracy * 0.02), 0.0825f);
    else CSG552_SG552Fire(this, (float)(w->m_flAccuracy * 0.02), 0.135f);
}

/* 1C3580: CSG552_SG552Fire */
void CSG552_SG552Fire(CSG552 *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_iShotsFired++;
    w->m_bDelayFire = 1;
    float autoaim[3];
    CBasePlayer_GetAutoaimVector(w->m_pPlayer, autoaim, (float)(sv_bulletassist.value * AUTOAIM_5DEGREES));
    w->m_flAccuracy = (float)((xreal)(w->m_iShotsFired * w->m_iShotsFired * w->m_iShotsFired / 220) + 0.3);
    if (w->m_flAccuracy > 1.0f) w->m_flAccuracy = 1.0f;
    if (W_ClipEmpty(w, 0.2f)) return;
    W_ShotEffects(w);
    w->m_pPlayer->m_iWeaponVolume = 600;
    w->m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
    W_ShootBullet(w, flSpread, 33.0f, 12.0f, 2, 0.955f, this->m_usFireSG552, 5);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 2.0f;
    entvars_t *pev = w->m_pPlayer->pev;
    if (Length2D(pev->velocity) > 0) CBasePlayerWeapon_KickBack(w, 1.0f, 0.45f, 0.28f, 0.04f, 4.25f, 2.5f, 7);
    else if (!(pev->flags & FL_ONGROUND)) CBasePlayerWeapon_KickBack(w, 1.25f, 0.45f, 0.22f, 0.18f, 6.0f, 4.0f, 5);
    else if (pev->flags & FL_DUCKING) CBasePlayerWeapon_KickBack(w, 0.6f, 0.35f, 0.2f, 0.0125f, 3.7f, 2.0f, 10);
    else CBasePlayerWeapon_KickBack(w, 0.625f, 0.375f, 0.25f, 0.0125f, 4.0f, 2.25f, 9);
}

/* 1C3980: CSG552_Reload */
void CSG552_Reload(CSG552 *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_556nato <= 0) return;
    if (!CBasePlayerWeapon_DefaultReload(w, SG552_MAX_CLIP, SG552_RELOAD, 3.0f)) return;
    if (w->m_pPlayer->pev->fov != 90.0f) SecondaryAttack(w);
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    w->m_bDelayFire = 0;
}

/* 1C3A00: CSG552_GetMaxSpeed */
float CSG552_GetMaxSpeed(CSG552 *this)
{
    return this->base.m_pPlayer->m_iFOV == 90 ? 235.0f : 200.0f;
}

/* 1C3A20: weapon_sg552 (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_sg552(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CSG552, CSG552_vtable)
}
