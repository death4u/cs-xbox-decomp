/* wpn_c4.c - CC4 (decompiled from default.xbe; regamedll wpn_c4.cpp) */
#include "cs_weapons.h"

typedef struct CC4 {
    CBasePlayerWeapon base;
    unsigned char m_bStartedArming;         /* 160 */
    unsigned char m_bBombPlacedAnimation;   /* 161 */
    float m_fArmedTime;                     /* 164 */
} CC4;
#define WEAPON_C4 6
#define C4_MAX_CARRY 1
#define C4_WEIGHT 3
enum { C4_IDLE1, C4_DRAW, C4_DROP, C4_ARM };
GLOBAL(void *, CC4_vtable[]);       /* 35AAE8 */
void CBasePlayerItem_FallThink(void *item);     /* 137370 (a think function: stored, not called here) */
void CBasePlayer_SetProgressBarTime(CBasePlayer *p, int time);  /* 119120 */
int FStrEq(const char *a, const char *b);       /* 116500 */
double atof(const char *s);                     /* 22C555 */
typedef struct KeyValueData { const char *szClassName, *szKeyName, *szValue; int fHandled; } KeyValueData;
#define EF_NODRAW 128
#define DROP_TO_FLOOR(e) ENGFN(pfnDropToFloor, int, edict_t *)(e)
#define ALLOC_STRING(s) ENGFN(pfnAllocString, int, const char *)(s)

/* 1C2670: CC4_Spawn.  Xbox: no Precache call; a C4 placed by the map (targetname) stays hidden on the floor. */
void CC4_Spawn(CC4 *this)
{
    CBasePlayerWeapon *w = &this->base;
    SET_MODEL(w->pev->pContainingEntity, "models/w_backpack.mdl");
    w->pev->frame = 0;
    w->pev->body = 3;
    w->pev->sequence = 0;
    w->pev->framerate = 0;
    w->pev->classname = MAKE_STRING("weapon_c4");
    w->m_iId = WEAPON_C4;
    w->m_iDefaultAmmo = 1;
    this->m_bStartedArming = 0;
    this->m_fArmedTime = 0;
    if (w->pev->targetname) {
        w->pev->effects |= EF_NODRAW;
        DROP_TO_FLOOR(w->pev->pContainingEntity);
        return;
    }
    CBasePlayerWeapon_FallInit(w);
    w->m_pfnThink = (void *)CBasePlayerItem_FallThink;
    w->pev->nextthink = 0.1f;
}

/* 1C2740: CC4_Precache */
void CC4_Precache(CC4 *this)
{
    PRECACHE_MODEL("models/v_c4.mdl");
    PRECACHE_MODEL("models/w_backpack.mdl");
    PRECACHE_SOUND("weapons/c4_click.wav");
}

/* 1C2790: CC4_GetItemInfo */
int CC4_GetItemInfo(CC4 *this, ItemInfo *p)
{
    p->pszName = STRING(this->base.pev->classname);
    p->iMaxAmmo2 = -1;
    p->iMaxClip = -1;
    p->pszAmmo1 = "C4";
    p->iMaxAmmo1 = C4_MAX_CARRY;
    p->pszAmmo2 = 0;
    p->iSlot = 4;
    p->iPosition = 3;
    p->iId = this->base.m_iId = WEAPON_C4;
    p->iWeight = C4_WEIGHT;
    p->iFlags = 24;     /* ITEM_FLAG_LIMITINWORLD | ITEM_FLAG_EXHAUSTIBLE */
    return 1;
}

/* 1C2800: CC4_Deploy */
int CC4_Deploy(CC4 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->body = 0;
    this->m_bStartedArming = 0;
    this->m_fArmedTime = 0;
    return CBasePlayerWeapon_DefaultDeploy(w, "models/v_c4.mdl", "models/p_c4.mdl", C4_DRAW, "c4", UseDecrement(w) != 0);
}

/* 1C2850: CC4_DeployViewModel */
int CC4_DeployViewModel(CC4 *this)
{
    CBasePlayerWeapon *w = &this->base;
    w->pev->body = 0;
    this->m_bStartedArming = 0;
    this->m_fArmedTime = 0;
    return CBasePlayerWeapon_DefaultDeployViewModel(w, "models/v_c4.mdl", C4_DRAW, UseDecrement(w) != 0);
}

/* 1C2890: CC4_Holster (DestroyItem inlined) */
void CC4_Holster(CC4 *this, int skiplocal)
{
    CBasePlayerWeapon *w = &this->base;
    w->m_pPlayer->m_flNextAttack = 0.5f;
    this->m_bStartedArming = 0;
    if (!w->m_pPlayer->m_rgAmmo[w->m_iPrimaryAmmoType]) {
        w->m_pPlayer->pev->weapons &= ~(1 << WEAPON_C4);
        if (!g_bClientWeapons) {
            if (w->m_pPlayer) RemovePlayerItem(w->m_pPlayer, w);
            Kill(w);
        }
    }
    EMIT_SOUND(w->m_pPlayer->pev->pContainingEntity, CHAN_WEAPON, "common/null.wav", 1.0f, ATTN_NORM);
}

/* 1C2E70: CC4_WeaponIdle */
void CC4_WeaponIdle(CC4 *this)
{
    CBasePlayerWeapon *w = &this->base;
    if (this->m_bStartedArming == 1) {
        /* the button was released before the bomb was planted */
        this->m_bStartedArming = 0;
        if (!g_bClientWeapons) {
            ResetMaxSpeed(w->m_pPlayer);
            w->m_flNextPrimaryAttack = 1.0f;
            CBasePlayer_SetProgressBarTime(w->m_pPlayer, 0);
        }
        if (this->m_bBombPlacedAnimation == 1) SendWeaponAnim(w, C4_DRAW, UseDecrement(w) != 0);
        else SendWeaponAnim(w, C4_IDLE1, UseDecrement(w) != 0);
    }
    if (w->m_flTimeWeaponIdle > 0.0f) return;
    if (w->m_pPlayer->m_rgAmmo[w->m_iPrimaryAmmoType] <= 0) { RetireWeapon(w); return; }
    SendWeaponAnim(w, C4_DRAW, UseDecrement(w) != 0);
    SendWeaponAnim(w, C4_IDLE1, UseDecrement(w) != 0);
}

/* 1C2F60: CC4_KeyValue */
void CC4_KeyValue(CC4 *this, KeyValueData *pkvd)
{
    entvars_t *pev = this->base.pev;
    if (FStrEq(pkvd->szKeyName, "detonatedelay")) {
        this->base.pev->speed = (float)atof(pkvd->szValue);
        pkvd->fHandled = 1;
    } else if (FStrEq(pkvd->szKeyName, "detonatetarget")) {
        this->base.pev->noise1 = ALLOC_STRING(pkvd->szValue);
        pkvd->fHandled = 1;
    } else if (FStrEq(pkvd->szKeyName, "defusetarget")) {
        this->base.pev->target = ALLOC_STRING(pkvd->szValue);
        pkvd->fHandled = 1;
    } else pkvd->fHandled = 0;
    (void)pev;
}

/* 1C3200: weapon_c4 (LINK_ENTITY_TO_CLASS; pev in eax) */
void *weapon_c4(entvars_t *pev)
{
    LINK_ENTITY_TO_CLASS_BODY(CC4, CC4_vtable)
}
