/* wpn_shieldgun.c - CShieldGun: the Xbox build's tactical shield with a five-seven (weapon id 2; no regamedll
 * counterpart: closest are the shield parts of regamedll's pistols).  Only the simple functions so far. */
#include "cs_weapons.h"

typedef struct CShieldGun {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    unsigned short m_usFireShieldGun; /* 164 */
    float m_flXbox168;          /* 168: set to 250 by Spawn */
} CShieldGun;
#define WEAPON_SHIELDGUN 2
#define SHIELDGUN_MAX_CLIP 20
#define SHIELDGUN_DEFAULT_GIVE 20
#define SHIELDGUN_WEIGHT 50
#define MAX_AMMO_57MM 100
GLOBAL(void *, CShieldGun_vtable[]);    /* 35A5D0 */

/* 1C4190: CShieldGun_Spawn */
void CShieldGun_Spawn(CShieldGun *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_shieldgun");
    Precache(w);
    w->m_iId = WEAPON_SHIELDGUN;
    SET_MODEL(w->pev->pContainingEntity, "models/w_shield.mdl");
    w->m_iDefaultAmmo = SHIELDGUN_DEFAULT_GIVE;
    w->m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
    this->m_flXbox168 = 250.0f;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C4210: CShieldGun_Precache */
void CShieldGun_Precache(CShieldGun *this)
{
    PRECACHE_MODEL("models/v_shield_r.mdl");
    PRECACHE_MODEL("models/w_shield.mdl");
    PRECACHE_SOUND("weapons/fiveseven-1.wav");
    PRECACHE_SOUND("weapons/fiveseven_clipout.wav");
    PRECACHE_SOUND("weapons/fiveseven_clipin.wav");
    PRECACHE_SOUND("weapons/fiveseven_sliderelease.wav");
    PRECACHE_SOUND("weapons/fiveseven_slidepull.wav");
    this->m_iShell = PRECACHE_MODEL("models/pshell.mdl");
    this->m_usFireShieldGun = PRECACHE_EVENT(1, "events/shieldgun.sc");
}

/* 1C4320: CShieldGun_GetItemInfo */
int CShieldGun_GetItemInfo(CShieldGun *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->iMaxClip = SHIELDGUN_MAX_CLIP;
    p->iPosition = 20;
    p->pszAmmo1 = "57mm";
    p->iMaxAmmo1 = MAX_AMMO_57MM;
    p->pszAmmo2 = 0;
    p->iMaxAmmo2 = -1;
    p->iSlot = 0;
    p->iFlags = 0;
    p->iId = this->base.m_iId = WEAPON_SHIELDGUN;
    p->iWeight = SHIELDGUN_WEIGHT;
    return 1;
}

/* 1C4390: CShieldGun_Deploy */
int CShieldGun_Deploy(CShieldGun *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_pPlayer->m_iXbox5D8 &= ~0x40;
    w->m_pPlayer->pev->gamestate = 0;
    w->m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
    w->m_flAccuracy = 0.92f;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_shield_r.mdl", "models/p_shield.mdl", 5, "shieldgun", UseDecrement(w) != 0);
}

/* 1C43F0: CShieldGun_DeployViewModel */
int CShieldGun_DeployViewModel(CShieldGun *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
    w->m_flAccuracy = 0.92f;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_shield_r.mdl", 5, UseDecrement(w) != 0);
}

/* 1C4A10: CShieldGun_Reload: not while the shield is up */
void CShieldGun_Reload(CShieldGun *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_iWeaponState & WPNSTATE_SHIELD_DRAWN) return;
    if (w->m_pPlayer->ammo_57mm <= 0) return;
    if (CBasePlayerWeapon_DefaultReload(w, SHIELDGUN_MAX_CLIP, 4, 2.7f)) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
        w->m_flAccuracy = 0.92f;
    }
}

/* 1C4A70: CShieldGun_WeaponIdle */
void CShieldGun_WeaponIdle(CShieldGun *this)
{
    CBasePlayerWeapon *w = &this->base;
    ResetEmptySound(w);
    if (w->m_flTimeWeaponIdle > 0.0f) return;
    w->m_flTimeWeaponIdle = 20.0f;
    if (w->m_iWeaponState & WPNSTATE_SHIELD_DRAWN) SendWeaponAnim(w, 6, UseDecrement(w) != 0);
}

/* 1C4AC0: weapon_shieldgun (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_shieldgun(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CShieldGun, CShieldGun_vtable)
}
