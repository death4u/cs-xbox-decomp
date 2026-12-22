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
GLOBAL(float, gGlobalVariables_time);           /* 63B000: gGlobalVariables.time */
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
            gGlobalVariables_time = (float)sv_time;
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
