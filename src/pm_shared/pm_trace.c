/* pm_trace.c - player-movement collision (decompiled from default.xbe) */
#include "bspfile.h"

#define DIST_EPSILON 0.03125
extern float vec3_origin[3];   /* 551DFC */
void Sys_Error(const char *fmt, ...);

/* 074F70: PM_HullPointContents (hull, num, point).  An empty hull (first >= last clip node) is empty space. */
int PM_HullPointContents(hull_t *hull, int num, const float *p)
{
    /* (p4, round 5: the hull's fields in locals; on an axial plane d - dist >= 0 is p >= dist, compared as floats, NaN
     * included) */
    const int firstclipnode = hull->firstclipnode, lastclipnode = hull->lastclipnode;
    dclipnode_t *const clipnodes = hull->clipnodes;
    mplane_t *const planes = hull->planes;
    if (firstclipnode >= lastclipnode) return CONTENTS_EMPTY;
    while (num >= 0) {
        if (num < firstclipnode || num > lastclipnode) Sys_Error("PM_HullPointContents: bad node number");
        dclipnode_t *node = clipnodes + num;
        mplane_t *plane = planes + node->planenum;
        if (plane->type < 3) num = p[plane->type] >= plane->dist ? node->children[0] : node->children[1];
        else {
            xreal d = ((xreal)plane->normal[2] * p[2] + (xreal)plane->normal[1] * p[1]) + (xreal)plane->normal[0] * p[0];
            num = d - plane->dist >= 0.0f ? node->children[0] : node->children[1];
        }
    }
    return num;
}

/* 0762D0: PM_RecursiveHullCheck.  Like SV_RecursiveHullCheck without the translucent-contents case and the node
 * checks, an empty hull counts as open, and the backup steps 0.05. */
int PM_RecursiveHullCheck(hull_t *hull, int num, float p1f, float p2f, const float *p1, const float *p2, trace_t *trace)
{
    /* p4 (round 5, as SV_RecursiveHullCheck in round 2): the descent while both points are on one side is a loop with
     * the hull's fields in locals; on an axial plane the side tests compare the floats (the exact p - dist has the
     * comparison's sign, NaN included), the extended t1 / t2 are computed only where the segment crosses the plane */
    const int emptyhull = hull->firstclipnode >= hull->lastclipnode;
    dclipnode_t *const clipnodes = hull->clipnodes;
    mplane_t *const planes = hull->planes;
    dclipnode_t *node;
    mplane_t *plane;
    xreal t1, t2;
    for (;;) {
        if (num < 0) {
            if (num == CONTENTS_SOLID) { trace->startsolid = 1; return 1; }
            trace->allsolid = 0;
            if (num == CONTENTS_EMPTY) trace->inopen = 1; else trace->inwater = 1;
            return 1;
        }
        if (emptyhull) { trace->allsolid = 0; trace->inopen = 1; return 1; }
        node = clipnodes + num;
        plane = planes + node->planenum;
        if (plane->type < 3) {
            const float a = p1[plane->type], b = p2[plane->type], d = plane->dist;
            if (a >= d) {
                if (b >= d) { num = node->children[0]; continue; }
            } else if (b < d) { num = node->children[1]; continue; }
            t1 = (xreal)a - d; t2 = (xreal)b - d;
        } else {
            t1 = (((xreal)p1[2] * plane->normal[2] + (xreal)p1[1] * plane->normal[1]) + (xreal)p1[0] * plane->normal[0]) - plane->dist;
            t2 = (((xreal)p2[2] * plane->normal[2] + (xreal)p2[1] * plane->normal[1]) + (xreal)p2[0] * plane->normal[0]) - plane->dist;
            if (t1 >= 0.0f) {
                if (t2 >= 0.0f) { num = node->children[0]; continue; }
            } else if (t2 < 0.0f) { num = node->children[1]; continue; }
        }
        break;
    }
    float frac;
    if (t1 >= 0.0f) frac = (float)((t1 - DIST_EPSILON) / (t1 - t2));
    else frac = (float)((t1 + DIST_EPSILON) / (t1 - t2));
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
