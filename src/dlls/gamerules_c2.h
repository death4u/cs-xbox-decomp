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
enum { UNASSIGNED, TERRORIST, CT, SPECTATOR };
enum { WINSTATUS_NONE, WINSTATUS_CTS, WINSTATUS_TERRORISTS, WINSTATUS_DRAW };
enum { MODEL_UNASSIGNED, MODEL_URBAN, MODEL_TERROR, MODEL_LEET, MODEL_ARCTIC, MODEL_GSG9, MODEL_GIGN, MODEL_SAS, MODEL_GUERILLA, MODEL_VIP };
enum { Menu_OFF, Menu_ChooseTeam, Menu_IGChooseTeam, Menu_ChooseAppearance, Menu_Buy };
enum { HUD_PRINTNOTIFY = 1, HUD_PRINTCONSOLE, HUD_PRINTTALK, HUD_PRINTCENTER };
enum { DHF_ROUND_STARTED = 1 << 1, DHF_BOMB_RETRIEVED = 1 << 12 };
#define DORMANT_ONLY ((int)0x80000000)   /* pev->flags of a client slot that is not in use */
/* how a round ended (EndRoundMessage) */
enum { ROUND_TARGET_BOMB = 1, ROUND_VIP_ESCAPED, ROUND_VIP_ASSASSINATED, ROUND_TERRORISTS_ESCAPED, ROUND_CTS_PREVENT_ESCAPE, ROUND_ESCAPING_TERRORISTS_NEUTRALIZED,
    ROUND_BOMB_DEFUSED, ROUND_CTS_WIN, ROUND_TERRORISTS_WIN, ROUND_END_DRAW, ROUND_ALL_HOSTAGES_RESCUED, ROUND_TARGET_SAVED, ROUND_HOSTAGE_NOT_RESCUED,
    ROUND_TERRORISTS_NOT_ESCAPED, ROUND_VIP_NOT_ESCAPED, ROUND_GAME_COMMENCE };
enum { EVENT_TERRORISTS_WIN = 27, EVENT_CTS_WIN = 28, EVENT_ROUND_DRAW = 29 };   /* CBotManager::OnEvent */
/* money for the winners and losers of a round */
enum { REWARD_TARGET_BOMB = 3500, REWARD_VIP_ESCAPED = 3500, REWARD_VIP_ASSASSINATED = 3250, REWARD_TERRORISTS_ESCAPED = 3150, REWARD_CTS_PREVENT_ESCAPE = 3500,
    REWARD_ESCAPING_TERRORISTS_NEUTRALIZED = 3250, REWARD_BOMB_DEFUSED = 3250, REWARD_BOMB_EXPLODED_ELIMINATION = 3250, REWARD_ELIMINATION = 3000,
    REWARD_ALL_HOSTAGES_RESCUED = 2500, REWARD_LOSER_BONUS_DEFAULT = 1400, REWARD_LOSER_BONUS_MIN = 1500, REWARD_LOSER_BONUS_MAX = 3000, REWARD_LOSER_BONUS_ADD = 500,
    REWARD_RESCUED_HOSTAGE = 750, REWARD_HOSTAGE_ALIVE = 150 };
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
int CHalfLifeMultiplay_IsVIPQueueEmpty(CHalfLifeMultiplay *self);
int CHalfLifeMultiplay_AddToVIPQueue(CHalfLifeMultiplay *self, CBasePlayer *toAdd);
void CHalfLifeMultiplay_ResetCurrentVIP(CHalfLifeMultiplay *self);
void CHalfLifeMultiplay_PickNextVIP(CHalfLifeMultiplay *self);
/* client.cpp */
int CountTeamPlayers(int iTeam, int bHumansOnly);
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
void CWeaponBox_Kill(CBaseEntity *self);
#endif
