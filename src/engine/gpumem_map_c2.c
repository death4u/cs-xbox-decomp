/* gpumem_map_c2.c - std::map<void *, unsigned> of the GPU memory report (Visual C++ 7.1 library code, decompiled from default.xbe).  The
 * linker folded some methods with the maps of the export precache list and of the fonts.  Exceptions are left out. */
#include "gpumem_c2.h"
enum { TREE_RED, TREE_BLACK };

/* 0B1930: GpuMemMap_At - operator[] */
unsigned *GpuMemMap_At(GpuMemMap *self, const unsigned *memory)
{
    GpuMemNode *where = self->head, *node = where->parent;
    while (!node->isnil)
        if (node->memory < *memory) node = node->right;
        else where = node, node = node->left;
    if (where == self->head || *memory < where->memory) {
        GpuMemPair value = { *memory, 0 };
        GpuMemNode *added;
        where = *GpuMemMap_InsertHint(self, &added, where, &value);
    }
    return &where->size;
}

/* 0B19A0: GpuMemMap_Find - the end if it is not there */
GpuMemNode **GpuMemMap_Find(GpuMemMap *self, GpuMemNode **result, const unsigned *memory)
{
    GpuMemNode *where = self->head, *node = where->parent;
    while (!node->isnil)
        if (node->memory < *memory) node = node->right;
        else where = node, node = node->left;
    *result = where == self->head || *memory < where->memory ? self->head : where;
    return result;
}

/* 0B1A00: GpuMemMap_InsertHint - next to hint if it belongs there */
GpuMemNode **GpuMemMap_InsertHint(GpuMemMap *self, GpuMemNode **result, GpuMemNode *hint, const GpuMemPair *value)
{
    GpuMemNode *head = self->head, *next;
    GpuMemMapResult inserted;
    if (self->size == 0) return GpuMemMap_InsertAt(self, result, 1, head, value), result;
    if (hint == head->left) {
        if (value->memory < hint->memory) return GpuMemMap_InsertAt(self, result, 1, hint, value), result;
    } else if (hint == head) {
        if (head->right->memory < value->memory) return GpuMemMap_InsertAt(self, result, 0, head->right, value), result;
    } else {
        if (value->memory < hint->memory) {
            next = hint;
            GpuMemMap_Decrement(&next);
            if (next->memory < value->memory) {
                if (next->right->isnil) GpuMemMap_InsertAt(self, result, 0, next, value);
                else GpuMemMap_InsertAt(self, result, 1, hint, value);
                return result;
            }
        }
        if (hint->memory < value->memory) {
            next = hint;
            GpuMemMap_Increment(&next);
            if (next == self->head || value->memory < next->memory) {
                if (hint->right->isnil) GpuMemMap_InsertAt(self, result, 0, hint, value);
                else GpuMemMap_InsertAt(self, result, 1, next, value);
                return result;
            }
        }
    }
    *result = GpuMemMap_Insert(self, &inserted, value)->node;
    return result;
}

/* 0B1B30: GpuMemMap_EraseRange - all nodes at once when that is the whole tree */
GpuMemNode **GpuMemMap_EraseRange(GpuMemMap *self, GpuMemNode **result, GpuMemNode *first, GpuMemNode *last)
{
    GpuMemNode *head = self->head;
    if (first == head->left && last == head) {
        GpuMemMap_EraseSubtree(self, head->parent);
        head->parent = head;
        self->size = 0;
        head->left = head;
        head->right = head;
        *result = head->left;
        return result;
    }
    while (first != last) {
        GpuMemNode *node = first, *unused;
        GpuMemMap_Increment(&first);
        GpuMemMap_Erase(self, &unused, node);
    }
    *result = first;
    return result;
}

/* 0B1BB0: GpuMemMap_Insert */
GpuMemMapResult *GpuMemMap_Insert(GpuMemMap *self, GpuMemMapResult *result, const GpuMemPair *value)
{
    GpuMemNode *where = self->head, *node = where->parent, *before, *added;
    byte addLeft = 1;
    while (!node->isnil) {
        addLeft = value->memory < node->memory;
        where = node;
        node = addLeft ? node->left : node->right;
    }
    before = where;
    if (addLeft && where != self->head->left) GpuMemMap_Decrement(&before);
    if ((addLeft && where == self->head->left) || before->memory < value->memory) {
        GpuMemMap_InsertAt(self, &added, addLeft, where, value);
        result->node = added;
        result->inserted = 1;
    } else {
        result->node = before;
        result->inserted = 0;
    }
    return result;
}

/* 0B1C70: GpuMemMap_EraseSubtree */
void GpuMemMap_EraseSubtree(GpuMemMap *self, GpuMemNode *node)
{
    while (!node->isnil) {
        GpuMemNode *left;
        GpuMemMap_EraseSubtree(self, node->right);
        left = node->left;
        free(node);
        node = left;
    }
}

/* 0B1CB0: GpuMemMap_RotateLeft - the right child takes the place of node */
void GpuMemMap_RotateLeft(GpuMemMap *self, GpuMemNode *node)
{
    GpuMemNode *head = self->head, *child = node->right;
    node->right = child->left;
    if (!child->left->isnil) child->left->parent = node;
    child->parent = node->parent;
    if (node == head->parent) head->parent = child;
    else if (node == node->parent->left) node->parent->left = child;
    else node->parent->right = child;
    child->left = node;
    node->parent = child;
}

/* 0B1D10: GpuMemMap_BuyNode */
GpuMemNode *GpuMemMap_BuyNode(GpuMemNode *left, GpuMemNode *parent, GpuMemNode *right, const GpuMemPair *value, byte color)
{
    GpuMemNode *node = malloc(sizeof(GpuMemNode));
    if (node) *node = (GpuMemNode){ left, parent, right, value->memory, value->size, color, 0 };
    return node;
}

/* 0B1D50: GpuMemMap_Decrement - iterator--; from the end to the last node */
void GpuMemMap_Decrement(GpuMemNode **it)
{
    GpuMemNode *node = *it;
    if (node->isnil) {
        *it = node->right;
        return;
    }
    if (!node->left->isnil) {
        for (node = node->left; !node->right->isnil; ) node = node->right;
        *it = node;
        return;
    }
    for (node = node->parent; !node->isnil && *it == node->left; node = node->parent) *it = node;
    if (!node->isnil) *it = node;               /* the first node stays */
}

/* 0BD040: GpuMemMap_BuyHead - a node for the head; the caller sets isnil */
GpuMemNode *GpuMemMap_BuyHead(void)
{
    GpuMemNode *node = malloc(sizeof(GpuMemNode));
    if (node) node->left = node->parent = node->right = 0;
    node->color = TREE_BLACK;
    node->isnil = 0;
    return node;
}
