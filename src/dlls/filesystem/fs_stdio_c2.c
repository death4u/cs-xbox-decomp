/* fs_stdio_c2.c - CFileSystem_Stdio: the file system on the C library and the Win32 functions of the Xbox (decompiled from default.xbe) */
#include "fs_base_c2.h"
GLOBAL(void *, vtbl_CFileSystem_Stdio[]);        /* 345A58 */
GLOBAL(CFileSystem, g_FileSystem_Stdio);         /* 5620B8 */
typedef struct { char *_ptr; int _cnt; char *_base; int _flag; } FILE_xb;
enum { _IOEOF_XB = 0x10, _IOERR_XB = 0x20 };
int fseek(void *file, int pos, int whence);
int ftell(void *file);
unsigned fread(void *dest, unsigned size, unsigned count, void *file);
unsigned fwrite(const void *src, unsigned size, unsigned count, void *file);
int vfprintf_xb(void *file, const char *format, void *list);
int fflush(void *file);
char *fgets(char *dest, int size, void *file);
int setvbuf(void *file, char *buffer, int mode, unsigned size);
int stat_crt(const char *path, stat_xb *buf);
int FindFirstFile_xb(const char *wildcard, FindFileData *data);
int FindNextFile_xb(int handle, FindFileData *data);
int CloseHandle_xb(int handle);
CFileSystem *CBaseFileSystem_Construct(CFileSystem *self);
void CBaseFileSystem_Destruct(CFileSystem *self);
void CBaseFileSystem_RemoveAllSearchPaths(CFileSystem *self);

/* 114120: CFileSystem_Stdio_Construct */
CFileSystem *CFileSystem_Stdio_Construct(CFileSystem *self)
{
    self = CBaseFileSystem_Construct(self);
    self->vtbl = vtbl_CFileSystem_Stdio;
    return self;
}

/* 114160: CFileSystem_Stdio_Destruct */
void CFileSystem_Stdio_Destruct(CFileSystem *self)
{
    self->vtbl = vtbl_CFileSystem_Stdio;
    CBaseFileSystem_RemoveAllSearchPaths(self);
    CBaseFileSystem_PrintOpenedFilesFn(self);
    CBaseFileSystem_Destruct(self);
}

/* 114130: CFileSystem_Stdio_DeletingDestructor */
CFileSystem *CFileSystem_Stdio_DeletingDestructor(CFileSystem *self, int flags)
{
    CFileSystem_Stdio_Destruct(self);
    if ((flags & 1) && self) free(self);
    return self;
}

/* 114410: GetFileSystem_Stdio */
CFileSystem *GetFileSystem_Stdio(void) { return &g_FileSystem_Stdio; }
/* 114430: GetFileCache */
CFileCache *GetFileCache(void) { return &g_FileCache; }

/* 1141F0: CFileSystem_Stdio_FS_fopen */
void *CFileSystem_Stdio_FS_fopen(CFileSystem *self, const char *filename, const char *options) { return fopen(filename, options); }
/* 114210: CFileSystem_Stdio_FS_fclose */
void CFileSystem_Stdio_FS_fclose(CFileSystem *self, FILE_xb *fp) { fclose(fp); }
/* 114220: CFileSystem_Stdio_FS_fseek */
void CFileSystem_Stdio_FS_fseek(CFileSystem *self, FILE_xb *fp, int pos, int seekType) { fseek(fp, pos, seekType); }
/* 114240: CFileSystem_Stdio_FS_ftell */
int CFileSystem_Stdio_FS_ftell(CFileSystem *self, FILE_xb *fp) { return ftell(fp); }
/* 114250: CFileSystem_Stdio_FS_feof */
int CFileSystem_Stdio_FS_feof(CFileSystem *self, FILE_xb *fp) { return fp->_flag & _IOEOF_XB; }
/* 114260: CFileSystem_Stdio_FS_fread */
unsigned CFileSystem_Stdio_FS_fread(CFileSystem *self, void *dest, unsigned size, unsigned count, FILE_xb *fp) { return fread(dest, size, count, fp); }
/* 114280: CFileSystem_Stdio_FS_fwrite */
unsigned CFileSystem_Stdio_FS_fwrite(CFileSystem *self, const void *src, unsigned size, unsigned count, FILE_xb *fp) { return fwrite(src, size, count, fp); }
/* 1142A0: CFileSystem_Stdio_FS_vfprintf */
int CFileSystem_Stdio_FS_vfprintf(CFileSystem *self, FILE_xb *fp, const char *fmt, void *list) { return vfprintf_xb(fp, fmt, list); }
/* 1142C0: CFileSystem_Stdio_FS_ferror */
int CFileSystem_Stdio_FS_ferror(CFileSystem *self, FILE_xb *fp) { return fp->_flag & _IOERR_XB; }
/* 1142D0: CFileSystem_Stdio_FS_fflush */
int CFileSystem_Stdio_FS_fflush(CFileSystem *self, FILE_xb *fp) { return fflush(fp); }
/* 1142E0: CFileSystem_Stdio_FS_fgets */
char *CFileSystem_Stdio_FS_fgets(CFileSystem *self, char *dest, int destSize, FILE_xb *fp) { return fgets(dest, destSize, fp); }
/* 114300: CFileSystem_Stdio_FS_stat */
int CFileSystem_Stdio_FS_stat(CFileSystem *self, const char *path, stat_xb *buf) { return stat_crt(path, buf); }
/* 114320: CFileSystem_Stdio_FS_FindFirstFile */
int CFileSystem_Stdio_FS_FindFirstFile(CFileSystem *self, const char *findname, FindFileData *dat) { return FindFirstFile_xb(findname, dat); }
/* 114330: CFileSystem_Stdio_FS_FindNextFile */
byte CFileSystem_Stdio_FS_FindNextFile(CFileSystem *self, int handle, FindFileData *dat) { return FindNextFile_xb(handle, dat) != 0; }
/* 114350: CFileSystem_Stdio_FS_FindClose */
byte CFileSystem_Stdio_FS_FindClose(CFileSystem *self, int handle) { return CloseHandle_xb(handle) != 0; }
/* 114370: CFileSystem_Stdio_IsFileCacheEnabled */
byte CFileSystem_Stdio_IsFileCacheEnabled(CFileSystem *self) { return TRUE; }
/* 114380: CFileSystem_Stdio_IsFileImmediatelyAvailable */
byte CFileSystem_Stdio_IsFileImmediatelyAvailable(CFileSystem *self, const char *pFileName) { return TRUE; }
/* 114390: CFileSystem_Stdio_HintResourceNeed */
int CFileSystem_Stdio_HintResourceNeed(CFileSystem *self, const char *hintlist, int forgetEverything) { return 0; }
/* 1143A0: CFileSystem_Stdio_ReleaseReadBuffer */
void CFileSystem_Stdio_ReleaseReadBuffer(CFileSystem *self, CFileHandle *file, void *readBuffer) {}
/* 1141E0: CFileSystem_Stdio_Mount (and Unmount: nothing to do) */
void CFileSystem_Stdio_Mount(CFileSystem *self) {}

/* 1143B0: CFileSystem_Stdio_SetVBuf */
int CFileSystem_Stdio_SetVBuf(CFileSystem *self, CFileHandle *stream, char *buffer, int mode, int size)
{
    if (!stream) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to SetVBuf NULL file handle!\n");
        return 0;
    }
    return setvbuf(stream->m_pFile, buffer, mode, size);
}

/* 1143F0: CFileSystem_Stdio_GetInterfaceVersion */
void CFileSystem_Stdio_GetInterfaceVersion(CFileSystem *self, char *p, int maxlen) { strncpy(p, "Stdio", maxlen); }
