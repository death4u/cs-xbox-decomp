/* wpn_hegrenade.c - CHEGrenade (decompiled from default.xbe; regamedll wpn_hegrenade.cpp, older CS 1.6 logic) */
#include "cs_weapons.h"

typedef struct CHEGrenade {
    CBasePlayerWeapon base;
    unsigned short m_usCreateExplosion; /* 160 */
} CHEGrenade;
#define WEAPON_HEGRENADE 4
#define HEGRENADE_MAX_CARRY 1
#define HEGRENADE_WEIGHT 2
enum { HEGRENADE_IDLE, HEGRENADE_PULLPIN, HEGRENADE_THROW, HEGRENADE_DRAW };
GLOBAL(void *, CHEGrenade_vtable[]);        /* 35C0E8 */
GLOBAL(CBasePlayerWeapon, g_clHEGrenade);   /* 3A2A18: the client side's HE grenade */
void *CGrenade_ShootTimed2(entvars_t *pevOwner, float sx, float sy, float sz, float vx, float vy, float vz, float time,
                           int iTeam, unsigned int usEvent);    /* 15DA30 */

/* 1C6CA0: CHEGrenade_Spawn */
void CHEGrenade_Spawn(CHEGrenade *this)
{
    CBasePlayerWeapon *w = &this->base;
    Precache(w);
    w->m_iId = WEAPON_HEGRENADE;
    SET_MODEL(w->pev->pContainingEntity, "models/w_hegrenade.mdl");
    w->pev->dmg = 4.0f;
    w->pev->classname = MAKE_STRING("weapon_hegrenade");
    w->m_iDefaultAmmo = 1;
    w->m_flStartThrow = 0.0f;
    w->m_flReleaseThrow = -1.0f;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C6D10: CHEGrenade_Precache */
void CHEGrenade_Precache(CHEGrenade *this)
{
    PRECACHE_MODEL("models/v_hegrenade.mdl");
    PRECACHE_SOUND("weapons/hegrenade-1.wav");
    PRECACHE_SOUND("weapons/hegrenade-2.wav");
    PRECACHE_SOUND("weapons/he_bounce-1.wav");
    PRECACHE_SOUND("weapons/pinpull.wav");
    this->m_usCreateExplosion = PRECACHE_EVENT(1, "events/createexplo.sc");
}

/* 1C6DD0: CHEGrenade_GetItemInfo */
int CHEGrenade_GetItemInfo(CHEGrenade *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo1 = "HEGrenade";
    p->iMaxAmmo1 = HEGRENADE_MAX_CARRY;
    p->pszAmmo2 = 0;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = -1;
    p->iSlot = 3;
    p->iPosition = 1;
    p->iId = this->base.m_iId = WEAPON_HEGRENADE;
    p->iWeight = HEGRENADE_WEIGHT;
    p->iFlags = 24;     /* ITEM_FLAG_LIMITINWORLD | ITEM_FLAG_EXHAUSTIBLE */
    return 1;
}

/* 1C6E40: CHEGrenade_Deploy */
int CHEGrenade_Deploy(CHEGrenade *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flReleaseThrow = -1.0f;
    w->m_fMaxSpeed = 250.0f;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_hegrenade.mdl", "models/p_hegrenade.mdl", HEGRENADE_DRAW, "grenade", UseDecrement(w) != 0);
}

/* 1C6E80: CHEGrenade_DeployViewModel */
int CHEGrenade_DeployViewModel(CHEGrenade *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flReleaseThrow = -1.0f;
    w->m_fMaxSpeed = 250.0f;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_hegrenade.mdl", HEGRENADE_DRAW, UseDecrement(w) != 0);
}

/* 1C6EE0: CHEGrenade_Holster (DestroyItem inlined) */
void CHEGrenade_Holster(CHEGrenade *this, int skiplocal)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_pPlayer->m_flNextAttack = 0.5f;
    if (!w->m_pPlayer->m_rgAmmo[w->m_iPrimaryAmmoType]) {
        w->m_pPlayer->pev->weapons &= ~(1 << WEAPON_HEGRENADE);
        if (!g_bClientWeapons) {
            if (w->m_pPlayer) RemovePlayerItem(w->m_pPlayer, w);
            Kill(w);
        }
    }
    w->m_flStartThrow = 0.0f;
    w->m_flReleaseThrow = -1.0f;
    EMIT_SOUND(w->m_pPlayer->pev->pContainingEntity, CHAN_WEAPON, "common/null.wav", 1.0f, ATTN_NORM);
}

/* 1C6F80: CHEGrenade_WeaponIdle: throws the grenade once the button is released */
void CHEGrenade_WeaponIdle(CHEGrenade *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_flReleaseThrow == 0.0f && w->m_flStartThrow != 0.0f) w->m_flReleaseThrow = gpGlobals->time;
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
        CGrenade_ShootTimed2(w->m_pPlayer->pev, vecSrc[0], vecSrc[1], vecSrc[2], vecThrow[0], vecThrow[1], vecThrow[2], 1.5f,
                             w->m_pPlayer->m_iTeam, this->m_usCreateExplosion);
        SendWeaponAnim(w, HEGRENADE_THROW, UseDecrement(w) != 0);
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
        SendWeaponAnim(w, HEGRENADE_DRAW, UseDecrement(w) != 0);
        w->m_flTimeWeaponIdle = RANDOM_FLOAT(10, 15);
        w->m_flReleaseThrow = -1.0f;
    } else if (w->m_pPlayer->m_rgAmmo[w->m_iPrimaryAmmoType]) {
        SendWeaponAnim(w, HEGRENADE_IDLE, UseDecrement(w) != 0);
        w->m_flTimeWeaponIdle = RANDOM_FLOAT(10, 15);
    }
}

/* 1C6EC0: CHEGrenade_CanHolster: not with the pin pulled */
int CHEGrenade_CanHolster(CHEGrenade *this)
{
    return this->base.m_flStartThrow == 0.0f;
}

/* 1C7310: CHEGrenade_CanDeploy */
int CHEGrenade_CanDeploy(CHEGrenade *this)
{
    if (!g_bClientWeapons) return this->base.m_pPlayer->m_rgAmmo[this->base.m_iPrimaryAmmoType] != 0;
    return g_pClientPlayer->m_rgAmmo[g_clHEGrenade.m_iPrimaryAmmoType] != 0;
}

/* 1C7360: weapon_hegrenade (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_hegrenade(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CHEGrenade, CHEGrenade_vtable)
}
