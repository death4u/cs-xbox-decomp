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
    float autoaim[3], angles[3], vecAiming[3], vecSrc[3], evangles[3];
    FireBullets3Args args;
    w->m_iShotsFired++;
    CBasePlayer_GetAutoaimVector(w->m_pPlayer, autoaim, (float)(sv_bulletassist.value * AUTOAIM_5DEGREES));
    if (w->m_pPlayer->pev->fov == 90.0f) flSpread = (float)(flSpread + 0.025);
    if (w->m_flLastFire == 0.0f) w->m_flLastFire = gpGlobals->time;
    else {
        xreal acc = ((xreal)gpGlobals->time - w->m_flLastFire) * 0.35 + 0.65;
        w->m_flAccuracy = (float)acc;
        if (acc > 0.98) w->m_flAccuracy = 0.98f;
        w->m_flLastFire = gpGlobals->time;
    }
    if (w->m_iClip <= 0) {
        if (w->m_fFireOnEmpty) {
            PlayEmptySound(w);
            w->m_flNextPrimaryAttack = 0.2f;
        }
        return;
    }
    w->m_iClip--;
    w->m_pPlayer->pev->effects |= EF_MUZZLEFLASH;
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_ATTACK1);
    w->m_pPlayer->m_iWeaponVolume = BIG_EXPLOSION_VOLUME;
    w->m_pPlayer->m_iWeaponFlash = NORMAL_GUN_FLASH;
    entvars_t *pev = w->m_pPlayer->pev;
    angles[0] = pev->v_angle[0] + pev->punchangle[0];
    angles[1] = pev->punchangle[1] + pev->v_angle[1];
    angles[2] = pev->punchangle[2] + pev->v_angle[2];
    UTIL_MakeVectors(angles);
    vecAiming[0] = gpGlobals->v_forward[0]; vecAiming[1] = gpGlobals->v_forward[1]; vecAiming[2] = gpGlobals->v_forward[2];
    GetGunPosition(w->m_pPlayer, vecSrc);
    FireBullets3Args_Init(&args, vecSrc[0], vecSrc[1], vecSrc[2], vecAiming[0], vecAiming[1], vecAiming[2], flSpread, 40.0f, 12.0f);
    args.iPenetration = 2;
    args.flRangeModifier = 0.98f;
    args.pevAttacker = w->m_pPlayer->pev;
    args.shared_rand = w->m_pPlayer->random_seed;
    CBaseEntity_FireBullets3(1, w->m_pPlayer, &args);
    UTIL_VecToAngles(args.vecDirOut, angles);
    evangles[0] = angles[0] * -1.0f; evangles[1] = angles[1]; evangles[2] = angles[2];
    pev = w->m_pPlayer->pev;
    int ipy = (int)(pev->punchangle[1] * 100.0f), ipx = (int)(pev->punchangle[0] * 100.0f);
    PLAYBACK_EVENT_FULL(g_bClientWeapons ? 0 : FEV_NOTHOST, pev->pContainingEntity, this->m_usFireSG550, 0.0f, g_vecZero, evangles,
                        args.vecSpreadRand[0], args.vecSpreadRand[1], ipx, ipy, 5, 0);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 1.8f;
    pev = w->m_pPlayer->pev;
    float r = UTIL_SharedRandomFloat(w->m_pPlayer->random_seed + 4, 1.5f, 1.75f);
    pev->punchangle[0] = (float)((xreal)pev->punchangle[0] - ((xreal)r + (xreal)pev->punchangle[0] * 0.25f));
    pev = w->m_pPlayer->pev;
    r = UTIL_SharedRandomFloat(w->m_pPlayer->random_seed + 5, -1.0f, 1.0f);
    pev->punchangle[1] = (float)((xreal)r + pev->punchangle[1]);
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
