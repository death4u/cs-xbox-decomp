/* mesh_vector_c2.inc: the methods of std::vector (Visual C++ 7.1) that the mesh builder uses, one instance per include.
   Before including: #define T element type, VECTOR the vector struct, FN(name), and which methods this translation has:
   VECTOR_WITH_SIZE, VECTOR_RESERVE, VECTOR_PUSH_BACK, VECTOR_INSERT, VECTOR_INSERT_N.  PushBack goes through Insert where that exists.
   The length_error exceptions and the catch blocks (free the new storage, throw again) are left out. */
static inline unsigned FN(Count)(const VECTOR *self) { return self->begin ? self->end - self->begin : 0; }
static inline unsigned FN(Capacity)(const VECTOR *self) { return self->begin ? self->capacity - self->begin : 0; }

#ifdef VECTOR_WITH_SIZE
int FN(Size)(const VECTOR *self)
{
    return FN(Count)(self);
}
#endif

#ifdef VECTOR_RESERVE
/* make room for count elements */
void FN(Reserve)(VECTOR *self, unsigned count)
{
    if (FN(Capacity)(self) >= count) return;
    T *storage = malloc(count * sizeof(T)), *dest = storage;
    for (const T *p = self->begin; p != self->end; p++) *dest++ = *p;
    unsigned size = FN(Count)(self);
    if (self->begin) free(self->begin);
    self->capacity = storage + count;
    self->end = storage + size;
    self->begin = storage;
}
#endif

#ifdef VECTOR_INSERT_N
/* insert count copies of value before pos; grows by half */
void FN(InsertN)(VECTOR *self, T *pos, int count, const T *value)
{
    T copy = *value;                            /* value may lie in the vector */
    unsigned capacity = FN(Capacity)(self), size = FN(Count)(self);
    int i;
    if (count == 0) return;
    if (capacity < size + count) {
        capacity = 0xFFFFFFFFu / sizeof(T) - capacity / 2 < capacity ? 0 : capacity + capacity / 2;
        if (capacity < size + count) capacity = size + count;
        T *storage = malloc(capacity * sizeof(T)), *dest = storage;
        for (const T *p = self->begin; p != pos; p++) *dest++ = *p;
        for (i = 0; i < count; i++) *dest++ = copy;
        for (const T *p = pos; p != self->end; p++) *dest++ = *p;
        if (self->begin) free(self->begin);
        self->capacity = storage + capacity;
        self->end = storage + size + count;
        self->begin = storage;
    } else {
        for (T *p = self->end; p != pos;) { p--; p[count] = *p; }
        for (i = 0; i < count; i++) pos[i] = copy;
        self->end += count;
    }
}
#endif

#ifdef VECTOR_INSERT
/* insert value before pos; result receives the iterator of the new element */
void *FN(Insert)(VECTOR *self, T **result, T *pos, const T *value)
{
    int index = FN(Count)(self) ? pos - self->begin : 0;
    FN(InsertN)(self, pos, 1, value);
    *result = self->begin + index;
    return result;
}
#endif

#ifdef VECTOR_PUSH_BACK
#ifndef SELF_ARG
#define SELF_ARG VECTOR
#endif
#ifndef VALUE_ARG
#define VALUE_ARG const T
#endif
void FN(PushBack)(SELF_ARG *vector, VALUE_ARG *element)
{
    VECTOR *self = vector;
    const T *value = element;
    if (FN(Count)(self) < FN(Capacity)(self))
        *self->end++ = *value;
    else {
#ifdef VECTOR_INSERT
        T *it;
        FN(Insert)(self, &it, self->end, value);
#else
        FN(InsertN)(self, self->end, 1, value);
#endif
    }
}
#endif
#undef T
#undef VECTOR
#undef FN
#undef SELF_ARG
#undef VALUE_ARG
#undef VECTOR_WITH_SIZE
#undef VECTOR_RESERVE
#undef VECTOR_PUSH_BACK
#undef VECTOR_INSERT
#undef VECTOR_INSERT_N
