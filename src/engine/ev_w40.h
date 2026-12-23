/* ev_w40.h - agent w40: the rest of the event API (event_api_t), on the client headers (cl_w35.h chain). */
#ifndef EV_W40_H
#define EV_W40_H
#include "cl_w35.h"
#include "w40_test_redirect.h"   /* last: w40's own redirects */

int Q_atoi(const char *str);                               /* 03DC80 (edx = str) */
int Q_strncasecmp(const char *s1, const char *s2, int n);  /* 03DC30 (ecx, edx, eax = n) */
void CL_ResetEvent(event_info_t *ei);                      /* 031170 (esi = ei) */
void CL_QueueEvent(int flags, int index, float delay, event_args_t *pargs);   /* 031390 (ebx = flags) */
void S_StartDynamicSound(int entnum, int entchannel, const char *name, const float *origin, float volume, float attenuation, int pitch, int positional); /* 100F10 (ecx = origin) */
void S_StartStaticSound(int entnum, int entchannel, const char *name, const float *origin, float volume, float attenuation, int flags, int pitch); /* 1011C0 (ecx = name) */
int Q_snprintf(char *buf, int size, const char *fmt, ...); /* 22CB64 */
#define W40_SND_SENTENCE 0x10
#define W40_CHAN_STATIC 6

void EV_PlaySound(int ent, float *origin, int channel, const char *sample, float volume, float attenuation, int fFlags, int pitch);
void EV_PlaybackEvent(int flags, const void *pInvoker, unsigned short eventindex, float delay, float *origin, float *angles,
                      float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2);
void EV_KillEvents(int entnum, const char *eventname);
void EV_PlayerTrace(float *start, float *end, int traceFlags, int ignore_pe, w33_pmtrace_t *tr);   /* 0464F0 */
unsigned short EV_PrecacheEvent(int type, const char *psz);   /* 046590 */
W33_PMRET w33_pmtrace_t PM_PlayerTraceExt(float *start, float *end, int flags, int numents, void *ents, int ignore_pe, void *pmFilter); /* 0756D0 */
#endif
