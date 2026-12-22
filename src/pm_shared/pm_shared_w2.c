/* pm_shared_w2.c - the game's shared player movement (hlsdk pm_shared.c; decompiled from default.xbe) */
#include "pm_defs_w2.h"

extern playermove_t *pmove;   /* 552C34, defined in pm_trace_w2.c */

/* 1A1D90: PM_AddToTouched (eax = impactvelocity): adds the trace to the touch list unless its entity is there */
int PM_AddToTouched(pmtrace_t tr, float *impactvelocity)
{
    int i;
    for (i = 0; i < pmove->numtouch; i++)
        if (pmove->touchindex[i].ent == tr.ent) break;
    if (i != pmove->numtouch) return 0;
    tr.deltavelocity[0] = impactvelocity[0];
    tr.deltavelocity[1] = impactvelocity[1];
    tr.deltavelocity[2] = impactvelocity[2];
    if (pmove->numtouch >= MAX_PHYSENTS) pmove->Con_DPrintf("Too many entities were touched!\n");
    pmove->touchindex[pmove->numtouch++] = tr;
    return 1;
}
