/* wpn_smokegrenade.c - CSmokeGrenade (decompiled from default.xbe; regamedll wpn_smokegrenade.cpp, older CS 1.6 logic) */
#include "cs_weapons.h"

typedef struct CSmokeGrenade {
    CBasePlayerWeapon base;
    unsigned short m_usCreateSmoke; /* 160 */
} CSmokeGrenade;
#define WEAPON_SMOKEGRENADE 9
#define SMOKEGRENADE_MAX_CARRY 1
#define SMOKEGRENADE_WEIGHT 1
enum { SMOKEGRENADE_IDLE, SMOKEGRENADE_PINPULL, SMOKEGRENADE_THROW, SMOKEGRENADE_DRAW };
GLOBAL(void *, CSmokeGrenade_vtable[]);         /* 35B6B8 */
GLOBAL(CBasePlayerWeapon, g_clSmokeGrenade);    /* 3A2478: the client side's smoke grenade */
void *CGrenade_ShootSmokeGrenade(entvars_t *pevOwner, float sx, float sy, float sz, float vx, float vy, float vz, float time,
                                 unsigned int usEvent);   /* 15E200 */

/* 1BEBD0: CSmokeGrenade_Spawn */
void CSmokeGrenade_Spawn(CSmokeGrenade *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_smokegrenade");
    Precache(w);
    w->m_iId = WEAPON_SMOKEGRENADE;
    SET_MODEL(w->pev->pContainingEntity, "models/w_smokegrenade.mdl");
    w->pev->dmg = 4.0f;
    w->m_iDefaultAmmo = 1;
    w->m_flStartThrow = 0.0f;
    w->m_flReleaseThrow = -1.0f;
    CBasePlayerWeapon_FallInit(w);
}

/* 1BEC50: CSmokeGrenade_Precache */
void CSmokeGrenade_Precache(CSmokeGrenade *this)
{
    PRECACHE_MODEL("models/v_smokegrenade.mdl");
    PRECACHE_SOUND("weapons/pinpull.wav");
    PRECACHE_SOUND("weapons/sg_explode.wav");
    this->m_usCreateSmoke = PRECACHE_EVENT(1, "events/createsmoke.sc");
}

/* 1BECE0: CSmokeGrenade_GetItemInfo */
int CSmokeGrenade_GetItemInfo(CSmokeGrenade *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo1 = "SmokeGrenade";
    p->iMaxAmmo1 = SMOKEGRENADE_MAX_CARRY;
    p->pszAmmo2 = 0;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = -1;
    p->iSlot = 3;
    p->iPosition = 3;
    p->iId = this->base.m_iId = WEAPON_SMOKEGRENADE;
    p->iWeight = SMOKEGRENADE_WEIGHT;
    p->iFlags = 24;     /* ITEM_FLAG_LIMITINWORLD | ITEM_FLAG_EXHAUSTIBLE */
    return 1;
}

/* 1BED50: CSmokeGrenade_Deploy */
int CSmokeGrenade_Deploy(CSmokeGrenade *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flReleaseThrow = -1.0f;
    w->m_fMaxSpeed = 250.0f;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_smokegrenade.mdl", "models/p_smokegrenade.mdl", SMOKEGRENADE_DRAW, "grenade", UseDecrement(w) != 0);
}

/* 1BED90: CSmokeGrenade_DeployViewModel */
int CSmokeGrenade_DeployViewModel(CSmokeGrenade *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flReleaseThrow = -1.0f;
    w->m_fMaxSpeed = 250.0f;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_smokegrenade.mdl", SMOKEGRENADE_DRAW, UseDecrement(w) != 0);
}

/* 1BEDD0: CSmokeGrenade_Holster (DestroyItem inlined) */
void CSmokeGrenade_Holster(CSmokeGrenade *this, int skiplocal)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_pPlayer->m_flNextAttack = 0.5f;
    if (!w->m_pPlayer->m_rgAmmo[w->m_iPrimaryAmmoType]) {
        w->m_pPlayer->pev->weapons &= ~(1 << WEAPON_SMOKEGRENADE);
        if (!g_bClientWeapons) {
            if (w->m_pPlayer) RemovePlayerItem(w->m_pPlayer, w);
            Kill(w);
        }
    }
    w->m_flStartThrow = 0.0f;
    w->m_flReleaseThrow = -1.0f;
    EMIT_SOUND(w->m_pPlayer->pev->pContainingEntity, CHAN_WEAPON, "common/null.wav", 1.0f, ATTN_NORM);
}

/* 1BEE70: CSmokeGrenade_PrimaryAttack: pull the pin (also the flashbang's PrimaryAttack) */
void CSmokeGrenade_PrimaryAttack(CSmokeGrenade *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_flStartThrow == 0.0f && w->m_pPlayer->m_rgAmmo[w->m_iPrimaryAmmoType] > 0) {
        w->m_flStartThrow = gpGlobals->time;
        w->m_flReleaseThrow = 0.0f;
        SendWeaponAnim(w, SMOKEGRENADE_PINPULL, UseDecrement(w) != 0);
        w->m_flTimeWeaponIdle = 0.5f;
    }
}

/* 1BEEE0: CSmokeGrenade_WeaponIdle: throws the grenade once the button is released (as the flashbang's, but sets m_flReleaseThrow on its own) */
void CSmokeGrenade_WeaponIdle(CSmokeGrenade *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_flReleaseThrow == 0.0f) w->m_flReleaseThrow = gpGlobals->time;
    if (w->m_flTimeWeaponIdle > 0.0f) return;
    if (w->m_flStartThrow != 0.0f) {
        CBasePlayer_Radio(w->m_pPlayer, "%!MRAD_FIREINHOLE", "#Fire_in_the_hole", 0);
        entvars_t *pev = w->m_pPlayer->pev;
        float angThrow[3], vecSrc[3], vecThrow[3];
        angThrow[0] = pev->punchangle[0] + pev->v_angle[0];
        angThrow[1] = pev->punchangle[1] + pev->v_angle[1];
        angThrow[2] = pev->punchangle[2] + pev->v_angle[2];
        if (angThrow[0] < 0.0f) angThrow[0] = (float)(angThrow[0] * (80.0 / 90.0) - 10.0);
        else angThrow[0] = (float)(angThrow[0] * (100.0 / 90.0) - 10.0);
        xreal v = (90.0f - (xreal)angThrow[0]) * 6.0f;
        float flVel = (float)v;
        if (v > 750.0f) flVel = 750.0f;
        UTIL_MakeVectors(angThrow);
        globalvars_t *g = gpGlobals;
        pev = w->m_pPlayer->pev;
        float fy = g->v_forward[1] * 16.0f, fx = g->v_forward[0] * 16.0f;
        float oy = pev->origin[1] + pev->view_ofs[1], ox = pev->view_ofs[0] + pev->origin[0];
        vecSrc[2] = (float)(((xreal)pev->origin[2] + pev->view_ofs[2]) + (xreal)g->v_forward[2] * 16.0f);
        vecSrc[1] = oy + fy;
        vecSrc[0] = ox + fx;
        float ty = flVel * g->v_forward[1], tx = flVel * g->v_forward[0];
        vecThrow[2] = (float)((xreal)flVel * g->v_forward[2] + pev->velocity[2]);
        vecThrow[1] = ty + pev->velocity[1];
        vecThrow[0] = tx + pev->velocity[0];
        CGrenade_ShootSmokeGrenade(w->m_pPlayer->pev, vecSrc[0], vecSrc[1], vecSrc[2], vecThrow[0], vecThrow[1], vecThrow[2], 1.5f,
                                   this->m_usCreateSmoke);
        SendWeaponAnim(w, SMOKEGRENADE_THROW, UseDecrement(w) != 0);
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_ATTACK1);
        w->m_flStartThrow = 0.0f;
        w->m_flNextPrimaryAttack = 0.5f;
        w->m_flTimeWeaponIdle = 0.75f;
        if (!--w->m_pPlayer->m_rgAmmo[w->m_iPrimaryAmmoType]) {
            /* just threw the last grenade: let the throw animation finish */
            w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = w->m_flTimeWeaponIdle = 0.5f;
        }
    } else if (w->m_flReleaseThrow > 0.0f) {
        /* the throw is finished: restart */
        w->m_flStartThrow = 0.0f;
        if (!w->m_pPlayer->m_rgAmmo[w->m_iPrimaryAmmoType]) { RetireWeapon(w); return; }
        SendWeaponAnim(w, SMOKEGRENADE_DRAW, UseDecrement(w) != 0);
        w->m_flTimeWeaponIdle = RANDOM_FLOAT(10, 15);
        w->m_flReleaseThrow = -1.0f;
    } else if (w->m_pPlayer->m_rgAmmo[w->m_iPrimaryAmmoType]) {
        if (RANDOM_FLOAT(0, 1) <= 0.75) w->m_flTimeWeaponIdle = RANDOM_FLOAT(10, 15);
        else w->m_flTimeWeaponIdle = 75.0f / 30.0f;
        SendWeaponAnim(w, SMOKEGRENADE_IDLE, UseDecrement(w) != 0);
    }
}

/* 1BF280: CSmokeGrenade_CanDeploy */
int CSmokeGrenade_CanDeploy(CSmokeGrenade *this)
{
    if (!g_bClientWeapons) return this->base.m_pPlayer->m_rgAmmo[this->base.m_iPrimaryAmmoType] != 0;
    return g_pClientPlayer->m_rgAmmo[g_clSmokeGrenade.m_iPrimaryAmmoType] != 0;
}

/* 1BF2D0: weapon_smokegrenade (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_smokegrenade(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CSmokeGrenade, CSmokeGrenade_vtable)
}
