/* filecache_c2.c - the preload cache of the file system (decompiled from default.xbe).  The Xbox build has only the shell of it: the names of
 * the preload list are entered, but the loader thread returns at once and nothing is ever read into the cache */
#include "filecache_c2.h"
#if defined(DECOMP_TEST)
#define WINAPI __attribute__((stdcall))
#else
#define WINAPI
#endif
typedef struct { int data[7]; } critsect_t;
GLOBAL(critsect_t, g_CacheThreadLock);           /* 527830 */
GLOBAL(critsect_t, g_CacheEntriesLock);          /* 52784C */
GLOBAL(critsect_t, g_CacheQueueLock);            /* 527868 */
GLOBAL(void *, g_hCacheWakeEvent);               /* 527884 */
GLOBAL(void *, g_pCacheLogFile);                 /* 552960: FILE * */
GLOBAL(CUtlSymbolTable, g_CacheSymbols);         /* 562118 */
GLOBAL(void *, vtbl_CFileCache[]);               /* 345BB0 */
GLOBAL(void *, vtbl_IBaseInterface[]);           /* 339828 */
/* the kernel and the Win32 layer of the XDK */
#ifdef DECOMP_TEST
/* the test image calls through the kernel import slots (the tests put stubs there) */
GLOBAL(void, (WINAPI *c2imp_EnterCriticalSection)(critsect_t *cs));        /* 3210C0 */
GLOBAL(void, (WINAPI *c2imp_LeaveCriticalSection)(critsect_t *cs));        /* 3210C4 */
GLOBAL(void, (WINAPI *c2imp_InitializeCriticalSection)(critsect_t *cs));   /* 3210C8 */
#define EnterCriticalSection(cs) c2imp_EnterCriticalSection(cs)
#define LeaveCriticalSection(cs) c2imp_LeaveCriticalSection(cs)
#define InitializeCriticalSection(cs) c2imp_InitializeCriticalSection(cs)
#else
/* the Vita: the platform's native critical sections (src/platform/vita/xapi_sys.c) */
void EnterCriticalSection(void *cs);
void LeaveCriticalSection(void *cs);
void InitializeCriticalSection(void *cs);
#endif
void *CreateEvent_xb(void *security, int manualReset, int initialState, const char *name);
int SetEvent_xb(void *event);
int CloseHandle_xb(void *handle);
void *CreateThread_xb(void *security, unsigned stackSize, int (WINAPI *start)(void *), void *parameter, unsigned flags, unsigned *threadId);
int WINAPI FileCacheThread(void *parameter);
int fprintf(void *file, const char *format, ...);
int fclose(void *file);
char *strchr(const char *string, int c);

/* the slots of the class' own interface */
static inline void V_CFileCache_LoadFile(CFileCache *self, const char *name) { ((void (THISCALL *)(void *, const char *))self->vtbl[1])(self, name); }
static inline void V_CFileCache_Pause(CFileCache *self) { ((void (THISCALL *)(void *))self->vtbl[5])(self); }
static inline void V_CFileCache_Resume(CFileCache *self) { ((void (THISCALL *)(void *))self->vtbl[6])(self); }
static inline byte V_CFileCache_IsLoaded(CFileCache *self, const char *name, byte relative) { return ((byte (THISCALL *)(void *, const char *, int))self->vtbl[8])(self, name, relative); }

/* 114440: CFileCache_Construct */
CFileCache *CFileCache_Construct(CFileCache *self)
{
    self->vtbl = vtbl_CFileCache;
    self->m_LoadQueue.m_pMemory = NULL;
    self->m_LoadQueue.m_nAllocated = 512;
    self->m_LoadQueue.m_nGrowSize = 0;
    self->m_LoadQueue.m_pMemory = malloc(512 * sizeof(ListNode));
    self->m_LoadQueue.m_Head = self->m_LoadQueue.m_Tail = self->m_LoadQueue.m_FirstFree = -1;
    self->m_LoadQueue.m_TotalElements = self->m_LoadQueue.m_ElementCount = 0;
    self->m_LoadQueue.m_pElements = self->m_LoadQueue.m_pMemory;
    self->m_Entries.m_LessFunc = (CacheLessFunc)CPackFileEntry_Less;
    self->m_Entries.m_pElements = NULL;
    self->m_Entries.m_nAllocated = 512;
    self->m_Entries.m_nGrowSize = 0;
    self->m_Entries.m_pElements = malloc(512 * sizeof(CacheNode));
    self->m_Entries.m_Root = self->m_Entries.m_FirstFree = -1;
    self->m_Entries.m_NumElements = self->m_Entries.m_TotalElements = 0;
    self->m_bUnused58 = FALSE;
    self->m_bEnabled = TRUE;
    self->m_nTotalSize = 0;
    self->m_pFileSystem = NULL;
    InitializeCriticalSection(&g_CacheQueueLock);
    InitializeCriticalSection(&g_CacheEntriesLock);
    InitializeCriticalSection(&g_CacheThreadLock);
    g_hCacheWakeEvent = CreateEvent_xb(NULL, FALSE, FALSE, NULL);

    char *directory = strcpy(self->m_szBaseDirectory, "e:/xbox_cz");
    strcpy(directory + strlen(directory), "\\");
    self->m_nBaseLength = strlen(directory);
    self->m_bRunThread = TRUE;
    self->m_hThread = CreateThread_xb(NULL, 0, FileCacheThread, NULL, 0, &self->m_ThreadId);
    self->m_bPaused = FALSE;
    self->m_bLogMisses = FALSE;
    return self;
}

/* 1145C0: CFileCache_Destruct */
void CFileCache_Destruct(CFileCache *self)
{
    self->vtbl = vtbl_CFileCache;
    self->m_bRunThread = FALSE;
    EnterCriticalSection(&g_CacheThreadLock);        /* wait for the thread */
    LeaveCriticalSection(&g_CacheThreadLock);
    CloseHandle_xb(g_hCacheWakeEvent);
    if (g_pCacheLogFile) fclose(g_pCacheLogFile);
    CacheTree_Purge(&self->m_Entries);
    CUtlLinkedList_Destruct(&self->m_LoadQueue);
    self->vtbl = vtbl_IBaseInterface;
}

/* 114590: CFileCache_DeletingDestructor */
CFileCache *CFileCache_DeletingDestructor(CFileCache *self, int flags)
{
    CFileCache_Destruct(self);
    if ((flags & 1) && self) free(self);
    return self;
}

/* the entry of a file, or -1 */
static int Lookup(CFileCache *self, const char *name)
{
    CCacheEntry key;
    CUtlSymbol symbol;
    CCacheEntry_Construct(&key);
    key.m_Name = *CUtlSymbolTable_AddString(&g_CacheSymbols, &symbol, name);
    return CacheTree_Find(&self->m_Entries, &key);
}
static int IsEntry(CFileCache *self, int entry) { return CacheTree_Links(&self->m_Entries, entry)->m_Left != entry; }

/* 114680: CFileCache_FindEntry: the loaded file with this full path (-1: not in the cache) */
int CFileCache_FindEntry(CFileCache *self, const char *fullPath)
{
    const char *name = fullPath + self->m_nBaseLength;
    EnterCriticalSection(&g_CacheEntriesLock);
    int entry = Lookup(self, name);
    if (IsEntry(self, entry)) {
        if (self->m_Entries.m_pElements[entry].m_Data.m_pData) {
            LeaveCriticalSection(&g_CacheEntriesLock);
            return entry;
        }
        if (self->m_bLogMisses) fprintf(g_pCacheLogFile, "Cache miss on file %s (in preload list)\n", name);
    } else if (self->m_bLogMisses) {
        fprintf(g_pCacheLogFile, "Cache miss on file %s (not in preload list)\n", name);
    }
    LeaveCriticalSection(&g_CacheEntriesLock);
    return -1;
}

/* 1147E0: CFileCache_Seek */
void CFileCache_Seek(CFileCache *self, int entry, int pos, int whence)
{
    CCacheEntry *file = &self->m_Entries.m_pElements[entry].m_Data;
    switch (whence) {
    case 0: file->m_pRead = file->m_pData + pos; break;
    case 1: file->m_pRead += pos; break;
    case 2: file->m_pRead = file->m_pData + file->m_nLength - pos; break;      /* sic: the other direction than fseek */
    }
}

/* 114820: CFileCache_Read */
int CFileCache_Read(CFileCache *self, int entry, void *output, int size)
{
    CCacheEntry *file = &self->m_Entries.m_pElements[entry].m_Data;
    int left = file->m_nLength - (int)file->m_pData + (int)file->m_pRead;      /* sic: should be length - position */
    if (size > left) size = left;
    if (size < 1) return 0;
    file->m_nUseCount++;
    memcpy(output, file->m_pRead, size);
    file->m_pRead += size;
    return size;
}

/* 1148A0: CFileCache_LoadFile: enter a file and queue it for the thread */
void CFileCache_LoadFile(CFileCache *self, const char *name)
{
    if (!self->m_bEnabled || !V_IFileSystem_IsFileCacheEnabled(self->m_pFileSystem)) return;
    EnterCriticalSection(&g_CacheEntriesLock);
    EnterCriticalSection(&g_CacheQueueLock);
    CCacheEntry key;
    CUtlSymbol symbol;
    CCacheEntry_Construct(&key);
    key.m_Name = *CUtlSymbolTable_AddString(&g_CacheSymbols, &symbol, name);
    int entry = CacheTree_InsertNode(&self->m_Entries, &key);
    CCacheEntry *file = &self->m_Entries.m_pElements[entry].m_Data;
    if (file) {
        file->m_Name = key.m_Name;
        file->m_pData = NULL;
        file->m_pRead = key.m_pRead;       /* sic: the read position, length and time of the key are not set */
        file->m_nLength = key.m_nLength;
        file->m_nFileTime = key.m_nFileTime;
        file->m_nUseCount = 0;
    }
    CUtlLinkedList_AddToHead(&self->m_LoadQueue, &entry);
    LeaveCriticalSection(&g_CacheQueueLock);
    LeaveCriticalSection(&g_CacheEntriesLock);
}

/* 1149B0: CFileCache_LoadPreloadList: a text file with one file name per line */
void CFileCache_LoadPreloadList(CFileCache *self, const char *listName)
{
    self->m_pFileSystem = g_pBaseFileSystem;
    if (!self->m_bEnabled || !V_IFileSystem_IsFileCacheEnabled(self->m_pFileSystem)) return;
    void *file = V_IFileSystem_FS_fopen(self->m_pFileSystem, listName, "rt");
    if (!file) return;
    while (!V_IFileSystem_FS_feof(self->m_pFileSystem, file)) {
        char line[512];
        V_IFileSystem_FS_fgets(self->m_pFileSystem, line, sizeof(line), file);
        char *comma = strchr(line, ',');
        if (comma) *comma = '\0';
        if (line[0]) V_CFileCache_LoadFile(self, line);
    }
    int count = self->m_LoadQueue.m_ElementCount;
    if (self->m_bLogMisses && count > 512) fprintf(g_pCacheLogFile, "Performance Warning: Too many files in preload list: %d (expected max %d)\n", count, 512);
    V_IFileSystem_FS_fclose(self->m_pFileSystem, file);
    SetEvent_xb(g_hCacheWakeEvent);
}

/* 114AD0: CFileCache_RemoveUsed: throw out what has been read */
void CFileCache_RemoveUsed(CFileCache *self)
{
    EnterCriticalSection(&g_CacheEntriesLock);
    for (int i = 0; (unsigned)i < (unsigned)self->m_Entries.m_TotalElements; i++) {
        if (!IsEntry(self, i)) continue;
        CCacheEntry *file = &self->m_Entries.m_pElements[i].m_Data;
        if (!file->m_nUseCount) continue;
        self->m_nTotalSize -= file->m_nLength;
        CacheTree_RemoveAt(&self->m_Entries, i);
    }
    LeaveCriticalSection(&g_CacheEntriesLock);
}

/* 114B40: CFileCache_RemoveAll */
void CFileCache_RemoveAll(CFileCache *self)
{
    EnterCriticalSection(&g_CacheThreadLock);
    EnterCriticalSection(&g_CacheQueueLock);
    CUtlLinkedList_RemoveAll(&self->m_LoadQueue);
    LeaveCriticalSection(&g_CacheQueueLock);
    EnterCriticalSection(&g_CacheEntriesLock);
    CacheTree_RemoveAll(&self->m_Entries);
    LeaveCriticalSection(&g_CacheEntriesLock);
    LeaveCriticalSection(&g_CacheThreadLock);
}

/* 114BD0: CFileCache_Pause */
void CFileCache_Pause(CFileCache *self) { self->m_bPaused = TRUE; }

/* 114BE0: CFileCache_Resume */
void CFileCache_Resume(CFileCache *self)
{
    self->m_bPaused = FALSE;
    SetEvent_xb(g_hCacheWakeEvent);
}

/* 114BF0: CFileCache_Enable */
void CFileCache_Enable(CFileCache *self, byte enable)
{
    if (enable == self->m_bEnabled) return;
    self->m_bEnabled = enable;
    if (enable) V_CFileCache_Resume(self);
    else V_CFileCache_Pause(self);
}

/* 114C10: CFileCache_IsLoaded */
byte CFileCache_IsLoaded(CFileCache *self, const char *name, byte relative)
{
    if (relative) {
        char path[260];
        V_IFileSystem_GetLocalPath(self->m_pFileSystem, name, path, sizeof(path));
        return V_CFileCache_IsLoaded(self, path, FALSE);
    }
    if (name[1] == ':' || name[0] == '\\') name += self->m_nBaseLength;
    int entry = Lookup(self, name);
    return IsEntry(self, entry) && self->m_Entries.m_pElements[entry].m_Data.m_pData;
}

/* 114D30: CFileCache_ReleaseFile: count the file as unread, so that it stays in the cache */
void CFileCache_ReleaseFile(CFileCache *self, CFileHandle *file)
{
    if (file && file->m_iCacheEntry != -1) self->m_Entries.m_pElements[file->m_iCacheEntry].m_Data.m_nUseCount = 0;
}

/* 114420: CAutoLock_Destruct: the end of a scope that holds a critical section */
void CAutoLock_Destruct(critsect_t **self) { LeaveCriticalSection(*self); }
