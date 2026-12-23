/* studio_mesh_vectors_c2.c - the std::vector and std::sort instances of the Xbox mesh builder (Visual C++ 7.1 library code, decompiled
 * from default.xbe) */
#include "studio_mesh_stl_c2.h"

/* --- triangle indices */
/* 19A560: IndexVector_InsertN */
/* 19D930: IndexVector_UninitializedCopy */
#define T short
#define VECTOR IndexVector
#define FN(name) IndexVector_##name
#include "stl_vector_c2.inc"

/* --- packed studio vertices */
/* 19A760: StudioVertexVector_InsertN */
/* 19C910: StudioVertexVector_Fill */
/* 19C940: StudioVertexVector_CopyBackward */
/* 19CF60: StudioVertexVector_UninitializedFillN */
/* 19D960: StudioVertexVector_UninitializedCopy */
#define T StudioVertex
#define VECTOR StudioVertexVector
#define FN(name) StudioVertexVector_##name
#include "stl_vector_c2.inc"

/* 19D780: StudioVertexVector_UninitializedCopyConst (the same for const iterators) */
StudioVertex *StudioVertexVector_UninitializedCopyConst(const StudioVertex *first, const StudioVertex *last, StudioVertex *dest)
{
    for (; first != last; first++, dest++)
        if (dest) *dest = *first;
    return dest;
}

/* --- packed brush vertices */
/* 19A9F0: BrushVertexVector_InsertN */
/* 19C970: BrushVertexVector_CopyBackward */
/* 19D7C0: BrushVertexVector_UninitializedCopy */
#define T BrushVertex
#define VECTOR BrushVertexVector
#define FN(name) BrushVertexVector_##name
#include "stl_vector_c2.inc"

/* 19AC30: BrushVertexVector_CopyConstruct */
BrushVertexVector *BrushVertexVector_CopyConstruct(BrushVertexVector *self, const BrushVertexVector *from)
{
    unsigned size = BrushVertexVector_Size(from);
    self->begin = self->end = self->capacity = NULL;
    if (size) {
        self->begin = self->end = malloc(size * sizeof(BrushVertex));
        self->capacity = self->begin + size;
        self->end = BrushVertexVector_UninitializedCopy(from->begin, from->end, self->begin);
    }
    return self;
}

/* --- draw calls of studio models */
/* 19B460: MeshPartVector_InsertN */
/* 19C9A0: MeshPartVector_Fill */
/* 19CF90: MeshPartVector_UninitializedFillN */
/* 19D050: MeshPartVector_CopyBackward */
/* 19D8B0: MeshPartVector_UninitializedCopy */
#define T MeshPart
#define VECTOR MeshPartVector
#define FN(name) MeshPartVector_##name
#include "stl_vector_c2.inc"

/* 19D800: MeshPartVector_UninitializedCopyConst (the same for const iterators) */
MeshPart *MeshPartVector_UninitializedCopyConst(const MeshPart *first, const MeshPart *last, MeshPart *dest)
{
    for (; first != last; first++, dest++)
        if (dest) *dest = *first;
    return dest;
}

/* --- vertices before packing */
/* 19C8D0: StudioVertexKeyVector_Fill */
/* 19CF20: StudioVertexKeyVector_UninitializedFillN */
/* 19CFD0: StudioVertexKeyVector_CopyBackward */
/* 19D8F0: StudioVertexKeyVector_UninitializedCopy */
#define T StudioVertexKey
#define FN(name) StudioVertexKeyVector_##name
#include "stl_range_c2.inc"

static bool StudioVertexKey_Less(const StudioVertexKey *a, const StudioVertexKey *b)
{
    if (a->vertex != b->vertex) return a->vertex < b->vertex;
    if (a->normal != b->normal) return a->normal < b->normal;
    if (a->s != b->s) return a->s < b->s;
    if (a->t != b->t) return a->t < b->t;
    if (a->bone != b->bone) return a->bone < b->bone;
    return a->vertexBone < b->vertexBone;
}

/* 19CA60: StudioVertexKey_LowerBound - [first, last) are indices into keys, sorted by what they point to; the first one not less than value */
int **StudioVertexKey_LowerBound(int **result, int *first, int *last, const StudioVertexKeyVector *keys, const StudioVertexKey *value)
{
    for (int count = last - first; count > 0;) {
        int half = count / 2;
        if (StudioVertexKey_Less(&keys->begin[first[half]], value)) {
            first += half + 1;
            count -= half + 1;
        } else {
            count = half;
        }
    }
    *result = first;
    return result;
}

/* --- vector of ints */
/* 19C830: MeshIntVector_Copy */
int *MeshIntVector_Copy(const int *first, const int *last, int *dest)
{
    unsigned count = last - first;
    return (int *)memmove(dest, first, count * sizeof(int)) + count;
}

/* 19CB10: MeshIntVector_InsertRange */
void MeshIntVector_InsertRange(MeshIntVector *self, int *pos, const int *first, const int *last, int unused)
{
    unsigned count = last - first, size = self->begin ? self->end - self->begin : 0;
    unsigned capacity = self->begin ? self->capacity - self->begin : 0;
    if (count == 0) return;
    if (capacity < size + count) {
        capacity = 0x3FFFFFFF - capacity / 2 < capacity ? 0 : capacity + capacity / 2;
        if (capacity < size + count) capacity = size + count;
        int *storage = malloc(capacity * sizeof(int));
        int *hole = MeshIntVector_Copy(self->begin, pos, storage);
        MeshIntVector_Copy(first, last, hole);
        MeshIntVector_Copy(pos, self->end, hole + count);
        if (self->begin) free(self->begin);
        self->capacity = storage + capacity;
        self->end = storage + size + count;
        self->begin = storage;
    } else {
        MeshIntVector_Copy(pos, self->end, pos + count);
        MeshIntVector_Copy(first, last, pos);
        self->end += count;
    }
}

/* --- the studio model table */
/* 19C850: StudioMeshEntryVector_Fill */
/* 19C870: StudioMeshEntryVector_CopyBackward */
/* 19D010: StudioMeshEntryVector_UninitializedFillN */
/* 19D850: StudioMeshEntryVector_UninitializedCopy */
#define T StudioMeshEntry
#define FN(name) StudioMeshEntryVector_##name
#include "stl_range_c2.inc"

static bool StudioMeshEntry_Less(const StudioMeshEntry *a, const StudioMeshEntry *b)
{
    if (a->bodypart != b->bodypart) return a->bodypart < b->bodypart;
    if (a->model != b->model) return a->model < b->model;
    return a->header < b->header;
}

/* 19CD00: StudioMeshEntry_LowerBound */
StudioMeshEntry **StudioMeshEntry_LowerBound(StudioMeshEntry **result, StudioMeshEntry *first, StudioMeshEntry *last, const StudioMeshEntry *value)
{
    for (int count = last - first; count > 0;) {
        int half = count / 2;
        if (StudioMeshEntry_Less(&first[half], value)) {
            first += half + 1;
            count -= half + 1;
        } else {
            count = half;
        }
    }
    *result = first;
    return result;
}

/* 19CD90: StudioMeshEntrySort_Sort */
/* 19D090: StudioMeshEntrySort_Partition */
/* 19D670: StudioMeshEntrySort_SortHeap */
/* 19D6C0: StudioMeshEntrySort_InsertionSort */
/* 19D990: StudioMeshEntrySort_Median */
/* 19DA30: StudioMeshEntrySort_MakeHeap */
/* 19DAA0: StudioMeshEntrySort_Median3 */
/* 19DB30: StudioMeshEntrySort_AdjustHeap */
/* 19DCC0: StudioMeshEntrySort_PushHeap */
/* 19DD40: StudioMeshEntrySort_Rotate */
#define T StudioMeshEntry
#define LESS(a, b) StudioMeshEntry_Less(a, b)
#define FN(name) StudioMeshEntrySort_##name
#define STL_SORT_WITH_INTROSORT
#include "stl_sort_c2.inc"

/* 19DBE0: StudioMeshEntrySort_PopHeap - the greatest element goes to the end, the rest stays a heap */
void StudioMeshEntrySort_PopHeap(StudioMeshEntry *first, StudioMeshEntry *last)
{
    StudioMeshEntry value = last[-1];
    last[-1] = *first;
    StudioMeshEntrySort_AdjustHeap(first, 0, last - 1 - first, value);
}

/* 19DC50: StudioMeshEntry_Swap */
void StudioMeshEntry_Swap(StudioMeshEntry *a, StudioMeshEntry *b)
{
    StudioMeshEntry t = *a;
    *a = *b;
    *b = t;
}

/* --- the brush model table */
/* 19C890: BrushMeshEntryVector_Fill */
/* 19C8B0: BrushMeshEntryVector_CopyBackward */
/* 19D030: BrushMeshEntryVector_UninitializedFillN */
/* 19D880: BrushMeshEntryVector_UninitializedCopy */
#define T BrushMeshEntry
#define FN(name) BrushMeshEntryVector_##name
#include "stl_range_c2.inc"

/* 19CEC0: BrushMeshEntry_LowerBound */
BrushMeshEntry **BrushMeshEntry_LowerBound(BrushMeshEntry **result, BrushMeshEntry *first, BrushMeshEntry *last, const BrushMeshEntry *value)
{
    for (int count = last - first; count > 0;) {
        int half = count / 2;
        if (first[half].model < value->model) {
            first += half + 1;
            count -= half + 1;
        } else {
            count = half;
        }
    }
    *result = first;
    return result;
}
