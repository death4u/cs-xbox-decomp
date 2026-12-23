/* wpn_ak47.c - CAK47 (decompiled from default.xbe; regamedll wpn_ak47.cpp) */
#include "cs_weapons.h"

typedef struct CAK47 {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    int iShellOn;               /* 164 */
    unsigned short m_usFireAK47; /* 168 */
} CAK47;
#define WEAPON_AK47 28
#define AK47_MAX_CLIP 30
#define AK47_DEFAULT_GIVE 30
#define AK47_WEIGHT 25
#define MAX_AMMO_762NATO 90
enum { AK47_IDLE1, AK47_RELOAD, AK47_DRAW, AK47_SHOOT1, AK47_SHOOT2, AK47_SHOOT3 };
GLOBAL(void *, CAK47_vtable[]);     /* 35A780 */

/* 1C4B20: CAK47_Spawn */
void CAK47_Spawn(CAK47 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_ak47");
    Precache(w);
    w->m_iId = WEAPON_AK47;
    SET_MODEL(w->pev->pContainingEntity, "models/w_ak47.mdl");
    w->m_iDefaultAmmo = AK47_DEFAULT_GIVE;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C4B90: CAK47_Precache */
void CAK47_Precache(CAK47 *this)
{
    PRECACHE_MODEL("models/v_ak47.mdl");
    PRECACHE_MODEL("models/w_ak47.mdl");
    PRECACHE_SOUND("weapons/ak47-1.wav");
    PRECACHE_SOUND("weapons/ak47-2.wav");
    PRECACHE_SOUND("weapons/ak47_clipout.wav");
    PRECACHE_SOUND("weapons/ak47_clipin.wav");
    PRECACHE_SOUND("weapons/ak47_boltpull.wav");
    this->m_iShell = PRECACHE_MODEL("models/rshell.mdl");
    this->m_usFireAK47 = PRECACHE_EVENT(1, "events/ak47.sc");
}

/* 1C4CA0: CAK47_GetItemInfo */
int CAK47_GetItemInfo(CAK47 *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "762Nato";
    p->iMaxAmmo1 = MAX_AMMO_762NATO;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = AK47_MAX_CLIP;
    p->iPosition = 1;
    p->iId = this->base.m_iId = WEAPON_AK47;
    p->iWeight = AK47_WEIGHT;
    return 1;
}

/* 1C4D00: CAK47_Deploy */
int CAK47_Deploy(CAK47 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_ak47.mdl", "models/p_ak47.mdl", AK47_DRAW, "ak47", UseDecrement(w) != 0);
}

/* 1C4D50: CAK47_DeployViewModel */
int CAK47_DeployViewModel(CAK47 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_ak47.mdl", AK47_DRAW, UseDecrement(w) != 0);
}

void CAK47_AK47Fire(CAK47 *this, float flSpread, float flCycleTime);

/* 1C4D90: CAK47_PrimaryAttack */
void CAK47_PrimaryAttack(CAK47 *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CAK47_AK47Fire(this, (float)(w->m_flAccuracy * 0.4 + 0.04), 0.0955f);
    else if (Length2D(pev->velocity) > 140.0f) CAK47_AK47Fire(this, (float)(w->m_flAccuracy * 0.07 + 0.04), 0.0955f);
    else CAK47_AK47Fire(this, (float)(w->m_flAccuracy * 0.0275), 0.0955f);
}

/* 1C4E30: CAK47_AK47Fire */
void CAK47_AK47Fire(CAK47 *this, float flSpread, float flCycleTime)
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
    W_ShootBullet(w, flSpread, 36.0f, 11.0f, 2, 0.98f, this->m_usFireAK47, 0);
    w->m_pPlayer->m_iWeaponVolume = 600;
    w->m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 1.9f;
    entvars_t *pev = w->m_pPlayer->pev;
    if (Length2D(pev->velocity) > 0) CBasePlayerWeapon_KickBack(w, 1.5f, 0.45f, 0.225f, 0.05f, 6.5f, 2.5f, 7);
    else if (!(pev->flags & FL_ONGROUND)) CBasePlayerWeapon_KickBack(w, 2.0f, 1.0f, 0.5f, 0.35f, 9.0f, 6.0f, 5);
    else if (pev->flags & FL_DUCKING) CBasePlayerWeapon_KickBack(w, 0.9f, 0.35f, 0.15f, 0.025f, 5.5f, 1.5f, 9);
    else CBasePlayerWeapon_KickBack(w, 1.0f, 0.375f, 0.175f, 0.0375f, 5.75f, 1.75f, 8);
}

/* 1C5220: CAK47_Reload */
void CAK47_Reload(CAK47 *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_762nato <= 0) return;
    if (!CBasePlayerWeapon_DefaultReload(w, AK47_MAX_CLIP, AK47_RELOAD, 2.45f)) return;
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    w->m_bDelayFire = 0;
}

/* 1C5280: weapon_ak47 (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_ak47(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CAK47, CAK47_vtable)
}
