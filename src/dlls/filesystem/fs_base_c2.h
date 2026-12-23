/* fs_base_c2.h - private declarations of CBaseFileSystem (fs_base_c2.c, fs_find_c2.c, fs_stdio_c2.c) */
#ifndef FS_BASE_C2_H
#define FS_BASE_C2_H
#include "filecache_c2.h"
enum { FILESYSTEM_WARNING = -1, FILESYSTEM_WARNING_QUIET, FILESYSTEM_WARNING_REPORTUNCLOSED, FILESYSTEM_WARNING_REPORTUSAGE, FILESYSTEM_WARNING_REPORTALLACCESSES };
enum { SEEK_HEAD, SEEK_CURRENT, SEEK_TAIL };
#define S_IFDIR_XB 0x4000
#define SLASH '\\'       /* the separator of the Xbox */

/* CRT and Win32 functions */
void *fopen(const char *name, const char *mode);
int fclose(void *file);
int fprintf(void *file, const char *format, ...);
int printf(const char *format, ...);
/* a va_list passed on as the CRT's 'void *list': on x86 it is the pointer itself; on ARM (AAPCS) va_list is a
 * struct holding that pointer (src/platform rebuilds the va_list from it) */
#ifdef __arm__
#define VA_AS_PTR(ap) (*(void **)&(ap))
#else
#define VA_AS_PTR(ap) ((void *)(ap))
#endif
int vsnprintf_xb(char *buffer, unsigned count, const char *format, void *list);
char *strstr(const char *string, const char *find);
char *strchr(const char *string, int c);
char *strrchr(const char *string, int c);
char *strncpy(char *to, const char *from, unsigned count);
char *strlwr(char *string);
int toupper(int c);
int mkdir_xb(const char *path);
int unlink_xb(const char *path);

/* fs_base_c2.c */
void CBaseFileSystem_Warning(CFileSystem *self, int level, const char *fmt, ...);
void *CBaseFileSystem_Trace_FOpen(CFileSystem *self, const char *filename, const char *options);
void CBaseFileSystem_Trace_FClose(CFileSystem *self, void *fp);
CFileHandle *CBaseFileSystem_FindFile(CSearchPath *path, CFileSystem *self, const char *pFileName, const char *pOptions);
CSearchPath *CBaseFileSystem_GetWritePath(CFileSystem *self, const char *pathID);
void CBaseFileSystem_AddPackFiles(CFileSystem *self, const char *pPath);
byte CBaseFileSystem_Prepare(CFileSystem *self, CSearchPath *packfile, int offsetOfPack);
void CBaseFileSystem_PrintOpenedFilesFn(CFileSystem *self);
CFileHandle *CBaseFileSystem_WrapFile(CFileSystem *self, void *fp, const char *fullPath);
void LogCacheTree(const char *fullPath, const char *name);
void AppendSlash(char *path);

static inline void FixSlashes(char *path) { for (; *path; path++) if (*path == '/') *path = SLASH; }

/* CUtlSymbol::String */
static inline const char *SymbolString(CUtlSymbol symbol)
{
    CUtlSymbol_Initialize();
    return CUtlSymbolTable_String(CUtlSymbol_s_pSymbolTable, symbol);
}
static inline CUtlSymbol MakeSymbol(const char *string)
{
    CUtlSymbol symbol;
    CUtlSymbol_Initialize();
    return *CUtlSymbolTable_AddString(CUtlSymbol_s_pSymbolTable, &symbol, string);
}

/* a string on the stack: "<search path><name>" with backslashes */
#define FULL_PATH(var, path, name) \
    char var[strlen(SymbolString((path)->m_Path)) + strlen(name) + 1]; \
    strcpy(var + strlen(strcpy(var, SymbolString((path)->m_Path))), name); \
    FixSlashes(var)
#endif
