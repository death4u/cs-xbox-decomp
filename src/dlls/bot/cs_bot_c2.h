#ifndef CS_BOT_C2_H
#define CS_BOT_C2_H
/* cs_bot_c2.h: CCSBot, the Counter-Strike bot (ReGameDLL cs_bot.h) */
#include "bot_c2.h"
enum { NO_ZOOM, LOW_ZOOM, HIGH_ZOOM };
enum { PRIORITY_LOW, PRIORITY_MEDIUM, PRIORITY_HIGH, PRIORITY_UNINTERRUPTABLE };
enum { NOT_LOOKING_AT_SPOT, LOOK_TOWARDS_SPOT, LOOK_AT_SPOT };

bool CBot_IsActiveWeaponReloading(CBot *self);
bool CBot_IsPlayerFacingMe(void *self, CBasePlayer *pOther);
bool CBot_IsPlayerLookingAtMe(void *self, CBasePlayer *pOther);
float CCSBot_GetSurpriseDelay(CCSBot *self);
void CCSBot_SetTask(CCSBot *self, int task, void *pEntity);
bool CCSBot_IsNoiseHeard(CCSBot *self);
CBasePlayer *CCSBot_GetEnemy(CCSBot *self);
bool CCSBot_IsLookingAtSpot(CCSBot *self, int pri);
bool CCSBot_IsViewMoving(CCSBot *self, float angleVelThreshold);
bool CCSBot_IsEnemyPartVisible(CCSBot *self, byte part);
int CCSBot_GetZoomLevel(CCSBot *self);
float CCSBot_GetFeetZ(CCSBot *self);
bool CCSBot_IsAwareOfEnemyDeath(CCSBot *self);
bool CCSBot_IsNotMoving(CCSBot *self);
float *CCSBot_GetEyePosition(CCSBot *self);

typedef enum {
    EVENT_INVALID, EVENT_WEAPON_FIRED, EVENT_WEAPON_RELOADED, EVENT_HE_GRENADE_EXPLODED, EVENT_FLASHBANG_GRENADE_EXPLODED,
    EVENT_SMOKE_GRENADE_EXPLODED, EVENT_GRENADE_BOUNCED, EVENT_PLAYER_FOOTSTEP, EVENT_PLAYER_JUMPED, EVENT_PLAYER_DIED,
    EVENT_PLAYER_LANDED_FROM_HEIGHT, EVENT_DOOR, EVENT_BREAK_GLASS, EVENT_BREAK_WOOD, EVENT_BREAK_METAL,
    EVENT_BREAK_FLESH, EVENT_BREAK_CONCRETE, EVENT_BOMB_PLANTED, EVENT_BOMB_DROPPED, EVENT_BOMB_PICKED_UP,
    EVENT_BOMB_BEEP, EVENT_BOMB_DEFUSING, EVENT_BOMB_DEFUSE_ABORTED, EVENT_BOMB_DEFUSED, EVENT_BOMB_EXPLODED,
    EVENT_HOSTAGE_USED, EVENT_HOSTAGE_RESCUED, EVENT_TERRORISTS_WIN, EVENT_CTS_WIN, EVENT_ROUND_DRAW,
    EVENT_START_RADIO_1, EVENT_RADIO_COVER_ME, EVENT_RADIO_YOU_TAKE_THE_POINT, EVENT_RADIO_HOLD_THIS_POSITION, EVENT_RADIO_REGROUP_TEAM,
    EVENT_RADIO_FOLLOW_ME, EVENT_RADIO_TAKING_FIRE, EVENT_START_RADIO_2, EVENT_RADIO_GO_GO_GO, EVENT_RADIO_TEAM_FALL_BACK,
    EVENT_RADIO_STICK_TOGETHER_TEAM, EVENT_RADIO_GET_IN_POSITION_AND_WAIT, EVENT_RADIO_STORM_THE_FRONT, EVENT_RADIO_REPORT_IN_TEAM, EVENT_START_RADIO_3,
    EVENT_RADIO_AFFIRMATIVE, EVENT_RADIO_ENEMY_SPOTTED, EVENT_RADIO_NEED_BACKUP, EVENT_RADIO_SECTOR_CLEAR, EVENT_RADIO_IN_POSITION,
    EVENT_RADIO_REPORTING_IN, EVENT_RADIO_GET_OUT_OF_THERE, EVENT_RADIO_NEGATIVE, EVENT_RADIO_ENEMY_DOWN, EVENT_END_RADIO
} GameEventType;
enum { SCENARIO_DEATHMATCH, SCENARIO_DEFUSE_BOMB, SCENARIO_RESCUE_HOSTAGES, SCENARIO_ESCORT_VIP, SCENARIO_ESCAPE };
enum { SEEK_AND_DESTROY, PLANT_BOMB, FIND_TICKING_BOMB, DEFUSE_BOMB, GUARD_TICKING_BOMB, GUARD_BOMB_DEFUSER, GUARD_LOOSE_BOMB, GUARD_BOMB_ZONE, ESCAPE_FROM_BOMB, HOLD_POSITION, FOLLOW, VIP_ESCAPE,
       GUARD_VIP_ESCAPE_ZONE, COLLECT_HOSTAGES, RESCUE_HOSTAGES, GUARD_HOSTAGES, GUARD_HOSTAGE_RESCUE_ZONE, MOVE_TO_LAST_KNOWN_ENEMY_POSITION, MOVE_TO_SNIPER_SPOT, SNIPING };
enum { ENGAGE_AND_INVESTIGATE, OPPORTUNITY_FIRE, SELF_DEFENSE, IGNORE_ENEMIES };
enum { FASTEST_ROUTE, SAFEST_ROUTE };
enum { FORWARD, RIGHT, BACKWARD, LEFT };                /* NavRelativeDirType */
enum { CHEST = 1, HEAD = 2, LEFT_SIDE = 4, RIGHT_SIDE = 8, FEET = 0x10 };
enum { WEAPON_SLOT_PRIMARY = 1, WEAPON_SLOT_PISTOL, WEAPON_SLOT_KNIFE, WEAPON_SLOT_GRENADE };
enum { APPROACH_ASCENDING_LADDER, APPROACH_DESCENDING_LADDER, FACE_ASCENDING_LADDER, FACE_DESCENDING_LADDER, MOUNT_ASCENDING_LADDER, MOUNT_DESCENDING_LADDER, ASCEND_LADDER, DESCEND_LADDER,
       DISMOUNT_ASCENDING_LADDER, DISMOUNT_DESCENDING_LADDER, MOVE_TO_DESTINATION };
#define FL_DUCKING 0x4000
#define StepHeight 18.0f
#define JumpHeight 41.8f
enum { NAV_CROUCH = 1, NAV_JUMP = 2, NAV_PRECISE = 4, NAV_NO_JUMP = 8 };
enum { MAX_ENEMY_QUEUE = 20, MAX_VEL_SAMPLES = 5 };
#define GO_LADDER_UP 4

GLOBAL(CCSBotManager *, TheBots);                 /* 552A8C */
GLOBAL(const char *, g_radioEventNames[64]);      /* 37F888: names of the GameEventTypes */
typedef struct { float m_cellSize; void *m_grid; int m_gridSizeX, m_gridSizeY; float m_minX, m_minY; int m_areaCount; CNavArea *m_hashTable[256]; } CNavAreaGrid;
GLOBAL(CNavAreaGrid, TheNavAreaGrid);             /* 3A0698 */

/* --- other modules */
void EMIT_SOUND_DYN(const char *sample, edict_t *entity, int channel, float volume, float attenuation, int flags, int pitch);
bool CBotManager_IsLineBlockedBySmoke(void *self, const float *from, const float *to);
CBaseEntity *CCSBotManager_GetLooseBomb(CCSBotManager *self);
void CBasePlayer_SelectItem(void *self, const char *name);
CBaseEntity *GetClassPtr_CBaseEntity(entvars_t *pev);
int FStrEq_(const char *a, const char *b);

/* --- navigation mesh */
void CrossProduct(const float *a, const float *b, float *out);
void AddDirectionVector(float *v, int dir, float amount);
void DirectionToVector2D(int dir, float *v);
bool CNavArea_IsOverlapping(CNavArea *self, const float *pos);
float CNavArea_GetZ(CNavArea *self, const float *pos);
void CNavArea_GetClosestPointOnArea(CNavArea *self, const float *pos, float *close);
void IncreaseDangerNearby(int teamID, float amount, CNavArea *startArea, const float *pos, float maxRadius);
bool GetSimpleGroundHeight(const float *pos, float *height, float *normal);
bool GetGroundHeight(const float *pos, float *height, float *normal);
void CNavArea_ComputePortal(CNavArea *self, CNavArea *to, int dir, float *center, float *halfWidth);
typedef struct { CCSBot *me; int route; } PathCost;                /* cost function of the bots' path finding */
float NavAreaTravelDistance(CNavArea *startArea, CNavArea *endArea, PathCost *costFunc);
typedef struct { CCSBot *me; float range; float *spot[256]; int count; } RetreatSpotFunctor;
bool RetreatSpotFunctor_Call(RetreatSpotFunctor *self, CNavArea *area);
CNavArea *CNavAreaGrid_GetNavArea(CNavAreaGrid *self, const float *pos, float beneathLimit);
CNavArea *CNavAreaGrid_GetNearestNavArea(CNavAreaGrid *self, const float *pos, bool anyZ);
typedef struct { bool (*func)(void *self, CNavArea *area); } SearchFunctor;
void SearchSurroundingAreas(CNavArea *startArea, const float *startPos, void *functor, float maxRange);
float *FindNearbyHidingSpot(CCSBot *me, const float *pos, CNavArea *startArea, float maxRange, bool isSniper, bool useNearest);
float *FindNearbyRetreatSpot(CCSBot *me, float maxRange);

float Vector_LengthSquared(const float *v);
float Vector_Length(const float *v);
int ENTINDEX_Entity(void *entity);
void ClientSide_TraceLine(const float *start, const float *end, TraceResult *tr);
GLOBAL(bool, m_isLearningMap);                    /* 552B10: CCSBotManager::m_isLearningMap */
GLOBAL(bool, m_isAnalysisRequested);              /* 552B11 */

/* --- cs_bot_manager.cpp */
void CCSBotManager_DetermineMapScenario(CCSBotManager *self);
BotZone *CCSBotManager_GetRandomZone(CCSBotManager *self);
bool CCSBotManager_AllowFriendlyFireDamage(void);

/* --- cs_bot_statemachine.cpp */
void CCSBot_SetState(CCSBot *self, void *state);
void CCSBot_Idle(CCSBot *self);
void CCSBot_EscapeFromBomb(CCSBot *self);
void CCSBot_Follow(CCSBot *self, void *player);
void CCSBot_UseEntity(CCSBot *self, void *entity);
void CCSBot_HideNearArea(CCSBot *self, CNavArea *searchFromArea, float duration, float hideRange, bool holdPosition);
void CCSBot_HideAtSpot(CCSBot *self, const float *hidingSpot, float duration, bool holdPosition);
bool CCSBot_TryToRetreat(CCSBot *self);
void CCSBot_Attack(CCSBot *self, CBasePlayer *victim);
bool CCSBot_IsAtHidingSpot(CCSBot *self);
void CCSBot_MoveTo(CCSBot *self, const float *pos, int route);
bool CCSBot_GuardRandomZone(CCSBot *self, float range);
/* --- cs_bot_weapon.cpp */
void CCSBot_ReloadCheck(CCSBot *self);
bool CCSBot_IsFriendInLineOfFire(CCSBot *self);
float CCSBot_ComputeWeaponSightRange(CCSBot *self);
void CCSBot_SetAimOffset(CCSBot *self, float accuracy);
void CCSBot_UpdateAimOffset(CCSBot *self);
void CCSBot_FireWeaponAtEnemy(CCSBot *self);
bool CCSBot_AdjustZoom(CCSBot *self, float range);
bool IsSniperRifle(CBasePlayerItem *item);
bool CCSBot_IsUsingSniperRifle(CCSBot *self);
bool CCSBot_IsSniper(CCSBot *self);
bool CCSBot_IsSniping(CCSBot *self);
bool CCSBot_IsUsingMachinegun(CCSBot *self);
bool CCSBot_IsPrimaryWeaponEmpty(CCSBot *self);
bool CCSBot_IsPistolEmpty(CCSBot *self);
bool CCSBot_DoEquip(CCSBot *self, CBasePlayerWeapon *weapon);
void CCSBot_EquipBestWeapon(CCSBot *self);
void CCSBot_EquipPistol(CCSBot *self);
void CCSBot_EquipKnife(CCSBot *self);
bool CCSBot_EquipGrenade(CCSBot *self, bool noSmoke);
bool CCSBot_IsUsingKnife(CCSBot *self);
bool CCSBot_IsUsingPistol(CCSBot *self);
bool CCSBot_IsUsingGrenade(CCSBot *self);
void CCSBot_ThrowGrenade(CCSBot *self, const float *target);
/* --- cs_bot_vision.cpp */
void CCSBot_UpdateLookAt(CCSBot *self);
void CCSBot_SetLookAt(CCSBot *self, const char *desc, const float *pos, int pri, float duration, bool clearIfClose, float angleTolerance);
bool CCSBot_IsVisible(CCSBot *self, const float *pos, bool testFOV);
bool CCSBot_IsPlayerVisible(CCSBot *self, CBasePlayer *pPlayer, bool testFOV, unsigned char *visParts);
CBasePlayer *CCSBot_FindMostDangerousThreat(CCSBot *self);
CBasePlayer *CCSBot_GetRecognizedEnemy(CCSBot *self);
float StayOnLadderLine(CCSBot *self, const CNavLadder *ladder);
void CCSBot_UpdateLookAngles(CCSBot *self);
void CCSBot_UpdatePeripheralVision(CCSBot *self);
bool CCSBot_IsLookingAtPosition(CCSBot *self, const float *pos, float angleTolerance);
bool CCSBot_NoticeLooseBomb(CCSBot *self);
bool CCSBot_CanSeeLooseBomb(CCSBot *self);
bool CCSBot_CanSeePlantedBomb(CCSBot *self);
void CCSBot_SetHidingSpotCheckTimestamp(CCSBot *self, HidingSpot *spot);
int CCSBot_GetDisposition(CCSBot *self);
void CCSBot_Blind(CCSBot *self, float duration);
void CCSBot_UpdateLookAround(CCSBot *self);
bool CCSBot_UpdateLookAtNoise(CCSBot *self);
bool CCSBot_BendLineOfSight(CCSBot *self, const float *eye, const float *point, float *bend);
void CCSBot_ComputeApproachPoints(CCSBot *self);
void CCSBot_DrawApproachPoints(CCSBot *self);
bool CCSBot_FindApproachPointNearestPath(CCSBot *self, float *pos);
float CCSBot_GetHidingSpotCheckTimestamp(CCSBot *self, HidingSpot *spot);
/* --- cs_bot.cpp */
void CCSBot_BotTouch(CCSBot *self, void *pOther);
void CCSBot_ResetStuckMonitor(CCSBot *self);
void CCSBot_StuckCheck(CCSBot *self);
bool IsRadioCommand(int event);
void CCSBot_SetEnemy(CCSBot *self, void *pEnemy);
void CCSBot_Panic(CCSBot *self, CBasePlayer *pEnemy);
float *CCSBot_GetPlantedBombPosition(CCSBot *self);
void CCSBot_SendRadioMessage(CCSBot *self, int event);
bool CCSBot_IsSafe(CCSBot *self);
bool CCSBot_IsWellPastSafe(CCSBot *self);
void CCSBot_AdjustSafeTime(CCSBot *self);
int CCSBot_HasNotSeenEnemyForLongTime(CCSBot *self);
CBasePlayer *CCSBot_GetAttacker(CCSBot *self);
bool CCSBot_ShouldInvestigateNoise(CCSBot *self, float *retNoiseDist);
bool CCSBot_CanSeeNoisePosition(CCSBot *self);
bool CCSBot_CanHearNearbyEnemyGunfire(CCSBot *self, float range);
void CCSBot_RespondToRadioCommands(CCSBot *self);
void CCSBot_ResetValues(CCSBot *self);
void CCSBot_UpdateHostageEscortCount(CCSBot *self);
CHostage *CCSBot_GetClosestFreeHostage(CCSBot *self, bool mustBeVisible);
CHostage *GetRandomFreeHostage(void);
bool CCSBot_IsHurrying(CCSBot *self);
CBasePlayer *CCSBot_GetImportantEnemy(CCSBot *self, bool checkVisibility);
/* --- cs_bot_nav.cpp, cs_bot_pathfind.cpp */
bool CCSBot_StayOnNavMesh(CCSBot *self);
bool CCSBot_DiscontinuityJump(CCSBot *self, float ground, bool onlyJumpDown, bool mustJump);
bool CCSBot_GetSimpleGroundHeightWithFloor(CCSBot *self, const float *pos, float *height, float *normal);
void CCSBot_MoveTowardsPosition(CCSBot *self, const float *pos);
void CCSBot_StrafeAwayFromPosition(CCSBot *self, const float *pos);
void CCSBot_Wiggle(CCSBot *self);
bool CCSBot_ComputePath(CCSBot *self, CNavArea *goalArea, const float *goal, int route);

static inline CBasePlayerWeapon *ActiveWeapon(CCSBot *self) { return self->m_pActiveItem; }
static inline int ActiveWeaponIs(CCSBot *self, int id) { return self->m_pActiveItem && ((CBasePlayerWeapon *)self->m_pActiveItem)->m_iId == id; }
static inline void DestroyPath(CCSBot *self) { self->m_pathLength = 0; self->m_pathLadder = NULL; }
static inline bool IsSurprised(CCSBot *self) { return gpGlobals->time - self->m_surpriseTimestamp < 5.0f; }
enum { MORALE_TERRIBLE = -3, MORALE_POSITIVE = 1, MORALE_EXCELLENT = 3 };
enum { HOSTAGE_FOLLOW = 0 };                      /* CHostage::m_State */
static inline xreal GetElapsedRoundTime(void) { return (xreal)gpGlobals->time - TheBots->m_roundStartTimestamp; }
static inline bool IsBlind(CCSBot *self) { return gpGlobals->time < self->m_blindTimestamp; }
#endif
