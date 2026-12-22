/* stl_vector_c2.inc: std::vector of a plain struct (Dinkumware, Visual C++ 7.1): growth by half, storage from malloc.
   Before including: #define T element type, VECTOR the vector struct { allocator, begin, end, capacity }, FN(name).
   The length_error exceptions for more than 2^32 bytes are left out. */
/* std::uninitialized_copy; the original also skips the elements when dest is NULL */
T *FN(UninitializedCopy)(T *first, T *last, T *dest)
{
    for (; first != last; first++, dest++)
        if (dest) *dest = *first;
    return dest;
}

void FN(UninitializedFillN)(T *dest, unsigned count, const T *value)
{
    for (; count > 0; count--, dest++)
        if (dest) *dest = *value;
}

void FN(Fill)(T *first, T *last, const T *value)
{
    for (; first != last; first++) *first = *value;
}

T *FN(CopyBackward)(T *first, T *last, T *destEnd)
{
    while (last != first) *--destEnd = *--last;
    return destEnd;
}

static inline unsigned FN(Size)(const VECTOR *self) { return self->begin ? self->end - self->begin : 0; }
static inline unsigned FN(Capacity)(const VECTOR *self) { return self->begin ? self->capacity - self->begin : 0; }

/* insert count copies of value before pos */
void FN(InsertN)(VECTOR *self, T *pos, unsigned count, const T *value)
{
    T copy = *value;                            /* value may lie in the vector */
    unsigned capacity = FN(Capacity)(self);
    if (count == 0) return;
    if (capacity < FN(Size)(self) + count) {
        capacity = 0xFFFFFFFFu / sizeof(T) - capacity / 2 < capacity ? 0 : capacity + capacity / 2;
        if (capacity < FN(Size)(self) + count) capacity = FN(Size)(self) + count;
        T *storage = malloc(capacity * sizeof(T));
        T *hole = FN(UninitializedCopy)(self->begin, pos, storage);
        FN(UninitializedFillN)(hole, count, &copy);
        FN(UninitializedCopy)(pos, self->end, hole + count);
        count += FN(Size)(self);
        if (self->begin) free(self->begin);
        self->capacity = storage + capacity;
        self->end = storage + count;
        self->begin = storage;
    } else if ((unsigned)(self->end - pos) < count) {
        FN(UninitializedCopy)(pos, self->end, pos + count);
        FN(UninitializedFillN)(self->end, count - (self->end - pos), &copy);
        self->end += count;
        FN(Fill)(pos, self->end - count, &copy);
    } else {
        T *end = self->end;
        self->end = FN(UninitializedCopy)(end - count, end, end);
        FN(CopyBackward)(pos, end - count, end);
        FN(Fill)(pos, pos + count, &copy);
    }
}
#undef T
#undef VECTOR
#undef FN
