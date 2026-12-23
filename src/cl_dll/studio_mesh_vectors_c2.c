/* studio_mesh_vectors_c2.c - the std::vector and std::sort instances of the Xbox mesh builder (Visual C++ 7.1 library code, decompiled
 * from default.xbe) */
#include "studio_mesh_c2.h"

/* --- triangle indices */
/* 19A560: IndexVector_InsertN */
/* 19D930: IndexVector_UninitializedCopy */
#define T unsigned short
#define VECTOR IndexVector
#define FN(name) IndexVector_##name
#include "stl_vector_c2.inc"

/* --- packed studio vertices */
/* 19A760: StudioVertexVector_InsertN */
/* 19C910: StudioVertexVector_Fill */
/* 19C940: StudioVertexVector_CopyBackward */
/* 19CF60: StudioVertexVector_UninitializedFillN */
/* 19D960: StudioVertexVector_UninitializedCopy */
#define T studiomeshvertex_t
#define VECTOR StudioVertexVector
#define FN(name) StudioVertexVector_##name
#include "stl_vector_c2.inc"

/* 19D780: StudioVertexVector_UninitializedCopyConst (the same for const iterators) */
studiomeshvertex_t *StudioVertexVector_UninitializedCopyConst(const studiomeshvertex_t *first, const studiomeshvertex_t *last, studiomeshvertex_t *dest)
{
    for (; first != last; first++, dest++)
        if (dest) *dest = *first;
    return dest;
}

/* --- packed brush vertices */
/* 19A9F0: BrushVertexVector_InsertN */
/* 0C25A0: BrushVertexVector_Fill */
/* 19C970: BrushVertexVector_CopyBackward */
/* 19D7C0: BrushVertexVector_UninitializedCopy */
#define T brushvertex_t
#define VECTOR BrushVertexVector
#define FN(name) BrushVertexVector_##name
#include "stl_vector_c2.inc"

/* 19AC30: BrushVertexVector_CopyConstruct */
BrushVertexVector *BrushVertexVector_CopyConstruct(BrushVertexVector *self, const BrushVertexVector *from)
{
    unsigned size = BrushVertexVector_Size(from);
    self->begin = self->end = self->capacity = NULL;
    if (size) {
        self->begin = self->end = malloc(size * sizeof(brushvertex_t));
        self->capacity = self->begin + size;
        self->end = BrushVertexVector_UninitializedCopy(from->begin, from->end, self->begin);
    }
    return self;
}

/* --- draw calls of studio models */
/* 19B460: StudioBatchVector_InsertN */
/* 19C9A0: StudioBatchVector_Fill */
/* 19CF90: StudioBatchVector_UninitializedFillN */
/* 19D050: StudioBatchVector_CopyBackward */
/* 19D8B0: StudioBatchVector_UninitializedCopy */
#define T studiobatch_t
#define VECTOR StudioBatchVector
#define FN(name) StudioBatchVector_##name
#include "stl_vector_c2.inc"

/* 19D800: StudioBatchVector_UninitializedCopyConst (the same for const iterators) */
studiobatch_t *StudioBatchVector_UninitializedCopyConst(const studiobatch_t *first, const studiobatch_t *last, studiobatch_t *dest)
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
#define T studiovertexkey_t
#define FN(name) StudioVertexKeyVector_##name
#include "stl_range_c2.inc"

static bool StudioVertexKey_Less(const studiovertexkey_t *a, const studiovertexkey_t *b)
{
    if (a->vert.vertindex != b->vert.vertindex) return a->vert.vertindex < b->vert.vertindex;
    if (a->vert.normindex != b->vert.normindex) return a->vert.normindex < b->vert.normindex;
    if (a->vert.s != b->vert.s) return a->vert.s < b->vert.s;
    if (a->vert.t != b->vert.t) return a->vert.t < b->vert.t;
    if (a->texture != b->texture) return a->texture < b->texture;
    return a->bone < b->bone;
}

/* 19CA60: StudioVertexKey_LowerBound - [first, last) are indices into keys, sorted by what they point to; the first one not less than key */
void StudioVertexKey_LowerBound(int **result, int *first, int *last, StudioVertexKeyVector *keys, const studiovertexkey_t *key)
{
    for (int count = last - first; count > 0;) {
        int half = count / 2;
        if (StudioVertexKey_Less(&keys->begin[first[half]], key)) {
            first += half + 1;
            count -= half + 1;
        } else {
            count = half;
        }
    }
    *result = first;
}

/* --- vector of ints */
/* 19C830: IntVector_Copy */
int *IntVector_Copy(const int *first, const int *last, int *dest)
{
    unsigned count = last - first;
    return (int *)memmove(dest, first, count * sizeof(int)) + count;
}

/* 19CB10: IntVector_InsertRange */
void IntVector_InsertRange(IntVector *self, int *pos, const int *first, const int *last, int tag)
{
    unsigned count = last - first, size = self->begin ? self->end - self->begin : 0;
    unsigned capacity = self->begin ? self->capacity - self->begin : 0;
    if (count == 0) return;
    if (capacity < size + count) {
        capacity = 0x3FFFFFFF - capacity / 2 < capacity ? 0 : capacity + capacity / 2;
        if (capacity < size + count) capacity = size + count;
        int *storage = malloc(capacity * sizeof(int));
        int *hole = IntVector_Copy(self->begin, pos, storage);
        IntVector_Copy(first, last, hole);
        IntVector_Copy(pos, self->end, hole + count);
        if (self->begin) free(self->begin);
        self->capacity = storage + capacity;
        self->end = storage + size + count;
        self->begin = storage;
    } else {
        IntVector_Copy(pos, self->end, pos + count);
        IntVector_Copy(first, last, pos);
        self->end += count;
    }
}

/* --- the studio model table */
/* 19C850: StudioMeshVector_Fill */
/* 19C870: StudioMeshVector_CopyBackward */
/* 19D010: StudioMeshVector_UninitializedFillN */
/* 19D850: StudioMeshVector_UninitializedCopy */
#define T studiomeshentry_t
#define FN(name) StudioMeshVector_##name
#include "stl_range_c2.inc"

static bool StudioMesh_Less(const studiomeshkey_t *a, const studiomeshkey_t *b)
{
    if (a->bodypart != b->bodypart) return a->bodypart < b->bodypart;
    if (a->model != b->model) return a->model < b->model;
    return a->header < b->header;
}

/* 19CD00: StudioMesh_LowerBound */
void StudioMesh_LowerBound(studiomeshentry_t **result, studiomeshentry_t *first, studiomeshentry_t *last, const studiomeshkey_t *key)
{
    for (int count = last - first; count > 0;) {
        int half = count / 2;
        if (StudioMesh_Less(&first[half].key, key)) {
            first += half + 1;
            count -= half + 1;
        } else {
            count = half;
        }
    }
    *result = first;
}

/* 19CD90: StudioMesh_Sort */
/* 19D090: StudioMesh_Partition */
/* 19D670: StudioMesh_SortHeap */
/* 19D6C0: StudioMesh_InsertionSort */
/* 19D990: StudioMesh_Median */
/* 19DA30: StudioMesh_MakeHeap */
/* 19DAA0: StudioMesh_Median3 */
/* 19DB30: StudioMesh_AdjustHeap */
/* 19DCC0: StudioMesh_PushHeap */
/* 19DD40: StudioMesh_Rotate */
#define T studiomeshentry_t
#define LESS(a, b) StudioMesh_Less(&(a)->key, &(b)->key)
#define FN(name) StudioMesh_##name
#define STL_SORT_WITH_INTROSORT
#include "stl_sort_c2.inc"

/* 19DBE0: StudioMesh_PopHeap - the greatest element goes to the end, the rest stays a heap */
void StudioMesh_PopHeap(studiomeshentry_t *first, studiomeshentry_t *last)
{
    studiomeshentry_t value = last[-1];
    last[-1] = *first;
    StudioMesh_AdjustHeap(first, 0, last - 1 - first, value);
}

/* 19DC50: StudioMesh_IterSwap */
void StudioMesh_IterSwap(studiomeshentry_t *a, studiomeshentry_t *b)
{
    studiomeshentry_t t = *a;
    *a = *b;
    *b = t;
}

/* --- the brush model table */
/* 19C890: BrushMeshVector_Fill */
/* 19C8B0: BrushMeshVector_CopyBackward */
/* 19D030: BrushMeshVector_UninitializedFillN */
/* 19D880: BrushMeshVector_UninitializedCopy */
#define T brushmeshentry_t
#define FN(name) BrushMeshVector_##name
#include "stl_range_c2.inc"

/* 19CEC0: BrushMesh_LowerBound */
void BrushMesh_LowerBound(brushmeshentry_t **result, brushmeshentry_t *first, brushmeshentry_t *last, const model_t *const *key)
{
    for (int count = last - first; count > 0;) {
        int half = count / 2;
        if (first[half].model < *key) {
            first += half + 1;
            count -= half + 1;
        } else {
            count = half;
        }
    }
    *result = first;
}
