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
