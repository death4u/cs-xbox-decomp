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

/* user messages (cl_parse) */
void DispatchDirectUserMsg(const char *name, int size, void *buf); /* 02C5E0 */
void CL_HudMessage(const char *msg);
/* the client dll's hull sizes (cldll_func_t.pClientGetHullBounds, 7D6D20) */
typedef int (*pfnGetHullBounds_t)(int hullnumber, float *mins, float *maxs);
GLOBAL(pfnGetHullBounds_t, cl_funcs_pGetHullBounds); /* 7D6D20 */
GLOBAL(vec3_t, player_mins[4]);           /* 378890 */
GLOBAL(vec3_t, player_maxs[4]);           /* 3788C0 */
void CL_InitPlayerHulls(void);
/* CL_Shutdown's callees */
void CL_FreeEventHooks(void);             /* 031DD0 (frees the list at 5518C0: node and its name) */
void NET_FreeList551E0C(void);            /* 067C40 (frees the packet list at 551E0C) */
void NET_FreeList551E10(void);            /* 067C70 (frees the packet list at 551E10) */
GLOBAL(void *, cl_551FF8);                /* 551FF8: a buffer freed on shutdown */
extern FileHandle_t cls_demoheader;       /* 785470: the startup segment, recorded while connecting */
typedef int (FS_THISCALL *fs_existsfn_t)(IFileSystem *fs, const char *name);
typedef void (FS_THISCALL *fs_removefn_t)(IFileSystem *fs, const char *name, const char *path);
#define FS_FileExists(n) ((fs_existsfn_t)((void *const *)g_pFileSystem->vtbl)[0x20 / 4])(g_pFileSystem, n)
#define FS_RemoveFile(n, p) ((fs_removefn_t)((void *const *)g_pFileSystem->vtbl)[0x18 / 4])(g_pFileSystem, n, p)
void CL_Shutdown(void);
/* the Xbox Live session check */
GLOBAL(byte, cl_liveVerifyPending);       /* 5518A8: set while the server's Live verification is pending */
GLOBAL(int, g_liveState);                 /* 4E50B8: 7 = verified, 8 = still verifying */
void CL_LiveSessionEnd(int reason);       /* 0B24E0 (ecx = reason) */
void CL_CheckServerVerification(void);
#endif
