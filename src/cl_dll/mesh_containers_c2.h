#ifndef MESH_CONTAINERS_C2_H
#define MESH_CONTAINERS_C2_H
/* mesh_containers_c2.h: container functions of 0x198B00-0x19DE7F that studio_mesh_c2.h and studio_mesh_stl_c2.h do not declare */
#include "studio_mesh_stl_c2.h"
unsigned short *IndexVector_FillN(unsigned short *dest, unsigned count, const unsigned short *value);
IndexVector *IndexVector_CopyConstruct(IndexVector *self, const IndexVector *source);
void StudioBatchVector_Reserve(StudioBatchVector *self, unsigned count);
void LightmapPair_Destruct(LightmapPair *self); void TexturePair_Destruct(TexturePair *self);
StdTree *WorldMeshMap_ctor(StdTree *self); StdTree *SurfaceSet_ctor(StdTree *self);
TextureNode **WorldMeshMap_InsertHint(StdTree *self, TextureNode **result, TextureNode *hint, const TexturePair *value);
LightmapNode **LightmapMap_InsertHint(StdTree *self, LightmapNode **result, LightmapNode *hint, const LightmapPair *value);
SurfaceNode **SurfaceSet_InsertAt(StdTree *self, SurfaceNode **result, int addLeft, SurfaceNode *where, msurface_t *const *value);
/* 0x19A560-0x19DE7F */
void IndexVector_InsertN(IndexVector *self, unsigned short *pos, int count, const unsigned short *value);
void StudioVertexVector_InsertN(StudioVertexVector *self, studiomeshvertex_t *pos, int count, const studiomeshvertex_t *value);
void BrushVertexVector_InsertN(BrushVertexVector *self, brushvertex_t *pos, int count, const brushvertex_t *value);
void StudioBatchVector_InsertN(StudioBatchVector *self, studiobatch_t *pos, int count, const studiobatch_t *value);
BrushVertexVector *BrushVertexVector_CopyConstruct(BrushVertexVector *self, const BrushVertexVector *from);
TextureNode *WorldMeshMap_BuyHead(void); LightmapNode *LightmapMap_BuyHead(void); SurfaceNode *SurfaceSet_BuyHead(void);
SurfaceNode *SurfaceSet_BuyNode(SurfaceNode *left, SurfaceNode *parent, SurfaceNode *right, msurface_t *const *value, int color);
void SurfaceSet_RotateLeft(StdTree *self, SurfaceNode *node); void SurfaceSet_RotateRight(StdTree *self, SurfaceNode *node);
LightmapNode **LightmapMap_EraseRange(StdTree *self, LightmapNode **result, LightmapNode *first, LightmapNode *last);
WorldMeshMapResult *WorldMeshMap_Insert(StdTree *self, WorldMeshMapResult *result, const TexturePair *value);
LightmapMapResult *LightmapMap_Insert(StdTree *self, LightmapMapResult *result, const LightmapPair *value);
TextureNode **WorldMeshMap_InsertAt(StdTree *self, TextureNode **result, int addLeft, TextureNode *where, const TexturePair *value);
LightmapNode **LightmapMap_InsertAt(StdTree *self, LightmapNode **result, int addLeft, LightmapNode *where, const LightmapPair *value);
void WorldMeshMap_Increment(TextureNode **it); void WorldMeshMap_Decrement(TextureNode **it);
void LightmapMap_Increment(LightmapNode **it); void LightmapMap_Decrement(LightmapNode **it); void SurfaceSet_Decrement(SurfaceNode **it);
void WorldMeshMap_DestroyValue(TextureNode *node);
#endif
