/* cs_bot_nav_c2.c - CCSBot, moving through the world (decompiled from default.xbe; ReGameDLL cs_bot_nav.cpp) */
#include "cs_bot_c2.h"

/* 1766E0: CCSBot_StayOnNavMesh - returns false (and walks back) if we are off the navigation mesh */
bool CCSBot_StayOnNavMesh(CCSBot *self)
{
    if (self->m_currentArea) return true;
    CNavArea *goalArea = self->m_lastKnownArea;
    if (!goalArea) {
        goalArea = CNavAreaGrid_GetNearestNavArea(&TheNavAreaGrid, self->pev->origin, false);
        CBot_PrintIfWatched(self, "Started off the nav mesh - moving to closest nav area...\n");
    } else CBot_PrintIfWatched(self, "Getting out of NULL area...\n");

    if (goalArea) {
        vec3_t pos, to;
        CNavArea_GetClosestPointOnArea(goalArea, self->pev->origin, pos);
        /* move a bit into the area */
        VectorSubtract(pos, self->pev->origin, to);
        Vector_NormalizeInPlace(to);
        for (int i = 0; i < 3; i++) pos[i] = (xreal)to[i] * 5.0f + pos[i];
        CCSBot_MoveTowardsPosition(self, pos);
    }
    if (self->m_isStuck) CCSBot_Wiggle(self);
    return false;
}

static inline bool StartJumpCrouch(CCSBot *self, bool mustJump)
{
    if (!V_CBot_Jump(self, mustJump)) return false;
    self->m_isJumpCrouching = true;
    self->m_isJumpCrouched = false;
    self->m_jumpCrouchTimestamp = gpGlobals->time;
    return true;
}

/* 177C20: CCSBot_DiscontinuityJump - jump up or down a height change of the path */
bool CCSBot_DiscontinuityJump(CCSBot *self, float ground, bool onlyJumpDown, bool mustJump)
{
    if (self->m_isJumpCrouching) return false;
    xreal dz = ground - ((xreal)self->pev->origin[2] - (self->m_isCrouching ? 18.0f : 36.0f));
    if (dz > StepHeight && !onlyJumpDown) return StartJumpCrouch(self, true);   /* a wall: jump up */
    if (!self->m_pathLadder && dz < -JumpHeight) return StartJumpCrouch(self, mustJump);
    return false;
}

/* 177CF0: CCSBot_GetSimpleGroundHeightWithFloor - ground height, treating the current area as part of the floor */
bool CCSBot_GetSimpleGroundHeightWithFloor(CCSBot *self, const float *pos, float *height, float *normal)
{
    if (!GetSimpleGroundHeight(pos, height, normal)) return false;
    CNavArea *area = self->m_lastKnownArea;
    if (area && CNavArea_IsOverlapping(area, pos)) {
        if (CNavArea_GetZ(area, pos) < *height) return true;
        *height = CNavArea_GetZ(area, pos);
    }
    return true;
}

/* 1780B0: CCSBot_StrafeAwayFromPosition */
void CCSBot_StrafeAwayFromPosition(CCSBot *self, const float *pos)
{
    float yaw = self->pev->v_angle[YAW];
    float cosYaw = BotCOS(yaw);
    xreal perpX = -BotCOS(yaw - 90.0f);         /* unit vector to the left of the view */
    xreal toX = (xreal)pos[0] - self->pev->origin[0], toY = (xreal)pos[1] - self->pev->origin[1];
    xreal len = xsqrt(toX * toX + toY * toY);
    if (len > 0) {
        toX /= len;
        toY /= len;
    } else {
        toX = 1.0f;
        toY = 0;
    }
    if (toX * perpX + toY * cosYaw >= 0) V_CBot_StrafeRight(self);
    else V_CBot_StrafeLeft(self);
}

/* 1781A0: CCSBot_Wiggle - random movement to get unstuck */
void CCSBot_Wiggle(CCSBot *self)
{
    if (self->m_isCrouching) return;
    if (gpGlobals->time >= self->m_wiggleTimestamp) {
        self->m_wiggleDirection = g_engfuncs.pfnRandomLong(0, 3);
        self->m_wiggleTimestamp = g_engfuncs.pfnRandomFloat(0.5f, 1.5f) + gpGlobals->time;
    }
    switch (self->m_wiggleDirection) {
    case LEFT: V_CBot_StrafeLeft(self); break;
    case RIGHT: V_CBot_StrafeRight(self); break;
    case FORWARD: V_CBot_MoveForward(self); break;
    case BACKWARD: V_CBot_MoveBackward(self); break;
    }
    if (gpGlobals->time >= self->m_stuckJumpTimestamp && V_CBot_Jump(self, false))
        self->m_stuckJumpTimestamp = g_engfuncs.pfnRandomFloat(1.0f, 2.0f) + gpGlobals->time;
}
