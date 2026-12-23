/* pmovedbg_w53.h - pm_shared/pm_debug.c's particle lines and boxes (the engine's copy) and PF_Time (agent w53) */
#ifndef PMOVEDBG_W53_H
#define PMOVEDBG_W53_H
#include "w53_test_redirect.h"
#include "engine_w4.h"

void R_ParticlePoint(const float *org, int color, float life, int zoffset, int zvel);   /* 024A90 (color: a short) */
xreal VectorNormalize(float *v);            /* 1BA870 (ecx = v) */
double Sys_FloatTime(void);                 /* 0AC240 */
GLOBAL(int, pm_boxpnt[6][4]);               /* 3788F0 */

void PM_ParticleLine(float *start, float *end, int pcolor, float life, float vert);
void PM_DrawBBox(float *mins, float *maxs, float *origin, int pcolor, float life);
double PF_Time(void);
#endif
