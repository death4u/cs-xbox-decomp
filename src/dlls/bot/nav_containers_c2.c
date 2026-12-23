/* nav_containers_c2.c - building blocks of the std::vector instances of the navigation mesh (decompiled from default.xbe; C++ library
 * templates).  "Uninit" copies construct new elements, the others assign to existing ones.  Vectors grow by a half. */
#include "nav_area_c2.h"
#define SIZE(v) ((unsigned)((v)->begin ? (v)->end - (v)->begin : 0))
#define CAPACITY(v) ((unsigned)((v)->begin ? (v)->cap - (v)->begin : 0))
static inline unsigned Grow(unsigned cap, unsigned needed) { return cap + cap / 2 < needed ? needed : cap + cap / 2; }

/* --- pointers */
/* 181110: PtrVector_Buy - make room for count elements; false: none wanted */
bool PtrVector_Buy(PtrVector *self, unsigned count)
{
    self->begin = self->end = self->cap = NULL;
    if (!count) return false;
    self->begin = self->end = malloc(count * sizeof(void *));
    self->cap = self->begin + count;
    return true;
}
/* 181150: Ptr_FillN - returns the end */
void **Ptr_FillN(void **dest, unsigned count, void *const *value)
{
    for (unsigned i = 0; i < count; i++) dest[i] = *value;
    return dest + count;
}
/* 182E00: Ptr_UninitFill */
void Ptr_UninitFill(void **dest, unsigned count, void *const *value, int unused)
{
    for (; count > 0; count--, dest++)
        if (dest) *dest = *value;
}
/* 182FF0: Ptr_UninitCopy - returns the end */
void **Ptr_UninitCopy(void **first, void **last, void **dest, int unused)
{
    for (; first != last; first++, dest++)
        if (dest) *dest = *first;
    return dest;
}
/* 1831A0: Ptr_UninitCopy2 - the same with other registers */
void **Ptr_UninitCopy2(void **first, void **last, void **dest) { return Ptr_UninitCopy(first, last, dest, 0); }

/* 1819B0: PtrVector_EraseRange */
void **PtrVector_EraseRange(PtrVector *self, void ***result, void **first, void **last)
{
    if (first != last) {
        void **to = first;
        for (void **p = last; p != self->end; p++) *to++ = *p;
        self->end = to;
    }
    *result = first;
    return (void **)result;
}

/* 1814C0: CareerTaskVector_InsertN - for all vectors of pointers */
void CareerTaskVector_InsertN(void *vector, void *pos, int insertCount, const void *newValue)
{
    PtrVector *self = vector;
    void *value = *(void *const *)newValue, **where = pos;
    unsigned count = insertCount, size = SIZE(self), before = where - self->begin;
    if (!count) return;
    if (size + count > CAPACITY(self)) {
        unsigned cap = Grow(CAPACITY(self), size + count);
        void **block = malloc(cap * sizeof(void *));
        for (unsigned i = 0; i < before; i++) block[i] = self->begin[i];
        for (unsigned i = before; i < size; i++) block[i + count] = self->begin[i];
        if (self->begin) free(self->begin);
        self->begin = block;
        self->cap = block + cap;
    } else memmove(where + count, where, (size - before) * sizeof(void *));
    Ptr_FillN(self->begin + before, count, &value);
    self->end = self->begin + size + count;
}

/* --- SpotOrder */
/* 181170: SpotVector_Buy */
bool SpotVector_Buy(SpotVector *self, unsigned count)
{
    self->begin = self->end = self->cap = NULL;
    if (!count) return false;
    self->begin = self->end = malloc(count * sizeof(SpotOrder));
    self->cap = self->begin + count;
    return true;
}
/* 182C80: SpotPair_UninitializedFill */
void SpotPair_UninitializedFill(void *dest, int count, const void *value, int unused)
{
    SpotOrder *order = dest;
    for (unsigned i = count; i > 0; i--, order++)
        if (order) *order = *(const SpotOrder *)value;
}
/* 182EB0: SpotOrder_Copy - returns the end */
SpotOrder *SpotOrder_Copy(const SpotOrder *first, const SpotOrder *last, SpotOrder *dest)
{
    while (first != last) *dest++ = *first++;
    return dest;
}
/* 182ED0: SpotOrder_UninitCopy */
SpotOrder *SpotOrder_UninitCopy(const SpotOrder *first, const SpotOrder *last, SpotOrder *dest, int unused)
{
    for (; first != last; first++, dest++)
        if (dest) *dest = *first;
    return dest;
}

/* --- SpotEncounter */
static inline void CopyData(SpotEncounter *self, const SpotEncounter *from)
{
    self->m_from = from->m_from;
    self->m_to = from->m_to;
    self->m_fromDir = from->m_fromDir;
    self->m_toDir = from->m_toDir;
    VectorCopy(from->m_pathFrom, self->m_pathFrom);
    VectorCopy(from->m_pathTo, self->m_pathTo);
}
static inline void Assign(SpotEncounter *self, const SpotEncounter *from)
{
    CopyData(self, from);
    SpotVector_Assign(SpotOrders(self), SpotOrders(from));
}
/* 181DB0: SpotEncounter_CopyConstruct */
SpotEncounter *SpotEncounter_CopyConstruct(SpotEncounter *self, const SpotEncounter *from)
{
    CopyData(self, from);
    SpotVector_CopyConstruct(SpotOrders(self), SpotOrders(from));
    return self;
}
/* 1811B0: SpotEncounterVector_Size */
int SpotEncounterVector_Size(const SpotEncounterVector *self) { return SIZE(self); }
/* 181240: SpotEncounterVector_Buy */
bool SpotEncounterVector_Buy(SpotEncounterVector *self, unsigned count)
{
    self->begin = self->end = self->cap = NULL;
    if (!count) return false;
    self->begin = self->end = malloc(count * sizeof(SpotEncounter));
    self->cap = self->begin + count;
    return true;
}
/* 181280: SpotEncounter_DestroyRange */
void SpotEncounter_DestroyRange(SpotEncounter *first, SpotEncounter *last)
{
    for (; first != last; first++) SpotEncounter_Destroy(first);
}
/* 1824D0: SpotEncounter_Fill */
void SpotEncounter_Fill(SpotEncounter *first, SpotEncounter *last, const SpotEncounter *value)
{
    for (; first != last; first++) Assign(first, value);
}
/* 182CA0: SpotEncounter_UninitFill */
void SpotEncounter_UninitFill(SpotEncounter *dest, unsigned count, int unused, const SpotEncounter *value)
{
    for (; count > 0; count--, dest++)
        if (dest) SpotEncounter_CopyConstruct(dest, value);
}
/* 182F00: SpotEncounter_UninitCopy - returns the end */
SpotEncounter *SpotEncounter_UninitCopy(const SpotEncounter *first, const SpotEncounter *last, SpotEncounter *dest, int unused)
{
    for (; first != last; first++, dest++)
        if (dest) SpotEncounter_CopyConstruct(dest, first);
    return dest;
}
/* 1830B0: SpotEncounter_UninitCopy2 */
SpotEncounter *SpotEncounter_UninitCopy2(const SpotEncounter *first, const SpotEncounter *last, SpotEncounter *dest) { return SpotEncounter_UninitCopy(first, last, dest, 0); }
/* 1831D0: SpotEncounter_Copy */
SpotEncounter *SpotEncounter_Copy(const SpotEncounter *first, const SpotEncounter *last, SpotEncounter *dest)
{
    for (; first != last; first++, dest++) Assign(dest, first);
    return dest;
}
/* 182D90: SpotEncounter_CopyBackward - returns the start */
SpotEncounter *SpotEncounter_CopyBackward(const SpotEncounter *first, const SpotEncounter *last, SpotEncounter *destEnd)
{
    while (last != first) Assign(--destEnd, --last);
    return destEnd;
}

/* 1816C0: SpotEncounterVector_InsertN */
void SpotEncounterVector_InsertN(SpotEncounterVector *self, SpotEncounter *pos, unsigned count, const SpotEncounter *value)
{
    SpotEncounter copy;
    SpotEncounter_CopyConstruct(&copy, value);              /* the value may be in the vector */
    unsigned size = SIZE(self);
    if (!count) {
    } else if (size + count > CAPACITY(self)) {
        unsigned cap = Grow(CAPACITY(self), size + count);
        SpotEncounter *block = malloc(cap * sizeof(SpotEncounter)), *to = SpotEncounter_UninitCopy(self->begin, pos, block, 0);
        SpotEncounter_UninitFill(to, count, 0, &copy);
        SpotEncounter_UninitCopy(pos, self->end, to + count, 0);
        if (self->begin) {
            SpotEncounter_DestroyRange(self->begin, self->end);
            free(self->begin);
        }
        self->begin = block;
        self->end = block + size + count;
        self->cap = block + cap;
    } else {
        SpotEncounter *end = self->end;
        unsigned tail = end - pos;
        if (tail < count) {
            SpotEncounter_UninitCopy(pos, end, pos + count, 0);
            SpotEncounter_UninitFill(end, count - tail, 0, &copy);
            SpotEncounter_Fill(pos, end, &copy);
        } else {
            SpotEncounter_UninitCopy(end - count, end, end, 0);
            SpotEncounter_CopyBackward(pos, end - count, end);
            SpotEncounter_Fill(pos, pos + count, &copy);
        }
        self->end = end + count;
    }
    SpotEncounter_Destroy(&copy);
}

/* 1811D0: SpotEncounterVector_Insert */
SpotEncounter **SpotEncounterVector_Insert(SpotEncounterVector *self, SpotEncounter **result, SpotEncounter *pos, const SpotEncounter *value)
{
    int index = SIZE(self) ? pos - self->begin : 0;
    SpotEncounterVector_InsertN(self, pos, 1, value);
    *result = self->begin + index;
    return result;
}

/* --- CNavArea */
/* 181440: NavAreaVector_Size */
int NavAreaVector_Size(const NavAreaVector *self) { return SIZE(self); }
/* 181A60: CNavArea_DestroyRange */
void CNavArea_DestroyRange(CNavArea *first, CNavArea *last)
{
    for (; first != last; first++) CNavArea_Destruct(first);
}
/* 181470: NavAreaVector_Destroy */
void NavAreaVector_Destroy(NavAreaVector *self)
{
    if (self->begin) {
        CNavArea_DestroyRange(self->begin, self->end);
        if (self->begin) free(self->begin);
    }
    self->begin = self->end = self->cap = NULL;
}
/* 182540: CNavArea_Fill */
void CNavArea_Fill(CNavArea *first, CNavArea *last, const CNavArea *value)
{
    for (; first != last; first++) CNavArea_Assign(first, value);
}
/* 182570: CNavArea_CopyBackward */
CNavArea *CNavArea_CopyBackward(const CNavArea *first, const CNavArea *last, CNavArea *destEnd)
{
    while (last != first) CNavArea_Assign(--destEnd, --last);
    return destEnd;
}
/* 182E20: CNavArea_UninitFill */
void CNavArea_UninitFill(CNavArea *dest, unsigned count, const CNavArea *value, int unused)
{
    for (; count > 0; count--, dest++)
        if (dest) CNavArea_CopyConstruct(dest, value);
}
/* 183010: CNavArea_UninitCopy */
CNavArea *CNavArea_UninitCopy(const CNavArea *first, const CNavArea *last, CNavArea *dest, int unused)
{
    for (; first != last; first++, dest++)
        if (dest) CNavArea_CopyConstruct(dest, first);
    return dest;
}
/* 1819F0: NavAreaVector_EraseRange */
CNavArea **NavAreaVector_EraseRange(NavAreaVector *self, CNavArea **result, CNavArea *first, CNavArea *last)
{
    if (first != last) {
        CNavArea *to = first;
        for (CNavArea *area = last; area != self->end; area++) CNavArea_Assign(to++, area);
        CNavArea_DestroyRange(to, self->end);
        self->end = to;
    }
    *result = first;
    return result;
}
/* 181A80: NavAreaVector_InsertN */
void NavAreaVector_InsertN(NavAreaVector *self, CNavArea *pos, unsigned count, const CNavArea *value)
{
    CNavArea copy;
    CNavArea_CopyConstruct(&copy, value);
    unsigned size = SIZE(self);
    if (!count) {
    } else if (size + count > CAPACITY(self)) {
        unsigned cap = Grow(CAPACITY(self), size + count);
        CNavArea *block = malloc(cap * sizeof(CNavArea)), *to = CNavArea_UninitCopy(self->begin, pos, block, 0);
        CNavArea_UninitFill(to, count, &copy, 0);
        CNavArea_UninitCopy(pos, self->end, to + count, 0);
        if (self->begin) {
            CNavArea_DestroyRange(self->begin, self->end);
            free(self->begin);
        }
        self->begin = block;
        self->end = block + size + count;
        self->cap = block + cap;
    } else {
        CNavArea *end = self->end;
        unsigned tail = end - pos;
        if (tail < count) {
            CNavArea_UninitCopy(pos, end, pos + count, 0);
            CNavArea_UninitFill(end, count - tail, &copy, 0);
            CNavArea_Fill(pos, end, &copy);
        } else {
            CNavArea_UninitCopy(end - count, end, end, 0);
            CNavArea_CopyBackward(pos, end - count, end);
            CNavArea_Fill(pos, pos + count, &copy);
        }
        self->end = end + count;
    }
    CNavArea_Destruct(&copy);
}
