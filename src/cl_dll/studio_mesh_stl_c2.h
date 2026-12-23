#ifndef STUDIO_MESH_STL_C2_H
#define STUDIO_MESH_STL_C2_H
/* studio_mesh_stl_c2.h: std::map and std::set of the mesh builder, in addition to studio_mesh_c2.h.
   The head node is the end of the list and the parent of the root; its left and right are the first and the last node.  Leaves point
   to the head, the only node with isnil. */
#include "studio_mesh_c2.h"
enum { TREE_RED, TREE_BLACK };
typedef struct { int lightmap; worldmesh_t mesh; } LightmapPair;            /* the value in a LightmapNode */
typedef struct { int texture; StdTree lightmaps; } TexturePair;             /* the value in a TextureNode */
typedef struct { LightmapNode *node; byte inserted; } LightmapMapResult;
typedef struct { TextureNode *node; byte inserted; } WorldMeshMapResult;

worldmesh_t *worldmesh_CopyConstruct(worldmesh_t *self, const worldmesh_t *from);
void WorldMeshMap_EraseSubtree(StdTree *self, TextureNode *node);
void LightmapMap_EraseSubtree(StdTree *self, LightmapNode *node);
void LightmapMap_Destroy(StdTree *self);
StdTree *LightmapMap_CopyConstruct(StdTree *self, const StdTree *from);
#endif
