/* pmovedbg_w53.c - pm_debug.c's particle lines and boxes as the engine has them (the particles go straight to
 * R_ParticlePoint), and PF_Time (agent w53) */
#include "pmovedbg_w53.h"

/* 074A70: PM_ParticleLine (esi = start, eax = end) - a particle every 2 units from start to end */
void PM_ParticleLine(float *start, float *end, int pcolor, float life, float vert)
{
    float curdist, len, curpos[3], diff[3];
    int i;

    diff[0] = end[0] - start[0];
    diff[1] = end[1] - start[1];
    diff[2] = end[2] - start[2];
    len = VectorNormalize(diff);
    curdist = 0;
    if (!(0.0f <= len))
        return;
    i = Q_ftol(vert);
    do {
        curpos[0] = curdist * diff[0] + start[0];
        curpos[1] = curdist * diff[1] + start[1];
        curpos[2] = curdist * diff[2] + start[2];
        R_ParticlePoint(curpos, pcolor, life, 0, i);
        curdist += 2.0f;
    } while (curdist <= len);
}

/* 074B30: PM_DrawBBox (edx = mins, ecx = maxs, eax = origin) - the 12 edges of the box at origin (pm_boxpnt's
 * six faces, each drawn as its four edges) */
void PM_DrawBBox(float *mins, float *maxs, float *origin, int pcolor, float life)
{
    float p[8][3];
    int j;

    for (j = 0; j < 8; j++) {
        p[j][0] = ((j & 1) ? mins[0] : maxs[0]) + origin[0];
        p[j][1] = ((j & 2) ? mins[1] : maxs[1]) + origin[1];
        p[j][2] = ((j & 4) ? mins[2] : maxs[2]) + origin[2];
    }
    for (j = 0; j < 6; j++) {
        float *a = p[pm_boxpnt[j][0]], *b = p[pm_boxpnt[j][1]], *c = p[pm_boxpnt[j][2]], *d = p[pm_boxpnt[j][3]];
        PM_ParticleLine(b, a, pcolor, life, 0);
        PM_ParticleLine(a, d, pcolor, life, 0);
        PM_ParticleLine(d, c, pcolor, life, 0);
        PM_ParticleLine(c, b, pcolor, life, 0);
    }
}

/* 0766B0: PF_Time (pfnTime) - Sys_FloatTime */
double PF_Time(void)
{
    return Sys_FloatTime();
}
