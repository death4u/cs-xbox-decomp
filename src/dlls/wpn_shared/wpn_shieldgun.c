/* wpn_shieldgun.c - CShieldGun: the Xbox build's tactical shield with a five-seven (weapon id 2; no regamedll
 * counterpart: closest are the shield parts of regamedll's pistols). */
#include "cs_weapons_w7.h"

typedef struct CShieldGun {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    unsigned short m_usFireShieldGun; /* 164 */
    float m_flXbox168;          /* 168: set to 250 by Spawn */
} CShieldGun;
#define WEAPON_SHIELDGUN 2
#define SHIELDGUN_MAX_CLIP 20
#define SHIELDGUN_DEFAULT_GIVE 20
#define SHIELDGUN_WEIGHT 50
#define MAX_AMMO_57MM 100
GLOBAL(void *, CShieldGun_vtable[]);    /* 35A5D0 */

/* 1C4190: CShieldGun_Spawn */
void CShieldGun_Spawn(CShieldGun *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->classname = MAKE_STRING("weapon_shieldgun");
    Precache(w);
    w->m_iId = WEAPON_SHIELDGUN;
    SET_MODEL(w->pev->pContainingEntity, "models/w_shield.mdl");
    w->m_iDefaultAmmo = SHIELDGUN_DEFAULT_GIVE;
    w->m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
    this->m_flXbox168 = 250.0f;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C4210: CShieldGun_Precache */
void CShieldGun_Precache(CShieldGun *this)
{
    PRECACHE_MODEL("models/v_shield_r.mdl");
    PRECACHE_MODEL("models/w_shield.mdl");
    PRECACHE_SOUND("weapons/fiveseven-1.wav");
    PRECACHE_SOUND("weapons/fiveseven_clipout.wav");
    PRECACHE_SOUND("weapons/fiveseven_clipin.wav");
    PRECACHE_SOUND("weapons/fiveseven_sliderelease.wav");
    PRECACHE_SOUND("weapons/fiveseven_slidepull.wav");
    this->m_iShell = PRECACHE_MODEL("models/pshell.mdl");
    this->m_usFireShieldGun = PRECACHE_EVENT(1, "events/shieldgun.sc");
}

/* 1C4320: CShieldGun_GetItemInfo */
int CShieldGun_GetItemInfo(CShieldGun *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->iMaxClip = SHIELDGUN_MAX_CLIP;
    p->iPosition = 20;
    p->pszAmmo1 = "57mm";
    p->iMaxAmmo1 = MAX_AMMO_57MM;
    p->pszAmmo2 = 0;
    p->iMaxAmmo2 = -1;
    p->iSlot = 0;
    p->iFlags = 0;
    p->iId = this->base.m_iId = WEAPON_SHIELDGUN;
    p->iWeight = SHIELDGUN_WEIGHT;
    return 1;
}

/* 1C4390: CShieldGun_Deploy */
int CShieldGun_Deploy(CShieldGun *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_pPlayer->m_iXbox5D8 &= ~0x40;
    w->m_pPlayer->pev->gamestate = 0;
    w->m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
    w->m_flAccuracy = 0.92f;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_shield_r.mdl", "models/p_shield.mdl", 5, "shieldgun", UseDecrement(w) != 0);
}

/* 1C43F0: CShieldGun_DeployViewModel */
int CShieldGun_DeployViewModel(CShieldGun *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
    w->m_flAccuracy = 0.92f;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_shield_r.mdl", 5, UseDecrement(w) != 0);
}

void CShieldGun_ShieldGunFire(CShieldGun *this, float flSpread, float flCycleTime);

/* 1C4430: CShieldGun_PrimaryAttack (agent w7) */
void CShieldGun_PrimaryAttack(CShieldGun *this)
{
    CBasePlayerWeapon *w = &this->base;
    entvars_t *pev = w->m_pPlayer->pev;
    if (pev->waterlevel == 3) {
        PlayEmptySound(w);
        w->m_flNextPrimaryAttack = 0.15f;
        return;
    }
    xreal inacc = 1.0f - (xreal)w->m_flAccuracy;
    if (Length2D(pev->velocity) > 0) CShieldGun_ShieldGunFire(this, (float)(inacc * 0.255), 0.2f);
    else if (!(pev->flags & FL_ONGROUND)) CShieldGun_ShieldGunFire(this, (float)(inacc * 0.35), 0.2f);
    else if (pev->flags & FL_DUCKING) CShieldGun_ShieldGunFire(this, (float)(inacc * 0.075), 0.2f);
    else CShieldGun_ShieldGunFire(this, (float)(inacc * 0.15), 0.2f);
}

/* 1C4500: CShieldGun_SecondaryAttack (agent w7): raise / lower the shield */
void CShieldGun_SecondaryAttack(CShieldGun *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (!(w->m_iWeaponState & WPNSTATE_SHIELD_DRAWN)) {
        w->m_iWeaponState |= WPNSTATE_SHIELD_DRAWN;
        SendWeaponAnim(w, 7, UseDecrement(w) != 0);
        Q_strcpy(w->m_pPlayer->m_szAnimExtention, "shielded");
        this->m_flXbox168 = 180.0f;
        w->m_pPlayer->m_bShieldDrawn = 1;
    } else {
        w->m_iWeaponState &= ~WPNSTATE_SHIELD_DRAWN;
        SendWeaponAnim(w, 8, UseDecrement(w) != 0);
        Q_strcpy(w->m_pPlayer->m_szAnimExtention, "shieldgun");
        this->m_flXbox168 = 250.0f;
        w->m_pPlayer->m_bShieldDrawn = 0;
    }
    if (!(w->m_iWeaponState & WPNSTATE_SHIELD_DRAWN)) w->m_pPlayer->m_iXbox5D8 &= ~0x40;
    else w->m_pPlayer->m_iXbox5D8 |= 0x40;
    ResetMaxSpeed(w->m_pPlayer);
    w->m_flNextSecondaryAttack = w->m_flNextPrimaryAttack = 0.4f;
    w->m_flTimeWeaponIdle = 0.6f;
}

/* 1C4630: CShieldGun_ShieldGunFire (agent w7).  Semi-automatic; not while the shield is up. */
void CShieldGun_ShieldGunFire(CShieldGun *this, float flSpread, float flCycleTime)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_iWeaponState & WPNSTATE_SHIELD_DRAWN) return;
    flCycleTime = (float)(flCycleTime - 0.05);
    W_FireStart(w);
    if (w->m_iShotsFired > 1) return;
    if (w->m_flLastFire == 0.0f) w->m_flLastFire = gpGlobals->time;
    else {
        xreal acc = w->m_flAccuracy - (0.275 - ((xreal)gpGlobals->time - w->m_flLastFire)) * 0.25;
        w->m_flAccuracy = (float)acc;
        if (acc > 0.92) w->m_flAccuracy = 0.92f;
        else if (acc < 0.725) w->m_flAccuracy = 0.725f;
        w->m_flLastFire = gpGlobals->time;
    }
    if (W_ClipEmpty(w, 0.2f)) return;
    w->m_iClip--;
    w->m_pPlayer->pev->effects |= EF_MUZZLEFLASH;
    Q_strcpy(w->m_pPlayer->m_szAnimExtention, (w->m_iWeaponState & WPNSTATE_SHIELD_DRAWN) ? "shielded" : "shieldgun");
    CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_ATTACK1);
    w->m_pPlayer->m_iWeaponVolume = BIG_EXPLOSION_VOLUME;
    w->m_pPlayer->m_iWeaponFlash = DIM_GUN_FLASH;
    W_ShootBulletPD(w, flSpread, 25.0f, 14.0f, 1, 0.885f, this->m_usFireShieldGun, w->m_iClip == 0, 0, 10000000.0f, 4096.0f);
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = flCycleTime;
    w->m_flTimeWeaponIdle = 2.0f;
    w->m_pPlayer->pev->punchangle[0] -= 2.0f;
    if (w->m_iWeaponState & WPNSTATE_SHIELD_DRAWN) Q_strcpy(w->m_pPlayer->m_szAnimExtention, "shieldgun");
}

/* 1C4A10: CShieldGun_Reload: not while the shield is up */
void CShieldGun_Reload(CShieldGun *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (w->m_iWeaponState & WPNSTATE_SHIELD_DRAWN) return;
    if (w->m_pPlayer->ammo_57mm <= 0) return;
    if (CBasePlayerWeapon_DefaultReload(w, SHIELDGUN_MAX_CLIP, 4, 2.7f)) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
        w->m_flAccuracy = 0.92f;
    }
}

/* 1C4A70: CShieldGun_WeaponIdle */
void CShieldGun_WeaponIdle(CShieldGun *this)
{
    CBasePlayerWeapon *w = &this->base;
    ResetEmptySound(w);
    if (w->m_flTimeWeaponIdle > 0.0f) return;
    w->m_flTimeWeaponIdle = 20.0f;
    if (w->m_iWeaponState & WPNSTATE_SHIELD_DRAWN) SendWeaponAnim(w, 6, UseDecrement(w) != 0);
}

/* 1C4AC0: weapon_shieldgun (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_shieldgun(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CShieldGun, CShieldGun_vtable)
}
