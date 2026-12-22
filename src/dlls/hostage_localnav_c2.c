/* hostage_localnav_c2.c - CLocalNav, the grid path finder of the hostages (decompiled from default.xbe; ReGameDLL hostage_localnav.cpp) */
#include "hostage_c2.h"

GLOBAL(void *, CLocalNav_vtbl[1]);                /* 355F60 */
GLOBAL(void *, CHostage_vtbl[81]);                /* 355F68 */
GLOBAL(EHANDLE, m_hHostages[MAX_HOSTAGES_NAV]);   /* 542B58 */
GLOBAL(EHANDLE, m_hQueue[MAX_HOSTAGES_NAV]);      /* 542BF8: hostages waiting for a path */
GLOBAL(float, m_flStepSize);                      /* 552B30: sv_stepsize */
GLOBAL(int, m_CurRequest);                        /* 552B34 */
GLOBAL(int, m_NumRequest);                        /* 552B38 */
GLOBAL(float, m_NodeValue);                       /* 552B3C: work done recently */
GLOBAL(float, m_flNextCvarCheck);                 /* 552B40 */
GLOBAL(float, m_flLastThinkTime);                 /* 552B44 */
GLOBAL(int, m_NumHostages);                       /* 552B48 */

/* 168E60: CLocalNav_CLocalNav */
CLocalNav *CLocalNav_CLocalNav(CLocalNav *self, void *pOwner)
{
    self->vtbl = CLocalNav_vtbl;
    self->m_pOwner = pOwner;
    self->m_pTargetEnt = NULL;
    self->m_nodeArr = malloc(MAX_NODES * sizeof(localnode_t));
    CONSOLE_ECHO("Allocated m_nodeArr: %d nodes, %lu bytes\n", MAX_NODES, MAX_NODES * sizeof(localnode_t));
    if (m_NumHostages < MAX_HOSTAGES_NAV) EHandle_Set(&m_hHostages[m_NumHostages++], pOwner);
    else CONSOLE_ECHO("queue full (creation)\n");
    return self;
}

/* 168F00: CLocalNav_dtor */
CLocalNav *CLocalNav_dtor(CLocalNav *self, int flags)
{
    self->vtbl = CLocalNav_vtbl;
    if (self->m_nodeArr) free(self->m_nodeArr);
    if (flags & 1) free(self);
    return self;
}

/* 168F30: CLocalNav_AddNode */
int CLocalNav_AddNode(CLocalNav *self, int nindexParent, const float *vecLoc, int offsetX, int offsetY, byte bDepth)
{
    if (self->m_nindexAvailableNode == MAX_NODES) return NODE_INVALID_EMPTY;
    localnode_t *node = &self->m_nodeArr[self->m_nindexAvailableNode];
    VectorCopy(vecLoc, node->vecLoc);
    node->offsetX = offsetX;
    node->offsetY = offsetY;
    node->bDepth = bDepth;
    node->nindexParent = nindexParent;
    node->fSearched = FALSE;
    return self->m_nindexAvailableNode++;
}

/* 168F90: CLocalNav_AddPathNodes */
void CLocalNav_AddPathNodes(CLocalNav *self, int nindexSource, int fNoMonsters)
{
    CLocalNav_AddPathNode(self, nindexSource, 1, 0, fNoMonsters);
    CLocalNav_AddPathNode(self, nindexSource, -1, 0, fNoMonsters);
    CLocalNav_AddPathNode(self, nindexSource, 0, 1, fNoMonsters);
    CLocalNav_AddPathNode(self, nindexSource, 0, -1, fNoMonsters);
    CLocalNav_AddPathNode(self, nindexSource, 1, 1, fNoMonsters);
    CLocalNav_AddPathNode(self, nindexSource, 1, -1, fNoMonsters);
    CLocalNav_AddPathNode(self, nindexSource, -1, 1, fNoMonsters);
    CLocalNav_AddPathNode(self, nindexSource, -1, -1, fNoMonsters);
}

static inline int NodeExists(CLocalNav *self, int offsetX, int offsetY)
{
    int i;
    for (i = self->m_nindexAvailableNode - 1; i != NODE_INVALID_EMPTY; i--)
        if (self->m_nodeArr[i].offsetX == offsetX && self->m_nodeArr[i].offsetY == offsetY) break;
    return i;
}
static inline int abs_(int x) { return x >= 0 ? x : -x; }

/* 169000: CLocalNav_AddPathNode */
void CLocalNav_AddPathNode(CLocalNav *self, int nindexSource, int offsetX, int offsetY, int fNoMonsters)
{
    vec3_t vecSource, vecDest;
    int offsetXAbs, offsetYAbs;
    byte bDepth;

    if (nindexSource == NODE_INVALID_EMPTY) {
        bDepth = 1;
        offsetXAbs = offsetX;
        offsetYAbs = offsetY;
        VectorCopy(self->m_vecStartingLoc, vecSource);
        VectorSet(vecDest, vecSource[0] + (xreal)offsetX * HOSTAGE_STEPSIZE, vecSource[1] + (xreal)offsetY * HOSTAGE_STEPSIZE, vecSource[2]);
    } else {
        localnode_t *nodeCurrent = &self->m_nodeArr[nindexSource];
        offsetXAbs = offsetX + nodeCurrent->offsetX;
        offsetYAbs = offsetY + nodeCurrent->offsetY;
        if (NodeExists(self, offsetXAbs, offsetYAbs) != NODE_INVALID_EMPTY) return;
        VectorCopy(nodeCurrent->vecLoc, vecSource);
        VectorSet(vecDest, vecSource[0] + (xreal)offsetX * HOSTAGE_STEPSIZE, vecSource[1] + (xreal)offsetY * HOSTAGE_STEPSIZE, vecSource[2]);
        /* look for a neighbour that is nearer to the start */
        for (int i = self->m_nindexAvailableNode - 1; i >= 0; i--) {
            localnode_t *node = &self->m_nodeArr[i];
            if (abs_(node->offsetX - offsetXAbs) > 1 || abs_(node->offsetY - offsetYAbs) > 1) continue;
            if (CLocalNav_PathTraversable(self, node->vecLoc, vecDest, fNoMonsters) != PTRAVELS_EMPTY) {
                nodeCurrent = node;
                nindexSource = i;
            }
        }
        VectorCopy(nodeCurrent->vecLoc, vecSource);
        bDepth = nodeCurrent->bDepth + 1;
    }
    if (CLocalNav_PathTraversable(self, vecSource, vecDest, fNoMonsters) != PTRAVELS_EMPTY) CLocalNav_AddNode(self, nindexSource, vecDest, offsetXAbs, offsetYAbs, bDepth);
}

/* 169200: CLocalNav_GetBestNode */
int CLocalNav_GetBestNode(CLocalNav *self, const float *vecDest)
{
    int nindexBest = NODE_INVALID_EMPTY;
    float flBestVal = 1000000.0f;
    for (int i = 0; i < self->m_nindexAvailableNode; i++) {
        localnode_t *node = &self->m_nodeArr[i];
        if (node->fSearched == TRUE) continue;
        float flZ = node->vecLoc[2] - vecDest[2];
        int sign = flZ < 0 ? -1 : 1;
        xreal flZFactor = (xreal)flZ * sign <= m_flStepSize ? 1.0f : 1.25f;
        xreal flVal = ((xreal)node->bDepth * HOSTAGE_STEPSIZE + Distance(node->vecLoc, vecDest)) * flZFactor;
        if (flVal < flBestVal) {
            flBestVal = flVal;
            nindexBest = i;
        }
    }
    return nindexBest;
}

/* 1692E0: CLocalNav_SetupPathNodes - copies the path from nindex back to the start; returns the number of nodes */
int CLocalNav_SetupPathNodes(CLocalNav *self, int nindex, vec3_t *vecNodes)
{
    int nNodeCount = 0;
    for (; nindex != NODE_INVALID_EMPTY; nindex = self->m_nodeArr[nindex].nindexParent) VectorCopy(self->m_nodeArr[nindex].vecLoc, vecNodes[nNodeCount++]);
    return nNodeCount;
}

/* 169320: CLocalNav_GetFurthestTraversableNode */
int CLocalNav_GetFurthestTraversableNode(CLocalNav *self, const float *vecStartingLoc, vec3_t *vecNodes, int nTotalNodes, int fNoMonsters)
{
    for (int i = 0; i < nTotalNodes; i++)
        if (CLocalNav_PathTraversable(self, vecStartingLoc, vecNodes[i], fNoMonsters) != PTRAVELS_EMPTY) return i;
    return NODE_INVALID_EMPTY;
}

/* 169360: CLocalNav_FindPath */
int CLocalNav_FindPath(CLocalNav *self, const float *vecStart, float *vecDest, float flTargetRadius, int fNoMonsters)
{
    /* cost of a search, by the number of nodes it used */
    static const struct { int nodes; float value; } nodeValue[] = {
        {10, 2}, {20, 4}, {30, 8}, {40, 13}, {50, 19}, {60, 26}, {70, 34}, {80, 43}, {90, 53}, {100, 64}, {110, 76}, {120, 89}, {130, 103}, {140, 118}, {150, 134}, {160, 151}, {0x7FFFFFFF, 169}};

    CONSOLE_ECHO("findpath: %f\n", gpGlobals->time);
    int nindexBest = CLocalNav_FindDirectPath(self, vecStart, vecDest, flTargetRadius, fNoMonsters);
    if (nindexBest != NODE_INVALID_EMPTY) return nindexBest;

    VectorCopy(vecStart, self->m_vecStartingLoc);
    self->m_nindexAvailableNode = 0;
    CLocalNav_AddPathNodes(self, NODE_INVALID_EMPTY, fNoMonsters);
    nindexBest = CLocalNav_GetBestNode(self, vecDest);
    while (nindexBest != NODE_INVALID_EMPTY) {
        localnode_t *node = &self->m_nodeArr[nindexBest];
        node->fSearched = TRUE;
        xreal flDist = Distance2D(vecDest, node->vecLoc);
        if (flDist <= flTargetRadius || flDist <= HOSTAGE_STEPSIZE) break;
        /* the remaining nodes cannot reach the target */
        if (flDist - flTargetRadius > (MAX_NODES - self->m_nindexAvailableNode) * HOSTAGE_STEPSIZE || self->m_nindexAvailableNode == MAX_NODES) {
            nindexBest = NODE_INVALID_EMPTY;
            break;
        }
        CLocalNav_AddPathNodes(self, nindexBest, fNoMonsters);
        nindexBest = CLocalNav_GetBestNode(self, vecDest);
    }
    int i = 0;
    while (self->m_nindexAvailableNode > nodeValue[i].nodes) i++;
    m_NodeValue += nodeValue[i].value;
    return nindexBest;
}

/* 169700: CLocalNav_FindDirectPath */
int CLocalNav_FindDirectPath(CLocalNav *self, const float *vecStart, const float *vecDest, float flTargetRadius, int fNoMonsters)
{
    vec3_t vecDelta, vecDir, vecActualDest, vecNodeLoc;
    int nindexLast = NODE_INVALID_EMPTY;

    VectorSubtract(vecDest, vecStart, vecDelta);
    Vector_Normalize(vecDelta, vecDir);
    for (int i = 0; i < 3; i++) vecActualDest[i] = vecDest[i] - (xreal)vecDir[i] * flTargetRadius;
    if (CLocalNav_PathTraversable(self, vecStart, vecActualDest, fNoMonsters) == PTRAVELS_EMPTY) return NODE_INVALID_EMPTY;

    self->m_nindexAvailableNode = 0;
    VectorCopy(vecStart, vecNodeLoc);
    vec3_t vecStep = {vecDir[0] * HOSTAGE_STEPSIZE, vecDir[1] * HOSTAGE_STEPSIZE, vecDir[2] * HOSTAGE_STEPSIZE};
    while (Distance2D(vecNodeLoc, vecActualDest) >= HOSTAGE_STEPSIZE) {
        VectorAdd(vecNodeLoc, vecStep, vecNodeLoc);
        int nindex = CLocalNav_AddNode(self, nindexLast, vecNodeLoc, 0, 0, 0);
        if (nindex == NODE_INVALID_EMPTY) break;
        nindexLast = nindex;
    }
    return nindexLast;
}

/* 169900: CLocalNav_PathClear */
int CLocalNav_PathClear(CLocalNav *self, const float *vecOrigin, const float *vecDest, int fNoMonsters, TraceResult *tr)
{
    edict_t *owner = ENT(self->m_pOwner->pev);
    g_engfuncs.pfnTraceMonsterHull(owner, vecOrigin, vecDest, fNoMonsters, owner, tr);
    if (tr->fStartSolid) return FALSE;
    if (tr->flFraction == 1.0f) return TRUE;
    if (tr->pHit == self->m_pTargetEnt) {
        CONSOLE_ECHO("target edict hit!\n");
        self->m_fTargetEntHit = TRUE;
        return TRUE;
    }
    return FALSE;
}

/* 169970: CLocalNav_PathTraversable - walks from vecSource to vecDest; vecDest becomes the point reached */
int CLocalNav_PathTraversable(CLocalNav *self, const float *vecSource, float *vecDest, int fNoMonsters)
{
    TraceResult tr;
    vec3_t vecSrcTmp, vecDestTmp, vecDir, vecDropDest;
    int retval = PTRAVELS_EMPTY, nMaxSteps = 4000;

    VectorCopy(vecSource, vecSrcTmp);
    VectorCopy(vecSource, vecDestTmp);              /* (the original leaves it uninitialized) */
    VectorSubtract(vecDest, vecSource, vecDir);
    xreal flTotal = Length2D(vecDir);
    Vector_Normalize(vecDir, vecDir);
    while (flTotal > 1.0f && nMaxSteps--) {
        if (flTotal < m_flStepSize) VectorCopy(vecDest, vecDestTmp);
        else VectorSet(vecDestTmp, vecSrcTmp[0] + (xreal)vecDir[0] * m_flStepSize, vecSrcTmp[1] + (xreal)vecDir[1] * m_flStepSize, vecSrcTmp[2]);

        self->m_fTargetEntHit = FALSE;
        if (CLocalNav_PathClear(self, vecSrcTmp, vecDestTmp, fNoMonsters, &tr)) {
            VectorCopy(tr.vecEndPos, vecDestTmp);
            if (retval == PTRAVELS_EMPTY) retval = PTRAVELS_SLOPE;
        } else {
            if (tr.fStartSolid) return PTRAVELS_EMPTY;
            if (tr.pHit && !fNoMonsters && tr.pHit->v.classname && FClassnameIs(&tr.pHit->v, "hostage_entity")) return PTRAVELS_EMPTY;
            VectorCopy(tr.vecEndPos, vecSrcTmp);
            if (tr.vecPlaneNormal[2] > 0.7) {
                if (!CLocalNav_SlopeTraversable(self, vecSrcTmp, vecDestTmp, fNoMonsters, &tr)) return PTRAVELS_EMPTY;
                if (retval == PTRAVELS_EMPTY) retval = PTRAVELS_SLOPE;
            } else if (CLocalNav_StepTraversable(self, vecSrcTmp, vecDestTmp, fNoMonsters, &tr)) {
                if (retval == PTRAVELS_EMPTY) retval = PTRAVELS_STEP;
            } else {
                if (!CLocalNav_StepJumpable(self, vecSrcTmp, vecDestTmp, fNoMonsters, &tr)) return PTRAVELS_EMPTY;
                if (retval == PTRAVELS_EMPTY) retval = PTRAVELS_STEPJUMPABLE;
            }
        }
        /* a deep drop is no path */
        VectorSet(vecDropDest, vecDestTmp[0], vecDestTmp[1], vecDestTmp[2] - 300.0f);
        if (CLocalNav_PathClear(self, vecDestTmp, vecDropDest, fNoMonsters, &tr)) return PTRAVELS_EMPTY;
        if (!tr.fStartSolid) VectorCopy(tr.vecEndPos, vecDestTmp);
        VectorCopy(vecDestTmp, vecSrcTmp);
        if (self->m_fTargetEntHit) break;
        flTotal = Distance2D(vecDest, vecDestTmp);
    }
    VectorCopy(vecDestTmp, vecDest);
    return retval;
}

/* put the end of a move on the floor below it */
static inline int DropToFloor(CLocalNav *self, float *vecDest, int fNoMonsters, TraceResult *tr)
{
    vec3_t vecEnd, vecDown;
    VectorCopy(tr->vecEndPos, vecEnd);
    VectorSet(vecDown, vecEnd[0], vecEnd[1], vecEnd[2] - m_flStepSize);
    if (!CLocalNav_PathClear(self, vecEnd, vecDown, fNoMonsters, tr) && tr->fStartSolid) VectorCopy(vecEnd, vecDest);
    else VectorCopy(tr->vecEndPos, vecDest);
    return TRUE;
}

/* 169D50: CLocalNav_SlopeTraversable */
int CLocalNav_SlopeTraversable(CLocalNav *self, const float *vecSource, float *vecDest, int fNoMonsters, TraceResult *tr)
{
    vec3_t vecSlopeEnd, vecAngles;
    VectorCopy(vecDest, vecSlopeEnd);
    VectorAngles(tr->vecPlaneNormal, vecAngles);
    vecSlopeEnd[2] = Distance2D(vecDest, vecSource) * tan((90.0f - vecAngles[0]) * (M_PI / 180.0)) + vecSource[2];
    if (!CLocalNav_PathClear(self, vecSource, vecSlopeEnd, fNoMonsters, tr)) {
        if (tr->fStartSolid) return FALSE;
        if (Distance2D(tr->vecEndPos, vecSource) < 1.0f) return FALSE;
    }
    return DropToFloor(self, vecDest, fNoMonsters, tr);
}

/* 169EB0: CLocalNav_StepTraversable */
int CLocalNav_StepTraversable(CLocalNav *self, const float *vecSource, float *vecDest, int fNoMonsters, TraceResult *tr)
{
    vec3_t vecStepStart, vecStepDest;
    VectorSet(vecStepStart, vecSource[0], vecSource[1], vecSource[2] + m_flStepSize);
    VectorSet(vecStepDest, vecDest[0], vecDest[1], vecStepStart[2]);
    if (!CLocalNav_PathClear(self, vecStepStart, vecStepDest, fNoMonsters, tr)) {
        if (tr->fStartSolid) return FALSE;
        if (Distance(tr->vecEndPos, vecStepStart) < 1.0f) return FALSE;
    }
    return DropToFloor(self, vecDest, fNoMonsters, tr);
}

/* 16A000: CLocalNav_StepJumpable */
int CLocalNav_StepJumpable(CLocalNav *self, const float *vecSource, float *vecDest, int fNoMonsters, TraceResult *tr)
{
    vec3_t vecStepStart, vecStepDest;
    float flJumpHeight = m_flStepSize + 1.0f;
    VectorSet(vecStepStart, vecSource[0], vecSource[1], vecSource[2] + flJumpHeight);
    while (flJumpHeight < 40.0f) {
        VectorSet(vecStepDest, vecDest[0], vecDest[1], vecStepStart[2]);
        if (!CLocalNav_PathClear(self, vecStepStart, vecStepDest, fNoMonsters, tr)) {
            if (tr->fStartSolid) break;
            if (Distance2D(tr->vecEndPos, vecStepStart) < 1.0f) {
                flJumpHeight += 10.0f;
                vecStepStart[2] += 10.0f;
                continue;
            }
        }
        return DropToFloor(self, vecDest, fNoMonsters, tr);
    }
    return FALSE;
}

/* the hostage behind a handle's edict */
static inline CHostage *HostageOf(edict_t *ed) { return CHostage_GetClassPtr(PRIVATE(ed)->pev); }

/* 16A1A0: CLocalNav_Think - every frame: hostages think, then one waiting path request is served if there is time */
void CLocalNav_Think(void)
{
    if (gpGlobals->time >= m_flNextCvarCheck) {
        m_flNextCvarCheck = gpGlobals->time + 1.0;
        m_flStepSize = g_engfuncs.pfnCVarGetFloat("sv_stepsize");
    }
    float flElapsedTime = gpGlobals->time - m_flLastThinkTime;
    m_flLastThinkTime = gpGlobals->time;
    CLocalNav_HostagePrethink();

    m_NodeValue -= flElapsedTime * 250.0f;
    if (m_NodeValue < 0) m_NodeValue = 0;
    else if (m_NodeValue > 17.0f) return;

    if (m_NumRequest == 0) return;
    EHANDLE hHostage = m_hQueue[m_CurRequest];
    while (!EHandle_Get(&hHostage) && m_NumRequest > 0) {
        if (++m_CurRequest == MAX_HOSTAGES_NAV) m_CurRequest = 0;
        if (--m_NumRequest == 0) return;
        hHostage = m_hQueue[m_CurRequest];
    }
    if (!EHandle_Get(&hHostage)) return;
    CHostage *hostage = HostageOf(hHostage.m_pent);
    if (++m_CurRequest == MAX_HOSTAGES_NAV) m_CurRequest = 0;
    m_NumRequest--;
    CHostage_NavReady(hostage);
}

/* 16A2E0: CLocalNav_RequestNav */
void CLocalNav_RequestNav(CHostage *pCaller)
{
    if (m_NodeValue <= 17.0f && m_NumRequest == 0) {
        CHostage_NavReady(pCaller);
        return;
    }
    if (m_NumRequest >= MAX_HOSTAGES_NAV) {
        CONSOLE_ECHO("queue full\n");
        return;
    }
    int curr = m_CurRequest;
    for (int i = 0; i < m_NumRequest; i++) {
        if (CHostage_GetClassPtr(EHandle_Get(&m_hQueue[curr])->pev) == pCaller) return;
        if (++curr == MAX_HOSTAGES_NAV) curr = 0;
    }
    EHandle_Set(&m_hQueue[curr], pCaller);
    m_NumRequest++;
}

/* 16A3C0: CLocalNav_HostagePrethink */
void CLocalNav_HostagePrethink(void)
{
    for (int i = 0; i < m_NumHostages; i++)
        if (EHandle_Get(&m_hHostages[i])) CHostage_PreThink(HostageOf(m_hHostages[i].m_pent));
}

/* 16A410: CHostage_GetClassPtr */
CHostage *CHostage_GetClassPtr(entvars_t *pev)
{
    if (!pev) {
        edict_t *ed = g_engfuncs.pfnCreateEntity();
        if (ed) pev = VARS(ed);
    }
    if (ENT(pev) && PRIVATE(ENT(pev))) return (CHostage *)PRIVATE(ENT(pev));
    CHostage *self = g_engfuncs.pfnPvAllocEntPrivateData(ENT(pev), 0x7B8);
    if (self) self->vtbl = CHostage_vtbl;
    self->pev = pev;
    return self;
}
