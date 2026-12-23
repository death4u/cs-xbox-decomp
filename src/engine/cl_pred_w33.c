/* cl_pred_w33.c - client prediction (cl_pred.c 0x0321C0..0x033DE0), agent w33 */
#include <stddef.h>
#include "cl_w33.h"

/* 032E80: InterpolateVector (eax = src, edx = dest, ecx = output) - output = src + frac * (dest - src) */
void InterpolateVector(float frac, const float *src, const float *dest, float *output)
{
    int i;

    for (i = 0; i < 3; i++)
        output[i] = (float)(((xreal)dest[i] - src[i]) * frac + src[i]);
}

/* 033550: CL_PushPMStates - saves pmove's entity counts (the prediction may add to them) */
void CL_PushPMStates(void)
{
    if (g_pmstates_pushed) {
        Con_Printf("CL_PushPMStates called with pushed stack\n");
        return;
    }
    g_saved_numphysent = EF((byte *)pmove, PM_NUMPHYSENT, int);
    g_saved_nummoveent = EF((byte *)pmove, PM_NUMMOVEENT, int);
    g_pmstates_pushed = 1;
}

/* 033590: CL_PopPMStates */
void CL_PopPMStates(void)
{
    if (!g_pmstates_pushed) {
        Con_Printf("CL_PopPMStates called without stack\n");
        return;
    }
    EF((byte *)pmove, PM_NUMPHYSENT, int) = g_saved_numphysent;
    EF((byte *)pmove, PM_NUMMOVEENT, int) = g_saved_nummoveent;
    g_pmstates_pushed--;
}

/* 0335D0: CL_IsSpectateOnly (engine function for the client dll) */
int CL_IsSpectateOnly(void)
{
    g_pfnHook378620();
    return cls_spectator != 0;
}

/* 0335F0: CL_IsDevOverviewMode - dev_overview, for a spectator or with the cheat flag */
int CL_IsDevOverviewMode(void)
{
    if (dev_overview.value != 0.0f && (g_638198 || cls_spectator))
        return 1;
    return 0;
}
