/* nav_analysis_c2.c - what the bots work out about a map: hiding spots, sniper spots, spot encounters, approach areas
 * (decompiled from default.xbe; ReGameDLL nav_area.cpp) */
#include "nav_area_c2.h"
GLOBAL(int, m_nextHidingSpotID);                  /* 380710: HidingSpot::m_nextID */
GLOBAL(int, s_encounterMarker);                   /* 552B58 */
GLOBAL(int, s_cornerPosInit);                     /* 5C9220 */
enum { MAX_BLOCKED_AREAS = 256, MAX_APPROACH_AREAS = 16, MAX_APPROACH_PATH = 256 };

/* 17AF40: ApproachAreaAnalysisPrep - only areas of a good size are goals of the approach analysis */
void ApproachAreaAnalysisPrep(void)
{
    const float minSize = 200.0f;
    for (CNavArea *area = TheNavAreaListBegin; area != TheNavAreaListEnd; area++) {
        if (area->m_hi[0] - area->m_lo[0] < minSize || area->m_hi[1] - area->m_lo[1] < minSize) continue;
        PtrVector_PushBack(&goodSizedAreaList, area);
    }
}

/* inlined in the original */
void CleanupApproachAreaAnalysisPrep(void) { PtrVector_Destroy(&goodSizedAreaList); }

/* 17AFF0: DestroyHidingSpots */
void DestroyHidingSpots(void)
{
    for (CNavArea *area = TheNavAreaListBegin; area != TheNavAreaListEnd; area++) PtrVector_Destroy(HidingSpots(area));
    m_nextHidingSpotID = 0;
    for (void **spot = TheHidingSpotList.begin; spot != TheHidingSpotList.end; spot++)
        if (*spot) free(*spot);
    PtrVector_Destroy(&TheHidingSpotList);
}

/* 17B090: HidingSpot_Construct - for loading */
HidingSpot *HidingSpot_Construct(HidingSpot *self)
{
    VectorSet(self->m_pos, 0, 0, 0);
    self->m_id = 0;
    self->m_flags = 0;
    PtrVector_PushBack(&TheHidingSpotList, self);
    return self;
}

/* 17B130: HidingSpot_ConstructAt */
HidingSpot *HidingSpot_ConstructAt(HidingSpot *self, const float *pos, byte flags)
{
    VectorCopy(pos, self->m_pos);
    self->m_id = m_nextHidingSpotID++;
    self->m_flags = flags;
    PtrVector_PushBack(&TheHidingSpotList, self);
    return self;
}

static inline void AddCornerSpot(CNavArea *self, const float *pos)
{
    HidingSpot *spot = malloc(sizeof(HidingSpot));
    if (spot) HidingSpot_ConstructAt(spot, pos, IsHidingSpotInCover(pos) ? IN_COVER : 0);
    PtrVector_PushBack(HidingSpots(self), spot);
}

/* 17E1E0: CNavArea_ComputeHidingSpots - corners of the area that no neighbour is next to on both sides */
void CNavArea_ComputeHidingSpots(CNavArea *self)
{
    enum { CORNER_SIZE = 20 };
    const float offset = 12.5f;
    int cornerCount[NUM_CORNERS] = {0};
    vec3_t pos;
    if (self->m_attributeFlags & NAV_JUMP) return;          /* do not hide on a jump */

    for (int d = 0; d < NUM_DIRECTIONS; d++) {
        /* the part of this edge that is connected both ways */
        float lo = 999999.9f, hi = -999999.9f;
        int axis = d == NORTH || d == SOUTH ? 0 : 1;
        unsigned first = self->m_connectFirst[d], last = first + self->m_connectCount[d];
        for (unsigned i = first; i < last; i++) {
            CNavArea *adj = TheNavConnections[i];
            if (!CNavArea_IsConnected(adj, self, OppositeDirection(d)) || (adj->m_attributeFlags & NAV_JUMP)) continue;
            if (adj->m_lo[axis] < lo) lo = adj->m_lo[axis];
            if (adj->m_hi[axis] > hi) hi = adj->m_hi[axis];
        }
        static const struct { int lo, hi; } corners[NUM_DIRECTIONS] = {{NORTH_WEST, NORTH_EAST}, {NORTH_EAST, SOUTH_EAST}, {SOUTH_WEST, SOUTH_EAST}, {NORTH_WEST, SOUTH_WEST}};
        if ((xreal)lo - self->m_lo[axis] >= CORNER_SIZE) cornerCount[corners[d].lo]++;
        if ((xreal)self->m_hi[axis] - hi >= CORNER_SIZE) cornerCount[corners[d].hi]++;
    }

    static const struct { int corner; float x, y; } spots[NUM_CORNERS] = {{NORTH_WEST, 1, 1}, {NORTH_EAST, -1, 1}, {SOUTH_WEST, 1, -1}, {SOUTH_EAST, -1, -1}};
    for (int i = 0; i < NUM_CORNERS; i++) {
        if (cornerCount[spots[i].corner] != 2) continue;
        const float *corner = CNavArea_GetCorner(self, spots[i].corner);
        VectorSet(pos, corner[0] + spots[i].x * offset, corner[1] + spots[i].y * offset, corner[2]);
        if (i == 0 || !CNavArea_IsHidingSpotCollision(self, pos)) AddCornerSpot(self, pos);
    }
}

/* 17E7C0: HidingSpot_ClassifySniperSpot - how much of the map can be seen far away from here? */
void HidingSpot_ClassifySniperSpot(HidingSpot *spot)
{
    const float minSniperRangeSq = 1000.0f * 1000.0f;
    vec3_t eye, walkable;
    float farthestRangeSq = 0, loX = 0, loY = 0, hiX = 0, hiY = 0;
    bool found = false;
    TraceResult result;
    VectorSet(eye, spot->m_pos[0], spot->m_pos[1], spot->m_pos[2] + EYE_HEIGHT);
    for (CNavArea *area = TheNavAreaListBegin; area != TheNavAreaListEnd; area++) {
        xreal y = (xreal)area->m_lo[1] + 12.5f;
        for (walkable[1] = y; y < area->m_hi[1]; y = (xreal)walkable[1] + 25.0f, walkable[1] = y) {
            xreal x = (xreal)area->m_lo[0] + 12.5f;
            for (walkable[0] = x; x < area->m_hi[0]; x = (xreal)walkable[0] + 25.0f, walkable[0] = x) {
                walkable[2] = CNavArea_GetZ(area, walkable) + EYE_HEIGHT;
                UTIL_TraceLine(eye, walkable, ignore_monsters | ignore_glass, NULL, &result);
                if (result.flFraction != 1.0f || result.fStartSolid) continue;
                xreal dx = (xreal)eye[0] - walkable[0], dy = (xreal)eye[1] - walkable[1], dz = (xreal)eye[2] - walkable[2];
                xreal rangeSq = dz * dz + dy * dy + dx * dx;
                if (!(rangeSq > farthestRangeSq)) continue;
                farthestRangeSq = rangeSq;
                if (!(rangeSq >= minSniperRangeSq)) continue;
                if (!found) {
                    loX = hiX = walkable[0];
                    loY = hiY = walkable[1];
                    found = true;
                } else {
                    if (walkable[0] < loX) loX = walkable[0];
                    if (walkable[0] > hiX) hiX = walkable[0];
                    if (walkable[1] < loY) loY = walkable[1];
                    if (walkable[1] > hiY) hiY = walkable[1];
                }
            }
        }
    }
    if (!found) return;
    if (((xreal)hiY - loY) * ((xreal)hiX - loX) >= 200.0f * 200.0f || farthestRangeSq >= 1500.0f * 1500.0f) spot->m_flags |= IDEAL_SNIPER_SPOT;
    else spot->m_flags |= GOOD_SNIPER_SPOT;
}

/* 17EA60: CNavArea_AddSpotEncounters - the hiding spots in cover that come into sight on the way through this area */
void CNavArea_AddSpotEncounters(CNavArea *self, CNavArea *from, int fromDir, CNavArea *to, int toDir)
{
    const float stepSize = 25.0f, seeSpotRange = 2000.0f;
    SpotEncounter e;
    TraceResult result;
    vec3_t dir;
    float halfWidth;
    e.m_spotListBegin = e.m_spotListEnd = e.m_spotListCap = NULL;
    e.m_from = from;
    e.m_to = to;
    e.m_fromDir = fromDir;
    e.m_toDir = toDir;
    CNavArea_ComputePortal(self, to, toDir, e.m_pathTo, &halfWidth);
    CNavArea_ComputePortal(self, from, fromDir, e.m_pathFrom, &halfWidth);
    e.m_pathFrom[2] = CNavArea_GetZ(from, e.m_pathFrom) + EYE_HEIGHT;
    e.m_pathTo[2] = CNavArea_GetZ(to, e.m_pathTo) + EYE_HEIGHT;
    VectorSubtract(e.m_pathTo, e.m_pathFrom, dir);
    float length = Vector_NormalizeInPlace(dir), along = 0;

    s_encounterMarker++;                                    /* every spot counts once */
    for (bool done = false; !done; along += stepSize) {
        if (along >= length) {
            along = length;
            done = true;
        }
        float dz = dir[2] * along;
        vec3_t pos = {(xreal)dir[0] * along + e.m_pathFrom[0], (xreal)dir[1] * along + e.m_pathFrom[1], (xreal)dz + e.m_pathFrom[2]};
        for (HidingSpot **p = (HidingSpot **)TheHidingSpotList.begin; p != (HidingSpot **)TheHidingSpotList.end; p++) {
            HidingSpot *spot = *p;
            vec3_t delta, spotEye;
            if (!(spot->m_flags & IN_COVER) || spot->m_marker == s_encounterMarker) continue;
            delta[0] = spot->m_pos[0] - pos[0];
            delta[1] = spot->m_pos[1] - pos[1];
            xreal eyeZ = (xreal)spot->m_pos[2] + EYE_HEIGHT, z = eyeZ - pos[2];
            delta[2] = z;
            if (z * delta[2] + (xreal)delta[1] * delta[1] + (xreal)delta[0] * delta[0] > seeSpotRange * seeSpotRange) continue;
            VectorSet(spotEye, spot->m_pos[0], spot->m_pos[1], eyeZ);
            UTIL_TraceLine(pos, spotEye, ignore_monsters | ignore_glass, NULL, &result);
            if (result.flFraction != 1.0f) continue;

            /* only spots to our side when we first see them; those ahead we have had in view all the time */
            Vector_NormalizeInPlace(delta);
            xreal dot = (xreal)dir[2] * delta[2] + (xreal)dir[1] * delta[1] + (xreal)dir[0] * delta[0];
            if (dot < 0.7071f && dot > -0.7071f && along > 0) {
                SpotOrder order = {(xreal)along / length, spot};
                SpotVector_PushBack(SpotOrders(&e), &order);
            }
            spot->m_marker = s_encounterMarker;
        }
    }
    SpotEncounterVector_PushBack(SpotEncounters(self), &e);
    if (e.m_spotListBegin) free(e.m_spotListBegin);
}

/* 17EDB0: CNavArea_ComputeSpotEncounters - for every way through this area */
void CNavArea_ComputeSpotEncounters(CNavArea *self)
{
    SpotEncounterVector_Clear(SpotEncounters(self));
    if (cv_bot_quicksave.value > 0) return;
    for (int fromDir = 0; fromDir < NUM_DIRECTIONS; fromDir++) {
        unsigned fromEnd = self->m_connectFirst[fromDir] + self->m_connectCount[fromDir];
        for (unsigned from = self->m_connectFirst[fromDir]; from < fromEnd; from++)
            for (int toDir = 0; toDir < NUM_DIRECTIONS; toDir++) {
                unsigned toEnd = self->m_connectFirst[toDir] + self->m_connectCount[toDir];
                for (unsigned to = self->m_connectFirst[toDir]; to < toEnd; to++)
                    if (to != from) CNavArea_AddSpotEncounters(self, TheNavConnections[from], fromDir, TheNavConnections[to], toDir);
            }
    }
}

/* 17FE50: CNavArea_ComputeApproachAreas - the areas from which enemies come into sight of this one */
void CNavArea_ComputeApproachAreas(CNavArea *self)
{
    vec3_t eye;
    CNavArea *path[MAX_APPROACH_PATH];
    self->m_approachCount = 0;
    if (cv_bot_quicksave.value > 0) return;
    VectorCopy(self->m_center, eye);
    if (!GetGroundHeight(eye, &eye[2], NULL)) return;
    eye[2] += self->m_attributeFlags & NAV_CROUCH ? 0.9f * 36.0f : 0.9f * 72.0f;

    for (void **far = goodSizedAreaList.begin; far != goodSizedAreaList.end; far++) {
        CNavArea *farArea = *far;
        BlockedIDCount = 0;
        if (IsAreaVisibleFrom(eye, farArea)) continue;
        /* the first area hidden from us on the way there: block it and look for another way */
        if (!NavAreaBuildPath(self, farArea, NULL, NULL, NULL)) continue;
        while (self->m_approachCount < MAX_APPROACH_AREAS) {
            int count = 0, i;
            for (CNavArea *area = farArea; area; area = area->m_parent) count++;
            if (count > MAX_APPROACH_PATH) count = MAX_APPROACH_PATH;
            i = count;
            for (CNavArea *area = farArea; i && area; area = area->m_parent) path[--i] = area;

            for (i = 1; i < count; i++)
                if (!IsAreaVisibleFrom(eye, path[i])) break;
            if (i < count) {
                if (BlockedIDCount == MAX_BLOCKED_AREAS) {
                    CONSOLE_ECHO("Overflow computing approach areas for area #%d.\n", self->m_id);
                    return;
                }
                int block = path[i] == farArea ? i - 1 : i;
                BlockedID[BlockedIDCount++] = path[block]->m_id;
                if (block > 0) {
                    /* remember where they come from, if it is a new place */
                    int a;
                    for (a = 0; a < self->m_approachCount; a++)
                        if (self->m_approach[a].here == path[block - 1]) break;
                    if (a == self->m_approachCount) {
                        ApproachInfo *info = &self->m_approach[self->m_approachCount++];
                        info->prev = block >= 2 ? path[block - 2] : NULL;
                        info->here = path[block - 1];
                        info->prevToHereHow = path[block - 1]->m_parentHow;
                        info->next = path[block];
                        info->hereToNextHow = path[block]->m_parentHow;
                    }
                }
            }
            if (!NavAreaBuildPath(self, farArea, NULL, NULL, NULL)) break;
        }
    }
}

static inline void DrawLine(const float *a, const float *b, int life, int r, int g, int bl) { UTIL_DrawBeamPoints(a[0], a[1], a[2], b[0], b[1], b[2], life, r, g, bl); }

/* 17D980: CNavArea_Draw - the outline of the area and its attributes */
void CNavArea_Draw(CNavArea *self, byte red, byte green, byte blue, int duration)
{
    const float border = 2.0f, size = 8.0f;
    vec3_t nw, ne, sw, se;
    VectorSet(nw, self->m_lo[0] + border, self->m_lo[1] + border, self->m_lo[2] + cv_bot_nav_zdraw.value);
    VectorSet(se, self->m_hi[0] - border, self->m_hi[1] - border, self->m_hi[2] + cv_bot_nav_zdraw.value);
    VectorSet(ne, self->m_hi[0] - border, self->m_lo[1] + border, self->m_neZ + cv_bot_nav_zdraw.value);
    VectorSet(sw, self->m_lo[0] + border, self->m_hi[1] - border, self->m_swZ + cv_bot_nav_zdraw.value);
    DrawLine(nw, ne, duration, red, green, blue);
    DrawLine(ne, se, duration, red, green, blue);
    DrawLine(se, sw, duration, red, green, blue);
    DrawLine(sw, nw, duration, red, green, blue);
    if (self->m_attributeFlags & NAV_CROUCH) DrawLine(nw, se, duration, red, green, blue);
    if (self->m_attributeFlags & NAV_JUMP) {
        DrawLine(nw, se, duration, red, green, blue);
        DrawLine(ne, sw, duration, red, green, blue);
    }
    const float *c = self->m_center;
    float z = c[2] + cv_bot_nav_zdraw.value;
    vec3_t north = {c[0], c[1] - size, z}, south = {c[0], c[1] + size, z}, west = {c[0] - size, c[1], z}, east = {c[0] + size, c[1], z};
    if (self->m_attributeFlags & NAV_PRECISE) {
        DrawLine(north, south, duration, red, green, blue);
        DrawLine(west, east, duration, red, green, blue);
    }
    if (self->m_attributeFlags & NAV_NO_JUMP) {
        DrawLine(north, east, duration, red, green, blue);
        DrawLine(east, south, duration, red, green, blue);
        DrawLine(south, west, duration, red, green, blue);
        DrawLine(west, north, duration, red, green, blue);
    }
}

/* 17F5F0: CNavArea_DrawConnectedAreas - the area, its neighbours and arrows to them; in a random order, as not all beams can be shown */
void CNavArea_DrawConnectedAreas(CNavArea *self)
{
    if (!gpGlobals || !UTIL_PlayerByIndex(1)) return;
    CNavArea_Draw(self, 255, 255, 0, 3);
    CNavArea_DrawHidingSpots(self);
    int dirSet[NUM_DIRECTIONS] = {NORTH, EAST, SOUTH, WEST};
    for (int i = 0; i < 3; i++) {
        int a = g_engfuncs.pfnRandomLong(0, 3), b = a + 1 < NUM_DIRECTIONS ? a + 1 : 0, tmp = dirSet[a];
        dirSet[a] = dirSet[b];
        dirSet[b] = tmp;
    }
    for (int i = 0; i < NUM_DIRECTIONS; i++) {
        int dir = dirSet[i], count = self->m_connectCount[dir];
        for (int k = 0; k < count; k++) {
            CNavArea *adj = (unsigned)k < (unsigned)self->m_connectCount[dir] ? TheNavConnections[self->m_connectFirst[dir] + k] : NULL;
            vec3_t from, to, hook, drawTo;
            float halfWidth;
            CNavArea_Draw(adj, 255, 0, 0, 3);
            CNavArea_DrawHidingSpots(adj);
            CNavArea_ComputePortal(self, adj, dir, hook, &halfWidth);
            VectorCopy(hook, from);
            VectorCopy(hook, to);
            int axis = dir == NORTH || dir == SOUTH ? 1 : 0;
            float back = dir == NORTH || dir == WEST ? 5.0f : -5.0f;
            from[axis] = hook[axis] + back;
            to[axis] = hook[axis] - back;
            from[2] = CNavArea_GetZ(self, from) + cv_bot_nav_zdraw.value;
            to[2] = CNavArea_GetZ(adj, to) + cv_bot_nav_zdraw.value;
            CNavArea_GetClosestPointOnArea(adj, to, drawTo);
            DrawLine(from, drawTo, 3, 0, CNavArea_IsConnected(adj, self, OppositeDirection(dir)) ? 255 : 0, 255);   /* blue: one way */
        }
    }
}

/* --- std::vector<SpotEncounter>; an encounter owns its list of spots */
static void SpotEncounter_CopyConstruct(SpotEncounter *self, const SpotEncounter *from)
{
    self->m_from = from->m_from;
    self->m_to = from->m_to;
    self->m_fromDir = from->m_fromDir;
    self->m_toDir = from->m_toDir;
    VectorCopy(from->m_pathFrom, self->m_pathFrom);
    VectorCopy(from->m_pathTo, self->m_pathTo);
    int count = from->m_spotListBegin ? from->m_spotListEnd - from->m_spotListBegin : 0;
    self->m_spotListBegin = self->m_spotListEnd = self->m_spotListCap = NULL;
    if (!count) return;
    self->m_spotListBegin = malloc(count * sizeof(SpotOrder));
    self->m_spotListEnd = self->m_spotListCap = self->m_spotListBegin + count;
    for (int i = 0; i < count; i++) self->m_spotListBegin[i] = from->m_spotListBegin[i];
}

/* 17BB90: SpotEncounter_Destroy */
void SpotEncounter_Destroy(SpotEncounter *self)
{
    if (self->m_spotListBegin) free(self->m_spotListBegin);
    self->m_spotListBegin = self->m_spotListEnd = self->m_spotListCap = NULL;
}

/* 1812A0: SpotEncounterVector_Clear */
void SpotEncounterVector_Clear(SpotEncounterVector *self)
{
    if (self->begin) {
        for (SpotEncounter *e = self->begin; e != self->end; e++) SpotEncounter_Destroy(e);
        if (self->begin) free(self->begin);
    }
    self->begin = self->end = self->cap = NULL;
}

/* copies the elements to a new block of the given size */
static SpotEncounter *MoveTo(SpotEncounterVector *self, SpotEncounter *block)
{
    SpotEncounter *to = block;
    for (SpotEncounter *e = self->begin; e != self->end; e++) SpotEncounter_CopyConstruct(to++, e);
    return to;
}
static void FreeElements(SpotEncounterVector *self)
{
    if (!self->begin) return;
    for (SpotEncounter *e = self->begin; e != self->end; e++) SpotEncounter_Destroy(e);
    free(self->begin);
}

/* 180F20: SpotEncounterVector_Reserve */
void SpotEncounterVector_Reserve(SpotEncounterVector *self, unsigned count)
{
    if ((unsigned)(self->begin ? self->cap - self->begin : 0) >= count) return;
    SpotEncounter *block = malloc(count * sizeof(SpotEncounter)), *end = MoveTo(self, block);
    FreeElements(self);
    self->begin = block;
    self->end = end;
    self->cap = block + count;
}

/* 181060: SpotEncounterVector_PushBack */
void SpotEncounterVector_PushBack(SpotEncounterVector *self, const SpotEncounter *value)
{
    int size = self->begin ? self->end - self->begin : 0, cap = self->begin ? self->cap - self->begin : 0;
    if (size < cap) {
        SpotEncounter_CopyConstruct(self->end++, value);
        return;
    }
    SpotEncounter copy;
    SpotEncounter_CopyConstruct(&copy, value);
    cap += cap / 2;
    if (cap < size + 1) cap = size + 1;
    SpotEncounter *block = malloc(cap * sizeof(SpotEncounter)), *end = MoveTo(self, block);
    SpotEncounter_CopyConstruct(end, &copy);
    FreeElements(self);
    self->begin = block;
    self->end = end + 1;
    self->cap = block + cap;
    SpotEncounter_Destroy(&copy);
}
