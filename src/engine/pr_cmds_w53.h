/* pr_cmds_w53.h - pr_cmds.c / pr_edict.c continued (agent w53): PF_GetAimVector, the entity text parser.
 * edict_t is reached by offset (0x318 bytes, entvars at +80). */
#ifndef PR_CMDS_W53_H
#define PR_CMDS_W53_H
#include "w53_test_redirect.h"
#include "engine_w4.h"
#include "bspfile.h"
#ifdef DECOMP_TEST
#define SV_Move w6o_SV_Move           /* glue_w6.c: the original, with gcc's struct return */
#endif

#define EDICT_SIZE 0x318
#define ED_F(e, off) (*(float *)((unsigned char *)(e) + (off)))
#define ED_I(e, off) (*(int *)((unsigned char *)(e) + (off)))
#define ED_ORIGIN_OFS 0x88
#define ED_VIEWOFS_OFS 0x1F4
#define ED_TAKEDAMAGE_OFS 0x1EC
#define ED_FLAGS_OFS 0x224
#define ED_TEAM_OFS 0x22C
#define FL_FAKECLIENT 0x2000
#define DAMAGE_AIM 2.0f

typedef struct { const char *name; char *string; int flags; float value; void *next; } w53_cvar_t;
GLOBAL(float, gGlobalVariables_v_forward[3]);      /* 63B028 */
GLOBAL(int, sv_num_edicts);                         /* 62B418 */
GLOBAL(unsigned char *, sv_edicts);                 /* 62B420 */
GLOBAL(w53_cvar_t, sv_aim);                         /* 37972C */
GLOBAL(float, vec3_origin[3]);                      /* 551DFC */

trace_t SV_Move(const float *start, float *mins, float *maxs, const float *end, int type, void *passedict,
                int monsterClipBrush);              /* 0B8EF0 (edx = end) */
xreal VectorNormalize(float *v);                    /* 1BA870 (ecx = v) */

void PF_GetAimVector(void *ent, float speed, float *rgflReturn);
#endif
