/* filesystem_c2.h - the file system of the Xbox build: Valve's CBaseFileSystem / CFileSystem_Stdio (search paths, .pak files, localised
 * archives) and the preload cache.  Interface: hlsdk public/FileSystem.h */
#ifndef FILESYSTEM_C2_H
#define FILESYSTEM_C2_H
#include "utlsymbol_c2.h"
typedef struct CFileSystem CFileSystem;
typedef struct { void *base; } CLangFile;                          /* an open localised archive (outside this module) */

/* FileHandle_t: a file in the cache, in a localised archive, on disk or in a pack */
typedef struct CFileHandle {
    CLangFile *m_pLangFile;
    byte *m_pBuffer;         /* its contents, if loaded */
    int m_nPosition;
    void *m_pFile;           /* FILE * */
    int m_iCacheEntry;       /* -1: not in the cache */
    byte m_bPack;            /* m_pFile is the pack */
    int m_nStartOffset, m_nLength, m_nFileTime;
} CFileHandle;

typedef struct { void *m_pFile; char *m_pName; } COpenedFile;

/* the files of a pack, sorted by symbol */
typedef struct { CUtlSymbol m_Name; int m_nPosition, m_nLength; } CPackFileEntry;
typedef struct { int m_Left, m_Right, m_Parent, m_Tag; CPackFileEntry m_Data; } PackFileNode;
typedef byte (*PackFileLessFunc)(const CPackFileEntry *a, const CPackFileEntry *b);
typedef struct { PackFileLessFunc m_LessFunc; PackFileNode *m_pElements; int m_nAllocated, m_nGrowSize, m_Root, m_NumElements, m_FirstFree, m_TotalElements; } PackFileTree;

typedef struct {
    CUtlSymbol m_Path, m_PathID;
    byte m_bIsMapPath;       /* skipped by FullPathToRelativePath */
    byte m_bIsPackFile;
    int m_nPackFileTime;
    CFileHandle *m_hPackFile;
    int m_nNumPackFiles;
    int m_iFindEntry;        /* where FindNext goes on */
    PackFileTree m_PackFiles;
} CSearchPath;

typedef struct { int attributes; char skip[0x28]; char cFileName[0x114]; } FindFileData;     /* WIN32_FIND_DATA of the Xbox */
typedef struct { FindFileData findData; int m_iSearchPath; CUtlVector m_Wildcard; int m_hFind; } FindData_t;
_Static_assert(sizeof(CFileHandle) == 0x24 && sizeof(PackFileNode) == 0x1C && sizeof(CSearchPath) == 0x38 && sizeof(FindData_t) == 0x15C, "file system layout");

typedef struct { int st_dev; unsigned short st_ino, st_mode; int st_nlink_uid; int st_gid_pad, st_rdev, st_size, st_atime, st_mtime, st_ctime; } stat_xb;
typedef void (*WarningFunc)(const char *format, ...);
struct CFileSystem {
    void **vtbl;
    CUtlVector m_OpenedFiles;        /* COpenedFile */
    CUtlVector m_PackFileHandles;    /* FILE * */
    CUtlVector m_FindData;           /* FindData_t */
    CUtlVector m_SearchPaths;        /* CSearchPath */
    int m_WarningLevel;
    WarningFunc m_pfnWarning;
    int m_iOpenFiles;
};
GLOBAL(CFileSystem *, g_pBaseFileSystem);        /* 55295C */
#define SEARCHPATH(fs, i) (((CSearchPath *)(fs)->m_SearchPaths.m_pMemory)[i])

/* fs_containers_c2.c */
CSearchPath *CSearchPath_Construct(CSearchPath *self);
void CSearchPath_Destruct(CSearchPath *self);
void PointerVector_GrowVector(CUtlVector *self, int num);
void FindData_Destruct(FindData_t *self);
int OpenedFileVector_AddToTail(CUtlVector *self, const COpenedFile *file);
void OpenedFileVector_FindAndRemove(CUtlVector *self, const COpenedFile *file);
void OpenedFileVector_Destruct(CUtlVector *self);
int FileVector_Find(const CUtlVector *self, void *const *file);
int FileVector_AddToTail(CUtlVector *self, void *const *file);
void FileVector_FindAndRemove(CUtlVector *self, void *const *file);
int SearchPathVector_AddToTail(CUtlVector *self);
void SearchPathVector_RemoveAll(CUtlVector *self);
void SearchPathVector_Destruct(CUtlVector *self);
int FindDataVector_InsertBefore(CUtlVector *self, int elem);
void FindDataVector_FastRemove(CUtlVector *self, int elem);
void FindDataVector_Destruct(CUtlVector *self);
void COpenedFile_CopyConstruct(COpenedFile *self, const COpenedFile *from);
void COpenedFile_SetName(COpenedFile *self, const char *name);
byte CPackFileEntry_Less(const CPackFileEntry *a, const CPackFileEntry *b);
int PackFileTree_Find(PackFileTree *self, const CPackFileEntry *entry);
int PackFileTree_Insert(PackFileTree *self, const CPackFileEntry *entry);
#endif
