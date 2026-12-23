/* stl_objvector_c2.inc: std::vector of objects that own memory (Dinkumware, Visual C++ 7.1); see stl_vector_c2.inc for plain structs.
   Before including: #define T element type, VECTOR the vector struct { allocator, begin, end, capacity }, FN(name),
   CONSTRUCT(dest, from) copy constructor on raw memory, ASSIGN(dest, from), DESTROY(p).
   The length_error exceptions and the catch blocks (no exceptions are thrown on the console) are left out. */
unsigned FN(Size)(const VECTOR *self) { return self->begin ? self->end - self->begin : 0; }
static inline unsigned FN(Capacity)(const VECTOR *self) { return self->begin ? self->capacity - self->begin : 0; }

void FN(DestroyRange)(T *first, T *last)
{
    for (; first != last; first++) DESTROY(first);
}

T *FN(UninitializedCopy)(const T *first, const T *last, T *dest)
{
    for (; first != last; first++, dest++)
        if (dest) CONSTRUCT(dest, first);
    return dest;
}

/* the same for const iterators */
T *FN(UninitializedCopyConst)(const T *first, const T *last, T *dest)
{
    for (; first != last; first++, dest++)
        if (dest) CONSTRUCT(dest, first);
    return dest;
}

void FN(UninitializedFillN)(T *dest, unsigned count, const T *value)
{
    for (; count > 0; count--, dest++)
        if (dest) CONSTRUCT(dest, value);
}

void FN(Fill)(T *first, T *last, const T *value)
{
    for (; first != last; first++) ASSIGN(first, value);
}

T *FN(Copy)(const T *first, const T *last, T *dest)
{
    for (; first != last; first++, dest++) ASSIGN(dest, first);
    return dest;
}

T *FN(CopyBackward)(const T *first, const T *last, T *destEnd)
{
    while (last != first) ASSIGN(--destEnd, --last);
    return destEnd;
}

void FN(Destroy)(VECTOR *self)
{
    if (self->begin) {
        FN(DestroyRange)(self->begin, self->end);
        if (self->begin) free(self->begin);
    }
    self->begin = self->end = self->capacity = NULL;
}

VECTOR *FN(CopyConstruct)(VECTOR *self, const VECTOR *from)
{
    unsigned size = FN(Size)(from);
    self->begin = self->end = self->capacity = NULL;
    if (size) {
        self->begin = self->end = malloc(size * sizeof(T));
        self->capacity = self->begin + size;
        self->end = FN(UninitializedCopyConst)(from->begin, from->end, self->begin);
    }
    return self;
}

VECTOR *FN(Assign)(VECTOR *self, const VECTOR *from)
{
    unsigned size;
    if (self == from) return self;
    size = FN(Size)(from);
    if (!size) FN(Destroy)(self);
    else if (size <= FN(Size)(self)) {
        FN(DestroyRange)(FN(Copy)(from->begin, from->end, self->begin), self->end);
        self->end = self->begin + size;
    } else if (size <= FN(Capacity)(self)) {
        const T *middle = from->begin + FN(Size)(self);
        FN(Copy)(from->begin, middle, self->begin);
        self->end = FN(UninitializedCopy)(middle, from->end, self->end);
    } else {
        if (self->begin) {
            FN(DestroyRange)(self->begin, self->end);
            if (self->begin) free(self->begin);
        }
        self->begin = self->end = malloc(size * sizeof(T));
        self->capacity = self->begin + size;
        self->end = FN(UninitializedCopy)(from->begin, from->end, self->begin);
    }
    return self;
}

/* insert count copies of value before pos */
void FN(InsertN)(VECTOR *self, T *pos, unsigned count, const T *value)
{
    unsigned capacity = FN(Capacity)(self);
    T copy;                                     /* value may lie in the vector */
    CONSTRUCT(&copy, value);
    if (count == 0) ;
    else if (capacity < FN(Size)(self) + count) {
        T *storage, *hole;
        capacity = 0xFFFFFFFFu / sizeof(T) - capacity / 2 < capacity ? 0 : capacity + capacity / 2;
        if (capacity < FN(Size)(self) + count) capacity = FN(Size)(self) + count;
        storage = malloc(capacity * sizeof(T));
        hole = FN(UninitializedCopy)(self->begin, pos, storage);
        FN(UninitializedFillN)(hole, count, &copy);
        FN(UninitializedCopy)(pos, self->end, hole + count);
        count += FN(Size)(self);
        if (self->begin) {
            FN(DestroyRange)(self->begin, self->end);
            if (self->begin) free(self->begin);
        }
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
    DESTROY(&copy);
}

/* returns the place of the new element, by way of a hidden result */
T **FN(Insert)(VECTOR *self, T **result, T *pos, const T *value)
{
    unsigned index = FN(Size)(self) ? pos - self->begin : 0;
    FN(InsertN)(self, pos, 1, value);
    *result = self->begin + index;
    return result;
}

void FN(PushBack)(VECTOR *self, const T *value)
{
    if (FN(Size)(self) < FN(Capacity)(self)) {
        FN(UninitializedFillN)(self->end, 1, value);
        self->end++;
    } else {
        T *place;
        FN(Insert)(self, &place, self->end, value);
    }
}
#undef T
#undef VECTOR
#undef FN
#undef CONSTRUCT
#undef ASSIGN
#undef DESTROY
