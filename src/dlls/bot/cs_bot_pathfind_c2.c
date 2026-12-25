/* cs_bot_pathfind_c2.c - CCSBot, computing and following paths (decompiled from default.xbe; ReGameDLL cs_bot_pathfind.cpp) */
#include "cs_bot_c2.h"
#define JumpCrouchHeight 58.0f
enum { MAX_PATH_LENGTH = 256 };

/* 188040: Vector2D_IsLengthGreaterThan */
bool Vector2D_IsLengthGreaterThan(const float *self, float length) { return (xreal)length * length < (xreal)self[0] * self[0] + (xreal)self[1] * self[1]; }

/* 188070: AngleDifference */
float AngleDifference(float a, float b)
{
    xreal diff = (xreal)a - b;
    while (diff > 180.0f) diff -= 360.0f;
    while (diff < -180.0f) diff += 360.0f;
    return diff;
}

/* 1880D0: AnglesAreEqual */
bool AnglesAreEqual(float a, float b, float tolerance) { return fabs_(AngleDifference(a, b)) < tolerance; }

/* 188100: IsWalkableTraceLineClear - trace that passes breakable things and (optionally) doors; normal gets that of the obstacle */
bool IsWalkableTraceLineClear(const float *from, const float *to, float *normal, bool walkThroughDoors)
{
    TraceResult result;
    edict_t *ignore = NULL;
    vec3_t useFrom, dir;
    VectorCopy(from, useFrom);
    for (;;) {
        NavTraceLine(useFrom, to, ignore, &result);
        if (result.flFraction == 1.0f) return true;
        entvars_t *hit = result.pHit ? VARS(result.pHit) : NULL;
        const char *name = STRING(hit->classname);
        bool isDoor = FStrEq(name, "func_door") || FStrEq(name, "func_door_rotating");
        if (!(isDoor ? walkThroughDoors : FStrEq(name, "func_breakable") && hit->takedamage == 1.0f)) {
            if (normal) VectorCopy(result.vecPlaneNormal, normal);
            return false;
        }
        /* start again just behind it */
        ignore = result.pHit;
        VectorSubtract(to, from, dir);
        Vector_NormalizeInPlace(dir);
        for (int i = 0; i < 3; i++) useFrom[i] = (xreal)dir[i] * 5.0f + result.vecEndPos[i];
    }
}

/* 188300: CCSBot_ComputePathPositions - the points we move between, from the areas of the path */
bool CCSBot_ComputePathPositions(CCSBot *self)
{
    if (!self->m_pathLength) return false;
    /* start in the first area's centre */
    VectorCopy(PathArea(self, 0)->m_center, self->m_path[0].pos);
    self->m_path[0].ladder = NULL;
    self->m_path[0].how = NUM_TRAVERSE_TYPES;

    for (int i = 1; i < self->m_pathLength; i++) {
        CNavArea *fromArea = self->m_path[i - 1].area, *toArea = self->m_path[i].area;
        ConnectInfo *to = &self->m_path[i];
        if (to->how <= GO_WEST) {
            /* walk along the floor to the next area; aim a bit into it */
            to->ladder = NULL;
            CNavArea_ComputeClosestPointInPortal(fromArea, toArea, to->how, self->m_path[i - 1].pos, to->pos);
            AddDirectionVector(to->pos, to->how, 5.0f);
            to->pos[2] = CNavArea_GetZ(fromArea, to->pos);

            /* a one-way connection is a drop: add a point past the edge so that we do not hang on it */
            if (!CNavArea_IsConnected(toArea, fromArea, NUM_DIRECTIONS)) {
                float dir[2];
                DirectionToVector2D(to->how, dir);
                xreal pushX = (xreal)dir[0] * 25.0f;
                float pushY = dir[1] * 25.0f;
                to->pos[0] = pushX + to->pos[0];
                to->pos[1] = (xreal)pushY + to->pos[1];
                if (self->m_pathLength < MAX_PATH_LENGTH - 1) {
                    for (int k = self->m_pathLength; k > i; k--) self->m_path[k] = self->m_path[k - 1];
                    self->m_pathLength++;
                    i++;
                    self->m_path[i].pos[0] = pushX + to->pos[0];
                    self->m_path[i].pos[1] = (xreal)pushY + to->pos[1];
                    self->m_path[i].pos[2] = CNavArea_GetZ(toArea, self->m_path[i].pos);
                }
            }
        } else if (to->how == GO_LADDER_UP || to->how == GO_LADDER_DOWN) {
            /* find the ladder; its point is in front of the end we get on at */
            LadderList *list = &fromArea->m_ladder[to->how == GO_LADDER_UP ? LADDER_UP : LADDER_DOWN];
            CNavLadder *ladder = NULL;
            for (void **p = list->begin; p != list->end; p++) {
                CNavLadder *l = *p;
                if (to->how == GO_LADDER_UP ? l->m_topForwardArea == toArea || l->m_topLeftArea == toArea || l->m_topRightArea == toArea : l->m_bottomArea == toArea) {
                    ladder = l;
                    break;
                }
            }
            if (!ladder) {
                CBot_PrintIfWatched(self, "ERROR: Can't find ladder in path\n");
                return false;
            }
            to->ladder = ladder;
            if (to->how == GO_LADDER_UP) {
                VectorCopy(ladder->m_bottom, to->pos);
                AddDirectionVector(to->pos, ladder->m_dir, 32.0f);
            } else {
                VectorCopy(ladder->m_top, to->pos);
                AddDirectionVector(to->pos, OppositeDirection(ladder->m_dir), 32.0f);
            }
        }
    }
    return true;
}

static inline edict_t *LadderEdict(const CNavLadder *ladder) { return ENT(ladder->m_entity->pev); }

/* 188770: CCSBot_SetupLadderMovement - if the current path segment is a ladder, begin to use it */
void CCSBot_SetupLadderMovement(CCSBot *self)
{
    if (self->m_pathIndex < 1 || !self->m_pathLength) return;
    const ConnectInfo *info = &self->m_path[self->m_pathIndex];
    const CNavLadder *ladder = info->ladder;
    if (!ladder) return;

    self->m_spotEncounter = NULL;
    self->m_areaEnteredTimestamp = gpGlobals->time;
    self->m_pathLadder = ladder;
    self->m_pathLadderTimestamp = gpGlobals->time;
    if (info->how == GO_LADDER_UP) {
        self->m_pathLadderState = APPROACH_ASCENDING_LADDER;
        self->m_pathLadderFaceIn = true;
        CBot_PrintIfWatched(self, "APPROACH_ASCENDING_LADDER\n");
        VectorCopy(ladder->m_bottom, self->m_goalPosition);
        AddDirectionVector(self->m_goalPosition, ladder->m_dir, 32.0f);
        self->m_lookAheadAngle = DirectionToAngle(OppositeDirection(ladder->m_dir));
        return;
    }
    /* go down: face out if there is room behind the ladder's top */
    TraceResult result;
    VectorCopy(ladder->m_top, self->m_goalPosition);
    AddDirectionVector(self->m_goalPosition, OppositeDirection(ladder->m_dir), 32.0f);
    NavTraceLine(ladder->m_top, self->m_goalPosition, LadderEdict(ladder), &result);
    self->m_pathLadderState = APPROACH_DESCENDING_LADDER;
    if (result.flFraction == 1.0f) {
        CBot_PrintIfWatched(self, "APPROACH_DESCENDING_LADDER (face out)\n");
        self->m_pathLadderFaceIn = false;
        self->m_lookAheadAngle = DirectionToAngle(ladder->m_dir);
    } else {
        CBot_PrintIfWatched(self, "APPROACH_DESCENDING_LADDER (face in)\n");
        self->m_pathLadderFaceIn = true;
        self->m_lookAheadAngle = DirectionToAngle(OppositeDirection(ladder->m_dir));
        VectorCopy(ladder->m_top, self->m_goalPosition);
        AddDirectionVector(self->m_goalPosition, ladder->m_dir, 16.0f);
    }
}

/* 1889A0: CCSBot_ComputeLadderEndpoint - the height at which we leave the ladder; ladders can be blocked */
void CCSBot_ComputeLadderEndpoint(CCSBot *self, bool isAscending)
{
    TraceResult result;
    const CNavLadder *ladder = self->m_pathLadder;
    const float *from = isAscending ? ladder->m_bottom : ladder->m_top, *to = isAscending ? ladder->m_top : ladder->m_bottom;
    vec3_t start;
    VectorSet(start, from[0], from[1], self->pev->origin[2]);
    NavTraceLine(start, to, LadderEdict(ladder), &result);
    if (result.flFraction == 1.0f) self->m_pathLadderEnd = to[2];
    else self->m_pathLadderEnd = ((xreal)to[2] - start[2]) * result.flFraction + start[2];
}

static inline void SetLadderState(CCSBot *self, int state, const char *name)
{
    self->m_pathLadderState = state;
    CBot_PrintIfWatched(self, name);
}
static inline bool GiveUpLadder(CCSBot *self)
{
    DestroyPath(self);
    V_CBot_Run(self);
    return false;
}
/* let go of the ladder and walk into the destination area */
static inline void MoveToDestinationBelow(CCSBot *self)
{
    self->m_pathLadderState = MOVE_TO_DESTINATION;
    CNavArea_GetClosestPointOnArea(PathArea(self, self->m_pathIndex), self->m_pathLadder->m_bottom, self->m_goalPosition);
    AddDirectionVector(self->m_goalPosition, self->m_pathLadder->m_dir, 16.0f);
    CBot_PrintIfWatched(self, "MOVE_TO_DESTINATION\n");
}
static inline bool IsAtBottom(CCSBot *self) { return (xreal)self->m_pathLadder->m_bottom[2] + HalfHumanHeight >= FeetZ(self); }

/* are we in front of the ladder (side 1) or behind it (side -1), on its centre line and close to the goal? */
static inline bool IsLinedUp(const CNavLadder *ladder, const float *d, int side)
{
    xreal along = (xreal)d[1] * ladder->m_dirVector[1] + (xreal)d[0] * ladder->m_dirVector[0];
    if (!(side > 0 ? along > 0 : along < 0)) return false;
    if (!(fabs_((xreal)ladder->m_dirVector[0] * d[1] - (xreal)ladder->m_dirVector[1] * d[0]) < 10.0f)) return false;
    return Length2D(d) < 25.0f;
}
static inline bool IsFacing(CCSBot *self, const float *pos)
{
    vec3_t to, ideal;
    VectorSubtract(pos, self->pev->origin, to);
    UTIL_VecToAngles(ideal, to);
    return AnglesAreEqual(self->pev->v_angle[YAW], ideal[YAW], 5.0f);
}

/* 188AE0: CCSBot_UpdateLadderMovement - returns true while we use a ladder */
bool CCSBot_UpdateLadderMovement(CCSBot *self)
{
    const CNavLadder *ladder = self->m_pathLadder;
    if (!ladder) return false;

    /* check for timeout, or if we are stuck where we should be moving */
    const char *giveUp = NULL;
    if (gpGlobals->time - self->m_pathLadderTimestamp > 10.0f) giveUp = "Ladder timeout!\n";
    else
        switch (self->m_pathLadderState) {
        case APPROACH_ASCENDING_LADDER:
        case APPROACH_DESCENDING_LADDER:
        case ASCEND_LADDER:
        case DESCEND_LADDER:
        case DISMOUNT_ASCENDING_LADDER:
        case MOVE_TO_DESTINATION:
            if (self->m_isStuck) giveUp = "Giving up ladder - stuck\n";
        }
    if (giveUp) {
        CBot_PrintIfWatched(self, giveUp);
        V_CBot_Jump(self, true);
        CCSBot_Wiggle(self);
        CCSBot_ResetStuckMonitor(self);
        return GiveUpLadder(self);
    }
    CCSBot_ResetStuckMonitor(self);

    /* fell off or got pushed away */
    if (self->m_pathLadderState >= MOUNT_ASCENDING_LADDER && self->m_pathLadderState <= DESCEND_LADDER) {
        float away[2] = {ladder->m_top[0] - self->pev->origin[0], ladder->m_top[1] - self->pev->origin[1]};
        if (Vector2D_IsLengthGreaterThan(away, 200.0f)) {
            CBot_PrintIfWatched(self, "Missed ladder\n");
            V_CBot_Jump(self, true);
            return GiveUpLadder(self);
        }
    }
    self->m_areaEnteredTimestamp = gpGlobals->time;         /* no timeout of the area while on the ladder */

    switch (self->m_pathLadderState) {
    case APPROACH_ASCENDING_LADDER: {
        float d[2] = {self->pev->origin[0] - self->m_goalPosition[0], self->pev->origin[1] - self->m_goalPosition[1]};
        bool approached = IsLinedUp(ladder, d, -1);
        if (Vector2D_IsLengthLessThan(d, 50.0f)) {
            V_CBot_Walk(self);
            V_CBot_StandUp(self);
        }
        if (CBasePlayer_IsOnLadder(self)) {
            SetLadderState(self, ASCEND_LADDER, "ASCEND_LADDER\n");
            CCSBot_ComputeLadderEndpoint(self, true);
        } else if (approached) SetLadderState(self, FACE_ASCENDING_LADDER, "FACE_ASCENDING_LADDER\n");
        else CCSBot_MoveTowardsPosition(self, self->m_goalPosition);
        return true;
    }
    case APPROACH_DESCENDING_LADDER: {
        if (IsAtBottom(self)) {
            CBot_PrintIfWatched(self, "Fell from ladder.\n");
            MoveToDestinationBelow(self);
            return true;
        }
        float d[2] = {self->pev->origin[0] - self->m_goalPosition[0], self->pev->origin[1] - self->m_goalPosition[1]};
        bool approached = IsLinedUp(ladder, d, 1);
        /* walk near the edge, unless we come from behind the ladder */
        if (ladder->m_topBehindArea != self->m_lastKnownArea && !self->m_isCrouching && Vector2D_IsLengthLessThan(d, 150.0f)) V_CBot_Walk(self);
        if (CBasePlayer_IsOnLadder(self)) {
            self->m_pathLadderState = DESCEND_LADDER;
            V_CBot_Run(self);
            CBot_PrintIfWatched(self, "DESCEND_LADDER\n");
            CCSBot_ComputeLadderEndpoint(self, false);
        } else if (approached) SetLadderState(self, FACE_DESCENDING_LADDER, "FACE_DESCENDING_LADDER\n");
        else CCSBot_MoveTowardsPosition(self, self->m_goalPosition);
        return true;
    }
    case FACE_ASCENDING_LADDER:
        if (IsFacing(self, ladder->m_bottom)) {
            V_CBot_Run(self);
            CCSBot_ResetStuckMonitor(self);
            SetLadderState(self, MOUNT_ASCENDING_LADDER, "MOUNT_ASCENDING_LADDER\n");
        }
        return true;

    case FACE_DESCENDING_LADDER:
        if (IsFacing(self, ladder->m_top)) {
            CCSBot_ResetStuckMonitor(self);
            SetLadderState(self, MOUNT_DESCENDING_LADDER, "MOUNT_DESCENDING_LADDER\n");
        }
        return true;

    case MOUNT_ASCENDING_LADDER:
        if (CBasePlayer_IsOnLadder(self)) {
            SetLadderState(self, ASCEND_LADDER, "ASCEND_LADDER\n");
            CCSBot_ComputeLadderEndpoint(self, true);
        }
        V_CBot_MoveForward(self);
        return true;

    case MOUNT_DESCENDING_LADDER:
        if (IsAtBottom(self)) {
            CBot_PrintIfWatched(self, "Fell from ladder.\n");
            MoveToDestinationBelow(self);
            return true;
        }
        if (CBasePlayer_IsOnLadder(self)) {
            SetLadderState(self, DESCEND_LADDER, "DESCEND_LADDER\n");
            CCSBot_ComputeLadderEndpoint(self, false);
        }
        V_CBot_MoveForward(self);
        return true;

    case ASCEND_LADDER: {
        V_CBot_Run(self);
        CNavArea *area = PathArea(self, self->m_pathIndex);
        if (area->m_attributeFlags & NAV_CROUCH) V_CBot_Crouch(self);       /* the ladder leads into a duct */
        if (FeetZ(self) >= self->m_pathLadderEnd) {
            SetLadderState(self, DISMOUNT_ASCENDING_LADDER, "DISMOUNT_ASCENDING_LADDER\n");
            if (area == ladder->m_topForwardArea) self->m_pathLadderDismountDir = FORWARD;
            else if (area == ladder->m_topLeftArea) self->m_pathLadderDismountDir = LEFT;
            else if (area == ladder->m_topRightArea) self->m_pathLadderDismountDir = RIGHT;
            self->m_pathLadderDismountTimestamp = gpGlobals->time;
        } else if (!CBasePlayer_IsOnLadder(self)) {
            DestroyPath(self);
            return false;
        }
        V_CBot_MoveForward(self);
        return true;
    }
    case DESCEND_LADDER:
        V_CBot_Run(self);
        if (!CBasePlayer_IsOnLadder(self) || (xreal)self->m_pathLadderEnd + HalfHumanHeight >= FeetZ(self)) MoveToDestinationBelow(self);
        V_CBot_MoveForward(self);
        return true;

    case DISMOUNT_ASCENDING_LADDER:
        if (gpGlobals->time - self->m_pathLadderDismountTimestamp >= 0.4f) {
            self->m_pathLadderState = MOVE_TO_DESTINATION;
            CNavArea_GetClosestPointOnArea(PathArea(self, self->m_pathIndex), self->pev->origin, self->m_goalPosition);
            CBot_PrintIfWatched(self, "MOVE_TO_DESTINATION\n");
        }
        /* the direction is seen facing the ladder */
        switch (self->m_pathLadderDismountDir) {
        case FORWARD:
            if (self->m_pathLadderFaceIn) V_CBot_MoveForward(self);
            else V_CBot_MoveBackward(self);
            break;
        case LEFT:
            if (self->m_pathLadderFaceIn) V_CBot_StrafeLeft(self);
            else V_CBot_StrafeRight(self);
            break;
        case RIGHT:
            if (self->m_pathLadderFaceIn) V_CBot_StrafeRight(self);
            else V_CBot_StrafeLeft(self);
            break;
        }
        return true;

    case MOVE_TO_DESTINATION:
        if (CNavArea_Contains(PathArea(self, self->m_pathIndex), self->pev->origin)) {
            CBot_PrintIfWatched(self, "Ladder traversed.\n");
            self->m_pathLadder = NULL;
            CCSBot_SetPathIndex(self, self->m_pathIndex + 1);
            return false;
        }
        CCSBot_MoveTowardsPosition(self, self->m_goalPosition);
        return true;
    }
    return true;
}

/* 189430: CCSBot_FindOurPositionOnPath - closest point of the path that we can walk to; returns the index before it (-1: none).
 * local: only look near our current path index */
int CCSBot_FindOurPositionOnPath(CCSBot *self, float *close, bool local)
{
    vec3_t feet, eyes, along, toFeet, pos, probe;
    if (!self->m_pathLength) return -1;
    float feetZ = FeetZ(self);
    VectorSet(feet, self->pev->origin[0], self->pev->origin[1], feetZ);
    VectorSet(eyes, feet[0], feet[1], feetZ + HalfHumanHeight);
    float closeDistSq = 1.0e10f;
    int closeIndex = -1, start = 1, end = self->m_pathLength;
    if (local) {
        start = self->m_pathIndex - 3;
        if (start < 1) start = 1;
        end = self->m_pathIndex + 3;
        if (end > self->m_pathLength) end = self->m_pathLength;
    }
    for (int i = start; i < end; i++) {
        const float *from = self->m_path[i - 1].pos, *to = self->m_path[i].pos;
        /* closest point on the segment */
        VectorSubtract(to, from, along);
        xreal length = Vector_NormalizeInPlace(along);
        VectorSubtract(feet, from, toFeet);
        float distAlong = (xreal)along[2] * toFeet[2] + (xreal)along[1] * toFeet[1] + (xreal)toFeet[0] * along[0];
        if (distAlong <= 0) VectorCopy(from, pos);
        else if (distAlong >= length) VectorCopy(to, pos);
        else VectorSet(pos, (xreal)along[0] * distAlong + from[0], (xreal)along[1] * distAlong + from[1], (xreal)along[2] * distAlong + from[2]);

        xreal x = (xreal)pos[0] - feet[0], y = (xreal)pos[1] - feet[1], z = (xreal)pos[2] - feet[2];
        float distSq = x * x + y * y + z * z;
        if (!(distSq < closeDistSq)) continue;
        VectorSet(probe, pos[0], pos[1], pos[2] + HalfHumanHeight);
        if (!IsWalkableTraceLineClear(eyes, probe, NULL, true)) continue;       /* it must be visible */
        if (!CCSBot_IsStraightLinePathWalkable(self, pos)) continue;            /* and there must be a floor on the way */
        closeDistSq = distSq;
        if (close) VectorCopy(pos, close);
        closeIndex = i - 1;
    }
    return closeIndex;
}

/* the probe points of IsStraightLinePathWalkable (one copy for the loop and the prefetch: the same bits) */
static __attribute__((noinline)) void WalkProbePoint(const float *dir, float along, const float *feet, float *pos)
{
    for (int i = 0; i < 3; i++) pos[i] = (xreal)dir[i] * along + feet[i];
    pos[2] += HalfHumanHeight;
}
#ifdef PLATFORM_VITA
void SV_TracePrefetch(int n, const float (*starts)[3], const float (*ends)[3], int type, edict_t *pass);
void SV_TracePrefetchEnd(void);
int SV_TracePrefetchActive(void);
/* p2 (round 5, docs/server_cpu_p2.md): the ground traces of the walk (GetSimpleGroundHeight: from the probe straight
 * down, ignore_monsters, no pass edict) computed ahead on the job workers, up to 32 of them, when there are 8 or more.
 * Speculative: the loop stops at the first step it cannot walk. The loop runs unchanged; its tracelines find the
 * prefetched traces (same start, end, type, pass) or run SV_Move. Nothing moves in between. */
static int WalkPrefetch(const float *dir, float length, const float *feet)
{
    float starts[32][3], ends[32][3], along = 0;
    int n = 0;
    for (bool done = false; !done && n < 32;) {
        along += 25.0f;
        if (along > length) { along = length; done = true; }
        WalkProbePoint(dir, along, feet, starts[n]);
        VectorSet(ends[n], starts[n][0], starts[n][1], starts[n][2] - 9999.9f);
        n++;
    }
    if (n < 8) return 0;
    SV_TracePrefetch(n, (const float (*)[3])starts, (const float (*)[3])ends, ignore_monsters, NULL);
    return 1;
}
#endif

/* 189720: CCSBot_IsStraightLinePathWalkable - no step or drop on the straight way to the point */
bool CCSBot_IsStraightLinePathWalkable(CCSBot *self, const float *goal)
{
    const float inc = 25.0f;
    vec3_t feet, dir, pos;
    float feetZ = FeetZ(self), ground, lastGround = feetZ, along = 0;
    VectorSet(feet, self->pev->origin[0], self->pev->origin[1], feetZ);
    VectorSubtract(goal, feet, dir);
    float length = Vector_NormalizeInPlace(dir);
#ifdef PLATFORM_VITA
    const int prefetch = !g_fClientSide && !SV_TracePrefetchActive() && WalkPrefetch(dir, length, feet);
#define WALK_RETURN(v) do { if (prefetch) SV_TracePrefetchEnd(); return (v); } while (0)
#else
#define WALK_RETURN(v) return (v)
#endif
    for (bool done = false; !done;) {
        along += inc;
        if (along > length) {
            along = length;
            done = true;
        }
        WalkProbePoint(dir, along, feet, pos);
        if (!GetSimpleGroundHeight(pos, &ground, NULL)) WALK_RETURN(false);
        xreal delta = (xreal)ground - lastGround;
        if (delta < -StepHeight || delta > JumpHeight) WALK_RETURN(false);
        lastGround = ground;
    }
    WALK_RETURN(true);
#undef WALK_RETURN
}

static inline bool IsLadderOrJump(CCSBot *self, int i) { return self->m_path[i].ladder || (PathArea(self, i)->m_attributeFlags & NAV_JUMP); }
static inline xreal LengthSq2D(const float *v) { return (xreal)v[0] * v[0] + (xreal)v[1] * v[1]; }

/* 1898B0: CCSBot_FindPathPoint - a point the given distance ahead of us on the path; returns the index we are heading for */
int CCSBot_FindPathPoint(CCSBot *self, float aheadRange, float *point)
{
    vec3_t close;
    float delta[2];
    int startIndex = CCSBot_FindOurPositionOnPath(self, close, true);
    if (startIndex <= 0) return self->m_pathIndex;          /* off the path, or the next point cannot be walked to: keep the goal */

    /* crouching: follow the path exactly */
    if (self->m_isCrouching) {
        int index = startIndex + 1;
        if (index >= self->m_pathLength) index = self->m_pathLength - 1;
        VectorCopy(self->m_path[index].pos, point);
        /* very close: take the next one to avoid wiggling */
        delta[0] = point[0] - close[0];
        delta[1] = point[1] - close[1];
        if (LengthSq2D(delta) < 20.0f * 20.0f) {
            index++;
            if (index >= self->m_pathLength) index = self->m_pathLength - 1;
            VectorCopy(self->m_path[index].pos, point);
        }
        return index;
    }

    /* use a node a minimum distance ahead, to avoid wiggling */
    if (startIndex < self->m_pathLength - 1) {
        delta[0] = self->m_path[startIndex + 1].pos[0] - close[0];
        delta[1] = self->m_path[startIndex + 1].pos[1] - close[1];
        if (Vector2D_IsLengthLessThan(delta, 20.0f)) startIndex++;
    }
    /* approaching a ladder or a jump: do not look past it */
    if (startIndex > self->m_pathIndex && startIndex < self->m_pathLength && IsLadderOrJump(self, startIndex)) {
        VectorCopy(self->m_path[startIndex].pos, point);
        return startIndex;
    }
    /* the point just past our position */
    startIndex++;
    if (startIndex >= self->m_pathLength) startIndex = self->m_pathLength - 1;
    if (startIndex < self->m_pathLength && IsLadderOrJump(self, startIndex)) {
        VectorCopy(self->m_path[startIndex].pos, point);
        return startIndex;
    }

    vec3_t initDir, prevDir, feet, eyes, to, dir, pos, probe;
    VectorSubtract(self->m_path[startIndex].pos, self->m_path[startIndex - 1].pos, initDir);
    Vector_NormalizeInPlace(initDir);
    VectorSet(feet, self->pev->origin[0], self->pev->origin[1], self->pev->origin[2] - HalfHumanHeight);
    VectorSet(eyes, feet[0], feet[1], feet[2] + HalfHumanHeight);
    VectorCopy(initDir, prevDir);
    float rangeSoFar = 0;
    bool visible = true, isCorner = false;

    /* go along the path until we are far enough, or something stops us */
    int afterIndex;
    for (afterIndex = startIndex; afterIndex < self->m_pathLength; afterIndex++) {
        const float *before = self->m_path[afterIndex - 1].pos;
        VectorCopy(self->m_path[afterIndex].pos, pos);
        VectorSubtract(pos, before, to);
        Vector_Normalize(to, dir);
        if (DotProduct(dir, initDir) < 0) {                 /* the path doubles back */
            afterIndex--;
            break;
        }
        if (DotProduct(dir, prevDir) < 0.5f) {              /* a corner */
            isCorner = true;
            afterIndex--;
            break;
        }
        VectorCopy(dir, prevDir);
        VectorSet(probe, pos[0], pos[1], pos[2] + HalfHumanHeight);
        if (!IsWalkableTraceLineClear(eyes, probe, NULL, false)) {
            visible = false;
            break;
        }
        if (afterIndex < self->m_pathLength && IsLadderOrJump(self, afterIndex)) break;
        if (!CCSBot_IsStraightLinePathWalkable(self, pos)) {
            afterIndex--;
            break;
        }
        if (afterIndex == startIndex) VectorSubtract(pos, feet, to);
        else VectorSubtract(pos, before, to);
        rangeSoFar += Length2D(to);
        if (rangeSoFar >= aheadRange) break;
    }
    if (afterIndex < startIndex) afterIndex = startIndex;
    else if (afterIndex >= self->m_pathLength) afterIndex = self->m_pathLength - 1;

    /* interpolate */
    if (afterIndex == 0) VectorCopy(self->m_path[0].pos, point);
    else {
        const float *beforePoint = self->m_path[afterIndex - 1].pos;
        VectorSubtract(self->m_path[afterIndex].pos, beforePoint, to);
        xreal invLength = 1.0f / Length2D(to);
        float t = 1.0f - ((xreal)rangeSoFar - aheadRange) * invLength;
        if (t < 0) t = 0;
        else if (t > 1.0f) t = 1.0f;
        for (int i = 0; i < 3; i++) point[i] = (xreal)to[i] * t + beforePoint[i];

        /* if the point itself is not visible, slide back until it is (the original always tests the same point) */
        if (!visible) {
            float sightStep = invLength * 25.0f;
            VectorSet(probe, point[0], point[1], point[2] + HalfHumanHeight);
            while (t > 0 && !IsWalkableTraceLineClear(eyes, probe, NULL, false)) {
                t -= sightStep;
                for (int i = 0; i < 3; i++) point[i] = (xreal)to[i] * t + beforePoint[i];
            }
            if (t <= 0) VectorCopy(beforePoint, point);
        }
    }

    /* the point is behind us or too close: use the next one far enough away */
    if (!isCorner) {
        delta[0] = point[0] - self->pev->origin[0];
        delta[1] = point[1] - self->pev->origin[1];
        if ((xreal)initDir[1] * delta[1] + (xreal)initDir[0] * delta[0] < 0 || LengthSq2D(delta) < 50.0f * 50.0f) {
            int i;
            for (i = startIndex; i < self->m_pathLength; i++) {
                delta[0] = self->m_path[i].pos[0] - self->pev->origin[0];
                delta[1] = self->m_path[i].pos[1] - self->pev->origin[1];
                if (IsLadderOrJump(self, i) || LengthSq2D(delta) > 50.0f * 50.0f) {
                    VectorCopy(self->m_path[i].pos, point);
                    break;
                }
            }
            if (i == self->m_pathLength) VectorCopy(self->m_path[self->m_pathLength - 1].pos, point);
        }
    }
    return startIndex;
}

/* 18A040: CCSBot_SetPathIndex */
void CCSBot_SetPathIndex(CCSBot *self, int newIndex)
{
    if (newIndex > self->m_pathLength - 1) newIndex = self->m_pathLength - 1;
    self->m_pathIndex = newIndex;
    self->m_areaEnteredTimestamp = gpGlobals->time;
    if (self->m_path[newIndex].ladder) {
        CCSBot_SetupLadderMovement(self);
        return;
    }
    /* what we meet while crossing the area we are in */
    if (newIndex < self->m_pathLength && newIndex >= 2) self->m_spotEncounter = CNavArea_GetSpotEncounter(PathArea(self, newIndex - 1), PathArea(self, newIndex - 2), PathArea(self, newIndex));
    else self->m_spotEncounter = NULL;
    self->m_pathLadder = NULL;
}

/* 18A0D0: CCSBot_IsNearJump - does the path jump up now? */
bool CCSBot_IsNearJump(CCSBot *self)
{
    if (self->m_pathIndex == 0 || self->m_pathIndex >= self->m_pathLength) return false;
    for (int i = self->m_pathIndex - 1; i < self->m_pathIndex; i++)
        if ((PathArea(self, i)->m_attributeFlags & NAV_JUMP) && (xreal)self->m_path[i + 1].pos[2] - self->m_path[i].pos[2] > 0) return true;
    return false;
}

/* 18A120: CCSBot_IsFriendInTheWay - is a friend between us and the goal?  (checked twice a second) */
bool CCSBot_IsFriendInTheWay(CCSBot *self, const float *goalPos)
{
    if (!CountdownTimer_IsElapsed(&self->m_avoidFriendTimer)) return self->m_isFriendInTheWay;
    CountdownTimer_Start(&self->m_avoidFriendTimer, 0.5f);
    vec3_t moveDir, toFriend, pos, diff;
    VectorSubtract(goalPos, self->pev->origin, moveDir);
    float length = Vector_NormalizeInPlace(moveDir);
    self->m_isFriendInTheWay = false;
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex(i);
        if (!UTIL_IsValidEntity(player) || !V_CBaseEntity_IsAlive(player)) continue;
        if (player->m_iTeam != self->m_iTeam || (void *)player == self) continue;
        VectorSubtract(player->pev->origin, self->pev->origin, toFriend);
        if (Vector_IsLengthGreaterThan(toFriend, 100.0f)) continue;
        float friendDist = (xreal)toFriend[2] * moveDir[2] + (xreal)toFriend[1] * moveDir[1] + (xreal)toFriend[0] * moveDir[0];
        if (friendDist <= 0) continue;                      /* behind us */
        if (friendDist >= length) VectorCopy(goalPos, pos);
        else VectorSet(pos, (xreal)moveDir[0] * friendDist + self->pev->origin[0], (xreal)moveDir[1] * friendDist + self->pev->origin[1], (xreal)moveDir[2] * friendDist + self->pev->origin[2]);
        VectorSubtract(pos, player->pev->origin, diff);
        if (Vector_IsLengthLessThan(diff, 30.0f)) {
            self->m_isFriendInTheWay = true;
            break;
        }
    }
    return self->m_isFriendInTheWay;
}

/* bot_traceview 1: show our traces if we are watched; 10: always */
static inline bool IsTraceViewOn(CCSBot *self) { return (cv_bot_traceview.value == 1.0f && CBot_IsLocalPlayerWatchingMe(self)) || cv_bot_traceview.value == 10.0f; }

/* 18A370: CCSBot_FeelerReflexAdjustment - steer away from obstacles that our left or right "feeler" touches */
void CCSBot_FeelerReflexAdjustment(CCSBot *self, float *goalPosition)
{
    if (self->m_lastKnownArea && (self->m_lastKnownArea->m_attributeFlags & NAV_PRECISE)) return;
    float dirY = BotCOS(self->m_forwardAngle - 90.0f), dirX = BotCOS(self->m_forwardAngle);
    vec3_t dir = {dirX, dirY, 0}, lat = {-dirY, dirX, 0}, feet, from, to;
    float feelerOffset = self->m_isCrouching ? 15.0f : 20.0f;
    float feelerLength = self->m_isCrouching ? 20.0f : self->m_isRunning ? 50.0f : 30.0f;
    float feetZ = FeetZ(self);
    VectorSet(feet, self->pev->origin[0], self->pev->origin[1], feetZ + (StepHeight + 0.1f));

    bool clear[2];
    for (int side = 0; side < 2; side++) {                  /* left, right */
        for (int i = 0; i < 3; i++) from[i] = side == 0 ? (float)(lat[i] * feelerOffset) + (xreal)feet[i] : (xreal)feet[i] - (float)(lat[i] * feelerOffset);
        for (int i = 0; i < 3; i++) to[i] = (float)(dir[i] * feelerLength) + (xreal)from[i];
        clear[side] = IsWalkableTraceLineClear(from, to, NULL, true);
        if (IsTraceViewOn(self)) UTIL_DrawBeamPoints(from[0], from[1], from[2], to[0], to[1], to[2], 1, clear[side] ? 0 : 255, clear[side] ? 255 : 0, 0);
    }
    float avoidRange = self->m_isCrouching ? 150.0f : 300.0f;
    if (!clear[1] && clear[0]) for (int i = 0; i < 3; i++) goalPosition[i] = (xreal)lat[i] * avoidRange + goalPosition[i];
    else if (clear[1] && !clear[0]) for (int i = 0; i < 3; i++) goalPosition[i] = goalPosition[i] - (xreal)lat[i] * avoidRange;
}

/* the point to look at while walking: 500 units ahead on the path, relative to us */
static inline void FindLookAheadVector(CCSBot *self, float *toGoal)
{
    const float lookAheadRange = 500.0f;
    const float *origin = self->pev->origin;
    int index = self->m_pathIndex, i;
    if (index == 0) {
        VectorCopy(self->m_path[1].pos, toGoal);            /* (not relative: a mistake of the original) */
        return;
    }
    if (index >= self->m_pathLength) {
        VectorSubtract(self->m_path[self->m_pathLength - 1].pos, origin, toGoal);
        return;
    }
    VectorSubtract(self->m_path[index].pos, origin, toGoal);
    if (self->m_path[index].ladder || CCSBot_IsNearJump(self) || !Vector2D_IsLengthLessThan(toGoal, lookAheadRange)) return;

    float along = Length2D(toGoal);
    for (i = index + 1; i < self->m_pathLength; i++) {
        vec3_t delta, target;
        const float *before = self->m_path[i - 1].pos, *after = self->m_path[i].pos;
        VectorSubtract(after, before, delta);
        xreal exact = xsqrt((xreal)delta[0] * delta[0] + (xreal)delta[1] * delta[1]);
        float segmentLength = exact;
        if (exact + along >= lookAheadRange) {
            /* interpolate (the original divides by the sum of both lengths) */
            float t = ((xreal)lookAheadRange - along) / ((xreal)segmentLength + along);
            if (t <= 0) VectorCopy(before, target);
            else if (t >= 1.0f) VectorCopy(after, target);
            else {
                float dx = delta[0] * t, dy = delta[1] * t;
                VectorSet(target, (xreal)dx + before[0], (xreal)dy + before[1], (xreal)delta[2] * t + before[2]);
            }
            VectorSubtract(target, origin, toGoal);
            return;
        }
        if (IsLadderOrJump(self, i)) {
            VectorSubtract(after, origin, toGoal);
            return;
        }
        along = exact + along;
    }
    VectorSubtract(self->m_path[self->m_pathLength - 1].pos, origin, toGoal);
}

/* 18A7A0: CCSBot_UpdatePathMovement - move along our path; allowSpeedChange: walk near the goal to stop exactly there */
int CCSBot_UpdatePathMovement(CCSBot *self, bool allowSpeedChange)
{
    vec3_t adjustedGoal, delta;
    if (!self->m_pathLength) return PATH_FAILURE;
    if (cv_bot_walk.value != 0) V_CBot_Walk(self);
    if (CCSBot_UpdateLadderMovement(self)) return PROGRESSING;
    if (!self->m_pathLength) return PATH_FAILURE;           /* the ladder code may have destroyed the path */
    if (CBasePlayer_IsOnLadder(self)) V_CBot_Jump(self, true);  /* we are not supposed to be on a ladder: jump off */

    /* near the end of the path? */
    bool nearEndOfPath = false;
    if (self->m_pathIndex >= self->m_pathLength - 1) {
        const float *end = self->m_path[self->m_pathLength - 1].pos;
        VectorSet(delta, end[0] - self->pev->origin[0], end[1] - self->pev->origin[1], (xreal)end[2] - FeetZ(self));
        if (Vector_IsLengthLessThan(delta, 200.0f)) {
            if (allowSpeedChange && !self->m_isCrouching) V_CBot_Walk(self);
            if (Vector_IsLengthLessThan(delta, 50.0f)) nearEndOfPath = true;
            if (Vector_IsLengthLessThan(delta, 20.0f)) {
                DestroyPath(self);
                if (allowSpeedChange) V_CBot_Run(self);
                return END_OF_PATH;
            }
        }
    }

    /* keep the goal a fixed distance ahead */
    int newIndex = CCSBot_FindPathPoint(self, 300.0f, self->m_goalPosition);
    if (self->m_pathIndex < self->m_pathLength - 1) {
        /* at a tight turn, do not look around */
        VectorSubtract(self->m_goalPosition, self->pev->origin, delta);
        if (Vector_IsLengthLessThan(delta, 100.0f)) {
            ClearLookAt(self);
            self->m_inhibitLookAroundTimestamp = gpGlobals->time + 0.5f;
        }
    }
    if (newIndex > self->m_pathIndex) CCSBot_SetPathIndex(self, newIndex);

    /* crouch where we have to, and shortly before */
    if (!self->m_pathLadder) {
        if (!self->m_isJumpCrouching) {
            if (self->m_lastKnownArea && (self->m_lastKnownArea->m_attributeFlags & NAV_CROUCH) && !(self->m_lastKnownArea->m_attributeFlags & NAV_JUMP)) V_CBot_Crouch(self);
            else V_CBot_StandUp(self);
        }
        for (int i = self->m_pathIndex - 1; i < self->m_pathLength; i++) {
            CNavArea *to = PathArea(self, i);
            vec3_t close;
            if (to->m_attributeFlags & NAV_JUMP) break;
            CNavArea_GetClosestPointOnArea(to, self->pev->origin, close);
            VectorSubtract(close, self->pev->origin, delta);
            if (Vector2D_IsLengthGreaterThan(delta, 50.0f)) break;
            if (to->m_attributeFlags & NAV_CROUCH) {
                V_CBot_Crouch(self);
                break;
            }
        }
    }

    /* face forward, look further ahead */
    VectorSubtract(self->m_goalPosition, self->pev->origin, delta);
    self->m_forwardAngle = g_engfuncs.pfnVecToYaw(delta);
    FindLookAheadVector(self, delta);
    self->m_lookAheadAngle = g_engfuncs.pfnVecToYaw(delta);

    /* avoid small obstacles */
    VectorCopy(self->m_goalPosition, adjustedGoal);
    if (!nearEndOfPath && !CCSBot_IsNearJump(self) && !CBot_IsJumping((CBot *)self)) CCSBot_FeelerReflexAdjustment(self, adjustedGoal);

    if (IsTraceViewOn(self)) {
        CCSBot_DrawPath(self);
        const float *pos = self->m_path[self->m_pathIndex].pos;
        UTIL_DrawBeamPoints(pos[0], pos[1], pos[2], pos[0], pos[1], pos[2] + 50.0f, 1, 255, 255, 0);
        UTIL_DrawBeamPoints(adjustedGoal[0], adjustedGoal[1], adjustedGoal[2], adjustedGoal[0], adjustedGoal[1], adjustedGoal[2] + 50.0f, 1, 255, 0, 255);
        UTIL_DrawBeamPoints(self->pev->origin[0], self->pev->origin[1], self->pev->origin[2], adjustedGoal[0], adjustedGoal[1], adjustedGoal[2] + 50.0f, 1, 255, 0, 255);
    }

    /* wait politely for friends in our way, for a while */
    if (CCSBot_IsFriendInTheWay(self, self->m_goalPosition)) {
        if (!self->m_isWaitingBehindFriend) {
            self->m_isWaitingBehindFriend = true;
            self->m_politeTimer.m_timestamp = (3.0f - (xreal)self->m_aggression) + gpGlobals->time;
            self->m_politeTimer.m_duration = 3.0f - (xreal)self->m_aggression;
        }
    } else if (self->m_isWaitingBehindFriend) {
        self->m_isWaitingBehindFriend = false;
        CCSBot_ResetStuckMonitor(self);
    }
    if (!self->m_isWaitingBehindFriend || CountdownTimer_IsElapsed(&self->m_politeTimer)) {
        CCSBot_MoveTowardsPosition(self, adjustedGoal);
        if (self->m_isStuck && !CBot_IsJumping((CBot *)self)) CCSBot_Wiggle(self);
    }

    /* below the goal with no way up: we fell off */
    bool giveUp = false;
    xreal feetZ = FeetZ(self);
    if (self->m_goalPosition[2] - feetZ > JumpCrouchHeight) {
        xreal x = (xreal)self->pev->origin[0] - self->m_goalPosition[0], y = (xreal)self->pev->origin[1] - self->m_goalPosition[1];
        if (x * x + y * y < 75.0f * 75.0f && (self->m_pathIndex >= self->m_pathLength - 1 || (xreal)self->m_path[self->m_pathIndex + 1].pos[2] - FeetZ(self) > JumpCrouchHeight)) {
            CBot_PrintIfWatched(self, "I fell off!\n");
            giveUp = true;
        }
    }
    if (!giveUp && !(gpGlobals->time - self->m_areaEnteredTimestamp > 5.0f)) return PROGRESSING;

    if (self->m_pathIndex < self->m_pathLength - 1) CBot_PrintIfWatched(self, "Giving up trying to get to area #%d\n", PathArea(self, self->m_pathIndex)->m_id);
    else CBot_PrintIfWatched(self, "Giving up trying to get to end of path\n");
    V_CBot_Run(self);
    V_CBot_StandUp(self);
    DestroyPath(self);
    return PATH_FAILURE;
}

static inline void SetPathNode(ConnectInfo *node, CNavArea *area, const float *pos)
{
    node->area = area;
    VectorCopy(pos, node->pos);
    node->ladder = NULL;
    node->how = NUM_TRAVERSE_TYPES;
}

/* 18B100: CCSBot_BuildTrivialPath - straight to a goal in our own area */
void CCSBot_BuildTrivialPath(CCSBot *self, const float *goal)
{
    CNavArea *area = self->m_lastKnownArea;
    self->m_pathIndex = 1;
    self->m_pathLength = 2;
    SetPathNode(&self->m_path[0], area, self->pev->origin);
    self->m_path[0].pos[2] = CNavArea_GetZ(area, self->pev->origin);
    SetPathNode(&self->m_path[1], area, goal);
    self->m_path[1].pos[2] = CNavArea_GetZ(area, goal);
    self->m_areaEnteredTimestamp = gpGlobals->time;
    self->m_spotEncounter = NULL;
    self->m_pathLadder = NULL;
    VectorCopy(goal, self->m_goalPosition);
}

/* 18B1D0: CCSBot_ComputePath - path to the area and/or position; if it cannot be reached, as near as possible */
bool CCSBot_ComputePath(CCSBot *self, CNavArea *goalArea, const float *goal, int route)
{
    DestroyPath(self);
    CNavArea *startArea = self->m_lastKnownArea;
    if (!startArea || (!goalArea && !goal)) return false;

    vec3_t pathEnd;
    VectorCopy(goal ? goal : goalArea->m_center, pathEnd);
    if (goalArea) pathEnd[2] = CNavArea_GetZ(goalArea, pathEnd);
    else GetGroundHeight(pathEnd, &pathEnd[2], NULL);
    if (startArea == goalArea) {
        CCSBot_BuildTrivialPath(self, pathEnd);
        return true;
    }

    PathCost cost = {self, route};
    CNavArea *closestArea = NULL;
    CNavArea *effectiveGoalArea = NavAreaBuildPath(startArea, goalArea, goal, &cost, &closestArea) ? goalArea : closestArea;
    int count = 0;
    for (CNavArea *area = effectiveGoalArea; area; area = area->m_parent) count++;
    if (count > MAX_PATH_LENGTH - 1) count = MAX_PATH_LENGTH - 1;       /* one is needed for the end point */
    if (count == 0) return false;
    if (count == 1) {
        CCSBot_BuildTrivialPath(self, pathEnd);
        return true;
    }
    self->m_pathLength = count;
    for (CNavArea *area = effectiveGoalArea; count && area; area = area->m_parent) {
        count--;
        self->m_path[count].area = area;
        self->m_path[count].how = area->m_parentHow;
    }
    if (!CCSBot_ComputePathPositions(self)) {
        CBot_PrintIfWatched(self, "Error building path\n");
        DestroyPath(self);
        return false;
    }

    /* no exact goal: end in the middle of the last area, straight ahead */
    if (!goal) {
        const ConnectInfo *last = &self->m_path[self->m_pathLength - 1];
        switch (last->how) {
        case GO_NORTH:
        case GO_SOUTH:
            pathEnd[0] = last->pos[0];
            pathEnd[1] = effectiveGoalArea->m_center[1];
            break;
        case GO_EAST:
        case GO_WEST:
            pathEnd[0] = effectiveGoalArea->m_center[0];
            pathEnd[1] = last->pos[1];
            break;
        }
        GetGroundHeight(pathEnd, &pathEnd[2], NULL);
    }
    SetPathNode(&self->m_path[self->m_pathLength], effectiveGoalArea, pathEnd);
    self->m_pathLength++;
    self->m_pathIndex = 1;
    self->m_areaEnteredTimestamp = gpGlobals->time;
    self->m_spotEncounter = NULL;
    VectorCopy(self->m_path[1].pos, self->m_goalPosition);
    if (self->m_path[1].ladder) CCSBot_SetupLadderMovement(self);
    else self->m_pathLadder = NULL;
    return true;
}

/* 18B470: CCSBot_GetPathDistanceRemaining - estimate from the centres of the areas (-1: no path) */
float CCSBot_GetPathDistanceRemaining(CCSBot *self)
{
    if (!self->m_pathLength) return -1.0f;
    int i = self->m_pathIndex >= self->m_pathLength ? self->m_pathLength - 1 : self->m_pathIndex;
    xreal dist = 0;
    const float *prevCenter = PathArea(self, self->m_pathIndex)->m_center;
    for (i = i + 1; i < self->m_pathLength; i++) {
        const float *center = PathArea(self, i)->m_center;
        dist += Distance(center, prevCenter);
        prevCenter = center;
    }
    return dist;
}

/* 18B500: CCSBot_DrawPath */
void CCSBot_DrawPath(CCSBot *self)
{
    vec3_t close;
    if (!self->m_pathLength) return;
    for (int i = 1; i < self->m_pathLength; i++) {
        const float *a = self->m_path[i - 1].pos, *b = self->m_path[i].pos;
        UTIL_DrawBeamPoints(a[0], a[1], a[2] + HalfHumanHeight, b[0], b[1], b[2] + HalfHumanHeight, 2, 255, 75, 0);
    }
    /* a cross at the closest point */
    if (CCSBot_FindOurPositionOnPath(self, close, true) < 0) return;
    float z = close[2] + cv_bot_nav_zdraw.value;
    UTIL_DrawBeamPoints(close[0], close[1], z + 25.0f, close[0], close[1], z, 1, 0, 255, 0);
    UTIL_DrawBeamPoints(close[0] + 25.0f, close[1], z, close[0] - 25.0f, close[1], z, 1, 0, 255, 0);
    UTIL_DrawBeamPoints(close[0], close[1] + 25.0f, z, close[0], close[1] - 25.0f, z, 1, 0, 255, 0);
}
