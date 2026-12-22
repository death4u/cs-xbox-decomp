/* wpn_mac10.c - CMAC10 (decompiled from default.xbe; regamedll wpn_mac10.cpp) */
#include "cs_weapons.h"

typedef struct CMAC10 {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    int iShellOn;               /* 164 */
    unsigned short m_usFireMAC10; /* 168 */
} CMAC10;
#define WEAPON_MAC10 7
#define MAC10_MAX_CLIP 30
#define MAC10_DEFAULT_GIVE 30
#define MAC10_WEIGHT 25
#define MAX_AMMO_45ACP 100
enum { MAC10_IDLE1, MAC10_RELOAD, MAC10_DRAW, MAC10_SHOOT1, MAC10_SHOOT2, MAC10_SHOOT3 };
GLOBAL(void *, CMAC10_vtable[]);    /* 35A0C0 */

/* 1C5A70: CMAC10_Spawn.  The Xbox build also sets the classname. */
void CMAC10_Spawn(CMAC10 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_mac10");
    Precache(w);
    w->m_iId = WEAPON_MAC10;
    SET_MODEL(w->pev->pContainingEntity, "models/w_mac10.mdl");
    w->m_iDefaultAmmo = MAC10_DEFAULT_GIVE;
    w->m_flAccuracy = 0.15f;
    w->m_bDelayFire = 0;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C5AE0: CMAC10_Precache */
void CMAC10_Precache(CMAC10 *this)
{
    PRECACHE_MODEL("models/v_mac10.mdl");
    PRECACHE_MODEL("models/w_mac10.mdl");
    PRECACHE_SOUND("weapons/mac10-1.wav");
    PRECACHE_SOUND("weapons/mac10_clipout.wav");
    PRECACHE_SOUND("weapons/mac10_clipin.wav");
    PRECACHE_SOUND("weapons/mac10_boltpull.wav");
    this->m_iShell = PRECACHE_MODEL("models/pshell.mdl");
    this->m_usFireMAC10 = PRECACHE_EVENT(1, "events/mac10.sc");
}

/* 1C5BD0: CMAC10_GetItemInfo */
int CMAC10_GetItemInfo(CMAC10 *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "45acp";
    p->iMaxAmmo1 = MAX_AMMO_45ACP;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = MAC10_MAX_CLIP;
    p->iPosition = 13;
    p->iId = this->base.m_iId = WEAPON_MAC10;
    p->iWeight = MAC10_WEIGHT;
    return 1;
}

/* 1C5C30: CMAC10_Deploy */
int CMAC10_Deploy(CMAC10 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.15f;
    w->m_bDelayFire = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_mac10.mdl", "models/p_mac10.mdl", MAC10_DRAW, "onehanded", UseDecrement(w) != 0);
}

/* 1C5C80: CMAC10_DeployViewModel (Xbox-only virtual at vtable 0x11C: Deploy with the view model only) */
int CMAC10_DeployViewModel(CMAC10 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.15f;
    w->m_bDelayFire = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_mac10.mdl", MAC10_DRAW, UseDecrement(w) != 0);
}

void CMAC10_MAC10Fire(CMAC10 *this, float flSpread, float flCycleTime);

/* 1C5CC0: CMAC10_PrimaryAttack */
void CMAC10_PrimaryAttack(CMAC10 *this)
{
    if (!(this->base.m_pPlayer->pev->flags & FL_ONGROUND)) CMAC10_MAC10Fire(this, (float)(0.375 * this->base.m_flAccuracy), 0.07f);
    else CMAC10_MAC10Fire(this, (float)(0.03 * this->base.m_flAccuracy), 0.07f);
}

/* 1C5D00: CMAC10_MAC10Fire */
void CMAC10_MAC10Fire(CMAC10 *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    W_FireStart(w);
    w->m_bDelayFire = 1;
    w->m_flAccuracy = (float)((xreal)(w->m_iShotsFired * w->m_iShotsFired * w->m_iShotsFired / 200) + 0.6);
    if (w->m_flAccuracy > 1.65) w->m_flAccuracy = 1.65f;
    if (W_ClipEmpty(w, 0.2f)) return;
    W_ShotEffects(w);
    w->m_pPlayer->m_iWeaponVolume = 600;
    w->m_pPlayer->m_iWeaponFlash = DIM_GUN_FLASH;
    W_ShootBullet(w, flSpread, 29.0f, 9.0f, 1, 0.82f, this->m_usFireMAC10, 0);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 2.0f;
    entvars_t *pev = w->m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CBasePlayerWeapon_KickBack(w, 1.3f, 0.55f, 0.4f, 0.05f, 4.75f, 3.75f, 5);
    else if (Length2D(pev->velocity) > 0) CBasePlayerWeapon_KickBack(w, 0.9f, 0.45f, 0.25f, 0.035f, 3.5f, 2.75f, 7);
    else if (pev->flags & FL_DUCKING) CBasePlayerWeapon_KickBack(w, 0.75f, 0.4f, 0.175f, 0.03f, 2.75f, 2.5f, 10);
    else CBasePlayerWeapon_KickBack(w, 0.775f, 0.425f, 0.2f, 0.03f, 3.0f, 2.75f, 9);
}

/* 1C6100: CMAC10_Reload */
void CMAC10_Reload(CMAC10 *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_45acp <= 0) return;
    if (CBasePlayerWeapon_DefaultReload(w, MAC10_MAX_CLIP, MAC10_RELOAD, 3.15f)) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
        w->m_flAccuracy = 0.0f;
        w->m_iShotsFired = 0;
    }
}

/* 1C6160: CMAC10_WeaponIdle (also the UMP45's) */
void CMAC10_WeaponIdle(CMAC10 *this)
{
    CBasePlayerWeapon *w = &this->base;
    ResetEmptySound(w);
    if (w->m_flTimeWeaponIdle > 0.0f) return;
    w->m_flTimeWeaponIdle = 20.0f;
    SendWeaponAnim(w, MAC10_IDLE1, UseDecrement(w) != 0);
}

/* 1C61B0: weapon_mac10 (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_mac10(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CMAC10, CMAC10_vtable)
}
