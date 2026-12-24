/* xbox_memory_c2.c - the engine's memory on the Xbox.  Quake's zone, hunk and cache are blocks of the C heap here.  Hunk and cache blocks
 * hang in lists, so that a hunk can still be freed down to a mark and the oldest cache blocks can be thrown out. */
#include "xbox_memory_c2.h"
#include "plat_svt.h"

static MemBlock *NewBlock(int size)
{
    MemBlock *block = malloc(size + sizeof(MemBlock));
    if (block) {
        block->prev = block->next = NULL;
        block->size = size;
        block->cache = NULL;
    }
    return block;
}
static int IsList(const MemList *list) { return list >= g_xblocks && list <= &g_xblocks[MEMLIST_ALLOC]; }
/* takes the block out of its list, clears the pointer of its user and frees it */
static void FreeBlock(MemBlock *block, MemList *list)
{
    if (g_bValidateMemory) X_ValidateBlock(block, list);
    X_RemoveBlockFromList(block, list);
    if (block->cache) {
        block->cache->data = NULL;
        block->cache = NULL;
    }
    block->size = 0;
    free(block);
}

/* 0C8650: X_GetListName */
const char *X_GetListName(const MemList *list)
{
    if (list == &g_xblocks[MEMLIST_HIGHHUNK]) return "HighHunk";
    if (list == &g_xblocks[MEMLIST_LOWHUNK]) return "LowHunk";
    if (list == &g_xblocks[MEMLIST_CACHE]) return "Cache";
    return list == &g_xblocks[MEMLIST_ALLOC] ? "Mem_Alloc" : "UNKNOWN";
}

/* 0C8760: X_RemoveBlockFromList */
void X_RemoveBlockFromList(MemBlock *block, MemList *list)
{
    if (!block) Sys_Error("X_RemoveBlockFromList : <block> was NULL!\n");
    if (!IsList(list)) Sys_Error("X_RemoveBlockFromList : <list> was invalid!\n");
    if (!list->head) Sys_Error("X_RemoveBlockFromList : <list> was empty!\n");
    if (g_bValidateMemory) {
        const MemBlock *first = block;
        while (first->prev) first = first->prev;
        if (first != list->head) Sys_Error("X_RemoveBlockFromList : <block> was not in <list>!\n");
    }
    if (block == list->tail) list->tail = list->tail->prev;
    if (block->prev) block->prev->next = block->next;
    else list->head = block->next;
    if (block->next) block->next->prev = block->prev;
    block->prev = NULL;
    block->next = NULL;
}

/* 0C8820: X_ValidateBlock */
void X_ValidateBlock(const MemBlock *block, const MemList *list)
{
    const MemBlock *first = block;
    if (!IsList(list)) Sys_Error("X_ValidateBlock : <list> was invalid!\n");
    while (first->prev) first = first->prev;
    if (first != list->head) Sys_Error("X_ValidateBlock : <block> was not in <list>!\n");
    if (list == &g_xblocks[MEMLIST_CACHE]) {
        if (!block->cache) Sys_Error("X_ValidateBlock : <block> was in cache list but had a NULL <cache>\n");
    } else if (block->cache) Sys_Error("X_ValidateBlock : <block> was NOT in cache list but had a <cache>\n");
    if (block->cache && (const void *)(block + 1) != block->cache->data)
        Sys_Error("X_ValidateBlock : block->data (0x%08x) differs from block->cache->data (0x%08x)\n", block + 1, block->cache->data);
}

/* 0C88C0: X_GetListItemCount */
int X_GetListItemCount(const MemList *list)
{
    const MemBlock *block;
    int count = 0;
    if (!IsList(list)) Sys_Error("X_GetListItemCount : <list> was invalid!\n");
    for (block = list->head; block; block = block->next) count++;
    return count;
}

/* 0C8910: X_GetListByteSize */
int X_GetListByteSize(const MemList *list)
{
    const MemBlock *block;
    int size = 0;
    if (!IsList(list)) Sys_Error("X_GetListByteSize : <list> was invalid!\n");
    for (block = list->head; block; block = block->next) size += block->size;
    return size;
}

/* 0C8960: X_PrintListStats */
void X_PrintListStats(const MemList *list)
{
    int count = X_GetListItemCount(list), size = X_GetListByteSize(list);
    Con_Printf("XBox mem list \"%s\" : %d items, %d kb (+ %d bytes overhead)\n", X_GetListName(list), count, size / 1024, count * (int)sizeof(MemBlock));
}

/* 0C89E0: Cache_MakeRoom - frees the oldest cache blocks until a new one of this size fits */
void Cache_MakeRoom(int size)
{
    MemList *list = &g_xblocks[MEMLIST_CACHE];
    int used = X_GetListByteSize(list), count = X_GetListItemCount(list) + 1;
    while (list->tail && size + used > g_nCacheMinBytes && count > g_nCacheMinItems) {
        Mem_DPrintf(1, "%s(%d): A cache request for %d bytes has caused the following cached item to be freed:\n", size);  /* sic: file and line are missing */
        count--;
        used -= list->head->size;
        FreeBlock(list->head, list);
    }
}

/* 0C8AA0: Cache_Flush */
void Cache_Flush(void)
{
    MemList *list = &g_xblocks[MEMLIST_CACHE];
    while (list->tail) FreeBlock(list->head, list);
}

/* 0C8B10: X_FreeListToMark - frees everything after the first "mark" bytes of the list */
void X_FreeListToMark(MemList *list, int mark)
{
    MemBlock *block = list->head;
    int size = 0;
    while (block && size < mark) {
        size += block->size;
        block = block->next;
    }
    if (mark < size) Sys_Error("X_FreeListToMark : mark %d was not aligned with a mem block (%s)!\n", mark, X_GetListName(list));
    else if (mark > size) Sys_Error("X_FreeListToMark : mark %d was beyond the current allocation (%s)!\n", mark, X_GetListName(list));
    if (!block) return;
    while (block->next) FreeBlock(block->next, list);
    FreeBlock(block, list);
}

/* --- console commands */
/* 0C8C40: X_MemPrintStats_f */
void X_MemPrintStats_f(void)
{
    X_PrintListStats(&g_xblocks[MEMLIST_HIGHHUNK]);
    X_PrintListStats(&g_xblocks[MEMLIST_LOWHUNK]);
    X_PrintListStats(&g_xblocks[MEMLIST_CACHE]);
    X_PrintListStats(&g_xblocks[MEMLIST_ALLOC]);
}

/* 0C8CA0: X_CacheByteSize_f */
void X_CacheByteSize_f(void)
{
    int size;
    if (Cmd_Argc() == 1) {
        Con_Printf("Cache is currently set to expand to hold a minimum of %d bytes.\n", g_nCacheMinBytes);
        return;
    }
    size = atoi(Cmd_Argv(1));
    Con_Printf("Cache minimum byte size has been changed to %d bytes = %d kb (was %d bytes = %d kb)\n", size, size / 1024, g_nCacheMinBytes, g_nCacheMinBytes / 1024);
    g_nCacheMinBytes = size;
}

/* 0C8D40: X_CacheItemCount_f */
void X_CacheItemCount_f(void)
{
    int count;
    if (Cmd_Argc() == 1) {
        Con_Printf("Cache is currently set to expand to hold a minimum of %d items.\n", g_nCacheMinItems);
        return;
    }
    count = atoi(Cmd_Argv(1));
    Con_Printf("Cache minimum item count has been changed to hold %d items (was %d items)\n", count, g_nCacheMinItems);
    g_nCacheMinItems = count;
}

/* 0C8DC0: X_ExpensiveChecks_f */
void X_ExpensiveChecks_f(void)
{
    if (Cmd_Argc() != 2) Con_Printf("Usage: x_expensivechecks <0/1>\n");
    else if (FStrEq(Cmd_Argv(1), "1")) {
        Con_Printf("Expensive memory validation is enabled.\n");
        g_bValidateMemory = TRUE;
    } else {
        Con_Printf("Expensive memory validation is disabled.\n");
        g_bValidateMemory = FALSE;
    }
}

/* 0C8FF0: Cache_Flush_f */
GLOBAL(int, cl_maxclients);                     /* 778A5C */
GLOBAL(int, allow_cheats);                      /* 638198 */
void Cache_Flush_f(void)
{
    if (cl_maxclients > 1 && !allow_cheats) Con_Printf("Server must enable sv_cheats to activate the flush command in multiplayer games.\n");
    else Cache_Flush();
}

/* --- zone, hunk and cache */
/* 0C8E60: Z_Free */
void Z_Free(void *data)
{
    Mem_DPrintf(2, "%s(%d): ZONE free (unknown block size) - now %d zone allocation(s) \n", --g_nZoneAllocs);   /* sic: file and line are missing */
    free(data);
}

/* 0C8F30: Hunk_HighAlloc */
void *Hunk_HighAlloc(int size)
{
    MemBlock *block;
    if (g_bTempHunkUsed) {
        g_bTempHunkUsed = FALSE;
        X_FreeListToMark(&g_xblocks[MEMLIST_HIGHHUNK], g_nTempHunkMark);
    }
    block = NewBlock(size);
    memset(block + 1, 0, size);
    X_AddBlockToListTail(block, &g_xblocks[MEMLIST_HIGHHUNK]);
    return block + 1;
}

/* 0C8FA0: Hunk_TempAlloc - the block lives until the next request */
void *Hunk_TempAlloc(int size)
{
    void *data;
    if (g_bTempHunkUsed) {
        g_bTempHunkUsed = FALSE;
        X_FreeListToMark(&g_xblocks[MEMLIST_HIGHHUNK], g_nTempHunkMark);
    }
    g_nTempHunkMark = X_GetListByteSize(&g_xblocks[MEMLIST_HIGHHUNK]);
    data = Hunk_HighAlloc(size);
    g_bTempHunkUsed = TRUE;
    return data;
}

/* 0C9020: Cache_Free */
void Cache_Free(CacheUser *user)
{
    MemBlock *block;
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    block = (MemBlock *)user->data - 1;
    if (g_bValidateMemory) X_ValidateBlock(block, &g_xblocks[MEMLIST_CACHE]);
    FreeBlock(block, &g_xblocks[MEMLIST_CACHE]);
}

/* 0C9080: Cache_Check - the data, or NULL if it was thrown out */
void *Cache_Check(CacheUser *user)
{
    MemList *list = &g_xblocks[MEMLIST_CACHE];
    MemBlock *block = (MemBlock *)user->data - 1;
    if (!user->data) {
        Mem_DPrintf(1, "%s(%d): Cache miss\n");           /* sic: file and line are missing */
        return NULL;
    }
    if (g_bValidateMemory) {
        if ((unsigned)user->data != sizeof(MemBlock)) X_ValidateBlock(block, list);
        else Con_Printf("%s(%d): Couldn't find a matching cache block entry for 0x%08x\n", user->data);
    }
    PLAT_SVT_LOCK();                 /* server thread: the screen moves blocks too (docs/server_thread.md) */
    if (g_bCacheLRU && block != list->tail) {
        if (block->prev) block->prev->next = block->next;
        else list->head = block->next;
        block->next->prev = block->prev;
        list->tail->next = block;
        block->prev = list->tail;
        block->next = NULL;
        list->tail = block;
    }
    PLAT_SVT_UNLOCK();
    return user->data;
}

/* 0C9130: Cache_Alloc */
void *Cache_Alloc(CacheUser *user, int size)
{
    MemBlock *block;
    PLAT_SVT_GATE();                 /* server thread: never at the same time as the screen (docs/server_thread.md) */
    Cache_MakeRoom(size);
    block = NewBlock(size);
    X_AddBlockToListTail(block, &g_xblocks[MEMLIST_CACHE]);
    block->cache = user;
    return user->data = block + 1;
}

/* 0C9170: Mem_ZeroMalloc */
void *Mem_ZeroMalloc(int size)
{
    return memset(malloc(size), 0, size);
}

/* 0C91A0: Mem_Calloc */
void *Mem_Calloc(int count, int size)
{
    return memset(malloc(count * size), 0, count * size);
}

