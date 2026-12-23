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
#endif
