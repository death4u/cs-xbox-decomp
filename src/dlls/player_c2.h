/* player_c2.h - declarations shared by the player.cpp modules (0x110000-0x126000) */
#ifndef PLAYER_C2_H
#define PLAYER_C2_H
#include "cbase_c2.h"

#ifndef CVAR_C2_DEFINED
#define CVAR_C2_DEFINED
typedef struct cvar_c2_s { const char *name, *string; int flags; float value; struct cvar_c2_s *next; } cvar_c2_t;
#endif
typedef struct { int iSlot, iPosition; const char *pszAmmo1; int iMaxAmmo1; const char *pszAmmo2; int iMaxAmmo2; const char *pszName; int iMaxClip, iId, iFlags, iWeight; } ItemInfo;
/* the weapon code also runs on the client side (view model prediction); game logic is skipped then */
GLOBAL(int, g_bClientDllCall);                      /* 7D6D4C */

enum { UNASSIGNED, TERRORIST, CT, SPECTATOR };
enum { MODEL_UNASSIGNED, MODEL_URBAN, MODEL_TERROR, MODEL_LEET, MODEL_ARCTIC, MODEL_GSG9, MODEL_GIGN, MODEL_SAS, MODEL_GUERILLA, MODEL_VIP };
enum { ARMOR_NONE, ARMOR_KEVLAR, ARMOR_VESTHELM };
enum { HITGROUP_GENERIC, HITGROUP_HEAD, HITGROUP_CHEST, HITGROUP_STOMACH, HITGROUP_LEFTARM, HITGROUP_RIGHTARM, HITGROUP_LEFTLEG,
       HITGROUP_RIGHTLEG, HITGROUP_SHIELD };
enum { DEAD_NO, DEAD_DYING, DEAD_DEAD, DEAD_RESPAWNABLE, DEAD_DISCARDBODY };
enum { FL_CLIENT = 1 << 3, FL_ONGROUND = 1 << 9, FL_FAKECLIENT = 1 << 13, FL_SPECTATOR = 1 << 26, FL_KILLME = 1 << 30, FL_DORMANT = 1 << 31 };
enum { CHAN_AUTO, CHAN_WEAPON, CHAN_VOICE, CHAN_ITEM, CHAN_BODY, CHAN_STREAM, CHAN_STATIC };
enum { SVC_TEMPENTITY = 23, TE_SPARKS = 9, TE_GUNSHOTDECAL = 109, TE_PLAYERATTACHMENT = 124 };
enum { SOLID_NOT, SOLID_TRIGGER, SOLID_BBOX, SOLID_SLIDEBOX, SOLID_BSP };
enum { MOVETYPE_NONE, MOVETYPE_WALK = 3, MOVETYPE_STEP, MOVETYPE_FLY, MOVETYPE_TOSS, MOVETYPE_PUSH, MOVETYPE_NOCLIP, MOVETYPE_FLYMISSILE, MOVETYPE_BOUNCE,
       MOVETYPE_BOUNCEMISSILE, MOVETYPE_FOLLOW, MOVETYPE_PUSHSTEP };
enum { FCAP_CONTINUOUS_USE = 0x10 };
enum { TE_STREAK_SPLASH = 25, HUD_PRINTNOTIFY = 1, HUD_PRINTCONSOLE, HUD_PRINTTALK, HUD_PRINTCENTER };
enum { at_notice, at_console, at_aiconsole, at_warning, at_error, at_logged };
enum { TRAIN_OFF, TRAIN_NEUTRAL, TRAIN_SLOW, TRAIN_MEDIUM, TRAIN_FAST, TRAIN_BACK };
enum { LOG_ENEMYATTACK = 1, LOG_TEAMMATEATTACK = 2 };
enum { WEAPON_NONE, WEAPON_P228, WEAPON_SHIELDGUN, WEAPON_SCOUT, WEAPON_HEGRENADE, WEAPON_XM1014, WEAPON_C4, WEAPON_MAC10, WEAPON_AUG,
       WEAPON_SMOKEGRENADE, WEAPON_ELITE, WEAPON_FIVESEVEN, WEAPON_UMP45, WEAPON_SG550, WEAPON_GALIL, WEAPON_FAMAS, WEAPON_USP,
       WEAPON_GLOCK18, WEAPON_AWP, WEAPON_MP5N, WEAPON_M249, WEAPON_M3, WEAPON_M4A1, WEAPON_TMP, WEAPON_G3SG1, WEAPON_FLASHBANG,
       WEAPON_DEAGLE, WEAPON_SG552, WEAPON_AK47, WEAPON_KNIFE, WEAPON_P90 };
/* m_flDisplayHistory: hints and messages already shown to the player */
enum { DHF_ROUND_STARTED = 1 << 1, DHF_HOSTAGE_SEEN_FAR = 1 << 2, DHF_HOSTAGE_SEEN_NEAR = 1 << 3, DHF_HOSTAGE_USED = 1 << 4, DHF_HOSTAGE_INJURED = 1 << 5,
       DHF_HOSTAGE_KILLED = 1 << 6, DHF_FRIEND_SEEN = 1 << 7, DHF_ENEMY_SEEN = 1 << 8, DHF_FRIEND_INJURED = 1 << 9, DHF_FRIEND_KILLED = 1 << 10,
       DHF_ENEMY_KILLED = 1 << 11, DHF_BOMB_RETRIEVED = 1 << 12, DHF_AMMO_EXHAUSTED = 1 << 15, DHF_IN_TARGET_ZONE = 1 << 16,
       DHF_IN_RESCUE_ZONE = 1 << 17, DHF_IN_ESCAPE_ZONE = 1 << 18, DHF_IN_VIPSAFETY_ZONE = 1 << 19, DHF_NIGHTVISION = 1 << 20,
       DHF_HOSTAGE_CTMOVE = 1 << 21, DHF_SPEC_DUCK = 1 << 22 };
enum { DMG_BULLET = 1 << 1, DMG_FALL = 1 << 5, DMG_BLAST = 1 << 6, DMG_DROWN = 1 << 14, DMG_PARALYZE = 1 << 15, DMG_EXPLOSION = 1 << 24 };
enum { PLAYER_IDLE, PLAYER_WALK, PLAYER_JUMP, PLAYER_SUPERJUMP, PLAYER_DIE, PLAYER_ATTACK1, PLAYER_ATTACK2, PLAYER_FLINCH, PLAYER_LARGE_FLINCH,
       PLAYER_RELOAD, PLAYER_HOLDBOMB };
enum { SVC_DIRECTOR = 51, DRC_CMD_EVENT = 2, OBS_IN_EYE = 4, STATUSICON_HIDE = 0, STATUSICON_SHOW, STATUSICON_FLASH };
#define WEAPON_ALLWEAPONS_MASK 0x80000000       /* the suit bit */
enum { GR_PLR_DROP_GUN_NO = 9, GR_PLR_DROP_AMMO_NO = 12 };
#define ATTN_NORM 0.8f
#define PITCH_NORM 100

/* enginecallback.h / util.h helpers */
entvars_t *VARS_EntOffset(int eoffset);
int FNullEnt(edict_t *pent);
int FStrEq_(const char *a, const char *b);
int FClassnameIs(entvars_t *pev, const char *name);
float *Vector_Divide(const float *vec, float *result, float scale);
float Vector_Length(const float *vec);
float *Vector_Normalize(const float *vec, float *result);
void EMIT_SOUND(edict_t *entity, int channel, const char *sample, float volume, float attenuation);
void EMIT_SOUND_DYN(const char *sample, edict_t *entity, int channel, float volume, float attenuation, int flags, int pitch);
CBaseEntity *CBaseEntity_InstanceEdict(edict_t *pent);
CBaseEntity *CBaseEntity_InstanceVars(entvars_t *pev);
CBaseEntity *UTIL_FindEntityByClassname(void *pStartEntity, const char *name);
CBasePlayer *GetClassPtr_CBasePlayer(entvars_t *pev);
void UTIL_LogPrintf(const char *fmt, ...);
void UTIL_BloodDrips(const float *origin, int color, int amount);
void UTIL_Sparks(const float *position);
const char *GetTeam(int team);

float *ClientSide_GetGunPosition(float *result, float originX, float originY, float originZ);
CBaseEntity *GetClassPtr_CBaseEntity(entvars_t *pev);
CGrenade *GetClassPtr_CGrenade(entvars_t *pev);
CBaseEntity *CBaseEntity_Create(const char *szName, const float *vecOrigin, const float *vecAngles, edict_t *pentOwner);
int MaxAmmoCarry(string_t iszName);
void CWeaponBox_Kill(CWeaponBox *self);
int CWeaponBox_PackWeapon(CWeaponBox *self, CBasePlayerItem *pWeapon);
int CWeaponBox_GiveAmmo(CWeaponBox *self, int iCount, const char *szName, int iMax, int *pIndex);
void ClientUI_Command(const char *command);      /* Xbox menu / tutorial command */
GLOBAL(const char *, g_pszLevelName);            /* 55209C: map name ("cs_training") */
GLOBAL(CShotStats *, g_pShotStats);              /* 552B08 */
GLOBAL(ItemInfo, g_ItemInfoArray[32]);           /* 527D40 */

/* combat.cpp */
int CBaseMonster_TakeDamage(CBaseMonster *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType);
void AddMultiDamage(entvars_t *pevInflictor, CBaseEntity *pEntity, float flDamage, int bitsDamageType);
void CBaseMonster_BloodSplat(const float *vecSrc, const float *vecDir, int HitLocation, int iVelocity);
int CBaseMonster_TakeHealth(CBaseMonster *self, float flHealth, int bitsDamageType);

/* player.cpp */
float CHalfLifeMultiplay_GetRoundRemainingTime(CHalfLifeMultiplay *self);
int CCSBot_IsX950Pending(CCSBot *self);
void LinkUserMessages(void);
const char *GetCSModelName(int item_id);
void CBasePlayer_SetPlayerModel(CBasePlayer *self);
void CBasePlayer_Radio(CBasePlayer *self, const char *msg_id, const char *msg_verbose, int floodCheck);
void CBasePlayer_Pain(CBasePlayer *self, int hitgroup, int hasArmour);
void CBasePlayer_DeathSound(CBasePlayer *self);
int TrainSpeed(int iSpeed, int iMax);
const char *GetKillerWeaponName(entvars_t *pevInflictor, entvars_t *pevKiller);
void LogAttack(CBasePlayer *pAttacker, CBasePlayer *pVictim, int teamAttack, int healthHit, int armorHit, int newHealth, int newArmor, const char *weaponName);
int CBasePlayer_TakeDamage(CBasePlayer *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType);
void CBasePlayer_PackDeadPlayerItems(CBasePlayer *self);
void CBasePlayer_GiveDefaultItems(CBasePlayer *self);
void CBasePlayer_RemoveAllItems(CBasePlayer *self, int removeSuit);
void CBasePlayer_SetBombIcon(CBasePlayer *self, int bFlash);
void CBasePlayer_SetProgressBarTime(CBasePlayer *self, int time);
void CBasePlayer_SendFOV(CBasePlayer *self, int fov);
const char *GetWeaponName(entvars_t *pevInflictor, entvars_t *pevKiller);
void CBasePlayer_SetAnimation(int playerAnim, CBasePlayer *self);
int CBasePlayer_IsArmored(CBasePlayer *self, int nHitGroup);
int CBasePlayer_ShouldDoLargeFlinch(CBasePlayer *self, int nHitGroup, int nGunType);
void CBasePlayer_GiveNamedItem(CBasePlayer *self, const char *pszName);
void CBasePlayer_SetScoreboardAttributes(CBasePlayer *self, CBasePlayer *destination);
void CBasePlayer_ResetAutoaim(CBasePlayer *self);
void BombTargetFlash_Set(CBasePlayer *player);
void RescueZoneIcon_Set(CBasePlayer *player);
void RescueZoneIcon_Clear(CBasePlayer *player);
void EscapeZoneIcon_Set(CBasePlayer *player);
void EscapeZoneIcon_Clear(CBasePlayer *player);
void VIP_SafetyZoneIcon_Set(CBasePlayer *player);
void VIP_SafetyZoneIcon_Clear(CBasePlayer *player);
void BuyZoneIcon_Set(CBasePlayer *player);
void BuyZoneIcon_Clear(CBasePlayer *player);

/* inline helpers */
/* CBasePlayer::HintMessage, inlined everywhere: queue a "#Hint_..." message for the hint box */
static inline void CBasePlayer_HintMessage(CBasePlayer *self, const char *message, int displayIfDead)
{
    if (!displayIfDead && !V_CBaseEntity_IsAlive(self)) return;
    CHintMessageQueue *queue = &self->m_hintMessageQueue;
    if (!self->m_bShowHints || queue->m_count >= 8) return;
    queue->m_messages[queue->m_tail] = message;
    queue->m_tail = (queue->m_tail + 1) % 8;
    queue->m_count++;
}
#endif
