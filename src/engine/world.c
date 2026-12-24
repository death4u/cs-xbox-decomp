/* world.c - server collision (decompiled from default.xbe) */
#include "bspfile.h"

#define DIST_EPSILON 0.03125
extern float vec3_origin[3];   /* 551DFC */
void Sys_Error(const char *fmt, ...);

/* 0B7B80: SV_HullPointContents (edi = hull, eax = node, ebx = point) */
int SV_HullPointContents(hull_t *hull, int num, const float *p)
{
    /* (p4: the hull's fields in locals; on an axial plane d - dist < 0 is p < dist, compared as floats) */
    const int firstclipnode = hull->firstclipnode, lastclipnode = hull->lastclipnode;
    dclipnode_t *const clipnodes = hull->clipnodes;
    mplane_t *const planes = hull->planes;
    while (num >= 0) {
        if (num < firstclipnode || num > lastclipnode) Sys_Error("SV_HullPointContents: bad node number");
        dclipnode_t *node = clipnodes + num;
        mplane_t *plane = planes + node->planenum;
        /* the original keeps d on the x87 stack ((n2 p2 + n1 p1) + n0 p0, minus dist) and takes children[0] unless the
         * result is below 0 (NaN too). This was a float sum in that order n0 p0 + n1 p1 + n2 p2: a point within
         * rounding of a slanted plane went to the other side (p4, cs_havana's real hull 0: a trace up to a ceiling
         * passed through it) */
        if (plane->type < 3) num = p[plane->type] < plane->dist ? node->children[1] : node->children[0];
        else {
            xreal d = ((xreal)plane->normal[2] * p[2] + (xreal)plane->normal[1] * p[1]) + (xreal)plane->normal[0] * p[0];
            num = d - plane->dist < 0.0f ? node->children[1] : node->children[0];
        }
    }
    return num;
}

/* 0B7E80: SV_RecursiveHullCheck.  Unlike Quake's, a backup past the start leaves the last point that was tried. */
int SV_RecursiveHullCheck(hull_t *hull, int num, float p1f, float p2f, const float *p1, const float *p2, trace_t *trace)
{
    /* p4 (docs/v3k.md "Round 14"): the descent while both points are on one side is a loop, with the hull's fields in
     * locals, and on an axial plane the side test compares the floats themselves (the exact difference p - dist has
     * the sign of the comparison, NaN included), so the extended t1 / t2 are computed only where the line crosses
     * the plane. Same nodes visited, same results (test_hullcheck_real_p4: bit for bit against the original) */
    const int firstclipnode = hull->firstclipnode, lastclipnode = hull->lastclipnode;
    dclipnode_t *const clipnodes = hull->clipnodes;
    mplane_t *const planes = hull->planes;
    dclipnode_t *node;
    mplane_t *plane;
    xreal t1, t2;
    for (;;) {
        if (num < 0) {
            if (num == CONTENTS_SOLID) { trace->startsolid = 1; return 1; }
            trace->allsolid = 0;
            if (num == CONTENTS_EMPTY) trace->inopen = 1;
            else if (num != CONTENTS_TRANSLUCENT) trace->inwater = 1;
            return 1;
        }
        if (num < firstclipnode || num > lastclipnode || !planes) Sys_Error("SV_RecursiveHullCheck: bad node number");
        node = clipnodes + num;
        plane = planes + node->planenum;
        if (plane->type < 3) {
            const float a = p1[plane->type], b = p2[plane->type], d = plane->dist;
            if (a >= d) {
                if (b >= d) { num = node->children[0]; continue; }
            } else if (b < d) { num = node->children[1]; continue; }
            t1 = (xreal)a - d; t2 = (xreal)b - d;
        } else {
            t1 = (((xreal)p1[1] * plane->normal[1] + (xreal)p1[2] * plane->normal[2]) + (xreal)p1[0] * plane->normal[0]) - plane->dist;
            t2 = (((xreal)p2[1] * plane->normal[1] + (xreal)p2[2] * plane->normal[2]) + (xreal)p2[0] * plane->normal[0]) - plane->dist;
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
    if (!SV_RecursiveHullCheck(hull, node->children[side], p1f, midf, p1, mid, trace)) return 0;
    if (SV_HullPointContents(hull, node->children[side ^ 1], mid) != CONTENTS_SOLID)
        return SV_RecursiveHullCheck(hull, node->children[side ^ 1], midf, p2f, mid, p2, trace);
    if (trace->allsolid) return 0;
    if (!side) { trace->plane.normal[0] = plane->normal[0]; trace->plane.normal[1] = plane->normal[1]; trace->plane.normal[2] = plane->normal[2]; trace->plane.dist = plane->dist; }
    else { for (int i = 0; i < 3; i++) trace->plane.normal[i] = vec3_origin[i] - plane->normal[i]; trace->plane.dist = -plane->dist; }
    while (SV_HullPointContents(hull, hull->firstclipnode, mid) == CONTENTS_SOLID) {
        frac -= 0.1;
        if (frac < 0.0f) break;
        midf = (p2f - p1f) * frac + p1f;
        for (int i = 0; i < 3; i++) mid[i] = (p2[i] - p1[i]) * frac + p1[i];
    }
    trace->fraction = midf;
    trace->endpos[0] = mid[0]; trace->endpos[1] = mid[1]; trace->endpos[2] = mid[2];
    return 0;
}

/* box hull: a 6-plane clipping hull reshaped for each entity box (SV_HullForBox); the beam hull shares the box's
 * clip nodes with its own planes (type 5: not axial) */
GLOBAL(hull_t, box_hull);               /* 525740 */
GLOBAL(dclipnode_t, box_clipnodes[6]);  /* 525710 */
GLOBAL(mplane_t, box_planes[6]);        /* 525768 */
GLOBAL(hull_t, beam_hull);              /* 525670 */
GLOBAL(mplane_t, beam_planes[6]);       /* 525698 */

/* 0B72C0: SV_InitBoxHull */
void SV_InitBoxHull(void)
{
    box_hull.clipnodes = box_clipnodes;
    box_hull.planes = box_planes;
    box_hull.firstclipnode = 0;
    box_hull.lastclipnode = 5;
    beam_hull = box_hull;
    beam_hull.planes = beam_planes;
    for (int i = 0; i < 6; i++) {
        int side = i & 1;
        box_clipnodes[i].planenum = i;
        box_clipnodes[i].children[side] = CONTENTS_EMPTY;
        box_clipnodes[i].children[side ^ 1] = i != 5 ? i + 1 : CONTENTS_SOLID;
        box_planes[i].type = i >> 1;
        box_planes[i].normal[i >> 1] = 1.0f;
        beam_planes[i].type = 5;
    }
}
