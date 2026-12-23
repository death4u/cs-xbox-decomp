/* gamerules_c2.h: declarations of the game rules (gamerules.cpp, multiplay_gamerules.cpp) and what they use */
#ifndef GAMERULES_C2_H
#define GAMERULES_C2_H
#include "util_c2.h"
#ifndef CVAR_C2_DEFINED
#define CVAR_C2_DEFINED
typedef struct cvar_c2_s { const char *name, *string; int flags; float value; struct cvar_c2_s *next; } cvar_c2_t;
#endif
typedef struct { int iSlot, iPosition; const char *pszAmmo1; int iMaxAmmo1; const char *pszAmmo2; int iMaxAmmo2; const char *pszName; int iMaxClip, iId, iFlags, iWeight; } ItemInfo;
GLOBAL(ItemInfo, g_ItemInfoArray[32]);   /* 527D40 */
GLOBAL(skilldata_t, gSkillData);         /* 542A00 */
GLOBAL(CBotManager *, TheBots);          /* 552A8C */
/* game.cpp: the server's console variables (37D470-37D78F) */
GLOBAL(cvar_c2_t, cv_mp_timeleft);
GLOBAL(cvar_c2_t, cv_mp_timelimit);
GLOBAL(cvar_c2_t, cv_mp_friendlyfire);
GLOBAL(cvar_c2_t, cv_mp_flashlight);
GLOBAL(cvar_c2_t, cv_decalfrequency);
GLOBAL(cvar_c2_t, cv_mp_allowmonsters);
GLOBAL(cvar_c2_t, cv_mp_roundtime);
GLOBAL(cvar_c2_t, cv_mp_buytime);
GLOBAL(cvar_c2_t, cv_mp_freezetime);
GLOBAL(cvar_c2_t, cv_mp_c4timer);
GLOBAL(cvar_c2_t, cv_mp_ghostfrequency);
GLOBAL(cvar_c2_t, cv_mp_autokick);
GLOBAL(cvar_c2_t, cv_sv_restartround);
GLOBAL(cvar_c2_t, cv_sv_restart);
GLOBAL(cvar_c2_t, cv_mp_limitteams);
GLOBAL(cvar_c2_t, cv_mp_autoteambalance);
GLOBAL(cvar_c2_t, cv_mp_tkpunish);
GLOBAL(cvar_c2_t, cv_mp_hostagepenalty);
GLOBAL(cvar_c2_t, cv_mp_mirrordamage);
GLOBAL(cvar_c2_t, cv_mp_logmessages);
GLOBAL(cvar_c2_t, cv_mp_forcecamera);
GLOBAL(cvar_c2_t, cv_mp_forcechasecam);
GLOBAL(cvar_c2_t, cv_mp_mapvoteratio);
GLOBAL(cvar_c2_t, cv_mp_logdetail);
GLOBAL(cvar_c2_t, cv_mp_startmoney);
GLOBAL(cvar_c2_t, cv_mp_bombsexplode);
GLOBAL(cvar_c2_t, cv_mp_numberofbombers);
GLOBAL(cvar_c2_t, cv_mp_autobalance);
GLOBAL(cvar_c2_t, cv_mp_bombmagnitude);
GLOBAL(cvar_c2_t, cv_mp_maxplayerweapons);
GLOBAL(cvar_c2_t, cv_mp_maxteamweapons);
GLOBAL(cvar_c2_t, cv_mp_maxrounds);
GLOBAL(cvar_c2_t, cv_mp_winlimit);
GLOBAL(cvar_c2_t, cv_mp_fadetoblack);
GLOBAL(cvar_c2_t, cv_mp_playerid);
GLOBAL(cvar_c2_t, cv_allow_spectators);
GLOBAL(cvar_c2_t, cv_mp_chattime);
GLOBAL(cvar_c2_t, cv_mp_kickpercent);
GLOBAL(cvar_c2_t, cv_mp_match_option_preset);
GLOBAL(cvar_c2_t, cv_sv_aimassistfalloff);
GLOBAL(int, g_fGameOver);                /* 5425D4 */
GLOBAL(unsigned char, g_bKilledByTeamChange);   /* 552A9C: set while a player that changes teams dies; the round then ends without a delay */
GLOBAL(char, g_NetGame);                 /* 554208: the Xbox session object */
enum { UNASSIGNED, TERRORIST, CT, SPECTATOR };
enum { WINSTATUS_NONE, WINSTATUS_CTS, WINSTATUS_TERRORISTS, WINSTATUS_DRAW };
enum { MODEL_UNASSIGNED, MODEL_URBAN, MODEL_TERROR, MODEL_LEET, MODEL_ARCTIC, MODEL_GSG9, MODEL_GIGN, MODEL_SAS, MODEL_GUERILLA, MODEL_VIP };
enum { Menu_OFF, Menu_ChooseTeam, Menu_IGChooseTeam, Menu_ChooseAppearance, Menu_Buy, Menu_BuyPistol, Menu_BuyRifle, Menu_BuyMachineGun, Menu_BuyShotgun,
    Menu_BuySubMachineGun, Menu_BuyItem, Menu_Radio1, Menu_Radio2, Menu_Radio3 };
enum { HUD_PRINTNOTIFY = 1, HUD_PRINTCONSOLE, HUD_PRINTTALK, HUD_PRINTCENTER };
enum { DHF_ROUND_STARTED = 1 << 1, DHF_BOMB_RETRIEVED = 1 << 12 };
#define DORMANT_ONLY ((int)0x80000000)   /* pev->flags of a client slot that is not in use */
/* how a round ended (EndRoundMessage) */
enum { ROUND_TARGET_BOMB = 1, ROUND_VIP_ESCAPED, ROUND_VIP_ASSASSINATED, ROUND_TERRORISTS_ESCAPED, ROUND_CTS_PREVENT_ESCAPE, ROUND_ESCAPING_TERRORISTS_NEUTRALIZED,
    ROUND_BOMB_DEFUSED, ROUND_CTS_WIN, ROUND_TERRORISTS_WIN, ROUND_END_DRAW, ROUND_ALL_HOSTAGES_RESCUED, ROUND_TARGET_SAVED, ROUND_HOSTAGE_NOT_RESCUED,
    ROUND_TERRORISTS_NOT_ESCAPED, ROUND_VIP_NOT_ESCAPED, ROUND_GAME_COMMENCE };
char *strstr(const char *, const char *);
enum { EVENT_TERRORISTS_WIN = 27, EVENT_CTS_WIN = 28, EVENT_ROUND_DRAW = 29, EVENT_START_RADIO_1 = 30, EVENT_START_RADIO_2 = 37, EVENT_START_RADIO_3 = 44 };
enum { GIB_NORMAL, GIB_NEVER, GIB_ALWAYS };
GLOBAL(cvar_c2_t, cv_bot_auto_vacate);   /* 37C0A8 */   /* CBotManager::OnEvent */
/* money for the winners and losers of a round */
enum { REWARD_TARGET_BOMB = 3500, REWARD_VIP_ESCAPED = 3500, REWARD_VIP_ASSASSINATED = 3250, REWARD_TERRORISTS_ESCAPED = 3150, REWARD_CTS_PREVENT_ESCAPE = 3500,
    REWARD_ESCAPING_TERRORISTS_NEUTRALIZED = 3250, REWARD_BOMB_DEFUSED = 3250, REWARD_BOMB_EXPLODED_ELIMINATION = 3250, REWARD_ELIMINATION = 3000,
    REWARD_ALL_HOSTAGES_RESCUED = 2500, REWARD_LOSER_BONUS_DEFAULT = 1400, REWARD_LOSER_BONUS_MIN = 1500, REWARD_LOSER_BONUS_MAX = 3000, REWARD_LOSER_BONUS_ADD = 500,
    REWARD_RESCUED_HOSTAGE = 750, REWARD_HOSTAGE_ALIVE = 150 };
/* pl->m_iJoiningState */
enum { JOINED, SHOWLTEXT, READINGLTEXT, SHOWTEAMSELECT, PICKINGTEAM, GETINTOGAME };
enum { DHF_FRIEND_KILLED = 1 << 10, DHF_ENEMY_KILLED = 1 << 11, DHF_NIGHTVISION = 1 << 20 };
enum { PFLAG_OBSERVER = 1 << 5 };
enum { PFLAG_ONTRAIN = 1 << 1, TRAIN_NEW_OFF = 0xC0 };
enum { ITEM_FLAG_LIMITINWORLD = 8, WPNSTATE_SHIELD_DRAWN = 1 << 5, SF_NORESPAWN = 1 << 30, WEAPON_SUIT = 31 };
/* the "client slots" loop of the game: FindEntityByClassname("player") until nothing, or the world, is found */
#define FOR_EACH_PLAYER_ENTITY(p) for (CBaseEntity *p = NULL; (p = UTIL_FindEntityByClassname(p, "player")) && !FNullEnt(ENT(p->pev)); )

/* gamerules.cpp */
BOOL CGameRules_CanHaveAmmo(CHalfLifeMultiplay *self, CBasePlayer *pPlayer, const char *pszAmmoName, int iMaxCarry);
edict_t *CGameRules_GetPlayerSpawnSpot(CHalfLifeMultiplay *self, CBasePlayer *pPlayer);
BOOL CGameRules_CanHavePlayerItem(CHalfLifeMultiplay *self, CBasePlayer *pPlayer, CBasePlayerItem *pWeapon);
void CGameRules_RefreshSkillData(CHalfLifeMultiplay *self);
CHalfLifeMultiplay *InstallGameRules(void);
float GetRoundTimeLeft(void);
CHalfLifeMultiplay *CHalfLifeTraining_CHalfLifeTraining(CHalfLifeMultiplay *self);
/* multiplay_gamerules.cpp */
void Broadcast(const char *sentence);
const char *GetTeam(int team);
void EndRoundMessage(const char *sentence, int event);
void CHalfLifeMultiplay_ReadMultiplayCvars(CHalfLifeMultiplay *self);
CHalfLifeMultiplay *CHalfLifeMultiplay_CHalfLifeMultiplay(CHalfLifeMultiplay *self);
void CHalfLifeMultiplay_RefreshSkillData(CHalfLifeMultiplay *self);
void CHalfLifeMultiplay_UpdateAutoBalance(CHalfLifeMultiplay *self, int losingTeam);
void CHalfLifeMultiplay_UpdateTeamScores(CHalfLifeMultiplay *self);
void TerminateRound(int iWinStatus, float tmDelay);
void CHalfLifeMultiplay_SwapAllPlayers(CHalfLifeMultiplay *self);
void CHalfLifeMultiplay_BalanceTeams(CHalfLifeMultiplay *self);
BOOL IsThereABomber(void);
BOOL IsThereABomb(void);
BOOL CHalfLifeMultiplay_TeamFull(CHalfLifeMultiplay *self, int team_id);
BOOL CHalfLifeMultiplay_TeamStacked(CHalfLifeMultiplay *self, int newTeam_id, int curTeam_id);
void CHalfLifeMultiplay_StackVIPQueue(CHalfLifeMultiplay *self);
byte CHalfLifeMultiplay_IsVIPQueueEmpty(CHalfLifeMultiplay *self);
byte CHalfLifeMultiplay_AddToVIPQueue(CHalfLifeMultiplay *self, CBasePlayer *toAdd);
void CHalfLifeMultiplay_ResetCurrentVIP(CHalfLifeMultiplay *self);
void CHalfLifeMultiplay_PickNextVIP(CHalfLifeMultiplay *self);
void CHalfLifeMultiplay_DisplayMaps(CHalfLifeMultiplay *self, CBasePlayer *player, int iVote);
void CHalfLifeMultiplay_ProcessMapVote(CHalfLifeMultiplay *self, CBasePlayer *player, int iVote);
void CHalfLifeMultiplay_SendMOTDToClient(edict_t *client);
int GetMapCount(void);
enum { ARMOR_NONE, ARMOR_KEVLAR, ARMOR_VESTHELM };
enum { WEAPON_P228 = 1, WEAPON_SCOUT = 3, WEAPON_HEGRENADE, WEAPON_XM1014, WEAPON_C4, WEAPON_MAC10, WEAPON_AUG, WEAPON_SMOKEGRENADE, WEAPON_ELITE, WEAPON_FIVESEVEN, WEAPON_UMP45,
    WEAPON_SG550, WEAPON_GALIL, WEAPON_FAMAS, WEAPON_USP, WEAPON_GLOCK18, WEAPON_AWP, WEAPON_MP5N, WEAPON_M249, WEAPON_M3, WEAPON_M4A1, WEAPON_TMP, WEAPON_G3SG1, WEAPON_FLASHBANG,
    WEAPON_DEAGLE, WEAPON_SG552, WEAPON_AK47, WEAPON_KNIFE, WEAPON_P90 };
enum { PRIMARY_WEAPON_SLOT = 1, PISTOL_SLOT, KNIFE_SLOT, GRENADE_SLOT, C4_SLOT };
enum { SIGNAL_BUY = 1 << 0, SIGNAL_BOMB = 1 << 1, SIGNAL_RESCUE = 1 << 2, SIGNAL_ESCAPE = 1 << 3, SIGNAL_VIPSAFETY = 1 << 4 };
/* results of the rules' questions */
enum { GR_NONE, GR_WEAPON_RESPAWN_YES, GR_WEAPON_RESPAWN_NO, GR_AMMO_RESPAWN_YES, GR_AMMO_RESPAWN_NO, GR_ITEM_RESPAWN_YES, GR_ITEM_RESPAWN_NO,
    GR_PLR_DROP_GUN_ALL, GR_PLR_DROP_GUN_ACTIVE, GR_PLR_DROP_GUN_NO, GR_PLR_DROP_AMMO_ALL, GR_PLR_DROP_AMMO_ACTIVE, GR_PLR_DROP_AMMO_NO };
enum { GR_NOTTEAMMATE, GR_TEAMMATE, GR_ENEMY, GR_ALLY, GR_NEUTRAL };
/* player.cpp and others */
edict_t *EntSelectSpawnPoint(CBasePlayer *pPlayer);
CBasePlayer *GetClassPtr_CBasePlayer(entvars_t *pev);
int CBasePlayer_GetAmmoIndex(const char *psz);
BOOL CBasePlayer_HasPlayerItem(CBasePlayer *self, CBasePlayerItem *pCheckItem);
void CBasePlayer_GiveNamedItem(CBasePlayer *self, const char *pszName);
void CBasePlayer_SetBombIcon(CBasePlayer *self, BOOL bFlash);
void CBasePlayer_SwitchTeam(CBasePlayer *self);
void CBasePlayer_AddAccount(CBasePlayer *self, int amount, int bTrackChange);
void CBasePlayer_DropPlayerItem(CBasePlayer *self, const char *pszItemName, int x);
void CBasePlayer_RoundRespawn(CBasePlayer *self);
void CBasePlayer_Reset(CBasePlayer *self);
void CBasePlayer_MakeVIP(CBasePlayer *self);
void CBasePlayer_SyncRoundTimer(CBasePlayer *self, int x);
void CBasePlayer_Radio(CBasePlayer *self, const char *msg_id, const char *msg_verbose, int floodCheck);
void CBasePlayer_GiveDefaultItems(CBasePlayer *self);
void CBasePlayer_RemoveAllItems(CBasePlayer *self, BOOL removeSuit);
void CBasePlayer_SetPlayerModel(CBasePlayer *self);
void CBasePlayer_SetPrefsFromUserinfo(CBasePlayer *self, const char *infobuffer);
void CBasePlayer_SetScoreboardAttributes(CBasePlayer *self, CBasePlayer *destination);
void CBasePlayer_Observer_SetMode(CBasePlayer *self, int iMode);
BOOL CBasePlayer_SwitchWeapon(CBasePlayer *self, CBasePlayerItem *pWeapon);
int UTIL_HumansInGame(int ignoreSpectators);
/* subs.cpp */
void FireTargets(const char *targetName, void *pActivator, void *pCaller, int useType, float value);
void CBaseEntity_SUB_Remove(void *self);
void CHintMessageQueue_Update(CHintMessageQueue *self, CBaseEntity *client);
int CBaseDelay_Save(CBaseDelay *self, CSave *save);
int CBaseDelay_Restore(CBaseDelay *self, CRestore *restore);
void CBaseDelay_KeyValue(CBaseDelay *self, KeyValueData *pkvd);
void CBaseEntity_SUB_UseTargets(CBaseEntity *self, CBaseEntity *pActivator, int useType, float value);
void CBaseDelay_SUB_UseTargets(CBaseDelay *self, CBaseEntity *pActivator, int useType, float value);
void CBaseDelay_DelayThink(CBaseDelay *self);
CBaseDelay *GetClassPtr_CBaseDelay(entvars_t *pev);
void SetMovedir(entvars_t *pev);
int CBaseToggle_Save(CBaseToggle *self, CSave *save);
int CBaseToggle_Restore(CBaseToggle *self, CRestore *restore);
void CBaseToggle_KeyValue(CBaseToggle *self, KeyValueData *pkvd);
void CBaseToggle_LinearMove(CBaseToggle *self, float destx, float desty, float destz, float flSpeed);
void CBaseToggle_LinearMoveDone(CBaseToggle *self);
void CBaseToggle_AngularMove(CBaseToggle *self, float destx, float desty, float destz, float flSpeed);
void CBaseToggle_AngularMoveDone(CBaseToggle *self);
void CBaseToggle_AxisDir(entvars_t *pev);
/* combat.cpp */
void CGib_LimitVelocity(CGib *self);
void CGib_SpawnHeadGib(entvars_t *pevVictim);
void CGib_SpawnRandomGibs(entvars_t *pevVictim, int cGibs, int human);
void CGib_WaitTillLand(CGib *self);
void CGib_BounceGibTouch(CGib *self, CBaseEntity *pOther);
void CGib_Spawn(CGib *self, const char *szGibModel);
void CBaseEntity_SUB_StartFadeOut(void *self);
void CBaseEntity_SUB_FadeOut(CBaseEntity *self);
void CBaseMonster_CallGibMonster(CBaseMonster *self);
int CBaseMonster_DeadTakeDamage(CBaseMonster *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType);
void RadiusFlash(float srcx, float srcy, float srcz, entvars_t *pevInflictor, float flDamage);
void RadiusDamage(float srcx, float srcy, float srcz, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, float flRadius, int iClassIgnore, int bitsDamageType);
void RadiusDamage2(float srcx, float srcy, float srcz, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, float flRadius, int iClassIgnore, int bitsDamageType);
void CBaseMonster_RadiusDamage(CBaseMonster *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int iClassIgnore, int bitsDamageType);
int CBaseMonster_FInViewCone(CBaseMonster *self, const float *pOrigin);
int CBaseEntity_FVisible(CBaseEntity *self, CBaseEntity *pEntity);
int CBaseEntity_FVisibleVec(CBaseEntity *self, const float *vecOrigin);
float *GetShotDirection(CBaseEntity *pShooter, float *result, float *vecSpread, float dirx, float diry, float dirz, float flSpread);
void FireBullets(int cShots, CBaseEntity *pShooter, bulletinfo_t *info);
/* explode.cpp */
CBaseEntity *GetClassPtr_CShower(entvars_t *pev);
CEnvExplosion *GetClassPtr_CEnvExplosion(entvars_t *pev);
void CEnvExplosion_Smoke(CEnvExplosion *self);
void ExplosionCreate(const float *center, const float *angles, edict_t *pOwner, int magnitude, BOOL doDamage, float flScale);
/* training_gamerules.cpp */
CBaseGrenCatch *GetClassPtr_CBaseGrenCatch(entvars_t *pev);
CFuncWeaponCheck *GetClassPtr_CFuncWeaponCheck(entvars_t *pev);
/* world.cpp */
CBaseEntity *GetClassPtr_CDecal(entvars_t *pev);
CBaseEntity *GetClassPtr_CCorpse(entvars_t *pev);
CBaseEntity *GetClassPtr_CWorld(entvars_t *pev);
void CDecal_StaticDecal(CBaseEntity *self);
void CDecal_TriggerDecal(CBaseEntity *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value);
int GetForceCamera(void);
/* career_tasks.cpp */
void CCareerTaskManager_HandleEvent(void *self, int event);
void GameEvents_OnCTsWin(void);
/* client.cpp */
int CMD_ARGC_(void);
const char *CMD_ARGV_(int i);
void TeamChangeUpdate(CBasePlayer *player, int iTeamId);
void BlinkAccount(CBasePlayer *player, int numBlinks);
void respawn(entvars_t *pev, BOOL fCopyCorpse);
void ClientKill(edict_t *pEntity);
void ShowMenu(CBasePlayer *pPlayer, int bitsValidSlots, int nDisplayTime, BOOL fNeedMore, const char *pszText);
void ShowVGUIMenu(CBasePlayer *pPlayer, int bitsValidSlots, int menuType, const char *oldMenu);
void ListPlayers(CBasePlayer *current);
int CountTeamPlayers(int iTeam, int bHumansOnly);
void ProcessKickVote(CBasePlayer *pVotingPlayer, CBasePlayer *pKickPlayer);
int SelectDefaultTeam(void);
void CheckStartMoney(void);
void Host_Say(edict_t *pEntity, BOOL teamonly);
void DropSecondary(CBasePlayer *pPlayer);
void DropPrimary(CBasePlayer *pPlayer);
byte CanBuyMoreWeapons(CBasePlayer *pPlayer);
void BuyPistol(CBasePlayer *pPlayer, int iSlot);
void BuyShotgun(CBasePlayer *pPlayer, int iSlot);
void BuySubMachineGun(CBasePlayer *pPlayer, int iSlot);
void BuyRifle(CBasePlayer *pPlayer, int iSlot);
void BuyMachineGun(CBasePlayer *pPlayer, int iSlot);
void BuyItem(CBasePlayer *pPlayer, int iSlot);
void HandleMenu_ChooseAppearance(CBasePlayer *pPlayer, int slot);
BOOL HandleMenu_ChooseTeam(CBasePlayer *pPlayer, int slot);
void Radio1(CBasePlayer *pPlayer, int slot);
void Radio2(CBasePlayer *pPlayer, int slot);
void Radio3(CBasePlayer *pPlayer, int slot);
BOOL HandleRadioAliasCommands(CBasePlayer *pPlayer, const char *pszCommand);
byte BuyGunAmmo(CBasePlayer *pPlayer, CBasePlayerWeapon *weapon, int bBlinkMoney);
byte BuyAmmo(CBasePlayer *pPlayer, int nSlot, int bBlinkMoney);
CBaseEntity *EntityFromUserID(int userID);
int CountPlayersInServer(void);
void Xbox_LoadMap(const char *map);
BOOL Xbox_IsSinglePlayer(void);
BOOL Xbox_IsTraining(void);
void EMIT_SOUND(edict_t *entity, int channel, const char *sample, float volume, float attenuation);
void CBasePlayer_ForceClientDllUpdate(CBasePlayer *self);
void MenuPrint(CBasePlayer *self, const char *text);
void CBasePlayer_SelectItem(CBasePlayer *self, const char *pstr);
void CBasePlayer_SelectLastItem(CBasePlayer *self);
void CBasePlayer_Observer_FindNextPlayer(CBasePlayer *self, int bReverse);
void CopyToBodyQue(entvars_t *pev);
byte CBasePlayer_CanPlayerBuy(CBasePlayer *self, int display);
byte CBasePlayer_HasShieldFn(CBasePlayer *self);
byte CBasePlayer_CanBuyMoreWeapons(CBasePlayer *self);
void CBasePlayer_CountWeaponPurchase(CBasePlayer *self);
int CBasePlayer_AmmoInventory(CBasePlayer *self, int iAmmoIndex);
void CBasePlayer_StartObserver(CBasePlayer *self, float posx, float posy, float posz, float angx, float angy, float angz);
void SET_MODEL_(edict_t *ed, const char *name);
byte UTIL_KickBotFromTeam(int team);
byte CVoiceGameMgr_PlayerHasBlockedPlayer(CVoiceGameMgr *self, CBasePlayer *pReceiver, CBasePlayer *pSender);
void GameSession_PlayerSpawned(void *self, int userId);
void EMIT_SOUND_DYN(const char *sample, edict_t *entity, int channel, float volume, float attenuation, int flags, int pitch);
/* soundent.cpp */
void CSoundEnt_Spawn(CSoundEnt *self);
void CSoundEnt_Think(CSoundEnt *self);
void CSoundEnt_FreeSound(int iSound, int iPrevious);
int CSoundEnt_IAllocSound(CSoundEnt *self);
void CSoundEnt_InsertSound(int iType, const float *vecOrigin, int iVolume, float flDuration);
void CSoundEnt_Initialize(CSoundEnt *self);
CSound *CSoundEnt_SoundPointerForIndex(int iIndex);
/* sound.cpp */
void CAmbientGeneric_RampThink(CAmbientGeneric *self);
void CAmbientGeneric_InitModulationParms(CAmbientGeneric *self);
void CAmbientGeneric_ToggleUse(CAmbientGeneric *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value);
void CSpeaker_SpeakerThink(CSpeaker *self);
void CSpeaker_ToggleUse(CSpeaker *self, CBaseEntity *pActivator, CBaseEntity *pCaller, int useType, float value);
void USENTENCEG_InitLRU(unsigned char *plru, int count);
int USENTENCEG_PickSequential(int isentenceg, char *szfound, int ipick, BOOL freset);
int USENTENCEG_Pick(int isentenceg, char *szfound);
int SENTENCEG_GetIndex(const char *szgroupname);
int SENTENCEG_PlayRndI(edict_t *entity, int isentenceg, float volume, float attenuation, int flags, int pitch);
int SENTENCEG_PlayRndSz(edict_t *entity, const char *szgroupname, float volume, float attenuation, int flags, int pitch);
int SENTENCEG_PlaySequentialSz(edict_t *entity, const char *szgroupname, float volume, float attenuation, int flags, int pitch, int ipick, BOOL freset);
void SENTENCEG_Init(void);
void EMIT_SOUND_SUIT(edict_t *entity, const char *sample);
void EMIT_GROUPID_SUIT(edict_t *entity, int isentenceg);
char *memfgets_dll(byte *pMemFile, int fileSize, int *filePos, char *pBuffer, int bufferSize);
void TEXTURETYPE_Init(void);
float TEXTURETYPE_PlaySound(TraceResult *ptr, float srcx, float srcy, float srcz, float endx, float endy, float endz, int iBulletType);
enum { CHAN_AUTO, CHAN_WEAPON, CHAN_VOICE, CHAN_ITEM, CHAN_BODY, CHAN_STREAM, CHAN_STATIC };
/* queues a hint for the player's screen (at most 8) */
static inline void HintMessage(CBasePlayer *player, const char *message, BOOL bIfAlive)
{
    if ((bIfAlive && !V_CBaseEntity_IsAlive(player)) || !player->m_bShowHints || player->m_iHintCount >= 8) return;
    player->m_pszHints[player->m_iHintTail] = message;
    player->m_iHintTail = (player->m_iHintTail + 1) % 8;
    player->m_iHintCount++;
}
/* Xbox session */
void NetGame_SendMapVote(void *self, int iVote, int iOldVote);
void GameSession_SendPlayerState(void *self, int userId, int team, int deadflag);
void GameSession_SetPlayer(void *self, int userId, CBasePlayer *player);
void CWeaponBox_Kill(CBaseEntity *self);
#endif
