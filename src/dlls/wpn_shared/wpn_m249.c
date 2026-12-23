/* wpn_m249.c - CM249 (decompiled from default.xbe; regamedll wpn_m249.cpp) */
#include "cs_weapons.h"

typedef struct CM249 {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    int iShellOn;               /* 164 */
    unsigned short m_usFireM249; /* 168 */
} CM249;
#define WEAPON_M249 20
#define M249_MAX_CLIP 100
#define M249_DEFAULT_GIVE 100
#define M249_WEIGHT 25
#define MAX_AMMO_556NATOBOX 200
enum { M249_IDLE1, M249_SHOOT1, M249_SHOOT2, M249_RELOAD, M249_DRAW };
GLOBAL(void *, CM249_vtable[]);     /* 359F10 */

/* 1BBE50: CM249_Spawn */
void CM249_Spawn(CM249 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_m249");
    Precache(w);
    w->m_iId = WEAPON_M249;
    SET_MODEL(w->pev->pContainingEntity, "models/w_m249.mdl");
    w->m_iDefaultAmmo = M249_DEFAULT_GIVE;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    CBasePlayerWeapon_FallInit(w);
}

/* 1BBEC0: CM249_Precache */
void CM249_Precache(CM249 *this)
{
    PRECACHE_MODEL("models/v_m249.mdl");
    PRECACHE_MODEL("models/w_m249.mdl");
    PRECACHE_SOUND("weapons/m249-1.wav");
    PRECACHE_SOUND("weapons/m249-2.wav");
    PRECACHE_SOUND("weapons/m249_boxout.wav");
    PRECACHE_SOUND("weapons/m249_boxin.wav");
    PRECACHE_SOUND("weapons/m249_chain.wav");
    PRECACHE_SOUND("weapons/m249_coverup.wav");
    PRECACHE_SOUND("weapons/m249_coverdown.wav");
    this->m_iShell = PRECACHE_MODEL("models/rshell.mdl");
    this->m_usFireM249 = PRECACHE_EVENT(1, "events/m249.sc");
}

/* 1BC000: CM249_GetItemInfo */
int CM249_GetItemInfo(CM249 *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo1 = "556NatoBox";
    p->iMaxAmmo1 = MAX_AMMO_556NATOBOX;
    p->pszAmmo2 = 0;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = M249_MAX_CLIP;
    p->iSlot = 0;
    p->iPosition = 4;
    p->iId = this->base.m_iId = WEAPON_M249;
    p->iFlags = 0;
    p->iWeight = M249_WEIGHT;
    return 1;
}

/* 1BC060: CM249_Deploy */
int CM249_Deploy(CM249 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_m249.mdl", "models/p_m249.mdl", M249_DRAW, "m249", UseDecrement(w) != 0);
}

/* 1BC0B0: CM249_DeployViewModel */
int CM249_DeployViewModel(CM249 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_m249.mdl", M249_DRAW, UseDecrement(w) != 0);
}

void CM249_M249Fire(CM249 *this, float flSpread, float flCycleTime);

/* 1BC0F0: CM249_PrimaryAttack */
void CM249_PrimaryAttack(CM249 *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CM249_M249Fire(this, (float)(w->m_flAccuracy * 0.5 + 0.045), 0.1f);
    else if (Length2D(pev->velocity) > 140.0f) CM249_M249Fire(this, (float)(w->m_flAccuracy * 0.095 + 0.045), 0.1f);
    else CM249_M249Fire(this, (float)(w->m_flAccuracy * 0.03), 0.1f);
}

/* 1BC190: CM249_M249Fire */
void CM249_M249Fire(CM249 *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_bDelayFire = 1;
    W_FireStart(w);
    w->m_flAccuracy = (float)((xreal)(w->m_iShotsFired * w->m_iShotsFired * w->m_iShotsFired / 175) + 0.4);
    if (w->m_flAccuracy > 0.9) w->m_flAccuracy = 0.9f;
    if (W_ClipEmpty(w, 0.2f)) return;
    W_ShotEffects(w);
    w->m_pPlayer->m_iWeaponVolume = 600;
    w->m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
    W_ShootBullet(w, flSpread, 32.0f, 12.0f, 2, 0.97f, this->m_usFireM249, 0);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 1.6f;
    entvars_t *pev = w->m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CBasePlayerWeapon_KickBack(w, 1.8f, 0.65f, 0.45f, 0.125f, 5.0f, 3.5f, 8);
    else if (Length2D(pev->velocity) > 0) CBasePlayerWeapon_KickBack(w, 1.1f, 0.5f, 0.3f, 0.06f, 4.0f, 3.0f, 8);
    else if (pev->flags & FL_DUCKING) CBasePlayerWeapon_KickBack(w, 0.75f, 0.325f, 0.25f, 0.025f, 3.5f, 2.5f, 9);
    else CBasePlayerWeapon_KickBack(w, 0.8f, 0.35f, 0.3f, 0.03f, 3.75f, 3.0f, 9);
}

/* 1BC590: CM249_Reload */
void CM249_Reload(CM249 *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_556natobox <= 0) return;
    if (!CBasePlayerWeapon_DefaultReload(w, M249_MAX_CLIP, M249_RELOAD, 4.7f)) return;
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    w->m_bDelayFire = 0;
}

/* 1BC5F0: weapon_m249 (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_m249(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CM249, CM249_vtable)
}
