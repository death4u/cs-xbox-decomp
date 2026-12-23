/* cl_w30.h - client engine continued (events, cl_main.c, cl_ents.c, cl_tent.c), agent w30.
 * Builds on cl_w27.h (and through it cl_w24/w21/w19/w15/w11, cl_ents_w5). */
#ifndef CL_W30_H
#define CL_W30_H
#include "cl_w27.h"
#include "cl_ents_w5.h"
#include "w30_test_redirect.h"   /* after the others: its #undefs win */

/* redeclared after the redirect (the test build renames them) */
event_hook_t *CL_FindEventHook(const char *name); /* 031CC0 (ecx = name) */
void CL_QueueEvent(int flags, int index, float delay, event_args_t *pargs); /* 031390 (ebx = flags) */
void AngleVectors(const float *angles, float *forward, float *right, float *up); /* 067330 */
GLOBAL(void *, pmove);                    /* 552C34: playermove_t * */

/* events (cl_events.c) */
GLOBAL(cvar_t, cl_showevents);            /* 3719EC */
void Con_NPrintf(int idx, const char *fmt, ...); /* 040C50 */
void CL_ResetEvent(event_info_t *ei);
void CL_FireEvents(void);
void CL_GetEntityVelocity(int entindex, float *velocity);
void NormalizeAngles(float *angles);      /* 067600 (ecx = angles) */
void CL_ParseEvent(void);
void CL_ParseReliableEvent(void);
/* svc_voicedata: the voice code (voice.c, 0x101xxx, decompiled by chat2 in src/cl_dll/voice_c2.c) */
void Voice_LocalPlayerTalkingAck(void);   /* 101F40 (the caller pushes a 1 it ignores) */
int Voice_GetChannel(int nEntity);        /* 1026A0 (edx = nEntity) */
int Voice_AssignChannel(int nEntity);     /* 102620 (edi = nEntity) */
int Voice_AddIncomingData(int nChannel, const char *pchData, int nCount); /* 102760 */
#define FRAME_MSGBYTES_VOICE 0x1B56
void CL_ParseVoiceData(void);
/* PM_TraceTexture: pmove's physents (physent_t, 0xD4 each at pmove+0x244; numphysent at +0x240) */
#define PM_NUMPHYSENT 0x240
#define PM_PHYSENTS 0x244
#define PHYSENT_SIZE 0xD4
#define PE_ORIGIN 0x24                    /* vec3 */
#define PE_MODEL 0x30                     /* model_t * */
#define PE_ANGLES 0x54                    /* vec3 */
#define MOD_TYPE 0x44                     /* int: 0 = mod_brush */
#define MOD_NODES 0xA4                    /* mnode_t * (0x34 each) */
#define MOD_HULL0_FIRSTCLIPNODE 0xD8      /* int */
#define MOD_HULL0_CLIP_MINS 0xE0          /* vec3 */
void *SurfaceAtPoint(void *pModel, void *node, const float *start, const float *end); /* 0770C0 */
const char *PM_TraceTexture(int ground, float *vstart, float *vend);
/* cl_main.c: CL_SendConnectPacket */
typedef int (*w30_authdatafn_t)(byte *buf, int *len);
typedef int (*w30_uniqueidfn_t)(void);
GLOBAL(w30_authdatafn_t, g_pfnGetAuthData);  /* 5EF13C: the certificate for authprotocol 1 */
GLOBAL(w30_uniqueidfn_t, g_pfnGetUniqueId);  /* 5EF154 */
GLOBAL(double, g_connectStartTime);       /* 551898: Sys_FloatTime() at the connect (fs_startup_timings) */
GLOBAL(byte, cls_steamkey[0x400]);        /* 78579C: cls_785B9C bytes of it */
#define PROTOCOL_VERSION 46
#define PORT_SERVER "1001"
int NET_StringToAdr(const char *s, netadr_t *a); /* 06B7F0 (ecx = s) */
int Q_atoi(const char *str);              /* 03DC80 (edx = str) */
int COM_CheckParm(const char *parm);      /* 03F160 (edi = parm) */
char *COM_BinPrintf(const byte *buf, int len); /* 03DEE0 (ebx = len) */
void Info_SetValueForStarKey(char *s, const char *key, const char *value, int maxsize); /* 065760 */
char *CL_GetCDKeyHash(void);              /* 029220 */
void CL_Disconnect_f(void);               /* 0290D0 */
void CL_Disconnect(void);                 /* 028F20 */
void Host_ShutdownServer(int crash);      /* 05C9D0 */
void NET_SendPacket(int sock, int length, void *data, netadr_t to); /* 06CC70 (ebx = sock, ecx = data) */
int Q_strncasecmp(const char *s1, const char *s2, int n); /* 03DC30 (ecx, edx, eax = n) */
void CL_SendConnectPacket(void);
/* CL_CheckForResend */
GLOBAL(cvar_t, cl_resend);                /* 371ADC */
void COM_ExplainDisconnection(int print, const char *fmt, ...); /* 03DF70 */
#define cls_multicastConnect cls_td_unk[0] /* 785788: set by CL_ConnectMulticast */
void CL_CheckForResend(void);
/* CL_Rcon_f */
GLOBAL(cvar_t, rcon_address_cvar);        /* 371AB4: "rcon_address" (rcon_address is cl_w15.h's netadr_t) */
GLOBAL(cvar_t, rcon_port);                /* 371AC8 */
GLOBAL(int, net_old_config);              /* 448ABC: NET_Config's old_config */
GLOBAL(int, net_first_config);            /* 378854: NET_Config's bFirst */
GLOBAL(int, net_configured);              /* 551E6C */
GLOBAL(int, noip);                        /* 551E1C */
void NET_OpenIP(void);                    /* 06CFD0 */
void NET_GetLocalAddress(void);           /* 06D150 */
#define cmd_args_w30 g_listenAddress      /* 5518E0: Cmd_Args() */
void CL_Rcon_f(void);
#endif
