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

/* sv_main.c: the server frame */
#define NS_CLIENT 0
#define NS_SERVER 1
GLOBAL(int, giActive);                      /* 5EF7A0 (3 = paused/minimized) */
GLOBAL(int, cl_inited);                     /* 551D7C */
GLOBAL(byte *, net_message_data);           /* 6BA588 net_message.data */
GLOBAL(float, gGlobalVariables_frametime);  /* 63B004 gGlobalVariables.frametime */
GLOBAL(double, sv_oldtime);                 /* 5EF7D8 sv.oldtime */
GLOBAL(double, sv_time);                    /* 5EF7D0 sv.time */
GLOBAL(int, key_dest_menu);                 /* 551DF0 (a menu/UI is up: a single-player server does not run) */
GLOBAL(double, sv_stats_time);              /* 551F70 (SV_GatherStatistics' last time; nothing else is left of it) */
double Sys_FloatTime(void);                 /* 0AC240 */
int NET_GetPacket(int sock);                /* 06C7C0 */
int SV_FilterPacket(void);                  /* 09C4D0 */
void SV_SendBan(void);                      /* 09C590 */
void SV_ConnectionlessPacketIdle(void);     /* 0A1B00 */
int MSG_ReadLong(void);                     /* 03E9F0 */
char *MSG_ReadStringLine(void);             /* 03EB10 */
void Cmd_TokenizeString(char *text);        /* 03C620 (eax = text) */
int Q_strncasecmp(const char *s1, const char *s2, int n);   /* 03DC30 (ecx, edx, eax = n) */
void SVC_GetChallenge(void);                /* 099D90 */
void SVC_Challenge_9A150(void);             /* 09A150 */
void SV_Rcon(void *from);                   /* 09BBC0 (edi = from: net_from) */
GLOBAL(int, msg_readcount);                 /* 748404 */
GLOBAL(int, msg_badread);                   /* 748524 */
GLOBAL(byte, net_from[0x14]);               /* 6BA5E0 */
static inline int Q_streq(const char *a, const char *b)
{
    while (*a == *b) {
        if (!*a)
            return 1;
        a++, b++;
    }
    return 0;
}
void SV_CheckCmdTimes(void);                /* 0A1BD0 */
void SV_ReadPackets(void);                  /* 09C680 */
void SV_Physics(void);                      /* 0A6470 (w1) */
void SV_096DA0(void);                       /* 096DA0 */
void SV_RequestMissingResourcesFromClients(void);   /* 0A7C50 */
void SV_0B6F20(void);                       /* 0B6F20 */
void SV_CheckTimeouts(void);                /* 09C860 */
void SV_0A6FF0(void);                       /* 0A6FF0 */
void SV_SendClientMessages(void);           /* 09E3F0 */
void SV_094F00(void);                       /* 094F00 */
void SV_ReadPacketsIdle(void);              /* 0A1CC0 */
void SV_Frame(void);                        /* 0A1D20 */
#endif
