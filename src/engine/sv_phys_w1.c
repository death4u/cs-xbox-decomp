/* sv_phys_w1.c - server physics (GoldSrc sv_phys.c), decompiled from default.xbe */
#include "sv_world_w1.h"
#ifdef XREAL_X87
#pragma GCC optimize ("excess-precision=standard")
#endif

void Con_Printf(const char *fmt, ...);
void ED_Free(edict_t *ed);
extern char *pr_strings;
extern double sv_time;
extern globalvars_t gGlobalVariables;
extern DLL_FUNCTIONS_w1 gEntityInterface;

GLOBAL(int, nanmask);                           /* 3784B8: 255 << 23 */
GLOBAL(cvar_t, sv_maxvelocity);                 /* 379A0C */
GLOBAL(double, host_frametime);                 /* 6CE0E0 */
#define IS_NAN(x) ((*(int *)&(x) & nanmask) == nanmask)

/* 0A3B00: SV_CheckVelocity (edi = ent) */
void SV_CheckVelocity(edict_t *ent)
{
    for (int i = 0; i < 3; i++) {
        if (IS_NAN(ent->v.velocity[i])) {
            Con_Printf("Got a NaN velocity on %s\n", pr_strings + ent->v.classname);
            ent->v.velocity[i] = 0;
        }
        if (IS_NAN(ent->v.origin[i])) {
            Con_Printf("Got a NaN origin on %s\n", pr_strings + ent->v.classname);
            ent->v.origin[i] = 0;
        }
        if (ent->v.velocity[i] > sv_maxvelocity.value) ent->v.velocity[i] = sv_maxvelocity.value;
        else if (ent->v.velocity[i] < -sv_maxvelocity.value) ent->v.velocity[i] = -sv_maxvelocity.value;
    }
}

/* 0A3BB0: SV_RunThink (eax = ent): runs a think if the time is right; false when the entity was removed */
int SV_RunThink(edict_t *ent)
{
    if (!(ent->v.flags & FL_KILLME)) {
        xreal thinktime = ent->v.nextthink;
        if (thinktime <= 0.0f || thinktime > (xreal)host_frametime + sv_time) return 1;
        if (thinktime < sv_time) thinktime = sv_time;   /* don't let things stay in the past */
        ent->v.nextthink = 0;
        gGlobalVariables.time = (float)thinktime;
        gEntityInterface.pfnThink(ent);
        if (!(ent->v.flags & FL_KILLME)) return !ent->free;
    }
    ED_Free(ent);
    return !ent->free;
}

extern int sv_groupop;
void SV_SetGlobalTrace(trace_t *trace);

/* 0A3C40: SV_Impact (edi = e1, esi = e2, ebx = trace): two entities have touched, so run their touch functions */
void SV_Impact(edict_t *e1, edict_t *e2, trace_t *ptrace)
{
    gGlobalVariables.time = (float)sv_time;
    if ((e1->v.flags | e2->v.flags) & FL_KILLME) return;
    if (e1->v.groupinfo && e2->v.groupinfo) {
        if (sv_groupop == 0) { if (!(e1->v.groupinfo & e2->v.groupinfo)) return; }
        else if (sv_groupop == 1 && (e1->v.groupinfo & e2->v.groupinfo)) return;
    }
    if (e1->v.solid != SOLID_NOT) {
        SV_SetGlobalTrace(ptrace);
        gEntityInterface.pfnTouch(e1, e2);
    }
    if (e2->v.solid != SOLID_NOT) {
        SV_SetGlobalTrace(ptrace);
        gEntityInterface.pfnTouch(e2, e1);
    }
}

#define STOP_EPSILON 0.1

/* 0A3CD0: ClipVelocity (esi = in, ecx = normal, edx = out; overbounce on the stack): slide off of the impacting
 * object; returns the blocked flags (1 = floor, 2 = step / wall) */
int ClipVelocity(const float *in, const float *normal, float *out, float overbounce)
{
    int blocked = 0;
    if (normal[2] > 0) blocked |= 1;
    if (normal[2] == 0) blocked |= 2;
    xreal backoff = (((xreal)in[2] * normal[2] + (xreal)in[1] * normal[1]) + (xreal)in[0] * normal[0]) * overbounce;
    for (int i = 0; i < 3; i++) {
        xreal o = in[i] - normal[i] * backoff;
        out[i] = (float)o;
        if (o > -STOP_EPSILON && o < STOP_EPSILON) out[i] = 0;
    }
    return blocked;
}

trace_t SV_Move(const float *start, float *mins, float *maxs, const float *end, int type, edict_t *passedict, int monsterClipBrush);
void Sys_Error(const char *fmt, ...);
extern float vec3_origin[3];
GLOBAL(cvar_t, sv_bounce);                      /* 379A48 */
#define MAX_CLIP_PLANES 5
#define MOVETYPE_WALK 3

/* the two operand orders of the original's (unrolled) plane test */
static xreal DotA(const float *v, const float *p) { return ((xreal)v[2] * p[2] + (xreal)v[0] * p[0]) + (xreal)v[1] * p[1]; }
static xreal DotB(const float *v, const float *p) { return ((xreal)v[2] * p[2] + (xreal)v[1] * p[1]) + (xreal)v[0] * p[0]; }

/* 0A3DB0: SV_FlyMove: the basic solid body movement clip that slides along multiple planes.  Returns the blocked
 * flags (1 = floor, 2 = wall / step, 4 = dead stop); steptrace receives the trace of a wall hit */
int SV_FlyMove(edict_t *ent, float time, trace_t *steptrace)
{
    int numbumps = 4, blocked = 0, numplanes = 0, i, j;
    float planes[MAX_CLIP_PLANES][3], primal_velocity[3], original_velocity[3], new_velocity[3], end[3];
    float time_left = time, d;
    trace_t trace;
    int monsterClip = (ent->v.flags & FL_MONSTERCLIP) != 0;
    for (i = 0; i < 3; i++) original_velocity[i] = primal_velocity[i] = ent->v.velocity[i];
    for (int bumpcount = 0; bumpcount < numbumps; bumpcount++) {
        if (ent->v.velocity[0] == 0.0f && ent->v.velocity[1] == 0.0f && ent->v.velocity[2] == 0.0f) break;
        for (i = 0; i < 3; i++) end[i] = (float)((xreal)time_left * ent->v.velocity[i] + ent->v.origin[i]);
        trace = SV_Move(ent->v.origin, ent->v.mins, ent->v.maxs, end, MOVE_NORMAL, ent, monsterClip);
        if (trace.allsolid) {   /* entity is trapped in another solid */
            ent->v.velocity[0] = vec3_origin[0]; ent->v.velocity[1] = vec3_origin[1]; ent->v.velocity[2] = vec3_origin[2];
            return 4;
        }
        if (trace.fraction > 0.0f) {   /* actually covered some distance */
            trace_t test = SV_Move(trace.endpos, ent->v.mins, ent->v.maxs, trace.endpos, MOVE_NORMAL, ent, monsterClip);
            if (test.allsolid != 1) {
                ent->v.origin[0] = trace.endpos[0]; ent->v.origin[1] = trace.endpos[1]; ent->v.origin[2] = trace.endpos[2];
                for (i = 0; i < 3; i++) original_velocity[i] = ent->v.velocity[i];
                numplanes = 0;
            }
        }
        if (trace.fraction == 1.0f) break;   /* moved the entire distance */
        edict_t *hit = (edict_t *)trace.ent;
        if (!hit) Sys_Error("SV_FlyMove: !trace.ent");
        if (trace.plane.normal[2] > 0.7) {
            blocked |= 1;   /* floor */
            if (hit->v.solid == SOLID_BSP || hit->v.movetype == MOVETYPE_PUSHSTEP || hit->v.solid == SOLID_SLIDEBOX || (ent->v.flags & FL_CLIENT)) {
                ent->v.flags |= FL_ONGROUND;
                ent->v.groundentity = hit;
            }
        }
        if (trace.plane.normal[2] == 0.0f) {
            blocked |= 2;   /* step */
            if (steptrace) *steptrace = trace;
        }
        SV_Impact(ent, hit, &trace);   /* run the impact function */
        if (ent->free) break;          /* removed by the impact function */
        time_left = (float)(time_left - (xreal)trace.fraction * time_left);
        if (numplanes >= MAX_CLIP_PLANES) {   /* this shouldn't really happen */
            ent->v.velocity[0] = vec3_origin[0]; ent->v.velocity[1] = vec3_origin[1]; ent->v.velocity[2] = vec3_origin[2];
            break;
        }
        planes[numplanes][0] = trace.plane.normal[0];
        planes[numplanes][1] = trace.plane.normal[1];
        planes[numplanes][2] = trace.plane.normal[2];
        numplanes++;
        if (numplanes == 1 && ent->v.movetype == MOVETYPE_WALK && (!(ent->v.flags & FL_ONGROUND) || ent->v.friction != 1.0f)) {
            if (planes[0][2] > 0.7) d = 1.0f;
            else d = (float)(((xreal)1.0f - ent->v.friction) * sv_bounce.value + 1.0);
            ClipVelocity(original_velocity, planes[0], new_velocity, d);
            for (i = 0; i < 3; i++) ent->v.velocity[i] = original_velocity[i] = new_velocity[i];
            continue;
        }
        /* modify original_velocity so it parallels all of the clip planes */
        for (i = 0; i < numplanes; i++) {
            ClipVelocity(original_velocity, planes[i], new_velocity, 1.0f);
            for (j = 0; j < numplanes - 3; j += 4) {
                if (j != i && DotA(new_velocity, planes[j]) < 0) goto found;
                if (j + 1 != i && DotB(new_velocity, planes[j + 1]) < 0) { j += 1; goto found; }
                if (j + 2 != i && DotB(new_velocity, planes[j + 2]) < 0) { j += 2; goto found; }
                if (j + 3 != i && DotB(new_velocity, planes[j + 3]) < 0) { j += 3; goto found; }
            }
            for (; j < numplanes; j++)
                if (j != i && DotA(new_velocity, planes[j]) < 0) break;
        found:
            if (j == numplanes) break;
        }
        if (i != numplanes) {   /* go along this plane */
            for (int k = 0; k < 3; k++) ent->v.velocity[k] = new_velocity[k];
        } else {                /* go along the crease */
            if (numplanes != 2) break;
            xreal dir0 = (xreal)planes[1][2] * planes[0][1] - (xreal)planes[1][1] * planes[0][2];
            xreal dir1 = (xreal)planes[1][0] * planes[0][2] - (xreal)planes[1][2] * planes[0][0];
            xreal dir2 = (xreal)planes[1][1] * planes[0][0] - (xreal)planes[1][0] * planes[0][1];
            float dir2f = (float)dir2;
            d = (float)((dir2 * ent->v.velocity[2] + dir0 * ent->v.velocity[0]) + dir1 * ent->v.velocity[1]);
            ent->v.velocity[0] = (float)(dir0 * d);
            ent->v.velocity[1] = (float)(dir1 * d);
            ent->v.velocity[2] = dir2f * d;
        }
        /* if original velocity is against the original velocity, stop dead to avoid tiny occilations in sloping corners */
        if (((xreal)primal_velocity[2] * ent->v.velocity[2] + (xreal)primal_velocity[0] * ent->v.velocity[0]) + (xreal)primal_velocity[1] * ent->v.velocity[1] <= 0) {
            ent->v.velocity[0] = vec3_origin[0]; ent->v.velocity[1] = vec3_origin[1]; ent->v.velocity[2] = vec3_origin[2];
            break;
        }
    }
    return blocked;
}

GLOBAL(cvar_t, sv_gravity);                     /* 3799F8 */

/* 0A4480: SV_AddGravity (eax = ent) */
void SV_AddGravity(edict_t *ent)
{
    xreal ent_gravity = ent->v.gravity != 0.0f ? (xreal)ent->v.gravity : 1.0f;
    xreal v = (xreal)ent->v.velocity[2] - (xreal)sv_gravity.value * ent_gravity * host_frametime;
    xreal b = ent->v.basevelocity[2];
    ent->v.basevelocity[2] = 0;
    ent->v.velocity[2] = (float)(v + b * host_frametime);
    SV_CheckVelocity(ent);
}

void SV_LinkEdict(edict_t *ent, int touch_triggers);
#define MOVETYPE_FLYMISSILE 9

/* 0A44F0: SV_PushEntity (ecx = push; ent on the stack): does not change the entity's velocity at all */
trace_t SV_PushEntity(edict_t *ent, const float *push)
{
    float end[3];
    int moveType, monsterClip = (ent->v.flags & FL_MONSTERCLIP) != 0;
    end[0] = ent->v.origin[0] + push[0];
    end[1] = push[1] + ent->v.origin[1];
    end[2] = push[2] + ent->v.origin[2];
    if (ent->v.movetype == MOVETYPE_FLYMISSILE) moveType = MOVE_MISSILE;
    else if (ent->v.solid == SOLID_TRIGGER || ent->v.solid == SOLID_NOT) moveType = MOVE_NOMONSTERS;   /* only clip against bmodels */
    else moveType = MOVE_NORMAL;
    trace_t trace = SV_Move(ent->v.origin, ent->v.mins, ent->v.maxs, end, moveType, ent, monsterClip);
    if (trace.fraction != 0.0f) { ent->v.origin[0] = trace.endpos[0]; ent->v.origin[1] = trace.endpos[1]; ent->v.origin[2] = trace.endpos[2]; }
    SV_LinkEdict(ent, 1);
    if (trace.ent) SV_Impact(ent, (edict_t *)trace.ent, &trace);
    return trace;
}

edict_t *SV_TestEntityPosition(edict_t *ent);
GLOBAL(int, sv_num_edicts);                     /* 62B418: sv.num_edicts */
typedef float vec3_arr_t[3];
GLOBAL(vec3_arr_t *, g_moved_from);             /* 5EF7AC */
extern edict_t *sv_edicts;
GLOBAL(edict_t **, g_moved_edict);              /* 5EF7A8 */
#define MOVETYPE_NONE 0
#define MOVETYPE_NOCLIP 8

/* 0A4600: SV_PushMove (eax = pusher; movetime on the stack) */
void SV_PushMove(edict_t *pusher, float movetime)
{
    float move[3], mins[3], maxs[3], pushorig[3], entorig[3];
    int i, e, num_moved;
    if (pusher->v.velocity[0] == 0.0f && pusher->v.velocity[1] == 0.0f && pusher->v.velocity[2] == 0.0f) {
        pusher->v.ltime = movetime + pusher->v.ltime;
        return;
    }
    pushorig[0] = pusher->v.origin[0]; pushorig[1] = pusher->v.origin[1]; pushorig[2] = pusher->v.origin[2];
    for (i = 0; i < 3; i++) {
        xreal m = (xreal)movetime * pusher->v.velocity[i];
        move[i] = (float)m;
        mins[i] = (float)(m + pusher->v.absmin[i]);
        maxs[i] = move[i] + pusher->v.absmax[i];
        pusher->v.origin[i] = move[i] + pusher->v.origin[i];
    }
    pusher->v.ltime = movetime + pusher->v.ltime;
    SV_LinkEdict(pusher, 0);
    if (pusher->v.solid == SOLID_NOT) return;
    /* see if any solid entities are inside the final position */
    num_moved = 0;
    for (e = 1; e < sv_num_edicts; e++) {
        edict_t *check = (edict_t *)((char *)sv_edicts + e * sizeof(edict_t));
        if (check->free) continue;
        if (check->v.movetype == MOVETYPE_PUSH || check->v.movetype == MOVETYPE_NONE ||
            check->v.movetype == MOVETYPE_FOLLOW || check->v.movetype == MOVETYPE_NOCLIP) continue;
        /* if the entity is standing on the pusher, it will definately be moved */
        if (!(check->v.flags & FL_ONGROUND) || check->v.groundentity != pusher) {
            if (check->v.absmin[0] >= maxs[0] || check->v.absmin[1] >= maxs[1] || check->v.absmin[2] >= maxs[2] ||
                check->v.absmax[0] <= mins[0] || check->v.absmax[1] <= mins[1] || check->v.absmax[2] <= mins[2]) continue;
            /* see if the ent's bbox is inside the pusher's final position */
            if (!SV_TestEntityPosition(check)) continue;
        }
        /* remove the onground flag for non-players */
        if (check->v.movetype != MOVETYPE_WALK) check->v.flags &= ~FL_ONGROUND;
        /* save original position of contacted entity */
        entorig[0] = check->v.origin[0]; entorig[1] = check->v.origin[1]; entorig[2] = check->v.origin[2];
        g_moved_from[num_moved][0] = check->v.origin[0];
        g_moved_from[num_moved][1] = check->v.origin[1];
        g_moved_from[num_moved][2] = check->v.origin[2];
        g_moved_edict[num_moved] = check;
        num_moved++;
        /* try moving the contacted entity */
        pusher->v.solid = SOLID_NOT;
        SV_PushEntity(check, move);
        pusher->v.solid = SOLID_BSP;
        /* if it is still inside the pusher, block */
        if (!SV_TestEntityPosition(check)) continue;
        if (check->v.mins[0] == check->v.maxs[0]) continue;
        if (check->v.solid == SOLID_NOT || check->v.solid == SOLID_TRIGGER) {   /* corpse */
            check->v.mins[0] = check->v.mins[1] = 0;
            check->v.maxs[0] = check->v.maxs[1] = 0;
            check->v.maxs[2] = check->v.mins[2];
            continue;
        }
        check->v.origin[0] = entorig[0]; check->v.origin[1] = entorig[1]; check->v.origin[2] = entorig[2];
        SV_LinkEdict(check, 1);
        pusher->v.origin[0] = pushorig[0]; pusher->v.origin[1] = pushorig[1]; pusher->v.origin[2] = pushorig[2];
        SV_LinkEdict(pusher, 0);
        pusher->v.ltime = pusher->v.ltime - movetime;
        gEntityInterface.pfnBlocked(pusher, check);
        /* move back any entities we already moved */
        for (i = 0; i < num_moved; i++) {
            g_moved_edict[i]->v.origin[0] = g_moved_from[i][0];
            g_moved_edict[i]->v.origin[1] = g_moved_from[i][1];
            g_moved_edict[i]->v.origin[2] = g_moved_from[i][2];
            SV_LinkEdict(g_moved_edict[i], 0);
        }
        return;
    }
}

void AngleVectors(const float *angles, float *forward, float *right, float *up);
void AngleVectorsTranspose(const float *angles, float *forward, float *right, float *up);
GLOBAL(int, sv_max_edicts);                     /* 62B41C: sv.max_edicts */
static xreal Dot3(const float *a, xreal v0, xreal v1, xreal v2) { return ((xreal)a[2] * v2 + (xreal)a[1] * v1) + (xreal)a[0] * v0; }

/* 0A4A30: SV_PushRotate (pusher, movetime): false when blocked */
int SV_PushRotate(edict_t *pusher, float movetime)
{
    float amove[3], pushorig[3], entorig[3], move[3], org2[3];
    float forward[3], right[3], up[3], forwardNow[3], rightNow[3], upNow[3];
    int i, e, num_moved;
    if (pusher->v.avelocity[0] == 0.0f && pusher->v.avelocity[1] == 0.0f && pusher->v.avelocity[2] == 0.0f) {
        pusher->v.ltime = movetime + pusher->v.ltime;
        return 1;
    }
    for (i = 0; i < 3; i++) amove[i] = movetime * pusher->v.avelocity[i];
    AngleVectors(pusher->v.angles, forward, right, up);
    pushorig[0] = pusher->v.angles[0]; pushorig[1] = pusher->v.angles[1]; pushorig[2] = pusher->v.angles[2];
    for (i = 0; i < 3; i++) pusher->v.angles[i] = amove[i] + pusher->v.angles[i];
    AngleVectorsTranspose(pusher->v.angles, forwardNow, rightNow, upNow);
    pusher->v.ltime = movetime + pusher->v.ltime;
    SV_LinkEdict(pusher, 0);
    if (pusher->v.solid == SOLID_NOT) return 1;
    /* see if any solid entities are inside the final position */
    num_moved = 0;
    for (e = 1; e < sv_num_edicts; e++) {
        edict_t *check = (edict_t *)((char *)sv_edicts + e * sizeof(edict_t));
        if (check->free) continue;
        if (check->v.movetype == MOVETYPE_PUSH || check->v.movetype == MOVETYPE_NONE ||
            check->v.movetype == MOVETYPE_FOLLOW || check->v.movetype == MOVETYPE_NOCLIP) continue;
        if (!(check->v.flags & FL_ONGROUND) || check->v.groundentity != pusher) {
            if (check->v.absmin[0] >= pusher->v.absmax[0] || check->v.absmin[1] >= pusher->v.absmax[1] ||
                check->v.absmin[2] >= pusher->v.absmax[2] || check->v.absmax[0] <= pusher->v.absmin[0] ||
                check->v.absmax[1] <= pusher->v.absmin[1] || check->v.absmax[2] <= pusher->v.absmin[2]) continue;
            if (!SV_TestEntityPosition(check)) continue;
        }
        if (check->v.movetype != MOVETYPE_WALK) check->v.flags &= ~FL_ONGROUND;
        entorig[0] = check->v.origin[0]; entorig[1] = check->v.origin[1]; entorig[2] = check->v.origin[2];
        g_moved_from[num_moved][0] = check->v.origin[0];
        g_moved_from[num_moved][1] = check->v.origin[1];
        g_moved_from[num_moved][2] = check->v.origin[2];
        g_moved_edict[num_moved] = check;
        num_moved++;
        if (num_moved >= sv_max_edicts) Sys_Error("Out of edicts in simulator!\n");
        /* the offset from the pusher, rotated by the move (org0 and org1 stay on the x87 stack) */
        xreal o0, o1;
        float o2;
        if (check->v.movetype == MOVETYPE_PUSHSTEP) {
            xreal mid0 = ((xreal)check->v.absmax[0] + check->v.absmin[0]) * 0.5;
            float mid1 = (float)(((xreal)check->v.absmax[1] + check->v.absmin[1]) * 0.5);
            float mid2 = (float)(((xreal)check->v.absmax[2] + check->v.absmin[2]) * 0.5);
            o0 = mid0 - pusher->v.origin[0];
            o1 = (xreal)mid1 - pusher->v.origin[1];
            o2 = (float)((xreal)mid2 - pusher->v.origin[2]);
        } else {
            o0 = (xreal)check->v.origin[0] - pusher->v.origin[0];
            o1 = (xreal)check->v.origin[1] - pusher->v.origin[1];
            o2 = (float)((xreal)check->v.origin[2] - pusher->v.origin[2]);
        }
        xreal t0 = Dot3(forward, o0, o1, o2);
        xreal t1 = -Dot3(right, o0, o1, o2);
        xreal t2 = Dot3(up, o0, o1, o2);
        org2[0] = (float)Dot3(forwardNow, t0, t1, t2);
        org2[1] = (float)Dot3(rightNow, t0, t1, t2);
        org2[2] = (float)Dot3(upNow, t0, t1, t2);
        move[0] = (float)(org2[0] - o0);
        move[1] = (float)(org2[1] - o1);
        move[2] = org2[2] - o2;
        /* try moving the contacted entity */
        pusher->v.solid = SOLID_NOT;
        SV_PushEntity(check, move);
        pusher->v.solid = SOLID_BSP;
        if (check->v.movetype != MOVETYPE_PUSHSTEP) {
            if (check->v.flags & FL_CLIENT) {
                check->v.avelocity[1] = amove[1] + check->v.avelocity[1];
                check->v.fixangle = 2;
            } else check->v.angles[1] = amove[1] + check->v.angles[1];
        }
        /* if it is still inside the pusher, block */
        if (!SV_TestEntityPosition(check)) continue;
        if (check->v.mins[0] == check->v.maxs[0]) continue;
        if (check->v.solid == SOLID_NOT || check->v.solid == SOLID_TRIGGER) {   /* corpse */
            check->v.mins[0] = check->v.mins[1] = 0;
            check->v.maxs[0] = check->v.maxs[1] = 0;
            check->v.maxs[2] = check->v.mins[2];
            continue;
        }
        check->v.origin[0] = entorig[0]; check->v.origin[1] = entorig[1]; check->v.origin[2] = entorig[2];
        SV_LinkEdict(check, 1);
        pusher->v.angles[0] = pushorig[0]; pusher->v.angles[1] = pushorig[1]; pusher->v.angles[2] = pushorig[2];
        SV_LinkEdict(pusher, 0);
        pusher->v.ltime = pusher->v.ltime - movetime;
        gEntityInterface.pfnBlocked(pusher, check);
        /* move back any entities we already moved */
        for (i = 0; i < num_moved; i++) {
            edict_t *moved = g_moved_edict[i];
            moved->v.origin[0] = g_moved_from[i][0];
            moved->v.origin[1] = g_moved_from[i][1];
            moved->v.origin[2] = g_moved_from[i][2];
            if (moved->v.flags & FL_CLIENT) moved->v.avelocity[1] = 0;
            else if (moved->v.movetype != MOVETYPE_PUSHSTEP) moved->v.angles[1] = moved->v.angles[1] - amove[1];
            SV_LinkEdict(moved, 0);
        }
        return 0;
    }
    return 1;
}

#define FL_ALWAYSTHINK (1 << 21)

/* 0A50A0: SV_Physics_Pusher (esi = ent) */
void SV_Physics_Pusher(edict_t *ent)
{
    float oldltime = ent->v.ltime, thinktime = ent->v.nextthink, movetime;
    if (thinktime < (xreal)ent->v.ltime + host_frametime) {
        movetime = thinktime - ent->v.ltime;
        if (movetime < 0) goto think;
    } else movetime = (float)host_frametime;
    if (movetime != 0.0f) {
        if (ent->v.avelocity[0] == 0.0f && ent->v.avelocity[1] == 0.0f && ent->v.avelocity[2] == 0.0f)
            SV_PushMove(ent, movetime);
        else if (ent->v.velocity[0] == 0.0f && ent->v.velocity[1] == 0.0f && ent->v.velocity[2] == 0.0f)
            SV_PushRotate(ent, movetime);
        else if (SV_PushRotate(ent, movetime)) {
            float savetime = ent->v.ltime;
            /* reset the local time to what it was before we rotated */
            ent->v.ltime = oldltime;
            SV_PushMove(ent, movetime);
            if (ent->v.ltime < savetime) ent->v.ltime = savetime;
        }
    }
think:
    if (thinktime > oldltime && ((ent->v.flags & FL_ALWAYSTHINK) || thinktime <= ent->v.ltime)) {
        ent->v.nextthink = 0;
        gGlobalVariables.time = (float)sv_time;
        gEntityInterface.pfnThink(ent);
    }
}

int SV_PointContents(const float *p);
extern int sv_groupmask;
#define CONTENTS_WATER -3
#define CONTENTS_CURRENT_0 -9
#define CONTENTS_CURRENT_DOWN -14
GLOBAL(vec3_t, current_table[6]);               /* 379B00: the push of the CONTENTS_CURRENT_* waters */

/* 0A5250: SV_CheckWater (esi = ent): sets waterlevel / watertype; true when the entity is at least waist deep */
int SV_CheckWater(edict_t *ent)
{
    float point[3];
    int cont;
    point[0] = (float)(((xreal)ent->v.absmax[0] + ent->v.absmin[0]) * 0.5);
    point[1] = (float)(((xreal)ent->v.absmax[1] + ent->v.absmin[1]) * 0.5);
    point[2] = ent->v.absmin[2] + 1.0f;
    ent->v.waterlevel = 0;
    ent->v.watertype = CONTENTS_EMPTY;
    sv_groupmask = ent->v.groupinfo;
    cont = SV_PointContents(point);
    if (cont <= CONTENTS_WATER && cont > CONTENTS_TRANSLUCENT) {
        int truecont = cont;
        ent->v.watertype = cont;
        ent->v.waterlevel = 1;
        if (ent->v.absmin[2] == ent->v.absmax[2]) ent->v.waterlevel = 3;   /* a point entity */
        else {
            point[2] = (float)(((xreal)ent->v.absmin[2] + ent->v.absmax[2]) * 0.5);
            sv_groupmask = ent->v.groupinfo;
            cont = SV_PointContents(point);
            if (cont <= CONTENTS_WATER && cont > CONTENTS_TRANSLUCENT) {
                ent->v.waterlevel = 2;
                sv_groupmask = ent->v.groupinfo;
                point[0] = point[0] + ent->v.view_ofs[0];
                point[1] = point[1] + ent->v.view_ofs[1];
                point[2] = point[2] + ent->v.view_ofs[2];
                cont = SV_PointContents(point);
                if (cont <= CONTENTS_WATER && cont > CONTENTS_TRANSLUCENT) ent->v.waterlevel = 3;
            }
        }
        if (truecont <= CONTENTS_CURRENT_0 && truecont >= CONTENTS_CURRENT_DOWN) {
            xreal scale = ent->v.waterlevel * 50.0;
            for (int i = 0; i < 3; i++)
                ent->v.basevelocity[i] = (float)(scale * current_table[CONTENTS_CURRENT_0 - truecont][i] + ent->v.basevelocity[i]);
        }
    }
    return ent->v.waterlevel > 1;
}

/* 0A5430: SV_RecursiveWaterLevel: bisects for the water surface above center; the result stays on the x87 stack */
xreal SV_RecursiveWaterLevel(const float *center, float out, float in, int count)
{
    float test[3];
    xreal offset = ((xreal)out - in) * 0.5 + in;
    if (++count > 5) return offset;
    test[0] = center[0];
    test[1] = center[1];
    test[2] = (float)(offset + center[2]);
    if (SV_PointContents(test) == CONTENTS_WATER) return SV_RecursiveWaterLevel(center, out, (float)offset, count);
    return SV_RecursiveWaterLevel(center, (float)offset, in, count);
}

/* 0A54B0: SV_Submerged (esi = ent): how deep the entity is in the water */
xreal SV_Submerged(edict_t *ent)
{
    float center[3], start, end, point[3];
    center[0] = (float)(((xreal)ent->v.absmax[0] + ent->v.absmin[0]) * 0.5);
    center[1] = (float)(((xreal)ent->v.absmax[1] + ent->v.absmin[1]) * 0.5);
    center[2] = (float)(((xreal)ent->v.absmin[2] + ent->v.absmax[2]) * 0.5);
    start = ent->v.absmin[2] - center[2];
    switch (ent->v.waterlevel) {
    case 1:
        return SV_RecursiveWaterLevel(center, 0.0f, start, 0) - start;
    case 3:
        point[0] = center[0]; point[1] = center[1]; point[2] = ent->v.absmax[2];
        sv_groupmask = ent->v.groupinfo;
        if (SV_PointContents(point) == CONTENTS_WATER) return (xreal)ent->v.maxs[2] - ent->v.mins[2];
        /* fall through */
    case 2:
        end = ent->v.absmax[2] - center[2];
        return SV_RecursiveWaterLevel(center, end, 0.0f, 0) - start;   /* (sic: GoldSrc subtracts end) */
    }
    return 0.0f;
}

/* 0A55B0: SV_Physics_Follow (eax = ent): just copy angles and origin of the parent */
void SV_Physics_Follow(edict_t *ent)
{
    if (!SV_RunThink(ent)) return;
    edict_t *parent = ent->v.aiment;
    if (!parent) { ent->v.movetype = MOVETYPE_NONE; return; }
    ent->v.origin[0] = parent->v.origin[0] + ent->v.v_angle[0];
    ent->v.origin[1] = parent->v.origin[1] + ent->v.v_angle[1];
    ent->v.origin[2] = parent->v.origin[2] + ent->v.v_angle[2];
    ent->v.angles[0] = parent->v.angles[0];
    ent->v.angles[1] = parent->v.angles[1];
    ent->v.angles[2] = parent->v.angles[2];
    SV_LinkEdict(ent, 1);
}

/* 0A5640: SV_Physics_Noclip (eax = ent): a moving object that doesn't obey physics */
void SV_Physics_Noclip(edict_t *ent)
{
    if (!SV_RunThink(ent)) return;
    xreal ft = host_frametime;
    for (int i = 0; i < 3; i++) ent->v.angles[i] = (float)(ft * ent->v.avelocity[i] + ent->v.angles[i]);
    for (int i = 0; i < 3; i++) ent->v.origin[i] = (float)(ft * ent->v.velocity[i] + ent->v.origin[i]);
    SV_LinkEdict(ent, 0);
}

void SV_StartSound(int recipients, edict_t *entity, int channel, const char *sample, int volume, float attenuation, int fFlags, int pitch);

/* 0A56E0: SV_CheckWaterTransition (eax = ent) */
void SV_CheckWaterTransition(edict_t *ent)
{
    float point[3];
    int cont;
    sv_groupmask = ent->v.groupinfo;
    point[0] = (float)(((xreal)ent->v.absmax[0] + ent->v.absmin[0]) * 0.5);
    point[1] = (float)(((xreal)ent->v.absmax[1] + ent->v.absmin[1]) * 0.5);
    point[2] = ent->v.absmin[2] + 1.0f;
    cont = SV_PointContents(point);
    if (!ent->v.watertype) {   /* just spawned here */
        ent->v.watertype = cont;
        ent->v.waterlevel = 1;
        return;
    }
    if (cont <= CONTENTS_WATER && cont > CONTENTS_TRANSLUCENT) {
        if (ent->v.watertype == CONTENTS_EMPTY) {   /* just crossed into water */
            SV_StartSound(0, ent, 0, "player/pl_wade1.wav", 255, 1.0f, 0, 100);
            ent->v.velocity[2] = (float)(ent->v.velocity[2] * 0.5);
        }
        ent->v.watertype = cont;
        ent->v.waterlevel = 1;
        if (ent->v.absmin[2] == ent->v.absmax[2]) {   /* a point entity */
            ent->v.waterlevel = 3;
            return;
        }
        sv_groupmask = ent->v.groupinfo;
        point[2] = (float)(((xreal)ent->v.absmin[2] + ent->v.absmax[2]) * 0.5);
        cont = SV_PointContents(point);
        if (cont <= CONTENTS_WATER && cont > CONTENTS_TRANSLUCENT) {
            ent->v.waterlevel = 2;
            sv_groupmask = ent->v.groupinfo;
            point[0] = point[0] + ent->v.view_ofs[0];
            point[1] = point[1] + ent->v.view_ofs[1];
            point[2] = point[2] + ent->v.view_ofs[2];
            cont = SV_PointContents(point);
            if (cont <= CONTENTS_WATER && cont > CONTENTS_TRANSLUCENT) ent->v.waterlevel = 3;
        }
    } else {
        if (ent->v.watertype != CONTENTS_EMPTY)   /* just crossed into open */
            SV_StartSound(0, ent, 0, "player/pl_wade2.wav", 255, 1.0f, 0, 100);
        ent->v.watertype = CONTENTS_EMPTY;
        ent->v.waterlevel = 0;
    }
}

int VectorCompare(const float *v1, const float *v2);
GLOBAL(vec3_t, vec_origin);                     /* 551F78 */
#define FL_MONSTER_OR_CLIENT ((1 << 5) | (1 << 3))
#define MOVETYPE_FLY 5
#define MOVETYPE_BOUNCE 10
#define MOVETYPE_BOUNCEMISSILE 11

/* 0A58F0: SV_Physics_Toss (ebx = ent): toss, bounce, and fly movement; when onground, do nothing */
void SV_Physics_Toss(edict_t *ent)
{
    float move[3], backoff;
    int i;
    SV_CheckWater(ent);
    if (!SV_RunThink(ent)) return;   /* regular thinking */
    if (ent->v.velocity[2] > 0.0f || !ent->v.groundentity || (ent->v.groundentity->v.flags & FL_MONSTER_OR_CLIENT))
        ent->v.flags &= ~FL_ONGROUND;
    /* if on ground and not moving, return */
    if ((ent->v.flags & FL_ONGROUND) && VectorCompare(ent->v.velocity, vec_origin)) {
        ent->v.avelocity[0] = vec3_origin[0]; ent->v.avelocity[1] = vec3_origin[1]; ent->v.avelocity[2] = vec3_origin[2];
        if (VectorCompare(ent->v.basevelocity, vec_origin)) return;
    }
    SV_CheckVelocity(ent);
    /* add gravity */
    if (ent->v.movetype != MOVETYPE_FLY && ent->v.movetype != MOVETYPE_BOUNCEMISSILE && ent->v.movetype != MOVETYPE_FLYMISSILE)
        SV_AddGravity(ent);
    /* move angles */
    xreal ft = host_frametime;
    for (i = 0; i < 3; i++) ent->v.angles[i] = (float)(ft * ent->v.avelocity[i] + ent->v.angles[i]);
    /* move origin */
    for (i = 0; i < 3; i++) ent->v.velocity[i] = ent->v.basevelocity[i] + ent->v.velocity[i];
    SV_CheckVelocity(ent);
    ft = host_frametime;
    for (i = 0; i < 3; i++) move[i] = (float)(ft * ent->v.velocity[i]);
    for (i = 0; i < 3; i++) ent->v.velocity[i] = ent->v.velocity[i] - ent->v.basevelocity[i];
    trace_t trace = SV_PushEntity(ent, move);
    SV_CheckVelocity(ent);
    if (trace.allsolid) {   /* entity is trapped in another solid */
        ent->v.velocity[0] = vec3_origin[0]; ent->v.velocity[1] = vec3_origin[1]; ent->v.velocity[2] = vec3_origin[2];
        ent->v.avelocity[0] = vec3_origin[0]; ent->v.avelocity[1] = vec3_origin[1]; ent->v.avelocity[2] = vec3_origin[2];
        return;
    }
    if (trace.fraction == 1.0f) { SV_CheckWaterTransition(ent); return; }
    if (ent->free) return;
    if (ent->v.movetype == MOVETYPE_BOUNCE) backoff = (float)(2.0 - ent->v.friction);
    else if (ent->v.movetype == MOVETYPE_BOUNCEMISSILE) backoff = 2.0f;
    else backoff = 1.0f;
    ClipVelocity(ent->v.velocity, trace.plane.normal, ent->v.velocity, backoff);
    /* stop if on ground */
    if (trace.plane.normal[2] > 0.7) {
        xreal m0 = (xreal)ent->v.basevelocity[0] + ent->v.velocity[0];
        xreal m1 = (xreal)ent->v.velocity[1] + ent->v.basevelocity[1];
        xreal m2 = (xreal)ent->v.basevelocity[2] + ent->v.velocity[2];
        float m2f = (float)m2;
        xreal vel = (m2 * m2f + m1 * m1) + m0 * m0;
        if (m2f < (xreal)sv_gravity.value * host_frametime) {
            /* we're rolling on the ground, add static friction */
            ent->v.flags |= FL_ONGROUND;
            ent->v.groundentity = (edict_t *)trace.ent;
            ent->v.velocity[2] = 0;
        }
        if (!(vel < 900.0f) && (ent->v.movetype == MOVETYPE_BOUNCE || ent->v.movetype == MOVETYPE_BOUNCEMISSILE)) {
            xreal scale = (1.0 - (xreal)trace.fraction) * host_frametime * 0.9;
            xreal s2 = scale * ent->v.velocity[2];
            move[0] = (float)(scale * ent->v.velocity[0]);
            move[1] = (float)(scale * ent->v.velocity[1]);
            move[0] = (float)(scale * ent->v.basevelocity[0] + move[0]);
            move[1] = (float)(scale * ent->v.basevelocity[1] + move[1]);
            move[2] = (float)(scale * ent->v.basevelocity[2] + s2);
            SV_PushEntity(ent, move);
            SV_CheckWaterTransition(ent);
            return;
        }
        ent->v.groundentity = (edict_t *)trace.ent;
        ent->v.flags |= FL_ONGROUND;
        ent->v.velocity[0] = vec3_origin[0]; ent->v.velocity[1] = vec3_origin[1]; ent->v.velocity[2] = vec3_origin[2];
        ent->v.avelocity[0] = vec3_origin[0]; ent->v.avelocity[1] = vec3_origin[1]; ent->v.avelocity[2] = vec3_origin[2];
    }
    /* check for in water */
    SV_CheckWaterTransition(ent);
}

#define FL_INWATER (1 << 4)
#define FL_GODMODE (1 << 6)
#define FL_WATERJUMP (1 << 11)
#define FL_IMMUNE_WATER (1 << 17)
#define FL_IMMUNE_SLIME (1 << 18)
#define FL_IMMUNE_LAVA (1 << 19)
#define CONTENTS_SLIME -4
#define CONTENTS_LAVA -5
#define CHAN_BODY 4
int RandomLong(int lLow, int lHigh);
static const char *const wade_sounds[4] = { "player/pl_wade1.wav", "player/pl_wade2.wav", "player/pl_wade3.wav", "player/pl_wade4.wav" };

/* 0A5D00: SV_WaterMove (eax = ent): drowning, lava / slime damage times, water sounds and water friction */
void SV_WaterMove(edict_t *ent)
{
    int waterlevel, watertype, flags, r;
    float drownlevel;
    if (ent->v.movetype == MOVETYPE_NOCLIP) {
        ent->v.air_finished = (float)(sv_time + 12.0);
        return;
    }
    if (ent->v.health < 0.0f) return;
    drownlevel = ent->v.deadflag == 0 ? 3.0f : 1.0f;
    waterlevel = ent->v.waterlevel;
    watertype = ent->v.watertype;
    flags = ent->v.flags;
    if (!(flags & (FL_IMMUNE_WATER | FL_GODMODE))) {
        if (((flags & FL_SWIM) && waterlevel < drownlevel) || waterlevel >= drownlevel) {
            if (ent->v.air_finished < sv_time && ent->v.pain_finished < sv_time) {
                xreal dmg = (xreal)ent->v.dmg + 2.0f;
                ent->v.dmg = (float)dmg;
                if (dmg > 15.0f) ent->v.dmg = 10.0f;
                ent->v.pain_finished = (float)(sv_time + 1.0);
            }
        } else {
            ent->v.dmg = 2.0f;
            ent->v.air_finished = (float)(sv_time + 12.0);
        }
    }
    if (!waterlevel) {
        if (flags & FL_INWATER) {
            r = RandomLong(0, 3);
            if ((unsigned)r <= 3) SV_StartSound(0, ent, CHAN_BODY, wade_sounds[r], 255, 0.8f, 0, 100);
            ent->v.flags = flags & ~FL_INWATER;
        }
        ent->v.air_finished = (float)(sv_time + 12.0);
        return;
    }
    if (watertype == CONTENTS_LAVA) {
        if (!(flags & (FL_IMMUNE_LAVA | FL_GODMODE)) && ent->v.dmgtime < sv_time) {
            if (ent->v.radsuit_finished < sv_time) ent->v.dmgtime = (float)(sv_time + 0.2);
            else ent->v.dmgtime = (float)(sv_time + 1.0);
        }
    } else if (watertype == CONTENTS_SLIME) {
        if (!(flags & (FL_IMMUNE_SLIME | FL_GODMODE)) && ent->v.dmgtime < sv_time && ent->v.radsuit_finished < sv_time)
            ent->v.dmgtime = (float)(sv_time + 1.0);
    }
    if (!(flags & FL_INWATER)) {
        if (watertype == CONTENTS_WATER) {
            r = RandomLong(0, 3);
            if ((unsigned)r <= 3) SV_StartSound(0, ent, CHAN_BODY, wade_sounds[r], 255, 0.8f, 0, 100);
        }
        ent->v.flags = flags | FL_INWATER;
        ent->v.dmgtime = 0;
    }
    if (!(flags & FL_WATERJUMP)) {
        xreal scale = (xreal)ent->v.waterlevel * host_frametime * -0.8;
        for (int i = 0; i < 3; i++) ent->v.velocity[i] = (float)(scale * ent->v.velocity[i] + ent->v.velocity[i]);
    }
}

int SV_CheckBottom(edict_t *ent);
GLOBAL(cvar_t, sv_friction);                    /* 3799D0 */
GLOBAL(cvar_t, sv_stopspeed);                   /* 3799E4 */
#define FL_FLOAT (1 << 15)
static xreal x87_sqrt(xreal x)
{
#ifdef XREAL_X87
    xreal r; __asm__("fsqrt" : "=t"(r) : "0"(x)); return r;
#else
    return sqrt(x);
#endif
}

/* 0A6060: SV_Physics_Step: monsters freefall when they don't have a ground entity, otherwise all movement is done
 * with discrete steps */
void SV_Physics_Step(edict_t *ent)
{
    int wasonground, inwater, i, x, y;
    SV_WaterMove(ent);
    SV_CheckVelocity(ent);
    wasonground = ent->v.flags & FL_ONGROUND;
    inwater = SV_CheckWater(ent);
    if ((ent->v.flags & FL_FLOAT) && ent->v.waterlevel > 0) {
        float buoyancy = (float)(SV_Submerged(ent) * ent->v.skin * host_frametime);
        SV_AddGravity(ent);
        ent->v.velocity[2] = buoyancy + ent->v.velocity[2];
    }
    /* add gravity except: flying monsters, swimming monsters who are in the water */
    if (!wasonground && !(ent->v.flags & FL_FLY) && (!(ent->v.flags & FL_SWIM) || ent->v.waterlevel <= 0) && !inwater)
        SV_AddGravity(ent);
    for (i = 0; i < 3; i++)
        if (ent->v.velocity[i] != vec_origin[i]) goto moving;
    for (i = 0; i < 3; i++)
        if (ent->v.basevelocity[i] != vec_origin[i]) goto moving;
    if (gGlobalVariables.force_retouch != 0.0f) {
        trace_t trace = SV_Move(ent->v.origin, ent->v.mins, ent->v.maxs, ent->v.origin, MOVE_NORMAL, ent, (ent->v.flags & FL_MONSTERCLIP) != 0);
        /* hentacle impact code */
        if ((trace.fraction < 1.0f || trace.startsolid) && trace.ent) SV_Impact(ent, (edict_t *)trace.ent, &trace);
    }
    goto think;
moving:
    ent->v.flags &= ~FL_ONGROUND;
    /* apply friction, let dead bodies slide a bit */
    if (wasonground && (!(ent->v.health <= 0.0) || SV_CheckBottom(ent))) {
        float *vel = ent->v.velocity;
        xreal speed = x87_sqrt((xreal)vel[0] * vel[0] + (xreal)vel[1] * vel[1]);
        if (speed != 0.0f) {
            xreal friction = (xreal)sv_friction.value * ent->v.friction;
            ent->v.friction = 1.0f;   /* reset the friction modifier */
            xreal control = speed < sv_stopspeed.value ? (xreal)sv_stopspeed.value : speed;
            xreal newspeed = speed - control * friction * host_frametime;
            if (newspeed < 0.0f) newspeed = 0.0f;
            newspeed = newspeed / speed;
            vel[0] = (float)(newspeed * vel[0]);
            vel[1] = (float)(newspeed * vel[1]);
        }
    }
    ent->v.velocity[0] = ent->v.velocity[0] + ent->v.basevelocity[0];
    ent->v.velocity[1] = ent->v.basevelocity[1] + ent->v.velocity[1];
    ent->v.velocity[2] = ent->v.basevelocity[2] + ent->v.velocity[2];
    SV_CheckVelocity(ent);
    SV_FlyMove(ent, (float)host_frametime, 0);
    SV_CheckVelocity(ent);
    ent->v.velocity[0] = ent->v.velocity[0] - ent->v.basevelocity[0];
    ent->v.velocity[1] = ent->v.velocity[1] - ent->v.basevelocity[1];
    ent->v.velocity[2] = ent->v.velocity[2] - ent->v.basevelocity[2];
    SV_CheckVelocity(ent);
    /* determine if it's on solid ground at all */
    {
        float mins[2], maxs[2], point[3];
        mins[0] = ent->v.mins[0] + ent->v.origin[0];
        mins[1] = ent->v.mins[1] + ent->v.origin[1];
        xreal mins2 = (xreal)ent->v.mins[2] + ent->v.origin[2];
        maxs[0] = ent->v.maxs[0] + ent->v.origin[0];
        maxs[1] = ent->v.maxs[1] + ent->v.origin[1];
        point[2] = (float)(mins2 - 1.0f);
        for (x = 0; x <= 1; x++)
            for (y = 0; y <= 1; y++) {
                point[0] = x ? maxs[0] : mins[0];
                point[1] = y ? maxs[1] : mins[1];
                sv_groupmask = ent->v.groupinfo;
                if (SV_PointContents(point) == CONTENTS_SOLID) {
                    ent->v.flags |= FL_ONGROUND;
                    break;
                }
            }
    }
    SV_LinkEdict(ent, 1);
think:
    /* regular thinking */
    SV_RunThink(ent);
    SV_CheckWaterTransition(ent);
}

GLOBAL(int, svs_maxclients);                    /* 636CE8: svs.maxclients */
#define FL_CONVEYOR (1 << 2)
#define FL_BASEVELOCITY (1 << 22)
#define MOVETYPE_TOSS 6
#define MOVETYPE_STEP 4

/* 0A6470: SV_Physics: runs one server frame of physics for every entity but the clients */
void SV_Physics(void)
{
    gGlobalVariables.time = (float)sv_time;
    gEntityInterface.pfnStartFrame();   /* let the progs know that a new frame has started */
    for (int i = 0; i < sv_num_edicts; i++) {
        edict_t *ent = (edict_t *)((char *)sv_edicts + i * sizeof(edict_t));
        if (ent->free) continue;
        if (gGlobalVariables.force_retouch != 0.0f) SV_LinkEdict(ent, 1);   /* force retouch even for stationary */
        if (i > 0 && i <= svs_maxclients) continue;
        if (ent->v.flags & FL_ONGROUND) {
            edict_t *groundentity = ent->v.groundentity;
            if (groundentity && (groundentity->v.flags & FL_CONVEYOR)) {
                xreal speed = groundentity->v.speed;
                if (ent->v.flags & FL_BASEVELOCITY) {
                    for (int k = 0; k < 3; k++) ent->v.basevelocity[k] = (float)(speed * groundentity->v.movedir[k] + ent->v.basevelocity[k]);
                } else {
                    for (int k = 0; k < 3; k++) ent->v.basevelocity[k] = (float)(speed * groundentity->v.movedir[k]);
                }
                ent->v.flags |= FL_BASEVELOCITY;
            }
        }
        if (!(ent->v.flags & FL_BASEVELOCITY)) {
            /* apply momentum (add in half of the previous frame of velocity first) */
            xreal scale = host_frametime * 0.5 + 1.0;
            for (int k = 0; k < 3; k++) ent->v.velocity[k] = (float)(scale * ent->v.basevelocity[k] + ent->v.velocity[k]);
            ent->v.basevelocity[0] = vec3_origin[0]; ent->v.basevelocity[1] = vec3_origin[1]; ent->v.basevelocity[2] = vec3_origin[2];
        }
        ent->v.flags &= ~FL_BASEVELOCITY;
        switch (ent->v.movetype) {
        case MOVETYPE_PUSH: SV_Physics_Pusher(ent); break;
        case MOVETYPE_NONE: SV_RunThink(ent); break;
        case MOVETYPE_FOLLOW: SV_Physics_Follow(ent); break;
        case MOVETYPE_NOCLIP: SV_Physics_Noclip(ent); break;
        case MOVETYPE_STEP:
        case MOVETYPE_PUSHSTEP: SV_Physics_Step(ent); break;
        case MOVETYPE_TOSS:
        case MOVETYPE_BOUNCE:
        case MOVETYPE_BOUNCEMISSILE:
        case MOVETYPE_FLY:
        case MOVETYPE_FLYMISSILE: SV_Physics_Toss(ent); break;
        default: Sys_Error("SV_Physics: %s bad movetype %d", pr_strings + ent->v.classname, ent->v.movetype);
        }
        if (ent->v.flags & FL_KILLME) ED_Free(ent);
    }
    if (gGlobalVariables.force_retouch != 0.0f) gGlobalVariables.force_retouch = gGlobalVariables.force_retouch - 1.0f;
}

/* 0A6700: SV_Trace_Toss (ecx = ent, ebx = ignore): where a tossed copy of ent first hits something other than
 * ignore, in 0.05 s steps.  SV_AddGravity inlined. */
trace_t SV_Trace_Toss(edict_t *ent, edict_t *ignore)
{
    edict_t tempent, *tent = &tempent;
    trace_t trace;
    float end[3];
    double save_frametime = host_frametime;
    host_frametime = 0.05;
    Q_memcpy(&tempent, ent, sizeof(edict_t));
    do {
        SV_CheckVelocity(tent);
        SV_AddGravity(tent);
        xreal ft = host_frametime;
        for (int i = 0; i < 3; i++) tent->v.angles[i] = (float)(ft * tent->v.avelocity[i] + tent->v.angles[i]);
        xreal move0 = (xreal)tent->v.velocity[0] * ft;
        float move1 = (float)(tent->v.velocity[1] * ft), move2 = (float)(tent->v.velocity[2] * ft);
        end[0] = (float)(tent->v.origin[0] + move0);
        end[1] = tent->v.origin[1] + move1;
        end[2] = tent->v.origin[2] + move2;
        trace = SV_Move(tent->v.origin, tent->v.mins, tent->v.maxs, end, MOVE_NORMAL, tent, 0);
        tent->v.origin[0] = trace.endpos[0]; tent->v.origin[1] = trace.endpos[1]; tent->v.origin[2] = trace.endpos[2];
    } while (!trace.ent || trace.ent == ignore);
    host_frametime = save_frametime;
    return trace;
}
