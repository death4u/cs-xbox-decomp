#ifndef XBOX_MEMORY_C2_H
#define XBOX_MEMORY_C2_H
/* xbox_memory_c2.h - the engine's allocators on the Xbox: "hunk" and cache blocks are single blocks of the C heap, chained in lists */
#include "../ui/xboxui_client_c2.h"
typedef struct { void *data; } CacheUser;
typedef struct MemBlock_s {
    int size;                                   /* without this header */
    CacheUser *cache;                           /* who points at the block; only in the cache list */
    struct MemBlock_s *next, *prev;
} MemBlock;
typedef struct { MemBlock *head, *tail; } MemList;
enum { MEMLIST_HIGHHUNK, MEMLIST_LOWHUNK, MEMLIST_CACHE, MEMLIST_ALLOC };
GLOBAL(MemList, g_xblocks[4]);                  /* 55231C */
GLOBAL(int, g_nZoneAllocs);                     /* 552318 */
GLOBAL(int, g_bValidateMemory);                 /* 552310: console command x_expensivechecks */
GLOBAL(int, g_nCacheMinBytes);                  /* 37A7F8: the cache may grow to this size ... */
GLOBAL(int, g_nCacheMinItems);                  /* 37A7FC: ... or this number of blocks */
GLOBAL(int, g_bCacheLRU);                       /* 37A800: a block that was used moves to the end of the list */
GLOBAL(int, g_nTempHunkMark);                   /* 5DF764: size of the high hunk below the temporary block */
GLOBAL(int, g_bTempHunkUsed);                   /* 5DF760 */

const char *X_GetListName(const MemList *list);
void X_AddBlockToListTail(MemBlock *block, MemList *list);
void X_RemoveBlockFromList(MemBlock *block, MemList *list);
void X_ValidateBlock(const MemBlock *block, const MemList *list);
int X_GetListItemCount(const MemList *list);
int X_GetListByteSize(const MemList *list);
void X_PrintListStats(const MemList *list);
void X_FreeListToMark(MemList *list, int mark);
void Cache_MakeRoom(int size);
void Cache_Flush(void);
void Cache_Free(CacheUser *user);
void *Cache_Check(CacheUser *user);
void *Cache_Alloc(CacheUser *user, int size);
void *Hunk_HighAlloc(int size);
void *Hunk_TempAlloc(int size);
void Z_Free(void *data);
void *Mem_ZeroMalloc(int size);
void *Mem_Calloc(int count, int size);
char *UI_CopyString(const char *text);
void Mem_DPrintf(int level, const char *format, ...);
void Sys_Error(const char *format, ...);
void Con_Printf(const char *format, ...);
#endif
