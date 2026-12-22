#ifndef WEAPONS_C2_H
#define WEAPONS_C2_H
/* weapons_c2.h: base classes of the weapons (ReGameDLL weapons.h) */
#include "player_c2.h"
#include "basedll_c22.h"

#define MAX_WEAPONS 32
#define MAX_AMMO_SLOTS 32
#define MAX_ITEM_TYPES 6
#define WEAPON_NOCLIP (-1)
#define ITEM_FLAG_NOAUTORELOAD 2
#define WPNSTATE_SHIELD_DRAWN (1 << 5)
enum { IN_ATTACK2 = 1 << 11, IN_RELOAD = 1 << 13 };
enum { BULLET_NONE, BULLET_PLAYER_9MM, BULLET_PLAYER_556MM = 12 };
enum { GR_WEAPON_RESPAWN_YES = 1, GR_WEAPON_RESPAWN_NO, GR_AMMO_RESPAWN_YES, GR_AMMO_RESPAWN_NO };
enum { PRIMARY_WEAPON_SLOT = 1, PISTOL_SLOT, KNIFE_SLOT, GRENADE_SLOT, C4_SLOT };     /* CBasePlayer::m_rgpPlayerItems */
typedef struct { const char *pszName; int iId; } AmmoInfo;
/* one bullet: the arguments and results of FireBullets3 (Xbox) */
typedef struct {
    vec3_t vecSrc, vecDirShooting;
    entvars_t *pevAttacker;
    float flSpread, flDistance, flRangeModifier;
    int iPenetration, iBulletType, iDamage;
    int shared_rand;
    vec3_t vecSpread;           /* result: the random direction */
    vec3_t vecRandom;           /* a random vector within -flSpread..flSpread */
} BulletInfo;

GLOBAL(AmmoInfo, g_AmmoInfoArray[MAX_AMMO_SLOTS]);        /* 5282C0 */
GLOBAL(int, giAmmoIndex);                                 /* 552A90 */
GLOBAL(unsigned char, g_bClientHasShield);                /* 552BA8: HasShield() while the client DLL predicts */

#define ITEM_INFO(weapon) (&g_ItemInfoArray[(weapon)->m_iId])
/* CBasePlayer::HasShield */
static inline int HasShield(CBasePlayer *player)
{
    if (g_bClientDllCall) return g_bClientHasShield;
    return player->pev && player->pev->weapons & (1 << WEAPON_SHIELDGUN);
}

BulletInfo *BulletInfo_BulletInfo(BulletInfo *self, float srcx, float srcy, float srcz, float dirx, float diry, float dirz, float flSpread, float flDamage, float flBulletType);
void CBaseEntity_FireBullets3(void *self, BulletInfo *info, int shots);
void PLAYBACK_EVENT_FULL(int flags, edict_t *invoker, int eventindex, float delay, const float *origin, const float *angles,
                         float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2);
void EjectBrass(const float *origin, const float *velocity, int entindex, const float *offset, const float *offset2, float rotation, int model, int soundtype, const float *velocity2);
void AddAmmoNameToAmmoRegistry(const char *szAmmoname);
void UTIL_PrecacheOtherWeapon(const char *szClassname);
void UTIL_PrecacheOther(const char *szClassname);

int CBasePlayer_HasPlayerItem(CBasePlayer *self, void *pCheckItem);
int CBasePlayer_GetAmmoIndex(const char *psz);
int CBasePlayer_AmmoInventory(int iAmmoIndex, CBasePlayer *self);
void CBasePlayer_TabulateAmmo(CBasePlayer *self);
int CBasePlayer_SwitchWeapon(CBasePlayer *self, void *pWeapon);
void CBaseDelay_SUB_UseTargets(void *self, void *pActivator, int useType, float value);
int CBaseAnimating_Restore(void *self, void *restore);

void CBasePlayerItem_DefaultTouch(CBasePlayerItem *self, CBaseEntity *other);
void CBasePlayerItem_FallThink(CBasePlayerItem *self);
void CBasePlayerItem_Materialize(void *self);
void CBasePlayerItem_AttemptToMaterialize(CBasePlayerItem *self);
void CBasePlayerWeapon_EjectBrassLate(CBasePlayerWeapon *self);
int CBasePlayerWeapon_HasSecondaryAttack(CBasePlayerWeapon *self);
void CBasePlayerWeapon_FireRemaining(CBasePlayerWeapon *self, int *shotsFired, float *shootTime, int bIsGlock);
int CBasePlayerWeapon_AddPrimaryAmmo(CBasePlayerWeapon *self, int iCount, const char *szName, int iMaxClip, int iMaxCarry);
int CBasePlayerWeapon_AddSecondaryAmmo(CBasePlayerWeapon *self, int iCount, const char *szName, int iMaxCarry);
void CBasePlayerWeapon_ReloadSound(CBasePlayerWeapon *self);
int ClientSide_DefaultDeploy(CBasePlayerWeapon *self, const char *szViewModel, int iAnim, int skiplocal);
int ClientSide_DefaultReload(CBasePlayerWeapon *self, int iClipSize, int iAnim, float fDelay);
void ClientSide_RetireWeapon(CBasePlayer *player, CBasePlayerWeapon *weapon);
void CBasePlayerAmmo_Spawn(CBaseEntity *self);
void CBasePlayerAmmo_DefaultTouch(CBaseEntity *self, CBaseEntity *other);
void CBasePlayerAmmo_Materialize(CBaseEntity *self);
int CWeaponBox_PackAmmo(CWeaponBox *self, string_t iszName, int iCount);
int CWeaponBox_HasWeapon(CWeaponBox *self, CBasePlayerItem *pCheckItem);
CBasePlayerItem *CWeaponBox_PickUp(CWeaponBox *self, CBasePlayer *player, int bUse);
void *GetClassPtr_CWeaponBox(entvars_t *pev);
void CArmoury_ArmouryTouch(CArmoury *self, CBaseEntity *other);
#endif
