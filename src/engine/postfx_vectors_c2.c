/* postfx_vectors_c2.c - the std::vector instances of the post effects (Visual C++ 7.1 library code, decompiled from default.xbe) */
#include "postfx_c2.h"
/* 0C2300: IntVector_InsertN */
/* 0C2550: IntVector_CopyBackward */
#define T int
#define VECTOR IntVector
#define FN(name) IntVector_##name
#include "../dlls/stl_vector_c2.inc"

/* 0C2230: IntVector_PushBack */
void IntVector_PushBack(IntVector *self, const int *value)
{
    if (IntVector_Size(self) < IntVector_Capacity(self)) {
        IntVector_UninitializedFillN(self->end, 1, value);
        self->end++;
    } else {
        IntVector_InsertN(self, self->end, 1, value);
    }
}

/* 0C2570: StageValuesVector_Copy (std::copy) */
StageValues *StageValuesVector_Copy(const StageValues *first, const StageValues *last, StageValues *to)
{
    for (; first != last; first++, to++) *to = *first;
    return to;
}

/* 0C2290: StageValuesVector_Resize */
void StageValuesVector_Resize(StageValuesVector *self, int count, StageValues value)
{
    unsigned size = self->begin ? self->end - self->begin : 0;
    if (size < (unsigned)count)
        /* a brushvertex_t has the same size: the linker folded the functions */
        BrushVertexVector_InsertN((BrushVertexVector *)self, (brushvertex_t *)self->end, count - size, (const brushvertex_t *)&value);
    else if ((unsigned)count < size) self->end = StageValuesVector_Copy(self->end, self->end, self->begin + count);     /* erase */
}
