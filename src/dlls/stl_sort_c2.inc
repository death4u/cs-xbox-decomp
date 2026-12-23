/* stl_sort_c2.inc: std::sort of the original's C++ library (Dinkumware, Visual C++ 7.1) for one element type.  The order of equal
   elements depends on these exact steps, so they are kept instead of calling qsort.
   Before including: #define T element type, LESS(a, b) the predicate on two element pointers, FN(name) the function name. */
#ifndef STL_SORT_C2
#define STL_SORT_C2
enum { STL_INSERTION_SORT_MAX = 32, STL_MEDIAN_OF_NINE_MIN = 40 };
#endif
typedef struct { T *first, *last; } FN(Range);

void FN(Median3)(T *first, T *mid, T *last);
void FN(PushHeap)(T *first, int hole, int top, T value);
void FN(AdjustHeap)(T *first, int hole, int bottom, T value);
void FN(Rotate)(T *first, T *mid, T *last);

static inline void FN(Swap)(T *a, T *b)
{
    T t = *a;
    *a = *b;
    *b = t;
}

/* sort three elements */
void FN(Median3)(T *first, T *mid, T *last)
{
    if (LESS(mid, first)) FN(Swap)(mid, first);
    if (LESS(last, mid)) FN(Swap)(last, mid);
    if (LESS(mid, first)) FN(Swap)(mid, first);
}

/* move the pivot to mid; last is the last element, not the end */
void FN(Median)(T *first, T *mid, T *last)
{
    if (last - first <= STL_MEDIAN_OF_NINE_MIN) {
        FN(Median3)(first, mid, last);
        return;
    }
    int step = (last - first + 1) / 8;
    FN(Median3)(first, first + step, first + 2 * step);
    FN(Median3)(mid - step, mid, mid + step);
    FN(Median3)(last - 2 * step, last - step, last);
    FN(Median3)(first + step, mid, last - step);
}

/* let value rise from the hole towards top */
void FN(PushHeap)(T *first, int hole, int top, T value)
{
    for (int parent = (hole - 1) / 2; top < hole && LESS(&first[parent], &value); parent = (hole - 1) / 2) {
        first[hole] = first[parent];
        hole = parent;
    }
    first[hole] = value;
}

/* let the hole sink to the bottom, then put value there */
void FN(AdjustHeap)(T *first, int hole, int bottom, T value)
{
    int top = hole, child = 2 * hole + 2;
    for (; child < bottom; child = 2 * child + 2) {
        if (LESS(&first[child], &first[child - 1])) child--;
        first[hole] = first[child];
        hole = child;
    }
    if (child == bottom) {
        first[hole] = first[bottom - 1];
        hole = bottom - 1;
    }
    FN(PushHeap)(first, hole, top, value);
}

void FN(MakeHeap)(T *first, T *last)
{
    int bottom = last - first;
    for (int hole = bottom / 2; hole > 0;) {
        hole--;
        FN(AdjustHeap)(first, hole, bottom, first[hole]);
    }
}

void FN(SortHeap)(T *first, T *last)
{
    for (; last - first > 1; last--) {
        T value = last[-1];
        last[-1] = first[0];
        FN(AdjustHeap)(first, 0, last - first - 1, value);
    }
}

/* exchange [first, mid) and [mid, last) by following the cycles */
void FN(Rotate)(T *first, T *mid, T *last)
{
    int shift = mid - first, count = last - first, cycles = count;
    for (int n = shift; n != 0;) {
        int rest = cycles % n;
        cycles = n;
        n = rest;
    }
    if (cycles >= count) return;
    for (; cycles > 0; cycles--) {
        T *start = first + cycles, *hole = start;
        T value = *start;
        T *next = start + shift == last ? first : start + shift;
        while (next != start) {
            *hole = *next;
            hole = next;
            next = shift < last - next ? next + shift : first + (shift - (last - next));
        }
        *hole = value;
    }
}

void FN(InsertionSort)(T *first, T *last)
{
    if (first == last) return;
    for (T *next = first + 1; next != last; next++) {
        T *dest;
        if (LESS(next, first)) {
            dest = first;
        } else {
            dest = next;
            for (T *p = next - 1; LESS(next, p); p--) dest = p;
        }
        if (dest != next) FN(Rotate)(dest, next, next + 1);
    }
}

#ifdef STL_SORT_WITH_INTROSORT
/* result: the elements equal to the pivot */
FN(Range) *FN(Partition)(FN(Range) *result, T *first, T *last)
{
    T *mid = first + (last - first) / 2;
    FN(Median)(first, mid, last - 1);
    T *pfirst = mid, *plast = mid + 1;
    while (first < pfirst && !LESS(pfirst - 1, pfirst) && !LESS(pfirst, pfirst - 1)) pfirst--;
    while (plast < last && !LESS(plast, pfirst) && !LESS(pfirst, plast)) plast++;
    T *gfirst = plast, *glast = pfirst;
    for (;;) {
        for (; gfirst < last; gfirst++) {
            if (LESS(pfirst, gfirst)) continue;
            if (LESS(gfirst, pfirst)) break;
            FN(Swap)(plast++, gfirst);
        }
        for (; first < glast; glast--) {
            if (LESS(glast - 1, pfirst)) continue;
            if (LESS(pfirst, glast - 1)) break;
            FN(Swap)(--pfirst, glast - 1);
        }
        if (glast == first && gfirst == last) {
            result->first = pfirst;
            result->last = plast;
            return result;
        }
        if (glast == first) {               /* no room at the bottom: rotate the pivot upwards */
            if (plast != gfirst) FN(Swap)(pfirst, plast);
            plast++;
            FN(Swap)(pfirst++, gfirst++);
        } else if (gfirst == last) {        /* no room at the top: rotate it downwards */
            if (--glast != --pfirst) FN(Swap)(glast, pfirst);
            FN(Swap)(pfirst, --plast);
        } else {
            FN(Swap)(gfirst++, --glast);
        }
    }
}

/* ideal: the number of elements; bounds the depth of the quicksort, then heap sort takes over */
void FN(Sort)(T *first, T *last, int ideal)
{
    while (last - first > STL_INSERTION_SORT_MAX && ideal > 0) {
        FN(Range) mid;
        FN(Partition)(&mid, first, last);
        ideal = ideal / 2 + ideal / 2 / 2;
        if (mid.first - first < last - mid.last) {
            FN(Sort)(first, mid.first, ideal);
            first = mid.last;
        } else {
            FN(Sort)(mid.last, last, ideal);
            last = mid.first;
        }
    }
    if (last - first > STL_INSERTION_SORT_MAX) {
        if (last - first > 1) FN(MakeHeap)(first, last);
        FN(SortHeap)(first, last);
    } else if (last - first > 1) {
        FN(InsertionSort)(first, last);
    }
}
#undef STL_SORT_WITH_INTROSORT
#endif
#undef T
#undef LESS
#undef FN
