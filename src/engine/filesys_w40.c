/* filesys_w40.c - common.c file helpers: COM_FreeFile, COM_CopyFileChunk, COM_LoadCacheFile, COM_LoadFileForMe (agent w40) */
#include "delta_w40.h"

/* 03F6D0: COM_FreeFile */
void COM_FreeFile(void *buffer)
{
    g_pfnCOM_FreeFileHook(&buffer);
    if (buffer)
        free(buffer);
}

/* 03F6F0: COM_CopyFileChunk (ebx = dst, edi = src) - nSize bytes in 1 KB pieces, then both files flushed */
void COM_CopyFileChunk(w20_FileHandle_t dst, w20_FileHandle_t src, int nSize)
{
    int copysize = nSize;
    char copybuf[1024];

    while (copysize > 1024) {
        FS34_Read(copybuf, 1024, src);
        FS34_Write(copybuf, 1024, dst);
        copysize -= 1024;
    }
    FS34_Read(copybuf, copysize, src);
    FS34_Write(copybuf, copysize, dst);
    FS40_Flush(src);
    FS40_Flush(dst);
}

/* 03F7B0: COM_LoadCacheFile - into the cache entry cu (COM_LoadFile(path, 3, NULL) inlined) */
void COM_LoadCacheFile(const char *path, void *cu)
{
    loadcache = cu;
    COM_LoadFile_w40(path, 3, NULL);
}

/* 03FD30: COM_LoadFileForMe - malloc'ed (COM_LoadFile(filename, 5, pLength) inlined) */
byte *COM_LoadFileForMe(const char *filename, int *pLength)
{
    return COM_LoadFile_w40(filename, 5, pLength);
}

/* 046870: FS_Open (edx = options) */
w20_FileHandle_t FS_Open(const char *path, const char *options)
{
    return FS34_Open(path, options);
}

/* 046890: FS_Close (edx = file) */
void FS_Close(w20_FileHandle_t file)
{
    FS34_Close(file);
}

/* 0468A0: FS_FPrintf - formats into 8 KB, then the file system's FPrintf with the text as its format (sic) */
void FS_FPrintf(void *f, const char *fmt, ...)
{
    char data[8192];
    __builtin_va_list ap;

    __builtin_va_start(ap, fmt);
    vsprintf(data, fmt, ap);
    __builtin_va_end(ap);
    FS40_FPrintf((w20_FileHandle_t)f, data);
}

/* 03FCA0: COM_Log (ecx = pszFile) - appends a line to a log file (c:\hllog.txt by default) */
void COM_Log(const char *pszFile, const char *fmt, ...)
{
    char string[1024];
    __builtin_va_list ap;
    w20_FileHandle_t fp;

    if (!pszFile)
        pszFile = "c:\\hllog.txt";
    __builtin_va_start(ap, fmt);
    vsnprintf(string, sizeof(string), fmt, ap);
    __builtin_va_end(ap);
    fp = FS34_Open(pszFile, "a+t");
    if (fp) {
        FS_FPrintf(fp, "%s", string);
        FS34_Close(fp);
    }
}

/* 03D9F0: COM_SizeofResourceList (edi = pList, ebx = ri) - total download size, per resource type */
int COM_SizeofResourceList(w40_resource_t *pList, w40_resourceinfo_t *ri)
{
    w40_resource_t *p;
    int nSize = 0;
    int i;

    for (i = 0; i < 8; i++)
        ri->info[i].size = 0;
    for (p = pList->pNext; p != pList; p = p->pNext) {
        nSize += p->nDownloadSize;
        if (p->type == 2 /* t_model */ && p->nIndex == 1)   /* the world */
            ri->info[6 /* t_world */].size += p->nDownloadSize;
        else
            ri->info[p->type].size += p->nDownloadSize;
    }
    return nSize;
}

/* 03FA70: COM_ListMaps - the maps of this game directory: outdated ones (BSP version != 30) first, then the rest
 * (Sys_FindFirst / FindNext / FindClose inlined) */
void COM_ListMaps(const char *pszSubString)
{
    int nSubStringLen = 0, i;
    const char *findfn;
    char mapwild[11];
    char curDir[260];
    char sz[64];
    struct { int version; int lumps[30]; } header;   /* dheader_t: the first 0x7C bytes of the bsp */
    w20_FileHandle_t fp;
    int k;

    if (pszSubString && *pszSubString)
        nSubStringLen = w40_strlen(pszSubString);
    Con_Printf("-------------\n");
    for (i = 1; i >= 0; i--) {
        for (k = 0; k < 11; k++)
            mapwild[k] = "maps/*.bsp"[k];
        if (g_hfind != -1)
            Sys_Error("Sys_FindFirst without close");
        for (findfn = FS34_FindFirst(mapwild, &g_hfind); findfn; findfn = FS34_FindNext(g_hfind)) {
            Q_snprintf(curDir, sizeof(curDir), "maps/%s", findfn);
            FS40_GetLocalPath(curDir, curDir, sizeof(curDir));
            if (!strstr(curDir, com_gamedir))
                continue;
            if (nSubStringLen && strnicmp(findfn, pszSubString, nSubStringLen))
                continue;
            for (k = 0; k < 31; k++)
                ((int *)&header)[k] = 0;
            sprintf(sz, "maps/%s", findfn);
            fp = FS34_Open(sz, "rb");
            if (fp) {
                FS34_Read(&header, sizeof(header), fp);
                FS34_Close(fp);
            }
            if (header.version == 30) {
                if (!i)
                    Con_Printf("%s %s\n", "(fs)", findfn);
            } else if (i) {
                Con_Printf("OUTDATED:  %s %s\n", "(fs)", findfn);
            }
        }
        if (g_hfind != -1)
            g_hfind = -1;   /* Sys_FindClose */
    }
}
