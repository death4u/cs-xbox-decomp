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
#endif
