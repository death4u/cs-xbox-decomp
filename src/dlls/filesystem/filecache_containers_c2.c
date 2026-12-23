/* filecache_containers_c2.c - CUtlLinkedList and the CUtlRBTree instance of the preload cache (decompiled from default.xbe) */
#include "filecache_c2.h"
GLOBAL(CacheNode, s_CacheSentinel);              /* 5BDA24 */
GLOBAL(int, s_CacheSentinelReady);               /* 5C9634 */

/* 115AC0: CCacheEntry_Construct */
void CCacheEntry_Construct(CCacheEntry *self)
{
    if (!self) return;
    self->m_Name = UTL_INVAL_SYMBOL;
    self->m_pData = NULL;
    self->m_nUseCount = 0;
}

/* 114D60: CCacheEntry_Destruct */
void CCacheEntry_Destruct(CCacheEntry *self) { if (self->m_pData) free(self->m_pData); }

/* the tree of the files in the cache */
/* 115610: CacheTree_Links */
/* 115860: CacheTree_NewNode */
/* 115660: CacheTree_RotateLeft */
/* 115720: CacheTree_RotateRight */
/* 115920: CacheTree_InsertRebalance */
/* 1157F0: CacheTree_InsertAt */
/* 115480: CacheTree_InsertNode */
/* 114EA0: CacheTree_Find */
/* 1151B0: CacheTree_RemoveRebalance */
/* 114F10: CacheTree_RemoveAt */
/* 115140: CacheTree_RemoveAll */
#define RB_TREE CacheTree
#define RB_NODE CacheNode
#define RB_INDEX int
#define RB_LINK int
#define RB_INVALID (-1)
#define RB_ELEM CCacheEntry
#define RB_FN(name) CacheTree_##name
#define RB_SENTINEL s_CacheSentinel
#define RB_SENTINEL_READY s_CacheSentinelReady
#define RB_CONSTRUCT(elem) CCacheEntry_Construct(elem)
#define RB_DESTRUCT(elem) CCacheEntry_Destruct(elem)
#include "utlrbtree_c2.h"

/* 114E70: CacheTree_Purge */
void CacheTree_Purge(CacheTree *self) { CUtlMemory_Purge((CUtlVector *)&self->m_pElements); }

/* 1154F0: CUtlLinkedList_AllocInternal: a node that is in no list yet */
int CUtlLinkedList_AllocInternal(CUtlLinkedList *self, byte multilist)
{
    int elem = self->m_FirstFree;
    if (elem == -1) {
        if (self->m_TotalElements == self->m_nAllocated) {
            int grow = self->m_nGrowSize;
            if (!grow) grow = self->m_nAllocated ? self->m_nAllocated : 1;
            self->m_nAllocated += grow;
            unsigned size = self->m_nAllocated * sizeof(ListNode);
            self->m_pMemory = self->m_pMemory ? realloc(self->m_pMemory, size) : malloc(size);
        }
        elem = self->m_TotalElements++;
    } else {
        self->m_FirstFree = self->m_pMemory[elem].m_Next;
    }
    self->m_pMemory[elem].m_Previous = self->m_pMemory[elem].m_Next = multilist ? -1 : elem;
    self->m_pElements = self->m_pMemory;
    return elem;
}

/* 1155A0: CUtlLinkedList_Unlink */
void CUtlLinkedList_Unlink(CUtlLinkedList *self, int elem)
{
    if (elem >= self->m_TotalElements || elem < 0) return;
    ListNode *nodes = self->m_pMemory, *node = &nodes[elem];
    if (node->m_Previous == elem) return;
    if (node->m_Previous != -1) nodes[node->m_Previous].m_Next = node->m_Next;
    else self->m_Head = node->m_Next;
    if (node->m_Next != -1) nodes[node->m_Next].m_Previous = node->m_Previous;
    else self->m_Tail = node->m_Previous;
    node->m_Previous = node->m_Next = elem;
    self->m_ElementCount--;
}

/* 114DA0: CUtlLinkedList_AddToHead */
int CUtlLinkedList_AddToHead(CUtlLinkedList *self, const int *src)
{
    int elem = CUtlLinkedList_AllocInternal(self, FALSE);
    if (elem < self->m_TotalElements && elem >= 0 && self->m_pMemory[elem].m_Previous != elem) CUtlLinkedList_Unlink(self, elem);
    ListNode *node = &self->m_pMemory[elem];
    node->m_Previous = -1;
    node->m_Next = self->m_Head;
    self->m_Head = elem;
    if (node->m_Next == -1) self->m_Tail = elem;
    else self->m_pMemory[node->m_Next].m_Previous = elem;
    self->m_ElementCount++;
    int *element = &self->m_pMemory[elem].m_Element;
    if (element) *element = *src;
    return elem;
}

/* 114E20: CUtlLinkedList_RemoveAll: every node goes to the free list */
void CUtlLinkedList_RemoveAll(CUtlLinkedList *self)
{
    if (!self->m_TotalElements) return;
    int next = -1;
    for (int i = self->m_TotalElements - 1; i >= 0; i--) {
        self->m_pMemory[i].m_Next = next;
        self->m_pMemory[i].m_Previous = i;
        next = i;
    }
    self->m_FirstFree = 0;
    self->m_Head = self->m_Tail = -1;
    self->m_ElementCount = 0;
}

/* 114D70: CUtlLinkedList_Destruct */
void CUtlLinkedList_Destruct(CUtlLinkedList *self)
{
    CUtlLinkedList_RemoveAll(self);
    CUtlMemory_Purge((CUtlVector *)self);
}
