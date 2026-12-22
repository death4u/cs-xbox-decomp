/* wpn_tmp.c - CTMP (decompiled from default.xbe; regamedll wpn_tmp.cpp) */
#include "cs_weapons.h"

typedef struct CTMP {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    int iShellOn;               /* 164 */
    unsigned short m_usFireTMP; /* 168 */
} CTMP;
#define WEAPON_TMP 23
#define TMP_MAX_CLIP 30
#define TMP_DEFAULT_GIVE 30
#define TMP_WEIGHT 25
#define MAX_AMMO_9MM 120
enum { TMP_IDLE1, TMP_RELOAD, TMP_DRAW, TMP_SHOOT1, TMP_SHOOT2, TMP_SHOOT3 };
GLOBAL(void *, CTMP_vtable[]);      /* 35A420 */

/* 1C3A80: CTMP_Spawn.  The Xbox build also sets the classname. */
void CTMP_Spawn(CTMP *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_tmp");
    Precache(w);
    w->m_iId = WEAPON_TMP;
    SET_MODEL(w->pev->pContainingEntity, "models/w_tmp.mdl");
    w->m_iDefaultAmmo = TMP_DEFAULT_GIVE;
    w->m_flAccuracy = 0.2f;
    w->m_iShotsFired = 0;
    w->m_bDelayFire = 0;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C3B00: CTMP_Precache */
void CTMP_Precache(CTMP *this)
{
    PRECACHE_MODEL("models/v_tmp.mdl");
    PRECACHE_MODEL("models/w_tmp.mdl");
    PRECACHE_SOUND("weapons/tmp-1.wav");
    PRECACHE_SOUND("weapons/tmp-2.wav");
    this->m_iShell = PRECACHE_MODEL("models/pshell.mdl");
    this->m_usFireTMP = PRECACHE_EVENT(1, "events/tmp.sc");
}

/* 1C3BC0: CTMP_GetItemInfo */
int CTMP_GetItemInfo(CTMP *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "9mm";
    p->iMaxAmmo1 = MAX_AMMO_9MM;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = TMP_MAX_CLIP;
    p->iPosition = 11;
    p->iId = this->base.m_iId = WEAPON_TMP;
    p->iWeight = TMP_WEIGHT;
    return 1;
}

/* 1C3C20: CTMP_Deploy */
int CTMP_Deploy(CTMP *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_iShotsFired = 0;
    w->m_flAccuracy = 0.2f;
    w->m_bDelayFire = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_tmp.mdl", "models/p_tmp.mdl", TMP_DRAW, "onehanded", UseDecrement(w) != 0);
}

/* 1C3C70: CTMP_DeployViewModel (Xbox-only virtual at vtable 0x11C: Deploy with the view model only) */
int CTMP_DeployViewModel(CTMP *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_iShotsFired = 0;
    w->m_flAccuracy = 0.2f;
    w->m_bDelayFire = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_tmp.mdl", TMP_DRAW, UseDecrement(w) != 0);
}

void CTMP_TMPFire(CTMP *this, float flSpread, float flCycleTime);

/* 1C3CC0: CTMP_PrimaryAttack */
void CTMP_PrimaryAttack(CTMP *this)
{
    if (!(this->base.m_pPlayer->pev->flags & FL_ONGROUND)) CTMP_TMPFire(this, (float)(0.25 * this->base.m_flAccuracy), 0.07f);
    else CTMP_TMPFire(this, (float)(0.03 * this->base.m_flAccuracy), 0.07f);
}

/* 1C3D00: CTMP_TMPFire.  Silenced: no muzzle flash, no gun flash. */
void CTMP_TMPFire(CTMP *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    W_FireStart(w);
    w->m_bDelayFire = 1;
    w->m_flAccuracy = (float)((xreal)(w->m_iShotsFired * w->m_iShotsFired * w->m_iShotsFired / 200) + 0.55);
    if (w->m_flAccuracy > 1.4) w->m_flAccuracy = 1.4f;
    if (W_ClipEmpty(w, 0.2f)) return;
    w->m_iClip--;
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_ATTACK1);
    w->m_pPlayer->m_iWeaponVolume = 600;
    W_ShootBullet(w, flSpread, 20.0f, 1.0f, 1, 0.85f, this->m_usFireTMP, 5);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 2.0f;
    entvars_t *pev = w->m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CBasePlayerWeapon_KickBack(w, 1.1f, 0.5f, 0.35f, 0.045f, 4.5f, 3.5f, 6);
    else if (Length2D(pev->velocity) > 0) CBasePlayerWeapon_KickBack(w, 0.8f, 0.4f, 0.2f, 0.03f, 3.0f, 2.5f, 7);
    else if (pev->flags & FL_DUCKING) CBasePlayerWeapon_KickBack(w, 0.7f, 0.35f, 0.125f, 0.025f, 2.5f, 2.0f, 10);
    else CBasePlayerWeapon_KickBack(w, 0.725f, 0.375f, 0.15f, 0.025f, 2.75f, 2.25f, 9);
}

/* 1C40D0: CTMP_Reload */
void CTMP_Reload(CTMP *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_9mm <= 0) return;
    if (CBasePlayerWeapon_DefaultReload(w, TMP_MAX_CLIP, TMP_RELOAD, 2.12f)) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
        w->m_flAccuracy = 0.2f;
        w->m_iShotsFired = 0;
    }
}

/* 1C4130: weapon_tmp (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_tmp(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CTMP, CTMP_vtable)
}
