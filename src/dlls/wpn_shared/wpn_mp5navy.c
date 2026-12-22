/* wpn_mp5navy.c - CMP5N (decompiled from default.xbe; regamedll wpn_mp5navy.cpp) */
#include "cs_weapons_w7.h"

typedef struct CMP5N {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    int iShellOn;               /* 164 */
    unsigned short m_usFireMP5N; /* 168 */
} CMP5N;
#define WEAPON_MP5N 19
#define MP5N_MAX_CLIP 30
#define MP5N_DEFAULT_GIVE 30
#define MP5N_WEIGHT 25
#define MAX_AMMO_9MM 120
enum { MP5N_IDLE1, MP5N_RELOAD, MP5N_DRAW, MP5N_SHOOT1, MP5N_SHOOT2, MP5N_SHOOT3 };
GLOBAL(void *, CMP5N_vtable[]);     /* 35BF38 */

/* 1CA220: CMP5N_Spawn */
void CMP5N_Spawn(CMP5N *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_mp5navy");
    Precache(w);
    w->m_iId = WEAPON_MP5N;
    SET_MODEL(w->pev->pContainingEntity, "models/w_mp5.mdl");
    w->m_iDefaultAmmo = MP5N_DEFAULT_GIVE;
    w->m_flAccuracy = 0;
    w->m_bDelayFire = 0;
    CBasePlayerWeapon_FallInit(w);
}

/* 1CA290: CMP5N_Precache */
void CMP5N_Precache(CMP5N *this)
{
    PRECACHE_MODEL("models/v_mp5.mdl");
    PRECACHE_MODEL("models/w_mp5.mdl");
    PRECACHE_SOUND("weapons/mp5-1.wav");
    PRECACHE_SOUND("weapons/mp5-2.wav");
    PRECACHE_SOUND("weapons/mp5_clipout.wav");
    PRECACHE_SOUND("weapons/mp5_clipin.wav");
    PRECACHE_SOUND("weapons/mp5_slideback.wav");
    this->m_iShell = PRECACHE_MODEL("models/pshell.mdl");
    this->m_usFireMP5N = PRECACHE_EVENT(1, "events/mp5n.sc");
}

/* 1CA3A0: CMP5N_GetItemInfo */
int CMP5N_GetItemInfo(CMP5N *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "9mm";
    p->iMaxAmmo1 = MAX_AMMO_9MM;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = MP5N_MAX_CLIP;
    p->iPosition = 7;
    p->iId = this->base.m_iId = WEAPON_MP5N;
    p->iWeight = MP5N_WEIGHT;
    return 1;
}

/* 1CA400: CMP5N_Deploy */
int CMP5N_Deploy(CMP5N *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0;
    w->m_bDelayFire = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_mp5.mdl", "models/p_mp5.mdl", MP5N_DRAW, "mp5", UseDecrement(w) != 0);
}

/* 1CA450: CMP5N_DeployViewModel */
int CMP5N_DeployViewModel(CMP5N *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0;
    w->m_bDelayFire = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_mp5.mdl", MP5N_DRAW, UseDecrement(w) != 0);
}

void CMP5N_MP5NFire(CMP5N *this, float flSpread, float flCycleTime);

/* 1CA490: CMP5N_PrimaryAttack */
void CMP5N_PrimaryAttack(CMP5N *this)
{
    if (!(this->base.m_pPlayer->pev->flags & FL_ONGROUND)) CMP5N_MP5NFire(this, (float)(0.2 * this->base.m_flAccuracy), 0.075f);
    else CMP5N_MP5NFire(this, (float)(0.04 * this->base.m_flAccuracy), 0.075f);
}

/* 1CA4D0: CMP5N_MP5NFire */
void CMP5N_MP5NFire(CMP5N *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    W_FireStart(w);
    w->m_bDelayFire = 1;
    xreal acc = (xreal)(w->m_iShotsFired * w->m_iShotsFired) * (1.0 / 220.1) + 0.45;
    w->m_flAccuracy = (float)acc;
    if (acc > 0.75) w->m_flAccuracy = 0.75f;
    if (W_ClipEmpty(w, 0.2f)) return;
    W_ShotEffects(w);
    W_ShootBullet(w, flSpread, 26.0f, 1.0f, 1, 0.84f, this->m_usFireMP5N, 0);
    w->m_pPlayer->m_iWeaponVolume = 600;
    w->m_pPlayer->m_iWeaponFlash = DIM_GUN_FLASH;
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 2.0f;
    entvars_t *pev = w->m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CBasePlayerWeapon_KickBack(w, 0.9f, 0.475f, 0.35f, 0.0425f, 5.0f, 3.0f, 6);
    else if (Length2D(pev->velocity) > 0) CBasePlayerWeapon_KickBack(w, 0.5f, 0.275f, 0.2f, 0.03f, 3.0f, 2.0f, 10);
    else if (pev->flags & FL_DUCKING) CBasePlayerWeapon_KickBack(w, 0.225f, 0.15f, 0.1f, 0.015f, 2.0f, 1.0f, 10);
    else CBasePlayerWeapon_KickBack(w, 0.25f, 0.175f, 0.125f, 0.02f, 2.25f, 1.25f, 10);
}

/* 1CA8B0: CMP5N_Reload */
void CMP5N_Reload(CMP5N *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_9mm <= 0) return;
    if (CBasePlayerWeapon_DefaultReload(w, MP5N_MAX_CLIP, MP5N_RELOAD, 2.63f)) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
        w->m_flAccuracy = 0;
        w->m_iShotsFired = 0;
    }
}

/* 1CA910: weapon_mp5navy (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_mp5navy(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CMP5N, CMP5N_vtable)
}
