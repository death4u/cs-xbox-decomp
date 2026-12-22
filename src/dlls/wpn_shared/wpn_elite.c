/* wpn_elite.c - CELITE (decompiled from default.xbe; regamedll wpn_elite.cpp) */
#include "cs_weapons_w7.h"

typedef struct CELITE {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    unsigned short m_usFireELITE_LEFT;  /* 164 */
    unsigned short m_usFireELITE_RIGHT; /* 166 */
} CELITE;
#define WEAPON_ELITE 10
#define ELITE_MAX_CLIP 30
#define ELITE_DEFAULT_GIVE 30
#define ELITE_WEIGHT 5
#define MAX_AMMO_9MM 120
enum { ELITE_IDLE, ELITE_IDLE_LEFTEMPTY, ELITE_SHOOTLEFT1, ELITE_SHOOTLEFT2, ELITE_SHOOTLEFT3, ELITE_SHOOTLEFT4,
       ELITE_SHOOTLEFT5, ELITE_SHOOTLEFTLAST, ELITE_SHOOTRIGHT1, ELITE_SHOOTRIGHT2, ELITE_SHOOTRIGHT3, ELITE_SHOOTRIGHT4,
       ELITE_SHOOTRIGHT5, ELITE_SHOOTRIGHTLAST, ELITE_RELOAD, ELITE_DRAW };
GLOBAL(void *, CELITE_vtable[]);    /* 35B868 */

/* 1CA970: CELITE_Spawn */
void CELITE_Spawn(CELITE *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_elite");
    Precache(w);
    w->m_iId = WEAPON_ELITE;
    SET_MODEL(w->pev->pContainingEntity, "models/w_elite.mdl");
    w->m_iDefaultAmmo = ELITE_DEFAULT_GIVE;
    w->m_flAccuracy = 0.88f;
    CBasePlayerWeapon_FallInit(w);
}

/* 1CA9E0: CELITE_Precache */
void CELITE_Precache(CELITE *this)
{
    PRECACHE_MODEL("models/v_elite.mdl");
    PRECACHE_MODEL("models/w_elite.mdl");
    PRECACHE_SOUND("weapons/elite_fire.wav");
    PRECACHE_SOUND("weapons/elite_reloadstart.wav");
    PRECACHE_SOUND("weapons/elite_leftclipin.wav");
    PRECACHE_SOUND("weapons/elite_clipout.wav");
    PRECACHE_SOUND("weapons/elite_sliderelease.wav");
    PRECACHE_SOUND("weapons/elite_rightclipin.wav");
    PRECACHE_SOUND("weapons/elite_deploy.wav");
    this->m_iShell = PRECACHE_MODEL("models/pshell.mdl");
    this->m_usFireELITE_LEFT = PRECACHE_EVENT(1, "events/elite_left.sc");
    this->m_usFireELITE_RIGHT = PRECACHE_EVENT(1, "events/elite_right.sc");
}

/* 1CAB50: CELITE_GetItemInfo */
int CELITE_GetItemInfo(CELITE *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "9mm";
    p->iMaxAmmo1 = MAX_AMMO_9MM;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = ELITE_MAX_CLIP;
    p->iSlot = 1;
    p->iPosition = 5;
    p->iId = this->base.m_iId = WEAPON_ELITE;
    p->iWeight = ELITE_WEIGHT;
    return 1;
}

/* 1CABB0: CELITE_Deploy */
int CELITE_Deploy(CELITE *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.88f;
    if (!(w->m_iClip % 2)) w->m_iWeaponState |= WPNSTATE_ELITE_LEFT;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_elite.mdl", "models/p_elite.mdl", ELITE_DRAW, "dualpistols", UseDecrement(w) != 0);
}

/* 1CAC10: CELITE_DeployViewModel */
int CELITE_DeployViewModel(CELITE *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_flAccuracy = 0.88f;
    if (!(w->m_iClip % 2)) w->m_iWeaponState |= WPNSTATE_ELITE_LEFT;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_elite.mdl", ELITE_DRAW, UseDecrement(w) != 0);
}

void CELITE_ELITEFire(CELITE *this, float flSpread, float flCycleTime);

/* 1CAC60: CELITE_PrimaryAttack */
void CELITE_PrimaryAttack(CELITE *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    xreal inacc = 1.0f - (xreal)w->m_flAccuracy;
    if (!(pev->flags & FL_ONGROUND)) CELITE_ELITEFire(this, (float)(inacc * 1.3), 0.2f);
    else if (Length2D(pev->velocity) > 0) CELITE_ELITEFire(this, (float)(inacc * 0.175), 0.2f);
    else if (pev->flags & FL_DUCKING) CELITE_ELITEFire(this, (float)(inacc * 0.08), 0.2f);
    else CELITE_ELITEFire(this, (float)(inacc * 0.1), 0.2f);
}

/* 1CAD10: CELITE_ELITEFire.  Semi-automatic; the shots alternate between the left and the right gun, 5 units to
 * either side of the gun position.  The right gun's event goes out with flags 0 (also to the shooting client). */
void CELITE_ELITEFire(CELITE *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    FireBullets3Args args;
    float angles[3], vecAiming[3], vecSrc[3], evangles[3];
    flCycleTime = (float)(flCycleTime - 0.125);
    W_FireStart(w);
    if (w->m_iShotsFired > 1) return;
    xreal diff = (xreal)gpGlobals->time - w->m_flLastFire;
    float flTimeDiff = (float)diff;
    if (w->m_flLastFire == 0.0f) w->m_flLastFire = gpGlobals->time;
    else {
        xreal acc = w->m_flAccuracy - (0.325 - diff) * 0.275;
        w->m_flAccuracy = (float)acc;
        if (acc > 0.88) w->m_flAccuracy = 0.88f;
        else if (acc < 0.55) w->m_flAccuracy = 0.55f;
        w->m_flLastFire = gpGlobals->time;
    }
    if (W_ClipEmpty(w, 0.2f)) return;
    w->m_flNextSecondaryAttack = w->m_flNextPrimaryAttack = flCycleTime;
    w->m_iClip--;
    w->m_pPlayer->m_iWeaponVolume = BIG_EXPLOSION_VOLUME;
    w->m_pPlayer->m_iWeaponFlash = DIM_GUN_FLASH;
    w->m_pPlayer->pev->effects |= EF_MUZZLEFLASH;
    entvars_t *pev = w->m_pPlayer->pev;
    angles[0] = pev->v_angle[0] + pev->punchangle[0];
    angles[1] = pev->punchangle[1] + pev->v_angle[1];
    angles[2] = pev->punchangle[2] + pev->v_angle[2];
    UTIL_MakeVectors(angles);
    vecAiming[0] = gpGlobals->v_forward[0]; vecAiming[1] = gpGlobals->v_forward[1]; vecAiming[2] = gpGlobals->v_forward[2];
    GetGunPosition(w->m_pPlayer, vecSrc);
    int left = (w->m_iWeaponState & WPNSTATE_ELITE_LEFT) != 0;
    globalvars_t *g;
    if (left) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_ATTACK1);
        w->m_iWeaponState &= ~WPNSTATE_ELITE_LEFT;
        g = gpGlobals;
        xreal rz = (xreal)g->v_right[2] * 5.0f;
        float ry = g->v_right[1] * 5.0f;
        float rx = g->v_right[0] * 5.0f;
        vecSrc[2] = (float)(vecSrc[2] - rz); vecSrc[1] = vecSrc[1] - ry; vecSrc[0] = vecSrc[0] - rx;
        FireBullets3Args_Init(&args, vecSrc[0], vecSrc[1], vecSrc[2], vecAiming[0], vecAiming[1], vecAiming[2], flSpread, 20.0f, 1.0f);
    } else {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_ATTACK2);
        w->m_iWeaponState |= WPNSTATE_ELITE_LEFT;
        g = gpGlobals;
        xreal rz = (xreal)g->v_right[2] * 5.0f;
        float ry = g->v_right[1] * 5.0f;
        float rx = g->v_right[0] * 5.0f;
        vecSrc[2] = (float)(rz + vecSrc[2]); vecSrc[1] = vecSrc[1] + ry; vecSrc[0] = rx + vecSrc[0];
        FireBullets3Args_Init(&args, vecSrc[0], vecSrc[1], vecSrc[2], vecAiming[0], vecAiming[1], vecAiming[2], flSpread, 27.0f, 1.0f);
    }
    args.iPenetration = 1;
    args.flRangeModifier = 0.75f;
    args.pevAttacker = w->m_pPlayer->pev;
    args.shared_rand = w->m_pPlayer->random_seed;
    CBaseEntity_FireBullets3(1, w->m_pPlayer, &args);
    UTIL_VecToAngles(args.vecDirOut, angles);
    evangles[0] = angles[0] * -1.0f; evangles[1] = angles[1]; evangles[2] = angles[2];
    if (left)
        W_Event(w, this->m_usFireELITE_LEFT, evangles, flTimeDiff, args.vecSpreadRand[0], (int)(args.vecSpreadRand[1] * 100.0f), w->m_iClip, 0, 0);
    else
        PLAYBACK_EVENT_FULL(0, w->m_pPlayer->pev->pContainingEntity, this->m_usFireELITE_RIGHT, 0.0f, g_vecZero, evangles,
                            flTimeDiff, args.vecSpreadRand[0], (int)(args.vecSpreadRand[1] * 100.0f), w->m_iClip, 0, 0);
    w->m_flTimeWeaponIdle = 2.0f;
    w->m_pPlayer->pev->punchangle[0] -= 2.0f;
}

/* 1CB250: CELITE_Reload */
void CELITE_Reload(CELITE *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_9mm <= 0) return;
    if (CBasePlayerWeapon_DefaultReload(w, ELITE_MAX_CLIP, ELITE_RELOAD, 4.5f)) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
        w->m_flAccuracy = 0.88f;
    }
}

/* 1CB2A0: CELITE_WeaponIdle */
void CELITE_WeaponIdle(CELITE *this)
{
    CBasePlayerWeapon *w = &this->base;
    ResetEmptySound(w);
    if (w->m_flTimeWeaponIdle > 0.0f) return;
    if (!w->m_iClip) return;
    w->m_flTimeWeaponIdle = 60.0f;
    SendWeaponAnim(w, w->m_iClip == 1 ? ELITE_IDLE_LEFTEMPTY : ELITE_IDLE, UseDecrement(w) != 0);
}

/* 1CB300: weapon_elite (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_elite(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CELITE, CELITE_vtable)
}
