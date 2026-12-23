/* soundtrack_vector_c2.c - std::vector<Soundtrack> (the music on the Xbox's disc) and the push_back of a vector of pointers
 * (Visual C++ 7.1 library code, decompiled from default.xbe) */
#include "cbase_c2.h"
typedef struct { unsigned short name[32]; int songCount, currentSong, id; } Soundtrack;
typedef struct { int allocator; Soundtrack *first, *last, *end; } SoundtrackVector;
typedef struct { int allocator; void **first, **last, **end; } PtrVector;
_Static_assert(sizeof(Soundtrack) == 76, "Soundtrack");
enum { MAX_SOUNDTRACKS = 0x35E50D7 };
<<<<<<< HEAD
void PtrVector_InsertN(PtrVector *self, void **where, int count, void *const *value);
=======
void CareerTaskVector_InsertN(void *self, void **where, int count, void *const *value);      /* any vector of pointers */
>>>>>>> c2-1
void SpotVector_ThrowTooLong(void);

/* 1079B0: PtrVector_PushBack */
void PtrVector_PushBack(PtrVector *self, void *const *value)
{
    if (self->first && (unsigned)(self->last - self->first) < (unsigned)(self->end - self->first)) *self->last++ = *value;
<<<<<<< HEAD
    else PtrVector_InsertN(self, self->last, 1, value);
=======
    else CareerTaskVector_InsertN(self, self->last, 1, value);
>>>>>>> c2-1
}

/* 107A00: SoundtrackVector_Size */
unsigned SoundtrackVector_Size(const SoundtrackVector *self) { return self->first ? self->last - self->first : 0; }

/* 107DA0: Soundtrack_Fill */
void Soundtrack_Fill(Soundtrack *first, Soundtrack *last, const Soundtrack *value) { for (; first != last; first++) *first = *value; }

/* 107DC0: Soundtrack_CopyBackward */
void Soundtrack_CopyBackward(const Soundtrack *first, const Soundtrack *last, Soundtrack *destEnd) { while (last != first) *--destEnd = *--last; }

/* 107DE0: Soundtrack_UninitializedFill */
void Soundtrack_UninitializedFill(Soundtrack *dest, unsigned count, const Soundtrack *value, int unused) { for (; count > 0; count--, dest++) if (dest) *dest = *value; }

/* 107E00: Soundtrack_UninitializedCopy */
Soundtrack *Soundtrack_UninitializedCopy(const Soundtrack *first, const Soundtrack *last, Soundtrack *dest, int unused)
{
    for (; first != last; first++, dest++) if (dest) *dest = *first;
    return dest;
}

/* 107B10: SoundtrackVector_InsertN */
void SoundtrackVector_InsertN(SoundtrackVector *self, Soundtrack *where, unsigned count, const Soundtrack *value)
{
    Soundtrack copy = *value;            /* the value may lie inside the vector */
    unsigned capacity = self->first ? self->end - self->first : 0, size = SoundtrackVector_Size(self);
    if (!count) return;
    if (MAX_SOUNDTRACKS - size < count) SpotVector_ThrowTooLong();
    if (capacity < size + count) {       /* grow by half */
        Soundtrack *memory, *p;
        capacity = MAX_SOUNDTRACKS - capacity / 2 < capacity ? 0 : capacity + capacity / 2;
        if (capacity < size + count) capacity = size + count;
        memory = malloc(capacity * sizeof(Soundtrack));
        p = Soundtrack_UninitializedCopy(self->first, where, memory, 0);
        Soundtrack_UninitializedFill(p, count, &copy, 0);
        Soundtrack_UninitializedCopy(where, self->last, p + count, 0);
        if (self->first) free(self->first);
        self->end = memory + capacity;
        self->last = memory + size + count;
        self->first = memory;
    } else if ((unsigned)(self->last - where) < count) {     /* the new elements reach beyond the old end */
        Soundtrack_UninitializedCopy(where, self->last, where + count, 0);
        Soundtrack_UninitializedFill(self->last, count - (self->last - where), &copy, 0);
        self->last += count;
        Soundtrack_Fill(where, self->last - count, &copy);
    } else {
        Soundtrack *last = self->last;
        self->last = Soundtrack_UninitializedCopy(last - count, last, last, 0);
        Soundtrack_CopyBackward(where, last - count, last);
        Soundtrack_Fill(where, where + count, &copy);
    }
}

/* 107AA0: SoundtrackVector_Insert - returns the place of the new element */
Soundtrack **SoundtrackVector_Insert(SoundtrackVector *self, Soundtrack **result, Soundtrack *where, const Soundtrack *value)
{
    int index = SoundtrackVector_Size(self) ? where - self->first : 0;
    SoundtrackVector_InsertN(self, where, 1, value);
    *result = self->first + index;
    return result;
}

/* 107A20: SoundtrackVector_PushBack */
void SoundtrackVector_PushBack(SoundtrackVector *self, const Soundtrack *value)
{
    Soundtrack *place;
    if (self->first && SoundtrackVector_Size(self) < (unsigned)(self->end - self->first)) {
        Soundtrack_UninitializedFill(self->last, 1, value, 0);
        self->last++;
    } else SoundtrackVector_Insert(self, &place, self->last, value);
}
