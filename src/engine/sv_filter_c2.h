#ifndef SV_FILTER_C2_H
#define SV_FILTER_C2_H
/* sv_filter_c2.h: the lists of banned players and addresses */
#include "server_c2.h"
#ifndef NULL
#define NULL ((void *)0)
#endif
#define TRUE 1
#define FALSE 0
#define MAX_USERFILTERS 128
#define MAX_IPFILTERS 128
typedef struct { USERID_t userid; float banEndTime, banTime; } userfilter_t;             /* banTime in minutes, 0: permanent */
typedef struct { unsigned int mask, compare; float banEndTime, banTime; } ipfilter_t;
_Static_assert(sizeof(userfilter_t) == 0x28 && sizeof(ipfilter_t) == 0x10, "filters");
GLOBAL(userfilter_t, userfilters[MAX_USERFILTERS]);  /* 639C00 */
GLOBAL(int, numuserfilters);                     /* 551F38 */
GLOBAL(ipfilter_t, ipfilters[MAX_IPFILTERS]);    /* 6391C0 */
GLOBAL(int, numipfilters);                       /* 6391A0 */
GLOBAL(cvar_t, sv_logbans);                      /* 3798A8 */
GLOBAL(cvar_t, cl_name);                         /* 371B90 */
qboolean SV_FilterPacket(void);
void SV_ClientPrintf(const char *fmt, ...);
int sprintf(char *buf, const char *fmt, ...);
int stricmp(const char *a, const char *b);
char *strncpy(char *dest, const char *src, size_t n);
void *memmove(void *dest, const void *src, size_t n);
long long _atoi64(const char *s);
#endif
