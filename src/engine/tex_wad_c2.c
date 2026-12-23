/* tex_wad_c2.c: the texture files (.wad) that a map names (textures.c, decompiled from default.xbe) */
#include "server_c2.h"
#define TRUE 1
#define FALSE 0
#define NULL ((void *)0)
typedef struct { int filepos, disksize, size; char type, compression, pad1, pad2; char name[16]; } lumpinfo_t;
typedef struct { lumpinfo_t lump; int iTexFile; } texlumpinfo_t;
typedef struct { char identification[4]; int numlumps, infotableofs; } wadinfo_t;
_Static_assert(sizeof(texlumpinfo_t) == 0x24, "texlumpinfo_t");
GLOBAL(void *, texfiles[128]);                   /* 5EECA0 */
GLOBAL(int, nTexFiles);                          /* 551FEC */
GLOBAL(texlumpinfo_t *, lumpinfo);               /* 551FF0 */
GLOBAL(int, nTexLumps);                          /* 551FF4 */
int toupper(int c);
void *realloc(void *p, size_t n);
char *strtok(char *s, const char *delim);
char *strchr(const char *s, int c);
char *strrchr(const char *s, int c);
int strncmp(const char *a, const char *b, size_t n);
void qsort(void *base, size_t num, size_t width, int (*compare)(const void *, const void *));

/* 0AFCB0: CleanupName (in upper case, filled up with zeros to 16 characters) */
void CleanupName(const char *in, char *out)
{
    int i;
    for (i = 0; i < 16 && in[i]; i++) out[i] = toupper(in[i]);
    for (; i < 16; i++) out[i] = 0;
}

/* 0AFD10: lump_sorter */
int lump_sorter(const void *lump1, const void *lump2)
{
    const byte *a = (const byte *)((const texlumpinfo_t *)lump1)->lump.name, *b = (const byte *)((const texlumpinfo_t *)lump2)->lump.name;
    while (*a == *b) {
        if (!*a) return 0;
        a++, b++;
    }
    return *a < *b ? -1 : 1;
}

static void SafeRead(void *f, void *buffer, int count)
{
    if (g_pFileSystem->vtbl->Read(g_pFileSystem, buffer, count, f) != count) Sys_Error("File read failure");
}

/* 0AFD60: TEX_InitFromWad (path: names separated by semicolons) */
qboolean TEX_InitFromWad(char *path)
{
    char szTmpPath[1024], wadName[260], wadPath[260], *pszWadFile;
    wadinfo_t header;
    Q_strncpy(szTmpPath, path, 1023);
    if (!strchr(szTmpPath, ';')) {
        int length = strlen_(szTmpPath);
        szTmpPath[length] = ';';
        szTmpPath[length + 1] = 0;
    }
    for (pszWadFile = strtok(szTmpPath, ";"); pszWadFile; pszWadFile = strtok(NULL, ";")) {
        char *p, *slash, *backslash;
        void *texfile;
        for (p = pszWadFile; *p; p++) if (*p == '\\') *p = '/';
        slash = strrchr(pszWadFile, '/');
        backslash = strrchr(pszWadFile, '\\');
        if (backslash > slash) slash = backslash;
        strcpy_(wadName, slash ? slash + 1 : pszWadFile);
        p = strrchr(wadName, '.');
        if (p) *p = 0;
        _snprintf(wadPath, 256, "%s", wadName);
        COM_DefaultExtension(wadPath, ".wad");
        if (strstr(wadName, "pldecal")) continue;    /* the players' own decals */
        texfile = FS_Open(wadPath, "rb");
        texfiles[nTexFiles] = texfile;
        if (!texfile) {
            Sys_Error("WARNING: couldn't open %s\n", wadPath);
            return FALSE;
        }
        nTexFiles++;
        SafeRead(texfile, &header, sizeof(header));
        if (strncmp(header.identification, "WAD2", 4) && strncmp(header.identification, "WAD3", 4))
            Sys_Error("TEX_InitFromWad: %s isn't a wadfile", wadPath);
        g_pFileSystem->vtbl->Seek(g_pFileSystem, texfile, header.infotableofs, 0);
        lumpinfo = realloc(lumpinfo, (nTexLumps + header.numlumps) * sizeof(texlumpinfo_t));
        for (int i = 0; i < header.numlumps; i++) {
            SafeRead(texfile, &lumpinfo[nTexLumps], sizeof(lumpinfo_t));
            CleanupName(lumpinfo[nTexLumps].lump.name, lumpinfo[nTexLumps].lump.name);
            lumpinfo[nTexLumps].iTexFile = nTexFiles - 1;
            nTexLumps++;
        }
    }
    qsort(lumpinfo, nTexLumps, sizeof(texlumpinfo_t), lump_sorter);
    return TRUE;
}
