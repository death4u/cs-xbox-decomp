/* wpn_g3sg1.c - CG3SG1 (decompiled from default.xbe; regamedll wpn_g3sg1.cpp) */
#include "cs_weapons.h"

typedef struct CG3SG1 {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    unsigned short m_usFireG3SG1; /* 164 */
} CG3SG1;
#define WEAPON_G3SG1 24
#define G3SG1_MAX_CLIP 20
#define G3SG1_DEFAULT_GIVE 20
#define G3SG1_WEIGHT 20
#define MAX_AMMO_762NATO 90
enum { G3SG1_IDLE, G3SG1_SHOOT, G3SG1_SHOOT2, G3SG1_RELOAD, G3SG1_DRAW };
GLOBAL(void *, CG3SG1_vtable[]);    /* 35AC98 */

/* 1BE3F0: CG3SG1_Spawn */
void CG3SG1_Spawn(CG3SG1 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_g3sg1");
    Precache(w);
    w->m_iId = WEAPON_G3SG1;
    SET_MODEL(w->pev->pContainingEntity, "models/w_g3sg1.mdl");
    w->m_iDefaultAmmo = G3SG1_DEFAULT_GIVE;
    CBasePlayerWeapon_FallInit(w);
}

/* 1BE450: CG3SG1_Precache */
void CG3SG1_Precache(CG3SG1 *this)
{
    PRECACHE_MODEL("models/v_g3sg1.mdl");
    PRECACHE_MODEL("models/w_g3sg1.mdl");
    PRECACHE_SOUND("weapons/g3sg1-1.wav");
    PRECACHE_SOUND("weapons/g3sg1_slide.wav");
    PRECACHE_SOUND("weapons/g3sg1_clipin.wav");
    PRECACHE_SOUND("weapons/g3sg1_clipout.wav");
    PRECACHE_SOUND("weapons/zoom.wav");
    this->base.m_iShellId = this->m_iShell = PRECACHE_MODEL("models/rshell.mdl");
    this->m_usFireG3SG1 = PRECACHE_EVENT(1, "events/g3sg1.sc");
}

/* 1BE560: CG3SG1_GetItemInfo */
int CG3SG1_GetItemInfo(CG3SG1 *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "762Nato";
    p->iMaxAmmo1 = MAX_AMMO_762NATO;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = G3SG1_MAX_CLIP;
    p->iPosition = 3;
    p->iId = this->base.m_iId = WEAPON_G3SG1;
    p->iWeight = G3SG1_WEIGHT;
    return 1;
}

/* 1BE5C0: CG3SG1_Deploy */
int CG3SG1_Deploy(CG3SG1 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.2f;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_g3sg1.mdl", "models/p_g3sg1.mdl", G3SG1_DRAW, "mp5", UseDecrement(w) != 0);
}

/* 1BE600: CG3SG1_DeployViewModel */
int CG3SG1_DeployViewModel(CG3SG1 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.2f;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_g3sg1.mdl", G3SG1_DRAW, UseDecrement(w) != 0);
}

void CG3SG1_G3SG1Fire(CG3SG1 *this, float flSpread, float flCycleTime);

/* 1BE630: CG3SG1_PrimaryAttack */
void CG3SG1_PrimaryAttack(CG3SG1 *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CG3SG1_G3SG1Fire(this, (float)((1.0f - (xreal)w->m_flAccuracy) * 0.45), 0.25f);
    else if (Length2D(pev->velocity) > 0) CG3SG1_G3SG1Fire(this, 0.15f, 0.25f);
    else if (pev->flags & FL_DUCKING) CG3SG1_G3SG1Fire(this, (float)((1.0f - (xreal)w->m_flAccuracy) * 0.035), 0.25f);
    else CG3SG1_G3SG1Fire(this, (float)((1.0f - (xreal)w->m_flAccuracy) * 0.055), 0.25f);
}

/* 1BE6E0: CG3SG1_G3SG1Fire */
void CG3SG1_G3SG1Fire(CG3SG1 *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    W_FireStart(w);
    if (w->m_pPlayer->pev->fov == 90.0f) flSpread = (float)(flSpread + 0.025);   /* unscoped */
    W_SniperAccuracy(w, 0.3, 0.55, 0.98);
    if (W_ClipEmpty(w, 0.2f)) return;
    W_ShotEffects(w);
    w->m_pPlayer->m_iWeaponVolume = BIG_EXPLOSION_VOLUME;
    w->m_pPlayer->m_iWeaponFlash = NORMAL_GUN_FLASH;
    W_ShootBullet(w, flSpread, 60.0f, 11.0f, 3, 0.98f, this->m_usFireG3SG1, 0);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 1.8f;
    W_SniperPunch(w, 2.75f, 3.25f, -1.25f, 1.5f);
}

/* 1BEA80: CG3SG1_Reload */
void CG3SG1_Reload(CG3SG1 *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_762nato <= 0) return;
    if (!CBasePlayerWeapon_DefaultReload(w, G3SG1_MAX_CLIP, G3SG1_RELOAD, 3.5f)) return;
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
    w->m_flAccuracy = 0.2f;
    if (w->m_pPlayer->pev->fov != 90.0f) {
        w->m_pPlayer->pev->fov = 15.0f;
        w->m_pPlayer->m_iFOV = 15;
        SecondaryAttack(w);
    }
}

/* 1BEB10: CG3SG1_WeaponIdle (also the SG550's) */
void CG3SG1_WeaponIdle(CG3SG1 *this)
{
    CBasePlayerWeapon *w = &this->base;
    ResetEmptySound(w);
    if (w->m_flTimeWeaponIdle > 0.0f) return;
    if (w->m_iClip) {
        w->m_flTimeWeaponIdle = 60.0f;
        SendWeaponAnim(w, G3SG1_IDLE, UseDecrement(w) != 0);
    }
}

/* 1BEB70: weapon_g3sg1 (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_g3sg1(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CG3SG1, CG3SG1_vtable)
}
