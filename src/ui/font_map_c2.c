/* font_map_c2.c - std::map<int, CXBFont *> (Visual C++ 7.1 library code, decompiled from default.xbe).  Exceptions are left out. */
#include "font_map_c2.h"

/* 0BCD30: FontMap_Construct */
FontMap *FontMap_Construct(FontMap *self)
{
    FontNode *head = GpuMemMap_BuyHead();
    self->head = head;
    head->isnil = TRUE;
    head->parent = head->left = head->right = head;
    self->size = 0;
    return self;
}

/* 0BC8C0: FontMap_Destruct */
void FontMap_Destruct(FontMap *self)
{
    FontNode *unused;
    FontMap_EraseRange(self, &unused, self->head->left, self->head);
    if (self->head) free(self->head);
    self->head = NULL;
    self->size = 0;
}

/* 0BCD60: FontMap_Index - operator[] */
CXBFont **FontMap_Index(FontMap *self, const int *number)
{
    FontNode *where = self->head, *node = where->parent, *added;
    while (!node->isnil)
        if (node->number < *number) node = node->right;
        else where = node, node = node->left;
    if (where == self->head || *number < where->number) {
        FontPair value = { *number, NULL };
        where = *FontMap_InsertHint(self, &added, where, &value);
    }
    return &where->font;
}

/* 0BCDD0: FontMap_InsertHint - next to hint if it belongs there */
FontNode **FontMap_InsertHint(FontMap *self, FontNode **result, FontNode *hint, const FontPair *value)
{
    FontNode *head = self->head, *next;
    FontMapResult inserted;
    if (self->size == 0) {
        NameMap_InsertAt(self, result, TRUE, head, value);
        return result;
    }
    if (hint == head->left) {
        if (value->number < hint->number) {
            NameMap_InsertAt(self, result, TRUE, hint, value);
            return result;
        }
    } else if (hint == head) {
        if (head->right->number < value->number) {
            NameMap_InsertAt(self, result, FALSE, head->right, value);
            return result;
        }
    } else {
        if (value->number < hint->number) {
            next = hint;
            GpuMemMap_Decrement(&next);
            if (next->number < value->number) {
                if (next->right->isnil) NameMap_InsertAt(self, result, FALSE, next, value);
                else NameMap_InsertAt(self, result, TRUE, hint, value);
                return result;
            }
        }
        if (hint->number < value->number) {
            next = hint;
            NameMap_Increment(&next);
            if (next == self->head || value->number < next->number) {
                if (hint->right->isnil) NameMap_InsertAt(self, result, FALSE, hint, value);
                else NameMap_InsertAt(self, result, TRUE, next, value);
                return result;
            }
        }
    }
    *result = FontMap_Insert(self, &inserted, value)->node;
    return result;
}

/* 0BCF00: FontMap_Insert */
FontMapResult *FontMap_Insert(FontMap *self, FontMapResult *result, const FontPair *value)
{
    FontNode *where = self->head, *node = where->parent, *before, *added;
    byte addLeft = TRUE;
    while (!node->isnil) {
        addLeft = value->number < node->number;
        where = node;
        node = addLeft ? node->left : node->right;
    }
    before = where;
    if (addLeft && where != self->head->left) GpuMemMap_Decrement(&before);
    if ((addLeft && where == self->head->left) || before->number < value->number) {
        result->node = *NameMap_InsertAt(self, &added, addLeft, where, value);
        result->inserted = TRUE;
    } else {
        result->node = before;
        result->inserted = FALSE;
    }
    return result;
}

/* 0BCFC0: FontMap_EraseRange - all nodes at once when that is the whole tree */
FontNode **FontMap_EraseRange(FontMap *self, FontNode **result, FontNode *first, FontNode *last)
{
    FontNode *head = self->head;
    if (first == head->left && last == head) {
        FontMap_EraseSubtree(self, head->parent);
        head->parent = head;
        self->size = 0;
        head->left = head;
        head->right = head;
        *result = head->left;
        return result;
    }
    while (first != last) {
        FontNode *node = first, *unused;
        NameMap_Increment(&first);
        NameMap_Erase(self, &unused, node);
    }
    *result = first;
    return result;
}

/* 0BD080: FontMap_EraseSubtree */
void FontMap_EraseSubtree(FontMap *self, FontNode *node)
{
    while (!node->isnil) {
        FontNode *left;
        FontMap_EraseSubtree(self, node->right);
        left = node->left;
        free(node);
        node = left;
    }
}
