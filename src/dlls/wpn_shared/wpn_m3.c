/* wpn_m3.c - CM3 (decompiled from default.xbe; regamedll wpn_m3.cpp) */
#include "cs_weapons.h"

typedef struct CM3 {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    float m_flPumpTime;         /* 164 */
    unsigned short m_usFireM3;  /* 168 */
} CM3;
#define WEAPON_M3 21
#define M3_MAX_CLIP 8
#define M3_DEFAULT_GIVE 8
#define M3_WEIGHT 20
#define MAX_AMMO_BUCKSHOT 32
enum { M3_IDLE, M3_FIRE1, M3_FIRE2, M3_RELOAD, M3_PUMP, M3_START_RELOAD, M3_DRAW, M3_HOLSTER };
GLOBAL(void *, CM3_vtable[]);       /* 35C298 */
#define Reload(w) VFN(w, 0x198, void)(w)

/* 1C0DD0: CM3_Spawn.  Xbox: sets the fields 0F8..10C as the scout does. */
void CM3_Spawn(CM3 *this)
{
    CBasePlayerWeapon *w = &this->base;
    Precache(w);
    w->m_iId = WEAPON_M3;
    w->pev->classname = MAKE_STRING("weapon_m3");
    SET_MODEL(w->pev->pContainingEntity, "models/w_m3.mdl");
    w->m_iDefaultAmmo = M3_DEFAULT_GIVE;
    w->m_flXboxF8 = 8.0f;
    w->m_flXboxFC = 12.0f;
    w->m_flXbox100 = 0.0f;
    w->m_flXbox104 = 0.0f;
    w->m_flXbox108 = 16.0f;
    w->m_flXbox10C = 0.0f;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C0E70: CM3_Precache */
void CM3_Precache(CM3 *this)
{
    PRECACHE_MODEL("models/v_m3.mdl");
    PRECACHE_MODEL("models/w_m3.mdl");
    this->base.m_iShellId = this->m_iShell = PRECACHE_MODEL("models/shotgunshell.mdl");
    PRECACHE_SOUND("weapons/m3-1.wav");
    PRECACHE_SOUND("weapons/m3_insertshell.wav");
    PRECACHE_SOUND("weapons/m3_pump.wav");
    PRECACHE_SOUND("weapons/reload1.wav");
    PRECACHE_SOUND("weapons/reload3.wav");
    this->m_usFireM3 = PRECACHE_EVENT(1, "events/m3.sc");
}

/* 1C0F80: CM3_GetItemInfo */
int CM3_GetItemInfo(CM3 *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "buckshot";
    p->iMaxAmmo1 = MAX_AMMO_BUCKSHOT;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = M3_MAX_CLIP;
    p->iPosition = 5;
    p->iId = this->base.m_iId = WEAPON_M3;
    p->iWeight = M3_WEIGHT;
    return 1;
}

/* 1C0FE0: CM3_Deploy */
int CM3_Deploy(CM3 *this)
{
    CBasePlayerWeapon *w = &this->base;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_m3.mdl", "models/p_m3.mdl", M3_DRAW, "shotgun", UseDecrement(w) != 0);
}

/* 1C1010: CM3_DeployViewModel */
int CM3_DeployViewModel(CM3 *this)
{
    CBasePlayerWeapon *w = &this->base;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_m3.mdl", M3_DRAW, UseDecrement(w) != 0);
}

/* 1C1030: CM3_PrimaryAttack.  Xbox: the pellets' spread grows with the shots fired (accuracy), FireBullets3 with
 * 9 pellets instead of FireBullets, no punch; the brass is ejected later (m_flEjectBrass). */
void CM3_PrimaryAttack(CM3 *this)
{
    CBasePlayerWeapon *w = &this->base;
    W_FireStart(w);
    w->m_flAccuracy = (float)((xreal)(w->m_iShotsFired * w->m_iShotsFired * w->m_iShotsFired / 200) + 0.35);
    if (w->m_flAccuracy > 1.25) w->m_flAccuracy = 1.25f;
    float flSpread = (float)(w->m_flAccuracy * 0.02);
    if (w->m_pPlayer->pev->waterlevel == 3) {
        /* don't fire underwater */
        PlayEmptySound(w);
        w->m_flNextPrimaryAttack = 0.15f;
        return;
    }
    if (w->m_iClip <= 0) {
        Reload(w);
        if (!w->m_iClip) PlayEmptySound(w);
        return;
    }
    w->m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
    w->m_pPlayer->m_iWeaponFlash = BRIGHT_GUN_FLASH;
    W_ShotEffects(w);
    W_ShootBulletPellets(w, 9, flSpread, 12.0f, 4.0f, 1, 0.85f, this->m_usFireM3, 3000.0f);
    if (w->m_iClip) this->m_flPumpTime = 0.5f;
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = 0.875f;
    if (w->m_iClip) w->m_flTimeWeaponIdle = 2.5f;
    else w->m_flTimeWeaponIdle = 0.875f;
    w->m_fInSpecialReload = 0;
    w->m_pPlayer->m_flEjectBrass = (float)(gpGlobals->time + 0.45);
}

/* 1C13A0: CM3_Reload: one shell at a time (m_fInSpecialReload: 0 idle, 1 start/between shells, 2 shell going in) */
void CM3_Reload(CM3 *this)
{
    CBasePlayerWeapon *w = &this->base;
    int *ammo = &w->m_pPlayer->m_rgAmmo[w->m_iPrimaryAmmoType];
    if (*ammo <= 0 || w->m_iClip == M3_MAX_CLIP) return;
    if (w->m_flNextPrimaryAttack > 0.0f) return;
    if (w->m_fInSpecialReload == 0) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
        SendWeaponAnim(w, M3_START_RELOAD, UseDecrement(w) != 0);
        w->m_fInSpecialReload = 1;
        w->m_pPlayer->m_flNextAttack = 0.55f;
        w->m_flTimeWeaponIdle = 0.55f;
        w->m_flNextPrimaryAttack = 0.55f;
        w->m_flNextSecondaryAttack = 0.55f;
    } else if (w->m_fInSpecialReload == 1) {
        if (w->m_flTimeWeaponIdle > 0.0f) return;
        w->m_fInSpecialReload = 2;
        SendWeaponAnim(w, M3_RELOAD, UseDecrement(w) != 0);
        w->m_flNextReload = 0.45f;
        w->m_flTimeWeaponIdle = 0.45f;
    } else {
        w->m_iClip++;
        (*ammo)--;
        w->m_fInSpecialReload = 1;
        w->m_pPlayer->ammo_buckshot--;
    }
}

/* 1C14C0: CM3_WeaponIdle */
void CM3_WeaponIdle(CM3 *this)
{
    CBasePlayerWeapon *w = &this->base;
    ResetEmptySound(w);
    if (this->m_flPumpTime != 0.0f && this->m_flPumpTime < 0.0f) this->m_flPumpTime = 0.0f;
    if (!(w->m_flTimeWeaponIdle < 0.0f)) return;
    if (w->m_iClip == 0 && w->m_fInSpecialReload == 0 && w->m_pPlayer->m_rgAmmo[w->m_iPrimaryAmmoType]) Reload(w);
    else if (w->m_fInSpecialReload != 0) {
        if (w->m_iClip != M3_MAX_CLIP && w->m_pPlayer->m_rgAmmo[w->m_iPrimaryAmmoType]) Reload(w);
        else {
            /* reload finished: pump */
            SendWeaponAnim(w, M3_PUMP, UseDecrement(w) != 0);
            w->m_fInSpecialReload = 0;
            w->m_flTimeWeaponIdle = 1.5f;
        }
    } else SendWeaponAnim(w, M3_IDLE, UseDecrement(w) != 0);
}

/* 1C15D0: weapon_m3 (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_m3(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CM3, CM3_vtable)
}
