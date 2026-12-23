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
       DHF_HOSTAGE_CTMOVE = 1 << 22 };       /* Xbox: the "stay" tutorial has been shown */
enum { DMG_BULLET = 1 << 1, DMG_FALL = 1 << 5, DMG_BLAST = 1 << 6, DMG_DROWN = 1 << 14, DMG_PARALYZE = 1 << 15, DMG_EXPLOSION = 1 << 24 };
enum { PLAYER_IDLE, PLAYER_WALK, PLAYER_JUMP, PLAYER_SUPERJUMP, PLAYER_DIE, PLAYER_ATTACK1, PLAYER_ATTACK2, PLAYER_FLINCH, PLAYER_LARGE_FLINCH,
       PLAYER_RELOAD, PLAYER_HOLDBOMB };
enum { PRIMARY_WEAPON_SLOT = 1, PISTOL_SLOT, KNIFE_SLOT, GRENADE_SLOT, C4_SLOT };
enum { SF_NORESPAWN = 1 << 30, SVC_DIRECTOR = 51, DRC_CMD_EVENT = 2, OBS_IN_EYE = 4, STATUSICON_HIDE = 0, STATUSICON_SHOW, STATUSICON_FLASH };
#define WEAPON_ALLWEAPONS_MASK 0x80000000       /* the suit bit */
enum { GR_PLR_DROP_GUN_NO = 9, GR_PLR_DROP_AMMO_NO = 12 };
enum { ACT_RESET, ACT_IDLE, ACT_GUARD, ACT_WALK, ACT_RUN, ACT_FLY, ACT_SWIM, ACT_HOP, ACT_LEAP, ACT_CROUCH = 17, ACT_CROUCHIDLE,
       ACT_RANGE_ATTACK1 = 28, ACT_RANGE_ATTACK2, ACT_RELOAD = 32, ACT_DIESIMPLE = 36, ACT_DIEBACKWARD, ACT_DIEFORWARD, ACT_DIEVIOLENT,
       ACT_HOVER = 50, ACT_DIE_HEADSHOT = 66, ACT_DIE_CHESTSHOT, ACT_DIE_GUTSHOT, ACT_DIE_BACKSHOT, ACT_FLINCH = 77, ACT_LARGE_FLINCH, ACT_HOLDBOMB };
enum { THROW_NONE, THROW_FORWARD, THROW_BACKWARD, THROW_HITVEL, THROW_BOMB, THROW_GRENADE, THROW_HITVEL_MINUS_AIRVEL };
enum { FL_FROZEN = 1 << 12, FL_DUCKING = 1 << 14, EF_NOINTERP = 32, EF_NODRAW = 128, IN_ATTACK = 1 << 0 };
enum { OBS_CHASE_FREE = 2, GIB_NORMAL = 0, GIB_NEVER, GIB_ALWAYS, HITGROUP_SHIELD_DISABLED = 1, FFADE_OUT = 1, FFADE_STAYOUT = 4 };
/* bot manager events */
enum { EVENT_WEAPON_FIRED = 1, EVENT_WEAPON_RELOADED, EVENT_PLAYER_FOOTSTEP = 7, EVENT_PLAYER_JUMPED, EVENT_PLAYER_DIED };
enum { USE_OFF, USE_ON, USE_SET, USE_TOGGLE };
enum { CAREER_EVENT_DIE = 2 };
enum { JOINED, SHOWLTEXT, READINGLTEXT, SHOWTEAMSELECT, PICKINGTEAM, GETINTOGAME };
enum { Menu_OFF, Menu_ChooseTeam, Menu_IGChooseTeam, Menu_ChooseAppearance, Menu_Buy };
enum { DMG_BURN = 1 << 3, DMG_DROWNRECOVER = 1 << 19, DMG_ACID = 1 << 20, itbd_DrownRecover = 4 };
enum { CONTENTS_EMPTY = -1, CONTENTS_SOLID = -2, CONTENTS_WATER = -3, CONTENTS_SLIME = -4, CONTENTS_LAVA = -5 };
enum { FL_INWATER = 1 << 4, FL_CUSTOMENTITY = 1 << 20, IN_JUMP = 1 << 1, IN_ATTACK2 = 1 << 11, IN_SCORE = 1 << 15 };
enum { PFLAG_ONLADDER = 1, PFLAG_ONTRAIN = 2, PFLAG_ONBARNACLE = 4, PFLAG_DUCKING = 8, PFLAG_USING = 16, PFLAG_OBSERVER = 32 };
enum { HIDEHUD_WEAPONS = 1, HIDEHUD_FLASHLIGHT = 2, HIDEHUD_ALL = 4, HIDEHUD_HEALTH = 8, HIDEHUD_TIMER = 16, HIDEHUD_MONEY = 32, TE_KILLPLAYERATTACHMENTS = 125 };
enum { WPNSTATE_SHIELD_DRAWN = 1 << 5 };
#define MAX_ACCOUNT 16000
enum { FCAP_IMPULSE_USE = 8, FCAP_ONOFF_USE = 0x20, FCAP_DIRECTIONAL_USE = 0x40, IN_DUCK = 1 << 2, IN_USE = 1 << 5, IN_RELOAD = 1 << 13 };
enum { TRAIN_ACTIVE = 0x80, TRAIN_NEW = 0xC0, CLASS_PLAYER = 2, CLASS_VEHICLE = 14, GR_TEAMMATE = 1 };
enum { FL_CONVEYOR = 1 << 2, FL_WATERJUMP = 1 << 11 };
enum { SIGNAL_BUY = 1, SIGNAL_BOMB = 2, SIGNAL_RESCUE = 4, SIGNAL_ESCAPE = 8, SIGNAL_VIPSAFETY = 16 };
enum { itbd_Paralyze, itbd_NerveGas, itbd_Poison, itbd_Radiation, itbd_Acid = 5, itbd_SlowBurn, itbd_SlowFreeze };
enum { ITEM_HEALTHKIT = 1, ITEM_ANTIDOTE, ITEM_SECURITY, DMG_TIMEBASED = 0xFFC000 };
enum { bits_SOUND_NONE = 0, bits_SOUND_COMBAT = 1, bits_SOUND_WORLD = 2, bits_SOUND_PLAYER = 4 };
enum { IN_FORWARD = 1 << 3, IN_BACK = 1 << 4, IN_MOVELEFT = 1 << 9, IN_MOVERIGHT = 1 << 10, FL_ONTRAIN = 1 << 24, SF_TRACKTRAIN_NOCONTROL = 2 };
enum { EVENT_PLAYER_LANDED_HARD = 10, EF_DIMLIGHT = 8, EXTRA_SCORE_DEAD = 1, EXTRA_SCORE_BOMB = 2, EXTRA_SCORE_VIP = 4 };
enum { DHF_FORGET_ON_SPAWN = DHF_ROUND_STARTED | DHF_HOSTAGE_KILLED | DHF_FRIEND_KILLED | DHF_BOMB_RETRIEVED };
enum { DHF_FORGET_ON_RESTORE = DHF_HOSTAGE_SEEN_FAR | DHF_HOSTAGE_SEEN_NEAR | DHF_HOSTAGE_USED | DHF_HOSTAGE_INJURED | DHF_FRIEND_SEEN | DHF_ENEMY_SEEN |
       DHF_FRIEND_INJURED | DHF_ENEMY_KILLED | DHF_AMMO_EXHAUSTED | DHF_IN_TARGET_ZONE | DHF_IN_RESCUE_ZONE | DHF_IN_ESCAPE_ZONE | DHF_IN_VIPSAFETY_ZONE |
       1 << 21 | DHF_HOSTAGE_CTMOVE };
enum { DECAL_LAMBDA6 = 10, DECAL_BLOOD1 = 13, BLOOD_COLOR_RED = 247 };
enum { MAX_ITEM_TYPES = 6, ITEM_FLAG_EXHAUSTIBLE = 16, DAMAGE_AIM = 2, CLASS_HUMAN_PASSIVE = 3, HIDEHUD_CROSSHAIR = 64 };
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
CBasePlayer *UTIL_PlayerByIndex(int playerIndex);
CBasePlayer *UTIL_GetLocalPlayer(void);
void UTIL_MakeVectors(const float *angles);
void UTIL_ScreenFadeBuild(ScreenFade *fade, const float *color, float fadeTime, float fadeHold, int alpha, int flags);
void UTIL_ScreenFadeWrite(ScreenFade *fade, void *pEntity);
CSound *CSoundEnt_SoundPointerForIndex(int iIndex);
void ExplosionCreate(const float *center, const float *angles, edict_t *pOwner, int magnitude, int doDamage, float spriteScale);
void CGrenade_ShootTimed(entvars_t *pevOwner, float startX, float startY, float startZ, float velX, float velY, float velZ, float time);
void CGrenade_ShootTimed2(entvars_t *pevOwner, float startX, float startY, float startZ, float velX, float velY, float velZ, float time, int iTeam, int usEvent);
void CGrenade_ShootSmokeGrenade(entvars_t *pevOwner, float startX, float startY, float startZ, float velX, float velY, float velZ, float time, int usEvent);
int CBaseAnimating_LookupActivity(void *self, int activity);
int CBaseAnimating_LookupSequence(void *self, const char *label);
void CBaseAnimating_ResetSequenceInfo(void *self);
void CCareerTaskManager_HandleEvent(CCareerTaskManager *self, int event);
void CareerTasks_HandleEnemyKill(int bKilledByHuman, int bWasBlind, const char *weaponName);
GLOBAL(CBotManager *, TheBots);                  /* 552A8C */
GLOBAL(CCareerTaskManager *, TheCareerTasks);    /* 552A78 */
GLOBAL(entvars_t *, g_pevLastInflictor);         /* 527A94 */
GLOBAL(int, g_ulModelIndexPlayer);               /* 5425CC */
void VectorAngles(const float *forward, float *angles);
int IsThereABomber(void);
int IsThereABomb(void);
void CheckStartMoney(void);
void respawn(entvars_t *pevDead, int fCopyCorpse);
float CBaseAnimating_StudioFrameAdvance(void *self, float flInterval);
float *UTIL_ClampVectorToBox(float *result, const float *input, const float *clampSize);
void Tutorial_HostageStay(void);
int EHANDLE_IsValid(const EHANDLE *self);
GLOBAL(globalvars_t *, g_pClientGlobals);        /* 552B94: globals of the client side */
GLOBAL(void, (*g_pfnAngleVectors)(const float *angles, float *forward, float *right, float *up));   /* 543148 */
GLOBAL(char, g_szDtos1[32]);                     /* 5BEAA8: number buffer (UTIL_dtos1) */
char *UTIL_VarArgs(const char *format, ...);
void CHintMessageQueue_Update(CHintMessageQueue *self, CBasePlayer *player);
int IsIdleKickExempt(const char *playerName);
void ClientSide_TraceLine(const float *start, const float *end, TraceResult *trace);
void EMIT_GROUPID_SUIT(edict_t *entity, int isentenceg);
void EMIT_SOUND_SUIT(edict_t *entity, const char *sample);
GLOBAL(int, g_fGameOver);                        /* 5425D4 */
void CSoundEnt_InsertSound(int iType, const float *origin, int iVolume, float duration);
CBaseEntity *UTIL_FindEntityInSphere(void *pStart, const float *center, float radius, float *pDistSquared);
int Vector_Equal(const float *a, const float *b);
void *EHANDLE_Get(const EHANDLE *self);
void UTIL_DecalTrace(TraceResult *trace, int decalNumber);
void UTIL_PlayerDecalTrace(TraceResult *trace, int playernum, int decalNumber, int bIsCustom);
void CBaseEntity_SUB_Remove(CBaseEntity *self);
void CBaseEntity_UpdateOnRemove(void *self);
int CBaseToggle_Save(void *self, CSave *save);
int CBaseAnimating_Restore(void *self, CRestore *restore);
int CSave_WriteFields(void *self, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount);
int CRestore_ReadFields(void *self, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount);
void ClientSide_SelectLastItem(CBasePlayer *player);
GLOBAL(char *, giAmmoNames[32][2]);              /* 5282C0: AmmoInfo { pszName, iId } */
GLOBAL(int, g_Language);                         /* 5425C8 */
enum { LANGUAGE_ENGLISH, LANGUAGE_GERMAN };
CBaseEntity *GetClassPtr_CSprayCan(entvars_t *pev);
void CGib_SpawnRandomGibs(entvars_t *pevVictim, int cGibs, int human);
void CGlobalState_DumpGlobals(CGlobalState *self);
void XboxUIServer_BuyItemCode(CBasePlayer *player, int code);
void ExportPrecacheList_Add(void *self, const char *name);
int DispatchSpawn(edict_t *pent);
void DispatchTouch(edict_t *pentTouched, edict_t *pentOther);
GLOBAL(int, gEvilImpulse101);                    /* 527A90 */
void FireTargets(const char *targetName, void *pActivator, void *pCaller, int useType, float value);
void CCSBotManager_SetLooseBomb(void *self, CBaseEntity *bomb);
int CWeaponBox_PackAmmo(CWeaponBox *self, string_t iszName, int iCount);
void Tutorial_FoundHostage(void);
GLOBAL(int, g_GameSession[]);                    /* 554208: network session object of the Xbox build */
void GameSession_SetPlayer(void *self, int userId, CBasePlayer *player);
void GameSession_SendPlayerState(void *self, int userId, int team, int deadflag);
void GameSession_PlayerSpawned(void *self, int userId);
int ENTINDEX_short(void *entity);

/* combat.cpp */
int CBaseMonster_TakeDamage(CBaseMonster *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType);
void AddMultiDamage(entvars_t *pevInflictor, CBaseEntity *pEntity, float flDamage, int bitsDamageType);
void CBaseMonster_BloodSplat(const float *vecSrc, const float *vecDir, int HitLocation, int iVelocity);
int CBaseMonster_TakeHealth(CBaseMonster *self, float flHealth, int bitsDamageType);

/* player.cpp */
float CHalfLifeMultiplay_GetRoundRemainingTime(CHalfLifeMultiplay *self);
byte CCSBot_IsBlind(CCSBot *self);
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
void CBasePlayer_SetAnimation(CBasePlayer *self, int playerAnim);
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

void CBasePlayer_Killed(CBasePlayer *self, entvars_t *pevAttacker, int iGib);
int IsBombCarrier(CBasePlayer *player);
void CBasePlayer_PlayerDeathThink(CBasePlayer *self);
void CBasePlayer_DropPlayerItem(CBasePlayer *self, const char *pszItemName, int bForced);

void CBasePlayer_WaterMove(CBasePlayer *self);
int CBasePlayer_IsOnLadder(CBasePlayer *self);
void CBasePlayer_AddAccount(CBasePlayer *self, int amount, int bTrackChange);
void CBasePlayer_SyncRoundTimer(CBasePlayer *self, int bStart);
void ResetMenu(CBasePlayer *player);
void MenuPrint(CBasePlayer *player, const char *msg);
void CBasePlayer_MakeVIP(CBasePlayer *self);
void CBasePlayer_JoiningThink(CBasePlayer *self);
void CBasePlayer_Disappear(CBasePlayer *self);
void CBasePlayer_RoundRespawn(CBasePlayer *self);
byte CBasePlayer_CanBuyMoreWeapons(CBasePlayer *self);
void CBasePlayer_CountWeaponPurchase(CBasePlayer *self);
void CBasePlayer_StartDeathCam(CBasePlayer *self);
void CBasePlayer_StartObserver(CBasePlayer *self, float posX, float posY, float posZ, float viewX, float viewY, float viewZ);
int CBasePlayer_HasWeapons(CBasePlayer *self);
void SendClientCorpse(CBasePlayer *self);
void CBasePlayer_Observer_SetMode(CBasePlayer *self, int iMode);
GLOBAL(cvar_c2_t, cv_mp_maxplayerweapons);       /* 37D6B4 */
GLOBAL(cvar_c2_t, cv_mp_maxteamweapons);         /* 37D6C8 */
GLOBAL(int, g_iTeamWeaponsLeft[2]);              /* 55296C: weapons a team may still buy this round (Xbox) */
GLOBAL(unsigned char, g_bClientHasShield);       /* 552BA8 */

CBaseEntity *CBasePlayer_FindUseEntity(CBasePlayer *self);
void CBasePlayer_PlayerUse(CBasePlayer *self);
void CBasePlayer_HostageUsed(CBasePlayer *self, int bStay);
void CBasePlayer_SendWeatherInfo(CBasePlayer *self);
void CBasePlayer_AutoShowBuyMenu(CBasePlayer *self, int bDisplay);
byte CBasePlayer_CanPlayerBuy(CBasePlayer *self, int bDisplay);

void CBasePlayer_PreThink(CBasePlayer *self);
void CBasePlayer_CheckTimeBasedDamage(CBasePlayer *self);
void CBasePlayer_UpdateGeigerCounter(CBasePlayer *self);
void CBasePlayer_CheckSuitUpdate(CBasePlayer *self);
void CBasePlayer_UpdatePlayerSound(CBasePlayer *self);
void CBasePlayer_Observer_HandleButtons(CBasePlayer *self);
void CBasePlayer_Observer_CheckTarget(CBasePlayer *self);
void CBasePlayer_Observer_CheckProperties(CBasePlayer *self);

int IsSpawnPointValid(float *pDistance, CBaseEntity *pPlayer, CBaseEntity *pSpot);
int FNullEnt_Entity(CBaseEntity *pEntity);
edict_t *EntSelectSpawnPoint(CBasePlayer *pPlayer);
void CBasePlayer_SendScoreAttrib(CBasePlayer *self, CBasePlayer *destination);
void CBasePlayer_FlashlightTurnOn(CBasePlayer *self);
void CBasePlayer_FlashlightTurnOff(CBasePlayer *self);
int CBasePlayer_FlashlightIsOn(CBasePlayer *self);
void CBloodSplat_Spray(CBaseEntity *self);
void CBasePlayer_ItemPostFrame(CBasePlayer *self);
void CBasePlayer_StudioProcessGait(CBasePlayer *self);

void CBasePlayer_CheatImpulseCommands(CBasePlayer *self, int iImpulse);
CBaseEntity *FindEntityForward(CBaseEntity *pMe);
void CSprayCan_Spawn(CBaseEntity *self, entvars_t *pevOwner);
void CBloodSplat_Spawn(CBaseEntity *self, entvars_t *pevOwner);
byte CBasePlayer_HasShieldFn(CBasePlayer *self);
int CBasePlayer_SwitchWeapon(CBasePlayer *self, CBasePlayerItem *pWeapon);
void CBasePlayer_TabulateAmmo(CBasePlayer *self);
int CBasePlayer_AmmoInventory(CBasePlayer *self, int iAmmoIndex);
int CBasePlayer_GetAmmoIndex(const char *psz);

void CBasePlayer_UpdateStatusBar(CBasePlayer *self);
void CBasePlayer_HandleSignals(CBasePlayer *self);
void CBasePlayer_SendHostagePositions(CBasePlayer *self);
void CBasePlayer_SendAmmoUpdate(CBasePlayer *self);

float *CBasePlayer_GetAutoaimVector(CBasePlayer *self, float *result, float flDelta);
float *CBasePlayer_AutoaimDeflection(const float *vecSrc, CBasePlayer *self, float *result, float flDelta);
void CBasePlayer_SetCustomDecalFrames(CBasePlayer *self, int nFrames);
int CBasePlayer_HasPlayerItem(CBasePlayer *self, CBasePlayerItem *pCheckItem);
int CBasePlayer_HasNamedPlayerItem(CBasePlayer *self, const char *pszItemName);
void CBasePlayer_SwitchTeam(CBasePlayer *self);

void CBasePlayer_StudioEstimateGait(CBasePlayer *self);
void CBasePlayer_StudioPlayerBlend(int *pBlend, float *pPitch);
void CBasePlayer_CalculateYawBlend(CBasePlayer *self);
void CBasePlayer_SetPrefsFromUserinfo(CBasePlayer *self, char *infobuffer);

/* inline helpers */
/* queue a hint even if the player has switched hints off */
static inline void CBasePlayer_HintMessageOverride(CBasePlayer *self, const char *message)
{
    CHintMessageQueue *queue = &self->m_hintMessageQueue;
    if (queue->m_count >= 8) return;
    queue->m_messages[queue->m_tail] = message;
    queue->m_tail = (queue->m_tail + 1) % 8;
    queue->m_count++;
}

/* CBasePlayer::HintMessage, inlined everywhere: queue a "#Hint_..." message for the hint box */
static inline void CBasePlayer_HintMessage(CBasePlayer *self, const char *message, int displayIfDead)
{
    if (!displayIfDead && !V_CBaseEntity_IsAlive(self)) return;
    if (self->m_bShowHints) CBasePlayer_HintMessageOverride(self, message);
}

/* CBasePlayer::HasShield, inlined */
static inline int CBasePlayer_HasShield(CBasePlayer *self)
{
    if (g_bClientDllCall) return g_bClientHasShield;
    return self->pev && (self->pev->weapons & (1 << WEAPON_SHIELDGUN));
}

/* CBasePlayer::DetachTank, inlined: let go of a mounted gun */
static inline void CBasePlayer_DetachTank(CBasePlayer *self)
{
    edict_t *tank = self->m_pTank.m_pent;
    if (!tank || tank->serialnumber != self->m_pTank.m_serialnumber) return;
    V_CBaseEntity_Use(PRIVATE(tank), self, self, USE_OFF, 0);
    self->m_pTank.m_pent = NULL;
    self->m_pTank.m_serialnumber = 0;
}

/* CSound::Reset, inlined */
static inline void CSound_Reset(CSound *sound)
{
    for (int i = 0; i < 3; i++) sound->m_vecOrigin[i] = g_vecZero[i];
    sound->m_iType = 0;
    sound->m_iVolume = 0;
    sound->m_iNext = -1;
}

static inline void CBasePlayer_ClearCurWeapon(CBasePlayer *self)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgCurWeapon, NULL, ENT(self->pev));
    WRITE_BYTE(0);
    WRITE_BYTE(0xFF);
    WRITE_BYTE(0xFF);
    MESSAGE_END();
}

/* a dead (or escaped) player leaves the defuse kit behind */
static inline void CBasePlayer_DropDefuser(CBasePlayer *self)
{
    self->m_bHasDefuser = FALSE;
    self->pev->body = 0;
    CBasePlayer_GiveNamedItem(self, "item_thighpack");
    MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(self->pev));
    WRITE_BYTE(STATUSICON_HIDE);
    WRITE_STRING("defuser");
    MESSAGE_END();
    CBasePlayer_SetProgressBarTime(self, 0);
}

/* ClientPrint of one line, inlined */
static inline void ClientPrintLine(entvars_t *client, int msg_dest, const char *msg_name, const char *param1)
{
    if (g_bClientDllCall) return;
    MESSAGE_BEGIN(MSG_ONE, gmsgTextMsg, NULL, ENT(client));
    WRITE_BYTE(msg_dest);
    WRITE_STRING(msg_name);
    if (param1) WRITE_STRING(param1);
    MESSAGE_END();
}

static inline int IsTrainingMap(void) { return strncmp(g_pszLevelName + 3, "training", 8) == 0; }

/* a console message to everybody (UTIL_ClientPrintAll), inlined */
static inline void ClientPrintAll(int msg_dest, const char *msg_name, const char *param1)
{
    if (g_bClientDllCall) return;
    MESSAGE_BEGIN(MSG_ALL, gmsgTextMsg, NULL, NULL);
    WRITE_BYTE(msg_dest);
    WRITE_STRING(msg_name);
    if (param1) WRITE_STRING(param1);
    MESSAGE_END();
}

/* TeamInfo + ScoreInfo to everybody, inlined */
static inline void CBasePlayer_BroadcastTeamAndScore(CBasePlayer *self)
{
    MESSAGE_BEGIN(MSG_ALL, gmsgTeamInfo, NULL, NULL);
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(self->pev)));
    WRITE_STRING(self->m_iTeam == CT ? "CT" : self->m_iTeam == TERRORIST ? "TERRORIST" : self->m_iTeam == SPECTATOR ? "SPECTATOR" : "UNASSIGNED");
    MESSAGE_END();
    MESSAGE_BEGIN(MSG_ALL, gmsgScoreInfo, NULL, NULL);
    WRITE_BYTE(g_engfuncs.pfnIndexOfEdict(ENT(self->pev)));
    WRITE_SHORT((int)self->pev->frags);
    WRITE_SHORT(self->m_iDeaths);
    WRITE_SHORT(0);
    WRITE_SHORT(self->m_iTeam);
    MESSAGE_END();
}

/* UTIL_Remove, inlined */
static inline void UTIL_RemoveInline(CBaseEntity *entity)
{
    CBaseEntity_UpdateOnRemove(entity);
    entity->pev->flags |= FL_KILLME;
    entity->pev->targetname = 0;
}

static inline void UTIL_TraceLineIgnoring(const float *start, const float *end, int ignoreMonsters, edict_t *ignore, TraceResult *trace)
{
    if (g_bClientDllCall) ClientSide_TraceLine(start, end, trace);
    else g_engfuncs.pfnTraceLine(start, end, ignoreMonsters, ignore, trace);
}
#endif
