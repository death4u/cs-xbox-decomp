/* cl_w21.h - client engine continued (cl_main.c leftovers, cl_parse.c 0x02C200.., cl_ents.c 0x024A90..), agent w21.
 * Builds on cl_w19.h / cl_w15.h / cl_w11.h / cl_ents_w5.h. */
#ifndef CL_W21_H
#define CL_W21_H
#include "cl_w19.h"
#include "w21_test_redirect.h"   /* after the others: its #undefs win */
/* redeclared after the redirect (the test build renames them) */
int MSG_ReadLong(void);                   /* 03E9F0 */
double Sys_FloatTime(void);               /* 0AC240 */
void *memset(void *d, int c, size_t n);

/* the client's user messages (hlsdk UserMsg plus the client dll's hook), list at 5518AC */
typedef void (*pfnUserMsgHook)(const char *name, int size, void *buf);
typedef struct clUserMsg_s {
    int iMsg;                             /* 00 */
    int iSize;                            /* 04: -1 = variable (a size byte follows the message number) */
    char szName[16];                      /* 08 */
    struct clUserMsg_s *next;             /* 18 */
    pfnUserMsgHook pfn;                   /* 1C */
} clUserMsg_t;
GLOBAL(clUserMsg_t *, gClientUserMsgs);   /* 5518AC */
GLOBAL(byte, cl_usermsgbuf[192]);         /* 3AEE20: the user message's data */
GLOBAL(cvar_t, fs_precache_timings);      /* 371CA8 */
/* Q_strcasecmp as the compiler inlines it (Q_strncasecmp(s1, s2, 99999)) */
static inline int Q_stricmpInline(const char *s1, const char *s2)
{
    int n = 99999, c1, c2;
    do {
        c1 = *s1++;
        c2 = *s2++;
        n--;
        if (c1 != c2) {
            if (c1 >= 'a' && c1 <= 'z')
                c1 -= 'a' - 'A';
            if (c2 >= 'a' && c2 <= 'z')
                c2 -= 'a' - 'A';
            if (c1 != c2)
                return -1;
        }
        if (!c1)
            return 0;
    } while (n);
    return 0;
}
void Host_Error(const char *fmt, ...);    /* 05BD30 */
int MSG_ReadBuf(int size, void *buf);     /* 03EA50 (edx = size) */
void *malloc(size_t n);
model_t *CL_GetModelByIndex(int index);
byte *CL_EntityNum(int num);
void CL_ParseNewUserMsg(void);
void DispatchUserMsg(int iMsg);
int DispatchDirectUserMsg(const char *name, int size, void *buf);
pfnUserMsgHook HookServerMsg(const char *name, pfnUserMsgHook pfn);
#endif
