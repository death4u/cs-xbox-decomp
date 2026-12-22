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
GLOBAL(void *, CUMP45_vtable[]);    /* 35C960 */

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

void CUMP45_UMP45Fire(CUMP45 *this, float flSpread, float flCycleTime);

/* 1BD840: CUMP45_PrimaryAttack */
void CUMP45_PrimaryAttack(CUMP45 *this)
{
    if (!(this->base.m_pPlayer->pev->flags & FL_ONGROUND)) CUMP45_UMP45Fire(this, (float)(0.24 * this->base.m_flAccuracy), 0.1f);
    else CUMP45_UMP45Fire(this, (float)(0.04 * this->base.m_flAccuracy), 0.1f);
}

/* 1BD880: CUMP45_UMP45Fire.  Xbox: aim assist (sv_bulletassist), FireBullets3 through an argument structure, the event
 * gets the shot's angles, no bot event or ammo suit sentence. */
void CUMP45_UMP45Fire(CUMP45 *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    float autoaim[3], angles[3], vecAiming[3], vecSrc[3], evangles[3];
    FireBullets3Args args;
    w->m_iShotsFired++;
    CBasePlayer_GetAutoaimVector(w->m_pPlayer, autoaim, (float)(sv_bulletassist.value * AUTOAIM_5DEGREES));
    w->m_bDelayFire = 1;
    w->m_flAccuracy = (float)((xreal)(w->m_iShotsFired * w->m_iShotsFired / 210) + 0.5);
    if (w->m_flAccuracy > 1.0) w->m_flAccuracy = 1.0f;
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
    entvars_t *pev = w->m_pPlayer->pev;
    angles[0] = pev->v_angle[0] + pev->punchangle[0];
    angles[1] = pev->punchangle[1] + pev->v_angle[1];
    angles[2] = pev->punchangle[2] + pev->v_angle[2];
    UTIL_MakeVectors(angles);
    vecAiming[0] = gpGlobals->v_forward[0]; vecAiming[1] = gpGlobals->v_forward[1]; vecAiming[2] = gpGlobals->v_forward[2];
    GetGunPosition(w->m_pPlayer, vecSrc);
    FireBullets3Args_Init(&args, vecSrc[0], vecSrc[1], vecSrc[2], vecAiming[0], vecAiming[1], vecAiming[2], flSpread, 30.0f, 9.0f);
    args.iPenetration = 1;
    args.flRangeModifier = 0.82f;
    args.pevAttacker = w->m_pPlayer->pev;
    args.shared_rand = w->m_pPlayer->random_seed;
    CBaseEntity_FireBullets3(1, w->m_pPlayer, &args);
    UTIL_VecToAngles(args.vecDirOut, angles);
    evangles[0] = angles[0] * -1.0f; evangles[1] = angles[1]; evangles[2] = angles[2];
    pev = w->m_pPlayer->pev;
    int ipy = (int)(pev->punchangle[1] * 100.0f), ipx = (int)(pev->punchangle[0] * 100.0f);
    PLAYBACK_EVENT_FULL(g_bClientWeapons ? 0 : FEV_NOTHOST, pev->pContainingEntity, this->m_usFireUMP45, 0.0f, g_vecZero, evangles,
                        args.vecSpreadRand[0], args.vecSpreadRand[1], ipx, ipy, 0, 0);
    w->m_pPlayer->m_iWeaponVolume = 600;
    w->m_pPlayer->m_iWeaponFlash = DIM_GUN_FLASH;
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 2.0f;
    pev = w->m_pPlayer->pev;
    if (!(pev->flags & FL_ONGROUND)) CBasePlayerWeapon_KickBack(w, 0.125f, 0.65f, 0.55f, 0.0475f, 5.5f, 4.0f, 10);
    else if (Length2D(pev->velocity) > 0) CBasePlayerWeapon_KickBack(w, 0.55f, 0.3f, 0.225f, 0.03f, 3.5f, 2.5f, 10);
    else if (pev->flags & FL_DUCKING) CBasePlayerWeapon_KickBack(w, 0.25f, 0.175f, 0.125f, 0.02f, 2.25f, 1.25f, 10);
    else CBasePlayerWeapon_KickBack(w, 0.275f, 0.2f, 0.15f, 0.0225f, 2.5f, 1.5f, 10);
}

/* 1BDC70: CUMP45_Reload */
void CUMP45_Reload(CUMP45 *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_45acp <= 0) return;
    if (CBasePlayerWeapon_DefaultReload(w, UMP45_MAX_CLIP, UMP45_RELOAD, 3.5f)) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
        w->m_flAccuracy = 0.0f;
        w->m_iShotsFired = 0;
    }
}

/* 1BDCD0: weapon_ump45 (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_ump45(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CUMP45, CUMP45_vtable)
}
