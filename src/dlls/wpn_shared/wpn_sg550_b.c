/* wpn_sg550_b.c - CSG550, the functions from 1BD000 on (decompiled from default.xbe; regamedll wpn_sg550.cpp) */
#include "cs_weapons.h"

typedef struct CSG550 {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    unsigned short m_usFireSG550; /* 164 */
} CSG550;
#define SG550_MAX_CLIP 30
enum { SG550_IDLE, SG550_SHOOT, SG550_SHOOT2, SG550_RELOAD, SG550_DRAW };
GLOBAL(void *, CSG550_vtable[]);    /* 35BD88 */

void CSG550_SG550Fire(CSG550 *this, float flSpread, float flCycleTime);

/* 1BD090: CSG550_PrimaryAttack */
void CSG550_PrimaryAttack(CSG550 *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CSG550_SG550Fire(this, (float)((1.0f - (xreal)w->m_flAccuracy) * 0.45), 0.25f);
    else if (Length2D(pev->velocity) > 0) CSG550_SG550Fire(this, 0.15f, 0.25f);
    else if (pev->flags & FL_DUCKING) CSG550_SG550Fire(this, (float)((1.0f - (xreal)w->m_flAccuracy) * 0.04), 0.25f);
    else CSG550_SG550Fire(this, (float)((1.0f - (xreal)w->m_flAccuracy) * 0.05), 0.25f);
}

/* 1BD140: CSG550_SG550Fire */
void CSG550_SG550Fire(CSG550 *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    W_FireStart(w);
    if (w->m_pPlayer->pev->fov == 90.0f) flSpread = (float)(flSpread + 0.025);   /* unscoped */
    W_SniperAccuracy(w, 0.35, 0.65, 0.98);
    if (W_ClipEmpty(w, 0.2f)) return;
    W_ShotEffects(w);
    w->m_pPlayer->m_iWeaponVolume = BIG_EXPLOSION_VOLUME;
    w->m_pPlayer->m_iWeaponFlash = NORMAL_GUN_FLASH;
    W_ShootBullet(w, flSpread, 40.0f, 12.0f, 2, 0.98f, this->m_usFireSG550, 5);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 1.8f;
    W_SniperPunch(w, 1.5f, 1.75f, -1.0f, 1.0f);
}

/* 1BD4E0: CSG550_Reload */
void CSG550_Reload(CSG550 *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_556nato <= 0) return;
    if (!CBasePlayerWeapon_DefaultReload(w, SG550_MAX_CLIP, SG550_RELOAD, 3.35f)) return;
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
    w->m_flAccuracy = 0.2f;
    if (w->m_pPlayer->pev->fov != 90.0f) {
        w->m_pPlayer->pev->fov = 15.0f;
        w->m_pPlayer->m_iFOV = 15;
        SecondaryAttack(w);
    }
}

/* 1BD570: CSG550_GetMaxSpeed */
float CSG550_GetMaxSpeed(CSG550 *this)
{
    return this->base.m_pPlayer->m_iFOV == 90 ? 210.0f : 150.0f;
}

/* 1BD590: weapon_sg550 (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_sg550(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CSG550, CSG550_vtable)
}
