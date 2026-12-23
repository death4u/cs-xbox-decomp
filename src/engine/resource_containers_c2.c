/* resource_containers_c2.c - library code (std::map and std::sort of Visual C++ 7.1) for the packed resources and the table of exports */
#include "resource_c2.h"

/* the trees free their nodes only: names and values belong to somebody else */
static void EraseNodes(NameMapNode *node, void (*eraseSubtree)(StdTree *, NameMapNode *), StdTree *self)
{
    while (!node->isnil) {
        NameMapNode *left;
        eraseSubtree(self, node->right);
        left = node->left;
        free(node);
        node = left;
    }
}
static void *EraseNodeRange(StdTree *self, NameMapNode **result, NameMapNode *first, NameMapNode *last, void (*eraseSubtree)(StdTree *, NameMapNode *))
{
    NameMapNode *head = self->head;
    if (first == head->left && last == head) {
        eraseSubtree(self, head->parent);
        head->parent = head->left = head->right = head;
        self->size = 0;
        *result = head->left;
        return result;
    }
    while (first != last) {
        NameMapNode *node = first, *unused;
        NameMap_Increment(&first);
        NameMap_Erase(self, &unused, node);
    }
    *result = first;
    return result;
}
/* ~map() */
static void DestroyMap(StdTree *self, void *(*eraseRange)(StdTree *, NameMapNode **, NameMapNode *, NameMapNode *))
{
    NameMapNode *head = self->head, *unused;
    eraseRange(self, &unused, head->left, head);
    if (self->head) free(self->head);
    self->head = NULL;
    self->size = 0;
}

/* 0C2A80: ExportTable_EraseSubtree */
void ExportTable_EraseSubtree(StdTree *self, NameMapNode *node)
{
    EraseNodes(node, ExportTable_EraseSubtree, self);
}

/* 0C29E0: ExportTable_EraseRange */
void *ExportTable_EraseRange(StdTree *self, NameMapNode **result, NameMapNode *first, NameMapNode *last)
{
    return EraseNodeRange(self, result, first, last, ExportTable_EraseSubtree);
}

/* 0C2650: ExportTable_Destruct */
void ExportTable_Destruct(StdTree *self)
{
    DestroyMap(self, ExportTable_EraseRange);
}

/* 0C55A0: UnusedMap_EraseSubtree */
void UnusedMap_EraseSubtree(StdTree *self, NameMapNode *node)
{
    EraseNodes(node, UnusedMap_EraseSubtree, self);
}

/* 0C57A0: UnusedMap_EraseRange */
void *UnusedMap_EraseRange(StdTree *self, NameMapNode **result, NameMapNode *first, NameMapNode *last)
{
    return EraseNodeRange(self, result, first, last, UnusedMap_EraseSubtree);
}

/* 0C4BA0: UnusedMap_Destruct */
void UnusedMap_Destruct(StdTree *self)
{
    DestroyMap(self, UnusedMap_EraseRange);
}

/* 0C5960: NameMap_EraseSubtree */
void NameMap_EraseSubtree(StdTree *self, NameMapNode *node)
{
    EraseNodes(node, NameMap_EraseSubtree, self);
}

/* the tree functions for keys and values of four bytes; the linker folded them for all such maps */
/* 0C2A60: NameMap_Min */
/* 0C5780: NameMap_Max */
/* 0C5900: NameMap_Increment */
/* 0C5820: NameMap_RotateRight */
/* 0C52E0: NameMap_Erase */
/* 0C5880: NameMap_EraseRange */
/* 0C55E0: NameMap_InsertAt */
#define NODE NameMapNode
#define FN(name) NameMap_##name
#define DESTROY_VALUE(node)
#define TREE_WITH_INSERT
#define VALUE NameMapPair
#define NODE_KEY(node) (node)->name
#define VALUE_KEY(v) (v)->name
#define COPY_VALUE(node, v) ((node)->name = (v)->name, (node)->value = (v)->value)
#define INSERT_RESULT NameMapResult
#include "../cl_dll/stl_tree_c2.inc"

/* ~map(), inlined by the original */
void NameMap_Destruct(StdTree *self)
{
    DestroyMap(self, NameMap_EraseRange);
}

/* std::sort and std::lower_bound of the resource names, without case */
/* 0C7970: ResourceTags_Sort */
/* 0C7A60: ResourceTags_Partition */
/* 0C7CA0: ResourceTags_SortHeap */
/* 0C7CF0: ResourceTags_InsertionSort */
/* 0C7D90: ResourceTags_Median */
/* 0C7E40: ResourceTags_MakeHeap */
/* 0C7E90: ResourceTags_Median3 */
/* 0C7F10: ResourceTags_AdjustHeap */
/* 0C7F90: ResourceTags_PushHeap */
/* 0C7FF0: ResourceTags_Rotate */
#define T XBRESOURCE
#define LESS(a, b) (stricmp((a)->name, (b)->name) < 0)
#define FN(name) ResourceTags_##name
#define STL_SORT_WITH_INTROSORT
#include "../dlls/stl_sort_c2.inc"

/* 0C7920: ResourceTags_LowerBound */
XBRESOURCE *ResourceTags_LowerBound(XBRESOURCE *first, XBRESOURCE *last, const char *const *name)
{
    int count = last - first;
    while (count > 0) {
        int half = count / 2;
        if (stricmp(first[half].name, *name) < 0) {
            first += half + 1;
            count -= half + 1;
        } else count = half;
    }
    return first;
}
