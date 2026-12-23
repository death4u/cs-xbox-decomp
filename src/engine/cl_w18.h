/* cl_w18.h - the client frame (agent w18): CL_ReadPackets, CL_Move and their helpers.  Builds on w15's cl_w15.h. */
#ifndef CL_W18_H
#define CL_W18_H
#include "cl_w15.h"
#include "w18_test_redirect.h"   /* last: undoes earlier redirects of the functions w18 defines */

void Con_Printf(const char *fmt, ...);      /* 040790 */
GLOBAL(double, cl_oldtime);                 /* 74A298 */
GLOBAL(double, host_frametime);             /* 6CE0E0 */
GLOBAL(float, cls_netchan_last_received);   /* 781304 cls.netchan.last_received */
GLOBAL(char, cls_netchan_incomingfilename[260]);   /* 7832CC */
GLOBAL(cvar_t, cl_timeout);                 /* 371A3C */
GLOBAL(cvar_t, cl_shownet);                 /* 371A50 */
int CL_GetDemoMessage(void);                /* 022940 (w5) */
int NET_GetPacket(int sock);                /* 06C7C0 */
void CL_ConnectionlessPacket(void);         /* 027CE0 (w15) */
int NET_CompareAdr(netadr_t a, netadr_t b); /* 06B3C0 */
char *NET_AdrToString(netadr_t a);          /* 06B520 */
int Netchan_Process(void *chan);            /* 06A2C0 */
int Netchan_IncomingReady(void *chan);      /* 06B190 (ecx = chan) */
int Netchan_CopyNormalFragments(void *chan);   /* 06AD60 */
int Netchan_CopyFileFragments(void *chan);  /* 06AE40 */
void Netchan_UpdateProgress(void *chan);    /* 06B1B0 (edi = chan) */
void CL_ParseServerMessage(int normal_message);   /* 030260 */
void CL_ProcessFile(int successful_download, const char *filename);   /* 0285F0 */
void CL_25BF0(void);                        /* 025BF0 */
void CL_67E60(void);                        /* 067E60 */
void CL_Disconnect(void);                   /* 028F20 */
void CL_ReadPackets(void);                  /* 028A40 */
#endif
