/* world_w1.c - server world: entity hulls, area nodes, linking and tracing (GoldSrc world.c), decompiled from
 * default.xbe.  SV_HullPointContents / SV_RecursiveHullCheck / SV_InitBoxHull live in world.c. */
#include "sv_world_w1.h"
#ifdef XREAL_X87
#pragma GCC optimize ("excess-precision=standard")   /* float variables round as the original stores them */
#endif

void Sys_Error(const char *fmt, ...);
int SV_HullPointContents(hull_t *hull, int num, const float *p);
int SV_RecursiveHullCheck(hull_t *hull, int num, float p1f, float p2f, const float *p1, const float *p2, trace_t *trace);
int BoxOnPlaneSide(const float *emins, const float *emaxs, const mplane_t *p);


GLOBAL(DLL_FUNCTIONS_w1, gEntityInterface);     /* 5EF1A0 */
GLOBAL(model_t *, sv_models[512]);              /* 620110: sv.models */
GLOBAL(model_t *, sv_worldmodel);               /* 5EF8F0: sv.worldmodel */
GLOBAL(edict_t *, sv_edicts);                   /* 62B420: sv.edicts */
GLOBAL(double, sv_time);                        /* 5EF7D0: sv.time */
GLOBAL(globalvars_t, gGlobalVariables);        /* 63B000 */
GLOBAL(char *, pr_strings);                     /* 3791EC */
GLOBAL(int, sv_groupop);                         /* 551ECC */
GLOBAL(int, sv_touchlinks_busy);                /* 55203C */
GLOBAL(areanode_t, sv_areanodes[32]);           /* 5E0F80 */
GLOBAL(int, sv_numareanodes);                   /* 5E1380 */
extern hull_t box_hull;                         /* world.c */
extern mplane_t box_planes[6];

#define AREA_DEPTH 4

/* p2 (docs/server_cpu_p2.md): the traces' zeroing of trace_t / moveclip_t. On the Vita it is inline stores of the
 * same zero bytes (gcc expands a constant-size __builtin_memset) instead of a call to Q_memset's word loop; the
 * test build keeps the original's call. */
#ifdef PLATFORM_VITA
#define SV_ZERO(p, n) __builtin_memset((p), 0, (n))
#else
#define SV_ZERO(p, n) Q_memset((p), 0, (n))
#endif

/* 0B7380: SV_HullForBsp (ebx = ent, esi = offset; mins, maxs on the stack) */
hull_t *SV_HullForBsp(edict_t *ent, const float *mins, const float *maxs, float *offset)
{
    model_t *model = sv_models[ent->v.modelindex];
    if (!model || model->type != mod_brush) {
        if (!model) Sys_Error("Hit a %s with no model (%s)", pr_strings + ent->v.classname, pr_strings + ent->v.model);
        Sys_Error("Hit a %s with no model (%s)", pr_strings + ent->v.classname, pr_strings + ent->v.model);
        Sys_Error("MOVETYPE_PUSH with a non bsp model");
    }
    xreal size0 = (xreal)maxs[0] - mins[0];
    float size2 = maxs[2] - mins[2];
    hull_t *hull;
    if (size0 <= 8.0f) {
        hull = &model->hulls[0];
        offset[0] = hull->clip_mins[0]; offset[1] = hull->clip_mins[1]; offset[2] = hull->clip_mins[2];
    } else {
        if (size0 <= 36.0f) hull = size2 <= 36.0f ? &model->hulls[3] : &model->hulls[1];
        else hull = &model->hulls[2];
        offset[0] = hull->clip_mins[0] - mins[0];
        offset[1] = hull->clip_mins[1] - mins[1];
        offset[2] = hull->clip_mins[2] - mins[2];
    }
    offset[0] = ent->v.origin[0] + offset[0];
    offset[1] = ent->v.origin[1] + offset[1];
    offset[2] = ent->v.origin[2] + offset[2];
    return hull;
}

/* 0B74B0: SV_HullForEntity (ecx = ent, edi = maxs, eax = offset; mins on the stack).  SV_HullForBox inlined. */
hull_t *SV_HullForEntity(edict_t *ent, const float *mins, const float *maxs, float *offset)
{
    if (ent->v.solid == SOLID_BSP) {
        if (ent->v.movetype != MOVETYPE_PUSH && ent->v.movetype != MOVETYPE_PUSHSTEP)
            Sys_Error("SOLID_BSP without MOVETYPE_PUSH");
        return SV_HullForBsp(ent, mins, maxs, offset);
    }
    box_planes[1].dist = ent->v.mins[0] - maxs[0];
    box_planes[3].dist = ent->v.mins[1] - maxs[1];
    box_planes[5].dist = ent->v.mins[2] - maxs[2];
    box_planes[0].dist = ent->v.maxs[0] - mins[0];
    box_planes[2].dist = ent->v.maxs[1] - mins[1];
    box_planes[4].dist = ent->v.maxs[2] - mins[2];
    offset[0] = ent->v.origin[0]; offset[1] = ent->v.origin[1]; offset[2] = ent->v.origin[2];
    return &box_hull;
}

static void ClearLink(link_t *l) { l->prev = l->next = l; }
static void RemoveLink(link_t *l) { l->next->prev = l->prev; l->prev->next = l->next; }
static void InsertLinkBefore(link_t *l, link_t *before)
{
    l->next = before; l->prev = before->prev; l->prev->next = l; l->next->prev = l;
}
#define EDICT_FROM_AREA(l) ((edict_t *)((char *)(l) - 8))

/* 0B7590: SV_CreateAreaNode */
areanode_t *SV_CreateAreaNode(int depth, const float *mins, const float *maxs)
{
    areanode_t *anode = &sv_areanodes[sv_numareanodes++];
    ClearLink(&anode->trigger_edicts);
    ClearLink(&anode->solid_edicts);
    if (depth == AREA_DEPTH) {
        anode->axis = -1;
        anode->children[0] = anode->children[1] = 0;
        return anode;
    }
    anode->axis = (xreal)maxs[0] - mins[0] > (xreal)maxs[1] - mins[1] ? 0 : 1;
    anode->dist = (float)(((xreal)mins[anode->axis] + maxs[anode->axis]) * 0.5);
    float mins1[3], maxs1[3], mins2[3], maxs2[3];
    for (int i = 0; i < 3; i++) { mins1[i] = mins2[i] = mins[i]; maxs1[i] = maxs2[i] = maxs[i]; }
    maxs1[anode->axis] = mins2[anode->axis] = anode->dist;
    anode->children[0] = SV_CreateAreaNode(depth + 1, mins2, maxs2);
    anode->children[1] = SV_CreateAreaNode(depth + 1, mins1, maxs1);
    return anode;
}

/* 0B76B0: SV_TouchLinks */
void SV_TouchLinks(edict_t *ent, areanode_t *node)
{
    for (;;) {
        link_t *l, *next;
        for (l = node->trigger_edicts.next; l != &node->trigger_edicts; l = next) {
            next = l->next;
            edict_t *touch = EDICT_FROM_AREA(l);
            if (touch == ent) continue;
            if (touch->v.groupinfo && ent->v.groupinfo) {
                if (sv_groupop == 0) { if (!(touch->v.groupinfo & ent->v.groupinfo)) continue; }
                else if (sv_groupop == 1 && (touch->v.groupinfo & ent->v.groupinfo)) continue;
            }
            if (touch->v.solid != SOLID_TRIGGER) continue;
            if (ent->v.absmin[0] > touch->v.absmax[0] || ent->v.absmin[1] > touch->v.absmax[1] ||
                ent->v.absmin[2] > touch->v.absmax[2] || ent->v.absmax[0] < touch->v.absmin[0] ||
                ent->v.absmax[1] < touch->v.absmin[1] || ent->v.absmax[2] < touch->v.absmin[2]) continue;
            model_t *mod = sv_models[touch->v.modelindex];
            if (mod && mod->type == mod_brush) {
                float offset[3], test[3];
                hull_t *hull = SV_HullForBsp(touch, ent->v.mins, ent->v.maxs, offset);
                test[0] = ent->v.origin[0] - offset[0];
                test[1] = ent->v.origin[1] - offset[1];
                test[2] = ent->v.origin[2] - offset[2];
                if (SV_HullPointContents(hull, hull->firstclipnode, test) != CONTENTS_SOLID) continue;
            }
            gGlobalVariables.time = (float)sv_time;
            gEntityInterface.pfnTouch(touch, ent);
        }
        if (node->axis == -1) return;
        if (ent->v.absmax[node->axis] > node->dist) SV_TouchLinks(ent, node->children[0]);
        if (!(ent->v.absmin[node->axis] < node->dist)) return;
        node = node->children[1];
    }
}

/* 0B78A0: SV_FindTouchedLeafs.  A full leaf list marks num_leafs = MAX_ENT_LEAFS + 1. */
void SV_FindTouchedLeafs(edict_t *ent, mnode_t *node, int *topnode)
{
    for (;;) {
        if (node->contents == CONTENTS_SOLID) return;
        if (node->contents < 0) {
            if (ent->num_leafs >= MAX_ENT_LEAFS) { ent->num_leafs = MAX_ENT_LEAFS + 1; return; }
            ent->leafnums[ent->num_leafs] = (short)((mleaf_t *)node - sv_worldmodel->leafs - 1);
            ent->num_leafs++;
            return;
        }
        mplane_t *splitplane = node->plane;
        int sides;
        if (splitplane->type < 3) {
            if (splitplane->dist <= ent->v.absmin[splitplane->type]) sides = 1;
            else if (splitplane->dist >= ent->v.absmax[splitplane->type]) sides = 2;
            else sides = 3;
        } else sides = BoxOnPlaneSide(ent->v.absmin, ent->v.absmax, splitplane);
        if (sides == 3 && *topnode == -1) *topnode = node - sv_worldmodel->nodes;
        if (sides & 1) SV_FindTouchedLeafs(ent, node->children[0], topnode);
        if (!(sides & 2)) return;
        node = node->children[1];
    }
}

/* 0B79C0: SV_LinkEdict (esi = ent; touch_triggers on the stack).  SV_UnlinkEdict inlined. */
void SV_LinkEdict(edict_t *ent, int touch_triggers)
{
    if (ent->area.prev) { RemoveLink(&ent->area); ent->area.next = ent->area.prev = 0; }
    if (ent == sv_edicts || ent->free) return;
    gEntityInterface.pfnSetAbsBox(ent);
    if (ent->v.movetype == MOVETYPE_FOLLOW && ent->v.aiment) {
        ent->headnode = ent->v.aiment->headnode;
        ent->num_leafs = ent->v.aiment->num_leafs;
        Q_memcpy(ent->leafnums, ent->v.aiment->leafnums, sizeof(ent->leafnums));
    } else {
        int topnode = -1;
        ent->num_leafs = 0;
        ent->headnode = -1;
        if (ent->v.modelindex) SV_FindTouchedLeafs(ent, sv_worldmodel->nodes, &topnode);
        if (ent->num_leafs > MAX_ENT_LEAFS) {
            ent->headnode = topnode;
            ent->num_leafs = 0;
            Q_memset(ent->leafnums, 0xFF, sizeof(ent->leafnums));
        }
    }
    if (ent->v.solid == SOLID_NOT && ent->v.skin >= -1) return;
    if (ent->v.solid == SOLID_BSP && !sv_models[ent->v.modelindex] && !Q_strlen(pr_strings + ent->v.model)) return;
    areanode_t *node = sv_areanodes;
    while (node->axis != -1) {
        if (ent->v.absmin[node->axis] > node->dist) node = node->children[0];
        else if (ent->v.absmax[node->axis] < node->dist) node = node->children[1];
        else break;
    }
    InsertLinkBefore(&ent->area, ent->v.solid == SOLID_TRIGGER ? &node->trigger_edicts : &node->solid_edicts);
    if (touch_triggers && !sv_touchlinks_busy) {
        sv_touchlinks_busy = 1;
        SV_TouchLinks(ent, sv_areanodes);
        sv_touchlinks_busy = 0;
    }
}

GLOBAL(int, sv_groupmask);                       /* 551EC8 */
extern float vec3_origin[3];

/* 0B7C00: SV_LinkContents: contents of the SOLID_NOT brush entities (func_water...) at pos, -1 when none */
int SV_LinkContents(areanode_t *node, const float *pos)
{
    for (;;) {
        link_t *l, *next;
        for (l = node->solid_edicts.next; l != &node->solid_edicts; l = next) {
            next = l->next;
            edict_t *touch = EDICT_FROM_AREA(l);
            if (touch->v.solid != SOLID_NOT) continue;
            if (touch->v.groupinfo) {
                if (sv_groupop == 0) { if (!(touch->v.groupinfo & sv_groupmask)) continue; }
                else if (sv_groupop == 1 && (touch->v.groupinfo & sv_groupmask)) continue;
            }
            model_t *mod = sv_models[touch->v.modelindex];
            if (!mod || mod->type != mod_brush) continue;
            if (pos[0] > touch->v.absmax[0] || pos[1] > touch->v.absmax[1] || pos[2] > touch->v.absmax[2] ||
                pos[0] < touch->v.absmin[0] || pos[1] < touch->v.absmin[1] || pos[2] < touch->v.absmin[2]) continue;
            float offset[3], test[3];
            hull_t *hull = SV_HullForBsp(touch, vec3_origin, vec3_origin, offset);
            test[0] = pos[0] - offset[0];
            test[1] = pos[1] - offset[1];
            test[2] = pos[2] - offset[2];
            if (SV_HullPointContents(hull, hull->firstclipnode, test) != CONTENTS_EMPTY) return touch->v.skin;
        }
        if (node->axis == -1) return -1;
        if (pos[node->axis] > node->dist) node = node->children[0];
        else if (pos[node->axis] < node->dist) node = node->children[1];
        else return -1;
    }
}

#define CONTENTS_WATER -3
#define CONTENTS_CURRENT_0 -9
#define CONTENTS_CURRENT_DOWN -14

/* 0B7DC0: SV_PointContents (eax = p) */
int SV_PointContents(const float *p)
{
    int cont = SV_HullPointContents(&sv_worldmodel->hulls[0], 0, p);
    if (cont <= CONTENTS_CURRENT_0 && cont >= CONTENTS_CURRENT_DOWN) cont = CONTENTS_WATER;
    else if (cont == CONTENTS_SOLID) return CONTENTS_SOLID;
    int entityContents = SV_LinkContents(sv_areanodes, p);
    return entityContents != -1 ? entityContents : cont;
}

void AngleVectorsTranspose(const float *angles, float *forward, float *right, float *up);   /* 067460, pm_math_w2.c */

#ifdef DECOMP_TEST
#define SV_HullForStudioModel w1o_SV_HullForStudioModel   /* w1's tests run the original (w16 decompiled it) */
#endif
hull_t *SV_HullForStudioModel(edict_t *ent, const float *mins, const float *maxs, float *offset, int *pNumHulls);
GLOBAL(int, studio_hull_hitgroup[128]);         /* 4C7148: hitgroup of each hull SV_HullForStudioModel returned */
#ifdef PLATFORM_VITA                 /* the server thread's own copies (src/common/plat_svt_split.h, docs/server_thread.md 10) */
#include "plat_svt_split.h"
SVT_SPLIT_EXTERN(studio_hull_hitgroup);
#define studio_hull_hitgroup SVT_SEL(studio_hull_hitgroup)
#endif

/* x87 order of the rotations into and out of an entity's frame */
static void RotateIn(float *v, const float *forward, const float *right, const float *up)
{
    float s0 = v[0], s1 = v[1], s2 = v[2];
    v[0] = (float)(((xreal)forward[2] * s2 + (xreal)forward[1] * s1) + (xreal)forward[0] * s0);
    v[1] = (float)-(((xreal)right[0] * s0 + (xreal)right[2] * s2) + (xreal)right[1] * s1);
    v[2] = (float)(((xreal)up[1] * s1 + (xreal)up[0] * s0) + (xreal)up[2] * s2);
}
static float Dot3x(const float *a, float n0, float n1, float n2)
{
    return (float)(((xreal)a[2] * n2 + (xreal)a[1] * n1) + (xreal)a[0] * n0);
}

/* 0B8240: SV_SingleClipMoveToEntity (ebx = trace, edx = maxs; ent, start, mins, end on the stack) */
void SV_SingleClipMoveToEntity(edict_t *ent, const float *start, const float *mins, const float *maxs, const float *end, trace_t *trace)
{
    float offset[3], start_l[3], end_l[3], forward[3], right[3], up[3];
    int numhulls, rotated, closest = 0;
    hull_t *hull;
    SV_ZERO(trace, sizeof(*trace));
    trace->fraction = 1.0f;
    trace->allsolid = 1;
    trace->endpos[0] = end[0]; trace->endpos[1] = end[1]; trace->endpos[2] = end[2];
    if (sv_models[ent->v.modelindex]->type == mod_studio)
        hull = SV_HullForStudioModel(ent, mins, maxs, offset, &numhulls);
    else {
        hull = SV_HullForEntity(ent, mins, maxs, offset);
        numhulls = 1;
    }
    for (int i = 0; i < 3; i++) { start_l[i] = start[i] - offset[i]; end_l[i] = end[i] - offset[i]; }
    if (ent->v.solid == SOLID_BSP && (ent->v.angles[0] != 0.0f || ent->v.angles[1] != 0.0f || ent->v.angles[2] != 0.0f)) {
        rotated = 1;
        AngleVectors(ent->v.angles, forward, right, up);
        RotateIn(start_l, forward, right, up);
        RotateIn(end_l, forward, right, up);
    } else rotated = 0;
    if (numhulls == 1) SV_RecursiveHullCheck(hull, hull->firstclipnode, 0.0f, 1.0f, start_l, end_l, trace);
    else {
        for (int i = 0; i < numhulls; i++) {
            trace_t testtrace;
            SV_ZERO(&testtrace, sizeof(testtrace));
            testtrace.endpos[0] = end[0]; testtrace.endpos[1] = end[1]; testtrace.endpos[2] = end[2];
            testtrace.fraction = 1.0f;
            testtrace.allsolid = 1;
            SV_RecursiveHullCheck(&hull[i], hull[i].firstclipnode, 0.0f, 1.0f, start_l, end_l, &testtrace);
            if (i == 0 || testtrace.allsolid || testtrace.startsolid || testtrace.fraction < trace->fraction) {
                int startsolid = trace->startsolid;
                *trace = testtrace;
                if (startsolid) trace->startsolid = 1;
                closest = i;
            }
        }
        trace->hitgroup = studio_hull_hitgroup[closest];
    }
    if (trace->fraction != 1.0) {
        if (rotated) {
            AngleVectorsTranspose(ent->v.angles, forward, right, up);
            float n0 = trace->plane.normal[0], n1 = trace->plane.normal[1], n2 = trace->plane.normal[2];
            trace->plane.normal[0] = Dot3x(forward, n0, n1, n2);
            trace->plane.normal[1] = Dot3x(right, n0, n1, n2);
            trace->plane.normal[2] = Dot3x(up, n0, n1, n2);
        }
        for (int i = 0; i < 3; i++) trace->endpos[i] = (float)(((xreal)end[i] - start[i]) * trace->fraction + start[i]);
    }
    if (trace->fraction < 1.0 || trace->startsolid) trace->ent = ent;
}

/* 0B8720: SV_ClipMoveToEntity (edx = start, ecx = mins, eax = end; ent, maxs on the stack; returns the trace) */
trace_t SV_ClipMoveToEntity(edict_t *ent, const float *start, const float *mins, const float *maxs, const float *end)
{
    trace_t goodtrace;
    SV_SingleClipMoveToEntity(ent, start, mins, maxs, end, &goodtrace);
    return goodtrace;
}

/* the game DLL's NEW_DLL_FUNCTIONS */
typedef struct {
    void (*pfnOnFreeEntPrivateData)(edict_t *);
    void (*pfnGameShutdown)(void);
    int (*pfnShouldCollide)(edict_t *, edict_t *);
} NEW_DLL_FUNCTIONS_w1;
GLOBAL(NEW_DLL_FUNCTIONS_w1, gNewDLLFunctions); /* 5EF4C0 */

#define kRenderNormal 0

/* 0B8760: SV_ClipToLinks: mins and maxs enclose the entire area swept by the move */
void SV_ClipToLinks(areanode_t *node, moveclip_t *clip)
{
    for (;;) {
        link_t *l, *next;
        for (l = node->solid_edicts.next; l != &node->solid_edicts; l = next) {
            next = l->next;
            edict_t *touch = EDICT_FROM_AREA(l);
            if (touch->v.groupinfo && clip->passedict && clip->passedict->v.groupinfo) {
                if (sv_groupop == 0) { if (!(touch->v.groupinfo & clip->passedict->v.groupinfo)) continue; }
                else if (sv_groupop == 1 && (touch->v.groupinfo & clip->passedict->v.groupinfo)) continue;
            }
            if (touch->v.solid == SOLID_NOT || touch == clip->passedict) continue;
            if (touch->v.solid == SOLID_TRIGGER) Sys_Error("Trigger in clipping list");
            if (gNewDLLFunctions.pfnShouldCollide && !gNewDLLFunctions.pfnShouldCollide(touch, clip->passedict)) return;
            if (touch->v.solid == SOLID_BSP) {
                if ((touch->v.flags & FL_MONSTERCLIP) && !clip->monsterClipBrush) continue;
            } else if (clip->type == MOVE_NOMONSTERS && touch->v.movetype != MOVETYPE_PUSHSTEP) continue;
            if (clip->ignoretrans && touch->v.rendermode != kRenderNormal && !(touch->v.flags & FL_WORLDBRUSH)) continue;
            if (clip->boxmins[0] > touch->v.absmax[0] || clip->boxmins[1] > touch->v.absmax[1] ||
                clip->boxmins[2] > touch->v.absmax[2] || clip->boxmaxs[0] < touch->v.absmin[0] ||
                clip->boxmaxs[1] < touch->v.absmin[1] || clip->boxmaxs[2] < touch->v.absmin[2]) continue;
            if (clip->passedict && clip->passedict->v.size[0] != 0.0f && touch->v.size[0] == 0.0f) continue;
            if (clip->trace.allsolid) return;
            if (clip->passedict && (touch->v.owner == clip->passedict || clip->passedict->v.owner == touch)) continue;
            trace_t trace;
            if (touch->v.flags & FL_MONSTER) trace = SV_ClipMoveToEntity(touch, clip->start, clip->mins2, clip->maxs2, clip->end);
            else trace = SV_ClipMoveToEntity(touch, clip->start, clip->mins, clip->maxs, clip->end);
            if (trace.allsolid || trace.startsolid || trace.fraction < clip->trace.fraction) {
                int startsolid = clip->trace.startsolid;
                trace.ent = touch;
                clip->trace = trace;
                if (startsolid) clip->trace.startsolid = 1;
            }
        }
        if (node->axis == -1) return;
        if (clip->boxmaxs[node->axis] > node->dist) SV_ClipToLinks(node->children[0], clip);
        if (!(clip->boxmins[node->axis] < node->dist)) return;
        node = node->children[1];
    }
}

/* 0B8A40: SV_ClipToWorldbrush: like SV_ClipToLinks for the FL_WORLDBRUSH bmodels only */
void SV_ClipToWorldbrush(areanode_t *node, moveclip_t *clip)
{
    for (;;) {
        link_t *l, *next;
        for (l = node->solid_edicts.next; l != &node->solid_edicts; l = next) {
            next = l->next;
            edict_t *touch = EDICT_FROM_AREA(l);
            if (touch->v.solid != SOLID_BSP || touch == clip->passedict || !(touch->v.flags & FL_WORLDBRUSH)) continue;
            if (clip->boxmins[0] > touch->v.absmax[0] || clip->boxmins[1] > touch->v.absmax[1] ||
                clip->boxmins[2] > touch->v.absmax[2] || clip->boxmaxs[0] < touch->v.absmin[0] ||
                clip->boxmaxs[1] < touch->v.absmin[1] || clip->boxmaxs[2] < touch->v.absmin[2]) continue;
            if (clip->trace.allsolid) return;
            trace_t trace = SV_ClipMoveToEntity(touch, clip->start, clip->mins, clip->maxs, clip->end);
            if (trace.allsolid || trace.startsolid || trace.fraction < clip->trace.fraction) {
                int startsolid = clip->trace.startsolid;
                trace.ent = touch;
                clip->trace = trace;
                if (startsolid) clip->trace.startsolid = 1;
            }
        }
        if (node->axis == -1) return;
        if (clip->boxmaxs[node->axis] > node->dist) SV_ClipToWorldbrush(node->children[0], clip);
        if (!(clip->boxmins[node->axis] < node->dist)) return;
        node = node->children[1];
    }
}

/* 0B8BF0: SV_MoveBounds (ecx = end, ebx = maxs, edi = boxmins, esi = boxmaxs; start, mins on the stack) */
void SV_MoveBounds(const float *start, const float *mins, const float *maxs, const float *end, float *boxmins, float *boxmaxs)
{
    for (int i = 0; i < 3; i++) {
        if (end[i] > start[i]) {
            boxmins[i] = (float)((xreal)start[i] + mins[i] - 1.0f);
            boxmaxs[i] = (float)((xreal)end[i] + maxs[i] + 1.0f);
        } else {
            boxmins[i] = (float)((xreal)end[i] + mins[i] - 1.0f);
            boxmaxs[i] = (float)((xreal)start[i] + maxs[i] + 1.0f);
        }
    }
}

/* 0B8CC0: SV_MoveNoEnts: the world and the FL_WORLDBRUSH bmodels only (edx = end; the rest on the stack) */
trace_t SV_MoveNoEnts(const float *start, float *mins, float *maxs, const float *end, int type, edict_t *passedict)
{
    moveclip_t clip;
    float worldEndPoint[3], worldFraction;
    SV_ZERO(&clip, sizeof(clip));
    SV_SingleClipMoveToEntity(sv_edicts, start, mins, maxs, end, &clip.trace);
    if (clip.trace.fraction != 0.0f) {
        worldEndPoint[0] = clip.trace.endpos[0]; worldEndPoint[1] = clip.trace.endpos[1]; worldEndPoint[2] = clip.trace.endpos[2];
        worldFraction = clip.trace.fraction;
        clip.trace.fraction = 1.0f;
        clip.start = start;
        clip.end = worldEndPoint;
        clip.mins = mins;
        clip.maxs = maxs;
        clip.type = type & 0xFF;
        clip.ignoretrans = type >> 8;
        clip.passedict = passedict;
        clip.monsterClipBrush = 0;
        for (int i = 0; i < 3; i++) { clip.mins2[i] = mins[i]; clip.maxs2[i] = maxs[i]; }
        SV_MoveBounds(start, clip.mins2, clip.maxs2, worldEndPoint, clip.boxmins, clip.boxmaxs);
        SV_ClipToWorldbrush(sv_areanodes, &clip);
        gGlobalVariables.trace_ent = clip.trace.ent;
        clip.trace.fraction = worldFraction * clip.trace.fraction;
    }
    return clip.trace;
}

/* 0B8EF0: SV_Move (edx = end; the rest on the stack) */
trace_t SV_Move(const float *start, float *mins, float *maxs, const float *end, int type, edict_t *passedict, int monsterClipBrush)
{
    moveclip_t clip;
    float worldEndPoint[3], worldFraction;
    SV_ZERO(&clip, sizeof(clip));
    SV_SingleClipMoveToEntity(sv_edicts, start, mins, maxs, end, &clip.trace);
    if (clip.trace.fraction != 0.0f) {
        worldEndPoint[0] = clip.trace.endpos[0]; worldEndPoint[1] = clip.trace.endpos[1]; worldEndPoint[2] = clip.trace.endpos[2];
        worldFraction = clip.trace.fraction;
        clip.trace.fraction = 1.0f;
        clip.start = start;
        clip.end = worldEndPoint;
        clip.mins = mins;
        clip.maxs = maxs;
        clip.type = type & 0xFF;
        clip.ignoretrans = type >> 8;
        clip.passedict = passedict;
        clip.monsterClipBrush = monsterClipBrush;
        if (type == MOVE_MISSILE) {
            for (int i = 0; i < 3; i++) { clip.mins2[i] = -15.0f; clip.maxs2[i] = 15.0f; }
        } else {
            for (int i = 0; i < 3; i++) { clip.mins2[i] = mins[i]; clip.maxs2[i] = maxs[i]; }
        }
        SV_MoveBounds(start, clip.mins2, clip.maxs2, worldEndPoint, clip.boxmins, clip.boxmaxs);
        SV_ClipToLinks(sv_areanodes, &clip);
        gGlobalVariables.trace_ent = clip.trace.ent;
        clip.trace.fraction = worldFraction * clip.trace.fraction;
    }
    return clip.trace;
}

void SV_SetGlobalTrace(trace_t *trace);

/* 0B7E10: SV_TestEntityPosition (eax = ent): the entity it is stuck in, if any */
edict_t *SV_TestEntityPosition(edict_t *ent)
{
    trace_t trace = SV_Move(ent->v.origin, ent->v.mins, ent->v.maxs, ent->v.origin, MOVE_NORMAL, ent,
                            (ent->v.flags & FL_MONSTERCLIP) != 0);
    if (trace.startsolid) {
        SV_SetGlobalTrace(&trace);
        return trace.ent;
    }
    return 0;
}

/* ---- SV_Move_r: a reentrant SV_Move for traces that run on other threads (p4, docs/jobs.md "Bot vision") ----------
 * The same code as SV_HullForEntity / SV_SingleClipMoveToEntity / SV_ClipToLinks / SV_Move, expression for
 * expression, with the shared scratch replaced by the caller's:
 *   - the box hull (box_hull / box_planes, written by SV_HullForEntity for a non-BSP solid) -> s->box / s->planes;
 *   - the gGlobalVariables.trace_ent store of SV_Move -> s->trace_ent / s->wrote_trace_ent (PF_traceline overwrites
 *     it right after, through SV_SetGlobalTrace, so the serial replay needs nothing but the trace).
 * What it cannot do without shared state, it does only when s->on_worker == 0 (exactly as SV_Move) and otherwise gives
 * up (s->bail = 1; the caller then runs the real SV_Move serially):
 *   - an entity with a studio model (SV_HullForStudioModel: hull cache, bone globals);
 *   - a game DLL ShouldCollide callback.
 * test_world_w1.py runs it against the original SV_Move (0B8EF0) with on_worker == 0, and against SV_Move on the
 * cases where on_worker == 1 does not give up. */
static hull_t *SV_HullForEntity_r(edict_t *ent, const float *mins, const float *maxs, float *offset, sv_trace_scratch_t *s)
{
    if (ent->v.solid == SOLID_BSP) {
        if (ent->v.movetype != MOVETYPE_PUSH && ent->v.movetype != MOVETYPE_PUSHSTEP)
            Sys_Error("SOLID_BSP without MOVETYPE_PUSH");
        return SV_HullForBsp(ent, mins, maxs, offset);
    }
    s->box = box_hull;                           /* (constant since SV_InitBoxHull but for .planes) */
    for (int i = 0; i < 6; i++) {               /* the constant parts of the planes: their dist is set below */
        for (int k = 0; k < 3; k++) s->planes[i].normal[k] = box_planes[i].normal[k];
        s->planes[i].type = box_planes[i].type;
        s->planes[i].signbits = box_planes[i].signbits;
        s->planes[i].pad[0] = box_planes[i].pad[0];
        s->planes[i].pad[1] = box_planes[i].pad[1];
    }
    s->box.planes = s->planes;
    s->planes[1].dist = ent->v.mins[0] - maxs[0];
    s->planes[3].dist = ent->v.mins[1] - maxs[1];
    s->planes[5].dist = ent->v.mins[2] - maxs[2];
    s->planes[0].dist = ent->v.maxs[0] - mins[0];
    s->planes[2].dist = ent->v.maxs[1] - mins[1];
    s->planes[4].dist = ent->v.maxs[2] - mins[2];
    offset[0] = ent->v.origin[0]; offset[1] = ent->v.origin[1]; offset[2] = ent->v.origin[2];
    return &s->box;
}

static void SV_SingleClipMoveToEntity_r(edict_t *ent, const float *start, const float *mins, const float *maxs, const float *end, trace_t *trace, sv_trace_scratch_t *s)
{
    float offset[3], start_l[3], end_l[3], forward[3], right[3], up[3];
    int numhulls, rotated, closest = 0;
    hull_t *hull;
    SV_ZERO(trace, sizeof(*trace));
    trace->fraction = 1.0f;
    trace->allsolid = 1;
    trace->endpos[0] = end[0]; trace->endpos[1] = end[1]; trace->endpos[2] = end[2];
    if (sv_models[ent->v.modelindex]->type == mod_studio) {
        if (s->on_worker) { s->bail = 1; return; }
        hull = SV_HullForStudioModel(ent, mins, maxs, offset, &numhulls);
    } else {
        hull = SV_HullForEntity_r(ent, mins, maxs, offset, s);
        numhulls = 1;
    }
    for (int i = 0; i < 3; i++) { start_l[i] = start[i] - offset[i]; end_l[i] = end[i] - offset[i]; }
    if (ent->v.solid == SOLID_BSP && (ent->v.angles[0] != 0.0f || ent->v.angles[1] != 0.0f || ent->v.angles[2] != 0.0f)) {
        rotated = 1;
        AngleVectors(ent->v.angles, forward, right, up);
        RotateIn(start_l, forward, right, up);
        RotateIn(end_l, forward, right, up);
    } else rotated = 0;
    if (numhulls == 1) SV_RecursiveHullCheck(hull, hull->firstclipnode, 0.0f, 1.0f, start_l, end_l, trace);
    else {
        for (int i = 0; i < numhulls; i++) {
            trace_t testtrace;
            SV_ZERO(&testtrace, sizeof(testtrace));
            testtrace.endpos[0] = end[0]; testtrace.endpos[1] = end[1]; testtrace.endpos[2] = end[2];
            testtrace.fraction = 1.0f;
            testtrace.allsolid = 1;
            SV_RecursiveHullCheck(&hull[i], hull[i].firstclipnode, 0.0f, 1.0f, start_l, end_l, &testtrace);
            if (i == 0 || testtrace.allsolid || testtrace.startsolid || testtrace.fraction < trace->fraction) {
                int startsolid = trace->startsolid;
                *trace = testtrace;
                if (startsolid) trace->startsolid = 1;
                closest = i;
            }
        }
        trace->hitgroup = studio_hull_hitgroup[closest];
    }
    if (trace->fraction != 1.0) {
        if (rotated) {
            AngleVectorsTranspose(ent->v.angles, forward, right, up);
            float n0 = trace->plane.normal[0], n1 = trace->plane.normal[1], n2 = trace->plane.normal[2];
            trace->plane.normal[0] = Dot3x(forward, n0, n1, n2);
            trace->plane.normal[1] = Dot3x(right, n0, n1, n2);
            trace->plane.normal[2] = Dot3x(up, n0, n1, n2);
        }
        for (int i = 0; i < 3; i++) trace->endpos[i] = (float)(((xreal)end[i] - start[i]) * trace->fraction + start[i]);
    }
    if (trace->fraction < 1.0 || trace->startsolid) trace->ent = ent;
}

static void SV_ClipToLinks_r(areanode_t *node, moveclip_t *clip, sv_trace_scratch_t *s)
{
    for (;;) {
        link_t *l, *next;
        for (l = node->solid_edicts.next; l != &node->solid_edicts; l = next) {
            next = l->next;
            edict_t *touch = EDICT_FROM_AREA(l);
            if (touch->v.groupinfo && clip->passedict && clip->passedict->v.groupinfo) {
                if (sv_groupop == 0) { if (!(touch->v.groupinfo & clip->passedict->v.groupinfo)) continue; }
                else if (sv_groupop == 1 && (touch->v.groupinfo & clip->passedict->v.groupinfo)) continue;
            }
            if (touch->v.solid == SOLID_NOT || touch == clip->passedict) continue;
            if (touch->v.solid == SOLID_TRIGGER) Sys_Error("Trigger in clipping list");
            if (gNewDLLFunctions.pfnShouldCollide) {
                if (s->on_worker) { s->bail = 1; return; }
                if (!gNewDLLFunctions.pfnShouldCollide(touch, clip->passedict)) return;
            }
            if (touch->v.solid == SOLID_BSP) {
                if ((touch->v.flags & FL_MONSTERCLIP) && !clip->monsterClipBrush) continue;
            } else if (clip->type == MOVE_NOMONSTERS && touch->v.movetype != MOVETYPE_PUSHSTEP) continue;
            if (clip->ignoretrans && touch->v.rendermode != kRenderNormal && !(touch->v.flags & FL_WORLDBRUSH)) continue;
            if (clip->boxmins[0] > touch->v.absmax[0] || clip->boxmins[1] > touch->v.absmax[1] ||
                clip->boxmins[2] > touch->v.absmax[2] || clip->boxmaxs[0] < touch->v.absmin[0] ||
                clip->boxmaxs[1] < touch->v.absmin[1] || clip->boxmaxs[2] < touch->v.absmin[2]) continue;
            if (clip->passedict && clip->passedict->v.size[0] != 0.0f && touch->v.size[0] == 0.0f) continue;
            if (clip->trace.allsolid) return;
            if (clip->passedict && (touch->v.owner == clip->passedict || clip->passedict->v.owner == touch)) continue;
            trace_t trace;
            if (touch->v.flags & FL_MONSTER) SV_SingleClipMoveToEntity_r(touch, clip->start, clip->mins2, clip->maxs2, clip->end, &trace, s);
            else SV_SingleClipMoveToEntity_r(touch, clip->start, clip->mins, clip->maxs, clip->end, &trace, s);
            if (s->bail) return;
            if (trace.allsolid || trace.startsolid || trace.fraction < clip->trace.fraction) {
                int startsolid = clip->trace.startsolid;
                trace.ent = touch;
                clip->trace = trace;
                if (startsolid) clip->trace.startsolid = 1;
            }
        }
        if (node->axis == -1) return;
        if (clip->boxmaxs[node->axis] > node->dist) { SV_ClipToLinks_r(node->children[0], clip, s); if (s->bail) return; }
        if (!(clip->boxmins[node->axis] < node->dist)) return;
        node = node->children[1];
    }
}

trace_t SV_Move_r(const float *start, float *mins, float *maxs, const float *end, int type, edict_t *passedict, int monsterClipBrush, sv_trace_scratch_t *s)
{
    moveclip_t clip;
    float worldEndPoint[3], worldFraction;
    s->bail = 0;
    s->wrote_trace_ent = 0;
    SV_ZERO(&clip, sizeof(clip));
    SV_SingleClipMoveToEntity_r(sv_edicts, start, mins, maxs, end, &clip.trace, s);
    if (s->bail) return clip.trace;
    if (clip.trace.fraction != 0.0f) {
        worldEndPoint[0] = clip.trace.endpos[0]; worldEndPoint[1] = clip.trace.endpos[1]; worldEndPoint[2] = clip.trace.endpos[2];
        worldFraction = clip.trace.fraction;
        clip.trace.fraction = 1.0f;
        clip.start = start;
        clip.end = worldEndPoint;
        clip.mins = mins;
        clip.maxs = maxs;
        clip.type = type & 0xFF;
        clip.ignoretrans = type >> 8;
        clip.passedict = passedict;
        clip.monsterClipBrush = monsterClipBrush;
        if (type == MOVE_MISSILE) {
            for (int i = 0; i < 3; i++) { clip.mins2[i] = -15.0f; clip.maxs2[i] = 15.0f; }
        } else {
            for (int i = 0; i < 3; i++) { clip.mins2[i] = mins[i]; clip.maxs2[i] = maxs[i]; }
        }
        SV_MoveBounds(start, clip.mins2, clip.maxs2, worldEndPoint, clip.boxmins, clip.boxmaxs);
        SV_ClipToLinks_r(sv_areanodes, &clip, s);
        if (s->bail) return clip.trace;
        s->trace_ent = clip.trace.ent;
        s->wrote_trace_ent = 1;
        clip.trace.fraction = worldFraction * clip.trace.fraction;
    }
    return clip.trace;
}

/* for test_world_w1.py: SV_Move_r as the original SV_Move's signature, with the global store done as SV_Move does */
trace_t SV_Move_r_test(const float *start, float *mins, float *maxs, const float *end, int type, edict_t *passedict, int monsterClipBrush)
{
    sv_trace_scratch_t s;
    s.on_worker = 0;
    trace_t t = SV_Move_r(start, mins, maxs, end, type, passedict, monsterClipBrush, &s);
    if (s.wrote_trace_ent) gGlobalVariables.trace_ent = s.trace_ent;
    return t;
}
/* the same as a worker sees it: when it gives up, the real SV_Move (the serial fallback of the prefetch) */
trace_t SV_Move_r_worker_test(const float *start, float *mins, float *maxs, const float *end, int type, edict_t *passedict, int monsterClipBrush)
{
    sv_trace_scratch_t s;
    s.on_worker = 1;
    trace_t t = SV_Move_r(start, mins, maxs, end, type, passedict, monsterClipBrush, &s);
    if (s.bail) return SV_Move(start, mins, maxs, end, type, passedict, monsterClipBrush);
    if (s.wrote_trace_ent) gGlobalVariables.trace_ent = s.trace_ent;
    return t;
}

#ifdef PLATFORM_VITA
/* ---- trace prefetch (Vita): a batch of world traces computed ahead on the job workers, used by PF_traceline -------
 * SV_TracePrefetch(n, starts, ends, type, pass) runs SV_Move_r for each query as a job (plat_jobs_for: the server
 * thread's slot, the core-2 worker helps). Until SV_TracePrefetchEnd, PF_traceline_Shared on the same thread first
 * asks SV_TracePrefetchLookup: a query with the same start, end (bit for bit), type and pass edict that did not give
 * up returns the prefetched trace instead of running SV_Move. Everything else that PF_traceline does (trace_flags,
 * SV_SetGlobalTrace, the TraceResult) stays serial and in order. Between the prefetch and the end nothing may move
 * (the caller keeps the window to one read-only loop); a query that is not in the table just runs SV_Move. */
#include "plat_jobs.h"
#include <stdint.h>
int plat_svt_on_server(void);
#define SV_PREFETCH_MAX 256
_Static_assert(sizeof(trace_t) == 56, "trace_t as pr_cmds_w6.c's");
typedef struct { float start[3], end[3]; int type; edict_t *pass; trace_t trace; int bail; } sv_prefetch_t;
static sv_prefetch_t sv_pf[SV_PREFETCH_MAX];
static int sv_pf_n, sv_pf_active, sv_pf_server, sv_pf_next;
static unsigned sv_pf_hits, sv_pf_misses, sv_pf_bad, sv_pf_queries, sv_pf_bails;   /* statistics: atomic (the stats line reads them on the main thread) */
static int sv_pf_verify = -1;                    /* env.txt trace_verify=1: every hit is checked against SV_Move */
void plat_log(const char *fmt, ...);
int plat_cfg_int(const char *key, int def);

static void SV_TracePrefetch_Job(void *ctx, int begin, int end)
{
    const int base = (int)(intptr_t)ctx;             /* the first entry of this batch (SV_TracePrefetchAppend) */
    for (int i = base + begin; i < base + end; i++) {
        sv_trace_scratch_t s;
        s.on_worker = 1;
        sv_pf[i].trace = SV_Move_r(sv_pf[i].start, vec3_origin, vec3_origin, sv_pf[i].end, sv_pf[i].type, sv_pf[i].pass, 0, &s);
        sv_pf[i].bail = s.bail;
    }
}

void SV_TracePrefetch(int n, const float (*starts)[3], const float (*ends)[3], int type, edict_t *pass)
{
    if (n > SV_PREFETCH_MAX) n = SV_PREFETCH_MAX;
    if (gNewDLLFunctions.pfnShouldCollide) n = 0;               /* a game callback per entity: not on the workers */
    if (!pass) pass = sv_edicts;                                /* as PF_traceline_DLL */
    for (int i = 0; i < n; i++) {
        for (int k = 0; k < 3; k++) { sv_pf[i].start[k] = starts[i][k]; sv_pf[i].end[k] = ends[i][k]; }
        sv_pf[i].type = type;
        sv_pf[i].pass = pass;
    }
    sv_pf_n = n;
    sv_pf_next = 0;
    sv_pf_server = plat_svt_on_server();
    if (n) plat_jobs_for(n, SV_TracePrefetch_Job, (void *)(intptr_t)0);
    sv_pf_active = n > 0;
    if (n) {
        unsigned b = 0;
        for (int i = 0; i < n; i++) b += sv_pf[i].bail != 0;
        __atomic_add_fetch(&sv_pf_queries, (unsigned)n, __ATOMIC_RELAXED);
        if (b) __atomic_add_fetch(&sv_pf_bails, b, __ATOMIC_RELAXED);
    }
}

/* p2 (round 5): a window that is open on this thread (a loop that opens one only when none is open leaves the
 * enclosing loop's table alone) */
int SV_TracePrefetchActive(void) { return sv_pf_active && plat_svt_on_server() == sv_pf_server; }

/* p2 (round 5): more queries for the open window, computed as one more job; the entries already there stay. Used by
 * loops whose later queries depend on the results of the first ones (BendLineOfSight's bend points). Without an open
 * window it opens one. A batch that does not fit (SV_PREFETCH_MAX) is cut: its queries simply run SV_Move. */
void SV_TracePrefetchAppend(int n, const float (*starts)[3], const float (*ends)[3], int type, edict_t *pass)
{
    if (!SV_TracePrefetchActive()) { SV_TracePrefetch(n, starts, ends, type, pass); return; }
    if (gNewDLLFunctions.pfnShouldCollide) return;
    if (n > SV_PREFETCH_MAX - sv_pf_n) n = SV_PREFETCH_MAX - sv_pf_n;
    if (n <= 0) return;
    if (!pass) pass = sv_edicts;
    const int base = sv_pf_n;
    for (int i = 0; i < n; i++) {
        sv_prefetch_t *q = &sv_pf[base + i];
        for (int k = 0; k < 3; k++) { q->start[k] = starts[i][k]; q->end[k] = ends[i][k]; }
        q->type = type;
        q->pass = pass;
    }
    plat_jobs_for(n, SV_TracePrefetch_Job, (void *)(intptr_t)base);
    sv_pf_n = base + n;                             /* (after the job: the lookups only ever see finished entries) */
    unsigned b = 0;
    for (int i = base; i < base + n; i++) b += sv_pf[i].bail != 0;
    __atomic_add_fetch(&sv_pf_queries, (unsigned)n, __ATOMIC_RELAXED);
    if (b) __atomic_add_fetch(&sv_pf_bails, b, __ATOMIC_RELAXED);
}

static int SameBits3(const float *a, const float *b)
{
    const unsigned *x = (const unsigned *)a, *y = (const unsigned *)b;
    return x[0] == y[0] && x[1] == y[1] && x[2] == y[2];
}

void SV_TracePrefetchEnd(void) { sv_pf_active = 0; sv_pf_n = 0; }

int SV_TracePrefetchLookup(const float *start, const float *end, int type, edict_t *pass, void *out)
{
    if (!sv_pf_active || plat_svt_on_server() != sv_pf_server) return 0;
    /* p2: the loops ask in the order they were prefetched, so the search starts after the last entry used and wraps
     * (was from 0: n / 2 compares per query). Two entries with the same key were computed by the same SV_Move_r on
     * the same unchanged world inside one read-only window, so they hold the same trace: which one answers does not
     * matter. */
    int k = sv_pf_next < sv_pf_n ? sv_pf_next : 0;
    for (int c = 0; c < sv_pf_n; c++, k = k + 1 < sv_pf_n ? k + 1 : 0) {
        const sv_prefetch_t *p = &sv_pf[k];
        if (p->bail || p->type != type || p->pass != pass) continue;
        if (!SameBits3(p->start, start) || !SameBits3(p->end, end)) continue;
        sv_pf_next = k + 1;
        *(trace_t *)out = p->trace;
        __atomic_add_fetch(&sv_pf_hits, 1, __ATOMIC_RELAXED);
        if (sv_pf_verify < 0) sv_pf_verify = plat_cfg_int("trace_verify", 0);
        if (sv_pf_verify) {
            trace_t t = SV_Move(start, vec3_origin, vec3_origin, end, type, pass, 0);
            const unsigned *a = (const unsigned *)&t, *b = (const unsigned *)&p->trace;
            for (int k = 0; k < (int)(sizeof t / 4); k++)
                if (a[k] != b[k]) {
                    if (__atomic_fetch_add(&sv_pf_bad, 1, __ATOMIC_RELAXED) < 20) plat_log("trace_verify: prefetched trace differs at word %d (%08X / %08X)\n", k, b[k], a[k]);
                    *(trace_t *)out = t;
                    break;
                }
        }
        return 1;
    }
    __atomic_add_fetch(&sv_pf_misses, 1, __ATOMIC_RELAXED);
    return 0;
}

/* since the last call: traces prefetched, of those given up on a worker, prefetched traces used (hits), traceline
 * calls inside a window that found nothing (misses), and trace_verify differences. Any thread may call it. */
void SV_TracePrefetchStats(unsigned *queries, unsigned *bails, unsigned *hits, unsigned *misses, unsigned *bad)
{
    *queries = __atomic_exchange_n(&sv_pf_queries, 0, __ATOMIC_RELAXED);
    *bails = __atomic_exchange_n(&sv_pf_bails, 0, __ATOMIC_RELAXED);
    *hits = __atomic_exchange_n(&sv_pf_hits, 0, __ATOMIC_RELAXED);
    *misses = __atomic_exchange_n(&sv_pf_misses, 0, __ATOMIC_RELAXED);
    *bad = __atomic_load_n(&sv_pf_bad, __ATOMIC_RELAXED);
}
#endif
