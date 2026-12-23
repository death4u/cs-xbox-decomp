/* mesh_containers_c2.c: the C++ library templates of the studio and world mesh builders: std::vector of vertices, indices and
 * batches, std::map of the world's triangles by texture and lightmap, std::set of surfaces (decompiled from default.xbe) */
#include "mesh_containers_c2.h"

/* 198B00: IntVector_Resize (vector of int or pointers: new elements get value) */
void IntVector_Resize(IntVector *self, unsigned count, int value)
{
    unsigned size = self->begin ? self->end - self->begin : 0;
    if (size < count)
        PtrVector_InsertN(self, self->end, count - size, &value);
    else if (self->begin && count < size)
        self->end = self->begin + count;
}

/* --- indices: 16 bit numbers */
/* 198C50: IndexVector_Reserve (its catch block is 198CFF) */
/* 198D20: IndexVector_PushBack */
#define T unsigned short
#define VECTOR IndexVector
#define FN(name) IndexVector_##name
#define VALUE_ARG const void                    /* the low half of an int will do */
#define VECTOR_RESERVE
#define VECTOR_PUSH_BACK
#include "mesh_vector_c2.inc"

/* 199750: IndexVector_FillN (construct count copies of value at dest; returns the end) */
unsigned short *IndexVector_FillN(unsigned short *dest, unsigned count, const unsigned short *value)
{
    for (unsigned i = 0; i < count; i++) dest[i] = *value;
    return dest + count;
}

/* 19A4B0: IndexVector_CopyConstruct */
IndexVector *IndexVector_CopyConstruct(IndexVector *self, const IndexVector *source)
{
    unsigned count = IndexVector_Count(source);
    self->begin = self->end = self->capacity = NULL;
    if (count) {
        self->begin = self->end = malloc(count * sizeof(unsigned short));
        self->capacity = self->begin + count;
        for (const unsigned short *p = source->begin; p != source->end; p++) *self->end++ = *p;
    }
    return self;
}

/* --- packed vertices of the studio models */
/* 198D70: StudioVertexVector_Reserve (its catch block is 198E3E) */
/* 198E60: StudioVertexVector_Size */
/* 198E80: StudioVertexVector_PushBack */
/* 199780: StudioVertexVector_Insert */
#define T studiomeshvertex_t
#define VECTOR StudioVertexVector
#define FN(name) StudioVertexVector_##name
#define VECTOR_RESERVE
#define VECTOR_WITH_SIZE
#define VECTOR_PUSH_BACK
#define VECTOR_INSERT
#include "mesh_vector_c2.inc"

/* --- the keys by which equal vertices of a studio model are found */
/* 198BB0: StudioVertexKeyVector_Size */
/* 198BD0: StudioVertexKeyVector_PushBack */
/* 1996E0: StudioVertexKeyVector_Insert */
/* 19A210: StudioVertexKeyVector_InsertN */
#define T studiovertexkey_t
#define VECTOR StudioVertexKeyVector
#define FN(name) StudioVertexKeyVector_##name
#define VECTOR_WITH_SIZE
#define VECTOR_PUSH_BACK
#define VECTOR_INSERT
#define VECTOR_INSERT_N
#include "mesh_vector_c2.inc"

/* --- batches: runs of indices with the same textures */
/* 198B90: StudioBatchVector_Size */
/* 199480: StudioBatchVector_Reserve (its catch block is 199550) */
/* 199570: StudioBatchVector_PushBack */
/* 199670: StudioBatchVector_Insert */
#define T studiobatch_t
#define VECTOR StudioBatchVector
#define FN(name) StudioBatchVector_##name
#define VECTOR_WITH_SIZE
#define VECTOR_RESERVE
#define VECTOR_PUSH_BACK
#define VECTOR_INSERT
#include "mesh_vector_c2.inc"

/* --- the meshes of the studio models and the models themselves */
/* 198F00: StudioMeshVector_Size */
/* 1997F0: StudioMeshVector_InsertN */
#define T studiomeshentry_t
#define VECTOR StudioMeshVector
#define FN(name) StudioMeshVector_##name
#define VECTOR_WITH_SIZE
#define VECTOR_INSERT_N
#include "mesh_vector_c2.inc"

/* 199000: BrushMeshVector_Insert */
/* 199A80: BrushMeshVector_Size */
/* 199AA0: BrushMeshVector_InsertN */
#define T brushmeshentry_t
#define VECTOR BrushMeshVector
#define FN(name) BrushMeshVector_##name
#define VECTOR_WITH_SIZE
#define VECTOR_INSERT
#define VECTOR_INSERT_N
#include "mesh_vector_c2.inc"

/* --- vertices of the world and of the brush models */
/* 198F20: BrushVertexVector_Reserve (its catch block is part of the function) */
/* 199070: BrushVertexVector_PushBack */
#define T brushvertex_t
#define VECTOR BrushVertexVector
#define FN(name) BrushVertexVector_##name
#define SELF_ARG void                           /* also used for the brush batches, which have the same size */
#define VALUE_ARG const void
#define VECTOR_RESERVE
#define VECTOR_PUSH_BACK
#include "mesh_vector_c2.inc"

/* 19A1C0: worldmesh_CopyConstruct */
worldmesh_t *worldmesh_CopyConstruct(worldmesh_t *self, const worldmesh_t *from)
{
    BrushVertexVector_CopyConstruct(&self->vertices, &from->vertices);
    IndexVector_CopyConstruct(&self->indices, &from->indices);
    return self;
}

/* 199630: LightmapPair_Destruct (only the exception tables refer to it) */
void LightmapPair_Destruct(LightmapPair *self)
{
    if (self->mesh.indices.begin) free(self->mesh.indices.begin);
    self->mesh.indices.begin = self->mesh.indices.end = self->mesh.indices.capacity = NULL;
    if (self->mesh.vertices.begin) free(self->mesh.vertices.begin);
    self->mesh.vertices.begin = self->mesh.vertices.end = self->mesh.vertices.capacity = NULL;
}

/* ~map: erase everything, then free the head */
static void LightmapMap_Destruct(StdTree *self)
{
    LightmapNode *head = self->head, *next;
    LightmapMap_EraseRange(self, &next, head->left, head);
    if (head) free(head);
    self->head = NULL;
    self->size = 0;
}

/* 1995F0: TexturePair_Destruct (only the exception tables refer to it) */
void TexturePair_Destruct(TexturePair *self)
{
    LightmapMap_Destruct(&self->lightmaps);
}

/* 1990D0: WorldMeshMap_ctor */
StdTree *WorldMeshMap_ctor(StdTree *self)
{
    TextureNode *head = WorldMeshMap_BuyHead();
    self->head = head;
    head->isnil = TRUE;
    head->parent = head->left = head->right = head;
    self->size = 0;
    return self;
}

/* 199100: WorldMeshMap_At (operator[]: the triangles of a texture, a new empty map if there are none yet) */
StdTree *WorldMeshMap_At(StdTree *self, const int *texture)
{
    TextureNode *head = self->head, *where = head, *node = where->parent;
    while (!node->isnil)                     /* lower_bound */
        if (node->texture < *texture)
            node = node->right;
        else {
            where = node;
            node = node->left;
        }
    if (where == head || *texture < where->texture) {
        StdTree empty;
        TexturePair pair;
        TextureNode *it;
        LightmapNode *emptyHead = LightmapMap_BuyHead();
        empty.head = emptyHead;
        emptyHead->isnil = TRUE;
        emptyHead->parent = emptyHead->left = emptyHead->right = emptyHead;
        empty.size = 0;
        pair.texture = *texture;
        LightmapMap_CopyConstruct(&pair.lightmaps, &empty);
        where = *WorldMeshMap_InsertHint(self, &it, where, &pair);
        LightmapMap_Destruct(&pair.lightmaps);
        LightmapMap_Destruct(&empty);
    }
    return &where->lightmaps;
}

/* 199390: LightmapMap_At (operator[]: the triangles with a lightmap, a new empty record if there are none yet) */
worldmesh_t *LightmapMap_At(StdTree *self, const int *lightmap)
{
    LightmapNode *head = self->head, *where = head, *node = where->parent;
    while (!node->isnil)                     /* lower_bound */
        if (node->lightmap < *lightmap)
            node = node->right;
        else {
            where = node;
            node = node->left;
        }
    if (where == head || *lightmap < where->lightmap) {
        worldmesh_t empty = {{0}};
        LightmapPair pair;
        LightmapNode *it;
        pair.lightmap = *lightmap;
        worldmesh_CopyConstruct(&pair.mesh, &empty);
        where = *LightmapMap_InsertHint(self, &it, where, &pair);
        LightmapPair_Destruct(&pair);
    }
    return &where->mesh;
}

/* 199D30: WorldMeshMap_InsertHint (insert next to hint if the order allows it, else search the place) */
TextureNode **WorldMeshMap_InsertHint(StdTree *self, TextureNode **result, TextureNode *hint, const TexturePair *value)
{
    WorldMeshMapResult inserted;
    TextureNode *head = self->head, *it;
    if (self->size == 0)
        return WorldMeshMap_InsertAt(self, result, TRUE, head, value);
    if (hint == head->left) {          /* begin(): before the first */
        if (value->texture < hint->texture)
            return WorldMeshMap_InsertAt(self, result, TRUE, hint, value);
    } else if (hint == head) {         /* end(): behind the last */
        if (head->right->texture < value->texture)
            return WorldMeshMap_InsertAt(self, result, FALSE, head->right, value);
    } else {
        if (value->texture < hint->texture) {
            it = hint;
            WorldMeshMap_Decrement(&it);
            if (it->texture < value->texture) {       /* between the one before and hint */
                if (it->right->isnil)
                    return WorldMeshMap_InsertAt(self, result, FALSE, it, value);
                return WorldMeshMap_InsertAt(self, result, TRUE, hint, value);
            }
        }
        if (hint->texture < value->texture) {
            it = hint;
            WorldMeshMap_Increment(&it);
            if (it == head || value->texture < it->texture) {   /* between hint and the one behind */
                if (hint->right->isnil)
                    return WorldMeshMap_InsertAt(self, result, FALSE, hint, value);
                return WorldMeshMap_InsertAt(self, result, TRUE, it, value);
            }
        }
    }
    *result = WorldMeshMap_Insert(self, &inserted, value)->node;
    return result;
}

/* 19A090: LightmapMap_InsertHint (insert next to hint if the order allows it, else search the place) */
LightmapNode **LightmapMap_InsertHint(StdTree *self, LightmapNode **result, LightmapNode *hint, const LightmapPair *value)
{
    LightmapMapResult inserted;
    LightmapNode *head = self->head, *it;
    if (self->size == 0)
        return LightmapMap_InsertAt(self, result, TRUE, head, value);
    if (hint == head->left) {          /* begin(): before the first */
        if (value->lightmap < hint->lightmap)
            return LightmapMap_InsertAt(self, result, TRUE, hint, value);
    } else if (hint == head) {         /* end(): behind the last */
        if (head->right->lightmap < value->lightmap)
            return LightmapMap_InsertAt(self, result, FALSE, head->right, value);
    } else {
        if (value->lightmap < hint->lightmap) {
            it = hint;
            LightmapMap_Decrement(&it);
            if (it->lightmap < value->lightmap) {     /* between the one before and hint */
                if (it->right->isnil)
                    return LightmapMap_InsertAt(self, result, FALSE, it, value);
                return LightmapMap_InsertAt(self, result, TRUE, hint, value);
            }
        }
        if (hint->lightmap < value->lightmap) {
            it = hint;
            LightmapMap_Increment(&it);
            if (it == head || value->lightmap < it->lightmap) {   /* between hint and the one behind */
                if (hint->right->isnil)
                    return LightmapMap_InsertAt(self, result, FALSE, hint, value);
                return LightmapMap_InsertAt(self, result, TRUE, it, value);
            }
        }
    }
    *result = LightmapMap_Insert(self, &inserted, value)->node;
    return result;
}

/* 199E60: WorldMeshMap_EraseSubtree (free a node and everything below it) */
void WorldMeshMap_EraseSubtree(StdTree *self, TextureNode *root)
{
    while (!root->isnil) {
        TextureNode *left;
        WorldMeshMap_EraseSubtree(self, root->right);
        left = root->left;
        WorldMeshMap_DestroyValue(root);
        if (root) free(root);
        root = left;
    }
}

/* 199240: SurfaceSet_ctor */
StdTree *SurfaceSet_ctor(StdTree *self)
{
    SurfaceNode *head = SurfaceSet_BuyHead();
    self->head = head;
    head->isnil = TRUE;
    head->parent = head->left = head->right = head;
    self->size = 0;
    return self;
}

/* 199270: SurfaceSet_Insert (result: the element and whether it is new) */
void *SurfaceSet_Insert(StdTree *self, SurfaceSetResult *result, msurface_t *const *surface)
{
    SurfaceNode *head = self->head, *where = head, *node = where->parent, *it;
    int addLeft = TRUE;
    while (!node->isnil) {
        addLeft = *surface < node->surface;
        where = node;
        node = addLeft ? node->left : node->right;
    }
    it = where;
    if (addLeft) {
        if (where == head->left) {
            result->node = *SurfaceSet_InsertAt(self, &it, TRUE, where, surface);
            result->inserted = TRUE;
            return result;
        }
        SurfaceSet_Decrement(&it);
    }
    if (it->surface < *surface) {
        result->node = *SurfaceSet_InsertAt(self, &it, addLeft, where, surface);
        result->inserted = TRUE;
    } else {
        result->node = it;
        result->inserted = FALSE;
    }
    return result;
}

/* 199330: SurfaceSet_Find (the head of the set if the surface is not in it) */
void *SurfaceSet_Find(StdTree *self, SurfaceNode **result, msurface_t *const *surface)
{
    SurfaceNode *head = self->head, *where = head, *node = where->parent;
    while (!node->isnil)                     /* lower_bound */
        if (node->surface < *surface)
            node = node->right;
        else {
            where = node;
            node = node->left;
        }
    *result = where == head || *surface < where->surface ? head : where;
    return result;
}

/* 199EB0: SurfaceSet_EraseSubtree (free a node and everything below it) */
void SurfaceSet_EraseSubtree(StdTree *self, SurfaceNode *root)
{
    while (!root->isnil) {
        SurfaceNode *left;
        SurfaceSet_EraseSubtree(self, root->right);
        left = root->left;
        if (root) free(root);
        root = left;
    }
}

/* 199EF0: SurfaceSet_InsertAt (hang a new red node below where, then restore the red-black rules; the length_error
 * exception "map/set<T> too long" is left out) */
SurfaceNode **SurfaceSet_InsertAt(StdTree *self, SurfaceNode **result, int addLeft, SurfaceNode *where, msurface_t *const *value)
{
    SurfaceNode *head = self->head;
    SurfaceNode *added = SurfaceSet_BuyNode(head, where, head, value, TREE_RED), *node, *uncle;
    self->size++;
    if (where == head) {               /* the first element */
        head->parent = added;
        head->left = added;
        head->right = added;
    } else if (addLeft & 0xFF) {
        where->left = added;
        if (where == head->left)
            head->left = added;
    } else {
        where->right = added;
        if (where == head->right)
            head->right = added;
    }
    for (node = added; node->parent->color == TREE_RED;) {
        int leftSide = node->parent == node->parent->parent->left;
        uncle = leftSide ? node->parent->parent->right : node->parent->parent->left;
        if (uncle->color == TREE_RED) {        /* both red: push the red up */
            node->parent->color = TREE_BLACK;
            uncle->color = TREE_BLACK;
            node->parent->parent->color = TREE_RED;
            node = node->parent->parent;
        } else if (leftSide) {
            if (node == node->parent->right) {
                node = node->parent;
                SurfaceSet_RotateLeft(self, node);
            }
            node->parent->color = TREE_BLACK;
            node->parent->parent->color = TREE_RED;
            SurfaceSet_RotateRight(self, node->parent->parent);
        } else {
            if (node == node->parent->left) {
                node = node->parent;
                SurfaceSet_RotateRight(self, node);
            }
            node->parent->color = TREE_BLACK;
            node->parent->parent->color = TREE_RED;
            SurfaceSet_RotateLeft(self, node->parent->parent);
        }
    }
    head->parent->color = TREE_BLACK;
    *result = added;
    return result;
}
