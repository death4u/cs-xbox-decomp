/* studio_mesh_trees_c2.c - the std::set and std::map instances of the Xbox mesh builder (Visual C++ 7.1 library code, decompiled from
 * default.xbe): the set of the world surfaces already collected and the maps of the world meshes by texture and lightmap */
#include "studio_mesh_stl_c2.h"

/* --- std::set<msurface_t *> */
/* 19BC80: SurfaceSet_Erase */
/* 19AFC0: SurfaceSet_EraseRange */
/* 19B040: SurfaceSet_RotateLeft */
/* 19B0A0: SurfaceSet_RotateRight */
/* 19BF40: SurfaceSet_BuyHead */
/* 19BF80: SurfaceSet_Decrement */
/* 19C280: SurfaceSet_Max */
/* 19C2A0: SurfaceSet_Min */
/* 19C7D0: SurfaceSet_Increment */
#define NODE SurfaceNode
#define FN(name) SurfaceSet_##name
#define DESTROY_VALUE(node)                    /* pointers only */
#include "stl_tree_c2.inc"

/* 19B100: SurfaceSet_BuyNode */
SurfaceNode *SurfaceSet_BuyNode(SurfaceNode *left, SurfaceNode *parent, SurfaceNode *right, msurface_t *const *value, byte color)
{
    SurfaceNode *node = malloc(sizeof(SurfaceNode));
    if (node) *node = (SurfaceNode){ left, parent, right, *value, color, FALSE };
    return node;
}

/* --- std::map<int lightmap, worldmesh_t> */
/* 19CA20: LightmapMap_DestroyValue - the value only, the node is freed by the caller */
void LightmapMap_DestroyValue(LightmapNode *node)
{
    IndexVector *indices = &node->mesh.indices;
    BrushVertexVector *vertices = &node->mesh.vertices;
    if (indices->begin) free(indices->begin);
    indices->begin = indices->end = indices->capacity = NULL;
    if (vertices->begin) free(vertices->begin);
    vertices->begin = vertices->end = vertices->capacity = NULL;
}

/* 19C790: LightmapMap_EraseSubtree */
void LightmapMap_EraseSubtree(StdTree *self, LightmapNode *node)
{
    while (!node->isnil) {
        LightmapNode *left;
        LightmapMap_EraseSubtree(self, node->right);
        left = node->left;
        LightmapMap_DestroyValue(node);
        free(node);
        node = left;
    }
}

/* 19B1C0: LightmapMap_Insert */
/* 19B280: LightmapMap_InsertAt */
/* 19B770: LightmapMap_Increment */
/* 19BFE0: LightmapMap_EraseRange */
/* 19C0E0: LightmapMap_RotateLeft */
/* 19C140: LightmapMap_Min */
/* 19C160: LightmapMap_RotateRight */
/* 19C1C0: LightmapMap_BuyNode */
/* 19C2C0: LightmapMap_Erase */
/* 19C670: LightmapMap_Max */
/* 19C690: LightmapMap_BuyHead */
/* 19C730: LightmapMap_Decrement */
#define NODE LightmapNode
#define FN(name) LightmapMap_##name
#define DESTROY_VALUE(node) LightmapMap_DestroyValue(node)
#define TREE_WITH_INSERT
#define VALUE LightmapPair
#define INSERT_RESULT LightmapMapResult
#define NODE_KEY(node) (node)->lightmap
#define VALUE_KEY(value) (value)->lightmap
#define COPY_VALUE(node, value) ((node)->lightmap = (value)->lightmap, worldmesh_CopyConstruct(&(node)->mesh, &(value)->mesh))
#include "stl_tree_c2.inc"

/* 19B420: LightmapMap_Destroy */
void LightmapMap_Destroy(StdTree *self)
{
    LightmapNode *head = self->head, *unused;
    LightmapMap_EraseRange(self, &unused, head->left, head);
    if (head) free(head);
    self->head = NULL;
    self->size = 0;
}

/* 19C5C0: LightmapMap_CopySubtree - node belongs to another tree; returns the copy or the head */
LightmapNode *LightmapMap_CopySubtree(StdTree *self, const LightmapNode *node, LightmapNode *parent)
{
    LightmapNode *root = self->head;
    if (!node->isnil) {
        LightmapNode *copy = LightmapMap_BuyNode(self->head, parent, self->head, (const LightmapPair *)&node->lightmap, node->color);
        if (root->isnil) root = copy;
        copy->left = LightmapMap_CopySubtree(self, node->left, copy);
        copy->right = LightmapMap_CopySubtree(self, node->right, copy);
    }
    return root;
}

/* 19C060: LightmapMap_Copy - self is empty */
void LightmapMap_Copy(StdTree *self, const StdTree *from)
{
    LightmapNode *head = self->head, *fromHead = from->head;
    head->parent = LightmapMap_CopySubtree(self, fromHead->parent, head);
    self->size = from->size;
    if (head->parent->isnil) {
        head->left = head;
        head->right = head;
    } else {
        head->left = LightmapMap_Min(head->parent);
        head->right = LightmapMap_Max(head->parent);
    }
}

/* 19B140: LightmapMap_CopyConstruct */
StdTree *LightmapMap_CopyConstruct(StdTree *self, const StdTree *from)
{
    LightmapNode *head = LightmapMap_BuyHead();
    self->head = head;
    head->isnil = TRUE;
    head->parent = head->left = head->right = head;
    self->size = 0;
    LightmapMap_Copy(self, from);
    return self;
}

/* --- std::map<int texture, std::map<int lightmap, worldmesh_t>> */
/* 19C9E0: WorldMeshMap_DestroyValue */
void WorldMeshMap_DestroyValue(TextureNode *node) { LightmapMap_Destroy(&node->lightmaps); }

/* 19ACE0: WorldMeshMap_Insert */
/* 19ADA0: WorldMeshMap_EraseRange */
/* 19AE20: WorldMeshMap_InsertAt */
/* 19B710: WorldMeshMap_Increment */
/* 19B7D0: WorldMeshMap_Erase */
/* 19BAC0: WorldMeshMap_RotateLeft */
/* 19BB20: WorldMeshMap_Min */
/* 19BB40: WorldMeshMap_RotateRight */
/* 19BBA0: WorldMeshMap_BuyHead */
/* 19BBE0: WorldMeshMap_BuyNode */
/* 19C260: WorldMeshMap_Max */
/* 19C6D0: WorldMeshMap_Decrement */
#define NODE TextureNode
#define FN(name) WorldMeshMap_##name
#define DESTROY_VALUE(node) WorldMeshMap_DestroyValue(node)
#define TREE_WITH_INSERT
#define VALUE TexturePair
#define INSERT_RESULT WorldMeshMapResult
#define NODE_KEY(node) (node)->texture
#define VALUE_KEY(value) (value)->texture
#define COPY_VALUE(node, value) ((node)->texture = (value)->texture, LightmapMap_CopyConstruct(&(node)->lightmaps, &(value)->lightmaps))
#include "stl_tree_c2.inc"
