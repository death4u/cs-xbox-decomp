/* stl_w12.c - vector / deque instantiations at 0x012000-0x019000 (agent w12).  Length errors -> Sys_Error. */
#include "stl_w12.h"
void *malloc(unsigned n);
void free(void *p);
void *memmove(void *d, const void *s, unsigned n);
void Sys_Error(const char *fmt, ...);

/* 012350: StdExc_What (ecx = e) - logic_error::what(): the message string */
const char *StdExc_What(const msvc_stdexc *e)
{
    return MSTR(&e->str);
}

/* 0123D0: Deque_Tidy_Thunk (esi = d) - jumps to DequePtr_Tidy */
void Deque_Tidy_Thunk(msvc_ptrdeque *d)
{
    DequePtr_Tidy(d);
}

/* 012460: VecPair_Tidy (esi = v) - two vectors side by side freed, the second first */
void VecPair_Tidy(msvc_vec v[2])
{
    Vec_Tidy(&v[1]);
    Vec_Tidy(&v[0]);
}

/* 012B90: MStr_ConstructCopy (ecx = s) - basic_string(const basic_string &src) */
msvc_string *MStr_ConstructCopy(msvc_string *s, const msvc_string *src)
{
    s->size = 0;
    s->res = 15;
    s->bx.buf[0] = 0;
    MStr_AssignSub(s, src, 0, MSTR_NPOS);
    return s;
}

/* 012BC0: MStr_Destroy (ecx = s) - ~basic_string() / _Tidy(true) */
void MStr_Destroy(msvc_string *s)
{
    if (s->res >= 16 && s->bx.ptr) free(s->bx.ptr);
    s->res = 15;
    s->size = 0;
    s->bx.buf[0] = 0;
}

/* 012BF0: Vec_Tidy (esi = v) - vector::_Tidy() for trivially destructible elements */
void Vec_Tidy(msvc_vec *v)
{
    if (v->first) free(v->first);
    v->first = 0;
    v->last = 0;
    v->end = 0;
}

/* 012C20: DequePtr_Init (eax = d) - an empty deque */
void DequePtr_Init(msvc_ptrdeque *d)
{
    d->map = 0;
    d->mapsize = 0;
    d->off = 0;
    d->size = 0;
}

/* 012D20: MStr_AssignCStr (ecx = s) - basic_string::assign(const char *) / operator= */
msvc_string *MStr_AssignCStr(msvc_string *s, const char *p)
{
    const char *e = p;
    while (*e++) ;
    return MStr_AssignPtr(s, p, e - (p + 1));
}

/* 012DB0: Vec16_ConstructN (stdcall) - vector<T>(n, val) of 16-byte elements */
void Vec16_ConstructN(msvc_vec *v, unsigned n, const void *val)
{
    char *p;
    v->first = v->last = v->end = 0;
    if (n) {
        if (n > 0x0FFFFFFFu) Sys_Error("vector<T> too long");
        p = malloc(n * 16);
        v->end = p + n * 16;
        v->first = p;
        v->last = p;
        Vec16_Ufill(p, n, val);
        v->last = p + n * 16;
    }
}

/* 012E50: VecPtr_ConstructN (esi = v, eax = n, val on the stack) - vector<T>(n, val) of 4-byte elements */
void VecPtr_ConstructN(msvc_vec *v, unsigned n, void *const *val)
{
    void **p;
    unsigned i;
    v->first = v->last = v->end = 0;
    if (!n) return;
    if (n > 0x3FFFFFFFu) Sys_Error("vector<T> too long");
    p = malloc(n * 4);
    v->end = p + n;
    v->first = p;
    v->last = p;
    for (i = 0; i < n; i++) p[i] = *val;
    v->last = p + n;
}

/* 012EC0: DequePtr_PushBack (eax = d) - deque<T *>::push_back(val) */
void DequePtr_PushBack(msvc_ptrdeque *d, void *const *val)
{
    unsigned newoff, block;
    void **slot;
    if ((d->off + d->size) % DEQUE_PTR_BLOCK == 0 && d->mapsize <= (d->size + DEQUE_PTR_BLOCK) / DEQUE_PTR_BLOCK)
        DequePtr_Growmap(d, 1);
    newoff = d->off + d->size;
    block = newoff / DEQUE_PTR_BLOCK;
    if (d->mapsize <= block) block -= d->mapsize;
    if (!d->map[block]) d->map[block] = malloc(DEQUE_PTR_BLOCK * sizeof(void *));
    slot = d->map[block] + newoff % DEQUE_PTR_BLOCK;
    if (slot) *slot = *val;
    d->size++;
}

/* 012F40: DequePtr_Tidy (esi = d) - deque<T *>::_Tidy(): pops everything, frees the blocks and the map */
void DequePtr_Tidy(msvc_ptrdeque *d)
{
    unsigned i;
    while (d->size) {
        if (d->size && --d->size == 0) d->off = 0;
    }
    for (i = d->mapsize; i > 0; i--)
        if (d->map[i - 1]) free(d->map[i - 1]);
    if (d->map) free(d->map);
    d->mapsize = 0;
    d->map = 0;
}

/* 0131C0: DequePtr_Growmap (ebx = d) - deque<T *>::_Growmap(count): a larger block map, the blocks in front of off
 * wrapped around behind the others */
void DequePtr_Growmap(msvc_ptrdeque *d, unsigned count)
{
    unsigned inc, boff;
    void ***nmap, ***p;
    if (0x0FFFFFFFu - d->mapsize < count) Sys_Error("deque<T> too long");
    inc = d->mapsize / 2;
    if (inc < 8) inc = 8;
    if (count < inc && d->mapsize <= 0x0FFFFFFFu - inc) count = inc;
    boff = d->off / DEQUE_PTR_BLOCK;
    nmap = malloc((d->mapsize + count) * sizeof(void *));
    p = nmap + boff;
    memmove(p, d->map + boff, (d->mapsize - boff) * sizeof(void *));
    p += d->mapsize - boff;
    if (boff <= count) {
        unsigned i;
        memmove(p, d->map, boff * sizeof(void *));
        p += boff;
        for (i = 0; i < count - boff; i++) p[i] = 0;
        for (i = 0; i < boff; i++) nmap[i] = 0;
    } else {
        unsigned i;
        memmove(p, d->map, count * sizeof(void *));
        memmove(nmap, d->map + count, (boff - count) * sizeof(void *));
        p = nmap + (boff - count);
        for (i = 0; i < count; i++) p[i] = 0;
    }
    if (d->map) free(d->map);
    d->map = nmap;
    d->mapsize += count;
}

/* 0134F0: Vec16_Ufill (eax = dest, ecx = n, edx = val) - uninitialized_fill_n of 16-byte elements */
void Vec16_Ufill(void *dest, unsigned n, const void *val)
{
    unsigned *d = dest;
    const unsigned *v = val;
    for (; n; n--, d += 4)
        if (d) {
            d[0] = v[0];
            d[1] = v[1];
            d[2] = v[2];
            d[3] = v[3];
        }
}
