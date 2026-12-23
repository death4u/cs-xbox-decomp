/* wpn_sg550_a.c - CSG550, the functions before 1BD000 (decompiled from default.xbe; regamedll wpn_sg550.cpp); the others are in wpn_sg550_b.c */
#include "cs_weapons.h"

typedef struct CSG550 {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    unsigned short m_usFireSG550; /* 164 */
} CSG550;
#define WEAPON_SG550 13
#define SG550_MAX_CLIP 30
#define SG550_DEFAULT_GIVE 30
#define SG550_WEIGHT 20
#define MAX_AMMO_556NATO 90
enum { SG550_IDLE, SG550_SHOOT, SG550_SHOOT2, SG550_RELOAD, SG550_DRAW };

/* 1BCD80: CSG550_Spawn */
void CSG550_Spawn(CSG550 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_sg550");
    Precache(w);
    w->m_iId = WEAPON_SG550;
    SET_MODEL(w->pev->pContainingEntity, "models/w_sg550.mdl");
    w->m_iDefaultAmmo = SG550_DEFAULT_GIVE;
    CBasePlayerWeapon_FallInit(w);
}

/* 1BCDE0: CSG550_Precache */
void CSG550_Precache(CSG550 *this)
{
    PRECACHE_MODEL("models/v_sg550.mdl");
    PRECACHE_MODEL("models/w_sg550.mdl");
    PRECACHE_SOUND("weapons/sg550-1.wav");
    PRECACHE_SOUND("weapons/sg550_boltpull.wav");
    PRECACHE_SOUND("weapons/sg550_clipin.wav");
    PRECACHE_SOUND("weapons/sg550_clipout.wav");
    PRECACHE_SOUND("weapons/zoom.wav");
    this->base.m_iShellId = this->m_iShell = PRECACHE_MODEL("models/rshell.mdl");
    this->m_usFireSG550 = PRECACHE_EVENT(1, "events/sg550.sc");
}

/* 1BCEF0: CSG550_GetItemInfo */
int CSG550_GetItemInfo(CSG550 *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo1 = "556Nato";
    p->iMaxAmmo1 = MAX_AMMO_556NATO;
    p->pszAmmo2 = 0;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = SG550_MAX_CLIP;
    p->iSlot = 0;
    p->iPosition = 16;
    p->iId = this->base.m_iId = WEAPON_SG550;
    p->iFlags = 0;
    p->iWeight = SG550_WEIGHT;
    return 1;
}

/* 1BCF50: CSG550_Deploy */
int CSG550_Deploy(CSG550 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.2f;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_sg550.mdl", "models/p_sg550.mdl", SG550_DRAW, "rifle", UseDecrement(w) != 0);
}

/* 1BCF90: CSG550_DeployViewModel */
int CSG550_DeployViewModel(CSG550 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.2f;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_sg550.mdl", SG550_DRAW, UseDecrement(w) != 0);
}

/* 1BCFC0: CSG550_SecondaryAttack: the scope, in two steps */
void CSG550_SecondaryAttack(CSG550 *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->m_iFOV == 90) {
        w->m_pPlayer->m_iFOV = 40;
        w->m_pPlayer->pev->fov = 40.0f;
    } else if (w->m_pPlayer->m_iFOV == 40) {
        w->m_pPlayer->m_iFOV = 15;
        w->m_pPlayer->pev->fov = 15.0f;
    } else if (w->m_pPlayer->m_iFOV == 15) {
        w->m_pPlayer->m_iFOV = 90;
        w->m_pPlayer->pev->fov = 90.0f;
    }
    ResetMaxSpeed(w->m_pPlayer);
    EMIT_SOUND(w->m_pPlayer->pev->pContainingEntity, CHAN_ITEM, "weapons/zoom.wav", 0.2f, 2.4f);
    w->m_flNextSecondaryAttack = 0.25f;
}
