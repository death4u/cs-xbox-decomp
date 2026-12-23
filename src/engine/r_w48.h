/* r_w48.h - the engine renderer, continued (agent w48): the engine's client studio renderer (r_studio.c), gl_draw /
 * gl_rmain leftovers, QGL_Init.  Builds on r_w45.h and r_studio_w16.h. */
#ifndef R_W48_H
#define R_W48_H
#include "w48_test_redirect.h"
#include "r_w45.h"
#include "r_studio_w16.h"

GLOBAL(int, r_dointerp);                    /* 378AC4 (w26.h) */
#define MOVETYPE_STEP 4
#define STUDIO_LX 0x40
#define STUDIO_LY 0x80
#define STUDIO_LZ 0x100
#define STUDIO_LOOPING 1

/* ---- this module ---- */
void R_StudioSetUpTransform(void);                           /* 08C590 */
xreal R_StudioEstimateInterpolant(void);                     /* 08C7A0 */
void R_StudioCalcRotations(float (*pos)[3], float (*q)[4], mstudioseqdesc_t *pseqdesc, mstudioanim_t *panim,
                           float f);                         /* 08C800 (eax = panim) */
xreal R_StudioEstimateFrame(mstudioseqdesc_t *pseqdesc);     /* 08C9F0 (ecx = pseqdesc) */
xreal CL_StudioEstimateFrame(cl_entity_t *ent);              /* 08CAF0 (eax = ent) */
#endif
