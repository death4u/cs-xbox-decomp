/* nav_area_c2.c - CNavArea, the walkable rectangles of the navigation mesh (decompiled from default.xbe; ReGameDLL nav_area.cpp) */
#include "nav_area_c2.h"

GLOBAL(vec3_t, s_cornerPos);                      /* 5C9214 */
GLOBAL(int, s_cornerPosInit);                     /* 5C9220 */

/* 17ADE0: CrossProduct */
void CrossProduct(const float *a, const float *b, float *out)
{
    xreal x = (xreal)a[1] * b[2] - (xreal)a[2] * b[1], y = (xreal)a[2] * b[0] - (xreal)b[2] * a[0], z = (xreal)a[0] * b[1] - (xreal)a[1] * b[0];
    VectorSet(out, x, y, z);
}

/* 17AE10: AddDirectionVector */
void AddDirectionVector(float *v, int dir, float amount)
{
    switch (dir) {
    case NORTH: v[1] -= amount; break;
    case SOUTH: v[1] += amount; break;
    case EAST: v[0] += amount; break;
    case WEST: v[0] -= amount; break;
    }
}

/* 17AE60: DirectionToVector2D */
void DirectionToVector2D(int dir, float *v)
{
    switch (dir) {
    case NORTH: v[0] = 0; v[1] = -1.0f; break;
    case SOUTH: v[0] = 0; v[1] = 1.0f; break;
    case EAST: v[0] = 1.0f; v[1] = 0; break;
    case WEST: v[0] = -1.0f; v[1] = 0; break;
    }
}

/* 17B330: CNavArea_IsConnected - is the area reachable from here in the direction (NUM_DIRECTIONS: any, also by ladder)? */
bool CNavArea_IsConnected(CNavArea *self, const CNavArea *area, int dir)
{
    if (area == self) return true;
    if (dir == NUM_DIRECTIONS) {
        for (int d = 0; d < NUM_DIRECTIONS; d++)
            for (int i = 0; i < self->m_connectCount[d]; i++)
                if (TheNavConnections[self->m_connectFirst[d] + i] == area) return true;
        for (void **p = self->m_ladder[LADDER_UP].begin; p != self->m_ladder[LADDER_UP].end; p++) {
            CNavLadder *ladder = *p;
            if (ladder->m_topBehindArea == area || ladder->m_topForwardArea == area || ladder->m_topLeftArea == area || ladder->m_topRightArea == area) return true;
        }
        for (void **p = self->m_ladder[LADDER_DOWN].begin; p != self->m_ladder[LADDER_DOWN].end; p++)
            if (((CNavLadder *)*p)->m_bottomArea == area) return true;
        return false;
    }
    for (int i = 0; i < self->m_connectCount[dir]; i++)
        if (TheNavConnections[self->m_connectFirst[dir] + i] == area) return true;
    return false;
}

/* 17D1D0: CNavArea_IsOverlapping */
bool CNavArea_IsOverlapping(CNavArea *self, const float *pos)
{
    return pos[0] >= self->m_lo[0] && pos[0] <= self->m_hi[0] && pos[1] >= self->m_lo[1] && pos[1] <= self->m_hi[1];
}

/* 17D210: CNavArea_Contains - is the point on or above this area, and no other area between? */
bool CNavArea_Contains(CNavArea *self, const float *pos)
{
    if (!CNavArea_IsOverlapping(self, pos)) return false;
    xreal ourZx = CNavArea_GetZ(self, pos);
    float ourZ = ourZx;                                     /* stored (fst); the test below is on the unrounded value */
    if (ourZx > pos[2]) return false;
    for (CNavArea **p = self->m_overlapBegin; p != self->m_overlapEnd; p++) {
        CNavArea *area = *p;
        if (area == self || !CNavArea_IsOverlapping(area, pos)) continue;
        xreal theirZ = CNavArea_GetZ(area, pos);
        if (theirZ > pos[2]) continue;
        if (theirZ > ourZ) return false;
    }
    return true;
}

/* 17D2E0: CNavArea_GetZ - height of the area at (x, y) of the point (the result stays in st0, unrounded: callers such as
 * CNavArea_PostLoad add EYE_HEIGHT to it before the store, so it returns xreal; found on cs_italy's real .nav, p4) */
xreal CNavArea_GetZ(CNavArea *self, const float *pos)
{
    float dx = self->m_hi[0] - self->m_lo[0], dy = self->m_hi[1] - self->m_lo[1];
    if (dx == 0 || dy == 0) return self->m_neZ;             /* degenerate */
    float u = ((xreal)pos[0] - self->m_lo[0]) / dx;
    xreal v = ((xreal)pos[1] - self->m_lo[1]) / dy;
    if (u < 0) u = 0;
    else if (u > 1.0f) u = 1.0f;
    if (v < 0) v = 0;
    else if (v > 1.0f) v = 1.0f;
    xreal northZ = ((xreal)self->m_neZ - self->m_lo[2]) * u + self->m_lo[2];
    xreal southZ = ((xreal)self->m_hi[2] - self->m_swZ) * u + self->m_swZ;
    return northZ + (southZ - northZ) * v;
}

/* 17D3C0: CNavArea_GetClosestPointOnArea */
void CNavArea_GetClosestPointOnArea(CNavArea *self, const float *pos, float *close)
{
    float x = pos[0], y = pos[1];
    if (x < self->m_lo[0]) x = self->m_lo[0];
    else if (x > self->m_hi[0]) x = self->m_hi[0];
    if (y < self->m_lo[1]) y = self->m_lo[1];
    else if (y > self->m_hi[1]) y = self->m_hi[1];
    close[0] = x;
    close[1] = y;
    close[2] = CNavArea_GetZ(self, close);
}

/* the part of our side in the direction that touches the other area, along the axis (0: x, 1: y) */
static inline void PortalRange(CNavArea *self, CNavArea *to, int axis, float *left, float *right)
{
    float lo = self->m_lo[axis], hi = self->m_hi[axis];
    *left = lo > to->m_lo[axis] ? lo : to->m_lo[axis];
    *right = hi < to->m_hi[axis] ? hi : to->m_hi[axis];
    if (*left < lo) *left = lo;
    else if (*left > hi) *left = hi;
    if (*right < lo) *right = lo;
    else if (*right > hi) *right = hi;
}

/* 17D500: CNavArea_ComputePortal - centre and half width of the opening to an adjacent area */
void CNavArea_ComputePortal(CNavArea *self, CNavArea *to, int dir, float *center, float *halfWidth)
{
    float left, right;
    int axis = dir == NORTH || dir == SOUTH ? 0 : 1;
    if (axis == 0) center[1] = dir == NORTH ? self->m_lo[1] : self->m_hi[1];
    else center[0] = dir == WEST ? self->m_lo[0] : self->m_hi[0];
    PortalRange(self, to, axis, &left, &right);
    center[axis] = ((xreal)left + right) * 0.5f;
    *halfWidth = ((xreal)right - left) * 0.5f;
}

/* 17D680: CNavArea_ComputeClosestPointInPortal - the point of the opening nearest to fromPos, away from the edges */
void CNavArea_ComputeClosestPointInPortal(CNavArea *self, CNavArea *to, int dir, const float *fromPos, float *closePos)
{
    const float margin = GenerationStepSize / 2.0f;
    float left, right;
    int axis = dir == NORTH || dir == SOUTH ? 0 : 1;
    if (axis == 0) closePos[1] = dir == NORTH ? self->m_lo[1] : self->m_hi[1];
    else closePos[0] = dir == WEST ? self->m_lo[0] : self->m_hi[0];
    PortalRange(self, to, axis, &left, &right);

    /* keep away from sides that lead nowhere */
    if (CNavArea_IsEdge(to, axis == 0 ? WEST : NORTH)) left += margin;
    if (CNavArea_IsEdge(to, axis == 0 ? EAST : SOUTH)) right -= margin;

    if (fromPos[axis] < left) closePos[axis] = left;
    else if (right < fromPos[axis]) closePos[axis] = right;
    else closePos[axis] = fromPos[axis];
}

/* 17D900: CNavArea_IsEdge - there are no two-way connections on that side */
bool CNavArea_IsEdge(CNavArea *self, int dir)
{
    for (int i = 0; i < self->m_connectCount[dir]; i++)
        if (CNavArea_IsConnected(TheNavConnections[self->m_connectFirst[dir] + i], self, OppositeDirection(dir))) return false;
    return true;
}

/* 17DE10: CNavArea_AddToOpenList - sorted by total cost */
void CNavArea_AddToOpenList(CNavArea *self)
{
    CNavArea *area, *last = NULL;
    self->m_openMarker = m_masterMarker;
    if (!m_openList) {
        m_openList = self;
        self->m_prevOpen = NULL;
        self->m_nextOpen = NULL;
        return;
    }
    for (area = m_openList; area; area = area->m_nextOpen) {
        if (self->m_totalCost < area->m_totalCost) break;
        last = area;
    }
    if (area) {
        /* insert before this area */
        self->m_prevOpen = area->m_prevOpen;
        if (self->m_prevOpen) self->m_prevOpen->m_nextOpen = self;
        else m_openList = self;
        self->m_nextOpen = area;
        area->m_prevOpen = self;
    } else {
        last->m_nextOpen = self;
        self->m_prevOpen = last;
        self->m_nextOpen = NULL;
    }
}

/* 17DEB0: CNavArea_UpdateOnOpenList - the total cost has become smaller: move it forward */
void CNavArea_UpdateOnOpenList(CNavArea *self)
{
    while (self->m_prevOpen && self->m_totalCost < self->m_prevOpen->m_totalCost) {
        /* swap position with the predecessor */
        CNavArea *other = self->m_prevOpen, *before = other->m_prevOpen, *after = self->m_nextOpen;
        self->m_nextOpen = other;
        self->m_prevOpen = before;
        other->m_prevOpen = self;
        other->m_nextOpen = after;
        if (before) before->m_nextOpen = self;
        else m_openList = self;
        if (after) after->m_prevOpen = other;
    }
}

/* 17DF30: CNavArea_RemoveFromOpenList - returns the area */
CNavArea *CNavArea_RemoveFromOpenList(CNavArea *self)
{
    if (self->m_prevOpen) self->m_prevOpen->m_nextOpen = self->m_nextOpen;
    else m_openList = self->m_nextOpen;
    if (self->m_nextOpen) self->m_nextOpen->m_prevOpen = self->m_prevOpen;
    self->m_openMarker = 0;                                 /* zero is an invalid marker */
    return self;
}

/* 17DF80: CNavArea_GetCorner */
const float *CNavArea_GetCorner(CNavArea *self, int corner)
{
    s_cornerPosInit |= 1;
    switch (corner) {
    case NORTH_WEST: return self->m_lo;
    case SOUTH_EAST: return self->m_hi;
    case NORTH_EAST:
        VectorSet(s_cornerPos, self->m_hi[0], self->m_lo[1], self->m_neZ);
        return s_cornerPos;
    case SOUTH_WEST:
        VectorSet(s_cornerPos, self->m_lo[0], self->m_hi[1], self->m_swZ);
        return s_cornerPos;
    }
    return NULL;
}

/* 17E000: CNavArea_IsHidingSpotCollision - is an existing hiding spot too close? */
bool CNavArea_IsHidingSpotCollision(CNavArea *self, const float *pos)
{
    for (HidingSpot **p = self->m_hidingSpotBegin; p != self->m_hidingSpotEnd; p++) {
        xreal x = (xreal)(*p)->m_pos[0] - pos[0], y = (xreal)(*p)->m_pos[1] - pos[1], z = (xreal)(*p)->m_pos[2] - pos[2];
        if (x * x + y * y + z * z < 30.0f * 30.0f) return true;
    }
    return false;
}

/* 17E060: IsHidingSpotInCover - is there a wall or a low ceiling around the spot? */
bool IsHidingSpotInCover(const float *spot)
{
    int coverCount = 0;
    TraceResult result;
    vec3_t from, to;
    VectorSet(from, spot[0], spot[1], spot[2] + EYE_HEIGHT);
    /* under something */
    VectorSet(to, from[0], from[1], from[2] + 20.0f);
    NavTraceLine(from, to, NULL, &result);
    if (result.flFraction != 1.0f) return true;

    for (float angle = 0; angle < 2.0 * M_PI; angle += (float)(M_PI / 8.0)) {
        VectorSet(to, cos(angle) * 100.0f + from[0], sin(angle) * 100.0f + from[1], from[2] + EYE_HEIGHT);
        NavTraceLine(from, to, NULL, &result);
        if (result.flFraction != 1.0f) coverCount++;
    }
    return coverCount >= 8;                                 /* half of the directions */
}

/* 17EA30: CNavArea_GetSpotEncounter - what we meet when going between the two areas through this one */
SpotEncounter *CNavArea_GetSpotEncounter(CNavArea *self, const CNavArea *from, const CNavArea *to)
{
    if (!from || !to) return NULL;
    for (SpotEncounter *e = self->m_spotEncounterBegin; e != self->m_spotEncounterEnd; e++)
        if (e->m_from == from && e->m_to == to) return e;
    return NULL;
}

/* 17EEA0: CNavArea_DecayDanger - a unit of danger vanishes in two minutes */
void CNavArea_DecayDanger(CNavArea *self)
{
    for (int i = 0; i < 2; i++) {
        self->m_danger[i] -= ((xreal)gpGlobals->time - self->m_dangerTimestamp[i]) * (float)(1.0f / 120.0f);
        if (self->m_danger[i] < 0) self->m_danger[i] = 0;
        self->m_dangerTimestamp[i] = gpGlobals->time;
    }
}

static inline void AddDanger(CNavArea *area, int teamID, xreal amount)
{
    CNavArea_DecayDanger(area);
    area->m_danger[teamID] += amount;
    area->m_dangerTimestamp[teamID] = gpGlobals->time;
}
static inline void ClearSearchLists(void)
{
    MakeNewMarker();
    m_openList = NULL;
}

/* 17EF10: IncreaseDangerNearby - spread danger around the position */
void IncreaseDangerNearby(int teamID, float amount, CNavArea *startArea, const float *pos, float maxRadius)
{
    if (!startArea) return;
    MakeNewMarker();
    ClearSearchLists();
    CNavArea_AddToOpenList(startArea);
    startArea->m_totalCost = 0;
    MarkArea(startArea);
    AddDanger(startArea, teamID, amount);

    while (m_openList) {
        CNavArea *area = PopOpenList();
        for (int dir = 0; dir < NUM_DIRECTIONS; dir++)
            for (int i = 0, count = area->m_connectCount[dir]; i < count; i++) {
                CNavArea *adj = GetAdjacentArea(area, dir, i);
                if (IsAreaMarked(adj)) continue;
                float cost = Distance(adj->m_center, pos);
                if (!(cost <= maxRadius)) continue;
                CNavArea_AddToOpenList(adj);
                adj->m_totalCost = cost;
                MarkArea(adj);
                AddDanger(adj, teamID, (xreal)cost / maxRadius * amount);
            }
    }
}

/* 17F110: DrawDanger - a red (terrorists) or blue (CTs) line on each dangerous area */
void DrawDanger(void)
{
    for (CNavArea *area = TheNavAreaListBegin; area != TheNavAreaListEnd; area++) {
        vec3_t center;
        VectorCopy(area->m_center, center);
        float z = CNavArea_GetZ(area, center);
        for (int team = 0; team < 2; team++) {
            float danger = GetDanger(area, team);
            if (danger > 0.1f) UTIL_DrawBeamPoints(center[0], center[1], z, center[0], center[1], (xreal)danger * 10.0f + z, 3, team == 0 ? 255 : 0, 0, team == 0 ? 0 : 255);
        }
    }
}

/* collects hiding spots of one kind; returns false if the list is full */
typedef struct { CCSBot *me; const float *pos; float range; float *spot[256]; int count; byte flags; } CollectHidingSpotsFunctor;
void SearchSurroundingAreas_HidingSpots(CNavArea *startArea, const float *startPos, CollectHidingSpotsFunctor *func, float maxRange);

/* 17F2A0: CollectHidingSpotsFunctor_Call */
bool CollectHidingSpotsFunctor_Call(CollectHidingSpotsFunctor *self, CNavArea *area)
{
    enum { MAX_SPOTS = 256 };
    for (HidingSpot **p = area->m_hidingSpotBegin; p != area->m_hidingSpotEnd; p++) {
        if (self->count >= MAX_SPOTS) break;
        HidingSpot *spot = *p;
        if (self->range > 0) {
            vec3_t delta;
            VectorSubtract(spot->m_pos, self->pos, delta);
            if ((xreal)self->range * self->range < DotProduct(delta, delta)) continue;
        }
        /* do not use a spot somebody already occupies */
        float distance;
        CBasePlayer *player = UTIL_GetClosestPlayer(spot->m_pos, &distance);
        if (player && (void *)player != self->me && distance < 50.0f) continue;
        if (spot->m_flags & self->flags) self->spot[self->count++] = spot->m_pos;
    }
    return self->count != MAX_SPOTS;
}

/* breadth-first over the areas around the start, calling the functor until it returns false */
static inline void SearchAreas(CNavArea *startArea, const float *startPos, bool (*call)(void *func, CNavArea *area), void *func, float maxRange)
{
    if (!startArea || !startPos) return;
    MakeNewMarker();
    ClearSearchLists();
    CNavArea_AddToOpenList(startArea);
    startArea->m_totalCost = 0;
    startArea->m_costSoFar = 0;
    SetParent(startArea, NULL, NUM_TRAVERSE_TYPES);
    MarkArea(startArea);
    while (m_openList) {
        CNavArea *area = PopOpenList();
        if (!call(func, area)) continue;
        for (int dir = 0; dir < NUM_DIRECTIONS; dir++)
            for (int i = 0, count = area->m_connectCount[dir]; i < count; i++) {
                CNavArea *adj = GetAdjacentArea(area, dir, i);
                if (IsAreaMarked(adj)) continue;
                MarkArea(adj);
                adj->m_totalCost = 0;
                SetParent(adj, area, NUM_TRAVERSE_TYPES);
                if (maxRange > 0) {
                    /* skip areas out of range, also if the way there is much longer */
                    vec3_t closePos;
                    CNavArea_GetClosestPointOnArea(adj, startPos, closePos);
                    xreal x = (xreal)closePos[0] - startPos[0], y = (xreal)closePos[1] - startPos[1], z = (xreal)closePos[2] - startPos[2];
                    if (!((xreal)maxRange * maxRange > x * x + y * y + z * z)) continue;
                    xreal distanceAlongPath = Distance(adj->m_center, area->m_center) + area->m_costSoFar;
                    adj->m_costSoFar = distanceAlongPath;
                    if (distanceAlongPath > (xreal)maxRange * 1.5f) continue;
                }
                CNavArea_AddToOpenList(adj);
            }
    }
}

/* 1822E0: SearchSurroundingAreas_HidingSpots - SearchSurroundingAreas<CollectHidingSpotsFunctor> */
void SearchSurroundingAreas_HidingSpots(CNavArea *startArea, const float *startPos, CollectHidingSpotsFunctor *func, float maxRange)
{
    SearchAreas(startArea, startPos, (bool (*)(void *, CNavArea *))CollectHidingSpotsFunctor_Call, func, maxRange);
}

/* 17A800: SearchSurroundingAreas_Retreat - SearchSurroundingAreas<RetreatSpotFunctor> */
bool RetreatSpotFunctor_Call(void *self, CNavArea *area);
void SearchSurroundingAreas_Retreat(CNavArea *startArea, const float *startPos, void *func, float maxRange)
{
    SearchAreas(startArea, startPos, RetreatSpotFunctor_Call, func, maxRange);
}

static inline float *CollectHidingSpots(CollectHidingSpotsFunctor *collector, CCSBot *me, const float *pos, CNavArea *startArea, float maxRange, byte flags)
{
    collector->me = me;
    collector->count = 0;
    collector->pos = pos;
    collector->range = maxRange;
    collector->flags = flags;
    SearchSurroundingAreas_HidingSpots(startArea, pos, collector, maxRange);
    return NULL;
}

/* 17F390: FindNearbyHidingSpot */
float *FindNearbyHidingSpot(CCSBot *me, const float *pos, CNavArea *startArea, float maxRange, bool isSniper, bool useNearest)
{
    CollectHidingSpotsFunctor collector;
    if (!startArea) return NULL;
    if (isSniper) {
        /* ideal sniper spots, else good ones */
        CollectHidingSpots(&collector, me, pos, startArea, maxRange, IDEAL_SNIPER_SPOT);
        if (collector.count) return collector.spot[g_engfuncs.pfnRandomLong(0, collector.count - 1)];
        CollectHidingSpots(&collector, me, pos, startArea, maxRange, GOOD_SNIPER_SPOT);
        if (collector.count) return collector.spot[g_engfuncs.pfnRandomLong(0, collector.count - 1)];
    }
    CollectHidingSpots(&collector, me, pos, startArea, maxRange, IN_COVER);
    if (!collector.count) return NULL;
    if (!useNearest) return collector.spot[g_engfuncs.pfnRandomLong(0, collector.count - 1)];

    float *closest = NULL;
    float closeDistSq = 1.0e10f;
    for (int i = 0; i < collector.count; i++) {
        const float *p = collector.spot[i];
        xreal x = (xreal)p[0] - pos[0], y = (xreal)p[1] - pos[1], z = (xreal)p[2] - pos[2];
        xreal distSq = x * x + y * y + z * z;
        if (distSq < closeDistSq) {
            closeDistSq = distSq;
            closest = collector.spot[i];
        }
    }
    return closest;
}

/* 17F550: CNavArea_DrawHidingSpots */
void CNavArea_DrawHidingSpots(CNavArea *self)
{
    for (HidingSpot **p = self->m_hidingSpotBegin; p != self->m_hidingSpotEnd; p++) {
        HidingSpot *spot = *p;
        int r = 0, g = 0, b = 1;
        if (spot->m_flags & IDEAL_SNIPER_SPOT) r = 255, b = 0;
        else if (spot->m_flags & GOOD_SNIPER_SPOT) r = 255, b = 255;
        else if (spot->m_flags & IN_COVER) g = 255, b = 0;
        UTIL_DrawBeamPoints(spot->m_pos[0], spot->m_pos[1], spot->m_pos[2], spot->m_pos[0], spot->m_pos[1], spot->m_pos[2] + 50.0f, 3, r, g, b);
    }
}

/* 17FA70: GetGroundHeight - height of the floor below the point, looking through doors and breakables */
bool GetGroundHeight(const float *pos, float *height, float *normal)
{
    enum { MAX_GROUND_LAYERS = 16 };
    struct { float ground; vec3_t normal; } layer[MAX_GROUND_LAYERS];
    int layerCount = 0;
    edict_t *ignore = NULL;
    TraceResult result;
    vec3_t from, to;

    VectorSet(to, pos[0], pos[1], pos[2] - 9999.9f);
    for (float offset = 1.0f; offset < 100.0f; offset += 10.0f) {
        VectorSet(from, pos[0], pos[1], offset + pos[2]);
        UTIL_TraceLine(from, to, ignore_monsters, ignore, &result);
        if (result.pHit) {
            entvars_t *hit = VARS(result.pHit);
            const char *name = STRING(hit->classname);
            if (FStrEq(name, "func_door") || FStrEq(name, "func_door_rotating") || (FClassnameIs(hit, "func_breakable") && hit->takedamage == 1.0f)) {
                ignore = result.pHit;
                continue;
            }
        }
        if (!result.fStartSolid && (layerCount == 0 || result.vecEndPos[2] > layer[layerCount - 1].ground)) {
            layer[layerCount].ground = result.vecEndPos[2];
            VectorCopy(result.vecPlaneNormal, layer[layerCount].normal);
            if (++layerCount == MAX_GROUND_LAYERS) break;
        }
    }
    if (layerCount == 0) return false;

    /* the lowest layer with room for a player above it */
    int i;
    for (i = 0; i < layerCount - 1; i++)
        if (layer[i + 1].ground - layer[i].ground >= HalfHumanHeight) break;
    *height = layer[i].ground;
    if (normal) VectorCopy(layer[i].normal, normal);
    return true;
}

/* 17FCE0: GetSimpleGroundHeight */
bool GetSimpleGroundHeight(const float *pos, float *height, float *normal)
{
    TraceResult result;
    vec3_t to;
    VectorSet(to, pos[0], pos[1], pos[2] - 9999.9f);
    UTIL_TraceLine(pos, to, ignore_monsters, NULL, &result);
    if (result.fStartSolid) return false;
    *height = result.vecEndPos[2];
    if (normal) VectorCopy(result.vecPlaneNormal, normal);
    return true;
}

/* 17FD50: ApproachAreaCost - travel distance that avoids the blocked areas (-1: impossible) */
float ApproachAreaCost(CNavArea *area, CNavArea *fromArea, const CNavLadder *ladder)
{
    for (int i = 0; i < BlockedIDCount; i++)
        if (area->m_id == BlockedID[i]) return -1.0f;
    if (!fromArea) return 0;
    if (ladder) return (xreal)ladder->m_length + fromArea->m_costSoFar;
    return Distance(area->m_center, fromArea->m_center) + fromArea->m_costSoFar;
}

/* 17FDC0: IsAreaVisibleFrom - can any corner of the area (at eye height) be seen from the point? */
bool IsAreaVisibleFrom(const float *pos, CNavArea *area)
{
    for (int c = 0; c < NUM_CORNERS; c++) {
        TraceResult result;
        vec3_t corner;
        VectorCopy(CNavArea_GetCorner(area, c), corner);
        corner[2] += 0.75f * 72.0f;
        NavTraceLine(pos, corner, NULL, &result);
        if (result.flFraction == 1.0f) return true;
    }
    return false;
}

/* p3 (docs/bot_cost.md "Reverse connections"): the A* search asks, for every neighbour it reaches through a connection,
 * whether the neighbour is connected back (PathCost_Call's drop check, CNavArea_IsConnected over 4 directions and the
 * ladders: 20 % of a search).  The answer depends only on the two areas, and the mesh does not change while bots run,
 * so it is computed once per connection slot when the mesh is final (NavConnCacheBuild, from BuildLadders) and dropped
 * whenever connections or ladders change (DestroyNavigationMap, DestroyLadders).  ExpandArea names the slot it came
 * through; PathCost_Call uses the table only for that exact pair.  On in the Vita build; in the test build only where a
 * test turns it on (g_navConnCache: random meshes of the difftests are built behind the game's back), and
 * tests/test_nav_real_p3.py compares NavAreaBuildPath with the original on de_aztec pairs with it on. */
#ifdef PLATFORM_VITA
int g_navConnCache = 1;
#else
int g_navConnCache = 0;
#endif
enum { NAV_CONN_CACHE_MAX = 1 << 16 };
static unsigned char s_connBack[NAV_CONN_CACHE_MAX];
static int s_connBackValid;
static struct { const CNavArea *from, *to; unsigned slot; } s_connHint;
void NavConnCacheInvalidate(void) { s_connBackValid = 0; }
void NavConnCacheBuild(void)
{
    s_connBackValid = 0;
    if (!g_navConnCache || !TheNavConnectionVector.begin) return;
    unsigned n = TheNavConnectionVector.end - TheNavConnectionVector.begin;
    if (n > NAV_CONN_CACHE_MAX) return;
    memset(s_connBack, 0, n);
    for (CNavArea *a = TheNavAreaListBegin; a != TheNavAreaListEnd; a++)
        for (int d = 0; d < NUM_DIRECTIONS; d++)
            for (int i = 0; i < a->m_connectCount[d]; i++) {
                unsigned slot = a->m_connectFirst[d] + i;
                if (slot >= n) return;                          /* not a mesh this table can describe: stay off */
                CNavArea *b = TheNavConnections[slot];
                s_connBack[slot] = b && CNavArea_IsConnected(b, a, NUM_DIRECTIONS);
            }
    s_connBackValid = 1;
}
static inline bool ConnectedBack(CNavArea *area, CNavArea *fromArea)
{
    if (s_connBackValid && s_connHint.from == fromArea && s_connHint.to == area) return s_connBack[s_connHint.slot];
    return CNavArea_IsConnected(area, fromArea, NUM_DIRECTIONS);
}

/* 1723B0: PathCost_Call - cost of going from fromArea to the area for this bot (-1: impossible) */
float PathCost_Call(PathCost *self, CNavArea *area, CNavArea *fromArea, const CNavLadder *ladder)
{
    CCSBot *me = self->me;
    /* aggressive bots care less about danger */
    float dangerFactor = (1.0f - (xreal)me->m_aggression * 0.95f) * 100.0f;
    if (!fromArea) {
        if (self->route == FASTEST_ROUTE) return 0;
        return dangerFactor * GetDanger(area, me->m_iTeam - 1);
    }
    if ((fromArea->m_attributeFlags & NAV_JUMP) && (area->m_attributeFlags & NAV_JUMP)) return -1.0f;     /* cannot jump twice in a row */

    float dist;
    if (ladder) {
        dist = ladder->m_length * 3.0f;                     /* ladders are slow to use */
        if (me->m_hostageEscortCount) dist = dist * 100.0f; /* and hostages cannot use them */
    } else dist = Distance(area->m_center, fromArea->m_center);
    float cost = (xreal)dist + fromArea->m_costSoFar;

    /* if this is a drop, consider the damage */
    if (!ConnectedBack(area, fromArea)) {
        float areaZ = CNavArea_GetZ(area, area->m_center);
        float fallDamage = -((xreal)areaZ - CNavArea_GetZ(fromArea, fromArea->m_center)) * 0.2178f - 26.0f;
        if (fallDamage > 0) {
            if ((xreal)fallDamage + 10.0f >= me->pev->health) return -1.0f;
            /* on the fastest route, aggressive bots tolerate more pain */
            if (self->route == SAFEST_ROUTE || (xreal)me->m_aggression * 15.0f + 10.0f < fallDamage) cost += (xreal)fallDamage * fallDamage * 100.0f;
        }
    }
    if (area->m_attributeFlags & NAV_CROUCH) {
        if (me->m_hostageEscortCount) return -1.0f;         /* hostages cannot crouch */
        cost += (self->route == FASTEST_ROUTE ? 1000.0f : 5.0f) * dist;
    }
    if (area->m_attributeFlags & NAV_JUMP) cost += (self->route == FASTEST_ROUTE ? 100.0f : 0.5f) * dist;
    if (self->route == SAFEST_ROUTE) cost += (xreal)dist * GetDanger(area, me->m_iTeam - 1) * dangerFactor;
    return cost;
}

/* the loop of the A* search: looks at all neighbours of the area */
/* costFunc NULL: ApproachAreaCost (a second instance of the search in the original) */
static inline float SearchCost(PathCost *costFunc, CNavArea *area, CNavArea *fromArea, const CNavLadder *ladder)
{
    return costFunc ? PathCost_Call(costFunc, area, fromArea, ladder) : ApproachAreaCost(area, fromArea, ladder);
}
static inline void ExpandArea(CNavArea *area, const float *goalPos, PathCost *costFunc, CNavArea **closestArea, float *closestAreaDist)
{
    NeighborIterator it;
    CNavArea *newArea;
    CNavLadder *ladder;
    int how;
    NeighborIterator_Init(&it, area);
    while ((newArea = NeighborIterator_Next(&it, &how, &ladder))) {
        if (newArea == area) continue;                      /* don't backtrack */
        if (!ladder) { s_connHint.from = area; s_connHint.to = newArea; s_connHint.slot = area->m_connectFirst[how] + it.i - 1; }   /* the slot Next just read */
        float newCostSoFar = SearchCost(costFunc, newArea, area, ladder);
        if (newCostSoFar < 0) continue;                     /* dead end */
        if ((IsAreaOpen(newArea) || IsAreaMarked(newArea)) && newArea->m_costSoFar <= newCostSoFar) continue;
        xreal newCostRemaining = Distance(newArea->m_center, goalPos);
        if (closestArea && newCostRemaining < *closestAreaDist) {
            *closestAreaDist = newCostRemaining;
            *closestArea = newArea;
        }
        SetParent(newArea, area, how);
        newArea->m_costSoFar = newCostSoFar;
        newArea->m_totalCost = newCostRemaining + newCostSoFar;
        if (IsAreaOpen(newArea)) CNavArea_UpdateOnOpenList(newArea);
        else CNavArea_AddToOpenList(newArea);
    }
    MarkArea(area);                                         /* closed */
}

/* 17A9F0: NavAreaBuildPath - A* search; afterwards the parents lead from the goal back to the start.  closestArea (optional) gets the
 * area nearest to the goal that can be reached. */
bool NavAreaBuildPath(CNavArea *startArea, CNavArea *goalArea, const float *goalPos, PathCost *costFunc, CNavArea **closestArea)
{
    vec3_t actualGoalPos;
    if (!startArea || (!goalArea && !goalPos)) return false;
    SetParent(startArea, NULL, NUM_TRAVERSE_TYPES);
    if (startArea == goalArea) return true;
    VectorCopy(goalPos ? goalPos : goalArea->m_center, actualGoalPos);
    ClearSearchLists();

    startArea->m_totalCost = Distance(startArea->m_center, actualGoalPos);
    float initCost = SearchCost(costFunc, startArea, NULL, NULL);
    if (initCost < 0) return false;
    startArea->m_costSoFar = initCost;
    CNavArea_AddToOpenList(startArea);
    if (closestArea) *closestArea = startArea;
    float closestAreaDist = startArea->m_totalCost;

    while (m_openList) {
        CNavArea *area = PopOpenList();
        if (area == goalArea) return true;
        ExpandArea(area, actualGoalPos, costFunc, closestArea, &closestAreaDist);
    }
    return false;
}

/* 17A400: NavAreaTravelDistance - length of the path between the areas (-1: no path) */
float NavAreaTravelDistance(CNavArea *startArea, CNavArea *endArea, PathCost *costFunc)
{
    if (!startArea || !endArea) return -1.0f;
    if (startArea == endArea) return 0;
    if (!NavAreaBuildPath(startArea, endArea, NULL, costFunc, NULL)) return -1.0f;
    xreal distance = 0;
    for (CNavArea *area = endArea; area->m_parent; area = area->m_parent) distance += Distance(area->m_center, area->m_parent->m_center);
    return distance;
}

/* --- CNavAreaGrid */
static inline int ClampIndex(int i, int count) { return i < 0 ? 0 : i >= count ? count - 1 : i; }
static inline int WorldToGridX(CNavAreaGrid *self, float wx) { return ClampIndex((int)(((xreal)wx - self->m_minX) * (1.0f / (xreal)self->m_cellSize)), self->m_gridSizeX); }
static inline int WorldToGridY(CNavAreaGrid *self, float wy) { return ClampIndex((int)(((xreal)wy - self->m_minY) * (1.0f / (xreal)self->m_cellSize)), self->m_gridSizeY); }

/* 180760: CNavAreaGrid_Reset */
void CNavAreaGrid_Reset(CNavAreaGrid *self)
{
    if (self->m_cellAreas) free(self->m_cellAreas);
    if (self->m_cellFirst) free(self->m_cellFirst);
    if (self->m_cellCount) free(self->m_cellCount);
    self->m_cellAreas = NULL;
    self->m_cellFirst = NULL;
    self->m_cellCount = NULL;
    self->m_gridSizeX = 0;
    self->m_gridSizeY = 0;
    memset(self->m_hashTable, 0, sizeof self->m_hashTable);
    self->m_areaCount = 0;
}

/* 1807C0: CNavAreaGrid_Initialize */
void CNavAreaGrid_Initialize(CNavAreaGrid *self, float minX, float maxX, float minY, float maxY)
{
    CNavAreaGrid_Reset(self);
    xreal scale = 1.0f / (xreal)self->m_cellSize;
    self->m_minX = minX;
    self->m_minY = minY;
    self->m_gridSizeX = (int)(((xreal)maxX - minX) * scale + 1.0f);
    self->m_gridSizeY = (int)(((xreal)maxY - minY) * scale + 1.0f);
    int size = self->m_gridSizeX * self->m_gridSizeY * sizeof(int);
    self->m_cellFirst = malloc(size);
    self->m_cellCount = malloc(size);
    memset(self->m_cellFirst, 0, size);
    memset(self->m_cellCount, 0, size);
}

/* 180880: CNavAreaGrid_CountNavArea - first pass: count the area in the cells it overlaps; returns their number */
int CNavAreaGrid_CountNavArea(CNavAreaGrid *self, CNavArea *area)
{
    int loX = WorldToGridX(self, area->m_lo[0]), loY = WorldToGridY(self, area->m_lo[1]);
    int hiX = WorldToGridX(self, area->m_hi[0]), hiY = WorldToGridY(self, area->m_hi[1]);
    for (int y = loY; y <= hiY; y++)
        for (int x = loX; x <= hiX; x++) self->m_cellCount[x + y * self->m_gridSizeX]++;
    return (hiY - loY + 1) * (hiX - loX + 1);
}

/* 180980: CNavAreaGrid_AllocateCells - between the passes: give each cell its range */
void CNavAreaGrid_AllocateCells(CNavAreaGrid *self, int entryCount)
{
    self->m_cellAreas = malloc(entryCount * sizeof(CNavArea *));
    memset(self->m_cellAreas, 0, entryCount * sizeof(CNavArea *));
    int first = 0;
    for (int y = 0; y < self->m_gridSizeY; y++)
        for (int x = 0; x < self->m_gridSizeX; x++) {
            int cell = x + y * self->m_gridSizeX;
            self->m_cellFirst[cell] = first;
            first += self->m_cellCount[cell];
            self->m_cellCount[cell] = 0;
        }
}

/* 180A00: CNavAreaGrid_AddNavArea - second pass: enter the area into its cells and the hash table */
void CNavAreaGrid_AddNavArea(CNavAreaGrid *self, CNavArea *area)
{
    int loX = WorldToGridX(self, area->m_lo[0]), loY = WorldToGridY(self, area->m_lo[1]);
    int hiX = WorldToGridX(self, area->m_hi[0]), hiY = WorldToGridY(self, area->m_hi[1]);
    for (int y = loY; y <= hiY; y++)
        for (int x = loX; x <= hiX; x++) {
            int cell = x + y * self->m_gridSizeX;
            self->m_cellAreas[self->m_cellFirst[cell] + self->m_cellCount[cell]++] = area;
        }
    CNavArea **bucket = &self->m_hashTable[area->m_id & 0xFF];
    area->m_prevHash = NULL;
    area->m_nextHash = *bucket;
    if (*bucket) (*bucket)->m_prevHash = area;
    *bucket = area;
    self->m_areaCount++;
}

/* 180B60: CNavAreaGrid_GetNavArea - the area immediately below the point */
CNavArea *CNavAreaGrid_GetNavArea(CNavAreaGrid *self, const float *pos, float beneathLimit)
{
    if (!self->m_cellAreas) return NULL;
    int cell = WorldToGridX(self, pos[0]) + WorldToGridY(self, pos[1]) * self->m_gridSizeX;
    CNavArea **areas = &self->m_cellAreas[self->m_cellFirst[cell]], *use = NULL;
    unsigned count = self->m_cellCount[cell];
    float useZ = -99999999.9f;
    vec3_t testPos;
    VectorSet(testPos, pos[0], pos[1], pos[2] + 5.0f);
    for (unsigned i = 0; i < count; i++) {
        CNavArea *area = areas[i];
        if (!CNavArea_IsOverlapping(area, testPos)) continue;
        /* the original stores z (fst) but compares the unrounded result with testPos (p4: cs_militia's real mesh,
         * a point within rounding of an area's height picked the area below) */
        xreal zx = CNavArea_GetZ(area, testPos);
        float z = zx;
        if (zx > testPos[2]) continue;                      /* above us */
        if ((xreal)pos[2] - beneathLimit > z) continue;     /* too far below */
        if (z > useZ) {
            use = area;
            useZ = z;
        }
    }
    return use;
}

/* 180CB0: CNavAreaGrid_GetNearestNavArea - anyZ: do not require that the area can be seen from the point */
CNavArea *CNavAreaGrid_GetNearestNavArea(CNavAreaGrid *self, const float *pos, bool anyZ)
{
    if (!self->m_cellAreas) return NULL;
    CNavArea *close = CNavAreaGrid_GetNavArea(self, pos, 120.0f);
    if (close) return close;

    float closeDistSq = 99999999.9f;
    vec3_t source;
    source[0] = pos[0];
    source[1] = pos[1];
    if (!GetGroundHeight(pos, &source[2], NULL)) return NULL;
    source[2] += HalfHumanHeight;
    for (CNavArea *area = TheNavAreaListBegin; area != TheNavAreaListEnd; area++) {
        vec3_t areaPos;
        CNavArea_GetClosestPointOnArea(area, source, areaPos);
        float distSq = ((xreal)areaPos[0] - source[0]) * ((xreal)areaPos[0] - source[0]) + ((xreal)areaPos[1] - source[1]) * ((xreal)areaPos[1] - source[1]) + ((xreal)areaPos[2] - source[2]) * ((xreal)areaPos[2] - source[2]);
        if (!(distSq < closeDistSq)) continue;
        if (!anyZ) {
            TraceResult result;
            vec3_t end;
            VectorSet(end, areaPos[0], areaPos[1], areaPos[2] + HalfHumanHeight);
            UTIL_TraceLine(source, end, ignore_monsters | ignore_glass, NULL, &result);
            if (result.flFraction != 1.0f) continue;
        }
        closeDistSq = distSq;
        close = area;
    }
    return close;
}
