#ifndef STUDIO_MESH_C2_H
#define STUDIO_MESH_C2_H
/* studio_mesh_c2.h: the Xbox vertex-buffer renderers (0x193C30-0x19DE7F).  Three kinds of meshes are built once and drawn with
 * vertex shaders, the positions quantized to the bounds of the mesh:
 *   studio models   g_studioMeshes, sorted by (body part, model, header); one vertex and one index buffer per studio header;
 *                   g_studioBatches: one draw call per texture; g_studioBatchBones: the bones each batch loads into the constants
 *   brush models    g_brushMeshes, sorted by model_t *; g_brushBatches: one draw call per (texture, lightmap)
 *   the world       surfaces already collected (g_worldSurfaces) go to g_worldMeshes[texture][lightmap]
 * The containers are those of the Visual C++ 7.1 library: vector = allocator, first, last, end of the memory; map and set = allocator,
 * head node, size, with red-black tree nodes (left, parent, right, value, colour, isnil). */
#include "studio_c2.h"
#include "d3d8_xbox_c2.h"
#define STD_VECTOR(T, NAME) typedef struct { int allocator; T *begin, *end, *capacity; } NAME
#define VECTOR_SIZE(v) ((v)->begin ? (int)((v)->end - (v)->begin) : 0)
typedef struct { int allocator; void *head; unsigned size; } StdTree;   /* std::map or std::set */
STD_VECTOR(int, IntVector);
STD_VECTOR(unsigned short, IndexVector);

/* ---- hlsdk engine/studio.h, the parts that studio_c2.h does not have (STUDIO_NF_*: texture flags) */
enum { STUDIO_NF_FLATSHADE = 1, STUDIO_NF_CHROME = 2, STUDIO_NF_FULLBRIGHT = 4, STUDIO_NF_MASKED = 0x40 };
typedef struct { char name[64]; int flags, width, height, index; } mstudiotexture_t;     /* index: GL texture, palette + 1 in the high half */
typedef struct { char name[64]; int nummodels, base, modelindex; } mstudiobodyparts_t;
typedef struct {
    char name[64]; int type; float boundingradius;
    int nummesh, meshindex;                     /* 48 */
    int numverts, vertinfoindex, vertindex;     /* 50: vertinfo: one bone number (byte) per vertex */
    int numnorms, norminfoindex, normindex;     /* 5C */
    int numgroups, groupindex;
} mstudiomodel_t;
typedef struct { int numtris, triindex, skinref, numnorms, normindex; } mstudiomesh_t;
typedef struct { short vertindex, normindex, s, t; } mstudiotrivert_t;     /* after a short: number of vertices, < 0 a fan, > 0 a strip, 0 end */
_Static_assert(sizeof(mstudiotexture_t) == 0x50 && sizeof(mstudiobodyparts_t) == 0x4C && sizeof(mstudiomodel_t) == 0x70, "studio.h");

/* ---- studio models */
#define PACK_NORMAL3(x, y, z) ((((z) << 11 | ((y) & 0x7FF)) << 11) | ((x) & 0x7FF))   /* D3DVSDT_NORMPACKED3: 11, 11, 10 bits signed */
typedef struct {
    DWORD position;                             /* -1 .. 1 between the bounds of the mesh */
    DWORD normal;
    DWORD st;                                   /* x, y: texture coordinates -1 .. 1 between the bounds; z: first constant of the bone, 3 per bone */
} studiomeshvertex_t;
typedef struct {                                /* what makes two vertices of a model the same one */
    mstudiotrivert_t vert;
    short texture;
    unsigned bone;                              /* 0C */
    int index;                                  /* 10: number in the vertex buffer; not compared */
} studiovertexkey_t;
STD_VECTOR(studiomeshvertex_t, StudioVertexVector);
STD_VECTOR(studiovertexkey_t, StudioVertexKeyVector);
typedef struct { StudioVertexKeyVector *keys; } studiovertexkeyless_t;     /* compares numbers of keys (or a key) by the keys */
typedef struct {
    int texture, flags;                         /* mstudiotexture_t.index, flags */
    int firstIndex, numIndices;                 /* 08 */
    int firstBone, numBones;                    /* 10: in g_studioBatchBones */
} studiobatch_t;
STD_VECTOR(studiobatch_t, StudioBatchVector);
typedef struct {
    D3DVertexBuffer *vertexBuffer;              /* shared by all models of the header */
    D3DIndexBuffer *indexBuffer;
    float maxs[5], mins[5];                     /* 08, 1C: x, y, z, s, t */
    int firstBatch, numBatches;                 /* 30: in g_studioBatches */
} studiomesh_t;
typedef struct { int bodypart, model; const studiohdr_t *header; } studiomeshkey_t;
typedef struct { studiomeshkey_t key; studiomesh_t mesh; } studiomeshentry_t;
STD_VECTOR(studiomeshentry_t, StudioMeshVector);
_Static_assert(sizeof(studiomeshvertex_t) == 0xC && sizeof(studiovertexkey_t) == 0x14 && sizeof(studiobatch_t) == 0x18 && sizeof(studiomesh_t) == 0x38 && sizeof(studiomeshentry_t) == 0x44, "studio mesh");
GLOBAL(StudioBatchVector, g_studioBatches);     /* 56D564 */
GLOBAL(StudioMeshVector, g_studioMeshes);       /* 56D574 */
GLOBAL(IntVector, g_studioBatchBones);          /* 56D584 */

/* ---- brush models: the parts of the engine's gl_model.h that are used here */
enum { SURF_DRAWSKY = 4, SURF_DRAWTURB = 0x10, SURF_UNDERWATER = 0x80, SURF_NOT_IN_MESH = SURF_DRAWSKY | SURF_DRAWTURB | SURF_UNDERWATER };
enum { VERT_X, VERT_Y, VERT_Z, VERT_S, VERT_T, VERT_LIGHT_S, VERT_LIGHT_T, VERTEXSIZE };
typedef struct glpoly_s { struct glpoly_s *next, *chain; int numverts, flags; float (*verts)[VERTEXSIZE]; } glpoly_t;
typedef struct texture_s { char name[16]; unsigned width, height; int gl_texturenum; } texture_t;     /* 18 */
typedef struct msurface_s {
    int visframe; mplane_t *plane;
    int flags;                                  /* 08 */
    int firstedge, numedges;
    short texturemins[2], extents[2];           /* 14 */
    int light_s, light_t;
    glpoly_t *polys;                            /* 24 */
    struct msurface_s *texturechain;
    void *texinfo;                              /* 2C */
    int dlightframe, dlightbits;
    int lightmaptexturenum;                     /* 38 */
    byte _x3C[0x20];
} msurface_t;
struct model_s {
    char name[64];
    int needload, type, numframes, synctype, flags;
    vec3_t mins, maxs; float radius;            /* 54 */
    int firstmodelsurface, nummodelsurfaces;    /* 70 */
    byte _x78[0x3C];
    msurface_t *surfaces;                       /* B4 */
};
_Static_assert(sizeof(msurface_t) == 0x5C && __builtin_offsetof(msurface_t, polys) == 0x24 && __builtin_offsetof(struct model_s, surfaces) == 0xB4, "gl_model.h");
typedef struct { short position[3], w, st[2], lightmap[2]; } brushvertex_t;     /* quantized to -32767 .. 32767 between the bounds */
typedef struct { int firstIndex, numIndices, texture, lightmap; } brushbatch_t;
STD_VECTOR(brushvertex_t, BrushVertexVector);
STD_VECTOR(brushbatch_t, BrushBatchVector);
typedef struct {
    D3DVertexBuffer *vertexBuffer;
    D3DIndexBuffer *indexBuffer;
    float maxs[VERTEXSIZE], mins[VERTEXSIZE];   /* 08, 24 */
    int firstBatch, numBatches;                 /* 40: in g_brushBatches */
    bool_t complete;                            /* 48: FALSE: the model has water or sky surfaces that the mesh leaves out */
} brushmesh_t;
typedef struct { const model_t *model; brushmesh_t mesh; } brushmeshentry_t;
STD_VECTOR(brushmeshentry_t, BrushMeshVector);
_Static_assert(sizeof(brushvertex_t) == 0x10 && sizeof(brushbatch_t) == 0x10 && sizeof(brushmeshentry_t) == 0x50, "brush mesh");
GLOBAL(BrushBatchVector, g_brushBatches);       /* 56D594 */
GLOBAL(BrushMeshVector, g_brushMeshes);         /* 5693A4 */

/* ---- the world */
typedef struct { BrushVertexVector vertices; IndexVector indices; } worldmesh_t;     /* the surfaces with one texture and one lightmap */
typedef struct SurfaceNode { struct SurfaceNode *left, *parent, *right; msurface_t *surface; byte color, isnil; } SurfaceNode;     /* 0C, 10, 11 */
typedef struct LightmapNode { struct LightmapNode *left, *parent, *right; int lightmap; worldmesh_t mesh; byte color, isnil; } LightmapNode;   /* 0C, 10, 30, 31 */
typedef struct TextureNode { struct TextureNode *left, *parent, *right; int texture; StdTree lightmaps; byte color, isnil; } TextureNode;   /* 0C, 10, 1C, 1D */
_Static_assert(sizeof(worldmesh_t) == 0x20 && __builtin_offsetof(LightmapNode, isnil) == 0x31 && __builtin_offsetof(TextureNode, isnil) == 0x1D, "tree nodes");
typedef struct { SurfaceNode *node; bool_t inserted; } SurfaceSetResult;
GLOBAL(StdTree, g_worldMeshes);                 /* 569398: map<int texture, map<int lightmap, worldmesh_t>> */
GLOBAL(StdTree, g_worldSurfaces);               /* 5693C4: set<msurface_t *> */
GLOBAL(float, g_worldMaxs[VERTEXSIZE]); GLOBAL(float, g_worldMins[VERTEXSIZE]);   /* 552BCC, 552BE8 */

/* bytes of vertices and indices of the two kinds of meshes, for the statistics */
GLOBAL(int, g_studioVertexBytes); GLOBAL(int, g_studioIndexBytes); GLOBAL(int, g_brushVertexBytes); GLOBAL(int, g_brushIndexBytes);   /* 552BBC */

/* container functions (0x198B00-0x19DE7F) */
void IntVector_Resize(IntVector *self, unsigned count, int value);
void PtrVector_InsertN(void *self, void *pos, int count, const void *value);        /* also vector<int> */
void IntVector_InsertRange(IntVector *self, int *where, const int *first, const int *last, int tag);
void IndexVector_Reserve(IndexVector *self, unsigned count);
void IndexVector_PushBack(IndexVector *self, const void *value);                    /* the low half of an int or a short */
void StudioVertexVector_Reserve(StudioVertexVector *self, unsigned count);
void StudioVertexVector_PushBack(StudioVertexVector *self, const studiomeshvertex_t *value);
void StudioVertexKeyVector_PushBack(StudioVertexKeyVector *self, const studiovertexkey_t *value);
void StudioVertexKey_LowerBound(int **result, int *first, int *last, StudioVertexKeyVector *keys, const studiovertexkey_t *key);
void StudioBatchVector_PushBack(StudioBatchVector *self, const studiobatch_t *value);
void StudioMeshVector_InsertN(StudioMeshVector *self, studiomeshentry_t *where, int count, const studiomeshentry_t *value);
void StudioMesh_LowerBound(studiomeshentry_t **result, studiomeshentry_t *first, studiomeshentry_t *last, const studiomeshkey_t *key);
void StudioMesh_Sort(studiomeshentry_t *first, studiomeshentry_t *last, int ideal);
void BrushVertexVector_Reserve(BrushVertexVector *self, unsigned count);
void BrushVertexVector_PushBack(void *self, const void *value);                     /* any vector of 16-byte elements */
void *BrushMeshVector_Insert(BrushMeshVector *self, brushmeshentry_t **result, brushmeshentry_t *where, const brushmeshentry_t *value);
void BrushMesh_LowerBound(brushmeshentry_t **result, brushmeshentry_t *first, brushmeshentry_t *last, const model_t *const *key);
void *SurfaceSet_Find(StdTree *self, SurfaceNode **result, msurface_t *const *key);
void *SurfaceSet_Insert(StdTree *self, SurfaceSetResult *result, msurface_t *const *key);
void SurfaceSet_EraseSubtree(StdTree *self, SurfaceNode *node);
void *SurfaceSet_EraseRange(StdTree *self, SurfaceNode **result, SurfaceNode *first, SurfaceNode *last);
void *WorldMeshMap_EraseRange(StdTree *self, TextureNode **result, TextureNode *first, TextureNode *last);
StdTree *WorldMeshMap_At(StdTree *self, const int *texture);                        /* operator[]: adds a missing element */
worldmesh_t *LightmapMap_At(StdTree *self, const int *lightmap);

/* studio_mesh_c2.c */
void StudioMesh_ExpandBounds(const studiohdr_t *header, int bodypart, int model, studiomesh_t *mesh);
void StudioMesh_BuildModel(int bodypart, const studiohdr_t *header, int model, studiomesh_t *mesh, StudioVertexVector *vertices, IndexVector *indices, StudioVertexKeyVector *keys, const studiovertexkeyless_t *less, IntVector *sorted);
void StudioMesh_Build(const studiohdr_t *header);
bool_t StudioMesh_Draw(int bodypart, int model, const studiohdr_t *header);
/* brush_mesh_c2.c */
void BrushMesh_Build(model_t *model, brushmesh_t *mesh);
void BrushMesh_Precache(model_t *model);
int BrushMesh_Draw(cl_entity_t *ent);
void WorldMeshMap_dtor(StdTree *self);
void SurfaceSet_dtor(StdTree *self);
void WorldMesh_ExpandBounds(msurface_t *surf);
void WorldMesh_ClearSurfaces(void);
void WorldMesh_AddSurface(msurface_t *surf);
#endif
