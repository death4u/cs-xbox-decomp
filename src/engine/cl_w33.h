/* cl_w33.h - client engine continued (cl_ents.c players, prediction, commands, cl_tent.c), agent w33.
 * Builds on cl_w30.h (and through it cl_w27/w24/w21/w19/w15/w11, cl_ents_w5). */
#ifndef CL_W33_H
#define CL_W33_H
#include "cl_w30.h"
#include "w33_test_redirect.h"   /* after the others: its #undefs win */

/* redeclared after the redirect (the test build renames them) */
void CL_ComputePlayerOrigin(byte *ent);   /* 026920 (eax = ent) */

/* x87 helpers (the original's fptan on a double constant) */
#ifdef XREAL_X87
static inline xreal w33_tan(xreal x) { xreal r, one; __asm__("fptan" : "=t"(one), "=u"(r) : "0"(x)); (void)one; return r; }
#else
double tan(double);
#define w33_tan(x) tan(x)
#endif

/* pmtrace_t (pm_defs_w2.h's layout; that header is not includable next to the engine's) */
typedef struct w33_pmtrace_s {
    int allsolid, startsolid, inopen, inwater;
    float fraction;                       /* 10 */
    float endpos[3];                      /* 14 */
    float normal[3], dist;                /* 20 2C */
    int ent;                              /* 30 */
    float deltavelocity[3];               /* 34 */
    int hitgroup;                         /* 40 */
} w33_pmtrace_t;                          /* 0x44 */
#if defined(__i386__) && defined(__GNUC__)
#define W33_PMRET __attribute__((callee_pop_aggregate_return(0)))
#else
#define W33_PMRET
#endif
W33_PMRET w33_pmtrace_t PM_PlayerTrace(float *start, float *end, int traceFlags, int ignore_pe); /* 076030 */
#define PM_STUDIO_BOX_W33 2
#define PM_USEHULL 0xBC                   /* int */
#define PE_STUDIOMODEL 0x34               /* physent_t: model_t * */
xreal VectorNormalize(float *v);          /* 1BA870 (ecx = v) */

/* CL_LinkPlayers */
#define MAX_CLIENTS_W33 17                /* cl.frames[].playerstate[] */
#define ES_EFFECTS_W33 0x14
#define ES_FRAME 0x05                     /* byte */
#define ENT_LATCHED_PREVANIMTIME 0x688
#define ET_PLAYER 1
#define EF_MUZZLEFLASH 2
typedef int (*w33_intfn_t)(void);
GLOBAL(w33_intfn_t, cl_funcs_CL_IsThirdPerson); /* 7D6CDC */
GLOBAL(cvar_t, chase_active);             /* 3718D8 */
GLOBAL(float, cl_simorg[3]);              /* 74A144 */
GLOBAL(float, cl_viewheight[3]);          /* 74A238: cl.viewheight */
GLOBAL(float, vpn[3]);                    /* 6E8890 */
GLOBAL(dlight_t *, cl_flashlight);            /* 7791EC: the local player's flashlight dlight */
GLOBAL(byte, cl_viewent_effects);         /* 778C8A: cl.viewent.curstate.effects (low byte) */
void CL_PlayerFlashlight(void);
void CL_LinkPlayers(void);
#endif
