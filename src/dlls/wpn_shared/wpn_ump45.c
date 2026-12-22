/* wpn_ump45.c - CUMP45 (decompiled from default.xbe; regamedll wpn_ump45.cpp) */
#include "cs_weapons.h"

typedef struct CUMP45 {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    int iShellOn;               /* 164 */
    unsigned short m_usFireUMP45; /* 168 */
} CUMP45;
#define WEAPON_UMP45 12
#define UMP45_MAX_CLIP 25
#define UMP45_DEFAULT_GIVE 25
#define UMP45_WEIGHT 25
#define MAX_AMMO_45ACP 100
enum { UMP45_IDLE1, UMP45_RELOAD, UMP45_DRAW, UMP45_SHOOT1, UMP45_SHOOT2, UMP45_SHOOT3 };
extern void *CUMP45_vtable[];   /* 35BE.. (see weapon_ump45) */

/* 1BD5F0: CUMP45_Spawn.  The Xbox build also sets the classname. */
void CUMP45_Spawn(CUMP45 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_ump45");
    Precache(w);
    w->m_iId = WEAPON_UMP45;
    SET_MODEL(w->pev->pContainingEntity, "models/w_ump45.mdl");
    w->m_iDefaultAmmo = UMP45_DEFAULT_GIVE;
    w->m_flAccuracy = 0.0f;
    w->m_bDelayFire = 0;
    CBasePlayerWeapon_FallInit(w);
}

/* 1BD660: CUMP45_Precache */
void CUMP45_Precache(CUMP45 *this)
{
    PRECACHE_MODEL("models/v_ump45.mdl");
    PRECACHE_MODEL("models/w_ump45.mdl");
    PRECACHE_SOUND("weapons/ump45-1.wav");
    PRECACHE_SOUND("weapons/ump45_clipout.wav");
    PRECACHE_SOUND("weapons/ump45_clipin.wav");
    PRECACHE_SOUND("weapons/ump45_boltslap.wav");
    this->m_iShell = PRECACHE_MODEL("models/pshell.mdl");
    this->m_usFireUMP45 = PRECACHE_EVENT(1, "events/ump45.sc");
}

/* 1BD750: CUMP45_GetItemInfo */
int CUMP45_GetItemInfo(CUMP45 *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "45ACP";
    p->iMaxAmmo1 = MAX_AMMO_45ACP;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = UMP45_MAX_CLIP;
    p->iPosition = 15;
    p->iId = this->base.m_iId = WEAPON_UMP45;
    p->iWeight = UMP45_WEIGHT;
    return 1;
}

/* 1BD7B0: CUMP45_Deploy */
int CUMP45_Deploy(CUMP45 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.0f;
    w->m_bDelayFire = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_ump45.mdl", "models/p_ump45.mdl", UMP45_DRAW, "carbine", UseDecrement(w) != 0);
}

/* 1BD800: CUMP45_DeployViewModel (Xbox-only virtual at vtable 0x11C: Deploy with the view model only) */
int CUMP45_DeployViewModel(CUMP45 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.0f;
    w->m_bDelayFire = 0;
    this->iShellOn = 1;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_ump45.mdl", UMP45_DRAW, UseDecrement(w) != 0);
}
