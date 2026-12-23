/* lang_map_c2.c - std::map<std::string, wchar_t *> of the texts and std::map<int, std::string> of the languages (Visual C++ 7.1 library
 * code, decompiled from default.xbe; more methods, folded with those of other maps, are in src/xfile/stl_w12.c).  Exceptions are left out. */
#include "lang_c2.h"
static inline int KeyLess(const msvc_string *a, const msvc_string *b) { return MStr_Compare(a, 0, a->size, MSTR(b), b->size) < 0; }

/* 0BBFF0: LangMap_LowerBound */
LangNode *LangMap_LowerBound(const LangMap *self, const msvc_string *key)
{
    LangNode *where = self->head, *node = where->parent;
    while (!node->isnil)
        if (KeyLess(&node->key, key)) node = node->right;
        else where = node, node = node->left;
    return where;
}

/* 0BB9B0: LangMap_Find - the end if it is not there */
LangNode **LangMap_Find(const LangMap *self, LangNode **result, const msvc_string *key)
{
    LangNode *node = LangMap_LowerBound(self, key);
    *result = node == self->head || KeyLess(key, &node->key) ? self->head : node;
    return result;
}

/* 0BB7F0: LangMap_At - operator[] */
unsigned short **LangMap_At(LangMap *self, const msvc_string *key)
{
    LangNode *node = LangMap_LowerBound(self, key), *added;
    if (node == self->head || KeyLess(key, &node->key)) {
        LangPair value;
        MSTR_INIT(&value.key);
        MStr_AssignSub(&value.key, key, 0, MSTR_NPOS);
        value.val = 0;
        node = *LangMap_InsertHint(self, &added, node, &value);
        MStr_Free(&value.key);
    }
    return &LANG_TEXT(node);
}

/* 0BB8B0: LangMap_Insert */
LangMapResult *LangMap_Insert(LangMap *self, LangMapResult *result, const LangPair *value)
{
    LangNode *where = self->head, *node = where->parent, *before, *added;
    byte addLeft = 1;
    while (!node->isnil) {
        addLeft = KeyLess(&value->key, &node->key);
        where = node;
        node = addLeft ? node->left : node->right;
    }
    before = where;
    if (addLeft && where != self->head->left) MapSI_Dec(&before);
    if ((addLeft && where == self->head->left) || KeyLess(&before->key, &value->key)) {
        result->node = *AllocPlaces_InsertAt(self, &added, addLeft, where, value);
        result->inserted = 1;
    } else {
        result->node = before;
        result->inserted = 0;
    }
    return result;
}

/* 0BBB90: LangMap_InsertHint - next to hint if it belongs there */
LangNode **LangMap_InsertHint(LangMap *self, LangNode **result, LangNode *hint, const LangPair *value)
{
    LangNode *next;
    LangMapResult inserted;
    if (self->size == 0) {
        AllocPlaces_InsertAt(self, result, 1, self->head, value);
        return result;
    }
    if (hint == self->head->left) {
        if (KeyLess(&value->key, &hint->key)) {
            AllocPlaces_InsertAt(self, result, 1, hint, value);
            return result;
        }
    } else if (hint == self->head) {
        if (MStr_Less(&self->head->right->key, &value->key)) {
            AllocPlaces_InsertAt(self, result, 0, self->head->right, value);
            return result;
        }
    } else {
        if (MStr_Less(&value->key, &hint->key)) {
            next = hint;
            MapSI_Dec(&next);
            if (MStr_Less(&next->key, &value->key)) {
                if (next->right->isnil) AllocPlaces_InsertAt(self, result, 0, next, value);
                else AllocPlaces_InsertAt(self, result, 1, hint, value);
                return result;
            }
        }
        if (MStr_Less(&hint->key, &value->key)) {
            next = hint;
            MapSI_Inc(&next);
            if (next == self->head || MStr_Less(&value->key, &next->key)) {
                if (hint->right->isnil) AllocPlaces_InsertAt(self, result, 0, hint, value);
                else AllocPlaces_InsertAt(self, result, 1, next, value);
                return result;
            }
        }
    }
    *result = LangMap_Insert(self, &inserted, value)->node;
    return result;
}

/* 0BBD10: LangMap_EraseSubtree */
void LangMap_EraseSubtree(LangMap *self, LangNode *node)
{
    while (!node->isnil) {
        LangNode *left;
        LangMap_EraseSubtree(self, node->right);
        left = node->left;
        MapSI_DestroyVal(node);
        free(node);
        node = left;
    }
}

/* 0BBF70: LangMap_EraseRange - all nodes at once when that is the whole tree */
LangNode **LangMap_EraseRange(LangMap *self, LangNode **result, LangNode *first, LangNode *last)
{
    LangNode *head = self->head;
    if (first == head->left && last == head) {
        LangMap_EraseSubtree(self, head->parent);
        head->parent = head;
        self->size = 0;
        head->left = head;
        head->right = head;
        *result = head->left;
        return result;
    }
    while (first != last) {
        LangNode *node = first, *unused;
        MapSI_Inc(&first);
        AllocPlaces_Erase(self, &unused, node);
    }
    *result = first;
    return result;
}

/* 0BA4D0: LangMap_Destruct */
void LangMap_Destruct(LangMap *self)
{
    LangNode *unused;
    LangMap_EraseRange(self, &unused, self->head->left, self->head);
    if (self->head) free(self->head);
    self->head = NULL;
    self->size = 0;
}

/* --- std::map<int, std::string> */
/* 0BC890: LanguageMap_DestroyValue */
void LanguageMap_DestroyValue(mapis_node *node)
{
    MStr_Free(&node->val);
    MSTR_INIT(&node->val);
}

/* 0BC780: LanguageMap_EraseSubtree */
void LanguageMap_EraseSubtree(mapis_map *self, mapis_node *node)
{
    while (!node->isnil) {
        mapis_node *left;
        LanguageMap_EraseSubtree(self, node->right);
        left = node->left;
        LanguageMap_DestroyValue(node);
        free(node);
        node = left;
    }
}

/* 0BC040: LanguageMap_EraseRange */
mapis_node **LanguageMap_EraseRange(mapis_map *self, mapis_node **result, mapis_node *first, mapis_node *last)
{
    mapis_node *head = self->head;
    if (first == head->left && last == head) {
        LanguageMap_EraseSubtree(self, head->parent);
        head->parent = head;
        self->size = 0;
        head->left = head;
        head->right = head;
        *result = head->left;
        return result;
    }
    while (first != last) {
        mapis_node *node = first, *unused;
        MapSI_Inc((mapsi_node **)&first);              /* the same code for both kinds of nodes */
        LanguageMap_Erase(self, &unused, node);
    }
    *result = first;
    return result;
}

/* 0BA510: LanguageMap_Destruct */
void LanguageMap_Destruct(mapis_map *self)
{
    mapis_node *unused;
    LanguageMap_EraseRange(self, &unused, self->head->left, self->head);
    if (self->head) free(self->head);
    self->head = NULL;
    self->size = 0;
}

/* 0BBDB0: LanguageMap_Min - the leftmost node below node */
mapis_node *LanguageMap_Min(mapis_node *node)
{
    while (!node->left->isnil) node = node->left;
    return node;
}

/* 0BBD50: MapIS_Lrotate - the right child takes the place of where */
void MapIS_Lrotate(mapis_node *where, mapis_map *map)
{
    mapis_node *head = map->head, *child = where->right;
    where->right = child->left;
    if (!child->left->isnil) child->left->parent = where;
    child->parent = where->parent;
    if (where == head->parent) head->parent = child;
    else if (where == where->parent->left) where->parent->left = child;
    else where->parent->right = child;
    child->left = where;
    where->parent = child;
}

/* 0BC3F0: LanguageMap_Erase - removes one node, *result is the next one */
enum { TREE_RED, TREE_BLACK };
static inline void RightRotate(mapis_map *self, mapis_node *where) { MapSI_Rrotate((mapsi_node *)where, (mapsi_map *)self); }
mapis_node **LanguageMap_Erase(mapis_map *self, mapis_node **result, mapis_node *node)
{
    mapis_node *head = self->head, *next = node;
    mapis_node *fix, *fixParent;                /* fix: the subtree that moves up, perhaps one black node short */
    MapSI_Inc((mapsi_node **)&next);
    if (node->left->isnil || node->right->isnil) {
        fix = node->left->isnil ? node->right : node->left;
        fixParent = node->parent;
        if (!fix->isnil) fix->parent = fixParent;
        if (head->parent == node) head->parent = fix;
        else if (fixParent->left == node) fixParent->left = fix;
        else fixParent->right = fix;
        if (head->left == node) head->left = fix->isnil ? fixParent : LanguageMap_Min(fix);
        if (head->right == node) head->right = fix->isnil ? fixParent : (mapis_node *)MapSI_Max((mapsi_node *)fix);
    } else {                                    /* two children: the next node takes its place */
        char color;
        fix = next->right;
        node->left->parent = next;
        next->left = node->left;
        if (next == node->right) {
            fixParent = next;
        } else {
            fixParent = next->parent;
            if (!fix->isnil) fix->parent = fixParent;
            fixParent->left = fix;
            next->right = node->right;
            node->right->parent = next;
        }
        if (head->parent == node) head->parent = next;
        else if (node->parent->left == node) node->parent->left = next;
        else node->parent->right = next;
        next->parent = node->parent;
        color = next->color;
        next->color = node->color;
        node->color = color;
    }
    if (node->color == TREE_BLACK) {           /* restore the equal number of black nodes on all paths */
        for (; fix != head->parent && fix->color == TREE_BLACK; fix = fixParent, fixParent = fixParent->parent) {
            mapis_node *sibling;
            if (fix == fixParent->left) {
                sibling = fixParent->right;
                if (sibling->color == TREE_RED) {
                    sibling->color = TREE_BLACK;
                    fixParent->color = TREE_RED;
                    MapIS_Lrotate(fixParent, self);
                    sibling = fixParent->right;
                }
                if (sibling->isnil) continue;
                if (sibling->left->color == TREE_BLACK && sibling->right->color == TREE_BLACK) {
                    sibling->color = TREE_RED;
                    continue;
                }
                if (sibling->right->color == TREE_BLACK) {
                    sibling->left->color = TREE_BLACK;
                    sibling->color = TREE_RED;
                    RightRotate(self, sibling);
                    sibling = fixParent->right;
                }
                sibling->color = fixParent->color;
                fixParent->color = TREE_BLACK;
                sibling->right->color = TREE_BLACK;
                MapIS_Lrotate(fixParent, self);
                break;
            } else {
                sibling = fixParent->left;
                if (sibling->color == TREE_RED) {
                    sibling->color = TREE_BLACK;
                    fixParent->color = TREE_RED;
                    RightRotate(self, fixParent);
                    sibling = fixParent->left;
                }
                if (sibling->isnil) continue;
                if (sibling->right->color == TREE_BLACK && sibling->left->color == TREE_BLACK) {
                    sibling->color = TREE_RED;
                    continue;
                }
                if (sibling->left->color == TREE_BLACK) {
                    sibling->right->color = TREE_BLACK;
                    sibling->color = TREE_RED;
                    MapIS_Lrotate(sibling, self);
                    sibling = fixParent->left;
                }
                sibling->color = fixParent->color;
                fixParent->color = TREE_BLACK;
                sibling->left->color = TREE_BLACK;
                RightRotate(self, fixParent);
                break;
            }
        }
        fix->color = TREE_BLACK;
    }
    LanguageMap_DestroyValue(node);
    free(node);
    if (self->size > 0) self->size--;
    *result = next;
    return result;
}
