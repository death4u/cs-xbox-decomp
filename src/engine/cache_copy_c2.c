/* cache_copy_c2.c - "CacheTree": the maps, menus and sounds of the current language are copied from the disc to the cache partition Z: by a
 * thread in the background (CacheTree-English.SXWad, or a folder of that name).  Z:\CacheTree-English.txt, with the time of the archive,
 * says that everything is there. */
#include "../ui/ingame_c2.h"
typedef struct {
    byte done, started;
    void *thread;
    UIStopwatch time;
} CacheCopy;
_Static_assert(__builtin_offsetof(CacheCopy, time) == 8, "CacheCopy");
GLOBAL(byte, g_bCacheReady552D68);              /* 552D68 */
#define g_CacheCopy (*(CacheCopy *)&g_bCacheReady552D68)
/* the archive reader (src/xfile/sxwad_w9.c); names: those of this program's std::vector<std::string> */
typedef struct {
    CStringVector names;
    char m_x10[0x110];
    void *file;                                 /* 120 */
    char m_x124[0x114];
    unsigned fileSize;                          /* 238: of the open entry */
    char m_x23C[8];
    byte isOpen;                                /* 244 */
    char m_x245[0x2AC - 0x245];
    void (*fatal)(void *context, const char *path);
    void *fatalContext;
} CLangArchive;
_Static_assert(__builtin_offsetof(CLangArchive, fileSize) == 0x238 && __builtin_offsetof(CLangArchive, fatal) == 0x2AC, "CLangArchive");
CLangArchive **SXWad_New(CLangArchive **self);
void SXWad_Open(CLangArchive *self, const char *path);
void CLangArchive_Destruct(CLangArchive *self);
byte CLangArchive_OpenFile(CLangArchive *self, const char *name);
int CLangArchive_Read(CLangArchive *self, void *output, int size);
void CLangFile_Close(CLangArchive **self);
/* std::string; std::map<int, std::string> */
typedef struct { byte map[0x20]; } LanguageMap;
GLOBAL(LanguageMap, g_LangNames);               /* 553850 */
CString *LanguageMap_Get(LanguageMap *self, const int *language);
CString *MStr_ConcatCS(CString *result, const char *a, const CString *b);
CString *MStr_ConcatSC(CString *result, const CString *a, const char *b);
/* XAPI */
typedef struct { unsigned low, high; } FileTime;
typedef struct { unsigned attributes; FileTime created, accessed, written; unsigned sizeHigh, sizeLow; } FileAttributes;
typedef struct { FileAttributes file; unsigned reserved[2]; char name[260]; char alternateName[16]; } FindData;    /* WIN32_FIND_DATA */
enum { FILE_ATTRIBUTE_DIRECTORY_ = 0x10, GENERIC_WRITE_ = 0x40000000, CREATE_ALWAYS_ = 2, OPEN_ALWAYS_ = 4, FILE_FLAGS_SEQUENTIAL = 0x8000080 };
void *CreateFileA(const char *name, unsigned access, int share, void *security, int creation, int flags, void *template);
int WriteFile_xb(void *file, const void *data, int size, int *written, void *overlapped);
int CloseHandle_xb(void *handle);
int SetFilePointerEx(void *file, long long distance, long long *position, int method);
int SetEndOfFile_xb(void *file);
int SetFileTime(void *file, const FileTime *created, const FileTime *accessed, const FileTime *written);
int CompareFileTime(const FileTime *a, const FileTime *b);
int CreateDirectoryA(const char *path, void *security);
int GetFileAttributes_xb(const char *name);
void *FindFirstFile_xb(const char *wildcard, FindData *data);
int FindNextFile_xb(void *find, FindData *data);
void Sleep_xb(int milliseconds);
int GetExitCodeThread(void *thread, int *code);
void ExitThread(int code);
typedef unsigned (*ThreadFunction)(void *parameter);
void *CreateThread_xb(void *security, int stackSize, ThreadFunction start, void *parameter, int flags, unsigned *threadId);
void XQueryDriveD(void);
unsigned char CopyDirectory(const char *from, const char *to, int subdirectories, int overwrite);
GLOBAL(const char *, g_bRebootToDash5522E8);    /* 5522E8: the main thread shows the "dirty disc" screen */
#define g_pszDirtyDisc g_bRebootToDash5522E8
void *memmove(void *to, const void *from, unsigned size);

/* "D:\CacheTree-" + "English" + ".SXWad" */
static void CacheTree_ConstructName(CString *name, const char *before, const char *after)
{
    int language = GetLanguage_xb();
    CString s;
    MStr_ConcatCS(&s, before, LanguageMap_Get(&g_LangNames, &language));
    MStr_ConcatSC(name, &s, after);
    CString_Free(&s);
}
static void CacheTree_SetName(CString *name, const char *before, const char *after)
{
    int language = GetLanguage_xb();
    CString s, whole;
    MStr_ConcatCS(&s, before, LanguageMap_Get(&g_LangNames, &language));
    MStr_AssignSub(name, MStr_ConcatSC(&whole, &s, after), 0, ~0u);
    CString_Free(&whole);
    CString_Free(&s);
}

/* 0C5E70: CacheCopy_CheckDone */
void CacheCopy_CheckDone(void)
{
    int code = 0;
    if (g_CacheCopy.done || !g_CacheCopy.started || !g_CacheCopy.thread) return;
    GetExitCodeThread(g_CacheCopy.thread, &code);
    if (code == 1) {
        g_CacheCopy.done = TRUE;
        CStopwatch_GetSeconds(&g_CacheCopy.time);       /* the original once printed it */
    }
}

/* 0C5EC0: CreatePath - all folders above a file */
void CreatePath(const char *path)
{
    char folder[260];
    unsigned i, length;
    strcpy_(folder, path);
    length = strlen_(folder);
    for (i = 0; i < length; i++)
        if (folder[i] == '\\') {
            folder[i] = 0;
            CreateDirectoryA(folder, NULL);
            folder[i] = '\\';
        }
}

/* 0C5F40: CacheCopy_Fatal - the disc cannot be read (or the cache not written): leaves the rest to the main thread */
void CacheCopy_Fatal(void *context, const char *path)
{
    g_pszDirtyDisc = "Cache";
    for (;;) Sleep_xb(1000);
}

/* 0C5F60: CacheCopy_ExtractArchive - false: there is no such archive */
byte CacheCopy_ExtractArchive(const char *archiveName)
{
    enum { BUFFER_SIZE = 0x10000 };
    CLangArchive *archive;
    CString doneName;
    char *buffer, path[260];
    void *file;
    unsigned i, count;
    SXWad_New(&archive);
    archive->fatal = CacheCopy_Fatal;
    archive->fatalContext = NULL;
    SXWad_Open(archive, archiveName);
    if (archive->file == INVALID_HANDLE_VALUE_) {
        CLangArchive_Destruct(archive);
        free(archive);
        return FALSE;
    }
    XQueryDriveD();
    buffer = malloc(BUFFER_SIZE);
    count = archive->names.begin ? archive->names.end - archive->names.begin : 0;
    for (i = 0; i < count; i++) {
        const char *name = archive->names.begin && i < archive->names.end - archive->names.begin ? CString_Text(&archive->names.begin[i]) : "";
        unsigned size, done, kept = 0;
        CLangArchive_OpenFile(archive, name);
        if (!archive->isOpen) continue;
        sprintf(path, "Z:\\%s", name);
        CreatePath(path);
        file = CreateFileA(path, GENERIC_WRITE_, 0, NULL, CREATE_ALWAYS_, FILE_FLAGS_SEQUENTIAL, NULL);
        if (file == INVALID_HANDLE_VALUE_) CacheCopy_Fatal(NULL, NULL);
        /* the final size first */
        size = archive->fileSize;
        SetFilePointerEx(file, size, NULL, 0);
        if (!SetEndOfFile_xb(file)) {
            CloseHandle_xb(file);
            CacheCopy_Fatal(NULL, NULL);
        }
        SetFilePointerEx(file, 0, NULL, 0);
        for (done = 0; done < size; ) {
            int written = 0;
            unsigned bytes = CLangArchive_Read(archive, buffer + kept, BUFFER_SIZE - kept) + kept;
            if (!bytes) {
                CloseHandle_xb(file);
                CacheCopy_Fatal(NULL, NULL);
            }
            kept = 0;
            if (!WriteFile_xb(file, buffer, bytes, &written, NULL)) {
                CloseHandle_xb(file);
                CacheCopy_Fatal(NULL, NULL);
            }
            if (bytes > (unsigned)written) {
                kept = bytes - written;
                memmove(buffer, buffer + written, kept);
            }
            done += written;
        }
        CloseHandle_xb(file);
        CLangFile_Close(&archive);
    }
    CacheTree_ConstructName(&doneName, "Z:\\CacheTree-", ".txt");
    file = CreateFileA(CString_Text(&doneName), GENERIC_WRITE_, 0, NULL, OPEN_ALWAYS_, FILE_FLAGS_SEQUENTIAL, NULL);
    if (file != INVALID_HANDLE_VALUE_) {
        FileAttributes attributes;
        GetFileAttributesExA(archiveName, 0, &attributes);
        SetFileTime(file, NULL, NULL, &attributes.written);
        CloseHandle_xb(file);
    }
    CString_Free(&doneName);
    if (buffer) free(buffer);
    CLangArchive_Destruct(archive);
    free(archive);
    return TRUE;
}

/* 0C6310: CacheCopy_Thread */
unsigned CacheCopy_Thread(void *parameter)
{
    CString archive, folder;
    CacheTree_ConstructName(&archive, "D:\\CacheTree-", ".SXWad");
    if (!CacheCopy_ExtractArchive(CString_Text(&archive))) {
        CacheTree_ConstructName(&folder, "D:\\CacheTree-", "\\");
        CopyDirectory(CString_Text(&folder), "Z:\\", TRUE, TRUE);
        CString_Free(&folder);
    }
    ExitThread(1);                              /* does not return */
    return 1;
}

/* 0C6490: CacheCopy_Start */
byte CacheCopy_Start(CacheCopy *self)
{
    self->time.elapsed = 0;
    QueryPerformanceCounter(&self->time.start);
    self->time.running = TRUE;
    self->thread = CreateThread_xb(NULL, 0, CacheCopy_Thread, &g_CacheCopy, 0, NULL);
    if (!self->thread) return FALSE;
    self->started = TRUE;
    return TRUE;
}

/* 0C64F0: CacheCopy_IsFolderOutdated - a file of "from" is missing in "to" or differs in time or size; both end with a backslash */
byte CacheCopy_IsFolderOutdated(CacheCopy *self, const char *from, const char *to)
{
    char source[1024], copy[1024];
    FindData found;
    FileAttributes attributes;
    byte outdated = FALSE;
    void *find;
    sprintf(source, "%s*.*", from);
    find = FindFirstFile_xb(source, &found);
    if (find == INVALID_HANDLE_VALUE_) return FALSE;
    do {
        sprintf(source, "%s%s", from, found.name);
        sprintf(copy, "%s%s", to, found.name);
        if (found.file.attributes & FILE_ATTRIBUTE_DIRECTORY_) {
            strcpy_(source + strlen_(source), "\\");
            strcpy_(copy + strlen_(copy), "\\");
            outdated = CacheCopy_IsFolderOutdated(self, source, copy);
        } else outdated = !GetFileAttributesExA(copy, 0, &attributes) || !CompareFileTime(&attributes.created, &found.file.created)
            || attributes.sizeLow != found.file.sizeLow || attributes.sizeHigh != found.file.sizeHigh;
    } while (!outdated && FindNextFile_xb(find, &found));
    CloseHandle_xb(find);
    return outdated;
}

/* 0C6670: CacheCopy_IsNeeded */
byte CacheCopy_IsNeeded(CacheCopy *self)
{
    enum { TWO_SECONDS_TWICE = 40000000 };      /* the cache partition stores times with a resolution of two seconds */
    CString path, archive, done;
    FileAttributes archiveAttributes, doneAttributes;
    unsigned long long archiveTime, doneTime;
    byte needed;
    CString_Init(&path);
    CacheTree_SetName(&path, "D:\\CacheTree-", ".SXWad");
    if (GetFileAttributes_xb(CString_Text(&path)) == -1) {
        CacheTree_SetName(&path, "D:\\CacheTree-", "\\");
        needed = CacheCopy_IsFolderOutdated(self, CString_Text(&path), "Z:\\");
        CString_Free(&path);
        return needed;
    }
    CacheTree_SetName(&path, "Z:\\CacheTree-", ".txt");
    if (GetFileAttributes_xb(CString_Text(&path)) == -1) {
        CString_Free(&path);
        return TRUE;
    }
    CacheTree_ConstructName(&archive, "D:\\CacheTree-", ".SXWad");
    GetFileAttributesExA(CString_Text(&archive), 0, &archiveAttributes);
    CacheTree_ConstructName(&done, "Z:\\CacheTree-", ".txt");
    GetFileAttributesExA(CString_Text(&done), 0, &doneAttributes);
    archiveTime = (unsigned long long)archiveAttributes.written.high << 32 | archiveAttributes.written.low;
    doneTime = (unsigned long long)doneAttributes.written.high << 32 | doneAttributes.written.low;
    needed = archiveTime - doneTime > TWO_SECONDS_TWICE && doneTime - archiveTime > TWO_SECONDS_TWICE;
    CString_Free(&done);
    CString_Free(&archive);
    CString_Free(&path);
    return needed;
}

byte DirtyDisc_ShowScreen(void);   /* 108470: never returns (the original tail-calls it) */

/* 0AD870: RunEngine_CacheIdle - true once the map cache copy is done; meanwhile checks on it (and shows the dirty
 * disc screen, which never returns, when the disc failed) (agent p4) */
byte RunEngine_CacheIdle(void)
{
    if (g_CacheCopy.done) return 1;
    CacheCopy_CheckDone();
    if (g_pszDirtyDisc) return DirtyDisc_ShowScreen();
    return 0;
}
