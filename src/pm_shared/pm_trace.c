/* pm_trace.c - player-movement collision (decompiled from default.xbe) */
#include "bspfile.h"

#define DIST_EPSILON 0.03125
extern float vec3_origin[3];   /* 551DFC */
void Sys_Error(const char *fmt, ...);

/* 074F70: PM_HullPointContents (hull, num, point).  An empty hull (first >= last clip node) is empty space. */
int PM_HullPointContents(hull_t *hull, int num, const float *p)
{
    if (hull->firstclipnode >= hull->lastclipnode) return CONTENTS_EMPTY;
    while (num >= 0) {
        if (num < hull->firstclipnode || num > hull->lastclipnode) Sys_Error("PM_HullPointContents: bad node number");
        dclipnode_t *node = hull->clipnodes + num;
        mplane_t *plane = hull->planes + node->planenum;
        xreal d = plane->type < 3 ? (xreal)p[plane->type] : ((xreal)plane->normal[2] * p[2] + (xreal)plane->normal[1] * p[1]) + (xreal)plane->normal[0] * p[0];
        num = d - plane->dist >= 0.0f ? node->children[0] : node->children[1];
    }
    return num;
}

/* 0762D0: PM_RecursiveHullCheck.  Like SV_RecursiveHullCheck without the translucent-contents case and the node
 * checks, an empty hull counts as open, and the backup steps 0.05. */
int PM_RecursiveHullCheck(hull_t *hull, int num, float p1f, float p2f, const float *p1, const float *p2, trace_t *trace)
{
    if (num < 0) {
        if (num == CONTENTS_SOLID) { trace->startsolid = 1; return 1; }
        trace->allsolid = 0;
        if (num == CONTENTS_EMPTY) trace->inopen = 1; else trace->inwater = 1;
        return 1;
    }
    if (hull->firstclipnode >= hull->lastclipnode) { trace->allsolid = 0; trace->inopen = 1; return 1; }
    dclipnode_t *node = hull->clipnodes + num;
    mplane_t *plane = hull->planes + node->planenum;
    xreal t1, t2;
    if (plane->type < 3) { t1 = (xreal)p1[plane->type] - plane->dist; t2 = (xreal)p2[plane->type] - plane->dist; }
    else {
        t1 = (((xreal)p1[2] * plane->normal[2] + (xreal)p1[1] * plane->normal[1]) + (xreal)p1[0] * plane->normal[0]) - plane->dist;
        t2 = (((xreal)p2[2] * plane->normal[2] + (xreal)p2[1] * plane->normal[1]) + (xreal)p2[0] * plane->normal[0]) - plane->dist;
    }
    if (t1 >= 0.0f && t2 >= 0.0f) return PM_RecursiveHullCheck(hull, node->children[0], p1f, p2f, p1, p2, trace);
    float frac;
    if (t1 >= 0.0f) frac = (float)((t1 - DIST_EPSILON) / (t1 - t2));
    else {
        if (t2 < 0.0f) return PM_RecursiveHullCheck(hull, node->children[1], p1f, p2f, p1, p2, trace);
        frac = (float)((t1 + DIST_EPSILON) / (t1 - t2));
    }
    if (frac < 0.0f) frac = 0.0f;
    else if (frac > 1.0f) frac = 1.0f;
    float midf = (p2f - p1f) * frac + p1f, mid[3];
    for (int i = 0; i < 3; i++) mid[i] = (p2[i] - p1[i]) * frac + p1[i];
    int side = t1 < 0.0f;
    if (!PM_RecursiveHullCheck(hull, node->children[side], p1f, midf, p1, mid, trace)) return 0;
    if (PM_HullPointContents(hull, node->children[side ^ 1], mid) != CONTENTS_SOLID)
        return PM_RecursiveHullCheck(hull, node->children[side ^ 1], midf, p2f, mid, p2, trace);
    if (trace->allsolid) return 0;
    if (!side) { trace->plane.normal[0] = plane->normal[0]; trace->plane.normal[1] = plane->normal[1]; trace->plane.normal[2] = plane->normal[2]; trace->plane.dist = plane->dist; }
    else { for (int i = 0; i < 3; i++) trace->plane.normal[i] = vec3_origin[i] - plane->normal[i]; trace->plane.dist = -plane->dist; }
    while (PM_HullPointContents(hull, hull->firstclipnode, mid) == CONTENTS_SOLID) {
        frac -= 0.05;
        if (frac < 0.0f) break;
        midf = (p2f - p1f) * frac + p1f;
        for (int i = 0; i < 3; i++) mid[i] = (p2[i] - p1[i]) * frac + p1[i];
    }
    trace->fraction = midf;
    trace->endpos[0] = mid[0]; trace->endpos[1] = mid[1]; trace->endpos[2] = mid[2];
    return 0;
}
