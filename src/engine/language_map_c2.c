/* language_map_c2.c: std::map<int, std::string>: the names of the Xbox's languages (Visual C++ 7.1 library code; decompiled from
 * default.xbe).  Nodes and iterators: src/xfile/stl_w12.c. */
#include "stl_w12.h"
typedef struct { void *alval; mapis_node *head; unsigned size; } LanguageMap;
typedef struct { mapis_node *node; char inserted; } LanguageMapResult;
enum { TREE_RED, TREE_BLACK };
#define SI(node) ((mapsi_node *)(node))          /* the same links, colour and isnil as map<string, int> */
void MapIS_Lrotate(mapis_node *where, LanguageMap *map);

/* 0AE900: LanguageMap_InsertAt (hangs a new red node below where, then repairs the colours) */
mapis_node **LanguageMap_InsertAt(LanguageMap *self, mapis_node **result, char addLeft, mapis_node *where, const mapis_pair *value)
{
    mapis_node *head = self->head, *node = MapIS_BuyNode(value, head, where, head, TREE_RED), *red;
    self->size++;
    if (where == head) {                         /* the first node */
        head->parent = node;
        head->left = node;
        head->right = node;
    } else if (addLeft) {
        where->left = node;
        if (where == head->left) head->left = node;
    } else {
        where->right = node;
        if (where == head->right) head->right = node;
    }
    for (red = node; red->parent->color == TREE_RED;) {
        mapis_node *parent = red->parent, *grand = parent->parent;
        int parentIsLeft = parent == grand->left;
        mapis_node *uncle = parentIsLeft ? grand->right : grand->left;
        if (uncle->color == TREE_RED) {
            parent->color = TREE_BLACK;
            uncle->color = TREE_BLACK;
            grand->color = TREE_RED;
            red = grand;
        } else if (parentIsLeft) {
            if (red == parent->right) {
                red = parent;
                MapIS_Lrotate(red, self);
            }
            red->parent->color = TREE_BLACK;
            red->parent->parent->color = TREE_RED;
            MapSI_Rrotate(SI(red->parent->parent), (mapsi_map *)self);
        } else {
            if (red == parent->left) {
                red = parent;
                MapSI_Rrotate(SI(red), (mapsi_map *)self);
            }
            red->parent->color = TREE_BLACK;
            red->parent->parent->color = TREE_RED;
            MapIS_Lrotate(red->parent->parent, self);
        }
    }
    head->parent->color = TREE_BLACK;
    *result = node;
    return result;
}

/* 0AE840: LanguageMap_Insert (insert a value unless its key exists; result: the node with the key) */
LanguageMapResult *LanguageMap_Insert(LanguageMap *self, LanguageMapResult *result, const mapis_pair *value)
{
    mapis_node *head = self->head, *where = head, *node = head->parent, *before, *added;
    char addLeft = 1;
    while (!node->isnil) {
        where = node;
        addLeft = (unsigned)value->key < (unsigned)node->key;
        node = addLeft ? node->left : node->right;
    }
    before = where;
    if (addLeft && where != head->left) MapSI_Dec((mapsi_node **)&before);
    if ((addLeft && where == head->left) || (unsigned)before->key < (unsigned)value->key) {
        LanguageMap_InsertAt(self, &added, addLeft, where, value);
        result->node = added;
        result->inserted = 1;
    } else {
        result->node = before;
        result->inserted = 0;
    }
    return result;
}

/* 0AE710: LanguageMap_InsertHint (insert next to hint if the order allows it, else search the place) */
mapis_node **LanguageMap_InsertHint(LanguageMap *self, mapis_node **result, mapis_node *hint, const mapis_pair *value)
{
    LanguageMapResult inserted;
    mapis_node *head = self->head, *it;
    unsigned key = value->key;
    if (self->size == 0)
        return LanguageMap_InsertAt(self, result, 1, head, value);
    if (hint == head->left) {                    /* begin(): before the first */
        if (key < (unsigned)hint->key) return LanguageMap_InsertAt(self, result, 1, hint, value);
    } else if (hint == head) {                   /* end(): behind the last */
        if ((unsigned)head->right->key < key) return LanguageMap_InsertAt(self, result, 0, head->right, value);
    } else {
        if (key < (unsigned)hint->key) {
            it = hint;
            MapSI_Dec((mapsi_node **)&it);
            if ((unsigned)it->key < key) {       /* between the one before and hint */
                if (it->right->isnil) return LanguageMap_InsertAt(self, result, 0, it, value);
                return LanguageMap_InsertAt(self, result, 1, hint, value);
            }
        }
        if ((unsigned)hint->key < key) {
            it = hint;
            MapSI_Inc((mapsi_node **)&it);
            if (it == self->head || key < (unsigned)it->key) {     /* between hint and the one behind */
                if (hint->right->isnil) return LanguageMap_InsertAt(self, result, 0, hint, value);
                return LanguageMap_InsertAt(self, result, 1, it, value);
            }
        }
    }
    *result = LanguageMap_Insert(self, &inserted, value)->node;
    return result;
}

/* 0AE5E0: LanguageMap_Get (operator[]: the name of a language; an unknown one is added with an empty name) */
msvc_string *LanguageMap_Get(LanguageMap *self, const int *language)
{
    mapis_node *where = self->head, *node = where->parent, *added;
    while (!node->isnil)                         /* lower_bound */
        if ((unsigned)node->key < (unsigned)*language) {
            node = node->right;
        } else {
            where = node;
            node = node->left;
        }
    if (where == self->head || (unsigned)*language < (unsigned)where->key) {
        mapis_pair pair;
        pair.key = *language;
        MSTR_INIT(&pair.val);
        where = *LanguageMap_InsertHint(self, &added, where, &pair);
    }
    return &where->val;
}
