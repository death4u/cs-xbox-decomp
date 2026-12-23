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
const char *Info_ValueForKey(const char *s, const char *key); /* 065290 */
void COM_ClearCustomizationList(customization_t *pHead, int bCleanDecals); /* 03D500 */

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
/* player_info_t (hlsdk, Xbox: 0x24C), cl.players[] at 7791F0 (cl_w15.h's cl_players is its customdata at +194) */
typedef struct {
    int userid;                           /* 000 */
    char userinfo[256];                   /* 004 */
    char name[32];                        /* 104 */
    int spectator;                        /* 124 */
    int ping, packet_loss;                /* 128 */
    char model[64];                       /* 130 */
    int topcolor, bottomcolor;            /* 170 */
    int renderframe;                      /* 178 */
    int gaitsequence;                     /* 17C */
    float gaitframe, gaityaw;             /* 180 */
    vec3_t prevgaitorigin;                /* 188 */
    customization_t customdata;           /* 194 */
    byte hashedcdkey[16];                 /* 238 */
    int trackerID;                        /* 248 */
} player_info_t;
GLOBAL(player_info_t, cl_playerinfo[CL_MAXPLAYERS]); /* 7791F0 */
void Host_EndGame(const char *fmt, ...);  /* 05BC40 */
void CL_UpdateUserinfo(void);
/* bit reading */
int MSG_ReadOneBit(void);                 /* 03E4D0 */
float MSG_ReadBitCoord(void);             /* 03E6E0 (st0) */
static inline void MSG_StartBitReadingInline(sizebuf_t *buf)
{
    bfread.nCurInputBit = 0;
    bfread.nBytesRead = 0;
    bfread.nBitFieldReadStartByte = msg_readcount;
    bfread.pInByte = buf->data + msg_readcount;
    bfread.pbuf = buf;
    bfread.nMsgReadCount = msg_readcount + 1;
    if (bfread.nMsgReadCount > buf->cursize)
        msg_badread = 1;
}
/* sound */
#define CHAN_STATIC 6
#define SND_VOLUME 1
#define SND_ATTENUATION 2
#define SND_LARGE_INDEX 4
#define SND_PITCH 8
#define SND_SENTENCE 0x10
GLOBAL(char *, g_sentenceNames[0x600]);   /* 5DF780: the sentences' names (sentences.txt) */
void S_StartDynamicSound(int entnum, int entchannel, const char *name, const float *origin, float volume, float attenuation, int pitch, int positional); /* 100F10 (ecx = origin) */
void S_StartStaticSound(int entnum, int entchannel, const char *name, const float *origin, float volume, float attenuation, int flags, int pitch); /* 1011C0 (ecx = name) */
int Q_snprintf(char *buf, int size, const char *fmt, ...); /* 22CB64 */
void CL_ParseStartSoundPacket(void);
/* resources / downloads */
char *strstr(const char *s, const char *sub);
char *strchr(const char *s, int c);
char *strrchr(const char *s, int c);
int COM_FileSize(const char *filename);   /* 03F500: -1 if missing */
GLOBAL(cvar_t, cl_allowdownload);         /* 371B04 */
GLOBAL(cvar_t, cl_download_ingame);       /* 371B40 */
#define clc_stringcmd 3
#define ca_active 5
int CL_CheckFile(sizebuf_t *msg, const char *filename);
int CL_IsSafeFileToDownload(const char *filename);
GLOBAL(int, cl_77F7C0);                   /* 77F7C0: -1 when CL_CheckCRCs runs without a local server */
int CL_CheckCRCs(void);
void CL_PrecacheBSPModels(const char *pfilename);
GLOBAL(voidfn_t, g_pfnHook3785E8);        /* 3785E8: an empty hook CL_GetMapBaseName calls first */
char *strncpy(char *d, const char *s, size_t n);
char *CL_GetMapBaseName(char *dest, int size);
customization_t *CL_PlayerHasCustomization(int playernum, int type);
GLOBAL(int, cls_dl_doneregistering);      /* 785590 */
GLOBAL(int, cls_dl_custom);               /* 785610 */
int CL_RequestMissingResources(void);
void CL_FreeEntities(void);
/* cl_main leftovers */
GLOBAL(int, cl_servercount);              /* 74A058 (c21's name; the address comes from globals_c21.ld) */
void Netchan_CreateFragments(int server, void *chan, sizebuf_t *msg); /* 06AA90 (esi = chan) */
void Netchan_FragSend(void *chan);        /* 06A880 (eax = chan) */
#define clc_resourcelist 5
void CL_SendResourceListBlock(void);
/* cl_ents */
GLOBAL(double, cl_mtime1);                /* 74A288: cl.mtime[1] */
GLOBAL(int, cls_timedemo);                /* 78545C */
xreal CL_LerpPoint(void);
#endif
