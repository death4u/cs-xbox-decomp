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
    if (0x0FFFFFFFu - d->mapsize < count) DequePtr_Xlen();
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

/* 0133D0: DequePtr_Xlen (untested: throws length_error) - deque<T>::_Xlen() */
void DequePtr_Xlen(void)
{
    Sys_Error("deque<T> too long");
}

/* 0134B0: MStr_ConstructCStr (ecx = s) - basic_string(const char *) */
msvc_string *MStr_ConstructCStr(msvc_string *s, const char *p)
{
    const char *e = p;
    s->res = 15;
    s->size = 0;
    s->bx.buf[0] = 0;
    while (*e++) ;
    MStr_AssignPtr(s, p, e - (p + 1));
    return s;
}

/* 013530: StrPair4_Construct (stdcall) - two strings copied, four ints */
strpair4 *StrPair4_Construct(strpair4 *o, const msvc_string *a, const msvc_string *b, int i0, int i1, int i2, int i3)
{
    MSTR_INIT(&o->a);
    MStr_AssignSub(&o->a, a, 0, MSTR_NPOS);
    MSTR_INIT(&o->b);
    MStr_AssignSub(&o->b, b, 0, MSTR_NPOS);
    o->i[0] = i0;
    o->i[3] = i3;
    o->i[1] = i1;
    o->i[2] = i2;
    return o;
}

/* 0135C0: MStr_ConstructCopyEsi (esi = s) - basic_string(const basic_string &src) */
msvc_string *MStr_ConstructCopyEsi(msvc_string *s, const msvc_string *src)
{
    s->size = 0;
    s->res = 15;
    s->bx.buf[0] = 0;
    MStr_AssignSub(s, src, 0, MSTR_NPOS);
    return s;
}

/* 0135F0: MStr_ConstructSecond (esi = s) - a copy of the second string of a pair<string, string> */
msvc_string *MStr_ConstructSecond(msvc_string *s, const msvc_string *pair)
{
    s->size = 0;
    s->res = 15;
    s->bx.buf[0] = 0;
    MStr_AssignSub(s, &pair[1], 0, MSTR_NPOS);
    return s;
}

/* 014850: MapSI_PairConstruct (esi = p) - pair<const string, int>(key, val) */
mapsi_pair *MapSI_PairConstruct(mapsi_pair *p, const msvc_string *key, const int *val)
{
    p->key.size = 0;
    p->key.res = 15;
    p->key.bx.buf[0] = 0;
    MStr_AssignSub(&p->key, key, 0, MSTR_NPOS);
    p->val = *val;
    return p;
}

/* 014880: TreeI_EraseSub (ecx = tree) - _Tree::_Erase(n): frees a subtree of 0x18-byte nodes */
void TreeI_EraseSub(void *tree, treei_node *n)
{
    while (!n->isnil) {
        treei_node *l;
        TreeI_EraseSub(tree, n->right);
        l = n->left;
        if (n) free(n);
        n = l;
    }
}

/* 0148C0: MapSI_EraseSub (ecx = m) - _Tree::_Erase(n) of map<string, int> */
void MapSI_EraseSub(mapsi_map *m, mapsi_node *n)
{
    while (!n->isnil) {
        mapsi_node *l;
        MapSI_EraseSub(m, n->right);
        l = n->left;
        MapSI_DestroyVal(n);
        if (n) free(n);
        n = l;
    }
}

/* 014930: MStr_AppendSub (ebx = s, ecx = src, eax = n) - basic_string::append(const basic_string &src, pos, n) */
msvc_string *MStr_AppendSub(msvc_string *s, const msvc_string *src, unsigned pos, unsigned n)
{
    unsigned num;
    if (src->size < pos) Sys_Error("invalid string position");
    if (src->size - pos < n) n = src->size - pos;
    if (MSTR_NPOS - s->size <= n) Sys_Error("string too long");
    if (n) {
        num = s->size + n;
        if (MStr_Grow(s, num, 0)) {
            memmove(MSTR(s) + s->size, MSTR(src) + pos, n);
            s->size = num;
            MSTR(s)[num] = 0;
        }
    }
    return s;
}

/* 014B20: MapSI_Rrotate (ecx = where) - _Tree::_Rrotate */
void MapSI_Rrotate(mapsi_node *where, mapsi_map *m)
{
    mapsi_node *y = where->left;
    where->left = y->right;
    if (!y->right->isnil) y->right->parent = where;
    y->parent = where->parent;
    if (where == m->head->parent) m->head->parent = y;
    else if (where == where->parent->right) where->parent->right = y;
    else where->parent->left = y;
    y->right = where;
    where->parent = y;
}

/* 014B80: MapSI_BuyNode (stdcall) - _Tree::_Buynode(left, parent, right, val, color) */
mapsi_node *MapSI_BuyNode(mapsi_node *l, mapsi_node *p, mapsi_node *r, const mapsi_pair *val, char color)
{
    mapsi_node *n = malloc(sizeof(mapsi_node));
    if (n) {
        n->left = l;
        n->parent = p;
        n->right = r;
        MSTR_INIT(&n->key);
        MStr_AssignSub(&n->key, &val->key, 0, MSTR_NPOS);
        n->val = val->val;
        n->color = color;
        n->isnil = 0;
    }
    return n;
}

/* 014C30: MapSI_BuyHead - _Tree::_Buynode(): the head node (black, not nil) */
mapsi_node *MapSI_BuyHead(void)
{
    mapsi_node *n = malloc(sizeof(mapsi_node));
    if (n) n->left = 0;
    if (&n->parent) n->parent = 0;
    if (&n->right) n->right = 0;
    n->color = 1;
    n->isnil = 0;
    return n;
}

/* 014C70: MapSI_Dec (edx = it) - _Tree::iterator::_Dec() */
void MapSI_Dec(mapsi_node **it)
{
    mapsi_node *n = *it, *p;
    if (n->isnil) {
        *it = n->right;
        return;
    }
    if (!n->left->isnil) {
        n = n->left;
        while (!n->right->isnil) n = n->right;
        *it = n;
        return;
    }
    p = n->parent;
    while (!p->isnil && *it == p->left) {
        *it = p;
        p = p->parent;
    }
    if (!p->isnil) *it = p;
}

/* 014CF0: MStr_Concat (esi = out) - operator+(const string &a, const string &b) */
msvc_string *MStr_Concat(msvc_string *out, const msvc_string *a, const msvc_string *b)
{
    msvc_string tmp;
    MSTR_INIT(&tmp);
    MStr_AssignSub(&tmp, a, 0, MSTR_NPOS);
    MStr_AppendSub(&tmp, b, 0, MSTR_NPOS);
    MSTR_INIT(out);
    MStr_AssignSub(out, &tmp, 0, MSTR_NPOS);
    if (tmp.res >= 16 && tmp.bx.ptr) free(tmp.bx.ptr);
    return out;
}

/* 014D90: MapSI_PairCopy (esi = dst, edi = src) - pair<const string, int> copy constructor */
mapsi_pair *MapSI_PairCopy(mapsi_pair *dst, const mapsi_pair *src)
{
    MSTR_INIT(&dst->key);
    MStr_AssignSub(&dst->key, &src->key, 0, MSTR_NPOS);
    dst->val = src->val;
    return dst;
}

/* 014DC0: VecPtr_Copy (ecx = first, eax = last) - std::copy of pointers; returns the end of dest */
void **VecPtr_Copy(void **first, void **last, void **dest)
{
    unsigned n = last - first;
    memmove(dest, first, n * sizeof(void *));
    return dest + n;
}

/* 014DF0: MapSI_DestroyVal (esi = n) - destroys the node's key string */
void MapSI_DestroyVal(mapsi_node *n)
{
    MStr_Destroy(&n->key);
}

/* 018560: MStr_AppendPtr (edx = s, ecx = p, eax = n) - basic_string::append(const char *p, n) */
msvc_string *MStr_AppendPtr(msvc_string *s, const char *p, unsigned n)
{
    unsigned num;
    if (p >= MSTR(s) && p < MSTR(s) + s->size)   /* a piece of itself */
        return MStr_AppendSub(s, s, p - MSTR(s), n);
    if (MSTR_NPOS - s->size <= n) Sys_Error("string too long");
    if (n) {
        num = s->size + n;
        if (MStr_Grow(s, num, 0)) {
            memmove(MSTR(s) + s->size, p, n);
            s->size = num;
            MSTR(s)[num] = 0;
        }
    }
    return s;
}

/* 018730: MStr_InsertCh (esi = s, eax = pos) - basic_string::insert(pos, n, ch) */
msvc_string *MStr_InsertCh(msvc_string *s, unsigned pos, unsigned n, int ch)
{
    unsigned num, i;
    if (s->size < pos) Sys_Error("invalid string position");
    if (MSTR_NPOS - s->size <= n) Sys_Error("string too long");
    if (n) {
        num = s->size + n;
        if (MStr_Grow(s, num, 0)) {
            char *p = MSTR(s);
            memmove(p + pos + n, p + pos, s->size - pos);
            for (i = 0; i < n; i++) p[pos + i] = (char)ch;
            s->size = num;
            MSTR(s)[num] = 0;
        }
    }
    return s;
}

/* 0AEAA0: MapIS_BuyNode (ecx = val, stdcall) - _Tree::_Buynode(left, parent, right, val, color) of map<int, string> */
mapis_node *MapIS_BuyNode(const mapis_pair *val, mapis_node *l, mapis_node *p, mapis_node *r, char color)
{
    mapis_node *n = malloc(sizeof(mapis_node));
    if (n) {
        n->parent = p;
        n->left = l;
        n->right = r;
        n->key = val->key;
        MSTR_INIT(&n->val);
        MStr_AssignSub(&n->val, &val->val, 0, MSTR_NPOS);
        n->color = color;
        n->isnil = 0;
    }
    return n;
}

/* 0AEB50: MapSI_Inc (edx = it) - _Tree::iterator::_Inc() */
void MapSI_Inc(mapsi_node **it)
{
    mapsi_node *n = *it, *p;
    if (n->isnil) return;
    if (!n->right->isnil) {
        n = n->right;
        while (!n->left->isnil) n = n->left;
        *it = n;
        return;
    }
    p = n->parent;
    while (!p->isnil && *it == p->right) {
        *it = p;
        p = p->parent;
    }
    *it = p;
}

/* 0AEBB0: MapSI_Max (eax = n) - _Tree::_Max: the rightmost node below n */
mapsi_node *MapSI_Max(mapsi_node *n)
{
    while (!n->right->isnil) n = n->right;
    return n;
}

/* 0AEBD0: MStr_ConcatCS (esi = out, ecx = a) - operator+(const char *a, const string &b) */
msvc_string *MStr_ConcatCS(msvc_string *out, const char *a, const msvc_string *b)
{
    msvc_string tmp;
    MSTR_INIT(&tmp);
    MStr_AssignCStr(&tmp, a);
    MStr_AppendSub(&tmp, b, 0, MSTR_NPOS);
    MSTR_INIT(out);
    MStr_AssignSub(out, &tmp, 0, MSTR_NPOS);
    if (tmp.res >= 16 && tmp.bx.ptr) free(tmp.bx.ptr);
    return out;
}

/* 0AF920: MStr_ConcatSC (esi = out, edi = b) - operator+(const string &a, const char *b) */
msvc_string *MStr_ConcatSC(msvc_string *out, const msvc_string *a, const char *b)
{
    msvc_string tmp;
    const char *e = b;
    MSTR_INIT(&tmp);
    MStr_AssignSub(&tmp, a, 0, MSTR_NPOS);
    while (*e++) ;
    MStr_AppendPtr(&tmp, b, e - (b + 1));
    MSTR_INIT(out);
    MStr_AssignSub(out, &tmp, 0, MSTR_NPOS);
    if (tmp.res >= 16 && tmp.bx.ptr) free(tmp.bx.ptr);
    return out;
}

/* 0BB7C0: MStr_ConstructSub (esi = s, edx = src, ecx = pos) - basic_string(const basic_string &src, pos, n) */
msvc_string *MStr_ConstructSub(msvc_string *s, const msvc_string *src, unsigned pos, unsigned n)
{
    s->size = 0;
    s->res = 15;
    s->bx.buf[0] = 0;
    MStr_AssignSub(s, src, pos, n);
    return s;
}

/* 0C92C0: MapSI_PairConstructV (esi = p) - pair<const string, int>(key, val) */
mapsi_pair *MapSI_PairConstructV(mapsi_pair *p, const msvc_string *key, int val)
{
    p->key.size = 0;
    p->key.res = 15;
    p->key.bx.buf[0] = 0;
    MStr_AssignSub(&p->key, key, 0, MSTR_NPOS);
    p->val = val;
    return p;
}

/* 0DE810: VecStr_Ucopy2 - uninitialized_copy of strings (another instantiation); returns the end of dest */
msvc_string *VecStr_Ucopy2(msvc_string *first, msvc_string *last, msvc_string *dest)
{
    for (; first != last; first++, dest++)
        if (dest) {
            MSTR_INIT(dest);
            MStr_AssignSub(dest, first, 0, MSTR_NPOS);
        }
    return dest;
}

/* 1B7140: StrPair_Construct (stdcall) - pair<string, string>(a, b) */
msvc_string *StrPair_Construct(msvc_string pair[2], const msvc_string *a, const msvc_string *b)
{
    MSTR_INIT(&pair[0]);
    MStr_AssignSub(&pair[0], a, 0, MSTR_NPOS);
    MSTR_INIT(&pair[1]);
    MStr_AssignSub(&pair[1], b, 0, MSTR_NPOS);
    return pair;
}

/* 1B7B20: StrPair_Copy (ecx = src) - pair<string, string> copy constructor */
msvc_string *StrPair_Copy(msvc_string pair[2], const msvc_string src[2])
{
    MSTR_INIT(&pair[0]);
    MStr_AssignSub(&pair[0], &src[0], 0, MSTR_NPOS);
    MSTR_INIT(&pair[1]);
    MStr_AssignSub(&pair[1], &src[1], 0, MSTR_NPOS);
    return pair;
}

/* 0BC370: WStr_Erase (esi = s, eax = n) - wstring::erase(pos, n) */
msvc_wstring *WStr_Erase(msvc_wstring *s, unsigned pos, unsigned n)
{
    unsigned rest;
    if (s->size < pos) Sys_Error("invalid string position");
    rest = s->size - pos;
    if (rest < n) n = rest;
    if (n) {
        unsigned short *p = WSTR(s);
        memmove(p + pos, p + pos + n, (rest - n) * 2);
        s->size -= n;
        WSTR(s)[s->size] = 0;
    }
    return s;
}

/* 0D9C10: WStr_Compare (ecx = s, edi = pos, eax = n) - wstring::compare(pos, n, p, cnt) */
int WStr_Compare(const msvc_wstring *s, unsigned pos, unsigned n, const unsigned short *p, unsigned cnt)
{
    if (s->size < pos) Sys_Error("invalid string position");
    if (s->size - pos < n) n = s->size - pos;
    if (n) {
        const unsigned short *a = WSTR(s) + pos;
        unsigned k = n < cnt ? n : cnt;
        for (; k; k--, a++, p++)
            if (*a != *p) return *a < *p ? -1 : 1;
    }
    if (n < cnt) return -1;
    return n != cnt;
}

/* 0DCF70: VecStr_CopyConstruct (ecx = src) - vector<string>(const vector<string> &src) */
msvc_strvec *VecStr_CopyConstruct(msvc_strvec *v, const msvc_strvec *src)
{
    unsigned n = src->first ? (unsigned)(src->last - src->first) : 0;
    v->first = v->last = v->end = 0;
    if (n) {
        if (n > 0x9249249u) Sys_Error("vector<T> too long");
        v->first = malloc(n * sizeof(msvc_string));
        v->last = v->first;
        v->end = v->first + n;
        v->last = VecStr_Ucopy2(src->first, src->last, v->first);
    }
    return v;
}

/* 0DD3C0: VecStr_Buy (esi = v, eax = n) - vector<string>::_Buy(n): room for n, empty; false for n = 0 */
int VecStr_Buy(msvc_strvec *v, unsigned n)
{
    v->first = v->last = v->end = 0;
    if (!n) return 0;
    if (n > 0x9249249u) Sys_Error("vector<T> too long");
    v->first = malloc(n * sizeof(msvc_string));
    v->last = v->first;
    v->end = v->first + n;
    return 1;
}

/* 0DD470: Vec120_Buy (esi = v, eax = n) - vector<T>::_Buy(n) of 0x78-byte elements */
int Vec120_Buy(msvc_vec *v, unsigned n)
{
    char *p;
    v->first = v->last = v->end = 0;
    if (!n) return 0;
    if (n > 0x2222222u) Sys_Error("vector<T> too long");
    p = malloc(n * 0x78);
    v->first = p;
    v->last = p;
    v->end = p + n * 0x78;
    return 1;
}
