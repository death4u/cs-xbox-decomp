/* cl_w19.h - client engine continued (cl_main.c 0x0285F0-0x02BA10, cl_parse.c, cl_ents.c), agent w19.
 * Builds on cl_w15.h / cl_w11.h / cl_ents_w5.h. */
#ifndef CL_W19_H
#define CL_W19_H
#include "cl_w15.h"
#include "w19_test_redirect.h"   /* after the others: its #undefs win */
/* redeclared after the redirect (the test build renames them) */
void Con_Printf(const char *fmt, ...);    /* 040790 */
char *va(const char *fmt, ...);           /* 03F300 */

/* dlight_t (hlsdk dlight.h): cl_dlights[32] at 780DE0, cl_elights[64] at 7874E0 (w15 named that array cl_lightstyles) */
typedef struct {
    vec3_t origin;                        /* 00 */
    float radius;                         /* 0C */
    byte color[4];                        /* 10 */
    float die;                            /* 14 */
    float decay;                          /* 18 */
    float minlight;                       /* 1C */
    int key;                              /* 20 */
    int dark;                             /* 24 */
} dlight_t;
#define MAX_DLIGHTS 32
#define MAX_ELIGHTS 64
#define CL_DLIGHTS ((dlight_t *)cl_dlights)
#define CL_ELIGHTS ((dlight_t *)cl_lightstyles)
GLOBAL(unsigned int, g_dlightChanged);   /* 6E88BC: the renderer's mask of dynamic lights that changed this frame */
GLOBAL(unsigned int, g_dlightActive);    /* 6E88C0: mask of dynamic lights that are lit */
GLOBAL(double, cl_oldtime);               /* 74A298: cl.oldtime */
dlight_t *CL_AllocDlight(int key);
dlight_t *CL_AllocElight(int key);
void CL_DecayLights(void);

GLOBAL(double, cl_nextpacketlosscheck);   /* 785620 */
GLOBAL(float, cl_packet_loss);            /* 785618: percent of the last CL_UPDATE_BACKUP frames lost */
void CL_ComputePacketLoss(void);
GLOBAL(float, cl_interp_amount);          /* 371CEC: the interpolation time (s) the client drifts toward the goal */
extern double host_frametime;             /* 6CE0E0 */
GLOBAL(cvar_t, cl_updaterate);            /* 371C30 */
cvar_t *Cvar_FindVar(const char *name);   /* 041F20 */
void Cvar_DirectSet(cvar_t *var, const char *value); /* 041F90 */
int CL_DriftInterpAmount(int goal);
void CL_ComputeClientInterpAmount(short *lerp_msec);
#endif
