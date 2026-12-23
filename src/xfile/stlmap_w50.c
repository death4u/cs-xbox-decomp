/* stlmap_w50.c - map erase(range) / ~map() instantiations at 0x013620-0x014B20 (agent w50): map<int, T *> (node 0x18,
 * the detail textures) and map<string, int> (node 0x30) */
#include "w50_test_redirect.h"
#include "stl_w12.h"
void free(void *p);
/* map with 0x18-byte nodes (map<int, T *>); library erase helpers shared by every such map (folded) */
typedef struct { void *alval; treei_node *head; unsigned size; } treei_map;
treei_node **NameMap_Erase(treei_map *self, treei_node **result, treei_node *node);   /* 0C52E0 (stdcall) */
void NameMap_Increment(treei_node **it);                                               /* 0C5900 (edx) */
mapsi_node **AllocPlaces_Erase(mapsi_map *self, mapsi_node **result, mapsi_node *node); /* 0C9760 (stdcall) */

treei_node **TreeI_EraseRange(treei_map *m, treei_node **result, treei_node *first, treei_node *last);   /* 014A20 */
mapsi_node **MapSI_EraseRange(mapsi_map *m, mapsi_node **result, mapsi_node *first, mapsi_node *last);   /* 014AA0 */
void TreeI_Destruct(treei_map *m);                                                                       /* 013620 */
void MapSI_Destruct(mapsi_map *m);                                                                       /* 013660 */

/* 014A20: TreeI_EraseRange (esi = m) - erase(first, last); everything at once when it is the whole tree */
treei_node **TreeI_EraseRange(treei_map *m, treei_node **result, treei_node *first, treei_node *last)
{
    treei_node *head = m->head;
    if (first == head->left && last == head) {
        TreeI_EraseSub(m, head->parent);
        m->head->parent = m->head;
        m->size = 0;
        m->head->left = m->head;
        m->head->right = m->head;
        *result = m->head->left;
        return result;
    }
    while (first != last) {
        treei_node *node = first, *unused;
        NameMap_Increment(&first);
        NameMap_Erase(m, &unused, node);
    }
    *result = first;
    return result;
}

/* 014AA0: MapSI_EraseRange (esi = m) - erase(first, last) of a map<string, int> */
mapsi_node **MapSI_EraseRange(mapsi_map *m, mapsi_node **result, mapsi_node *first, mapsi_node *last)
{
    mapsi_node *head = m->head;
    if (first == head->left && last == head) {
        MapSI_EraseSub(m, head->parent);
        m->head->parent = m->head;
        m->size = 0;
        m->head->left = m->head;
        m->head->right = m->head;
        *result = m->head->left;
        return result;
    }
    while (first != last) {
        mapsi_node *node = first, *unused;
        MapSI_Inc(&first);
        AllocPlaces_Erase(m, &unused, node);
    }
    *result = first;
    return result;
}

/* 013620: TreeI_Destruct (eax = m) - ~map() */
void TreeI_Destruct(treei_map *m)
{
    treei_node *unused;
    TreeI_EraseRange(m, &unused, m->head->left, m->head);
    if (m->head) free(m->head);
    m->head = 0;
    m->size = 0;
}

/* 013660: MapSI_Destruct (eax = m) - ~map() */
void MapSI_Destruct(mapsi_map *m)
{
    mapsi_node *unused;
    MapSI_EraseRange(m, &unused, m->head->left, m->head);
    if (m->head) free(m->head);
    m->head = 0;
    m->size = 0;
}

msvc_string *MStr_ConstructEmpty(msvc_string *s);                                                       /* 0147D0 */
/* 0147D0: MStr_ConstructEmpty (ecx = s) - basic_string() */
msvc_string *MStr_ConstructEmpty(msvc_string *s)
{
    s->res = 15;
    s->size = 0;
    s->bx.buf[0] = 0;
    return s;
}
