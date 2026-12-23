/* spot_vector_c2.c - std::vector< std::pair<float, CBaseEntity *> > and std::sort with a "greater" predicate (Visual C++ 7.1 library code,
 * decompiled from default.xbe).  The original of EntSelectSpawnPoint and a bot function use them for lists of places by distance */
#include "utlvector_c2.h"
typedef struct { float key; void *value; } SpotPair;
typedef struct { int allocator; SpotPair *first, *last, *end; } SpotVector;
typedef struct { SpotPair *first, *second; } SpotRange;
enum { ISORT_MAX = 32, MAX_SPOTS = 0x1FFFFFFF };
SpotPair *ScoredItem_UninitializedCopy(const SpotPair *first, const SpotPair *last, SpotPair *dest);
void SpotPair_UninitializedFill(SpotPair *dest, unsigned count, const SpotPair *value, int unused);
void ScoredItemSort_Median(SpotPair *first, SpotPair *mid, SpotPair *last);
void ScoredItemSort_InsertionSort(SpotPair *first, SpotPair *last);
void ScoredItemSort_MakeHeap(SpotPair *first, SpotPair *last);
void ScoredItemSort_SortHeap(SpotPair *first, SpotPair *last);
void SpotVector_ThrowTooLong(void);

/* 125DA0: SpotPair_Fill */
void SpotPair_Fill(SpotPair *first, SpotPair *last, const SpotPair *value) { for (; first != last; first++) *first = *value; }

/* 125DC0: SpotPair_CopyBackward */
void SpotPair_CopyBackward(const SpotPair *first, const SpotPair *last, SpotPair *destEnd) { while (last != first) *--destEnd = *--last; }

/* 125840: SpotVector_InsertN */
void SpotVector_InsertN(SpotVector *self, unsigned count, SpotPair *where, const SpotPair *value)
{
    SpotPair copy = *value;      /* the value may lie inside the vector */
    unsigned capacity = self->first ? self->end - self->first : 0;
    unsigned size = self->first ? self->last - self->first : 0;
    if (!count) return;
    if (MAX_SPOTS - size < count) SpotVector_ThrowTooLong();
    if (capacity < size + count) {       /* grow by half */
        capacity = MAX_SPOTS - capacity / 2 < capacity ? 0 : capacity + capacity / 2;
        if (capacity < size + count) capacity = size + count;
        SpotPair *memory = malloc(capacity * sizeof(SpotPair));
        SpotPair *p = ScoredItem_UninitializedCopy(self->first, where, memory);
        SpotPair_UninitializedFill(p, count, &copy, 0);
        ScoredItem_UninitializedCopy(where, self->last, p + count);
        if (self->first) free(self->first);
        self->end = memory + capacity;
        self->last = memory + size + count;
        self->first = memory;
    } else if ((unsigned)(self->last - where) < count) {     /* the new elements reach beyond the old end */
        ScoredItem_UninitializedCopy(where, self->last, where + count);
        SpotPair_UninitializedFill(self->last, count - (self->last - where), &copy, 0);
        self->last += count;
        SpotPair_Fill(where, self->last - count, &copy);
    } else {
        SpotPair *last = self->last;
        self->last = ScoredItem_UninitializedCopy(last - count, last, last);
        SpotPair_CopyBackward(where, last - count, last);
        SpotPair_Fill(where, where + count, &copy);
    }
}

/* 1257E0: SpotVector_PushBack */
void SpotVector_PushBack(SpotVector *self, const SpotPair *value)
{
    if (self->first && self->last - self->first < self->end - self->first) {
        SpotPair_UninitializedFill(self->last, 1, value, 0);
        self->last++;
    } else {
        SpotVector_InsertN(self, 1, self->last, value);
    }
}

static int Before(const SpotPair *a, const SpotPair *b) { return a->key > b->key; }
static void Swap(SpotPair *a, SpotPair *b)
{
    SpotPair t = *a;
    *a = *b;
    *b = t;
}

/* 125EB0: SpotPair_Partition: three parts; the result is the middle one, equal to the pivot */
void SpotPair_Partition(SpotRange *result, SpotPair *first, SpotPair *last)
{
    SpotPair *pfirst = first + (last - first) / 2;
    ScoredItemSort_Median(first, pfirst, last - 1);
    SpotPair *plast = pfirst + 1;
    while (first < pfirst && !Before(pfirst - 1, pfirst) && !Before(pfirst, pfirst - 1)) pfirst--;
    while (plast < last && !Before(plast, pfirst) && !Before(pfirst, plast)) plast++;
    SpotPair *gfirst = plast, *glast = pfirst;
    for (;;) {
        for (; gfirst < last; gfirst++) {
            if (Before(pfirst, gfirst)) continue;
            if (Before(gfirst, pfirst)) break;
            Swap(plast++, gfirst);
        }
        for (; first < glast; glast--) {
            if (Before(glast - 1, pfirst)) continue;
            if (Before(pfirst, glast - 1)) break;
            Swap(--pfirst, glast - 1);
        }
        if (glast == first && gfirst == last) {
            result->first = pfirst;
            result->second = plast;
            return;
        }
        if (glast == first) {            /* no room at the bottom: rotate the pivots upward */
            if (plast != gfirst) Swap(pfirst, plast);
            plast++;
            Swap(pfirst++, gfirst++);
        } else if (gfirst == last) {     /* no room at the top: rotate the pivots downward */
            if (--glast != --pfirst) Swap(glast, pfirst);
            Swap(pfirst, --plast);
        } else {
            Swap(gfirst++, --glast);
        }
    }
}

/* 125DE0: SpotPair_SortRange: quicksort, heap sort when it degenerates, insertion sort for short ranges */
void SpotPair_SortRange(SpotPair *first, SpotPair *last, int ideal)
{
    int count;
    while ((count = last - first) > ISORT_MAX && ideal > 0) {
        SpotRange mid;
        SpotPair_Partition(&mid, first, last);
        ideal /= 2;
        ideal += ideal / 2;
        if (mid.first - first < last - mid.second) {     /* the shorter half by recursion */
            SpotPair_SortRange(first, mid.first, ideal);
            first = mid.second;
        } else {
            SpotPair_SortRange(mid.second, last, ideal);
            last = mid.first;
        }
    }
    if (count > ISORT_MAX) {
        if (last - first > 1) ScoredItemSort_MakeHeap(first, last);
        ScoredItemSort_SortHeap(first, last);
    } else if (count > 1) {
        ScoredItemSort_InsertionSort(first, last);
    }
}

/* 125BF0: SpotPair_Sort: the greatest key first */
void SpotPair_Sort(SpotPair *first, SpotPair *last) { SpotPair_SortRange(first, last, last - first); }
