#ifndef HOSTAGE_C2_H
#define HOSTAGE_C2_H
/* hostage_c2.h: hostages and their local navigation (ReGameDLL hostage.h, hostage_localnav.h) */
#include "bot/bot_c2.h"
#define HOSTAGE_STEPSIZE 26.0f
enum { MAX_NODES = 100, MAX_HOSTAGES_NAV = 20, NODE_INVALID_EMPTY = -1 };
enum { PTRAVELS_EMPTY, PTRAVELS_SLOPE, PTRAVELS_STEP, PTRAVELS_STEPJUMPABLE };

CLocalNav *CLocalNav_CLocalNav(CLocalNav *self, void *pOwner);
int CLocalNav_AddNode(CLocalNav *self, int nindexParent, const float *vecLoc, int offsetX, int offsetY, byte bDepth);
void CLocalNav_AddPathNodes(CLocalNav *self, int nindexSource, int fNoMonsters);
void CLocalNav_AddPathNode(CLocalNav *self, int nindexSource, int offsetX, int offsetY, int fNoMonsters);
int CLocalNav_GetBestNode(CLocalNav *self, const float *vecDest);
int CLocalNav_SetupPathNodes(CLocalNav *self, int nindex, vec3_t *vecNodes);
int CLocalNav_GetFurthestTraversableNode(CLocalNav *self, const float *vecStartingLoc, vec3_t *vecNodes, int nTotalNodes, int fNoMonsters);
int CLocalNav_FindPath(CLocalNav *self, const float *vecStart, float *vecDest, float flTargetRadius, int fNoMonsters);
int CLocalNav_FindDirectPath(CLocalNav *self, const float *vecStart, const float *vecDest, float flTargetRadius, int fNoMonsters);
int CLocalNav_PathClear(CLocalNav *self, const float *vecOrigin, const float *vecDest, int fNoMonsters, TraceResult *tr);
int CLocalNav_PathTraversable(CLocalNav *self, const float *vecSource, float *vecDest, int fNoMonsters);
int CLocalNav_SlopeTraversable(CLocalNav *self, const float *vecSource, float *vecDest, int fNoMonsters, TraceResult *tr);
int CLocalNav_StepTraversable(CLocalNav *self, const float *vecSource, float *vecDest, int fNoMonsters, TraceResult *tr);
int CLocalNav_StepJumpable(CLocalNav *self, const float *vecSource, float *vecDest, int fNoMonsters, TraceResult *tr);
void CLocalNav_Think(void);
void CLocalNav_RequestNav(CHostage *pCaller);
void CLocalNav_HostagePrethink(void);
CHostage *CHostage_GetClassPtr(entvars_t *pev);
void CHostage_NavReady(CHostage *self);
void CHostage_PreThink(CHostage *self);
#endif
