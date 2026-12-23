/* studio_mesh_trees_c2.c - the std::set and std::map instances of the Xbox mesh builder (Visual C++ 7.1 library code, decompiled from
 * default.xbe): a set of ints and the maps that collect the brush surfaces to draw together */
#include "studio_mesh_stl_c2.h"

/* --- std::set<int> */
/* 19BC80: IntSet_Erase */
/* 19AFC0: IntSet_EraseRange */
/* 19B040: IntSet_RotateLeft */
/* 19B0A0: IntSet_RotateRight */
/* 19BF40: IntSet_BuyHead */
/* 19BF80: IntSet_Decrement */
/* 19C280: IntSet_Max */
/* 19C2A0: IntSet_Min */
/* 19C7D0: IntSet_Increment */
#define TREE IntSet
#define NODE IntSetNode
#define FN(name) IntSet_##name
#define DESTROY_NODE(node)
#include "stl_tree_c2.inc"

/* 19B100: IntSet_BuyNode */
IntSetNode *IntSet_BuyNode(IntSetNode *left, IntSetNode *parent, IntSetNode *right, const int *value, bool black)
{
    IntSetNode *node = malloc(sizeof(IntSetNode));
    if (node) *node = (IntSetNode){ left, parent, right, *value, black, false };
    return node;
}

/* --- std::map<int, SurfaceBucket> */
/* 19CA20: SurfaceBucketMap_DestroyNode - the value only, the node is freed by the caller */
void SurfaceBucketMap_DestroyNode(SurfaceBucketMapNode *node)
{
    IndexVector *indices = &node->value.bucket.indices;
    BrushVertexVector *vertices = &node->value.bucket.vertices;
    if (indices->begin) free(indices->begin);
    indices->begin = indices->end = indices->capacity = NULL;
    if (vertices->begin) free(vertices->begin);
    vertices->begin = vertices->end = vertices->capacity = NULL;
}

/* 19C790: SurfaceBucketMap_EraseSubtree */
void SurfaceBucketMap_EraseSubtree(SurfaceBucketMap *self, SurfaceBucketMapNode *node)
{
    while (!node->isNil) {
        SurfaceBucketMapNode *left;
        SurfaceBucketMap_EraseSubtree(self, node->right);
        left = node->left;
        SurfaceBucketMap_DestroyNode(node);
        free(node);
        node = left;
    }
}

/* 19B1C0: SurfaceBucketMap_Insert */
/* 19B280: SurfaceBucketMap_InsertAt */
/* 19B770: SurfaceBucketMap_Increment */
/* 19BFE0: SurfaceBucketMap_EraseRange */
/* 19C0E0: SurfaceBucketMap_RotateLeft */
/* 19C140: SurfaceBucketMap_Min */
/* 19C160: SurfaceBucketMap_RotateRight */
/* 19C1C0: SurfaceBucketMap_BuyNode */
/* 19C2C0: SurfaceBucketMap_Erase */
/* 19C670: SurfaceBucketMap_Max */
/* 19C690: SurfaceBucketMap_BuyHead */
/* 19C730: SurfaceBucketMap_Decrement */
#define TREE SurfaceBucketMap
#define NODE SurfaceBucketMapNode
#define FN(name) SurfaceBucketMap_##name
#define DESTROY_NODE(node) SurfaceBucketMap_DestroyNode(node)
#define TREE_WITH_INSERT
#define VALUE SurfaceBucketPair
#define INSERT_RESULT SurfaceBucketMapInsertResult
#define KEY(value) (&(value)->key)
#define COPY_VALUE(dest, src) ((dest)->key = (src)->key, SurfaceBucket_CopyConstruct(&(dest)->bucket, &(src)->bucket))
#include "stl_tree_c2.inc"

/* 19B420: SurfaceBucketMap_Destroy */
void SurfaceBucketMap_Destroy(SurfaceBucketMap *self)
{
    SurfaceBucketMapNode *unused;
    SurfaceBucketMap_EraseRange(self, &unused, self->head->left, self->head);
    if (self->head) free(self->head);
    self->head = NULL;
    self->size = 0;
}

/* 19C5C0: SurfaceBucketMap_CopySubtree - node belongs to another tree; returns the copy or the head */
SurfaceBucketMapNode *SurfaceBucketMap_CopySubtree(SurfaceBucketMap *self, const SurfaceBucketMapNode *node, SurfaceBucketMapNode *parent)
{
    SurfaceBucketMapNode *root = self->head;
    if (!node->isNil) {
        SurfaceBucketMapNode *copy = SurfaceBucketMap_BuyNode(self->head, parent, self->head, &node->value, node->black);
        if (root->isNil) root = copy;
        copy->left = SurfaceBucketMap_CopySubtree(self, node->left, copy);
        copy->right = SurfaceBucketMap_CopySubtree(self, node->right, copy);
    }
    return root;
}

/* 19C060: SurfaceBucketMap_Copy - self is empty */
void SurfaceBucketMap_Copy(SurfaceBucketMap *self, const SurfaceBucketMap *from)
{
    SurfaceBucketMapNode *head = self->head;
    head->parent = SurfaceBucketMap_CopySubtree(self, from->head->parent, head);
    self->size = from->size;
    if (head->parent->isNil) {
        head->left = head;
        head->right = head;
    } else {
        head->left = SurfaceBucketMap_Min(head->parent);
        head->right = SurfaceBucketMap_Max(head->parent);
    }
}

/* 19B140: SurfaceBucketMap_CopyConstruct */
SurfaceBucketMap *SurfaceBucketMap_CopyConstruct(SurfaceBucketMap *self, const SurfaceBucketMap *from)
{
    SurfaceBucketMapNode *head = SurfaceBucketMap_BuyHead();
    self->head = head;
    head->isNil = true;
    head->parent = head->left = head->right = head;
    self->size = 0;
    SurfaceBucketMap_Copy(self, from);
    return self;
}

/* --- std::map<int, std::map<int, SurfaceBucket>> */
/* 19C9E0: SurfaceGroupMap_DestroyNode */
void SurfaceGroupMap_DestroyNode(SurfaceGroupMapNode *node) { SurfaceBucketMap_Destroy(&node->value.buckets); }

/* 19ACE0: SurfaceGroupMap_Insert */
/* 19ADA0: SurfaceGroupMap_EraseRange */
/* 19AE20: SurfaceGroupMap_InsertAt */
/* 19B710: SurfaceGroupMap_Increment */
/* 19B7D0: SurfaceGroupMap_Erase */
/* 19BAC0: SurfaceGroupMap_RotateLeft */
/* 19BB20: SurfaceGroupMap_Min */
/* 19BB40: SurfaceGroupMap_RotateRight */
/* 19BBA0: SurfaceGroupMap_BuyHead */
/* 19BBE0: SurfaceGroupMap_BuyNode */
/* 19C260: SurfaceGroupMap_Max */
/* 19C6D0: SurfaceGroupMap_Decrement */
#define TREE SurfaceGroupMap
#define NODE SurfaceGroupMapNode
#define FN(name) SurfaceGroupMap_##name
#define DESTROY_NODE(node) SurfaceGroupMap_DestroyNode(node)
#define TREE_WITH_INSERT
#define VALUE SurfaceGroupPair
#define INSERT_RESULT SurfaceGroupMapInsertResult
#define KEY(value) (&(value)->key)
#define COPY_VALUE(dest, src) ((dest)->key = (src)->key, SurfaceBucketMap_CopyConstruct(&(dest)->buckets, &(src)->buckets))
#include "stl_tree_c2.inc"
