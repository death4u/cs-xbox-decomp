/* mstring_w12.c - std::string (MSVC 7.1 basic_string<char>) members instantiated at 0x012000-0x019000, and the
 * vector<string> insert helpers the SXWad reader uses (agent w12).  Out-of-range / too-long throws -> Sys_Error. */
#include "mstring_w12.h"
void *malloc(unsigned n);
void free(void *p);
void *memcpy(void *d, const void *s, unsigned n);
void *memmove(void *d, const void *s, unsigned n);
void Sys_Error(const char *fmt, ...);
void MStr_DestroyRange(msvc_string *first, msvc_string *last);   /* 0DA140 (msvc_stl_w9.c) */

static void MStr_Xran(void) { Sys_Error("invalid string position"); }
static void MStr_Xlen(void) { Sys_Error("string too long"); }

/* 012C30: MStr_AssignSub (ecx = s) - basic_string::assign(const basic_string &src, pos, n) */
msvc_string *MStr_AssignSub(msvc_string *s, const msvc_string *src, unsigned pos, unsigned n)
{
    unsigned num;
    if (src->size < pos) MStr_Xran();
    num = src->size - pos;
    if (n < num) num = n;
    if (s == src) {
        MStr_Erase(s, pos + num, MSTR_NPOS);
        MStr_Erase(s, 0, pos);
    } else if (MStr_Grow(s, num, 0)) {
        memcpy(MSTR(s), MSTR(src) + pos, num);
        s->size = num;
        MSTR(s)[num] = 0;
    }
    return s;
}

/* 012D50: MStr_TidyN (ecx = s) - basic_string::_Tidy(built, newsize): back into the object's own buffer, keeping
 * the first newsize characters */
void MStr_TidyN(msvc_string *s, int built, unsigned newsize)
{
    if (built && s->res >= 16) {
        char *p = s->bx.ptr;
        if (newsize) memcpy(s->bx.buf, p, newsize);
        if (p) free(p);
    }
    s->size = newsize;
    s->res = 15;
    s->bx.buf[newsize] = 0;
}

/* 012FB0: MStr_AssignPtr (ecx = s) - basic_string::assign(const char *p, n) */
msvc_string *MStr_AssignPtr(msvc_string *s, const char *p, unsigned n)
{
    if (p >= MSTR(s) && p < MSTR(s) + s->size)   /* a piece of itself */
        return MStr_AssignSub(s, s, p - MSTR(s), n);
    if (MStr_Grow(s, n, 0)) {
        memcpy(MSTR(s), p, n);
        s->size = n;
        MSTR(s)[n] = 0;
    }
    return s;
}

/* 0130A0: MStr_Erase (ecx = s) - basic_string::erase(pos, n) */
msvc_string *MStr_Erase(msvc_string *s, unsigned pos, unsigned n)
{
    if (s->size < pos) MStr_Xran();
    if (s->size - pos < n) n = s->size - pos;
    if (n) {
        char *p = MSTR(s);
        memmove(p + pos, p + pos + n, s->size - pos - n);
        s->size -= n;
        MSTR(s)[s->size] = 0;
    }
    return s;
}

/* 013120: MStr_Grow (ecx = s) - basic_string::_Grow(n, trim): makes room for n characters; true if n > 0 */
int MStr_Grow(msvc_string *s, unsigned n, int trim)
{
    if (n == MSTR_NPOS) MStr_Xlen();
    if (s->res < n)
        MStr_Copy(s, n, s->size);
    else if (trim && n < 16)
        MStr_TidyN(s, 1, n < s->size ? n : s->size);
    else if (n == 0) {
        s->size = 0;
        MSTR(s)[0] = 0;
    }
    return n != 0;
}

/* 013310: MStr_Copy (ecx = s) - basic_string::_Copy(newsize, oldlen): a new heap buffer for at least newsize
 * characters (grows by half), keeping the first oldlen */
void MStr_Copy(msvc_string *s, unsigned newsize, unsigned oldlen)
{
    unsigned newres = newsize | 15;
    char *p;
    if (newres > 0xFFFFFFFEu)
        newres = newsize;
    else if (newres / 3 < s->res / 2 && s->res <= 0xFFFFFFFEu - s->res / 2)
        newres = s->res + s->res / 2;
    p = malloc(newres + 1);
    if (oldlen) memcpy(p, MSTR(s), oldlen);
    if (s->res >= 16 && s->bx.ptr) free(s->bx.ptr);
    s->bx.ptr = p;
    s->res = newres;
    s->size = oldlen;
    MSTR(s)[oldlen] = 0;
}

/* 014900: MStr_Less (ecx = a, eax = b) - a < b */
int MStr_Less(const msvc_string *a, const msvc_string *b)
{
    return MStr_Compare(a, 0, a->size, MSTR(b), b->size) < 0;
}

/* 014E20: MStr_Compare (ecx = s) - basic_string::compare(pos, n, p, cnt): <0, 0, >0 */
int MStr_Compare(const msvc_string *s, unsigned pos, unsigned n, const char *p, unsigned cnt)
{
    if (s->size < pos) MStr_Xran();
    if (s->size - pos < n) n = s->size - pos;
    if (n) {
        const unsigned char *a = (const unsigned char *)MSTR(s) + pos, *b = (const unsigned char *)p;
        unsigned k = n < cnt ? n : cnt;
        for (; k; k--, a++, b++)
            if (*a != *b) return *a < *b ? -1 : 1;
    }
    if (n < cnt) return -1;
    return n != cnt;
}

/* 018660: MStr_AppendCh (eax = n, esi = s, ch on the stack) - basic_string::append(n, ch) */
void MStr_AppendCh(msvc_string *s, unsigned n, int ch)
{
    unsigned num, i;
    if (MSTR_NPOS - s->size <= n) MStr_Xlen();
    if (!n) return;
    num = s->size + n;
    if (MStr_Grow(s, num, 0)) {
        char *p = MSTR(s) + s->size;
        for (i = 0; i < n; i++) p[i] = (char)ch;
        s->size = num;
        MSTR(s)[num] = 0;
    }
}

/* 0D9760: VecStr_Size (ecx = v) - vector<string>::size() */
unsigned VecStr_Size(const msvc_strvec *v)
{
    return v->first ? (unsigned)(v->last - v->first) : 0;
}

/* 0DD570: VecStr_InsertN (stdcall) - vector<string>::_Insert_n(where, n, val) */
void VecStr_InsertN(void *vp, msvc_string *where, unsigned n, const msvc_string *val)
{
    msvc_strvec *v = vp;
    msvc_string tmp;
    unsigned cap;
    MSTR_INIT(&tmp);
    MStr_AssignSub(&tmp, val, 0, MSTR_NPOS);
    cap = v->first ? (unsigned)(v->end - v->first) : 0;
    if (n) {
        if (0x9249249u - VecStr_Size(v) < n) Sys_Error("vector<T> too long");
        if (cap < VecStr_Size(v) + n) {   /* a new array */
            msvc_string *nv, *p;
            cap = 0x9249249u - cap / 2 < cap ? 0 : cap + cap / 2;
            if (cap < VecStr_Size(v) + n) cap = VecStr_Size(v) + n;
            nv = malloc(cap * sizeof(msvc_string));
            p = VecStr_Ucopy(v->first, where, nv);
            VecStr_Ufill(p, n, &tmp);
            VecStr_Ucopy(where, v->last, p + n);
            n += VecStr_Size(v);
            if (v->first) {
                MStr_DestroyRange(v->first, v->last);
                free(v->first);
            }
            v->end = nv + cap;
            v->last = nv + n;
            v->first = nv;
        } else if ((unsigned)(v->last - where) < n) {   /* the new ones reach past the end */
            VecStr_Ucopy(where, v->last, where + n);
            VecStr_Ufill(v->last, n - (unsigned)(v->last - where), &tmp);
            v->last += n;
            VecStr_FillAssign(where, v->last - n, &tmp);
        } else {
            msvc_string *oldend = v->last;
            v->last = VecStr_Ucopy(oldend - n, oldend, oldend);
            VecStr_CopyBackward(where, oldend - n, oldend);
            VecStr_FillAssign(where, where + n, &tmp);
        }
    }
    if (tmp.res >= 16 && tmp.bx.ptr) free(tmp.bx.ptr);
}

/* 0DDFC0: VecStr_FillAssign (eax = first, edi = last, ebx = val) - std::fill of strings */
void VecStr_FillAssign(msvc_string *first, msvc_string *last, const msvc_string *val)
{
    for (; first != last; first++) MStr_AssignSub(first, val, 0, MSTR_NPOS);
}

/* 0DDFE0: VecStr_CopyBackward (ebx = first, eax = last, ecx = dlast) - std::copy_backward of strings; returns the
 * start of the destination */
msvc_string *VecStr_CopyBackward(msvc_string *first, msvc_string *last, msvc_string *dlast)
{
    while (last != first) {
        last--;
        dlast--;
        MStr_AssignSub(dlast, last, 0, MSTR_NPOS);
    }
    return dlast;
}

/* 0DE4E0: VecStr_Ufill (ecx = n) - uninitialized_fill_n of strings */
void VecStr_Ufill(msvc_string *dest, unsigned n, const msvc_string *val)
{
    for (; n; n--, dest++)
        if (dest) {
            MSTR_INIT(dest);
            MStr_AssignSub(dest, val, 0, MSTR_NPOS);
        }
}

/* 0DE940: VecStr_Ucopy (ecx = first) - uninitialized_copy of strings; returns the end of the destination */
msvc_string *VecStr_Ucopy(msvc_string *first, msvc_string *last, msvc_string *dest)
{
    for (; first != last; first++, dest++)
        if (dest) {
            MSTR_INIT(dest);
            MStr_AssignSub(dest, first, 0, MSTR_NPOS);
        }
    return dest;
}

/* 1B7BA0: MStr_ConstructRange (ecx = first, callee pops 12) - basic_string(first, last) on an empty string:
 * reserve(last - first), then append each character */
void MStr_ConstructRange(const char *first, msvc_string *s, const char *last)
{
    unsigned size = s->size, cap = last - first;
    if (size <= cap && s->res != cap && MStr_Grow(s, cap, 1)) {
        s->size = size;
        MSTR(s)[size] = 0;
    }
    for (; first != last; first++) MStr_AppendCh(s, 1, (unsigned char)*first);
}
