/* chase_w4.c - chase camera, GoldSrc chase.c (decompiled from default.xbe) */
#include "engine_w4.h"
#include "bspfile.h"

long double atanl(long double x);
int SV_RecursiveHullCheck(hull_t *hull, int num, float p1f, float p2f, const float *p1, const float *p2, trace_t *trace);
typedef struct cvar_s { const char *name; char *string; int flags; float value; struct cvar_s *next; } cvar_t;

GLOBAL(cvar_t, chase_back);               /* 37189C */
GLOBAL(cvar_t, chase_up);                 /* 3718B0 */
GLOBAL(cvar_t, chase_right);              /* 3718C4 */
GLOBAL(float, chase_dest[3]);             /* 7D6C90 */
GLOBAL(unsigned char *, cl_worldmodel);   /* 778A68: cl.worldmodel (model_t, hulls[0] at +0xD0) */
GLOBAL(float, cl_viewangles[3]);          /* 74A120: cl.viewangles */
GLOBAL(float, r_refdef_vieworg[3]);       /* 6E7A90: r_refdef.vieworg */
GLOBAL(float, r_refdef_viewangles[3]);    /* 6E7A9C: r_refdef.viewangles */

/* 01DB60: TraceLine (esi = impact) - the end of a point trace through the world */
void TraceLine(const float *start, const float *end, float *impact)
{
    trace_t trace;
    unsigned int *p = (unsigned int *)&trace;
    for (unsigned int i = 0; i < sizeof(trace) / 4; i++) p[i] = 0;
    SV_RecursiveHullCheck((hull_t *)(cl_worldmodel + 0xD0), 0, 0.0f, 1.0f, start, end, &trace);
    impact[0] = trace.endpos[0];
    impact[1] = trace.endpos[1];
    impact[2] = trace.endpos[2];
}

/* 01DC00: Chase_Update - moves the view behind and above the player, pitched at what the player looks at */
void Chase_Update(void)
{
    float forward[3], right[3], up[3], stop[3], impact[3];
    AngleVectors(cl_viewangles, forward, right, up);
    chase_dest[0] = ((xreal)r_refdef_vieworg[0] - (xreal)chase_back.value * forward[0]) - (xreal)chase_right.value * right[0];
    chase_dest[1] = ((xreal)r_refdef_vieworg[1] - (xreal)chase_back.value * forward[1]) - (xreal)chase_right.value * right[1];
    chase_dest[2] = (xreal)chase_up.value + r_refdef_vieworg[2];
    for (int i = 0; i < 3; i++) stop[i] = (xreal)forward[i] * 4096.0f + r_refdef_vieworg[i];
    TraceLine(r_refdef_vieworg, stop, impact);
    xreal d0 = (xreal)impact[0] - r_refdef_vieworg[0];
    xreal d1 = (xreal)impact[1] - r_refdef_vieworg[1];
    float d2 = (xreal)impact[2] - r_refdef_vieworg[2];
    xreal dist = ((xreal)forward[2] * d2 + forward[1] * d1) + forward[0] * d0;
    if (dist < 1.0f) dist = 1.0f;
    xreal slope = d2 / dist;
    r_refdef_vieworg[0] = chase_dest[0];
    r_refdef_vieworg[1] = chase_dest[1];
    r_refdef_vieworg[2] = chase_dest[2];
    r_refdef_viewangles[0] = atanl(slope) * -57.29577951308232;
}
