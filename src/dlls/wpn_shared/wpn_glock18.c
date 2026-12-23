/* wpn_glock18.c - CGLOCK18 (decompiled from default.xbe; regamedll wpn_glock18.cpp, without the shield) */
#include "cs_weapons_w7.h"

typedef struct CGLOCK18 {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    unsigned char m_bBurstFire; /* 164 */
} CGLOCK18;
#define WEAPON_GLOCK18 17
#define GLOCK18_MAX_CLIP 20
#define GLOCK18_DEFAULT_GIVE 20
#define GLOCK18_WEIGHT 5
#define MAX_AMMO_9MM 120
enum { GLOCK18_IDLE1, GLOCK18_IDLE2, GLOCK18_IDLE3, GLOCK18_SHOOT, GLOCK18_SHOOT2, GLOCK18_SHOOT3, GLOCK18_SHOOT_EMPTY,
       GLOCK18_RELOAD, GLOCK18_DRAW, GLOCK18_HOLSTER, GLOCK18_ADD_SILENCER, GLOCK18_DRAW2, GLOCK18_RELOAD2 };
GLOBAL(void *, CGLOCK18_vtable[]);  /* 359BA8 */

/* 1C6210: CGLOCK18_Spawn */
void CGLOCK18_Spawn(CGLOCK18 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_glock18");
    Precache(w);
    w->m_iId = WEAPON_GLOCK18;
    SET_MODEL(w->pev->pContainingEntity, "models/w_glock18.mdl");
    w->m_iDefaultAmmo = GLOCK18_DEFAULT_GIVE;
    this->m_bBurstFire = 0;
    w->m_iGlock18ShotsFired = 0;
    w->m_flGlock18Shoot = 0;
    w->m_flAccuracy = 0.9f;
    w->m_flXbox158 = 0;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C6290: CGLOCK18_Precache */
void CGLOCK18_Precache(CGLOCK18 *this)
{
    PRECACHE_MODEL("models/v_glock18.mdl");
    PRECACHE_MODEL("models/w_glock18.mdl");
    PRECACHE_SOUND("weapons/glock18-1.wav");
    PRECACHE_SOUND("weapons/glock18-2.wav");
    PRECACHE_SOUND("weapons/clipout1.wav");
    PRECACHE_SOUND("weapons/clipin1.wav");
    PRECACHE_SOUND("weapons/sliderelease1.wav");
    PRECACHE_SOUND("weapons/slideback1.wav");
    PRECACHE_SOUND("weapons/357_cock1.wav");
    PRECACHE_SOUND("weapons/de_clipin.wav");
    PRECACHE_SOUND("weapons/de_clipout.wav");
    this->base.m_iShellId = this->m_iShell = PRECACHE_MODEL("models/pshell.mdl");
    this->base.m_usFireGlock18 = PRECACHE_EVENT(1, "events/glock18.sc");
}

/* 1C6410: CGLOCK18_GetItemInfo */
int CGLOCK18_GetItemInfo(CGLOCK18 *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "9mm";
    p->iMaxAmmo1 = MAX_AMMO_9MM;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = GLOCK18_MAX_CLIP;
    p->iSlot = 1;
    p->iPosition = 2;
    p->iId = this->base.m_iId = WEAPON_GLOCK18;
    p->iWeight = GLOCK18_WEIGHT;
    return 1;
}

/* 1C6470: CGLOCK18_Deploy */
int CGLOCK18_Deploy(CGLOCK18 *this)
{
    CBasePlayerWeapon *w = &this->base;
    this->m_bBurstFire = 0;
    w->m_iGlock18ShotsFired = 0;
    w->m_flGlock18Shoot = 0;
    w->m_flAccuracy = 0.9f;
    w->m_fMaxSpeed = 250.0f;
    if (RANDOM_LONG(0, 1))
        return CBasePlayerWeapon_DefaultDeploy(w, "models/v_glock18.mdl", "models/p_glock18.mdl", GLOCK18_DRAW, "onehanded", UseDecrement(w) != 0);
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_glock18.mdl", "models/p_glock18.mdl", GLOCK18_DRAW2, "onehanded", UseDecrement(w) != 0);
}

/* 1C6500: CGLOCK18_DeployViewModel */
int CGLOCK18_DeployViewModel(CGLOCK18 *this)
{
    CBasePlayerWeapon *w = &this->base;
    this->m_bBurstFire = 0;
    w->m_iGlock18ShotsFired = 0;
    w->m_flGlock18Shoot = 0;
    w->m_flAccuracy = 0.9f;
    w->m_fMaxSpeed = 250.0f;
    if (RANDOM_LONG(0, 1))
        return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_glock18.mdl", GLOCK18_DRAW, UseDecrement(w) != 0);
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_glock18.mdl", GLOCK18_DRAW2, UseDecrement(w) != 0);
}

/* 1C6580: CGLOCK18_SecondaryAttack: switch burst / semi-automatic */
void CGLOCK18_SecondaryAttack(CGLOCK18 *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (!(w->m_iWeaponState & WPNSTATE_GLOCK18_BURST_MODE)) {
        W_CenterPrint(w, "#Switch_To_BurstFire");
        w->m_iWeaponState |= WPNSTATE_GLOCK18_BURST_MODE;
    } else {
        W_CenterPrint(w, "#Switch_To_SemiAuto");
        w->m_iWeaponState &= ~WPNSTATE_GLOCK18_BURST_MODE;
    }
    w->m_flNextSecondaryAttack = 0.3f;
}

void CGLOCK18_GLOCK18Fire(CGLOCK18 *this, float flSpread, float flCycleTime, int bFireBurst);

/* 1C6640: CGLOCK18_PrimaryAttack (agent w7) */
void CGLOCK18_PrimaryAttack(CGLOCK18 *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    if (w->m_iWeaponState & WPNSTATE_GLOCK18_BURST_MODE) {
        xreal inacc = 1.0f - (xreal)w->m_flAccuracy;
        if (!(pev->flags & FL_ONGROUND)) CGLOCK18_GLOCK18Fire(this, (float)(inacc * 1.2), 0.5f, 1);
        else if (Length2D(pev->velocity) > 0) CGLOCK18_GLOCK18Fire(this, (float)(inacc * 0.185), 0.5f, 1);
        else if (pev->flags & FL_DUCKING) CGLOCK18_GLOCK18Fire(this, (float)(inacc * 0.095), 0.5f, 1);
        else CGLOCK18_GLOCK18Fire(this, (float)(inacc * 0.3), 0.5f, 1);
    } else {
        xreal inacc = 1.0f - (xreal)w->m_flAccuracy;
        if (!(pev->flags & FL_ONGROUND)) CGLOCK18_GLOCK18Fire(this, (float)inacc, 0.2f, 0);
        else if (Length2D(pev->velocity) > 0) CGLOCK18_GLOCK18Fire(this, (float)(inacc * 0.165), 0.2f, 0);
        else if (pev->flags & FL_DUCKING) CGLOCK18_GLOCK18Fire(this, (float)(inacc * 0.075), 0.2f, 0);
        else CGLOCK18_GLOCK18Fire(this, (float)(inacc * 0.1), 0.2f, 0);
    }
}

/* 1C67A0: CGLOCK18_GLOCK18Fire (agent w7).  Semi-automatic, or the first shot of a burst (the burst's other
 * shots are fired when m_flGlock18Shoot comes, elsewhere). */
void CGLOCK18_GLOCK18Fire(CGLOCK18 *this, float flSpread, float flCycleTime, int bFireBurst)
{
    CBasePlayerWeapon *w = &this->base;
    float autoaim[3];
    CBasePlayer_GetAutoaimVector(w->m_pPlayer, autoaim, (float)(sv_bulletassist.value * AUTOAIM_5DEGREES));
    if (bFireBurst == 1) {
        w->m_iGlock18ShotsFired = 0;
    } else {
        flCycleTime = (float)(flCycleTime - 0.05);
        if (++w->m_iShotsFired > 1) return;
    }
    if (w->m_flLastFire == 0.0f) w->m_flLastFire = gpGlobals->time;
    else {
        xreal acc = w->m_flAccuracy - (0.325 - ((xreal)gpGlobals->time - w->m_flLastFire)) * 0.275;
        w->m_flAccuracy = (float)acc;
        if (acc > 0.9) w->m_flAccuracy = 0.9f;
        else if (acc < 0.6) w->m_flAccuracy = 0.6f;
        w->m_flLastFire = gpGlobals->time;
    }
    if (W_ClipEmpty(w, 0.2f)) return;
    W_ShotEffects(w);
    w->m_pPlayer->m_iWeaponVolume = 600;
    w->m_pPlayer->m_iWeaponFlash = NORMAL_GUN_FLASH;
    W_ShootBullet(w, flSpread, 25.0f, 1.0f, 1, 0.75f, w->m_usFireGlock18, w->m_iClip == 0);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 2.5f;
    if (bFireBurst == 1) {
        w->m_iGlock18ShotsFired++;
        w->m_flGlock18Shoot = (float)(w->m_flXbox158 * 0.5f + gpGlobals->time);
    }
}

/* 1C6B30: CGLOCK18_Reload */
void CGLOCK18_Reload(CGLOCK18 *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_pPlayer->ammo_9mm <= 0) return;
    int anim = RANDOM_LONG(0, 1) ? GLOCK18_RELOAD : GLOCK18_RELOAD2;
    if (CBasePlayerWeapon_DefaultReload(w, GLOCK18_MAX_CLIP, anim, 2.2f)) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
        w->m_flAccuracy = 0.9f;
    }
}

/* 1C6B90: CGLOCK18_WeaponIdle */
void CGLOCK18_WeaponIdle(CGLOCK18 *this)
{
    CBasePlayerWeapon *w = &this->base;
    ResetEmptySound(w);
    if (w->m_flTimeWeaponIdle > 0.0f) return;
    if (!w->m_iClip) return;
    int anim;
    xreal flRand = RANDOM_FLOAT(0, 1);
    if (flRand <= 0.3) { anim = GLOCK18_IDLE3; w->m_flTimeWeaponIdle = 3.0625f; }
    else if (flRand <= 0.6) { anim = GLOCK18_IDLE1; w->m_flTimeWeaponIdle = 3.75f; }
    else { anim = GLOCK18_IDLE2; w->m_flTimeWeaponIdle = 2.5f; }
    SendWeaponAnim(w, anim, UseDecrement(w) != 0);
}

/* 1C6C40: weapon_glock18 (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_glock18(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CGLOCK18, CGLOCK18_vtable)
}
