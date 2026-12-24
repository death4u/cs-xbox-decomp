/* fs_base_c2.c - CBaseFileSystem: search paths, packs, opening and reading files (decompiled from default.xbe; interface: hlsdk
 * public/FileSystem.h) */
#include "fs_base_c2.h"
#include "plat_svt.h"
GLOBAL(void *, vtbl_CBaseFileSystem[]);          /* 345258 */
GLOBAL(void *, vtbl_IBaseInterface[]);           /* 339828 */
GLOBAL(float, g_flFileSystemCount);              /* 37BACC: doubled by every constructor, otherwise unused */
GLOBAL(char, g_szCacheTreeLog[]);                /* 552750: "" = no log */
typedef struct { int data[7]; } critsect_t;
GLOBAL(critsect_t, g_CacheThreadLock);           /* 527830 */
#ifdef DECOMP_TEST
/* the test image calls through the kernel import slots */
GLOBAL(void, (__attribute__((stdcall)) *c2imp_EnterCriticalSection)(critsect_t *cs));      /* 3210C0 */
GLOBAL(void, (__attribute__((stdcall)) *c2imp_LeaveCriticalSection)(critsect_t *cs));      /* 3210C4 */
#define EnterCriticalSection(cs) c2imp_EnterCriticalSection(cs)
#define LeaveCriticalSection(cs) c2imp_LeaveCriticalSection(cs)
#else
/* the Vita: native critical sections (src/platform/vita/xapi_sys.c) */
void EnterCriticalSection(void *cs);
void LeaveCriticalSection(void *cs);
#endif
const char *stristr_(const char *string, const char *find);
void COM_FixSlashes(char *path);

/* the localised archive ("English.<name>", ...) and the file that is open in it */
typedef struct {
    char head[0x120];
    int m_hFile;             /* -1: the archive could not be opened */
    char skip[0x114];
    int m_nFileSize;
    char skip2[4];
    int m_nPosition;
    byte m_bFileOpen;
} CLangArchive;
_Static_assert(__builtin_offsetof(CLangArchive, m_nFileSize) == 0x238 && __builtin_offsetof(CLangArchive, m_bFileOpen) == 0x244, "CLangArchive");
GLOBAL(CLangArchive **, g_pLangFile);            /* 552744 */
GLOBAL(char, g_szLangFileName[260]);             /* 552858 */
byte CLangArchive_FileExists(CLangArchive *self, const char *name);
int CLangArchive_FindFile(CLangArchive *self, const char *name);
byte CLangArchive_OpenFile(CLangArchive *self, const char *name);
int CLangArchive_Read(CLangArchive *self, void *output, int size);
int CLangArchive_Seek(CLangArchive *self, int position);
void CLangFile_Close(CLangArchive **self);
void CLangArchive_Destruct(CLangArchive *self);
CLangArchive **CLangFile_Construct(CLangArchive **self, const char *name);
GLOBAL(byte, g_bLogCacheTree);                   /* 552748 */
int GetFileAttributes_xb(const char *name);
char *lstrcpyn_xb(char *to, const char *from, int count);
int GetLanguage_xb(void);
int sprintf(char *buffer, const char *format, ...);

/* ReadLocalFile::open of a localised archive that may be missing */
static void DeleteLangFile(CLangArchive **file)
{
    CLangArchive *archive = *file;
    if (archive) {
        CLangArchive_Destruct(archive);
        free(archive);
    }
    free(file);
}

/* 10FFB0: CFileHandle_Construct */
CFileHandle *CFileHandle_Construct(CFileHandle *self)
{
    self->m_pLangFile = NULL;
    self->m_pBuffer = NULL;
    self->m_pFile = NULL;
    self->m_iCacheEntry = -1;
    self->m_nStartOffset = 0;
    self->m_nLength = 0;
    self->m_nFileTime = 0;
    self->m_bPack = FALSE;
    return self;
}

/* 10FFD0: LogCacheTree_Begin - a new log of the opened files for this map; NULL: none */
void LogCacheTree_Begin(const char *name)
{
    if (!g_bLogCacheTree) return;
    if (!name) {
        g_szCacheTreeLog[0] = 0;
        return;
    }
    strncpy(g_szCacheTreeLog, name, 259);
    g_szCacheTreeLog[259] = 0;
    strcpy_(g_szCacheTreeLog + strlen_(g_szCacheTreeLog), ".txt");
    unlink_xb(g_szCacheTreeLog);
}

/* 110280: FileSystem_SetLanguageFile: open the archive with the files of the language of the console */
void FileSystem_SetLanguageFile(const char *name)
{
    char fileName[260];
    const char *format;
    if (stricmp(g_szLangFileName, name) == 0) return;
    if (g_pLangFile) DeleteLangFile(g_pLangFile);
    lstrcpyn_xb(g_szLangFileName, name, sizeof(g_szLangFileName));
    switch (GetLanguage_xb()) {
    case 4: format = "French.%s"; break;
    case 5: format = "Spanish.%s"; break;
    case 6: format = "Italian.%s"; break;
    case 7: format = "Korean.%s"; break;
    default: format = "English.%s"; break;
    }
    sprintf(fileName, format, name);
    if (GetFileAttributes_xb(fileName) == -1) sprintf(fileName, "English.%s", name);
    if (GetFileAttributes_xb(fileName) == -1) sprintf(fileName, "%s", name);
    CLangArchive **file = malloc(sizeof(*file));
    if (file) file = CLangFile_Construct(file, fileName);
    g_pLangFile = file;
    if ((*file)->m_hFile == -1) {
        DeleteLangFile(file);
        g_pLangFile = NULL;
        LogCacheTree_Begin(name);
    }
}

/* 110420: CBaseFileSystem_Construct */
CFileSystem *CBaseFileSystem_Construct(CFileSystem *self)
{
    self->vtbl = vtbl_CBaseFileSystem;
    g_flFileSystemCount += g_flFileSystemCount;
    CUtlVector *vectors[] = { &self->m_OpenedFiles, &self->m_PackFileHandles, &self->m_FindData, &self->m_SearchPaths };
    for (int i = 0; i < 4; i++) {
        vectors[i]->m_pMemory = NULL;
        vectors[i]->m_nAllocated = vectors[i]->m_nGrowSize = vectors[i]->m_Size = 0;
    }
    g_pBaseFileSystem = self;
    self->m_WarningLevel = FILESYSTEM_WARNING_REPORTUNCLOSED;
    self->m_pfnWarning = NULL;
    self->m_iOpenFiles = 0;
    return self;
}

/* 1104B0: CBaseFileSystem_Destruct */
void CBaseFileSystem_Destruct(CFileSystem *self)
{
    self->vtbl = vtbl_CBaseFileSystem;
    g_FileCache.m_bRunThread = FALSE;
    EnterCriticalSection(&g_CacheThreadLock);        /* wait for the loader thread */
    LeaveCriticalSection(&g_CacheThreadLock);
    SearchPathVector_Destruct(&self->m_SearchPaths);
    FindDataVector_Destruct(&self->m_FindData);
    CUtlMemory_Purge(&self->m_FindData);
    CUtlVector_PurgeBytes(&self->m_PackFileHandles);
    OpenedFileVector_Destruct(&self->m_OpenedFiles);
    CUtlMemory_Purge(&self->m_OpenedFiles);
    self->vtbl = vtbl_IBaseInterface;
}

/* 110480: CBaseFileSystem_DeletingDestructor */
CFileSystem *CBaseFileSystem_DeletingDestructor(CFileSystem *self, int flags)
{
    CBaseFileSystem_Destruct(self);
    if ((flags & 1) && self) free(self);
    return self;
}

/* 110030: LogCacheTree: list where the files were found, for building the disc image ("<name>" "Game\<path>").  fullPath NULL: not found */
void LogCacheTree(const char *fullPath, const char *name)
{
    if (!g_szCacheTreeLog[0] || stristr_(name, "CacheTree-")) return;
    byte bFailed = !fullPath || !*fullPath;
    char gamePath[264] = "", fileName[264] = "";
    if (!bFailed) {
        if (fullPath[1] == ':') {
            if (*fullPath == 'd' || *fullPath == 'D') {       /* the DVD; files of the hard disk are not logged */
                strcpy(gamePath, "Game");
                strcpy(gamePath + strlen(gamePath), fullPath + 2);
            }
        } else {
            if (*fullPath == '\\' || *fullPath == '/') fullPath++;
            strcpy(gamePath, "Game\\");
            strcpy(gamePath + strlen(gamePath), fullPath);
        }
    }
    if (!gamePath[0] && !bFailed) return;
    strcpy(fileName, name);
    FixSlashes(gamePath);
    FixSlashes(fileName);
    void *log = fopen(g_szCacheTreeLog, "at");
    if (!log) return;
    if (stricmp(fileName, "listenserver.cfg") == 0) {
        fprintf(log, "\"listenserver.cfg\" \"Game\\cstrike\\listenserver.cfg\"\n");
        fprintf(log, "\"server.cfg\" \"Game\\cstrike\\server.cfg\"\n");
        fprintf(log, "\"singleplayer.cfg\" \"Game\\cstrike\\singleplayer.cfg\"\n");
    } else if (bFailed) {
        fprintf(log, "\"%s\" : FAILED\n", fileName);
    } else {
        fprintf(log, "\"%s\" \"%s\"\n", fileName, gamePath);
    }
    fclose(log);
}

/* 112FA0: CBaseFileSystem_Warning */
void CBaseFileSystem_Warning(CFileSystem *self, int level, const char *fmt, ...)
{
    if (level > self->m_WarningLevel) return;
    char warningtext[4096];
    __builtin_va_list argptr;
    __builtin_va_start(argptr, fmt);
    vsnprintf_xb(warningtext, sizeof(warningtext), fmt, VA_AS_PTR(argptr));
    __builtin_va_end(argptr);
    printf(warningtext);
    if (self->m_pfnWarning) self->m_pfnWarning(warningtext);
}

/* 113240: AppendSlash: the path ends with one backslash and has no other slashes */
void AppendSlash(char *path)
{
    int len = strlen(path);
    if (path[len - 1] != '\\' && path[len - 1] != '/') {
        path[len] = SLASH;
        path[len + 1] = '\0';
    }
    FixSlashes(path);
}

/* --- the files that are open */
/* 111EE0: CBaseFileSystem_Trace_FOpen */
void *CBaseFileSystem_Trace_FOpen(CFileSystem *self, const char *filename, const char *options)
{
    void *fp = V_IFileSystem_FS_fopen(self, filename, options);
    if (!fp) return NULL;
    COpenedFile file = { NULL, NULL };
    COpenedFile_SetName(&file, filename);
    file.m_pFile = fp;
    OpenedFileVector_AddToTail(&self->m_OpenedFiles, &file);
    self->m_iOpenFiles++;
    if (self->m_WarningLevel >= FILESYSTEM_WARNING_REPORTUSAGE + 1)
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING_REPORTALLACCESSES, "---FS:  open %s %p %i\n", filename, fp, self->m_iOpenFiles);
    if (file.m_pName) free(file.m_pName);
    return fp;
}

/* 111F90: CBaseFileSystem_Trace_FClose */
void CBaseFileSystem_Trace_FClose(CFileSystem *self, void *fp)
{
    if (!fp) return;
    COpenedFile *files = self->m_OpenedFiles.m_pMemory;
    int i;
    for (i = 0; i < self->m_OpenedFiles.m_Size && files[i].m_pFile != fp; i++) ;
    if (i < self->m_OpenedFiles.m_Size) {
        COpenedFile file;
        self->m_iOpenFiles--;
        COpenedFile_CopyConstruct(&file, &files[i]);
        if (self->m_WarningLevel >= FILESYSTEM_WARNING_REPORTALLACCESSES)
            CBaseFileSystem_Warning(self, FILESYSTEM_WARNING_REPORTALLACCESSES, "---FS:  close %s %p %i\n", file.m_pName ? file.m_pName : "???", fp, self->m_iOpenFiles);
        OpenedFileVector_FindAndRemove(&self->m_OpenedFiles, &file);
        if (file.m_pName) free(file.m_pName);
    } else if (self->m_WarningLevel >= FILESYSTEM_WARNING_REPORTALLACCESSES) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING_REPORTALLACCESSES, "Tried to close unknown file pointer %p\n", fp);
    }
    V_IFileSystem_FS_fclose(self, fp);
}

/* 112090: CBaseFileSystem_PrintOpenedFilesFn */
void CBaseFileSystem_PrintOpenedFilesFn(CFileSystem *self)
{
    for (int i = 0; i < self->m_OpenedFiles.m_Size; i++) {
        if (self->m_WarningLevel < FILESYSTEM_WARNING_REPORTUNCLOSED) continue;
        const char *name = ((COpenedFile *)self->m_OpenedFiles.m_pMemory)[i].m_pName;
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING_REPORTUNCLOSED, "File %s was never closed\n", name ? name : "???");
    }
}

/* 1106B0: CBaseFileSystem_PrintOpenedFiles */
void CBaseFileSystem_PrintOpenedFiles(CFileSystem *self) { CBaseFileSystem_PrintOpenedFilesFn(self); }

/* --- search paths */
/* 110730: CBaseFileSystem_AddSearchPath */
void CBaseFileSystem_AddSearchPath(CFileSystem *self, const char *pPath, const char *pathID)
{
    char newPath[264];
    if (strstr(pPath, ".bsp")) return;       /* the PC version looks for a pack inside the map */
    if (!strchr(pPath, ':')) {
        V_IFileSystem_GetCurrentDirectory(self, newPath, 260);
        AppendSlash(newPath);
        strcpy(newPath + strlen(newPath), pPath);
    } else {
        strcpy(newPath, pPath);
    }
    strlwr(newPath);
    AppendSlash(newPath);
    int index = SearchPathVector_AddToTail(&self->m_SearchPaths);
    CSearchPath *sp = &SEARCHPATH(self, index);
    sp->m_Path = MakeSymbol(newPath);
    sp->m_PathID = MakeSymbol(pathID);
    CBaseFileSystem_AddPackFiles(self, newPath);     /* pak files get searched second */
}

static void RemoveSearchPathAt(CFileSystem *self, int i)
{
    CSearchPath *path = &SEARCHPATH(self, i);
    CSearchPath_Destruct(path);
    int numToMove = self->m_SearchPaths.m_Size - i - 1;
    if (numToMove > 0) memmove(&SEARCHPATH(self, i), &SEARCHPATH(self, i + 1), numToMove * sizeof(CSearchPath));
    self->m_SearchPaths.m_Size--;
}

/* 110840: CBaseFileSystem_RemoveSearchPath */
byte CBaseFileSystem_RemoveSearchPath(CFileSystem *self, const char *pPath)
{
    char newPath[strlen(pPath) + 2];
    byte bret = FALSE;
    strcpy(newPath, pPath);
    strlwr(newPath);
    AppendSlash(newPath);
    CUtlSymbol symbol = MakeSymbol(newPath);
    for (int i = self->m_SearchPaths.m_Size - 1; i >= 0; i--) {
        if (SEARCHPATH(self, i).m_Path != symbol) continue;
        RemoveSearchPathAt(self, i);
        bret = TRUE;
    }
    return bret;
}

/* 113200: CBaseFileSystem_RemoveAllSearchPaths */
void CBaseFileSystem_RemoveAllSearchPaths(CFileSystem *self)
{
    SearchPathVector_RemoveAll(&self->m_SearchPaths);
    self->m_PackFileHandles.m_Size = 0;
    CUtlMemory_Purge(&self->m_PackFileHandles);
}

/* 110900: CBaseFileSystem_GetWritePath: the search path with this ID, else the first one */
CSearchPath *CBaseFileSystem_GetWritePath(CFileSystem *self, const char *pathID)
{
    CSearchPath *paths = self->m_SearchPaths.m_pMemory;
    if (pathID) {
        CUtlSymbol symbol = MakeSymbol(pathID);
        for (int i = 0; i < self->m_SearchPaths.m_Size; i++) if (paths[i].m_PathID == symbol) return &paths[i];
    }
    return paths;
}

static CFileHandle *NewFileHandle(void)
{
    CFileHandle *fh = malloc(sizeof(CFileHandle));
    if (!fh) return NULL;
    fh->m_pLangFile = NULL;
    fh->m_pBuffer = NULL;
    fh->m_pFile = NULL;
    fh->m_iCacheEntry = -1;
    fh->m_nStartOffset = fh->m_nLength = fh->m_nFileTime = 0;
    fh->m_bPack = FALSE;
    return fh;
}

typedef struct { char name[56]; int filepos, filelen; } packfile_t;      /* the directory entry of a .pak */
typedef struct { char id[4]; int dirofs, dirlen; } packheader_t;
enum { MAX_FILES_IN_PACK = 32768 };

/* 1120E0: CBaseFileSystem_Prepare: read the directory of a pack into the tree of its search path */
byte CBaseFileSystem_Prepare(CFileSystem *self, CSearchPath *packfile, int offsetOfPack)
{
    packheader_t header;
    V_IFileSystem_Seek(self, packfile->m_hPackFile, offsetOfPack, SEEK_HEAD);
    V_IFileSystem_Read(self, &header, sizeof(header), packfile->m_hPackFile);
    if (header.id[0] != 'P' || header.id[1] != 'A' || header.id[2] != 'C' || header.id[3] != 'K') {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "%s is not a packfile", SymbolString(packfile->m_Path));
        return FALSE;
    }
    int numpackfiles = (unsigned)header.dirlen / sizeof(packfile_t);
    if (numpackfiles > MAX_FILES_IN_PACK) {      /* the original passes the whole CSearchPath for the %s here and below */
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "%s has %i files", SymbolString(packfile->m_Path), numpackfiles);
        return FALSE;
    }
    if (numpackfiles <= 0) return FALSE;
    packfile_t *newfiles = malloc(numpackfiles * sizeof(packfile_t));
    if (!newfiles) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "%s out of memory allocating directoryf for %i files", SymbolString(packfile->m_Path), numpackfiles);
        return FALSE;
    }
    V_IFileSystem_Seek(self, packfile->m_hPackFile, header.dirofs + offsetOfPack, SEEK_HEAD);
    V_IFileSystem_Read(self, newfiles, header.dirlen, packfile->m_hPackFile);
    for (int i = 0; i < numpackfiles; i++) {
        CPackFileEntry lookup;
        CUtlSymbol symbol;
        strlwr(newfiles[i].name);
        COM_FixSlashes(newfiles[i].name);
        lookup.m_Name = *CUtlSymbol_Construct(&symbol, newfiles[i].name);
        lookup.m_nPosition = newfiles[i].filepos + offsetOfPack;
        lookup.m_nLength = newfiles[i].filelen;
        PackFileTree_Insert(&packfile->m_PackFiles, &lookup);
    }
    packfile->m_nNumPackFiles = numpackfiles;
    free(newfiles);
    return TRUE;
}

static void PackFileName(char *pakfile, char *fullpath, const char *pPath, int i)
{
    sprintf(pakfile, "pak%i.pak", i);
    sprintf(fullpath, "%s%s", pPath, pakfile);
    FixSlashes(fullpath);
}

/* 1122E0: CBaseFileSystem_AddPackFiles: search paths for pak0.pak, pak1.pak, ... of a directory, the highest number first */
void CBaseFileSystem_AddPackFiles(CFileSystem *self, const char *pPath)
{
    char pakfile[512], fullpath[512];
    stat_xb buf;
    int count = 0;
    for (;; count++) {
        PackFileName(pakfile, fullpath, pPath, count);
        if (V_IFileSystem_FS_stat(self, fullpath, &buf) == -1) break;
    }
    for (int i = count - 1; i >= 0; i--) {
        PackFileName(pakfile, fullpath, pPath, i);
        if (V_IFileSystem_FS_stat(self, fullpath, &buf) == -1) continue;
        int index = SearchPathVector_AddToTail(&self->m_SearchPaths);
        CSearchPath *sp = &SEARCHPATH(self, index);
        sp->m_Path = MakeSymbol(pPath);
        sp->m_bIsPackFile = TRUE;
        sp->m_nPackFileTime = V_IFileSystem_GetFileTime(self, pakfile);
        sp->m_hPackFile = NewFileHandle();
        sp->m_hPackFile->m_pFile = CBaseFileSystem_Trace_FOpen(self, fullpath, "rb");
        if (CBaseFileSystem_Prepare(self, sp, 0)) {
            FileVector_AddToTail(&self->m_PackFileHandles, &sp->m_hPackFile->m_pFile);
        } else {
            RemoveSearchPathAt(self, index);
            CBaseFileSystem_Trace_FClose(self, sp->m_hPackFile->m_pFile);        /* sic: sp is no longer ours */
        }
    }
}

/* --- finding and opening */
/* 110AD0: CBaseFileSystem_FindFile: open a file of one search path (NULL: the name is a full path) */
CFileHandle *CBaseFileSystem_FindFile(CSearchPath *path, CFileSystem *self, const char *pFileName, const char *pOptions)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (path && path->m_bIsPackFile) {
        CPackFileEntry search;
        char tempSymbol[strlen(pFileName) + 1];
        strcpy(tempSymbol, pFileName);
        strlwr(tempSymbol);
        FixSlashes(tempSymbol);
        search.m_Name = MakeSymbol(tempSymbol);
        int i = PackFileTree_Find(&path->m_PackFiles, &search);
        if (i == -1) return NULL;
        CPackFileEntry result = path->m_PackFiles.m_pElements[i].m_Data;
        V_IFileSystem_Seek(self, path->m_hPackFile, result.m_nPosition, SEEK_HEAD);
        CFileHandle *fh = NewFileHandle();
        fh->m_pFile = path->m_hPackFile->m_pFile;
        fh->m_nStartOffset = result.m_nPosition;
        fh->m_nLength = result.m_nLength;
        fh->m_nFileTime = path->m_nPackFileTime;
        fh->m_bPack = TRUE;
        return fh;
    }

    const char *directory = path ? SymbolString(path->m_Path) : "";
    char fullPath[strlen(directory) + strlen(pFileName) + 1];
    strcpy(fullPath, directory);
    strcpy(fullPath + strlen(fullPath), pFileName);
    FixSlashes(fullPath);
    int entry = CFileCache_FindEntry(&g_FileCache, fullPath);
    if (entry != -1) {
        CFileHandle *fh = NewFileHandle();
        fh->m_pFile = NULL;
        fh->m_nStartOffset = 0;
        fh->m_bPack = FALSE;
        fh->m_iCacheEntry = entry;
        fh->m_nFileTime = g_FileCache.m_Entries.m_pElements[entry].m_Data.m_nFileTime;
        fh->m_nLength = g_FileCache.m_Entries.m_pElements[entry].m_Data.m_nLength;
        return fh;
    }
    void *fp = CBaseFileSystem_Trace_FOpen(self, fullPath, pOptions);
    return fp ? CBaseFileSystem_WrapFile(self, fp, fullPath) : NULL;
}

/* 110DD0: CBaseFileSystem_FileExists */
byte CBaseFileSystem_FileExists(CFileSystem *self, const char *pFileName)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (g_pLangFile && CLangArchive_FileExists(*g_pLangFile, pFileName)) return TRUE;
    for (int i = 0; i < self->m_SearchPaths.m_Size; i++) {
        CFileHandle *fh = CBaseFileSystem_FindFile(&SEARCHPATH(self, i), self, pFileName, "rb");
        if (!fh) continue;
        V_IFileSystem_Close(self, fh);
        return TRUE;
    }
    LogCacheTree(NULL, pFileName);
    return FALSE;
}

/* 110E50: CBaseFileSystem_SizeByName */
int CBaseFileSystem_SizeByName(CFileSystem *self, const char *pFileName)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (g_pLangFile && CLangArchive_FileExists(*g_pLangFile, pFileName) && CLangArchive_FindFile(*g_pLangFile, pFileName) != -1)
        return (*g_pLangFile)->m_nFileSize;
    for (int i = 0; i < self->m_SearchPaths.m_Size; i++) {
        CFileHandle *fh = CBaseFileSystem_FindFile(&SEARCHPATH(self, i), self, pFileName, "rb");
        if (!fh) continue;
        int size = V_IFileSystem_Size(self, fh);
        V_IFileSystem_Close(self, fh);
        return size;
    }
    LogCacheTree(NULL, pFileName);
    return 0;
}

/* 112EF0: CBaseFileSystem_GetFileTime */
int CBaseFileSystem_GetFileTime(CFileSystem *self, const char *pFileName)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    for (int i = 0; i < self->m_SearchPaths.m_Size; i++) {
        CFileHandle *fh = CBaseFileSystem_FindFile(&SEARCHPATH(self, i), self, pFileName, "rb");
        if (!fh) continue;
        int time = fh->m_nFileTime;
        V_IFileSystem_Close(self, fh);
        return time;
    }
    return 0;
}

/* 110960: CBaseFileSystem_IsDirectory */
byte CBaseFileSystem_IsDirectory(CFileSystem *self, const char *pFileName)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    for (int i = 0; i < self->m_SearchPaths.m_Size; i++) {
        stat_xb buf;
        if (SEARCHPATH(self, i).m_bIsPackFile) continue;
        FULL_PATH(fullPath, &SEARCHPATH(self, i), pFileName);
        if (V_IFileSystem_FS_stat(self, fullPath, &buf) != -1 && (buf.st_mode & S_IFDIR_XB)) return TRUE;
    }
    return FALSE;
}

/* 111C10: CBaseFileSystem_GetLocalPath: the full path of a file; with a pack: directory of the pack + name */
char *CBaseFileSystem_GetLocalPath(CFileSystem *self, const char *pFileName, char *pLocalPath, int localPathBufferSize)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    for (int i = 0; i < self->m_SearchPaths.m_Size; i++) {
        stat_xb buf;
        if (!SEARCHPATH(self, i).m_bIsPackFile) {
            FULL_PATH(fullPath, &SEARCHPATH(self, i), pFileName);
            if (V_IFileSystem_FS_stat(self, fullPath, &buf) != -1) return strcpy(pLocalPath, fullPath);
            continue;
        }
        CPackFileEntry search;
        char tempSymbol[strlen(pFileName) + 1];
        strcpy(tempSymbol, pFileName);
        strlwr(tempSymbol);
        FixSlashes(tempSymbol);
        search.m_Name = MakeSymbol(tempSymbol);
        if (PackFileTree_Find(&SEARCHPATH(self, i).m_PackFiles, &search) == -1) continue;
        _snprintf(pLocalPath, localPathBufferSize - 1, "%s%s", SymbolString(SEARCHPATH(self, i).m_Path), pFileName);
        pLocalPath[localPathBufferSize - 1] = '\0';
        FixSlashes(pLocalPath);
        return pLocalPath;
    }
    return NULL;
}

/* 113020: CBaseFileSystem_FullPathToRelativePath */
byte CBaseFileSystem_FullPathToRelativePath(CFileSystem *self, const char *pFullpath, char *pRelative)
{
    byte success = FALSE;
    if ((int)strlen(pFullpath) <= 0) {
        *pRelative = '\0';
        return FALSE;
    }
    strcpy(pRelative, pFullpath);
    char inpath[strlen(pFullpath) + 1];
    strcpy(inpath, pFullpath);
    FixSlashes(inpath);
    strlwr(inpath);
    for (int i = 0; i < self->m_SearchPaths.m_Size && !success; i++) {
        if (SEARCHPATH(self, i).m_bIsMapPath) continue;
        char *searchbase = malloc(strlen(SymbolString(SEARCHPATH(self, i).m_Path)) + 1);
        strcpy(searchbase, SymbolString(SEARCHPATH(self, i).m_Path));
        FixSlashes(searchbase);
        strlwr(searchbase);
        if (strnicmp(searchbase, inpath, strlen(searchbase)) == 0) {
            success = TRUE;
            strcpy(pRelative, inpath + strlen(searchbase));
        }
        free(searchbase);
    }
    return success;
}

/* 1106C0: CBaseFileSystem_GetCurrentDirectory */
byte CBaseFileSystem_GetCurrentDirectory(CFileSystem *self, char *pDirectory, int maxlen)
{
    strcpy(pDirectory, "e:/xbox_cz");
    FixSlashes(pDirectory);
    int len = strlen(pDirectory);
    if (pDirectory[len - 1] == '\\') pDirectory[len - 1] = '\0';
    return TRUE;
}

/* 110580: CBaseFileSystem_CreateDirHierarchy */
void CBaseFileSystem_CreateDirHierarchy(CFileSystem *self, const char *relativePath, const char *pathID)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    CSearchPath *path = CBaseFileSystem_GetWritePath(self, pathID);
    FULL_PATH(fullPath, path, relativePath);
    char *end = fullPath + strlen(fullPath);
    for (char *s = fullPath; s < end; s++) {
        if (*s != '\\') continue;
        *s = '\0';
        mkdir_xb(fullPath);
        *s = SLASH;
    }
    mkdir_xb(fullPath);
}

/* 111B00: CBaseFileSystem_RemoveFile */
void CBaseFileSystem_RemoveFile(CFileSystem *self, const char *pRelativePath, const char *pathID)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    CSearchPath *path = CBaseFileSystem_GetWritePath(self, pathID);
    FULL_PATH(fullPath, path, pRelativePath);
    unlink_xb(fullPath);
}

/* a file of the localised archive: maps, wads and navigation files are streamed, everything else is loaded at once */
static CFileHandle *OpenLangFile(const char *pFileName)
{
    int size = (*g_pLangFile)->m_nFileSize;
    if (size == -1) return NULL;
    CFileHandle *fh = NewFileHandle();
    fh->m_pLangFile = (CLangFile *)g_pLangFile;
    fh->m_nLength = size;
    fh->m_nPosition = 0;
    const char *extension = pFileName + strlen(pFileName) - 4;
    if (stricmp(extension, ".nav") == 0 || stricmp(extension, ".wad") == 0 || stricmp(extension, ".bsp") == 0) {
        fh->m_pBuffer = NULL;
        return fh;
    }
    fh->m_pBuffer = malloc(size);
    CLangArchive_Read(*(CLangArchive **)fh->m_pLangFile, fh->m_pBuffer, size);
    CLangFile_Close((CLangArchive **)fh->m_pLangFile);
    return fh;
}

/* 110F00: CBaseFileSystem_Open */
CFileHandle *CBaseFileSystem_Open(CFileSystem *self, const char *pFileName, const char *pOptions, const char *pathID)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (!strstr(pOptions, "r") || strstr(pOptions, "+")) {       /* writing goes to one directory only */
        CSearchPath *path = CBaseFileSystem_GetWritePath(self, "XBX_WRITE");
        FULL_PATH(fullPath, path, pFileName);
        void *fp = CBaseFileSystem_Trace_FOpen(self, fullPath, pOptions);
        return fp ? CBaseFileSystem_WrapFile(self, fp, fullPath) : NULL;
    }
    if (g_pLangFile && !(*g_pLangFile)->m_bFileOpen && CLangArchive_FileExists(*g_pLangFile, pFileName) && CLangArchive_OpenFile(*g_pLangFile, pFileName))
        return OpenLangFile(pFileName);

    CUtlSymbol lookup = UTL_INVAL_SYMBOL;
    if (pathID) lookup = MakeSymbol(pathID);
    CFileHandle *fh = NULL;
    for (int i = 0; i < self->m_SearchPaths.m_Size; i++) {
        if (pathID && SEARCHPATH(self, i).m_PathID != lookup) continue;
        fh = CBaseFileSystem_FindFile(&SEARCHPATH(self, i), self, pFileName, pOptions);
        if (!fh) continue;
        char fullPath[260];
        strcpy(fullPath, SymbolString(SEARCHPATH(self, i).m_Path));
        int len = strlen(fullPath);
        if (fullPath[len - 1] != '/' && fullPath[len - 1] != '\\') strcpy(fullPath + len, "\\");
        strcpy(fullPath + strlen(fullPath), pFileName);
        LogCacheTree(fullPath, pFileName);
        return fh;
    }
    fh = CBaseFileSystem_FindFile(NULL, self, pFileName, pOptions);
    if (fh) LogCacheTree(pFileName, pFileName);
    return fh;
}

/* the handle of a file that has just been opened */
CFileHandle *CBaseFileSystem_WrapFile(CFileSystem *self, void *fp, const char *fullPath)
{
    stat_xb buf;
    CFileHandle *fh = NewFileHandle();
    if (V_IFileSystem_FS_stat(self, fullPath, &buf) == -1) CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "_stat on file %s which appeared to exist failed!!!\n", fullPath);
    fh->m_pFile = fp;
    fh->m_bPack = FALSE;
    fh->m_nStartOffset = 0;
    fh->m_nLength = buf.st_size;
    fh->m_nFileTime = buf.st_mtime;
    return fh;
}

/* --- open files */
/* 1113A0: CBaseFileSystem_Close */
void CBaseFileSystem_Close(CFileSystem *self, CFileHandle *file)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (!file) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to Close NULL file handle!\n");
        return;
    }
    if (file->m_iCacheEntry != -1) {
        CCacheEntry *entry = &g_FileCache.m_Entries.m_pElements[file->m_iCacheEntry].m_Data;
        entry->m_pRead = entry->m_pData;
        free(file);
        return;
    }
    if (file->m_pLangFile) {
        if (file->m_pBuffer) free(file->m_pBuffer);
        else CLangFile_Close((CLangArchive **)file->m_pLangFile);
        free(file);
        return;
    }
    void *fp = file->m_pFile;
    if (!fp) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to Close NULL file pointer inside valid file handle!\n");
        return;
    }
    if (FileVector_Find(&self->m_PackFileHandles, &file->m_pFile) != -1) return;     /* sic: handles of files in packs are never freed */
    CBaseFileSystem_Trace_FClose(self, fp);
    file->m_pFile = NULL;
    if (file) free(file);
}

/* 111470: CBaseFileSystem_Seek */
void CBaseFileSystem_Seek(CFileSystem *self, CFileHandle *file, int pos, int whence)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (!file) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "Tried to Seek NULL file handle!\n");
        return;
    }
    if (file->m_iCacheEntry != -1) {
        CFileCache_Seek(&g_FileCache, file->m_iCacheEntry, pos, whence);
        return;
    }
    if (file->m_pLangFile) {
        if (file->m_pBuffer) {
            if (whence == SEEK_CURRENT) pos += file->m_nPosition;
            else if (whence != SEEK_HEAD) pos += file->m_nLength;
            file->m_nPosition = pos;
            if (pos < 0) file->m_nPosition = 0;
            else if (pos > file->m_nLength) file->m_nPosition = file->m_nLength;
            return;
        }
        CLangArchive *archive = *(CLangArchive **)file->m_pLangFile;
        int current = archive->m_nPosition;
        if (whence == SEEK_CURRENT) pos += current;
        else if (whence != SEEK_HEAD) pos += file->m_nLength;
        if (pos < 0) pos = 0;
        else if (pos > file->m_nLength) pos = file->m_nLength;
        if (pos != current) CLangArchive_Seek(archive, pos);
        return;
    }
    if (!file->m_pFile) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to Seek NULL file pointer inside valid file handle!\n");
        return;
    }
    int seekType = whence == SEEK_HEAD ? 0 : whence == SEEK_CURRENT ? 1 : 2;
    if (file->m_bPack && whence != SEEK_CURRENT) {
        pos += file->m_nStartOffset;
        if (whence != SEEK_HEAD) pos += file->m_nLength;     /* sic: and still relative to the end of the pack */
    }
    V_IFileSystem_FS_fseek(self, file->m_pFile, pos, seekType);
}

/* 1115E0: CBaseFileSystem_Tell */
int CBaseFileSystem_Tell(CFileSystem *self, CFileHandle *file)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (!file) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to Tell NULL file handle!\n");
        return 0;
    }
    if (file->m_iCacheEntry != -1) {
        CCacheEntry *entry = &g_FileCache.m_Entries.m_pElements[file->m_iCacheEntry].m_Data;
        return entry->m_pRead - entry->m_pData;
    }
    if (file->m_pLangFile) return file->m_pBuffer ? file->m_nPosition : (*(CLangArchive **)file->m_pLangFile)->m_nPosition;
    if (!file->m_pFile) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to Tell NULL file pointer inside valid file handle!\n");
        return 0;
    }
    return V_IFileSystem_FS_ftell(self, file->m_pFile) - file->m_nStartOffset;
}

/* 111680: CBaseFileSystem_Size */
int CBaseFileSystem_Size(CFileSystem *self, CFileHandle *file)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (!file) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to Size NULL file handle!\n");
        return 0;
    }
    if (file->m_iCacheEntry != -1) return g_FileCache.m_Entries.m_pElements[file->m_iCacheEntry].m_Data.m_nLength;
    if (!file->m_pLangFile && !file->m_pFile) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to Size NULL file pointer inside valid file handle!\n");
        return 0;
    }
    return file->m_nLength;
}

/* 1116F0: CBaseFileSystem_EndOfFile */
byte CBaseFileSystem_EndOfFile(CFileSystem *self, CFileHandle *file)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (!file) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to EndOfFile NULL file handle!\n");
        return TRUE;
    }
    if (file->m_iCacheEntry != -1) {
        CCacheEntry *entry = &g_FileCache.m_Entries.m_pElements[file->m_iCacheEntry].m_Data;
        return entry->m_pRead >= entry->m_pData + entry->m_nLength;
    }
    if (file->m_pLangFile) {
        if (file->m_pBuffer) return file->m_nPosition == file->m_nLength;
        return CLangArchive_Seek(*(CLangArchive **)file->m_pLangFile, file->m_nLength) != 0;     /* sic: goes to the end */
    }
    if (!file->m_pFile) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to EndOfFile NULL file pointer inside valid file handle!\n");
        return TRUE;
    }
    if (file->m_bPack) return V_IFileSystem_FS_ftell(self, file->m_pFile) >= file->m_nStartOffset + file->m_nLength;
    return V_IFileSystem_FS_feof(self, file->m_pFile) != 0;
}

/* 1117D0: CBaseFileSystem_Read */
int CBaseFileSystem_Read(CFileSystem *self, void *pOutput, int size, CFileHandle *file)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (!file) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to Read NULL file handle!\n");
        return 0;
    }
    if (file->m_iCacheEntry != -1) return CFileCache_Read(&g_FileCache, file->m_iCacheEntry, pOutput, size);
    if (file->m_pLangFile) {
        if (!file->m_pBuffer) return CLangArchive_Read(*(CLangArchive **)file->m_pLangFile, pOutput, size);
        int left = file->m_nLength - file->m_nPosition;
        if (size > left) size = left;
        memcpy(pOutput, file->m_pBuffer + file->m_nPosition, size);
        file->m_nPosition += size;
        return size;
    }
    if (!file->m_pFile) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to Read NULL file pointer inside valid file handle!\n");
        return 0;
    }
    return V_IFileSystem_FS_fread(self, pOutput, 1, size, file->m_pFile);
}

/* 1118B0: CBaseFileSystem_Write */
int CBaseFileSystem_Write(CFileSystem *self, const void *pInput, int size, CFileHandle *file)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (!file) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to Write NULL file handle!\n");
        return 0;
    }
    if (!file->m_pFile) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to Write NULL file pointer inside valid file handle!\n");
        return 0;
    }
    return V_IFileSystem_FS_fwrite(self, (void *)pInput, 1, size, file->m_pFile);
}

/* 111910: CBaseFileSystem_FPrintf */
int CBaseFileSystem_FPrintf(CFileSystem *self, CFileHandle *file, const char *pFormat, ...)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (!file) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to FS: fprintf NULL file handle!\n");
        return 0;
    }
    if (!file->m_pFile) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to FS: fprintf NULL file pointer inside valid file handle!\n");
        return 0;
    }
    __builtin_va_list args;
    __builtin_va_start(args, pFormat);
    int len = V_IFileSystem_FS_vfprintf(self, file->m_pFile, pFormat, VA_AS_PTR(args));
    __builtin_va_end(args);
    return len;
}

/* 111970: CBaseFileSystem_GetReadBuffer: the contents of a file that is in memory */
void *CBaseFileSystem_GetReadBuffer(CFileSystem *self, CFileHandle *file, int *outBufferSize, byte failIfNotInCache)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (!file) return NULL;
    if (file->m_iCacheEntry != -1) {
        CCacheEntry *entry = &g_FileCache.m_Entries.m_pElements[file->m_iCacheEntry].m_Data;
        *outBufferSize = entry->m_nLength;
        entry->m_nUseCount++;
        return entry->m_pData;
    }
    if (!file->m_pLangFile) {
        *outBufferSize = 0;
        return NULL;
    }
    if (!file->m_pBuffer) return NULL;
    *outBufferSize = file->m_nLength;
    return file->m_pBuffer;
}

/* 1119E0: CBaseFileSystem_IsOk */
byte CBaseFileSystem_IsOk(CFileSystem *self, CFileHandle *file)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (!file) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to IsOk NULL file handle!\n");
        return FALSE;
    }
    if (file->m_iCacheEntry != -1 || file->m_pLangFile) return TRUE;
    if (!file->m_pFile) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to IsOk NULL file pointer inside valid file handle!\n");
        return FALSE;
    }
    return V_IFileSystem_FS_ferror(self, file->m_pFile) == 0;
}

/* 111A50: CBaseFileSystem_Flush */
void CBaseFileSystem_Flush(CFileSystem *self, CFileHandle *file)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (!file) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to Flush NULL file handle!\n");
        return;
    }
    if (file->m_iCacheEntry != -1 || file->m_pBuffer) return;
    if (!file->m_pFile) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to Flush NULL file pointer inside valid file handle!\n");
        return;
    }
    V_IFileSystem_FS_fflush(self, file->m_pFile);
}

/* 111AB0: CBaseFileSystem_ReadLine */
const char *CBaseFileSystem_ReadLine(CFileSystem *self, char *pOutput, int maxChars, CFileHandle *file)
{
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    if (!file) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to ReadLine NULL file handle!\n");
        return "";
    }
    if (file->m_iCacheEntry != -1) return NULL;
    if (!file->m_pFile) {
        CBaseFileSystem_Warning(self, FILESYSTEM_WARNING, "FS:  Tried to ReadLine NULL file pointer inside valid file handle!\n");
        return "";
    }
    return V_IFileSystem_FS_fgets(self, pOutput, maxChars, file->m_pFile);
}

/* 112F80: CBaseFileSystem_SetWarningFunc */
void CBaseFileSystem_SetWarningFunc(CFileSystem *self, WarningFunc pfnWarning) { self->m_pfnWarning = pfnWarning; }

/* 112F90: CBaseFileSystem_SetWarningLevel */
void CBaseFileSystem_SetWarningLevel(CFileSystem *self, int level) { self->m_WarningLevel = level; }
