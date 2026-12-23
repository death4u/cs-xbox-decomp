/* cl_w37.h - client engine continued (cl_tent.c effects, CL_ParseTEnt, client commands), agent w37.
 * Builds on cl_w35.h (TEMPENTITY offsets, the temp entity pool, cl_tentres[]). */
#ifndef CL_W37_H
#define CL_W37_H
#include "cl_w35.h"
#include "w37_test_redirect.h"   /* after the others: its #undefs win */

#ifdef DECOMP_TEST
#define W37FN(f) w37o_##f
#else
#define W37FN(f) f
#endif

/* TEMPENTITY fields (the cl_entity_t at TE_ENTITY) used by the effects */
#define TE_VEL (TE_ENTITY + ENT_BASEVEL)  /* entity.baseline.origin: the velocity */
#define TE_RENDERAMT 0x249                /* byte: entity.curstate.renderamt */
#define TE_FRAME 0x262                    /* float: entity.curstate.frame */
#define TE_SCALE 0x266                    /* float: entity.curstate.scale */
#define TE_RENDERMODE 0x26A               /* int: entity.curstate.rendermode */
#define TE_ORIGIN (TE_ENTITY + ENT_ORIGIN_W35)
#define TE_ANGLES (TE_ENTITY + ENT_ANGLES_W35)
#define FTENT_SINEWAVE 0x1
#define kRenderTransAlpha_W37 4

/* efx_api_t (371448) entries called through the table */
typedef byte *(*w37_tentallocfn_t)(const float *org, model_t *model);
GLOBAL(w37_tentallocfn_t, efx_CL_TempEntAlloc); /* 371550: CL_TempEntAlloc (03A950) */

model_t *CL_GetModelByIndex(int index);   /* 02C200 (edi = index) */
float RandomFloat(float flLow, float flHigh); /* 07AAF0 */

void R_FizzEffect(byte *ent, int modelIndex, int density);
#endif
