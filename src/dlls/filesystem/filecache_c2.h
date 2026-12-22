/* filecache_c2.h - the preload cache of the file system: files read ahead by a thread and kept in memory */
#ifndef FILECACHE_C2_H
#define FILECACHE_C2_H
#include "filesystem_c2.h"

typedef struct {
    CUtlSymbol m_Name;       /* path below the game directory */
    byte *m_pData, *m_pRead; /* contents and read position */
    int m_nLength, m_nFileTime;
    int m_nUseCount;
} CCacheEntry;
typedef struct { int m_Left, m_Right, m_Parent, m_Tag; CCacheEntry m_Data; } CacheNode;
typedef byte (*CacheLessFunc)(const CCacheEntry *a, const CCacheEntry *b);
typedef struct { CacheLessFunc m_LessFunc; CacheNode *m_pElements; int m_nAllocated, m_nGrowSize, m_Root, m_NumElements, m_FirstFree, m_TotalElements; } CacheTree;

/* CUtlLinkedList<int>; a node that points to itself is not in the list */
typedef struct { int m_Element, m_Previous, m_Next; } ListNode;
typedef struct { ListNode *m_pMemory; int m_nAllocated, m_nGrowSize, m_Head, m_Tail, m_FirstFree, m_ElementCount, m_TotalElements; ListNode *m_pElements; } CUtlLinkedList;
_Static_assert(sizeof(CacheNode) == 0x28 && sizeof(CUtlLinkedList) == 0x24, "cache layout");

int CUtlLinkedList_AllocInternal(CUtlLinkedList *self, byte multilist);
void CUtlLinkedList_Unlink(CUtlLinkedList *self, int elem);
int CUtlLinkedList_AddToHead(CUtlLinkedList *self, const int *src);
void CUtlLinkedList_RemoveAll(CUtlLinkedList *self);
void CUtlLinkedList_Destruct(CUtlLinkedList *self);
CacheNode *CacheTree_Links(CacheTree *self, int i);
int CacheTree_InsertNode(CacheTree *self, const CCacheEntry *entry);
int CacheTree_Find(CacheTree *self, const CCacheEntry *entry);
void CacheTree_RemoveAt(CacheTree *self, int elem);
void CacheTree_RemoveAll(CacheTree *self);
void CacheTree_Purge(CacheTree *self);
#endif
