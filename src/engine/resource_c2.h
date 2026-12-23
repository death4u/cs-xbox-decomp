#ifndef RESOURCE_C2_H
#define RESOURCE_C2_H
/* resource_c2.h - packed resources (.xpr files): textures that are ready for the graphics chip, found by name */
#include "../ui/xboxui_client_c2.h"
#include "d3d_types_c2.h"
typedef unsigned char bool_t;
/* std::map and std::multimap of Visual C++ 7.1: a red-black tree */
enum { TREE_RED, TREE_BLACK };
typedef struct { int allocator; void *head; unsigned size; } StdTree;
typedef struct NameMapNode_s { struct NameMapNode_s *left, *parent, *right; const char *name; void *value; byte color, isnil; } NameMapNode;
typedef struct { const char *name; void *value; } NameMapPair;
typedef struct { NameMapNode *node; byte inserted; } NameMapResult;
_Static_assert(sizeof(NameMapNode) == 0x18, "NameMapNode");
NameMapNode *NameMap_BuyHead(void);
void NameMap_Increment(NameMapNode **it);
NameMapNode **NameMap_Erase(StdTree *self, NameMapNode **result, NameMapNode *node);
NameMapNode **NameMap_InsertAt(StdTree *self, NameMapNode **result, byte addLeft, NameMapNode *where, const NameMapPair *value);
void NameMap_EraseSubtree(StdTree *self, NameMapNode *node);
void *NameMap_EraseRange(StdTree *self, NameMapNode **result, NameMapNode *first, NameMapNode *last);
/* 0B1BB0: insert by address of the name; the linker folded it with the map of the GPU memory report */
NameMapResult *GpuMemMap_Insert(StdTree *self, NameMapResult *result, const NameMapPair *value);
#define NameMap_Begin(map) (((NameMapNode *)(map)->head)->left)
static inline void NameMap_Construct(StdTree *self)
{
    NameMapNode *head = NameMap_BuyHead();
    self->head = head;
    head->isnil = TRUE;
    head->left = head->parent = head->right = head;
    self->size = 0;
}

/* CXBPackedResource of the XDK samples (xbresource.cpp), with archives and a buffer from outside added */
typedef struct { const char *name; unsigned offset; } XBRESOURCE;       /* offset into the headers */
typedef struct {
    byte *m_pSysMemData;                        /* headers of the textures */
    int m_dwSysMemDataSize;
    byte *m_pVidMemData;                        /* texels */
    unsigned m_dwVidMemDataSize;
    byte m_bCallerMemory;                       /* m_pVidMemData belongs to somebody else */
    XBRESOURCE *m_pResourceTags;                /* sorted by name, the last one has no name */
    int m_dwNumResourceTags;
} CXBPackedResource;
_Static_assert(sizeof(CXBPackedResource) == 0x1C, "CXBPackedResource");
int CXBPackedResource_Create(CXBPackedResource *self, unsigned bufferSize, const char *name, byte *buffer, int tagCount, XBRESOURCE *tags);
void CXBPackedResource_Destroy(CXBPackedResource *self);
void CXBPackedResource_Destruct(CXBPackedResource *self);
D3DResource *CXBPackedResource_GetData(const CXBPackedResource *self, const char *name);

/* all resources that are loaded, and (when the cvar cl_exportprecaches is set) lists of what a map uses */
typedef struct { int allocator; char **begin, **end, **capacity; } StringVector;
typedef struct {
    byte m_x0;
    int m_x4;
    StdTree m_x8, m_x14;                        /* unused */
    StdTree resources;                          /* 20: file name -> CXBPackedResource */
    StdTree m_x2C;                              /* unused */
    StringVector models;                        /* 38 */
    StringVector items;                         /* 48 */
} ExportPrecacheList;
_Static_assert(__builtin_offsetof(ExportPrecacheList, resources) == 0x20 && __builtin_offsetof(ExportPrecacheList, items) == 0x48, "ExportPrecacheList");
GLOBAL(ExportPrecacheList, g_ExportPrecacheList);       /* 553E78 */
D3DResource *ExportPrecacheList_Find(ExportPrecacheList *self, const char *name);
void ExportPrecacheList_Free(ExportPrecacheList *self, CXBPackedResource *resource);
void ExportPrecacheList_Unload(ExportPrecacheList *self, const char *fileName);
CXBPackedResource *ExportPrecacheList_Load(ExportPrecacheList *self, const char *fileName, byte *buffer, unsigned bufferSize);
void ExportPrecacheList_AddModel(ExportPrecacheList *self, const char *name);
void ExportPrecacheList_Add(ExportPrecacheList *self, const char *name);
#endif
