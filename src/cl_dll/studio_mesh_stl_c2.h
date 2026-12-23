#ifndef STUDIO_MESH_STL_C2_H
#define STUDIO_MESH_STL_C2_H
/* studio_mesh_stl_c2.h: containers of the Xbox mesh / vertex buffer builder (C++ library templates written out in C) */
#include "cbase_c2.h"
#ifndef true
#define true 1
#define false 0
#endif

/* --- elements */
typedef struct { unsigned packed[3]; } StudioVertex;            /* studio model vertex as the GPU reads it */
typedef struct { unsigned packed[4]; } BrushVertex;             /* the same for brush models */
typedef struct {                                                /* studio vertex before packing: finds duplicates */
    short vertex, normal, s, t, bone;
    unsigned vertexBone;                                        /* 0C */
    int index;                                                  /* 10: place in the vertex buffer */
} StudioVertexKey;
typedef struct { int value[6]; } MeshPart;                      /* one draw call of a studio model */
typedef struct { int bodypart, model; unsigned header; int mesh[14]; } StudioMeshEntry;    /* sorted by the first three */
typedef struct { unsigned model; int mesh[19]; } BrushMeshEntry;                           /* sorted by model */
_Static_assert(sizeof(StudioVertexKey) == 0x14 && sizeof(MeshPart) == 0x18 && sizeof(StudioMeshEntry) == 0x44 && sizeof(BrushMeshEntry) == 0x50, "mesh elements");

/* --- std::vector */
#define MESH_VECTOR(T, NAME) typedef struct { int allocator; T *begin, *end, *capacity; } NAME
MESH_VECTOR(short, IndexVector);
MESH_VECTOR(int, MeshIntVector);
MESH_VECTOR(StudioVertex, StudioVertexVector);
MESH_VECTOR(BrushVertex, BrushVertexVector);
MESH_VECTOR(StudioVertexKey, StudioVertexKeyVector);
MESH_VECTOR(MeshPart, MeshPartVector);

/* --- std::set and std::map: red-black trees.  The head node is the end of the list and the parent of the root; its left and right
   are the first and the last node.  Leaves point to the head (isNil). */
#define MESH_TREE(VALUE, NAME) \
    typedef struct NAME##Node { \
        struct NAME##Node *left, *parent, *right; \
        VALUE value; \
        bool black, isNil; \
    } NAME##Node; \
    typedef struct { int allocator; NAME##Node *head; unsigned size; } NAME; \
    typedef struct { NAME##Node *node; bool inserted; } NAME##InsertResult
MESH_TREE(int, IntSet);

typedef struct { BrushVertexVector vertices; IndexVector indices; } SurfaceBucket;         /* geometry of brush surfaces drawn together */
typedef struct { int key; SurfaceBucket bucket; } SurfaceBucketPair;
MESH_TREE(SurfaceBucketPair, SurfaceBucketMap);
typedef struct { int key; SurfaceBucketMap buckets; } SurfaceGroupPair;
MESH_TREE(SurfaceGroupPair, SurfaceGroupMap);
_Static_assert(sizeof(IntSetNode) == 0x14 && sizeof(SurfaceBucketMapNode) == 0x34 && sizeof(SurfaceGroupMapNode) == 0x20, "tree nodes");

SurfaceBucket *SurfaceBucket_CopyConstruct(SurfaceBucket *self, const SurfaceBucket *from);
void IntSet_EraseSubtree(IntSet *self, IntSetNode *node);
void SurfaceBucketMap_EraseSubtree(SurfaceBucketMap *self, SurfaceBucketMapNode *node);
void SurfaceGroupMap_EraseSubtree(SurfaceGroupMap *self, SurfaceGroupMapNode *node);
void SurfaceBucketMap_Destroy(SurfaceBucketMap *self);
SurfaceBucketMap *SurfaceBucketMap_CopyConstruct(SurfaceBucketMap *self, const SurfaceBucketMap *from);
#endif
