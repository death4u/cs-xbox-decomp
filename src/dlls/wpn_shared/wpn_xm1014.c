/* wpn_xm1014.c - CXM1014 (decompiled from default.xbe; regamedll wpn_xm1014.cpp) */
#include "cs_weapons.h"

typedef struct CXM1014 {
    CBasePlayerWeapon base;
    int m_iShell;               /* 160 */
    float m_flPumpTime;         /* 164 */
    unsigned short m_usFireXM1014;  /* 168 */
} CXM1014;
#define WEAPON_XM1014 5
#define XM1014_MAX_CLIP 7
#define XM1014_DEFAULT_GIVE 7
#define XM1014_WEIGHT 20
#define MAX_AMMO_BUCKSHOT 32
enum { XM1014_IDLE, XM1014_FIRE1, XM1014_FIRE2, XM1014_RELOAD, XM1014_PUMP, XM1014_START_RELOAD, XM1014_DRAW };
GLOBAL(void *, CXM1014_vtable[]);   /* 35C600 */
#define Reload(w) VFN(w, 0x198, void)(w)

/* 1C1EA0: CXM1014_Spawn */
void CXM1014_Spawn(CXM1014 *this)
{
    CBasePlayerWeapon *w = &this->base;
    Precache(w);
    w->m_iId = WEAPON_XM1014;
    w->pev->classname = MAKE_STRING("weapon_xm1014");
    SET_MODEL(w->pev->pContainingEntity, "models/w_xm1014.mdl");
    w->m_iDefaultAmmo = XM1014_DEFAULT_GIVE;
    CBasePlayerWeapon_FallInit(w);
}

/* 1C1F00: CXM1014_Precache */
void CXM1014_Precache(CXM1014 *this)
{
    PRECACHE_MODEL("models/v_xm1014.mdl");
    PRECACHE_MODEL("models/w_xm1014.mdl");
    this->base.m_iShellId = this->m_iShell = PRECACHE_MODEL("models/shotgunshell.mdl");
    PRECACHE_SOUND("weapons/xm1014-1.wav");
    PRECACHE_SOUND("weapons/reload1.wav");
    PRECACHE_SOUND("weapons/reload3.wav");
    this->m_usFireXM1014 = PRECACHE_EVENT(1, "events/xm1014.sc");
}

/* 1C1FE0: CXM1014_GetItemInfo */
int CXM1014_GetItemInfo(CXM1014 *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->pszAmmo2 = 0;
    p->iSlot = 0;
    p->iFlags = 0;
    p->pszAmmo1 = "buckshot";
    p->iMaxAmmo1 = MAX_AMMO_BUCKSHOT;
    p->iMaxAmmo2 = -1;
    p->iMaxClip = XM1014_MAX_CLIP;
    p->iPosition = 12;
    p->iId = this->base.m_iId = WEAPON_XM1014;
    p->iWeight = XM1014_WEIGHT;
    return 1;
}

/* 1C2040: CXM1014_Deploy */
int CXM1014_Deploy(CXM1014 *this)
{
    CBasePlayerWeapon *w = &this->base;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_xm1014.mdl", "models/p_xm1014.mdl", XM1014_DRAW, "m249", UseDecrement(w) != 0);
}

/* 1C2070: CXM1014_DeployViewModel */
int CXM1014_DeployViewModel(CXM1014 *this)
{
    CBasePlayerWeapon *w = &this->base;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_xm1014.mdl", XM1014_DRAW, UseDecrement(w) != 0);
}

/* 1C2090: CXM1014_PrimaryAttack.  Xbox: FireBullets3 with 7 pellets; no aim assist here. */
void CXM1014_PrimaryAttack(CXM1014 *this)
{
    CBasePlayerWeapon *w = &this->base;
    FireBullets3Args args;
    float evangles[3];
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
    W_FireBullets(w, 7, 0.02f, 12.0f, 4.0f, 1, 0.85f, 3048.0f, &args, evangles);
    W_Event(w, this->m_usFireXM1014, evangles, args.vecSpreadRand[0], args.vecSpreadRand[1], 7, (int)(w->m_vVecAiming[0] * 100.0f),
            w->m_iClip == 0, 0);
    if (w->m_iClip) this->m_flPumpTime = 0.125f;
    w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = 0.25f;
    if (w->m_iClip) w->m_flTimeWeaponIdle = 2.25f;
    else w->m_flTimeWeaponIdle = 0.75f;
    w->m_fInSpecialReload = 0;
    if (w->m_pPlayer->pev->flags & FL_ONGROUND)
        w->m_pPlayer->pev->punchangle[0] -= UTIL_SharedRandomLong(w->m_pPlayer->random_seed + 1, 3, 5);
    else
        w->m_pPlayer->pev->punchangle[0] -= UTIL_SharedRandomLong(w->m_pPlayer->random_seed + 1, 7, 10);
}

/* 1C23A0: CXM1014_Reload: one shell at a time (m_fInSpecialReload: 0 idle, 1 start/between shells, 2 shell going in) */
void CXM1014_Reload(CXM1014 *this)
{
    CBasePlayerWeapon *w = &this->base;
    int *ammo = &w->m_pPlayer->m_rgAmmo[w->m_iPrimaryAmmoType];
    if (*ammo <= 0 || w->m_iClip == XM1014_MAX_CLIP) return;
    if (w->m_flNextPrimaryAttack > 0.0f) return;
    if (w->m_fInSpecialReload == 0) {
        CBasePlayer_SetAnimation(w->m_pPlayer, PLAYER_RELOAD);
        SendWeaponAnim(w, XM1014_START_RELOAD, UseDecrement(w) != 0);
        w->m_fInSpecialReload = 1;
        w->m_pPlayer->m_flNextAttack = 0.55f;
        w->m_flTimeWeaponIdle = 0.55f;
        w->m_flNextPrimaryAttack = 0.55f;
        w->m_flNextSecondaryAttack = 0.55f;
    } else if (w->m_fInSpecialReload == 1) {
        if (w->m_flTimeWeaponIdle > 0.0f) return;
        w->m_fInSpecialReload = 2;
        EMIT_SOUND_DYN("weapons/m3_insertshell.wav", w->m_pPlayer->pev->pContainingEntity, CHAN_ITEM, 1.0f, ATTN_NORM, 0, 
                       85 + RANDOM_LONG(0, 0x1F));
        SendWeaponAnim(w, XM1014_RELOAD, UseDecrement(w) != 0);
        w->m_flNextReload = 0.3f;
        w->m_flTimeWeaponIdle = 0.3f;
    } else {
        w->m_iClip++;
        (*ammo)--;
        w->m_fInSpecialReload = 1;
        w->m_pPlayer->ammo_buckshot--;
    }
}

/* 1C2500: CXM1014_WeaponIdle */
void CXM1014_WeaponIdle(CXM1014 *this)
{
    CBasePlayerWeapon *w = &this->base;
    ResetEmptySound(w);
    if (this->m_flPumpTime != 0.0f && this->m_flPumpTime < 0.0f) this->m_flPumpTime = 0.0f;
    if (!(w->m_flTimeWeaponIdle < 0.0f)) return;
    if (w->m_iClip == 0 && w->m_fInSpecialReload == 0 && w->m_pPlayer->m_rgAmmo[w->m_iPrimaryAmmoType]) Reload(w);
    else if (w->m_fInSpecialReload != 0) {
        if (w->m_iClip != XM1014_MAX_CLIP && w->m_pPlayer->m_rgAmmo[w->m_iPrimaryAmmoType]) Reload(w);
        else {
            /* reload finished: pump */
            SendWeaponAnim(w, XM1014_PUMP, UseDecrement(w) != 0);
            w->m_fInSpecialReload = 0;
            w->m_flTimeWeaponIdle = 1.5f;
        }
    } else SendWeaponAnim(w, XM1014_IDLE, UseDecrement(w) != 0);
}

/* 1C2610: weapon_xm1014 (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_xm1014(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CXM1014, CXM1014_vtable)
}
