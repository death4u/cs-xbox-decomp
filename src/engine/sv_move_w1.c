/* sv_move_w1.c - monster movement (GoldSrc sv_move.c), decompiled from default.xbe */
#include "sv_world_w1.h"
#ifdef XREAL_X87
#pragma GCC optimize ("excess-precision=standard")
#endif

int SV_PointContents(const float *p);
trace_t SV_Move(const float *start, float *mins, float *maxs, const float *end, int type, edict_t *passedict, int monsterClipBrush);
extern float vec3_origin[3];
extern int g_groupmask;

GLOBAL(cvar_t, sv_stepsize);                    /* 379A20 */
GLOBAL(int, c_yes);                             /* 5EF7B0 */
GLOBAL(int, c_no);                              /* 5EF7B4 */

/* 0A2CD0: SV_CheckBottom: is there ground under every corner of the box (or close enough under the middle)? */
int SV_CheckBottom(edict_t *ent)
{
    float mins[3], maxs[3], start[3], stop[3], mid, bottom;
    int monsterClip = (ent->v.flags & FL_MONSTERCLIP) != 0;
    int x, y;
    for (int i = 0; i < 3; i++) mins[i] = ent->v.mins[i] + ent->v.origin[i];
    maxs[0] = ent->v.maxs[0] + ent->v.origin[0];
    maxs[1] = ent->v.maxs[1] + ent->v.origin[1];
    /* if all of the points under the corners are solid world, don't bother with the tougher checks */
    start[2] = mins[2] - 1.0f;
    for (x = 0; x <= 1; x++)
        for (y = 0; y <= 1; y++) {
            start[0] = x ? maxs[0] : mins[0];
            start[1] = y ? maxs[1] : mins[1];
            g_groupmask = ent->v.groupinfo;
            if (SV_PointContents(start) != CONTENTS_SOLID) goto realcheck;
        }
    c_yes++;
    return 1;
realcheck:
    c_no++;
    /* check it for real: the midpoint must be within a step height of the ground */
    start[2] = sv_stepsize.value + mins[2];
    start[0] = stop[0] = (float)(((xreal)maxs[0] + mins[0]) * 0.5);
    start[1] = stop[1] = (float)(((xreal)maxs[1] + mins[1]) * 0.5);
    stop[2] = (float)(start[2] - ((xreal)sv_stepsize.value + sv_stepsize.value));
    trace_t trace = SV_Move(start, vec3_origin, vec3_origin, stop, MOVE_NOMONSTERS, ent, monsterClip);
    if (trace.fraction == 1.0) return 0;
    mid = bottom = trace.endpos[2];
    /* the corners must be within 16 of the midpoint */
    for (x = 0; x <= 1; x++)
        for (y = 0; y <= 1; y++) {
            start[0] = stop[0] = x ? maxs[0] : mins[0];
            start[1] = stop[1] = y ? maxs[1] : mins[1];
            trace = SV_Move(start, vec3_origin, vec3_origin, stop, MOVE_NOMONSTERS, ent, monsterClip);
            if (trace.fraction != 1.0 && trace.endpos[2] > bottom) bottom = trace.endpos[2];
            if (trace.fraction == 1.0 || (xreal)mid - trace.endpos[2] > sv_stepsize.value) return 0;
        }
    c_yes++;
    return 1;
}

trace_t SV_MoveNoEnts(const float *start, float *mins, float *maxs, const float *end, int type, edict_t *passedict);
void SV_LinkEdict(edict_t *ent, int touch_triggers);
#define FL_ONGROUND (1 << 9)
#define FL_PARTIALGROUND (1 << 10)

/* 0A2FF0: SV_movetest (ebx = ent; move, relink on the stack): a step against the world brushes only */
int SV_movetest(edict_t *ent, const float *move, int relink)
{
    float oldorg[3], neworg[3], end[3];
    trace_t trace;
    oldorg[0] = ent->v.origin[0]; oldorg[1] = ent->v.origin[1]; oldorg[2] = ent->v.origin[2];
    neworg[0] = move[0] + ent->v.origin[0];
    neworg[1] = ent->v.origin[1] + move[1];
    neworg[2] = (float)((xreal)ent->v.origin[2] + move[2] + sv_stepsize.value);
    end[0] = neworg[0];
    end[1] = neworg[1];
    end[2] = (float)(neworg[2] - ((xreal)sv_stepsize.value + sv_stepsize.value));
    trace = SV_MoveNoEnts(neworg, ent->v.mins, ent->v.maxs, end, MOVE_NORMAL, ent);
    if (trace.allsolid) return 0;
    if (trace.startsolid) {
        neworg[2] -= sv_stepsize.value;
        trace = SV_MoveNoEnts(neworg, ent->v.mins, ent->v.maxs, end, MOVE_NORMAL, ent);
        if (trace.allsolid || trace.startsolid) return 0;
    }
    if (trace.fraction == 1.0f) {
        /* if monster had the ground pulled out, go ahead and fall */
        if (ent->v.flags & FL_PARTIALGROUND) {
            ent->v.origin[0] = move[0] + ent->v.origin[0];
            ent->v.origin[1] = ent->v.origin[1] + move[1];
            ent->v.origin[2] = ent->v.origin[2] + move[2];
            if (relink) SV_LinkEdict(ent, 1);
            ent->v.flags &= ~FL_ONGROUND;
            return 1;
        }
        return 0;
    }
    ent->v.origin[0] = trace.endpos[0]; ent->v.origin[1] = trace.endpos[1]; ent->v.origin[2] = trace.endpos[2];
    if (!SV_CheckBottom(ent)) {
        if (!(ent->v.flags & FL_PARTIALGROUND)) {
            ent->v.origin[0] = oldorg[0]; ent->v.origin[1] = oldorg[1]; ent->v.origin[2] = oldorg[2];
            return 0;
        }
    } else {
        if (ent->v.flags & FL_PARTIALGROUND) ent->v.flags &= ~FL_PARTIALGROUND;
        ent->v.groundentity = trace.ent;
    }
    if (relink) SV_LinkEdict(ent, 1);
    return 1;
}

#define FL_FLY (1 << 0)
#define FL_SWIM (1 << 1)

/* 0A3240: SV_movestep (ebx = ent; move, relink on the stack): the move is adjusted for slopes and stairs, but if
 * the move isn't possible, no move is done and false is returned */
int SV_movestep(edict_t *ent, const float *move, int relink)
{
    float oldorg[3], neworg[3], end[3];
    trace_t trace;
    oldorg[0] = ent->v.origin[0]; oldorg[1] = ent->v.origin[1]; oldorg[2] = ent->v.origin[2];
    neworg[0] = ent->v.origin[0] + move[0];
    neworg[1] = move[1] + ent->v.origin[1];
    xreal neworg2 = (xreal)ent->v.origin[2] + move[2];
    int monsterClip = (ent->v.flags & FL_MONSTERCLIP) != 0;
    if (ent->v.flags & (FL_SWIM | FL_FLY)) {
        /* flying monsters don't step up: try one move with vertical motion, then one without */
        for (int i = 0; i < 2; i++) {
            neworg[0] = ent->v.origin[0] + move[0];
            neworg[1] = move[1] + ent->v.origin[1];
            neworg[2] = ent->v.origin[2] + move[2];
            edict_t *enemy = ent->v.enemy;
            if (i == 0 && enemy) {
                xreal dz = (xreal)ent->v.origin[2] - enemy->v.origin[2];
                if (dz > 40.0f) neworg[2] -= 8.0f;
                if (dz < 30.0f) neworg[2] += 8.0f;
            }
            trace = SV_Move(ent->v.origin, ent->v.mins, ent->v.maxs, neworg, MOVE_NORMAL, ent, monsterClip);
            if (trace.fraction == 1.0f) {
                g_groupmask = ent->v.groupinfo;
                if ((ent->v.flags & FL_SWIM) && SV_PointContents(trace.endpos) == CONTENTS_EMPTY) return 0;
                ent->v.origin[0] = trace.endpos[0]; ent->v.origin[1] = trace.endpos[1]; ent->v.origin[2] = trace.endpos[2];
                if (relink) SV_LinkEdict(ent, 1);
                return 1;
            }
            if (!enemy) return 0;
        }
        return 0;
    }
    /* push down from a step height above the wished position */
    neworg[2] = (float)(neworg2 + sv_stepsize.value);
    end[0] = neworg[0];
    end[1] = neworg[1];
    end[2] = (float)(neworg[2] - ((xreal)sv_stepsize.value + sv_stepsize.value));
    trace = SV_Move(neworg, ent->v.mins, ent->v.maxs, end, MOVE_NORMAL, ent, monsterClip);
    if (trace.allsolid) return 0;
    if (trace.startsolid) {
        neworg[2] -= sv_stepsize.value;
        trace = SV_Move(neworg, ent->v.mins, ent->v.maxs, end, MOVE_NORMAL, ent, monsterClip);
        if (trace.allsolid || trace.startsolid) return 0;
    }
    if (trace.fraction == 1.0f) {
        /* if monster had the ground pulled out, go ahead and fall */
        if (ent->v.flags & FL_PARTIALGROUND) {
            ent->v.origin[0] = ent->v.origin[0] + move[0];
            ent->v.origin[1] = move[1] + ent->v.origin[1];
            ent->v.origin[2] = ent->v.origin[2] + move[2];
            if (relink) SV_LinkEdict(ent, 1);
            ent->v.flags &= ~FL_ONGROUND;
            return 1;
        }
        return 0;   /* walked off an edge */
    }
    ent->v.origin[0] = trace.endpos[0]; ent->v.origin[1] = trace.endpos[1]; ent->v.origin[2] = trace.endpos[2];
    if (!SV_CheckBottom(ent)) {
        if (!(ent->v.flags & FL_PARTIALGROUND)) {
            ent->v.origin[0] = oldorg[0]; ent->v.origin[1] = oldorg[1]; ent->v.origin[2] = oldorg[2];
            return 0;
        }
    } else {
        if (ent->v.flags & FL_PARTIALGROUND) ent->v.flags &= ~FL_PARTIALGROUND;
        ent->v.groundentity = trace.ent;
    }
    if (relink) SV_LinkEdict(ent, 1);
    return 1;
}

/* fsin/fcos on the x87 stack without rounding the argument to double */
static xreal x87_sin(xreal x)
{
#ifdef XREAL_X87
    xreal r; __asm__("fsin" : "=t"(r) : "0"(x)); return r;
#else
    return sin(x);
#endif
}
static xreal x87_cos(xreal x)
{
#ifdef XREAL_X87
    xreal r; __asm__("fcos" : "=t"(r) : "0"(x)); return r;
#else
    return cos(x);
#endif
}

/* 0A3610: SV_StepDirection (eax = ent; yaw, dist on the stack) */
int SV_StepDirection(edict_t *ent, float yaw, float dist)
{
    float move[3];
    xreal a = (xreal)yaw * (M_PI * 2 / 360);
    move[0] = (float)(x87_cos(a) * dist);
    move[1] = (float)(x87_sin(a) * dist);
    move[2] = 0;
    if (SV_movestep(ent, move, 0)) {
        SV_LinkEdict(ent, 1);
        return 1;
    }
    SV_LinkEdict(ent, 1);
    return 0;
}

int RandomLong(int lLow, int lHigh);
static int abs_i(int x) { return x < 0 ? -x : x; }
#define DI_NODIR -1.0f
static float anglemod_x(xreal a) { return (float)((360.0 / 65536) * ((int)(a * (65536 / 360.0)) & 65535)); }

/* 0A3680: SV_NewChaseDir2 (esi = actor, eax = vecGoal; dist on the stack) */
void SV_NewChaseDir2(edict_t *actor, const float *vecGoal, float dist)
{
    float deltax, deltay, d[3], tdir, olddir, turnaround;
    olddir = anglemod_x((xreal)((int)((xreal)actor->v.ideal_yaw * (1 / 45.0f)) * 45));
    turnaround = anglemod_x((xreal)olddir - 180.0f);
    deltax = vecGoal[0] - actor->v.origin[0];
    deltay = vecGoal[1] - actor->v.origin[1];
    if (deltax > 10.0f) d[1] = 0;
    else if (deltax < -10.0f) d[1] = 180;
    else d[1] = DI_NODIR;
    if (deltay < -10.0f) d[2] = 270;
    else if (deltay > 10.0f) d[2] = 90;
    else d[2] = DI_NODIR;
    /* try direct route */
    if (d[1] != DI_NODIR && d[2] != DI_NODIR) {
        if (d[1] == 0) tdir = d[2] == 90 ? 45 : 315;
        else tdir = d[2] == 90 ? 135 : 215;
        if (tdir != turnaround && SV_StepDirection(actor, tdir, dist)) return;
    }
    /* try other directions */
    if (RandomLong(0, 1) || abs_i((int)deltay) > abs_i((int)deltax)) {
        tdir = d[1]; d[1] = d[2]; d[2] = tdir;
    }
    if (d[1] != DI_NODIR && d[1] != turnaround && SV_StepDirection(actor, d[1], dist)) return;
    if (d[2] != DI_NODIR && d[2] != turnaround && SV_StepDirection(actor, d[2], dist)) return;
    /* there is no direct path to the player, so pick another direction */
    if (olddir != DI_NODIR && SV_StepDirection(actor, olddir, dist)) return;
    /* randomly determine direction of search */
    if (RandomLong(0, 1)) {
        for (tdir = 0; tdir <= 315; tdir += 45)
            if (tdir != turnaround && SV_StepDirection(actor, tdir, dist)) return;
    } else {
        for (tdir = 315; tdir >= 0; tdir -= 45)
            if (tdir != turnaround && SV_StepDirection(actor, tdir, dist)) return;
    }
    if (turnaround != DI_NODIR && SV_StepDirection(actor, turnaround, dist)) return;
    actor->v.ideal_yaw = olddir;   /* can't move */
    /* if a bridge was pulled out from underneath a monster, it may not have a valid standing position at all */
    if (!SV_CheckBottom(actor)) actor->v.flags |= FL_PARTIALGROUND;   /* SV_FixCheckBottom */
}

float VectorNormalize(float *v);

/* 0A3A10: SV_MoveToOrigin_I (pfnMoveToOrigin) */
void SV_MoveToOrigin_I(edict_t *ent, const float *pflGoal, float dist, int iStrafe)
{
    float vecGoal[3], vecDir[3];
    vecGoal[0] = pflGoal[0]; vecGoal[1] = pflGoal[1]; vecGoal[2] = pflGoal[2];
    if (!(ent->v.flags & (FL_ONGROUND | FL_SWIM | FL_FLY))) return;
    if (iStrafe) {
        vecDir[0] = vecGoal[0] - ent->v.origin[0];
        vecDir[1] = vecGoal[1] - ent->v.origin[1];
        vecDir[2] = vecGoal[2] - ent->v.origin[2];
        if (!(ent->v.flags & (FL_SWIM | FL_FLY))) vecDir[2] = 0;
        VectorNormalize(vecDir);
        vecDir[0] *= dist; vecDir[1] *= dist; vecDir[2] *= dist;
        SV_movestep(ent, vecDir, 0);
        SV_LinkEdict(ent, 1);
    } else if (!SV_StepDirection(ent, ent->v.ideal_yaw, dist))
        SV_NewChaseDir2(ent, vecGoal, dist);
}
