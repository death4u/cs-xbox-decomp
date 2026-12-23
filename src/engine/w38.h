/* w38.h - agent w38: the rest of hashpak.c, host.c leftovers, 0x012000-0x024000 / 0x03B000-0x047000 leftovers.
 * Builds on w34's header (w8 / w14 / w20 / w26 / w32 / w34 types). */
#ifndef W38_H
#define W38_H
#include "w34.h"
#include "w38_test_redirect.h"   /* last: undoes earlier redirects of the functions w38 defines */

/* Q_strcasecmp as the compiler inlines it (Q_strncasecmp(s1, s2, 99999)) */
static inline int Q_stricmp_w38(const char *s1, const char *s2)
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

void *Mem_ZeroMalloc(int size);                            /* 0C9170 (eax = size) */
/* Cmd_Argv as the compiler inlines it */
static inline char *Cmd_Argv_w38(unsigned int arg)
{
    g_pfnCmdArgvHook(&arg);
    return arg < cmd_argc ? cmd_argv[arg] : cmd_null_string;
}
void COM_FileBase(const char *in, char *out);              /* 03EED0 (edi = in, ebx = out) */
int Q_atoi(const char *str);                               /* 03DC80 (edx = str) */
int Q_strncasecmp(const char *s1, const char *s2, int n);  /* 03DC30 (ecx, edx, eax = n) */
void COM_FixSlashes(char *pname);                          /* 03F430 (eax = pname) */
void COM_CreatePath(char *path);                           /* 03F450 (edi = path) */
static inline unsigned int Cmd_Argc_w38(void) { g_pfnCmdArgcHook(); return cmd_argc; }   /* Cmd_Argc, inlined */
/* originals declared by earlier headers, again under w38's test redirect */
void HPAK_FlushHostQueue(void);                            /* 0596E0 */
char *Cmd_Argv(unsigned int arg);                          /* 03C5E0 */
int HPAK_FindResource(w34_hpakdir_t *pDir, const byte *hash, w34_resource_t *pResourceEntry);   /* 059490 (eax = pDir, edx = hash) */

/* hashpak.c */
#define W38_HPAK_MAX_ENTRIES 0x8000
GLOBAL(w34_hpakdir_t, hash_pack_dir);                      /* 551D74 */
void MD5Init(w34_md5ctx_t *ctx);                           /* 0411F0 (eax = ctx) */
void MD5Update(w34_md5ctx_t *ctx, const byte *data, unsigned int len);   /* 041220 (eax = data) */
void MD5Final(byte digest[16], w34_md5ctx_t *ctx);         /* 041320 (eax = digest, ebx = ctx) */
char *MD5_Print(const byte *hash);                         /* 041E30 (ebx = hash) */
void Q_memset(void *dest, int fill, int count);            /* 03DA50 (edx, eax, ecx) */
void COM_CopyFileChunk(w20_FileHandle_t dst, w20_FileHandle_t src, int nSize);   /* 03F6F0 (ebx = dst, edi = src) */
void HPAK_CreatePak(const char *pakname, w34_resource_t *pResource, void *pData, w20_FileHandle_t fpSource);   /* 05ABA0 */
int HPAK_GetDataPointer(const char *pakname, w34_resource_t *pResource, byte **pbuffer, int *bufsize);
void HPAK_RemoveLump(const char *pakname, w34_resource_t *pResource);
int HPAK_ResourceForIndex(int index, const char *pakname, w34_resource_t *pResource);   /* 05A380 (ecx = index) */
void HPAK_Extract_f(void);                                 /* 05B580 */
void HPAK_Validate_f(void);                                /* 05B0F0 */
void HPAK_Remove_f(void);                                  /* 05AFB0 */
void HPAK_List_f(void);                                    /* 05A880 */
int HPAK_ResourceForHash(const char *pakname, const byte *hash, w34_resource_t *pResourceEntry);
#endif
