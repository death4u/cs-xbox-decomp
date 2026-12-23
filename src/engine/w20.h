/* w20.h - start-up, part 3 (agent w20): Host_Init's remaining callees (Host_Version, SV_SetMaxclients,
 * DELTA_AddDefinition, BuildGammaTable, Decal_Init, SV_Init ...), the rest of cmd.c / cvar.c / common.c
 * (MSG_* bit/byte readers and writers, Q_* helpers) and RunEngine's cache / movie / language callees.
 * Builds on w8's start-up header and w14's subsystem header. */
#ifndef W20_H
#define W20_H
#include "w14.h"
#include "w20_test_redirect.h"   /* after w8/w14: undoes their redirects of the functions w20 defines */

/* callees, declared again after the test redirect (which may have renamed them) */
int Q_strncasecmp(const char *s1, const char *s2, int n);   /* 03DC30 (ecx, edx, eax = n) */
int Q_atoi(const char *str);                               /* 03DC80 (edx = str) */
int COM_CheckParm(const char *parm);                       /* 03F160 (edi = parm) */
void X_AddBlockToListTail(xblock_t *block, xblocklist_t *list); /* 0C86F0 (esi = block, edi = list) */
void Cvar_SetValue(const char *name, float value);         /* 0421F0 */
void Con_Printf(const char *fmt, ...);                     /* 040790 */
void Con_DPrintf(const char *fmt, ...);                    /* 1141E0 */

/* the engine's IFileSystem as w20's code calls it (thiscall methods; slots w8's/w4's views leave out) */
typedef struct w20_IFileSystem w20_IFileSystem;
typedef void *w20_FileHandle_t;
typedef struct {
    void *pad0[11];
    w20_FileHandle_t (W8_THISCALL *Open)(w20_IFileSystem *fs, const char *name, const char *mode, const char *pathID); /* +2C */
    void (W8_THISCALL *Close)(w20_IFileSystem *fs, w20_FileHandle_t f);                          /* +30 */
    void (W8_THISCALL *Seek)(w20_IFileSystem *fs, w20_FileHandle_t f, int pos, int type);        /* +34 */
    unsigned int (W8_THISCALL *Tell)(w20_IFileSystem *fs, w20_FileHandle_t f);                   /* +38 */
    unsigned int (W8_THISCALL *Size)(w20_IFileSystem *fs, w20_FileHandle_t f);                   /* +3C */
    void *pad1b[5];
    int (W8_THISCALL *Read)(w20_IFileSystem *fs, void *out, int size, w20_FileHandle_t f);       /* +54 */
    void *pad2[28];
    void (W8_THISCALL *GetInterfaceVersion)(w20_IFileSystem *fs, char *p, int maxlen);           /* +C8 */
} w20_IFileSystemVtbl;
struct w20_IFileSystem { const w20_IFileSystemVtbl *vtbl; };
_Static_assert(__builtin_offsetof(w20_IFileSystemVtbl, Read) == 0x54 && __builtin_offsetof(w20_IFileSystemVtbl, GetInterfaceVersion) == 0xC8, "w20 fs vtable");
#define W20_FS ((w20_IFileSystem *)g_pFileSystem)
#define FS20(m, ...) W20_FS->vtbl->m(W20_FS, __VA_ARGS__)

void *memcpy(void *d, const void *s, w8_size_t n);
double pow(double x, double y);
/* pow with the arguments as the original passes them to _CIpow (22EC8C): unrounded x87 values */
#if defined(DECOMP_TEST) && defined(XREAL_X87)
static __attribute__((noinline, unused)) xreal pow_x87(xreal x, xreal y)
{
    xreal r;
    __asm__ volatile("call *%3" : "=t"(r) : "0"(y), "u"(x), "r"(0x22EC8C) : "st(1)", "ecx", "edx", "cc", "memory");
    return r;
}
#else
#define pow_x87(x, y) pow((x), (y))
#endif
static inline int Q_strcasecmp_w20(const char *s1, const char *s2)   /* Q_strncasecmp(s1, s2, 99999), inlined */
{
    int n = 99999, c1, c2;
    for (;;) {
        c1 = *s1++; c2 = *s2++; n--;
        if (c1 != c2) {
            if (c1 >= 'a' && c1 <= 'z') c1 -= 'a' - 'A';
            if (c2 >= 'a' && c2 <= 'z') c2 -= 'a' - 'A';
            if (c1 != c2) return -1;
        }
        if (!c1 || !n) return 0;
    }
}

/* ---- host_w20.c: Host_Init's callees */
char *X_StrDup(const char *s);                             /* 0C91D0 (eax = s): NULL for NULL or "" */
typedef struct delta_definition_list_s {
    struct delta_definition_list_s *next;
    char *ptypename;
    int numelements;
    void *pdefinition;
} delta_definition_list_t;
GLOBAL(delta_definition_list_t *, g_defs);                 /* 55193C */
void DELTA_AddDefinition(const char *name, void *pdef, int numelements); /* 0456A0 */
GLOBAL(byte, texgammatable[256]);                          /* 5E6340 */
GLOBAL(int, lightgammatable[1024]);                       /* 5E4340 */
GLOBAL(int, lineargammatable[1024]);                       /* 5E5340 */
GLOBAL(int, screengammatable[1024]);                         /* 5E3320 */
GLOBAL(int, sv_active);                                    /* 5EF7C0 */
GLOBAL(int, svs_maxclients);                               /* 636CE8 */
GLOBAL(int, svs_maxclientslimit);                          /* 636CEC */
GLOBAL(byte *, svs_clients);                               /* 636CE4 (client_t, 0x5010 bytes each) */
GLOBAL(int, SV_UPDATE_BACKUP);                             /* 379970 */
GLOBAL(int, SV_UPDATE_MASK);                               /* 379974 */
#define W20_CLIENT_SIZE 0x5010
#define W20_CLIENT_FRAMES 0x3598                           /* client_t.frames */
#define W20_FRAME_SIZE 0x828                               /* client_frame_t */
void BuildGammaTable(float gamma);                         /* 0B56A0 */
void SV_ClearFrames(void *pframes);                        /* 0956E0 */
void SV_AllocClientFrames(void);                           /* 0951E0 */
void SV_SetMaxclients(void);                               /* 0A1960 */
GLOBAL(char, gpszVersionString[32]);                       /* 7481C0 */
int build_number(void);                                    /* 01BDE0 */
void Host_Version(void);                                   /* 05D7B0 */
/* ---- common_w20.c: the bit reader of common.c (MSG_*) */
typedef struct {
    int nMsgReadCount;         /* +00: copy of msg_readcount */
    w8_sizebuf_t *pbuf;        /* +04 */
    int nBitFieldReadStartByte;/* +08 */
    int nBytesRead;            /* +0C */
    int nCurInputBit;          /* +10 */
    byte *pInByte;             /* +14 */
} w20_bfread_t;
#define bfr (*(w20_bfread_t *)&bfread)   /* 42FFF8 (w14's opaque bfread) */
GLOBAL(int, msg_readcount);                                /* 748404 */
GLOBAL(int, msg_badread);                                  /* 748524 */
GLOBAL(const unsigned int, BITTABLE[32]);                  /* 328A40: 1 << i */
GLOBAL(const unsigned int, ROWBITTABLE[34]);               /* 328AC8: (1 << i) - 1 */
GLOBAL(const unsigned int, INVBITTABLE[34]);               /* 328B50: ~(1 << i) */
void MSG_StartBitReading(w8_sizebuf_t *msg);               /* 03E480 (eax = msg) */
int MSG_ReadOneBit(void);                                  /* 03E4D0 */
unsigned int MSG_ReadBits(int numbits);                    /* 03E560 (eax = numbits) */
unsigned int MSG_PeekBits(int numbits);                    /* 03E670 */
/* the byte readers (net_message, msg_readcount) */
GLOBAL(char, msg_string[0x2000]);                          /* 4319D0 (MSG_ReadString) */
GLOBAL(char, msg_stringline[0x800]);                       /* 430010 (MSG_ReadStringLine) */
xreal MSG_ReadCoord(void);                                 /* 03E8C0 (st0) */
int MSG_ReadByte(void);                                    /* 03E920 */
int MSG_ReadShort(void);                                   /* 03E960 */
int MSG_ReadWord(void);                                    /* 03E9B0 */
int MSG_ReadLong(void);                                    /* 03E9F0 */
int MSG_ReadBuf(int iSize, void *pbuf);                    /* 03EA50 (edx = iSize) */
char *MSG_ReadString(void);                                /* 03EA90 */
char *MSG_ReadStringLine(void);                            /* 03EB10 */
xreal MSG_ReadAngle(void);                                 /* 03EB80 (st0) */
xreal MSG_ReadHiresAngle(void);                            /* 03EBD0 (st0) */
/* the size buffers and the byte writers */
#define FSB_ALLOWOVERFLOW 1
#define FSB_OVERFLOWED 2
void Sys_Error(const char *fmt, ...);                      /* 0AC090 */
void *SZ_GetSpace(w8_sizebuf_t *buf, int length);          /* 03ECE0 */
void SZ_Print(w8_sizebuf_t *buf, const char *data);        /* 03ED90 (ecx = buf, edi = data) */
void MSG_WriteLong(w8_sizebuf_t *sb, int c);               /* 03E000 (eax = sb, ecx = c) */
void MSG_WriteString(w8_sizebuf_t *sb, const char *s);     /* 03E030 (ecx = sb, esi = s) */
/* the bit writer (bf_write at 4319C0, w14's opaque bfwrite) */
typedef struct { int nCurOutputBit; byte *pOutByte; w8_sizebuf_t *pbuf; } w20_bfwrite_t;
#define bfw (*(w20_bfwrite_t *)&bfwrite)
void MSG_WriteOneBit(int nValue);                          /* 03E160 */
void MSG_EndBitWriting(w8_sizebuf_t *msg);                 /* 03E1D0 (the argument is unused) */
void MSG_WriteBits(unsigned int data, int numbits);        /* 03E220 (eax = data, ecx = numbits) */
void MSG_WriteSBits(int data, int numbits);                /* 03E350 (eax = data, edi = numbits) */
void MSG_WriteBitAngle(float fAngle, int numbits);         /* 03E420 (edi = numbits) */
/* the tokenizers of common.c (com_token is the engine's, 747DC0) */
GLOBAL(int, s_com_token_unget);                            /* 5518F4: the next COM_Parse returns the last token again */
GLOBAL(int, com_ignorecolons);                             /* 5518F0 */
int isspace(int c);
int isalnum(int c);
char *eng_COM_Parse(char *data);                           /* 03EF80 (eax = data): COM_Parse (the game DLL has its own, 149F10) */
char *COM_ParseLine(char *data);                           /* 03F0A0 (eax = data) */
int COM_TokenWaiting(char *buffer);                        /* 03F110 (eax = buffer) */
/* the command line */
GLOBAL(char, com_cmdline[256]);                            /* 748540 */
GLOBAL(char *, largv[100 + 7 + 1]);                        /* 431810 */
GLOBAL(char *, argvdummy);                                 /* 3720B0: " " */
GLOBAL(char *, safeargvs[7]);                              /* 3720B4: -nolan -nosound -nocdaudio -nojoy -nomouse -dibonly ... */
void COM_InitArgv(char **argv, int argc);                  /* 03F1B0 (eax = argv) */
/* the Q_ string / memory helpers of common.c (register arguments: LTCG) */
void Q_memset(void *dest, int fill, int count);            /* 03DA50 (edx = dest, eax = fill, ecx = count) */
void Q_memcpy(void *dest, const void *src, int count);     /* 03DAA0 (eax = dest, ecx = src, edx = count) */
int Q_memcmp(const void *m1, const void *m2, int count);   /* 03DAF0 (edx = m1, ecx = count) */
void Q_strcpy(char *dest, const char *src);                /* 03DB20 (ecx = dest, edx = src) */
void Q_strncpy(char *dest, const char *src, int count);    /* 03DB40 (edx = dest, ecx = src, eax = count) */
int Q_strlen(const char *str);                             /* 03DB70 (ecx = str) */
void Q_strcat(char *dest, const char *src);                /* 03DB90 (ecx = dest, edx = src) */
int Q_strcmp(const char *s1, const char *s2);              /* 03DBD0 (ecx, edx) */
int Q_strncmp(const char *s1, const char *s2, int count);  /* 03DC00 (eax = s1, edx = s2, ecx = count) */
/* decals (draw.c / host) */
typedef struct w20_cachewad_s {   /* cachewad_t (model_w10.h) */
    char *name;
    void *cache;
    int cacheCount, cacheMax;
    byte *lumps;                  /* +10: lumpinfo_t, 0x20 bytes each, the name at +10 */
    int lumpCount;                /* +14 */
    int cacheExtra;               /* +18 */
    void (*pfnCacheCallback)(struct w20_cachewad_s *wad, byte *data);   /* +1C */
    int numpaths;
} w20_cachewad_t;
typedef struct { char name[16]; byte flag; } w20_decalname_t;     /* 0x11 bytes */
GLOBAL(w20_cachewad_t *, decal_wad);                       /* 551930 */
GLOBAL(int, sv_decalnamecount);                            /* 551F24 */
GLOBAL(w20_decalname_t, sv_decalnames[256]);               /* 635BE0 */
void Draw_FreeWad(w20_cachewad_t *wad);                    /* 043050 (esi = wad) */
void Draw_CacheWadInitFromFile(void *fp, int len, const char *name, int cacheMax, w20_cachewad_t *wad); /* 042C50 (edx = len, ecx = cacheMax) */
void Draw_MiptexTexture(w20_cachewad_t *wad, byte *data);  /* 048BD0 */
void Decal_Init(void);                                     /* 0433B0 */
#endif
