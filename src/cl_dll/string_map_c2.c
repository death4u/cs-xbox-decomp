/* string_map_c2.c - the std::map<std::string, std::string> of the joystick layouts (Visual C++ 7.1 library code, decompiled from default.xbe) */
#include "joystick_config_c2.h"
enum { TREE_RED, TREE_BLACK };
msvc_string *StrPair_Construct(msvc_string *pair, const msvc_string *a, const msvc_string *b);
msvc_string *StrPair_Copy(msvc_string *pair, const msvc_string *src);
void StringMap_DestroyValue(StringNode *node);
void StringMap_EraseSubtree(StdTree *self, StringNode *node);
static inline void MStr_Free(msvc_string *s)
{
    if (s->res >= 16 && s->bx.ptr) free(s->bx.ptr);
    MSTR_INIT(s);
}

/* 1B6DF0: StringMap_Construct */
StdTree *StringMap_Construct(StdTree *self)
{
    StringNode *head = StringMap_BuyHead();
    self->head = head;
    head->isnil = TRUE;
    head->parent = head->left = head->right = head;
    self->size = 0;
    return self;
}

/* 1B66D0: StringMap_Destruct */
void StringMap_Destruct(StdTree *self)
{
    StringNode *head = self->head, *unused;
    StringMap_EraseRange(self, &unused, head->left, head);
    if (self->head) free(self->head);
    self->head = NULL;
    self->size = 0;
}

/* 1B6F70: StringPair_Destruct */
void StringPair_Destruct(StringPair *self)
{
    MStr_Free(&self->second);
    MStr_Free(&self->first);
}

/* 1B7B90: StringMap_DestroyValue */
void StringMap_DestroyValue(StringNode *node) { StringPair_Destruct(&node->pair); }

/* 1B79D0: StringMap_EraseSubtree */
void StringMap_EraseSubtree(StdTree *self, StringNode *node)
{
    while (!node->isnil) {
        StringNode *left;
        StringMap_EraseSubtree(self, node->right);
        left = node->left;
        StringMap_DestroyValue(node);
        free(node);
        node = left;
    }
}

/* 1B71B0: StringMap_Insert */
/* 1B72B0: StringMap_EraseRange */
/* 1B7330: StringMap_InsertAt */
/* 1B7520: StringMap_Erase */
/* 1B7830: StringMap_RotateLeft */
/* 1B7890: StringMap_RotateRight */
/* 1B78F0: StringMap_BuyHead */
/* 1B7930: StringMap_BuyNode */
/* 1B7A20: StringMap_Max */
/* 1B7A40: StringMap_Min */
/* 1B7A60: StringMap_Decrement */
/* 1B7AC0: StringMap_Increment */
#define NODE StringNode
#define FN(name) StringMap_##name
#define DESTROY_VALUE(node) StringMap_DestroyValue(node)
#define TREE_WITH_INSERT
#define VALUE StringPair
#define INSERT_RESULT StringMapResult
#define NODE_KEY(node) (&(node)->pair.first)
#define VALUE_KEY(value) (&(value)->first)
#define KEY_LESS(a, b) MStr_Less(a, b)
#define COPY_VALUE(node, value) StrPair_Copy(&(node)->pair.first, &(value)->first)
#include "stl_tree_c2.inc"

/* 1B74D0: StringMap_LowerBound - the first node that is not before key */
StringNode *StringMap_LowerBound(StdTree *self, const msvc_string *key)
{
    StringNode *result = self->head, *node = result->parent;
    while (!node->isnil)
        if (MStr_Less(&node->pair.first, key))
            node = node->right;
        else {
            result = node;
            node = node->left;
        }
    return result;
}

/* 1B6F10: StringMap_Find */
StringNode **StringMap_Find(StdTree *self, StringNode **result, const msvc_string *key)
{
    StringNode *node = StringMap_LowerBound(self, key);
    *result = node == self->head || MStr_Less(key, &node->pair.first) ? self->head : node;
    return result;
}

/* 1B6FC0: StringMap_InsertHint (insert next to hint if the order allows it, else search the place) */
StringNode **StringMap_InsertHint(StdTree *self, StringNode **result, StringNode *hint, const StringPair *value)
{
    StringMapResult inserted;
    StringNode *head = self->head, *it;
    if (self->size == 0)
        return StringMap_InsertAt(self, result, TRUE, head, value);
    if (hint == head->left) {                  /* begin(): before the first */
        if (MStr_Less(&value->first, &hint->pair.first))
            return StringMap_InsertAt(self, result, TRUE, hint, value);
    } else if (hint == head) {                 /* end(): behind the last */
        if (MStr_Less(&((StringNode *)head->right)->pair.first, &value->first))
            return StringMap_InsertAt(self, result, FALSE, head->right, value);
    } else {
        if (MStr_Less(&value->first, &hint->pair.first)) {
            it = hint;
            StringMap_Decrement(&it);
            if (MStr_Less(&it->pair.first, &value->first)) {     /* between the one before and hint */
                if (it->right->isnil)
                    return StringMap_InsertAt(self, result, FALSE, it, value);
                return StringMap_InsertAt(self, result, TRUE, hint, value);
            }
        }
        if (MStr_Less(&hint->pair.first, &value->first)) {
            it = hint;
            StringMap_Increment(&it);
            if (it == self->head || MStr_Less(&value->first, &it->pair.first)) {     /* between hint and the one behind */
                if (hint->right->isnil)
                    return StringMap_InsertAt(self, result, FALSE, hint, value);
                return StringMap_InsertAt(self, result, TRUE, it, value);
            }
        }
    }
    *result = StringMap_Insert(self, &inserted, value)->node;
    return result;
}

/* 1B6E20: StringMap_Index (operator[]) */
msvc_string *StringMap_Index(StdTree *self, const msvc_string *key)
{
    StringNode *node = StringMap_LowerBound(self, key), *it;
    if (node == self->head || MStr_Less(key, &node->pair.first)) {
        msvc_string empty;
        StringPair pair;
        MSTR_INIT(&empty);
        StrPair_Construct(&pair.first, key, &empty);
        node = *StringMap_InsertHint(self, &it, node, &pair);
        StringPair_Destruct(&pair);
        MStr_Free(&empty);
    }
    return &node->pair.second;
}
