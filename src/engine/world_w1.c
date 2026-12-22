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

/* the game DLL's exports (DLL_FUNCTIONS) */
typedef struct {
    void (*pfnGameInit)(void);
    int (*pfnSpawn)(edict_t *);
    void (*pfnThink)(edict_t *);
    void (*pfnUse)(edict_t *, edict_t *);
    void (*pfnTouch)(edict_t *, edict_t *);
    void (*pfnBlocked)(edict_t *, edict_t *);
    void (*pfnKeyValue)(edict_t *, void *);
    void (*pfnSave)(edict_t *, void *);
    int (*pfnRestore)(edict_t *, void *, int);
    void (*pfnSetAbsBox)(edict_t *);
} DLL_FUNCTIONS_w1;

GLOBAL(DLL_FUNCTIONS_w1, gEntityInterface);     /* 5EF1A0 */
GLOBAL(model_t *, sv_models[512]);              /* 620110: sv.models */
GLOBAL(model_t *, sv_worldmodel);               /* 5EF8F0: sv.worldmodel */
GLOBAL(edict_t *, sv_edicts);                   /* 62B420: sv.edicts */
GLOBAL(double, sv_time);                        /* 5EF7D0: sv.time */
GLOBAL(globalvars_t, gGlobalVariables);        /* 63B000 */
GLOBAL(char *, pr_strings);                     /* 3791EC */
GLOBAL(int, g_groupop);                         /* 551ECC */
GLOBAL(int, sv_touchlinks_busy);                /* 55203C */
GLOBAL(areanode_t, sv_areanodes[32]);           /* 5E0F80 */
GLOBAL(int, sv_numareanodes);                   /* 5E1380 */
extern hull_t box_hull;                         /* world.c */
extern mplane_t box_planes[6];

#define AREA_DEPTH 4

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
                if (g_groupop == 0) { if (!(touch->v.groupinfo & ent->v.groupinfo)) continue; }
                else if (g_groupop == 1 && (touch->v.groupinfo & ent->v.groupinfo)) continue;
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

GLOBAL(int, g_groupmask);                       /* 551EC8 */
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
                if (g_groupop == 0) { if (!(touch->v.groupinfo & g_groupmask)) continue; }
                else if (g_groupop == 1 && (touch->v.groupinfo & g_groupmask)) continue;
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

/* 067460: AngleVectorsTranspose (eax = angles, ecx = forward, edx = right, esi = up): the rows of AngleVectors'
 * matrix transposed.  cos(yaw) stays on the x87 stack. */
void AngleVectorsTranspose(const float *angles, float *forward, float *right, float *up)
{
    xreal ay = (xreal)angles[YAW] * (M_PI * 2 / 360);
    float sy = (float)sin(ay);
    xreal cy = cos(ay);
    xreal ap = (xreal)angles[PITCH] * (M_PI * 2 / 360);
    float sp = (float)sin(ap), cp = (float)cos(ap);
    xreal ar = (xreal)angles[ROLL] * (M_PI * 2 / 360);
    float sr = (float)sin(ar), cr = (float)cos(ar);
    if (forward) {
        forward[0] = (float)(cp * cy);
        forward[1] = (float)((xreal)sr * sp * cy - (xreal)cr * sy);
        forward[2] = (float)((xreal)cr * sp * cy + (xreal)sr * sy);
    }
    if (right) {
        right[0] = (float)((xreal)cp * sy);
        right[1] = (float)((xreal)sr * sp * sy + (xreal)cr * cy);
        right[2] = (float)((xreal)cr * sp * sy - (xreal)sr * cy);
    }
    if (up) {
        up[0] = -sp;
        up[1] = (float)((xreal)sr * cp);
        up[2] = (float)((xreal)cr * cp);
    }
}

hull_t *SV_HullForStudioModel(edict_t *ent, const float *mins, const float *maxs, float *offset, int *pNumHulls);
GLOBAL(int, studio_hull_hitgroup[128]);         /* 4C7148: hitgroup of each hull SV_HullForStudioModel returned */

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
    Q_memset(trace, 0, sizeof(*trace));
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
            Q_memset(&testtrace, 0, sizeof(testtrace));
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
                if (g_groupop == 0) { if (!(touch->v.groupinfo & clip->passedict->v.groupinfo)) continue; }
                else if (g_groupop == 1 && (touch->v.groupinfo & clip->passedict->v.groupinfo)) continue;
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
    Q_memset(&clip, 0, sizeof(clip));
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
    Q_memset(&clip, 0, sizeof(clip));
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
