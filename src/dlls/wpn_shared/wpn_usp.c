/* wpn_usp.c - CUSP (decompiled from default.xbe; regamedll wpn_usp.cpp, without the shield) */
#include "cs_weapons.h"

typedef struct CUSP {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    unsigned short m_usFireUSP; /* 164 */
} CUSP;
#define WEAPON_USP 16
#define USP_MAX_CLIP 12
#define USP_DEFAULT_GIVE 12
#define USP_WEIGHT 5
#define MAX_AMMO_45ACP 100
enum { USP_IDLE, USP_SHOOT1, USP_SHOOT2, USP_SHOOT3, USP_SHOOT_EMPTY, USP_RELOAD, USP_DRAW, USP_ATTACH_SILENCER,
       USP_UNSIL_IDLE, USP_UNSIL_SHOOT1, USP_UNSIL_SHOOT2, USP_UNSIL_SHOOT3, USP_UNSIL_SHOOT_EMPTY, USP_UNSIL_RELOAD,
       USP_UNSIL_DRAW, USP_DETACH_SILENCER };
GLOBAL(void *, CUSP_vtable[]);      /* 35CCC8 */

/* 1C02A0: CUSP_Spawn */
void CUSP_Spawn(CUSP *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_usp");
    Precache(w);
    w->m_iId = WEAPON_USP;
    SET_MODEL(w->pev->pContainingEntity, "models/w_usp.mdl");
    w->m_iDefaultAmmo = USP_DEFAULT_GIVE;
    w->m_flAccuracy = 0.92f;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C0310: CUSP_Precache */
void CUSP_Precache(CUSP *this)
{
    PRECACHE_MODEL("models/v_usp.mdl");
    PRECACHE_MODEL("models/w_usp.mdl");
    PRECACHE_SOUND("weapons/usp1.wav");
    PRECACHE_SOUND("weapons/usp2.wav");
    PRECACHE_SOUND("weapons/usp_unsil-1.wav");
    PRECACHE_SOUND("weapons/usp_clipout.wav");
    PRECACHE_SOUND("weapons/usp_clipin.wav");
    PRECACHE_SOUND("weapons/usp_silencer_on.wav");
    PRECACHE_SOUND("weapons/usp_silencer_off.wav");
    PRECACHE_SOUND("weapons/usp_sliderelease.wav");
    PRECACHE_SOUND("weapons/usp_slideback.wav");
    this->m_iShell = PRECACHE_MODEL("models/pshell.mdl");
    this->m_usFireUSP = PRECACHE_EVENT(1, "events/usp.sc");
}

/* 1C0490: CUSP_GetItemInfo */
int CUSP_GetItemInfo(CUSP *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "45ACP";
    p->iMaxAmmo1 = MAX_AMMO_45ACP;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = USP_MAX_CLIP;
    p->iSlot = 1;
    p->iPosition = 4;
    p->iId = this->base.m_iId = WEAPON_USP;
    p->iWeight = USP_WEIGHT;
    return 1;
}

/* 1C04F0: CUSP_Deploy */
int CUSP_Deploy(CUSP *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.92f;
    w->m_fMaxSpeed = 250.0f;
    if (w->m_iWeaponState & WPNSTATE_USP_SILENCED)
        return CBasePlayerWeapon_DefaultDeploy(w, "models/v_usp.mdl", "models/p_usp.mdl", USP_DRAW, "onehanded", UseDecrement(w) != 0);
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_usp.mdl", "models/p_usp.mdl", USP_UNSIL_DRAW, "onehanded", UseDecrement(w) != 0);
}

/* 1C0560: CUSP_DeployViewModel */
int CUSP_DeployViewModel(CUSP *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.92f;
    w->m_fMaxSpeed = 250.0f;
    if (w->m_iWeaponState & WPNSTATE_USP_SILENCED)
        return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_usp.mdl", USP_DRAW, UseDecrement(w) != 0);
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_usp.mdl", USP_UNSIL_DRAW, UseDecrement(w) != 0);
}

/* 1C05C0: CUSP_SecondaryAttack: screw the silencer on or off */
void CUSP_SecondaryAttack(CUSP *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (!(w->m_iWeaponState & WPNSTATE_USP_SILENCED)) {
        w->m_iWeaponState |= WPNSTATE_USP_SILENCED;
        SendWeaponAnim(w, USP_ATTACH_SILENCER, UseDecrement(w) != 0);
        Q_strcpy(w->m_pPlayer->m_szAnimExtention, "onehanded");
    } else {
        w->m_iWeaponState &= ~WPNSTATE_USP_SILENCED;
        SendWeaponAnim(w, USP_DETACH_SILENCER, UseDecrement(w) != 0);
        Q_strcpy(w->m_pPlayer->m_szAnimExtention, "onehanded");
    }
    w->m_flNextSecondaryAttack = w->m_flNextPrimaryAttack = w->m_flTimeWeaponIdle = 3.0f;
}

void CUSP_USPFire(CUSP *this, float flSpread, float flCycleTime);

/* 1C0680: CUSP_PrimaryAttack */
void CUSP_PrimaryAttack(CUSP *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    xreal inacc = 1.0f - (xreal)w->m_flAccuracy;
    if (w->m_iWeaponState & WPNSTATE_USP_SILENCED) {
        if (!(pev->flags & FL_ONGROUND)) CUSP_USPFire(this, (float)(inacc * 1.3), 0.225f);
        else if (Length2D(pev->velocity) > 0) CUSP_USPFire(this, (float)(inacc * 0.25), 0.225f);
        else if (pev->flags & FL_DUCKING) CUSP_USPFire(this, (float)(inacc * 0.125), 0.225f);
        else CUSP_USPFire(this, (float)(inacc * 0.15), 0.225f);
    } else {
        if (!(pev->flags & FL_ONGROUND)) CUSP_USPFire(this, (float)(inacc * 1.2), 0.225f);
        else if (Length2D(pev->velocity) > 0) CUSP_USPFire(this, (float)(inacc * 0.225), 0.225f);
        else if (pev->flags & FL_DUCKING) CUSP_USPFire(this, (float)(inacc * 0.08), 0.225f);
        else CUSP_USPFire(this, (float)(inacc * 0.1), 0.225f);
    }
}

/* 1C07E0: CUSP_USPFire.  Semi-automatic: one shot per trigger pull. */
void CUSP_USPFire(CUSP *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    flCycleTime = (float)(flCycleTime - 0.075);
    W_FireStart(w);
    if (w->m_iShotsFired > 1) return;
    if (w->m_flLastFire == 0.0f) w->m_flLastFire = gpGlobals->time;
    else {
        xreal acc = w->m_flAccuracy - (0.3 - ((xreal)gpGlobals->time - w->m_flLastFire)) * 0.275;
        w->m_flAccuracy = (float)acc;
        if (acc > 0.92) w->m_flAccuracy = 0.92f;
        else if (acc < 0.6) w->m_flAccuracy = 0.6f;
        w->m_flLastFire = gpGlobals->time;
    }
    if (W_ClipEmpty(w, 0.2f)) return;
    w->m_iClip--;
    w->m_flNextSecondaryAttack = w->m_flNextPrimaryAttack = flCycleTime;
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_ATTACK1);
    w->m_pPlayer->m_iWeaponVolume = BIG_EXPLOSION_VOLUME;
    w->m_pPlayer->m_iWeaponFlash = DIM_GUN_FLASH;
    int silenced = w->m_iWeaponState & WPNSTATE_USP_SILENCED;
    if (!silenced) w->m_pPlayer->pev->effects |= EF_MUZZLEFLASH;
    W_ShootBulletEx(w, flSpread, silenced ? 30.0f : 34.0f, 9.0f, 1, 0.79f, this->m_usFireUSP, w->m_iClip == 0, silenced, 1.0, 4096.0f, 1, 0);
    w->m_flTimeWeaponIdle = 2.0f;
    if (!g_bClientWeapons) w->m_pPlayer->pev->punchangle[0] -= 2.0f;
}

/* 1C0CA0: CUSP_Reload */
void CUSP_Reload(CUSP *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_45acp <= 0) return;
    int anim = (w->m_iWeaponState & WPNSTATE_USP_SILENCED) ? USP_RELOAD : USP_UNSIL_RELOAD;
    if (CBasePlayerWeapon_DefaultReload(w, USP_MAX_CLIP, anim, 2.7f)) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
        w->m_flAccuracy = 0.92f;
    }
}

/* 1C0D00: CUSP_WeaponIdle */
void CUSP_WeaponIdle(CUSP *this)
{
    CBasePlayerWeapon *w = &this->base;
    ResetEmptySound(w);
    if (w->m_flTimeWeaponIdle > 0.0f) return;
    if (w->m_iClip) {
        int anim = (w->m_iWeaponState & WPNSTATE_USP_SILENCED) ? USP_IDLE : USP_UNSIL_IDLE;
        w->m_flTimeWeaponIdle = 60.0f;
        SendWeaponAnim(w, anim, UseDecrement(w) != 0);
    }
}

/* 1C0D70: weapon_usp (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_usp(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CUSP, CUSP_vtable)
}
