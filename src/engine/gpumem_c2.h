/* gpumem_c2.h - book-keeping of the contiguous (GPU) memory: who allocated how much, for the console command gpu_mem_report */
#ifndef GPUMEM_C2_H
#define GPUMEM_C2_H
#include "mathlib.h"
typedef unsigned char byte;
void *malloc(unsigned size);
void free(void *p);
/* std::map<void *, unsigned>: the size of every live block (Visual C++ 7.1 red-black tree) */
typedef struct GpuMemNode { struct GpuMemNode *left, *parent, *right; unsigned memory, size; byte color, isnil; } GpuMemNode;
typedef struct { unsigned memory, size; } GpuMemPair;
typedef struct { GpuMemNode *node; byte inserted; } GpuMemMapResult;
typedef struct { int allocator; GpuMemNode *head; unsigned size; } GpuMemMap;
_Static_assert(sizeof(GpuMemNode) == 0x18, "GpuMemNode");
typedef struct {                /* one place in the source that allocates */
    const char *file;
    int line;
    unsigned usage, peak;       /* bytes */
    int count, total;           /* live blocks; allocations and frees so far, 0: this slot is free */
    GpuMemMap blocks;
} GpuMemSlot;
#define GPUMEM_SLOTS 100
typedef struct {
    int id;
    const char *name;
    unsigned peak, usage;
    int total, count;
    GpuMemSlot slots[GPUMEM_SLOTS];
} GpuMemCategory;
_Static_assert(sizeof(GpuMemSlot) == 0x24 && sizeof(GpuMemCategory) == 0xE28, "GpuMemCategory");
enum { GPUMEM_CONTIGUOUS, GPUMEM_TEXTURE, GPUMEM_COMPRESSED_TEXTURE, GPUMEM_CATEGORIES };
GLOBAL(GpuMemCategory, g_GpuMem[GPUMEM_CATEGORIES]);     /* 3820D0 */
typedef struct { unsigned Common, Data, Lock, Format, Size; } GpuTexture;        /* a Direct3D texture header */
#define TEXTURE_LEVELS(t) ((t)->Format >> 16 & 15)

void X_GpuMemAlloc(void *memory, const char *file, int line, int category, unsigned size);
void X_GpuMemFree(void *memory, unsigned size, int category);
int X_GpuMemSlotCompare(const GpuMemSlot *a, const GpuMemSlot *b);
void X_GpuMemReportCategory(int category);
void X_GpuMemReport_f(void);
void X_GpuMemTextureAlloc(GpuTexture *texture, const char *file, int line);
void X_GpuMemTextureLevelAlloc(GpuTexture *texture, int level, const char *file, int line);
void X_GpuMemTextureFree(GpuTexture *texture);
GpuMemSlot *GpuMemSlot_Construct(GpuMemSlot *self);
void GpuMemSlot_Destruct(GpuMemSlot *self);
void GpuMemCategory_Destruct(GpuMemCategory *self);
/* gpumem_map_c2.c */
unsigned *GpuMemMap_At(GpuMemMap *self, const unsigned *memory);
GpuMemNode **GpuMemMap_Find(GpuMemMap *self, GpuMemNode **result, const unsigned *memory);
GpuMemNode **GpuMemMap_InsertHint(GpuMemMap *self, GpuMemNode **result, GpuMemNode *hint, const GpuMemPair *value);
GpuMemMapResult *GpuMemMap_Insert(GpuMemMap *self, GpuMemMapResult *result, const GpuMemPair *value);
GpuMemNode **GpuMemMap_EraseRange(GpuMemMap *self, GpuMemNode **result, GpuMemNode *first, GpuMemNode *last);
void GpuMemMap_EraseSubtree(GpuMemMap *self, GpuMemNode *node);
void GpuMemMap_RotateLeft(GpuMemMap *self, GpuMemNode *node);
GpuMemNode *GpuMemMap_BuyNode(GpuMemNode *left, GpuMemNode *parent, GpuMemNode *right, const GpuMemPair *value, byte color);
GpuMemNode *GpuMemMap_BuyHead(void);
void GpuMemMap_Decrement(GpuMemNode **it);
/* the methods in the next range (the linker folded them with those of the other maps from pointer to pointer) */
GpuMemNode **GpuMemMap_InsertAt(GpuMemMap *self, GpuMemNode **result, byte addLeft, GpuMemNode *where, const GpuMemPair *value);   /* 0C55E0 */
GpuMemNode **GpuMemMap_Erase(GpuMemMap *self, GpuMemNode **result, GpuMemNode *node);                                           /* 0C52E0 */
void GpuMemMap_Increment(GpuMemNode **it);                                                                                  /* 0C5900 */
#endif
