/* career_stl_c2.c - the C++ library templates that the career mode and the player code use: std::vector of maps, map sets and
   characters, std::sort of characters and of scored items (decompiled from default.xbe) */
#include "career_manager_c2.h"

/* 126160: ScoredItem_UninitializedCopy */
ScoredItem *ScoredItem_UninitializedCopy(ScoredItem *first, ScoredItem *last, ScoredItem *dest)
{
    for (; first != last; first++, dest++)
        if (dest) *dest = *first;
    return dest;
}

/* std::sort of ScoredItem, highest score first */
/* 1260A0: ScoredItemSort_SortHeap */
/* 1260F0: ScoredItemSort_InsertionSort */
/* 126180: ScoredItemSort_Median */
/* 126210: ScoredItemSort_MakeHeap */
/* 126260: ScoredItemSort_Median3 */
/* 1262D0: ScoredItemSort_AdjustHeap */
/* 126340: ScoredItemSort_PushHeap */
/* 1263A0: ScoredItemSort_Rotate */
#define T ScoredItem
#define LESS(a, b) ((a)->score > (b)->score)
#define FN(name) ScoredItemSort_##name
#include "stl_sort_c2.inc"

/* 1264D0: CareerCharacter_Less (the most expensive first, then by name) */
unsigned char CareerCharacter_Less(const CCareerCharacter *a, const CCareerCharacter *b)
{
    if (a->m_points != b->m_points) return a->m_points > b->m_points;
    return strcmp_(a->m_name, b->m_name) < 0;
}

/* std::sort of CCareerCharacter */
/* 1287B0: CareerCharacterSort_Sort */
/* 1289B0: CareerCharacterSort_Partition */
/* 128F00: CareerCharacterSort_SortHeap */
/* 128F70: CareerCharacterSort_InsertionSort */
/* 129190: CareerCharacterSort_Median */
/* 129220: CareerCharacterSort_MakeHeap */
/* 129280: CareerCharacterSort_Median3 */
/* 129350: CareerCharacterSort_AdjustHeap */
/* 129440: CareerCharacterSort_PushHeap */
/* 1294F0: CareerCharacterSort_Rotate */
#define T CCareerCharacter
#define LESS(a, b) CareerCharacter_Less(a, b)
#define FN(name) CareerCharacterSort_##name
#define STL_SORT_WITH_INTROSORT
#include "stl_sort_c2.inc"

/* std::vector<CCareerCharacter> */
/* 128350: CareerCharacterVector_InsertN */
/* 128610: CareerCharacterVector_Fill */
/* 128630: CareerCharacterVector_CopyBackward */
/* 128930: CareerCharacterVector_UninitializedFillN */
/* 129160: CareerCharacterVector_UninitializedCopy */
#define T CCareerCharacter
#define VECTOR CareerCharacterVector
#define FN(name) CareerCharacterVector_##name
#include "stl_vector_c2.inc"

/* 127CF0: CareerCharacterVector_PushBack */
void CareerCharacterVector_PushBack(CareerCharacterVector *self, const CCareerCharacter *value)
{
    if (CareerCharacterVector_Size(self) < CareerCharacterVector_Capacity(self)) {
        CareerCharacterVector_UninitializedFillN(self->end, 1, value);
        self->end++;
    } else {
        CareerCharacterVector_InsertN(self, self->end, 1, value);
    }
}

/* 127D50: CareerCharacterVector_Erase */
CCareerCharacter **CareerCharacterVector_Erase(CareerCharacterVector *self, CCareerCharacter **result, CCareerCharacter *pos)
{
    for (CCareerCharacter *next = pos + 1; next != self->end; next++) next[-1] = *next;
    self->end--;
    *result = pos;
    return result;
}

/* std::vector<CCareerMap> */
/* 127E00: CareerMapVector_InsertN */
/* 128580: CareerMapVector_Fill */
/* 1285A0: CareerMapVector_CopyBackward */
/* 128880: CareerMapVector_UninitializedFillN */
/* 1290A0: CareerMapVector_UninitializedCopy */
#define T CCareerMap
#define VECTOR CareerMapVector
#define FN(name) CareerMapVector_##name
#include "stl_vector_c2.inc"

/* 129070: CareerMapVector_UninitializedCopyConst (the same for const iterators) */
CCareerMap *CareerMapVector_UninitializedCopyConst(const CCareerMap *first, const CCareerMap *last, CCareerMap *dest)
{
    for (; first != last; first++, dest++)
        if (dest) *dest = *first;
    return dest;
}

/* 128990: CareerMapVector_Copy */
CCareerMap *CareerMapVector_Copy(const CCareerMap *first, const CCareerMap *last, CCareerMap *dest)
{
    for (; first != last; first++, dest++) *dest = *first;
    return dest;
}

/* 127D90: CareerMapVector_Insert */
CCareerMap **CareerMapVector_Insert(CareerMapVector *self, CCareerMap **result, CCareerMap *pos, const CCareerMap *value)
{
    int index = CareerMapVector_Size(self) ? pos - self->begin : 0;
    CareerMapVector_InsertN(self, pos, 1, value);
    *result = self->begin + index;
    return result;
}

/* 127C20: CareerMapVector_PushBack */
void CareerMapVector_PushBack(CareerMapVector *self, const CCareerMap *value)
{
    if (CareerMapVector_Size(self) < CareerMapVector_Capacity(self)) {
        CareerMapVector_UninitializedFillN(self->end, 1, value);
        self->end++;
    } else {
        CCareerMap *where;
        CareerMapVector_Insert(self, &where, self->end, value);
    }
}

static void CareerMapVector_Free(CareerMapVector *self)
{
    if (self->begin) free(self->begin);
    self->begin = self->end = self->capacity = NULL;
}

/* 127B60: CareerMapVector_CopyConstruct */
CareerMapVector *CareerMapVector_CopyConstruct(const CareerMapVector *source, CareerMapVector *self)
{
    unsigned size = CareerMapVector_Size(source);
    self->begin = self->end = self->capacity = NULL;
    if (size != 0) {
        self->begin = self->end = malloc(size * sizeof(CCareerMap));
        self->capacity = self->begin + size;
        self->end = CareerMapVector_UninitializedCopyConst(source->begin, source->end, self->begin);
    }
    return self;
}

/* 128650: CareerMapVector_Assign (operator=) */
CareerMapVector *CareerMapVector_Assign(CareerMapVector *self, const CareerMapVector *source)
{
    if (self == source) return self;
    unsigned size = CareerMapVector_Size(source);
    if (size == 0) {
        CareerMapVector_Free(self);
    } else if (size <= CareerMapVector_Size(self)) {
        CareerMapVector_Copy(source->begin, source->end, self->begin);
        self->end = self->begin + size;
    } else if (size <= CareerMapVector_Capacity(self)) {
        CCareerMap *mid = source->begin + CareerMapVector_Size(self);
        CareerMapVector_Copy(source->begin, mid, self->begin);
        self->end = CareerMapVector_UninitializedCopy(mid, source->end, self->end);
    } else {
        CareerMapVector_Free(self);
        self->begin = self->end = malloc(size * sizeof(CCareerMap));
        self->capacity = self->begin + size;
        self->end = CareerMapVector_UninitializedCopy(source->begin, source->end, self->begin);
    }
    return self;
}

/* 1285C0: CareerMapSetVector_Fill */
void CareerMapSetVector_Fill(CareerMapVector *first, CareerMapVector *last, const CareerMapVector *value)
{
    for (; first != last; first++) CareerMapVector_Assign(first, value);
}

/* 1285E0: CareerMapSetVector_CopyBackward */
CareerMapVector *CareerMapSetVector_CopyBackward(CareerMapVector *first, CareerMapVector *last, CareerMapVector *destEnd)
{
    while (last != first) CareerMapVector_Assign(--destEnd, --last);
    return destEnd;
}

/* 1288A0: CareerMapSetVector_UninitializedFillN */
void CareerMapSetVector_UninitializedFillN(CareerMapVector *dest, unsigned count, const CareerMapVector *value)
{
    for (; count > 0; count--, dest++)
        if (dest) CareerMapVector_CopyConstruct(value, dest);
}

/* 1290D0: CareerMapSetVector_UninitializedCopy */
CareerMapVector *CareerMapSetVector_UninitializedCopy(const CareerMapVector *first, const CareerMapVector *last, CareerMapVector *dest)
{
    for (; first != last; first++, dest++)
        if (dest) CareerMapVector_CopyConstruct(first, dest);
    return dest;
}

/* 128950: CareerMapSetVector_DestroyRange */
void CareerMapSetVector_DestroyRange(CareerMapVector *first, CareerMapVector *last)
{
    for (; first != last; first++) CareerMapVector_Free(first);
}

/* 127CB0: CareerMapSetVector_Destroy */
void CareerMapSetVector_Destroy(CareerMapSetVector *self)
{
    if (self->begin) {
        CareerMapSetVector_DestroyRange(self->begin, self->end);
        if (self->begin) free(self->begin);
    }
    self->begin = self->end = self->capacity = NULL;
}

/* 1280B0: CareerMapSetVector_InsertN */
void CareerMapSetVector_InsertN(CareerMapSetVector *self, CareerMapVector *pos, unsigned count, const CareerMapVector *value)
{
    CareerMapVector copy;
    CareerMapVector_CopyConstruct(value, &copy);
    unsigned capacity = self->begin ? self->capacity - self->begin : 0;
    unsigned size = self->begin ? self->end - self->begin : 0;
    if (count == 0) {
        /* nothing to insert */
    } else if (capacity < size + count) {
        capacity = 0xFFFFFFF - capacity / 2 < capacity ? 0 : capacity + capacity / 2;
        if (capacity < size + count) capacity = size + count;
        CareerMapVector *storage = malloc(capacity * sizeof(CareerMapVector));
        CareerMapVector *hole = CareerMapSetVector_UninitializedCopy(self->begin, pos, storage);
        CareerMapSetVector_UninitializedFillN(hole, count, &copy);
        CareerMapSetVector_UninitializedCopy(pos, self->end, hole + count);
        if (self->begin) {
            CareerMapSetVector_DestroyRange(self->begin, self->end);
            if (self->begin) free(self->begin);
        }
        self->capacity = storage + capacity;
        self->end = storage + size + count;
        self->begin = storage;
    } else if ((unsigned)(self->end - pos) < count) {
        CareerMapSetVector_UninitializedCopy(pos, self->end, pos + count);
        CareerMapSetVector_UninitializedFillN(self->end, count - (self->end - pos), &copy);
        self->end += count;
        CareerMapSetVector_Fill(pos, self->end - count, &copy);
    } else {
        CareerMapVector *end = self->end;
        self->end = CareerMapSetVector_UninitializedCopy(end - count, end, end);
        CareerMapSetVector_CopyBackward(pos, end - count, end);
        CareerMapSetVector_Fill(pos, pos + count, &copy);
    }
    if (copy.begin) free(copy.begin);
}
