/* host_w18.h - the host frame (agent w18): Host_FilterTime, Host_Speeds and the client/server frame functions
 * Host_RunFrame calls.  Builds on w8's, w13's and w14's headers. */
#ifndef HOST_W18_H
#define HOST_W18_H
#include "w14.h"
#include "startup_w13.h"
#include "w18_test_redirect.h"   /* last: undoes earlier redirects of the functions w18 defines */

void Con_Printf(const char *fmt, ...);      /* 040790 */
void Con_DPrintf(const char *fmt, ...);     /* 1141E0 */

/* host.c */
GLOBAL(double, oldrealtime);                /* 6CDFF0 */
GLOBAL(int, cls_timedemo);                  /* 78545C */
GLOBAL(int, cls_demoplayback);              /* 785458 */
GLOBAL(int, isDedicated);                   /* 5EF670 */
GLOBAL(int, cl_maxclients);                 /* 778A5C */

GLOBAL(int, sv_num_edicts);                /* 62B418 sv.num_edicts */
GLOBAL(byte *, sv_edicts);                  /* 62B420 sv.edicts (edict_t: 0x318 bytes, free at +0) */
GLOBAL(w8_cvar_t, cl_gg);                   /* 3718F0 */
void CL_GGSpeeds(float frametime);          /* 022170 (w5) */
void Host_Speeds(double *time);             /* 05CFF0 (esi = time) */
#endif
