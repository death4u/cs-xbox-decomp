/* delta_w40.h - agent w40: delta.c (description parsing, registry, stats) and COM_LoadFile, on w38's engine chain.
 * The full delta types (delta_w29.h has the same layout on the client chain; w38.h has partial views). */
#ifndef DELTA_W40_H
#define DELTA_W40_H
#include "w38.h"
#include "w40_test_redirect.h"   /* last: w40's own redirects */

#define W40_DT_BYTE           0x00000001
#define W40_DT_SHORT          0x00000002
#define W40_DT_FLOAT          0x00000004
#define W40_DT_INTEGER        0x00000008
#define W40_DT_ANGLE          0x00000010
#define W40_DT_TIMEWINDOW_8   0x00000020
#define W40_DT_TIMEWINDOW_BIG 0x00000040
#define W40_DT_STRING         0x00000080
#define W40_DT_SIGNED         0x80000000
typedef struct {
    int fieldType;                          /* +00 */
    char fieldName[32];                     /* +04 */
    int fieldOffset;                        /* +24 */
    short fieldSize;                        /* +28 */
    int significant_bits;                   /* +2C */
    float premultiply;                      /* +30 */
    float postmultiply;                     /* +34 */
    short flags;                            /* +38 */
    int sendcount, receivedcount;           /* +3C */
} w40_delta_desc_t;                         /* delta_description_t (0x44) */
typedef struct w40_delta_s w40_delta_t;
typedef void (*w40_encoder_t)(w40_delta_t *, const byte *, const byte *);
struct w40_delta_s {
    int dynamic;                            /* +00 */
    int fieldCount;                         /* +04 */
    char conditionalencodename[32];         /* +08 */
    w40_encoder_t conditionalencode;        /* +28 */
    w40_delta_desc_t *pdd;                  /* +2C */
};                                          /* delta_t (0x30) */
typedef struct w40_delta_link_s { struct w40_delta_link_s *next; w40_delta_desc_t *delta; } w40_delta_link_t;
typedef struct { const char *fieldName; int fieldOffset; } w40_delta_definition_t;
/* strlen as the compiler inlines it (the callers only test it for > 0) */
static inline int w40_strlen(const char *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}
#define W40_FIELD(p, d) ((const byte *)(p) + (d)->fieldOffset)

int tolower(int c);                                        /* 22CD95 */
/* redeclared after w40's redirect (the test build renames them) */
void *Hunk_Alloc(int size);                                /* 0C8EE0 (eax = size) */
void *Hunk_TempAlloc(int size);                            /* 0C8FA0 */
void *Z_Malloc(int size);                                  /* 0C8E90 (eax = size) */
int Q_strncasecmp(const char *s1, const char *s2, int n);  /* 03DC30 (ecx, edx, eax = n) */
int Q_atoi(const char *str);                               /* 03DC80 (edx = str) */
double atof(const char *s);                                /* 22C555 */
char *eng_COM_Parse(char *data);                           /* 03EF80 (eax = data) */
void Sys_Error(const char *fmt, ...);                      /* 0AC090 */
void Con_Printf(const char *fmt, ...);                     /* 040790 */

int DELTA_FindFieldIndex(w40_delta_t *pFields, const char *fieldname);   /* 043E50 */
int DELTA_TestDelta(const byte *from, const byte *to, w40_delta_t *pFields);   /* 043F80 */
w40_encoder_t DELTA_LookupEncoder(const char *name);       /* 044FA0 (ecx = name) */
w40_delta_t *DELTA_BuildFromLinks(w40_delta_link_t **pplinks);   /* 045020 */
int DELTA_FindOffset(int count, w40_delta_definition_t *pdef, const char *fieldname);   /* 045140 */
int DELTA_ParseType(w40_delta_desc_t *pdelta, char **pstream);   /* 0451E0 (ebx = pdelta) */
int DELTA_ParseField(int count, w40_delta_definition_t *pdefinition, w40_delta_link_t *pField, char **pstream);   /* 045440 (eax = pField, esi = pstream) */
void DELTA_FreeDescription(w40_delta_t **ppdesc);          /* 045670 (esi = ppdesc) */
w40_delta_definition_t *DELTA_FindDefinition(const char *name, int *count);   /* 0457B0 (ecx = name) */
void DELTA_SkipDescription(char **pstream);                /* 045840 (edi = pstream) */
int DELTA_ParseOneField(char **ppstream, w40_delta_link_t **pplist, int count, w40_delta_definition_t *pdefinition);   /* 0458D0 (eax = ppstream) */
int DELTA_ParseDescription(const char *name, w40_delta_t **ppdesc, char *pstream);   /* 0459F0 */
int DELTA_Load(const char *name, w40_delta_t **ppdesc, const char *pszFile);   /* 045DA0 */
void DELTA_RegisterDescription(const char *name);          /* 045F70 (eax = name) */
void DELTA_ClearStats_f(void);                             /* 0460F0 */
void DELTA_PrintStats(const char *name, w40_delta_t *p);   /* 046150 (eax = name, edi = p) */
void DELTA_DumpStats_f(void);                              /* 0461B0 */

/* common.c: COM_LoadFile (DELTA_Load inlines it) */
typedef void (*w40_loadfilehook_t)(const char **path, int *usehunk, int **pLength);
GLOBAL(w40_loadfilehook_t, g_pfnCOM_LoadFileHook);         /* 3785FC */
GLOBAL(void *, loadcache);                                 /* 747DA0 (cache_user_t *) */
GLOBAL(byte *, loadbuf);                                   /* 748520 */
GLOBAL(int, loadsize);                                     /* 74852C */
void *Cache_Alloc(void *c, int size);                      /* 0C9130 (ebx = c, eax = size) */
byte *COM_LoadFile(const char *path, int usehunk, int *pLength);   /* 03F540 */
/* COM_LoadFile's body (inlined by its callers) */
static inline byte *COM_LoadFile_w40(const char *path, int usehunk, int *pLength)
{
    w20_FileHandle_t hFile;
    byte *buf = NULL;
    char base[32];
    int len;

    g_pfnCOM_LoadFileHook(&path, &usehunk, &pLength);
    if (pLength)
        *pLength = 0;
    hFile = FS34_Open(path, "rb");
    if (!hFile)
        return NULL;
    len = FS34_Size(hFile);
    COM_FileBase(path, base);
    switch (usehunk) {
    case 1: buf = (byte *)Hunk_Alloc(len + 1); break;
    case 2: buf = (byte *)Hunk_TempAlloc(len + 1); break;
    case 0: buf = (byte *)Z_Malloc(len + 1); break;
    case 3: buf = (byte *)Cache_Alloc(loadcache, len + 1); break;
    case 4:
        if (len + 1 > loadsize)
            buf = (byte *)Hunk_TempAlloc(len + 1);
        else
            buf = loadbuf;
        break;
    case 5: buf = (byte *)malloc(len + 1); break;
    default: Sys_Error("COM_LoadFile: bad usehunk"); break;
    }
    if (!buf) {
        Sys_Error("COM_LoadFile: not enough space for %s", path);
        FS34_Close(hFile);
        return NULL;
    }
    buf[len] = 0;
    FS34_Read(buf, len, hFile);
    FS34_Close(hFile);
    if (pLength)
        *pLength = len;
    return buf;
}
typedef void (*w40_freefilehook_t)(void **buffer);
GLOBAL(w40_freefilehook_t, g_pfnCOM_FreeFileHook);         /* 378604 */
#define FS40_Flush(f) W34_FST(0x4C, void, w20_FileHandle_t)(g_pFileSystem, (f))
void COM_FreeFile(void *buffer);                           /* 03F6D0 */
void COM_LoadCacheFile(const char *path, void *cu);        /* 03F7B0 */
byte *COM_LoadFileForMe(const char *filename, int *pLength);   /* 03FD30 */
int vsprintf(char *buf, const char *fmt, __builtin_va_list ap);   /* 22CE1C */
int vsnprintf(char *b, w8_size_t n, const char *fmt, __builtin_va_list ap);   /* 22CDC6 (_vsnprintf) */
/* IFileSystem::FPrintf (+60) is a cdecl varargs member */
#define FS40_FPrintf(f, s) ((void (*)(void *, w20_FileHandle_t, const char *, ...))W34_FSV(0x60))(g_pFileSystem, (f), (s))
w20_FileHandle_t FS_Open(const char *path, const char *options);   /* 046870 (edx = options) */
void FS_Close(w20_FileHandle_t file);                      /* 046890 (edx = file) */
void FS_FPrintf(void *f, const char *fmt, ...);            /* 0468A0 */
#define FS40_GetLocalPath(p, buf, n) W34_FST(0x7C, const char *, const char *, char *, int)(g_pFileSystem, (p), (buf), (n))
int Q_snprintf(char *buf, w8_size_t n, const char *fmt, ...);   /* 22CB64 */
void COM_ListMaps(const char *pszSubString);               /* 03FA70 */
void COM_Log(const char *pszFile, const char *fmt, ...);   /* 03FCA0 (ecx = pszFile) */
typedef struct { int size; } w40_resourceinfo_entry_t;
typedef struct { w40_resourceinfo_entry_t info[8]; } w40_resourceinfo_t;
/* resource_t as the Xbox lays it out: type +40, nIndex +44, nDownloadSize +48, pNext +80 */
typedef struct w40_resource_s { char szFileName[64]; int type, nIndex, nDownloadSize; byte pad[0x34]; struct w40_resource_s *pNext; } w40_resource_t;
int COM_SizeofResourceList(w40_resource_t *pList, w40_resourceinfo_t *ri);   /* 03D9F0 (edi = pList, ebx = ri) */
#endif
