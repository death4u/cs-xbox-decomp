/* r_w52.h - the engine renderer, continued (agent w52): the engine's player studio drawing (gait, R_StudioDrawPlayer),
 * dynamic light, gl_draw / gl_rmain leftovers.  Builds on r_w48.h. */
#ifndef R_W52_H
#define R_W52_H
#include "r_w48.h"
#include "w52_test_redirect.h"

#if defined(__i386__)
static inline xreal w52_atan2(xreal y, xreal x) { xreal r; __asm__("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }
#else
double atan2(double, double);
#define w52_atan2 atan2
#endif
GLOBAL(float, r_gaitmovement);              /* 4C2D28: m_flGaitMovement */
GLOBAL(cvar_t, developer);                  /* 377DC0 (globals_w14.ld) */
GLOBAL(cvar_t, cv_cl_himodels);             /* 371A14 (globals_w30.ld) */
GLOBAL(cvar_t, cv_cl_gaitestimation);       /* 371A28 (globals_w30.ld) */
GLOBAL(byte, cl_playerinfo[]);              /* 7791F0: cl.players[] (player_info_t, 0x24C) */
#define W52_PLAYERINFO(i) ((w48_player_info_t *)(cl_playerinfo + 0x24C * (i)))
void R_StudioPlayerBlend(mstudioseqdesc_t *pseqdesc, int *pBlend, float *pPitch);   /* 08BA20 (esi, ebx, edi; sv_studio_w16.c) */
void *Mod_Extradata(model_t *mod);          /* 048D60 */
model_t *CL_GetModelByIndex(int index);     /* 02C200 (edi = index) */
model_t *Mod_LoadModel(model_t *mod, int crash, int trackCRC);   /* 048F30 (eax = mod) */

GLOBAL(int, r_playerindex);                 /* 4C7144: m_nPlayerIndex */
typedef struct { char name[260], modelname[260]; model_t *model; } w52_player_model_t;   /* player_model_t (r_studio_c2.h), 0x20C */
GLOBAL(w52_player_model_t, DM_PlayerState[]);   /* 6A38A0 (globals_c21.ld) */
GLOBAL(int, cl_maxclients);                 /* 778A5C */
int Q_strcmp(const char *s1, const char *s2);   /* 03DBD0 (ecx, edx; common_w20.c) */
void Q_memcpy(void *dest, const void *src, int count);   /* 03DAA0 (eax, ecx, edx) */
int Q_snprintf(char *buf, int size, const char *fmt, ...);   /* 22CB64 */
int Host_IsSinglePlayerGame(void);          /* 05D790 */
#define STUDIO_RENDER 1
#define STUDIO_EVENTS 2

/* ---- this module ---- */
void R_StudioEstimateGait(entity_state_t *pplayer);           /* 08F310 (edx = pplayer) */
void R_StudioProcessGait(entity_state_t *pplayer);            /* 08F570 */
int R_StudioWeaponHasAttachments(entity_state_t *pplayer);    /* 08F800 (eax = pplayer) */
#endif
