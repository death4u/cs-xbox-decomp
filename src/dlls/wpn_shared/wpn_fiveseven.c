/* wpn_fiveseven.c - CFiveSeven (decompiled from default.xbe; regamedll wpn_fiveseven.cpp) */
#include "cs_weapons.h"

typedef struct CFiveSeven {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    unsigned short m_usFireFiveSeven; /* 164 */
} CFiveSeven;
#define WEAPON_FIVESEVEN 11
#define FIVESEVEN_MAX_CLIP 20
#define FIVESEVEN_DEFAULT_GIVE 20
#define FIVESEVEN_WEIGHT 5
#define MAX_AMMO_57MM 100
enum { FIVESEVEN_IDLE, FIVESEVEN_SHOOT1, FIVESEVEN_SHOOT2, FIVESEVEN_SHOOT_EMPTY, FIVESEVEN_RELOAD, FIVESEVEN_DRAW };
GLOBAL(void *, CFiveSeven_vtable[]);     /* 35A930 */

/* 1BC650: CFiveSeven_Spawn */
void CFiveSeven_Spawn(CFiveSeven *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_fiveseven");
    Precache(w);
    w->m_iId = WEAPON_FIVESEVEN;
    SET_MODEL(w->pev->pContainingEntity, "models/w_fiveseven.mdl");
    w->m_iDefaultAmmo = FIVESEVEN_DEFAULT_GIVE;
    w->m_flAccuracy = 0.92f;
    CBasePlayerWeapon_FallInit(w);
}

/* 1BC6C0: CFiveSeven_Precache */
void CFiveSeven_Precache(CFiveSeven *this)
{
    PRECACHE_MODEL("models/v_fiveseven.mdl");
    PRECACHE_MODEL("models/w_fiveseven.mdl");
    PRECACHE_SOUND("weapons/fiveseven-1.wav");
    PRECACHE_SOUND("weapons/fiveseven_clipout.wav");
    PRECACHE_SOUND("weapons/fiveseven_clipin.wav");
    PRECACHE_SOUND("weapons/fiveseven_sliderelease.wav");
    PRECACHE_SOUND("weapons/fiveseven_slidepull.wav");
    this->m_iShell = PRECACHE_MODEL("models/pshell.mdl");
    this->m_usFireFiveSeven = PRECACHE_EVENT(1, "events/fiveseven.sc");
}

/* 1BC7D0: CFiveSeven_GetItemInfo */
int CFiveSeven_GetItemInfo(CFiveSeven *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo1 = "57mm";
    p->iMaxAmmo1 = MAX_AMMO_57MM;
    p->pszAmmo2 = 0;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = FIVESEVEN_MAX_CLIP;
    p->iSlot = 1;
    p->iPosition = 6;
    p->iFlags = 0;
    p->iId = this->base.m_iId = WEAPON_FIVESEVEN;
    p->iWeight = FIVESEVEN_WEIGHT;
    return 1;
}

/* 1BC830: CFiveSeven_Deploy */
int CFiveSeven_Deploy(CFiveSeven *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.92f;
    w->m_fMaxSpeed = 250.0f;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_fiveseven.mdl", "models/p_fiveseven.mdl", FIVESEVEN_DRAW, "onehanded", UseDecrement(w) != 0);
}

/* 1BC870: CFiveSeven_DeployViewModel */
int CFiveSeven_DeployViewModel(CFiveSeven *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.92f;
    w->m_fMaxSpeed = 250.0f;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_fiveseven.mdl", FIVESEVEN_DRAW, UseDecrement(w) != 0);
}

void CFiveSeven_FiveSevenFire(CFiveSeven *this, float flSpread, float flCycleTime);

/* 1BC8B0: CFiveSeven_PrimaryAttack */
void CFiveSeven_PrimaryAttack(CFiveSeven *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    xreal inacc = 1.0f - (xreal)w->m_flAccuracy;
    if (!(pev->flags & FL_ONGROUND)) CFiveSeven_FiveSevenFire(this, (float)(inacc * 1.5), 0.2f);
    else if (Length2D(pev->velocity) > 0) CFiveSeven_FiveSevenFire(this, (float)(inacc * 0.255), 0.2f);
    else if (pev->flags & FL_DUCKING) CFiveSeven_FiveSevenFire(this, (float)(inacc * 0.075), 0.2f);
    else CFiveSeven_FiveSevenFire(this, (float)(inacc * 0.15), 0.2f);
}

/* 1BC960: CFiveSeven_FiveSevenFire.  Semi-automatic: one shot per trigger pull. */
void CFiveSeven_FiveSevenFire(CFiveSeven *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    flCycleTime = (float)(flCycleTime - 0.05);
    W_FireStart(w);
    if (w->m_iShotsFired > 1) return;
    if (w->m_flLastFire == 0.0f) w->m_flLastFire = gpGlobals->time;
    else {
        xreal acc = w->m_flAccuracy - (0.275 - ((xreal)gpGlobals->time - w->m_flLastFire)) * 0.25;
        w->m_flAccuracy = (float)acc;
        if (acc > 0.92) w->m_flAccuracy = 0.92f;
        else if (acc < 0.725) w->m_flAccuracy = 0.725f;
        w->m_flLastFire = gpGlobals->time;
    }
    if (W_ClipEmpty(w, 0.2f)) return;
    W_ShotEffects(w);
    w->m_pPlayer->m_iWeaponVolume = BIG_EXPLOSION_VOLUME;
    w->m_pPlayer->m_iWeaponFlash = DIM_GUN_FLASH;
    W_ShootBulletEx(w, flSpread, 20.0f, 14.0f, 1, 0.885f, this->m_usFireFiveSeven, w->m_iClip == 0, 0, 1.0, 4096.0f, 1, 0);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 2.0f;
    w->m_pPlayer->pev->punchangle[0] -= 2.0f;
}

/* 1BCCD0: CFiveSeven_Reload */
void CFiveSeven_Reload(CFiveSeven *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_57mm <= 0) return;
    if (CBasePlayerWeapon_DefaultReload(w, FIVESEVEN_MAX_CLIP, FIVESEVEN_RELOAD, 2.7f)) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
        w->m_flAccuracy = 0.92f;
    }
}

/* 1BCD20: weapon_fiveseven (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_fiveseven(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CFiveSeven, CFiveSeven_vtable)
}
