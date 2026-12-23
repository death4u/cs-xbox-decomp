/* wpn_famas.c - CFamas (decompiled from default.xbe; regamedll wpn_famas.cpp) */
#include "cs_weapons_w7.h"

typedef struct CFamas {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    int iShellOn;               /* 164 */
} CFamas;
#define WEAPON_FAMAS 15
#define FAMAS_MAX_CLIP 25
#define FAMAS_DEFAULT_GIVE 25
#define FAMAS_WEIGHT 75
#define MAX_AMMO_556NATO_X 75   /* the Xbox build's GetItemInfo */
enum { FAMAS_IDLE1, FAMAS_RELOAD, FAMAS_DRAW, FAMAS_SHOOT1, FAMAS_SHOOT2, FAMAS_SHOOT3 };
GLOBAL(void *, CFamas_vtable[]);    /* 359D60 */

/* 1C73C0: CFamas_Spawn */
void CFamas_Spawn(CFamas *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_famas");
    Precache(w);
    w->m_iId = WEAPON_FAMAS;
    SET_MODEL(w->pev->pContainingEntity, "models/w_famas.mdl");
    w->m_iDefaultAmmo = FAMAS_DEFAULT_GIVE;
    w->m_flXbox158 = 0;
    w->m_iFamasShotsFired = 0;
    w->m_flFamasShoot = 0;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C7440: CFamas_Precache */
void CFamas_Precache(CFamas *this)
{
    PRECACHE_MODEL("models/v_famas.mdl");
    PRECACHE_MODEL("models/w_famas.mdl");
    PRECACHE_SOUND("weapons/famas-1.wav");
    PRECACHE_SOUND("weapons/famas-2.wav");
    PRECACHE_SOUND("weapons/famas_clipout.wav");
    PRECACHE_SOUND("weapons/famas_clipin.wav");
    PRECACHE_SOUND("weapons/famas_boltpull.wav");
    PRECACHE_SOUND("weapons/famas_boltslap.wav");
    PRECACHE_SOUND("weapons/famas_forearm.wav");
    PRECACHE_SOUND("weapons/famas-burst.wav");
    this->m_iShell = PRECACHE_MODEL("models/rshell.mdl");
    this->base.m_usFireFamas = PRECACHE_EVENT(1, "events/famas.sc");
}

/* 1C75A0: CFamas_GetItemInfo */
int CFamas_GetItemInfo(CFamas *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "556Nato";
    p->iMaxAmmo1 = MAX_AMMO_556NATO_X;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = FAMAS_MAX_CLIP;
    p->iPosition = 18;
    p->iId = this->base.m_iId = WEAPON_FAMAS;
    p->iWeight = FAMAS_WEIGHT;
    return 1;
}

/* 1C7600: CFamas_Deploy */
int CFamas_Deploy(CFamas *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_iShotsFired = 0;
    w->m_iFamasShotsFired = 0;
    w->m_flFamasShoot = 0;
    w->m_flAccuracy = 0.2f;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_famas.mdl", "models/p_famas.mdl", FAMAS_DRAW, "carbine", UseDecrement(w) != 0);
}

/* 1C7660: CFamas_DeployViewModel */
int CFamas_DeployViewModel(CFamas *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_iShotsFired = 0;
    w->m_iFamasShotsFired = 0;
    w->m_flFamasShoot = 0;
    w->m_flAccuracy = 0.2f;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_famas.mdl", FAMAS_DRAW, UseDecrement(w) != 0);
}

/* 1C76B0: CFamas_SecondaryAttack: switch burst / full automatic */
void CFamas_SecondaryAttack(CFamas *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (!(w->m_iWeaponState & WPNSTATE_FAMAS_BURST_MODE)) {
        W_CenterPrint(w, "#Switch_To_BurstFire");
        w->m_iWeaponState |= WPNSTATE_FAMAS_BURST_MODE;
    } else {
        W_CenterPrint(w, "#Switch_To_FullAuto");
        w->m_iWeaponState &= ~WPNSTATE_FAMAS_BURST_MODE;
    }
    w->m_flNextSecondaryAttack = 0.3f;
}

void CFamas_FamasFire(CFamas *this, float flSpread, float flCycleTime, int bFireBurst);

/* 1C7770: CFamas_PrimaryAttack */
void CFamas_PrimaryAttack(CFamas *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    if (pev->waterlevel == 3) {
        PlayEmptySound(w);
        w->m_flNextPrimaryAttack = 0.15f;
        return;
    }
    int bFireBurst = (w->m_iWeaponState & WPNSTATE_FAMAS_BURST_MODE) != 0;
    if (!(pev->flags & FL_ONGROUND)) CFamas_FamasFire(this, (float)(w->m_flAccuracy * 0.3 + 0.03), 0.0825f, bFireBurst);
    else if (Length2D(pev->velocity) > 140.0f) CFamas_FamasFire(this, (float)(w->m_flAccuracy * 0.07 + 0.03), 0.0825f, bFireBurst);
    else CFamas_FamasFire(this, (float)(w->m_flAccuracy * 0.02), 0.0825f, bFireBurst);
}

/* 1C7850: CFamas_FamasFire */
void CFamas_FamasFire(CFamas *this, float flSpread, float flCycleTime, int bFireBurst)
{
    CBasePlayerWeapon *w = &this->base;
    if (bFireBurst) {
        w->m_iFamasShotsFired = 0;
        flCycleTime = 0.55f;
    } else {
        flSpread = (float)(flSpread + 0.01);
    }
    w->m_iShotsFired++;
    if (!bFireBurst) {
        float autoaim[3];
        CBasePlayer_GetAutoaimVector(w->m_pPlayer, autoaim, (float)(sv_bulletassist.value * AUTOAIM_5DEGREES));
    }
    w->m_bDelayFire = 1;
    xreal acc = (xreal)(w->m_iShotsFired * w->m_iShotsFired * w->m_iShotsFired / 215) + 0.3;
    w->m_flAccuracy = (float)acc;
    if (acc > 1.0f) w->m_flAccuracy = 1.0f;
    if (W_ClipEmpty(w, 0.2f)) return;
    W_ShotEffects(w);
    w->m_pPlayer->m_iWeaponVolume = 600;
    w->m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
    W_ShootBulletP(w, flSpread, 30.0f, 12.0f, 2, 0.96f, w->m_usFireFamas, 0, 0, 10000000.0f);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 1.1f;
    entvars_t *pev = w->m_pPlayer->pev;
    if (Length2D(pev->velocity) > 0) CBasePlayerWeapon_KickBack(w, 1.0f, 0.45f, 0.275f, 0.05f, 4.0f, 2.5f, 7);
    else if (!(pev->flags & FL_ONGROUND)) CBasePlayerWeapon_KickBack(w, 1.25f, 0.45f, 0.22f, 0.18f, 5.5f, 4.0f, 5);
    else if (pev->flags & FL_DUCKING) CBasePlayerWeapon_KickBack(w, 0.575f, 0.325f, 0.2f, 0.011f, 3.25f, 2.0f, 8);
    else CBasePlayerWeapon_KickBack(w, 0.625f, 0.375f, 0.25f, 0.0125f, 3.5f, 2.25f, 8);
    if (bFireBurst == 1) {
        w->m_fBurstSpread = flSpread;
        w->m_flFamasShoot = (float)(w->m_flXbox158 * 0.5f + gpGlobals->time);
        w->m_iFamasShotsFired++;
    }
}

/* 1C7CB0: CFamas_Reload */
void CFamas_Reload(CFamas *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_556nato <= 0) return;
    if (!CBasePlayerWeapon_DefaultReload(w, FAMAS_MAX_CLIP, FAMAS_RELOAD, 3.3f)) return;
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
    if (w->m_pPlayer->m_iFOV != 90) SecondaryAttack(w);
    w->m_flAccuracy = 0;
    w->m_iShotsFired = 0;
    w->m_bDelayFire = 0;
}

/* 1C7D20: weapon_famas (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_famas(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CFamas, CFamas_vtable)
}
