/* wpn_scout.c - CSCOUT (decompiled from default.xbe; regamedll wpn_scout.cpp) */
#include "cs_weapons.h"

typedef struct CSCOUT {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    unsigned short m_usFireScout; /* 164 */
} CSCOUT;
#define WEAPON_SCOUT 3
#define SCOUT_MAX_CLIP 10
#define SCOUT_DEFAULT_GIVE 10
#define SCOUT_WEIGHT 30
#define MAX_AMMO_762NATO 90
enum { SCOUT_IDLE, SCOUT_SHOOT, SCOUT_SHOOT2, SCOUT_RELOAD, SCOUT_DRAW };
GLOBAL(void *, CSCOUT_vtable[]);    /* 35A270 */

/* 1BF330: CSCOUT_Spawn.  Xbox: sets six more fields (0F8..10C, meaning unknown). */
void CSCOUT_Spawn(CSCOUT *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_scout");
    Precache(w);
    w->m_iId = WEAPON_SCOUT;
    SET_MODEL(w->pev->pContainingEntity, "models/w_scout.mdl");
    w->m_iDefaultAmmo = SCOUT_DEFAULT_GIVE;
    w->m_flXboxF8 = 8.0f;
    w->m_flXboxFC = 12.0f;
    w->m_flXbox100 = 0.0f;
    w->m_flXbox104 = 0.0f;
    w->m_flXbox108 = 16.0f;
    w->m_flXbox10C = 0.0f;
    CBasePlayerWeapon_FallInit(w);
}

/* 1BF3D0: CSCOUT_Precache */
void CSCOUT_Precache(CSCOUT *this)
{
    PRECACHE_MODEL("models/v_scout.mdl");
    PRECACHE_MODEL("models/w_scout.mdl");
    PRECACHE_SOUND("weapons/scout_fire-1.wav");
    PRECACHE_SOUND("weapons/scout_bolt.wav");
    PRECACHE_SOUND("weapons/scout_clipin.wav");
    PRECACHE_SOUND("weapons/scout_clipout.wav");
    PRECACHE_SOUND("weapons/zoom.wav");
    this->base.m_iShellId = this->m_iShell = PRECACHE_MODEL("models/rshell_big.mdl");
    this->m_usFireScout = PRECACHE_EVENT(1, "events/scout.sc");
}

/* 1BF4E0: CSCOUT_GetItemInfo */
int CSCOUT_GetItemInfo(CSCOUT *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "762Nato";
    p->iMaxAmmo1 = MAX_AMMO_762NATO;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = SCOUT_MAX_CLIP;
    p->iPosition = 9;
    p->iId = this->base.m_iId = WEAPON_SCOUT;
    p->iWeight = SCOUT_WEIGHT;
    return 1;
}

/* 1BF540: CSCOUT_Deploy */
int CSCOUT_Deploy(CSCOUT *this)
{
    CBasePlayerWeapon *w = &this->base;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_scout.mdl", "models/p_scout.mdl", SCOUT_DRAW, "rifle", UseDecrement(w) != 0);
}

/* 1BF570: CSCOUT_DeployViewModel */
int CSCOUT_DeployViewModel(CSCOUT *this)
{
    CBasePlayerWeapon *w = &this->base;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_scout.mdl", SCOUT_DRAW, UseDecrement(w) != 0);
}

void CSCOUT_SCOUTFire(CSCOUT *this, float flSpread, float flCycleTime);

/* 1BF590: CSCOUT_PrimaryAttack */
void CSCOUT_PrimaryAttack(CSCOUT *this)
{
    entvars_t *pev = this->base.m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CSCOUT_SCOUTFire(this, 0.2f, 1.25f);
    else if (Length2D(pev->velocity) > 170.0f) CSCOUT_SCOUTFire(this, 0.075f, 1.25f);
    else if (pev->flags & FL_DUCKING) CSCOUT_SCOUTFire(this, 0.0f, 1.25f);
    else CSCOUT_SCOUTFire(this, 0.007f, 1.25f);
}

/* 1BF600: CSCOUT_SCOUTFire.  Unlike the other weapons: no aim assist, no muzzle flash, the event gets the spread
 * offsets x1000. */
void CSCOUT_SCOUTFire(CSCOUT *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->pev->fov != 90.0f) {
        /* zoomed: zoom out for the shot, back in afterwards */
        w->m_pPlayer->m_bResumeZoom = 1;
        w->m_pPlayer->m_iLastZoom = w->m_pPlayer->m_iFOV;
        w->m_pPlayer->m_iFOV = 90;
    } else flSpread = (float)(flSpread + 0.025);
    if (w->m_iClip <= 0) {
        if (w->m_fFireOnEmpty) {
            PlayEmptySound(w);
            w->m_flNextPrimaryAttack = 0.2f;
            w->m_pPlayer->m_bResumeZoom = 0;
            w->m_pPlayer->m_iLastZoom = 90;
        }
        return;
    }
    w->m_iClip--;
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_ATTACK1);
    w->m_pPlayer->m_flEjectBrass = (float)(gpGlobals->time + 0.56);
    w->m_pPlayer->m_iWeaponVolume = BIG_EXPLOSION_VOLUME;
    w->m_pPlayer->m_iWeaponFlash = NORMAL_GUN_FLASH;
    W_ShootBulletEx(w, flSpread, 75.0f, 11.0f, 3, 0.98f, this->m_usFireScout, 0, 0, 1000.0, 0.0f, 1, 0);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 1.8f;
    w->m_pPlayer->pev->punchangle[0] -= 2.0f;
}

/* 1BF930: CSCOUT_Reload */
void CSCOUT_Reload(CSCOUT *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (!CBasePlayerWeapon_DefaultReload(w, SCOUT_MAX_CLIP, SCOUT_RELOAD, 2.0f)) return;
    if (w->m_pPlayer->m_iFOV != 90) {
        w->m_pPlayer->m_iFOV = 15;
        w->m_pPlayer->pev->fov = 15.0f;
        SecondaryAttack(w);
    }
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
}

/* 1BF9A0: CSCOUT_GetMaxSpeed */
float CSCOUT_GetMaxSpeed(CSCOUT *this)
{
    return this->base.m_pPlayer->m_iFOV == 90 ? 260.0f : 220.0f;
}

/* 1BF9C0: weapon_scout (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_scout(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CSCOUT, CSCOUT_vtable)
}
