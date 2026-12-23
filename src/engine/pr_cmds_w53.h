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

/* pr_edict.c: the entity text */
typedef struct { const char *szClassName; const char *szKeyName; const char *szValue; int fHandled; } w53_kvd_t;
typedef struct {
    void (*pfnGameInit)(void);
    int (*pfnSpawn)(void *pent);                          /* +04 */
    void *pfnThink, *pfnUse, *pfnTouch, *pfnBlocked;
    void (*pfnKeyValue)(void *pentKeyvalue, w53_kvd_t *pkvd);   /* +18 */
} w53_dllfuncs_t;
typedef void (*w53_entityinit_t)(void *pev);
GLOBAL(w53_dllfuncs_t, gEntityInterface);           /* 5EF1A0 */
typedef void (*w53_freeprivfn_t)(void *pEnt);
GLOBAL(w53_freeprivfn_t, gNewDLLFunctions);         /* 5EF4C0 (first member: pfnOnFreeEntPrivateData) */
GLOBAL(char, eng_com_token[1024]);                  /* 747DC0 */
GLOBAL(char *, pr_strings);                         /* 3791EC */
GLOBAL(int, g_iextdllMac);                          /* 551FD0 */
GLOBAL(double, sv_time);                            /* 5EF7D0 */
GLOBAL(float, gGlobalVariables_time);               /* 63B000 */
GLOBAL(w53_cvar_t, deathmatch);                     /* 377DFC */
#define ED_FREE(e) (*(int *)(e))
#define ED_SERIAL(e) (*(int *)((unsigned char *)(e) + 4))
#define ED_PVPRIVATE(e) (*(void **)((unsigned char *)(e) + 0x7C))
#define ED_V(e) ((unsigned char *)(e) + 0x80)
#define ED_CLASSNAME(e) (*(int *)((unsigned char *)(e) + 0x80))
#define ED_SPAWNFLAGS(e) (*(int *)((unsigned char *)(e) + 0x220))
#define ED_CONTAINING(e) (*(void **)((unsigned char *)(e) + 0x288))
#define ENTVARS_SIZE 0x298
#define SF_NOT_DEATHMATCH 0x800
#define FL_KILLME 0x40000000

char *eng_COM_Parse(char *data);                    /* 03EF80 (eax = data) */
void Sys_Error(const char *fmt, ...);               /* 0AC090 */
void Host_Error(const char *fmt, ...);              /* 05BD30 */
void Con_Printf(const char *fmt, ...);              /* 040790 */
int Q_snprintf(char *buf, int size, const char *fmt, ...);   /* 22CB64 */
xreal Q_atof(const char *str);                      /* 03DD30 (ecx = str) */
void Q_memset(void *dest, int fill, int count);     /* 03DA50 (edx, eax, ecx) */
void *GetDispatch(const char *pname);               /* 0C2690 */
w53_entityinit_t GetEntityInit(const char *pClassName);   /* 0AC5E0 (esi = pClassName) */
void *ED_Alloc(void);                               /* 07B3B0 */
void ED_Free(void *ed);                             /* 07B4D0 (esi = ed) */
void free(void *p);                                 /* 22C609 */

void SuckOutClassname(char *szInputStream, void *pEdict);
char *ED_ParseEdict(char *data, void *ent);
void ED_LoadFromFile(char *data);
