/* wpn_awp.c - CAWP (decompiled from default.xbe; regamedll wpn_awp.cpp) */
#include "cs_weapons.h"

typedef struct CAWP {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    unsigned short m_usFireAWP; /* 164 */
} CAWP;
#define WEAPON_AWP 18
#define AWP_MAX_CLIP 10
#define AWP_DEFAULT_GIVE 10
#define AWP_WEIGHT 30
#define MAX_AMMO_338MAGNUM 30
enum { AWP_IDLE, AWP_SHOOT, AWP_SHOOT2, AWP_SHOOT3, AWP_RELOAD, AWP_DRAW };
GLOBAL(void *, CAWP_vtable[]);      /* 35BA20 */

/* 1C1630: CAWP_Spawn.  Xbox: sets the fields 0F8..10C as the scout does. */
void CAWP_Spawn(CAWP *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_awp");
    Precache(w);
    w->m_iId = WEAPON_AWP;
    SET_MODEL(w->pev->pContainingEntity, "models/w_awp.mdl");
    w->m_iDefaultAmmo = AWP_DEFAULT_GIVE;
    w->m_flXboxF8 = 8.0f;
    w->m_flXboxFC = 12.0f;
    w->m_flXbox100 = 0.0f;
    w->m_flXbox104 = 0.0f;
    w->m_flXbox108 = 16.0f;
    w->m_flXbox10C = 0.0f;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C16D0: CAWP_Precache */
void CAWP_Precache(CAWP *this)
{
    PRECACHE_MODEL("models/v_awp.mdl");
    PRECACHE_MODEL("models/w_awp.mdl");
    PRECACHE_SOUND("weapons/awp1.wav");
    PRECACHE_SOUND("weapons/boltpull1.wav");
    PRECACHE_SOUND("weapons/boltup.wav");
    PRECACHE_SOUND("weapons/boltdown.wav");
    PRECACHE_SOUND("weapons/zoom.wav");
    PRECACHE_SOUND("weapons/awp_deploy.wav");
    PRECACHE_SOUND("weapons/awp_clipin.wav");
    PRECACHE_SOUND("weapons/awp_clipout.wav");
    this->base.m_iShellId = this->m_iShell = PRECACHE_MODEL("models/rshell_big.mdl");
    this->m_usFireAWP = PRECACHE_EVENT(1, "events/awp.sc");
}

/* 1C1830: CAWP_GetItemInfo */
int CAWP_GetItemInfo(CAWP *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "338Magnum";
    p->iMaxAmmo1 = MAX_AMMO_338MAGNUM;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = AWP_MAX_CLIP;
    p->iPosition = 2;
    p->iId = this->base.m_iId = WEAPON_AWP;
    p->iWeight = AWP_WEIGHT;
    return 1;
}

/* 1C1890: CAWP_Deploy */
int CAWP_Deploy(CAWP *this)
{
    CBasePlayerWeapon *w = &this->base;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_awp.mdl", "models/p_awp.mdl", AWP_DRAW, "rifle", UseDecrement(w) != 0);
}

/* 1C18C0: CAWP_DeployViewModel */
int CAWP_DeployViewModel(CAWP *this)
{
    CBasePlayerWeapon *w = &this->base;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_awp.mdl", AWP_DRAW, UseDecrement(w) != 0);
}

/* 1C18E0: CAWP_SecondaryAttack: zoom 90 -> 40 -> 10 -> 90 */
void CAWP_SecondaryAttack(CAWP *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->m_iFOV == 90) {
        w->m_pPlayer->m_iFOV = 40;
        w->m_pPlayer->pev->fov = 40.0f;
    } else if (w->m_pPlayer->m_iFOV == 40) {
        w->m_pPlayer->m_iFOV = 10;
        w->m_pPlayer->pev->fov = 10.0f;
    } else {
        w->m_pPlayer->m_iFOV = 90;
        w->m_pPlayer->pev->fov = 90.0f;
    }
    ResetMaxSpeed(w->m_pPlayer);
    EMIT_SOUND(w->m_pPlayer->pev->pContainingEntity, CHAN_ITEM, "weapons/zoom.wav", 0.2f, 2.4f);
    w->m_flNextSecondaryAttack = 0.25f;
}

void CAWP_AWPFire(CAWP *this, float flSpread, float flCycleTime);

/* 1C19B0: CAWP_PrimaryAttack */
void CAWP_PrimaryAttack(CAWP *this)
{
    entvars_t *pev = this->base.m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CAWP_AWPFire(this, 0.85f, 1.45f);
    else if (Length2D(pev->velocity) > 140.0f) CAWP_AWPFire(this, 0.25f, 1.45f);
    else if (Length2D(pev->velocity) > 10.0f) CAWP_AWPFire(this, 0.1f, 1.45f);
    else if (pev->flags & FL_DUCKING) CAWP_AWPFire(this, 0.0f, 1.45f);
    else CAWP_AWPFire(this, 0.001f, 1.45f);
}

/* 1C1A60: CAWP_AWPFire.  The event gets the pitch punch twice (no yaw). */
void CAWP_AWPFire(CAWP *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    W_FireStart(w);
    if (w->m_pPlayer->pev->fov != 90.0f) {
        /* zoomed: zoom out for the shot, back in afterwards */
        w->m_pPlayer->m_bResumeZoom = 1;
        w->m_pPlayer->m_iLastZoom = w->m_pPlayer->m_iFOV;
        w->m_pPlayer->m_iFOV = 90;
        w->m_pPlayer->pev->fov = 90.0f;
    } else flSpread = (float)(flSpread + 0.08);
    if (w->m_iClip <= 0) {
        if (w->m_fFireOnEmpty) {
            PlayEmptySound(w);
            w->m_flNextPrimaryAttack = 0.2f;
            w->m_pPlayer->m_bResumeZoom = 0;
            w->m_pPlayer->m_iLastZoom = 90;
        }
        return;
    }
    W_ShotEffects(w);
    w->m_pPlayer->m_flEjectBrass = (float)(gpGlobals->time + 0.55);
    w->m_pPlayer->m_iWeaponVolume = BIG_EXPLOSION_VOLUME;
    w->m_pPlayer->m_iWeaponFlash = NORMAL_GUN_FLASH;
    W_ShootBulletEx(w, flSpread, 115.0f, 10.0f, 3, 0.99f, this->m_usFireAWP, 0, 0, 1.0, 0.0f, 1, 1);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 2.0f;
    w->m_pPlayer->pev->punchangle[0] -= 2.0f;
}

/* 1C1DB0: CAWP_Reload */
void CAWP_Reload(CAWP *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_338mag <= 0) return;
    if (!CBasePlayerWeapon_DefaultReload(w, AWP_MAX_CLIP, AWP_RELOAD, 2.5f)) return;
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
    if (w->m_pPlayer->pev->fov != 90.0f) {
        w->m_pPlayer->m_iFOV = 10;
        w->m_pPlayer->pev->fov = 10.0f;
        SecondaryAttack(w);
    }
}

/* 1C1E40: weapon_awp (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_awp(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CAWP, CAWP_vtable)
}
