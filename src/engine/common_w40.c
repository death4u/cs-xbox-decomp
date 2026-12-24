/* common_w40.c - common.c leftovers: COM_Munge / COM_UnMunge (1, 2, 3) (agent w40) */
#include "common_w40.h"
#include "plat_svt.h"

/* the data is read and written as little-endian ints a byte at a time: the callers pass unaligned buffers */
static inline unsigned int w40_rdint(const byte *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned int)p[3] << 24); }
static inline void w40_wrint(byte *p, unsigned int c) { p[0] = (byte)c; p[1] = (byte)(c >> 8); p[2] = (byte)(c >> 16); p[3] = (byte)(c >> 24); }
static inline unsigned int w40_longswap(unsigned int c) { return (c >> 24) | ((c >> 8) & 0xFF00) | ((c << 8) & 0xFF0000) | (c << 24); }
/* each byte j of the word is xored with 0xA5 | (j << j) | j | table[(i + j) & 15] */
static inline unsigned int w40_mungeword(unsigned int c, int i, const byte *table)
{
    int j;
    unsigned int r = 0;

    for (j = 0; j < 4; j++)
        r |= (unsigned int)(byte)((c >> (8 * j)) ^ (0xA5 | (j << j) | j | table[(i + j) & 0x0F])) << (8 * j);
    return r;
}
static inline void w40_munge(byte *data, int len, int seq, const byte *table)
{
    int i, mungelen = (len & ~3) / 4;

    for (i = 0; i < mungelen; i++) {
        unsigned int c = w40_rdint(data + 4 * i);
        c ^= ~seq;
        c = w40_longswap(c);
        c = w40_mungeword(c, i, table);
        c ^= seq;
        w40_wrint(data + 4 * i, c);
    }
}
static inline void w40_unmunge(byte *data, int len, int seq, const byte *table)
{
    int i, mungelen = (len & ~3) / 4;

    for (i = 0; i < mungelen; i++) {
        unsigned int c = w40_rdint(data + 4 * i);
        c ^= seq;
        c = w40_mungeword(c, i, table);
        c = w40_longswap(c);
        c ^= ~seq;
        w40_wrint(data + 4 * i, c);
    }
}

/* 040050: COM_Munge (eax = len) */
void COM_Munge(byte *data, int len, int seq) { w40_munge(data, len, seq, mungify_table); }
/* 040140: COM_UnMunge (eax = len) */
void COM_UnMunge(byte *data, int len, int seq) { w40_unmunge(data, len, seq, mungify_table); }
/* 040240: COM_Munge2 (eax = len) */
void COM_Munge2(byte *data, int len, int seq) { w40_munge(data, len, seq, mungify_table2); }
/* 040330: COM_UnMunge2 (eax = len) */
void COM_UnMunge2(byte *data, int len, int seq) { w40_unmunge(data, len, seq, mungify_table2); }
/* 040430: COM_Munge3 (eax = len) */
void COM_Munge3(byte *data, int len, int seq) { w40_munge(data, len, seq, mungify_table3); }
/* 040520: COM_UnMunge3 (eax = len) */
void COM_UnMunge3(byte *data, int len, int seq) { w40_unmunge(data, len, seq, mungify_table3); }

/* 03F300: va - printf into one of 16 rotating buffers (the Xbox build steps them 16 bytes apart, sic) */
char *va(const char *fmt, ...)
{
    __builtin_va_list ap;
#ifdef PLATFORM_VITA
    if (g_plat_svt_overlap && plat_svt_on_server()) {     /* the server thread has buffers of its own */
        char *r;
        __builtin_va_start(ap, fmt);
        r = plat_svt_va(fmt, ap);
        __builtin_va_end(ap);
        return r;
    }
#endif

    va_index = (va_index + 1) & 0x0F;
    __builtin_va_start(ap, fmt);
    vsnprintf(va_string + va_index * 16, 1024, fmt, ap);
    __builtin_va_end(ap);
    return va_string + va_index * 16;
}

/* 03F340: COM_WriteFile */
void COM_WriteFile(const char *filename, void *data, int len)
{
    char name[260];
    char *p;
    w20_FileHandle_t fp;

    Q_snprintf(name, sizeof(name), "%s", filename);
    for (p = name; *p; p++)   /* COM_FixSlashes, inlined */
        if (*p == '/')
            *p = '\\';
    COM_CreatePath(name);
    fp = FS34_Open(name, "wb");
    if (!fp) {
        Con_SafePrintf("COM_WriteFile: failed on %s\n", name);
        return;
    }
    Con_SafePrintf("COM_WriteFile: %s\n", name);
    FS34_Write(data, len, fp);
    FS34_Close(fp);
}

/* 03F490: COM_ExpandFilename (esi = filename) - the file system's local path, in place; true if there is one */
int COM_ExpandFilename(char *filename)
{
    char netpath[260];
    int i;

    FS40_GetLocalPath(filename, netpath, sizeof(netpath));
    for (i = 0; (filename[i] = netpath[i]) != 0; i++)
        ;
    return *filename != 0;
}

/* 03F500: COM_FileSize - -1 if the file is not there */
int COM_FileSize(const char *filename)
{
    int size = FS40_SizeByName(filename);

    if (!size && !FS40_FileExists(filename))
        return -1;
    return size;
}

/* 03FED0: COM_CompareFileTime - *iCompare = -1 / 0 / 1 as file 1 is older / as old / newer */
int COM_CompareFileTime(const char *filename1, const char *filename2, int *iCompare)
{
    int ft1, ft2;

    *iCompare = 0;
    if (!filename1 || !filename2)
        return 0;
    ft1 = FS34_GetFileTime(filename1);
    ft2 = FS34_GetFileTime(filename2);
    if (ft1 < ft2)
        *iCompare = -1;
    else if (ft1 > ft2)
        *iCompare = 1;
    return 1;
}

/* 03FF30: COM_GetGameDir */
void COM_GetGameDir(char *szGameDir)
{
    if (szGameDir)
        Q_snprintf(szGameDir, 0x103, "%s", com_gamedir);
}

/* 03FF60: Auth_Init - WON authentication data (g_authFailed if there is none); the time it took is added to
 * cls.connect_time */
void Auth_Init(void)
{
    char data[2048];
    int size;
    float start;

    if (g_pfnAuthGetData && g_pfn5EF15C && !noip) {
        start = (float)Sys_FloatTime();
        if (g_pfnAuthGetData(data, &size) != 2) {
            Con_Printf("Trying to authenticate with WON servers\n");
            if (!g_pfn5EF15C() || g_pfnAuthGetData(data, &size) != 2)
                goto failed;
            Con_Printf("WON Authentication successful\n");
        }
        g_authFailed = 0;
        cls_connect_time = (double)((Sys_FloatTime() - start) + cls_connect_time);
        return;
    }
failed:
    g_authFailed = 1;
}
