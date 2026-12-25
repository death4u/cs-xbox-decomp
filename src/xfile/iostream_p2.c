/* iostream_p2.c (p2, round 8): the MSVC 7.1 iostream instantiation of the game, decompiled from default.xbe
 * (016300..0191F0; see iostream_p2.h).  The one game user is Water_LoadBumpMap (015EC0): its file name is built with a
 * std::ostringstream. */
#include "iostream_p2.h"
void *malloc(unsigned n);
void free(void *p);
void *memcpy(void *d, const void *s, unsigned n);

/* rep movsd; rep movsb: a forward copy a dword (then a byte) at a time, as the original (its result for overlapping
 * ranges is defined, unlike memcpy's) */
static void movs_copy(char *d, const char *s, unsigned n)
{
    unsigned i;
    for (i = n >> 2; i; i--) { uint32_t w; memcpy(&w, s, 4); memcpy(d, &w, 4); d += 4; s += 4; }
    for (i = n & 3; i; i--) *d++ = *s++;
}

static void fpos_out(msvc_fpos *ret, int off)          /* fpos(streamoff): _Fpos = _Fpz, _Mystate = _Stinit */
{
    ret->off = off; ret->fpos_lo = msvc_Fpz[0]; ret->fpos_hi = msvc_Fpz[1]; ret->state = msvc_Stinit;
}

/* 016540: Streambuf_Uflow (ecx = sb) */
int Streambuf_Uflow(msvc_streambuf *sb)
{
    if (SB_VCALL(sb, 0x10, sb_int0_t)(sb) == -1) return -1;
    --*sb->pIGcount;
    return (unsigned char)*(*sb->pIGnext)++;
}

/* 016570: Streambuf_Xsgetn (ecx = sb; ret 8) */
int Streambuf_Xsgetn(msvc_streambuf *sb, char *p, int n)
{
    int copied = 0;
    while (n > 0) {
        char *g = *sb->pIGnext; int avail;
        if (g && (avail = *sb->pIGcount) > 0) {
            if (n < avail) avail = n;
            movs_copy(p, g, avail);
            copied += avail; *sb->pIGcount -= avail; n -= avail; p += avail; *sb->pIGnext += avail;
        } else {
            int c = SB_VCALL(sb, 0x14, sb_int0_t)(sb);
            if (c == -1) break;
            *p++ = (char)c; copied++; n--;
        }
    }
    return copied;
}

/* 016610: Streambuf_Xsputn (ecx = sb; ret 8) */
int Streambuf_Xsputn(msvc_streambuf *sb, const char *p, int n)
{
    int copied = 0;
    while (n > 0) {
        char *q = *sb->pIPnext; int avail;
        if (q && (avail = *sb->pIPcount) > 0) {
            if (n < avail) avail = n;
            movs_copy(q, p, avail);
            copied += avail; *sb->pIPcount -= avail; n -= avail; p += avail; *sb->pIPnext += avail;
        } else {
            if (SB_VCALL(sb, 0x04, sb_int1_t)(sb, (unsigned char)*p) == -1) break;
            p++; copied++; n--;
        }
    }
    return copied;
}

/* 0166C0: Streambuf_Seekoff (ecx = sb; ret 10h) - the base class cannot seek */
msvc_fpos *Streambuf_Seekoff(msvc_streambuf *sb, msvc_fpos *ret, int off, int way, int mode)
{
    fpos_out(ret, msvc_BADOFF); return ret;
}

/* 0166F0: Streambuf_Seekpos (ecx = sb; ret 20h) */
msvc_fpos *Streambuf_Seekpos(msvc_streambuf *sb, msvc_fpos *ret, msvc_fpos pos, int mode)
{
    fpos_out(ret, msvc_BADOFF); return ret;
}

/* 016720: Streambuf_Setbuf (ecx = sb; ret 8) */
msvc_streambuf *Streambuf_Setbuf(msvc_streambuf *sb, char *p, int n)
{
    return sb;
}

/* 0168B0: Stringbuf_Overflow (ecx = sb; ret 4) - append a character, growing the buffer by half (at least 32) */
int Stringbuf_Overflow(msvc_stringbuf *s, int meta)
{
    msvc_streambuf *sb = &s->sb;
    char *p = *sb->pIPnext;
    if ((s->mystate & SB_APPEND) && p && p < s->seekhigh) {          /* setp(pbase, seekhigh, epptr) */
        *sb->pIPcount = *sb->pIPcount + (int)(intptr_t)p - (int)(intptr_t)s->seekhigh;
        *sb->pIPnext = s->seekhigh;
    }
    if (meta == -1) return 0;
    p = *sb->pIPnext;
    if (p && (uintptr_t)p < (uintptr_t)p + (unsigned)*sb->pIPcount) goto put;
    if (s->mystate & SB_CONSTANT) return -1;
    {
        unsigned oldsize = p ? (unsigned)(*sb->pIPcount - (int)(intptr_t)*sb->pIGfirst + (int)(intptr_t)p) : 0;
        unsigned newsize = oldsize, inc = oldsize >> 1;
        char *buf = 0;
        if (inc < 0x20) inc = 0x20;
        while (inc > 0 && 0x7FFFFFFFu - inc < newsize) inc >>= 1;
        if (inc > 0) { newsize += inc; buf = malloc(newsize); }
        if (oldsize > 0) movs_copy(buf, *sb->pIGfirst, oldsize);
        if ((s->mystate & SB_ALLOCATED) && *sb->pIGfirst) free(*sb->pIGfirst);
        s->mystate |= SB_ALLOCATED;
        if (oldsize == 0) {
            s->seekhigh = buf;
            *sb->pIPfirst = buf; *sb->pIPnext = buf; *sb->pIPcount = (int)newsize;
            if (s->mystate & SB_NOREAD) goto noread;
            *sb->pIGfirst = buf; *sb->pIGnext = buf; *sb->pIGcount = 1;
        } else {
            char *eback = *sb->pIGfirst, *np;
            s->seekhigh += buf - eback;
            np = *sb->pIPnext - eback + buf;
            *sb->pIPfirst += buf - eback;
            *sb->pIPnext = np;
            *sb->pIPcount = (int)(intptr_t)buf - (int)(intptr_t)np + (int)newsize;
            if (s->mystate & SB_NOREAD) {
            noread:
                *sb->pIGfirst = buf; *sb->pIGnext = 0; *sb->pIGcount = (int)(intptr_t)buf;
            } else {
                char *g = *sb->pIGnext - *sb->pIGfirst + buf;
                np = *sb->pIPnext;
                *sb->pIGfirst = buf; *sb->pIGnext = g; *sb->pIGcount = (int)(np - g) + 1;
            }
        }
    }
put:
    --*sb->pIPcount;
    *(*sb->pIPnext)++ = (char)meta;
    return meta;
}

/* 016AA0: Stringbuf_Pbackfail (ecx = sb; ret 4) */
int Stringbuf_Pbackfail(msvc_stringbuf *s, int meta)
{
    msvc_streambuf *sb = &s->sb;
    char *g = *sb->pIGnext;
    if (!g || g <= *sb->pIGfirst) return -1;
    if (meta != -1 && (char)meta != g[-1] && (s->mystate & SB_CONSTANT)) return -1;
    ++*sb->pIGcount; --*sb->pIGnext;
    if (meta == -1) return 0;
    **sb->pIGnext = (char)meta;
    return meta;
}

/* 016B00: Stringbuf_Underflow (ecx = sb) */
int Stringbuf_Underflow(msvc_stringbuf *s)
{
    msvc_streambuf *sb = &s->sb;
    char *g = *sb->pIGnext, *p;
    if (!g) return -1;
    if ((uintptr_t)*sb->pIGnext < (uintptr_t)*sb->pIGnext + (unsigned)*sb->pIGcount) return (unsigned char)*g;
    if (s->mystate & SB_NOREAD) return -1;
    p = *sb->pIPnext;
    if (!p || (p <= g && s->seekhigh <= g)) return -1;
    if (s->seekhigh < p) s->seekhigh = p;
    *sb->pIGcount = (int)(s->seekhigh - *sb->pIGnext);
    return (unsigned char)**sb->pIGnext;
}

/* 016B70: Stringbuf_Seekoff (ecx = sb; ret 10h; way: 0 beg, 1 cur, 2 end; mode: 1 in, 2 out) */
msvc_fpos *Stringbuf_Seekoff(msvc_stringbuf *s, msvc_fpos *ret, int off, int way, int mode)
{
    msvc_streambuf *sb = &s->sb;
    char *p = *sb->pIPnext, *g;
    if (p && s->seekhigh < p) s->seekhigh = p;
    if ((mode & 1) && (g = *sb->pIGnext) != 0) {
        if (way == 2) off += (int)(s->seekhigh - *sb->pIGfirst);
        else if (way == 1 && !(mode & 2)) off += (int)(g - *sb->pIGfirst);
        else if (way != 0) off = msvc_BADOFF;
        if (off < 0 || off > (int)(s->seekhigh - *sb->pIGfirst)) off = msvc_BADOFF;
        else {
            int d = (int)(*sb->pIGfirst - g) + off;
            *sb->pIGcount -= d; *sb->pIGnext += d;
            if ((mode & 2) && (p = *sb->pIPnext) != 0) {
                char *ng = *sb->pIGnext;
                int c = *sb->pIPcount + (int)(intptr_t)p;
                *sb->pIPnext = ng; *sb->pIPcount = c - (int)(intptr_t)ng;
            }
        }
    } else if ((mode & 2) && (p = *sb->pIPnext) != 0) {
        if (way == 2) off += (int)(s->seekhigh - *sb->pIGfirst);
        else if (way == 1) off += (int)(p - *sb->pIGfirst);
        else if (way != 0) off = msvc_BADOFF;
        if (off < 0 || off > (int)(s->seekhigh - *sb->pIGfirst)) off = msvc_BADOFF;
        else {
            int d = (int)(*sb->pIGfirst - p) + off;
            *sb->pIPcount -= d; *sb->pIPnext += d;
        }
    } else off = msvc_BADOFF;
    fpos_out(ret, off); return ret;
}

/* 016CE0: Stringbuf_Seekpos (ecx = sb; ret 20h) */
msvc_fpos *Stringbuf_Seekpos(msvc_stringbuf *s, msvc_fpos *ret, msvc_fpos pos, int mode)
{
    msvc_streambuf *sb = &s->sb;
    int off = pos.off + (int)pos.fpos_lo;
    char *p = *sb->pIPnext;
    if (p && s->seekhigh < p) s->seekhigh = p;
    if (off != msvc_BADOFF) {
        if ((mode & 1) && *sb->pIGnext) {
            if (off < 0 || off > (int)(s->seekhigh - *sb->pIGfirst)) off = msvc_BADOFF;
            else {
                int d = (int)(*sb->pIGfirst - *sb->pIGnext) + off;       /* gbump */
                *sb->pIGcount -= d; *sb->pIGnext += d;
                if ((mode & 2) && (p = *sb->pIPnext) != 0) {              /* setp(pbase, gptr, epptr) */
                    char *g = *sb->pIGnext;
                    int c = *sb->pIPcount + (int)(intptr_t)p;
                    *sb->pIPnext = g; *sb->pIPcount = c - (int)(intptr_t)g;
                }
            }
        } else if ((mode & 2) && (p = *sb->pIPnext) != 0) {
            if (off < 0 || off > (int)(s->seekhigh - *sb->pIGfirst)) off = msvc_BADOFF;
            else {
                int d = (int)(*sb->pIGfirst - p) + off;                  /* pbump */
                *sb->pIPcount -= d; *sb->pIPnext += d;
            }
        } else off = msvc_BADOFF;
    }
    fpos_out(ret, off); return ret;
}

/* ---- constructors, destructors, sentry (MSVC thiscall / register conventions noted per function) ---- */
typedef void *(MSTHIS *deldtor_t)(void *, unsigned);
typedef char (MSTHIS *widen_t)(msvc_facet *, int);   /* the char argument passed on as a whole dword, as the original */

/* a locale's reference dropped (locale::~locale, inlined): the facet deleted with its last reference */
static void facet_release(msvc_facet *f)
{
    msvc_lockit lock;
    Lockit_Construct(&lock, 0);
    if (f->refs > 0 && f->refs < 0xFFFFFFFFu) f->refs--;
    if (f->refs) f = 0;
    Lockit_Destruct(&lock);
    if (f) ((deldtor_t)((void *const *)f->vtbl)[0])(f, 1);
}

/* 0162D0: Ostringstream_Destroy (eax = ss) - ~basic_ostringstream() of a complete object */
void Ostringstream_Destroy(void *ss)
{
    msvc_ios *ios = (msvc_ios *)((char *)ss + 0x4C);
    Ostringstream_Destruct(ios);
    BasicIos_Destruct(ios);
}

/* 0162F0: Ostream_Destruct (ecx = the object + 4) - ~basic_ostream() */
void Ostream_Destruct(void *p)
{
    char *os = (char *)p - 4;
    *(void *const **)(os + (*(const int *const *)os)[1]) = msvc_vt_ostream_ios;
}

/* 016470: Ostream_Flush (esi = os) - basic_ostream::flush() */
void *Ostream_Flush(void *os)
{
    msvc_ios *ios = OS_IOS(os);
    int err = 0;
    if (!((unsigned char)ios->state & 6) && ((sb_int0_t)ios->strbuf->vtbl[0x2C / 4])(ios->strbuf) == -1) err = 4;
    ios = OS_IOS(os);
    if (err) IosBase_Clear(ios, ios->state | err | (ios->strbuf ? 0 : 4), 0);
    return os;
}

/* 0164C0: BasicIos_Destruct (ecx = ios) - ~basic_ios() */
void BasicIos_Destruct(msvc_ios *ios)
{
    ios->vtbl = msvc_vt_basic_ios;
    IosBase_Destruct(ios);
}

/* 0164D0: Streambuf_Destruct (ecx = sb) - ~basic_streambuf(): the locale released, the mutex destroyed */
void Streambuf_Destruct(msvc_streambuf *sb)
{
    msvc_facet **loc = sb->plocale;
    sb->vtbl = msvc_vt_streambuf;
    if (loc) {
        if (*loc) facet_release(*loc);
        free(loc);
    }
    Mutex_Destruct(&sb->mylock);
}

/* 016730: Ostringstream_Construct (stack: ss, mode; ecx: non-zero to construct the virtual base) */
void *Ostringstream_Construct(void *ss, int mode, int most_derived)
{
    char *o = ss;
    msvc_ios *ios;
    if (most_derived) {
        *(const int **)o = msvc_vbt_ostringstream;
        *(void *const **)(o + 0x4C) = msvc_vt_basic_ios;
    }
    *(void *const **)(o + (*(const int *const *)o)[1]) = msvc_vt_ostream_ios;
    ios = OS_IOS(o);
    IosBase_Init(ios);                                      /* basic_ios::init(&stringbuf) */
    ios->strbuf = (msvc_streambuf *)(o + 4);
    ios->tiestr = 0;
    ios->fillch = BasicIos_Widen(ios, ' ');
    if (!ios->strbuf) IosBase_Clear(ios, ios->state | 4 | 4, 0);
    ios->stdstr = 0;
    *(void *const **)(o + (*(const int *const *)o)[1]) = msvc_vt_ostringstream_ios;
    Stringbuf_Construct((msvc_stringbuf *)(o + 4), mode | 2);
    return o;
}

/* 016800: Ostringstream_Destruct (ecx = its basic_ios, at +4C) */
void Ostringstream_Destruct(void *p)
{
    char *o = (char *)p - 0x4C;
    msvc_stringbuf *sb = (msvc_stringbuf *)(o + 4);
    *(void *const **)(o + (*(const int *const *)o)[1]) = msvc_vt_ostringstream_ios;
    sb->sb.vtbl = msvc_vt_stringbuf;
    Stringbuf_Tidy(sb);
    Streambuf_Destruct(&sb->sb);
    *(void *const **)(o + (*(const int *const *)o)[1]) = msvc_vt_ostream_ios;
}

/* 016870: Ostringstream_Str (eax = ss, ecx = result) - str() */
msvc_string *Ostringstream_Str(void *ss, msvc_string *result)
{
    Stringbuf_Str(result, (const msvc_stringbuf *)((char *)ss + 4));
    return result;
}

/* 016890: Stringbuf_Destruct (ecx = sb) */
void Stringbuf_Destruct(msvc_stringbuf *sb)
{
    sb->sb.vtbl = msvc_vt_stringbuf;
    Stringbuf_Tidy(sb);
    Streambuf_Destruct(&sb->sb);
}

/* 016DD0: Ostream_DeletingDestruct (ecx = the object + 4; ret 4) */
void *Ostream_DeletingDestruct(void *p, unsigned flags)
{
    char *os = (char *)p - 4;
    *(void *const **)(os + 4 + (*(const int *const *)os)[1] - 4) = msvc_vt_ostream_ios;
    BasicIos_Destruct((msvc_ios *)(os + 4));
    if ((flags & 1) && os) free(os);
    return os;
}

/* 016E10: BasicIos_DeletingDestruct (ecx = ios; ret 4) */
msvc_ios *BasicIos_DeletingDestruct(msvc_ios *ios, unsigned flags)
{
    BasicIos_Destruct(ios);
    if ((flags & 1) && ios) free(ios);
    return ios;
}

/* 016E40: Streambuf_DeletingDestruct (ecx = sb; ret 4) */
msvc_streambuf *Streambuf_DeletingDestruct(msvc_streambuf *sb, unsigned flags)
{
    Streambuf_Destruct(sb);
    if ((flags & 1) && sb) free(sb);
    return sb;
}

/* 016E70: Ostringstream_DeletingDestruct (ecx = its basic_ios, at +4C; ret 4) */
void *Ostringstream_DeletingDestruct(void *p, unsigned flags)
{
    char *o = (char *)p - 0x4C;
    Ostringstream_Destruct(o + 0x4C);
    BasicIos_Destruct((msvc_ios *)(o + 0x4C));
    if ((flags & 1) && o) free(o);
    return o;
}

/* 016EB0: Stringbuf_DeletingDestruct (ecx = sb; ret 4) */
msvc_stringbuf *Stringbuf_DeletingDestruct(msvc_stringbuf *sb, unsigned flags)
{
    Stringbuf_Destruct(sb);
    if ((flags & 1) && sb) free(sb);
    return sb;
}

/* 016EE0: Stringbuf_Construct (esi = sb, stack: mode; ret 4) - basic_stringbuf(ios_base::openmode) */
msvc_stringbuf *Stringbuf_Construct(msvc_stringbuf *s, int mode)
{
    void *loc;
    int st;
    s->sb.vtbl = msvc_vt_streambuf;
    Mutex_Construct(&s->sb.mylock);
    loc = malloc(4);
    s->sb.plocale = loc ? Locale_Construct(loc) : 0;
    Streambuf_InitPtrs(&s->sb);
    s->sb.vtbl = msvc_vt_stringbuf;
    st = (mode & 1) ? 0 : SB_NOREAD;
    if (!(mode & 2)) st |= SB_CONSTANT;
    if (mode & 8) st |= SB_APPEND;
    s->mystate = st;
    s->seekhigh = 0;
    return s;
}

/* 016F50: Stringbuf_Str (esi = result, stack: sb; ret 4) - str(): the written part (or the readable part) */
msvc_string *Stringbuf_Str(msvc_string *result, const msvc_stringbuf *s)
{
    const msvc_streambuf *sb = &s->sb;
    msvc_string tmp;
    char *p;
    tmp.res = 0xF; tmp.size = 0; tmp.bx.buf[0] = 0;
    if (!(s->mystate & SB_CONSTANT) && (p = *sb->pIPnext) != 0) {
        char *hi = s->seekhigh < p ? p : s->seekhigh;
        MStr_AssignPtr(&tmp, *sb->pIPfirst, (unsigned)(hi - *sb->pIPfirst));
    } else if (!(s->mystate & SB_NOREAD) && *sb->pIGnext) {
        char *b = *sb->pIGfirst;
        MStr_AssignPtr(&tmp, b, (unsigned)(*sb->pIGcount - (int)(intptr_t)b + (int)(intptr_t)*sb->pIGnext));
    }
    result->res = 0xF; result->size = 0; result->bx.buf[0] = 0;
    MStr_AssignSub(result, &tmp, 0, 0xFFFFFFFFu);
    if (tmp.res >= 0x10 && tmp.bx.ptr) free(tmp.bx.ptr);
    return result;
}

/* 017080: Stringbuf_Tidy (esi = sb) - _Tidy(): the buffer freed, every pointer cleared */
void Stringbuf_Tidy(msvc_stringbuf *s)
{
    msvc_streambuf *sb = &s->sb;
    if ((s->mystate & SB_ALLOCATED) && *sb->pIGfirst) free(*sb->pIGfirst);
    *sb->pIGfirst = 0; *sb->pIGnext = 0; *sb->pIGcount = 0;
    *sb->pIPfirst = 0; *sb->pIPnext = 0; *sb->pIPcount = 0;
    s->seekhigh = 0;
    s->mystate &= ~SB_ALLOCATED;
}

/* 0170E0: OstreamSentry_Construct (edi = os, stack: s; ret 4) - the stream buffer locked, the tied stream flushed */
msvc_sentry *OstreamSentry_Construct(void *os, msvc_sentry *s)
{
    msvc_ios *ios;
    s->os = os;
    if (OS_IOS(os)->strbuf) Mutex_Lock(&OS_IOS(os)->strbuf->mylock);
    ios = OS_IOS(os);
    if (ios->state == 0 && ios->tiestr) Ostream_Flush(ios->tiestr);
    s->ok = OS_IOS(os)->state == 0;
    return s;
}

/* 017160: OstreamSentry_Destruct (stack: s; ret 4) - unitbuf flush (unless unwinding), the stream buffer unlocked */
void OstreamSentry_Destruct(msvc_sentry *s)
{
    if (!UncaughtException()) {
        void *os = s->os;
        if (OS_IOS(os)->fmtfl & 2) Ostream_Flush(os);
    }
    if (OS_IOS(s->os)->strbuf) Mutex_Unlock(&OS_IOS(s->os)->strbuf->mylock);
}

/* 018840: BasicIos_Widen (stack: ios, c; ret 8) - use_facet<ctype<char>>(getloc()).widen(c) */
char BasicIos_Widen(msvc_ios *ios, int c)
{
    msvc_facet *loc = 0, *ct;
    IosBase_GetLoc((const msvc_ios_base *)ios, &loc);
    ct = UseFacet_CtypeChar(&loc);
    if (loc) facet_release(loc);
    return ((widen_t)((void *const *)ct->vtbl)[0x18 / 4])(ct, c);
}

/* 0188F0: Streambuf_InitPtrs (eax = sb) - _Init(): the pointer cells at the object's own fields, all null */
void Streambuf_InitPtrs(msvc_streambuf *sb)
{
    sb->pIGnext = &sb->gnext; sb->pIPnext = &sb->pnext;
    sb->pIGfirst = &sb->gfirst; sb->pIGcount = &sb->gcount;
    sb->pIPfirst = &sb->pfirst; sb->pIPcount = &sb->pcount;
    *sb->pIPfirst = 0; *sb->pIPnext = 0; *sb->pIPcount = 0;
    *sb->pIGfirst = 0; *sb->pIGnext = 0; *sb->pIGcount = 0;
}

/* use_facet<F>(loc) (018A10, 018D20, 018E20: one template): the locale's facet, else one made by F::_Getcat for the
 * "C" locale (cached in psave, registered for deletion at exit) */
static msvc_facet *use_facet(const void *loc, unsigned *id, msvc_facet **psave_g, int (*getcat)(msvc_facet **))
{
    msvc_lockit lock, lock2;
    msvc_facet *f, *psave;
    Lockit_Construct(&lock, 0);
    psave = *psave_g;
    if (!*id) {                                             /* locale::id::operator size_t() */
        Lockit_Construct(&lock2, 0);
        if (!*id) *id = ++msvc_locale_id_counter;
        Lockit_Destruct(&lock2);
    }
    f = Locale_Getfacet(loc, *id);
    if (!f) {
        if (psave) f = psave;
        else {
            if (getcat(&psave) == -1) {
                char e[12];
                BadCast_Construct(e, "bad cast");
                CxxThrowException(e, msvc_TI_bad_cast);
            }
            f = psave;
            *psave_g = f;
            Facet_Incref(f);
            Facet_Register(f);
        }
    }
    Lockit_Destruct(&lock);
    return f;
}

/* 018A10: UseFacet_CtypeChar - use_facet<ctype<char>> */
msvc_facet *UseFacet_CtypeChar(const void *loc)
{
    return use_facet(loc, &msvc_ctype_char_id, &msvc_ctype_char_psave, CtypeChar_Getcat);
}

/* 018D20: UseFacet_NumPut - use_facet<num_put<char>> */
msvc_facet *UseFacet_NumPut(const void *loc)
{
    return use_facet(loc, &msvc_numput_id, &msvc_numput_psave, NumPut_Getcat);
}

/* 018E20: UseFacet_Numpunct - use_facet<numpunct<char>> */
msvc_facet *UseFacet_Numpunct(const void *loc)
{
    return use_facet(loc, &msvc_numpunct_id, &msvc_numpunct_psave, Numpunct_Getcat);
}

/* 0179C0: OstreamSentry_Unlock (eax = s) - _Sentry_base::~_Sentry_base() (on the unwinding path) */
void OstreamSentry_Unlock(msvc_sentry *s)
{
    if (OS_IOS(s->os)->strbuf) Mutex_Unlock(&OS_IOS(s->os)->strbuf->mylock);
}

/* 017990: NumPut_DeletingDestruct (ecx = f; ret 4) */
msvc_numput *NumPut_DeletingDestruct(msvc_numput *f, unsigned flags)
{
    Facet_Destruct((msvc_facet *)f);
    if ((flags & 1) && f) free(f);
    return f;
}

/* 0183D0: Numpunct_Destruct (ecx = np) */
void Numpunct_Destruct(msvc_numpunct *np)
{
    np->vtbl = msvc_vt_numpunct;
    if (np->grouping) free(np->grouping);
    if (np->falsename) free(np->falsename);
    if (np->truename) free(np->truename);
    np->vtbl = (void *const *)facet_vftable;
}

/* 018420: Numpunct_DoDecimalPoint (ecx = np) */
char Numpunct_DoDecimalPoint(const msvc_numpunct *np) { return np->decpt; }

/* 018430: Numpunct_DoThousandsSep (ecx = np) */
char Numpunct_DoThousandsSep(const msvc_numpunct *np) { return np->sep; }

static msvc_string *string_of(msvc_string *r, const char *p)
{
    unsigned n = 0;
    while (p[n]) n++;
    r->res = 0xF; r->size = 0; r->bx.buf[0] = 0;
    MStr_AssignPtr(r, p, n);
    return r;
}

/* 018440: Numpunct_DoGrouping (ecx = np, stack: result; ret 4) */
msvc_string *Numpunct_DoGrouping(const msvc_numpunct *np, msvc_string *r) { return string_of(r, np->grouping); }

/* 018490: Numpunct_DoFalsename (ecx = np, stack: result; ret 4) */
msvc_string *Numpunct_DoFalsename(const msvc_numpunct *np, msvc_string *r) { return string_of(r, np->falsename); }

/* 0184E0: Numpunct_DoTruename (ecx = np, stack: result; ret 4) */
msvc_string *Numpunct_DoTruename(const msvc_numpunct *np, msvc_string *r) { return string_of(r, np->truename); }

/* 018530: Numpunct_DeletingDestruct (ecx = np; ret 4) */
msvc_numpunct *Numpunct_DeletingDestruct(msvc_numpunct *np, unsigned flags)
{
    Numpunct_Destruct(np);
    if ((flags & 1) && np) free(np);
    return np;
}

/* 018F20: NumPut_Getcat (esi = ppf) - num_put<char>::_Getcat: a new facet for the "C" locale; 4 = LC_NUMERIC */
int NumPut_Getcat(msvc_facet **ppf)
{
    if (ppf && !*ppf) {
        msvc_numput *f = malloc(0x10);
        *ppf = f ? (msvc_facet *)NumPut_Construct(f, 0) : 0;
    }
    return 4;
}

/* 018F80: Numpunct_Getcat (esi = ppf) */
int Numpunct_Getcat(msvc_facet **ppf)
{
    if (ppf && !*ppf) {
        msvc_numpunct *np = malloc(0x18);
        *ppf = np ? (msvc_facet *)Numpunct_Construct(np, 0) : 0;
    }
    return 4;
}

/* 018FE0: NumPut_Construct (stack: f, refs; ret 8) - num_put(refs): the "C" locale's conversion info */
msvc_numput *NumPut_Construct(msvc_numput *f, unsigned refs)
{
    msvc_locinfo li;
    unsigned long long cvt;
    f->refs = refs;
    f->vtbl = msvc_vt_numput;
    Locinfo_Construct(&li, "C");
    cvt = Locinfo_Getcvt();
    f->cvt_handle = (unsigned)cvt; f->cvt_page = (unsigned)(cvt >> 32);
    Locinfo_Destruct(&li);
    return f;
}

/* 019060: Numpunct_Construct (stack: np, refs; ret 8) */
msvc_numpunct *Numpunct_Construct(msvc_numpunct *np, unsigned refs)
{
    msvc_locinfo li;
    np->refs = refs;
    np->vtbl = msvc_vt_numpunct;
    Locinfo_Construct(&li, "C");
    Numpunct_Init(np);
    Locinfo_Destruct(&li);
    return np;
}

/* a copy of a string on the heap (_Maklocstr) */
static char *maklocstr(const char *p)
{
    unsigned n = 0, i;
    char *d;
    while (p[n]) n++;
    n++;
    d = malloc(n);
    for (i = 0; i < n; i++) d[i] = p[i];
    return d;
}

/* 0190F0: Numpunct_Init (stack: np; ret 4) - _Init(_Locinfo): grouping, separators and bool names of the C runtime's
 * locale (localeconv) */
void Numpunct_Init(msvc_numpunct *np)
{
    msvc_lconv *lc = CRT_Localeconv();
    np->grouping = 0; np->falsename = 0; np->truename = 0;
    Locinfo_Getcvt();
    np->grouping = maklocstr(lc->grouping);
    Locinfo_Getcvt();
    np->falsename = maklocstr("false");
    Locinfo_Getcvt();
    np->truename = maklocstr("true");
    Locinfo_Getcvt();
    np->decpt = lc->decimal_point[0];
    Locinfo_Getcvt();
    np->sep = lc->thousands_sep[0];
}

/* ---- num_put<char> ---- */
typedef msvc_string *(MSTHIS *np_str_t)(const msvc_numpunct *, msvc_string *);

/* 017F80: NumPut_Ifmt (eax = buf, edi = spec, ecx = flags) - _Ifmt: the printf format of an integer conversion */
char *NumPut_Ifmt(char *buf, const char *spec, int flags)
{
    char *p = buf;
    int base;
    *p++ = '%';
    if (flags & 0x20) *p++ = '+';                           /* showpos */
    if (flags & 8) *p++ = '#';                              /* showbase */
    if (spec[0] == 'L') { *p++ = 'I'; *p++ = '6'; *p = '4'; }
    else *p = spec[0];
    p++;
    base = flags & 0xE00;
    if (base == 0x400) *p = 'o';
    else if (base != 0x800) *p = spec[1];
    else *p = (char)((~((unsigned char)flags << 3) & 0x20) | 'X');   /* uppercase: X, else x */
    p[1] = 0;
    return buf;
}

/* sputc on an ostreambuf_iterator's buffer (inlined): the character or EOF */
static int osbit_put(msvc_streambuf *sb, char c)
{
    char *q = *sb->pIPnext;
    if (q && (uintptr_t)q < (uintptr_t)q + (unsigned)*sb->pIPcount) {
        --*sb->pIPcount;
        *(*sb->pIPnext)++ = c;
        return (unsigned char)c;
    }
    return SB_VCALL(sb, 0x04, sb_int1_t)(sb, (unsigned char)c);
}

/* 0182A0: NumPut_Put (stack: result, it; ecx = p, eax = n) - _Put: n characters through the iterator */
msvc_osbit *NumPut_Put(msvc_osbit *result, msvc_osbit it, const char *p, unsigned n)
{
    for (; n; n--, p++)
        if (!it.sb || osbit_put(it.sb, *p) == -1) OSBIT_FAIL(it);
    *result = it;
    return result;
}

/* 018320: NumPut_Rep (stack: result, it; bl = ch, eax = n) - _Rep: n copies of a character */
msvc_osbit *NumPut_Rep(msvc_osbit *result, msvc_osbit it, char ch, unsigned n)
{
    for (; n; n--)
        if (!it.sb || osbit_put(it.sb, ch) == -1) OSBIT_FAIL(it);
    *result = it;
    return result;
}

/* 018390: Numpunct_Falsename (ecx = np, esi = result) - numpunct::falsename() */
msvc_string *Numpunct_Falsename(const msvc_numpunct *np, msvc_string *r) { ((np_str_t)np->vtbl[0x10 / 4])(np, r); return r; }

/* 0183B0: Numpunct_Truename (ecx = np, esi = result) - numpunct::truename() */
msvc_string *Numpunct_Truename(const msvc_numpunct *np, msvc_string *r) { ((np_str_t)np->vtbl[0x14 / 4])(np, r); return r; }

/* 0189F0: Numpunct_Grouping (ecx = np, esi = result) - numpunct::grouping() */
msvc_string *Numpunct_Grouping(const msvc_numpunct *np, msvc_string *r) { ((np_str_t)np->vtbl[0x0C / 4])(np, r); return r; }

/* 0173D0: NumPut_DoPutLong (ecx = f; ret 18h) */
msvc_osbit *NumPut_DoPutLong(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, long v)
{
    char fmt[8], buf[64];
    int n = sprintf(buf, NumPut_Ifmt(fmt, "ld", ios->fmtfl), v);
    return NumPut_Iput(f, r, it, ios, fill, buf, (unsigned)n);
}

/* 017450: NumPut_DoPutULong (ecx = f; ret 18h) */
msvc_osbit *NumPut_DoPutULong(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, unsigned long v)
{
    char fmt[8], buf[64];
    int n = sprintf(buf, NumPut_Ifmt(fmt, "lu", ios->fmtfl), v);
    return NumPut_Iput(f, r, it, ios, fill, buf, (unsigned)n);
}

/* 0174D0: NumPut_DoPutInt64 (ecx = f; ret 1Ch) */
msvc_osbit *NumPut_DoPutInt64(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, long long v)
{
    char fmt[8], buf[64];
    int n = sprintf(buf, NumPut_Ifmt(fmt, "Ld", ios->fmtfl), v);
    return NumPut_Iput(f, r, it, ios, fill, buf, (unsigned)n);
}

/* 017550: NumPut_DoPutUInt64 (ecx = f; ret 1Ch) */
msvc_osbit *NumPut_DoPutUInt64(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, unsigned long long v)
{
    char fmt[8], buf[64];
    int n = sprintf(buf, NumPut_Ifmt(fmt, "Lu", ios->fmtfl), v);
    return NumPut_Iput(f, r, it, ios, fill, buf, (unsigned)n);
}

/* 017930: NumPut_DoPutPtr (ecx = f; ret 18h) */
msvc_osbit *NumPut_DoPutPtr(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, const void *v)
{
    char buf[64];
    int n = sprintf(buf, "%p", v);
    return NumPut_Iput(f, r, it, ios, fill, buf, (unsigned)n);
}

void *memchr(const void *s, int c, unsigned n);
void *memmove(void *d, const void *s, unsigned n);
typedef char (MSTHIS *np_char_t)(const msvc_numpunct *);
#define MSTR_CSTR(s) ((s)->res >= 0x10 ? (s)->bx.ptr : (s)->bx.buf)

/* 018950: NumPut_Putgrouped (stack: f, result, it, n, sep; eax = buf) - _Putgrouped: the digits, each ',' of the
 * grouped text replaced by the separator (dropped when it is 0) */
msvc_osbit *NumPut_Putgrouped(msvc_numput *f, msvc_osbit *r, msvc_osbit it, unsigned n, char sep, const char *buf)
{
    msvc_osbit t;
    for (;;) {
        const char *q = memchr(buf, ',', n);
        unsigned k = q ? (unsigned)(q - buf) : n;
        NumPut_Put(&t, it, buf, k); it = t;
        buf += k; n -= k;
        if (!n) break;
        if (sep) { NumPut_Rep(&t, it, sep, 1); it = t; }
        buf++; n--;
    }
    *r = it;
    return r;
}

/* 018000: NumPut_Iput (stack: f, result, it, ios, fill, buf, n) - _Iput: an integer's text, grouped as numpunct says,
 * padded to the stream's width (left / internal / right), the width reset */
msvc_osbit *NumPut_Iput(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, char *buf, unsigned n)
{
    msvc_facet *loc = 0;
    const msvc_numpunct *punct;
    msvc_string grouping;
    msvc_osbit t;
    unsigned prefix, fillcount;
    int adj;
    const char *pg;
    IosBase_GetLoc((const msvc_ios_base *)ios, &loc);
    punct = (const msvc_numpunct *)UseFacet_Numpunct(&loc);
    if (loc) facet_release(loc);
    Numpunct_Grouping(punct, &grouping);
    prefix = (buf[0] == '+' || buf[0] == '-') ? 1 : (buf[0] == '0' && (buf[1] == 'x' || buf[1] == 'X')) ? 2 : 0;
    pg = MSTR_CSTR(&grouping);
    if (*pg != 0x7F && *pg > 0) {
        unsigned off = n;
        while (*pg != 0x7F && *pg > 0 && (unsigned)(int)*pg < off - prefix) {
            off -= *pg;
            memmove(buf + off + 1, buf + off, n + 1 - off);
            buf[off] = ',';
            n++;
            if (pg[1] > 0) pg++;
        }
    }
    fillcount = (ios->wide > 0 && (unsigned)ios->wide > n) ? (unsigned)ios->wide - n : 0;
    adj = ios->fmtfl & 0x1C0;
    if (adj != 0x40) {                                      /* not left */
        if (adj == 0x100) {                                 /* internal: the sign or 0x first */
            NumPut_Put(&t, it, buf, prefix); it = t;
            buf += prefix; n -= prefix;
        }
        NumPut_Rep(&t, it, (char)fill, fillcount); it = t;
        fillcount = 0;
    }
    NumPut_Putgrouped(f, &t, it, n, ((np_char_t)punct->vtbl[8 / 4])(punct), buf); it = t;
    ios->wide = 0;
    NumPut_Rep(r, it, (char)fill, fillcount);
    if (grouping.res >= 0x10 && grouping.bx.ptr) free(grouping.bx.ptr);
    return r;
}

typedef msvc_osbit *(MSTHIS *doput_long_t)(msvc_facet *, msvc_osbit *, msvc_osbit, msvc_ios *, int, long);
typedef int (MSTHIS *sb_xsputn_t)(msvc_streambuf *, const char *, int);

/* 0171E0: NumPut_DoPutBool (ecx = f; ret 18h) - as a number (do_put(long)), or with boolalpha as numpunct's
 * truename / falsename, padded to the width */
msvc_osbit *NumPut_DoPutBool(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, int v)
{
    msvc_facet *loc = 0;
    const msvc_numpunct *punct;
    msvc_string name, s;
    msvc_osbit t;
    unsigned fillcount;
    if (!(ios->fmtfl & 0x4000)) {
        ((doput_long_t)f->vtbl[0x1C / 4])((msvc_facet *)f, r, it, ios, fill, (unsigned char)v);
        return r;
    }
    IosBase_GetLoc((const msvc_ios_base *)ios, &loc);
    punct = (const msvc_numpunct *)UseFacet_Numpunct(&loc);
    if (loc) facet_release(loc);
    s.res = 0xF; s.size = 0; s.bx.buf[0] = 0;
    if ((unsigned char)v) Numpunct_Truename(punct, &name);
    else Numpunct_Falsename(punct, &name);
    MStr_AssignSub(&s, &name, 0, 0xFFFFFFFFu);
    if (name.res >= 0x10 && name.bx.ptr) free(name.bx.ptr);
    fillcount = (ios->wide > 0 && (unsigned)ios->wide > s.size) ? (unsigned)ios->wide - s.size : 0;
    if ((ios->fmtfl & 0x1C0) != 0x40) {
        NumPut_Rep(&t, it, (char)fill, fillcount); it = t;
        fillcount = 0;
    }
    NumPut_Put(&t, it, MSTR_CSTR(&s), s.size); it = t;
    ios->wide = 0;
    NumPut_Rep(r, it, (char)fill, fillcount);
    if (s.res >= 0x10 && s.bx.ptr) free(s.bx.ptr);
    return r;
}

/* the stream's state |= st (setstate, inlined): badbit too when there is no stream buffer */
static void os_setstate(void *os, int st)
{
    msvc_ios *ios = OS_IOS(os);
    if (st) IosBase_Clear(ios, ios->state | st | (ios->strbuf ? 0 : 4), 0);
}

/* 016300: Ostream_PutInt (stack: os, v; ret 8) - basic_ostream::operator<<(int) through num_put::put */
void *Ostream_PutInt(void *os, int v)
{
    msvc_sentry ok;
    int st = 0;
    OstreamSentry_Construct(os, &ok);
    if (ok.ok) {
        msvc_facet *loc = 0, *np;
        msvc_ios *ios;
        msvc_osbit it, res;
        IosBase_GetLoc((const msvc_ios_base *)OS_IOS(os), &loc);
        np = UseFacet_NumPut(&loc);
        if (loc) facet_release(loc);
        ios = OS_IOS(os);
        it.failed = 0; it.sb = ios->strbuf;
        ((doput_long_t)((void *const *)np->vtbl)[0x1C / 4])(np, &res, it, ios, (unsigned char)ios->fillch, v);
        if ((unsigned char)res.failed) st = 4;
    }
    os_setstate(os, st);
    OstreamSentry_Destruct(&ok);
    return os;
}

/* 018B10: Ostream_PutCStr - operator<<(basic_ostream &, const char *): padded to the width (fill before unless
 * left-adjusted), the width reset */
void *Ostream_PutCStr(void *os, const char *s)
{
    msvc_sentry ok;
    int st = 0, n = 0, pad;
    msvc_ios *ios = OS_IOS(os);
    while (s[n]) n++;
    pad = (ios->wide <= 0 || ios->wide <= n) ? 0 : ios->wide - n;
    OstreamSentry_Construct(os, &ok);
    if (!ok.ok) st = 4;
    else {
        if ((OS_IOS(os)->fmtfl & 0x1C0) != 0x40) {
            for (; pad > 0; pad--)
                if (osbit_put(OS_IOS(os)->strbuf, OS_IOS(os)->fillch) == -1) { st |= 4; break; }
        }
        if (st == 0) {
            msvc_streambuf *sb = OS_IOS(os)->strbuf;
            if (((sb_xsputn_t)sb->vtbl[0x1C / 4])(sb, s, n) != n) st = 4;
            else
                for (; pad > 0; pad--)
                    if (osbit_put(OS_IOS(os)->strbuf, OS_IOS(os)->fillch) == -1) { st |= 4; break; }
        }
        OS_IOS(os)->wide = 0;
    }
    os_setstate(os, st);
    OstreamSentry_Destruct(&ok);
    return os;
}

#include "stl_w12.h"
unsigned strcspn(const char *s, const char *reject);

/* do_put(double) / do_put(long double) (one body: long double is double here): the precision capped at 36 (the rest
 * becomes trailing zeros), and in fixed notation huge values scaled down by 1e10 steps (zeros before the point) and
 * tiny ones up (zeros after it), so that sprintf's text stays short; then _Fput */
static msvc_osbit *doput_double(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, double v,
                                int ldouble)
{
    char fmt[8], buf[108], *p = fmt;
    int prec = ios->prec, digits, extra, n, fl;
    unsigned before = 0, after = 0;
    xreal_p2 x = v;
    if (prec <= 0 && !(ios->fmtfl & 0x2000)) prec = 6;
    digits = prec > 36 ? 36 : prec;
    extra = prec - digits;
    fl = ios->fmtfl;
    if ((fl & 0x3000) == 0x2000) {                          /* fixed */
        int neg = x < 0;
        if (neg) x = -x;
        while (1e35 <= x && before < 5000) { x *= 1e-10; before += 10; }
        if (0 < x && extra >= 10)
            while (x <= 1e-35 && after < 5000) {
                x *= 1e10; extra -= 10; after += 10;
                if (extra < 10) break;
            }
        if (neg) x = -x;
    }
    *p++ = '%';
    if (fl & 0x20) *p++ = '+';
    if (fl & 0x10) *p++ = '#';
    *p++ = '.'; *p++ = '*';
    if (ldouble) *p++ = 'L';
    p[0] = (fl & 0x3000) == 0x2000 ? 'f' : (fl & 0x3000) != 0x1000 ? 'g' : 'e';
    p[1] = 0;
    n = sprintf(buf, fmt, digits, (double)x);
    return NumPut_Fput(f, r, it, ios, fill, buf, before, after, (unsigned)extra, (unsigned)n);
}

/* 0175D0: NumPut_DoPutDouble (ecx = f; ret 1Ch) */
msvc_osbit *NumPut_DoPutDouble(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, double v)
{
    return doput_double(f, r, it, ios, fill, v, 0);
}

/* 017780: NumPut_DoPutLongDouble (ecx = f; ret 1Ch) - "%.*Lf" ... */
msvc_osbit *NumPut_DoPutLongDouble(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, double v)
{
    return doput_double(f, r, it, ios, fill, v, 1);
}

/* 0179E0: NumPut_Fput (stack: f, result, it, ios, fill, buf, before, after, trailing, n) - _Fput: a floating-point
 * text with the zeros the scaling took out put back, grouped before the point, padded to the width */
msvc_osbit *NumPut_Fput(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, const char *buf,
                        unsigned before, unsigned after, unsigned trailing, unsigned n)
{
    msvc_facet *loc = 0;
    const msvc_numpunct *punct;
    msvc_string grouping, gs;
    msvc_osbit t;
    char sep, enders[3];
    unsigned prefix, fillcount, total;
    const char *q;
    int adj;
    IosBase_GetLoc((const msvc_ios_base *)ios, &loc);
    punct = (const msvc_numpunct *)UseFacet_Numpunct(&loc);
    if (loc) facet_release(loc);
    Numpunct_Grouping(punct, &grouping);
    sep = ((np_char_t)punct->vtbl[8 / 4])(punct);
    gs.res = 0xF; gs.size = 0; gs.bx.buf[0] = 0;
    prefix = (buf[0] == '+' || buf[0] == '-') ? 1 : 0;
    enders[0] = CRT_Localeconv()->decimal_point[0]; enders[1] = 'e'; enders[2] = 0;
    if (*MSTR_CSTR(&grouping) != 0x7F && *MSTR_CSTR(&grouping) > 0) {
        const char *pg;
        unsigned off;
        MStr_AppendPtr(&gs, buf, n);
        q = memchr(buf, 'e', n);
        if (!q) MStr_AppendCh(&gs, trailing, '0');
        else MStr_InsertCh(&gs, (unsigned)(q - buf), trailing, '0');
        q = memchr(buf, enders[0], n);
        if (!q) MStr_AppendCh(&gs, before, '0');
        else {
            MStr_InsertCh(&gs, (unsigned)(q - buf) + 1, after, '0');
            MStr_InsertCh(&gs, (unsigned)(q - buf), before, '0');
        }
        pg = MSTR_CSTR(&grouping);
        off = strcspn(MSTR_CSTR(&gs), enders);
        while (*pg != 0x7F && *pg > 0 && (unsigned)(int)*pg < off - prefix) {
            off -= *pg;
            MStr_InsertCh(&gs, off, 1, ',');
            if (pg[1] > 0) pg++;
        }
        buf = MSTR_CSTR(&gs);
        n = gs.size;
        before = after = trailing = 0;
    }
    total = before + after + trailing + n;
    fillcount = (ios->wide > 0 && (unsigned)ios->wide > total) ? (unsigned)ios->wide - total : 0;
    adj = ios->fmtfl & 0x1C0;
    if (adj != 0x40) {
        if (adj == 0x100 && prefix > 0) {                   /* internal: the sign first */
            NumPut_Put(&t, it, buf, 1); it = t;
            buf++; n--;
        }
        NumPut_Rep(&t, it, (char)fill, fillcount); it = t;
        fillcount = 0;
    }
    q = memchr(buf, enders[0], n);
    if (q) {
        unsigned frac = (unsigned)(q - buf) + 1;
        NumPut_Putgrouped(f, &t, it, frac - 1, sep, buf); it = t;
        NumPut_Rep(&t, it, '0', before); it = t;
        NumPut_Rep(&t, it, ((np_char_t)punct->vtbl[4 / 4])(punct), 1); it = t;
        NumPut_Rep(&t, it, '0', after); it = t;
        buf += frac; n -= frac;
    }
    q = memchr(buf, 'e', n);
    if (q) {
        unsigned ex = (unsigned)(q - buf) + 1;
        NumPut_Putgrouped(f, &t, it, ex - 1, sep, buf); it = t;
        NumPut_Rep(&t, it, '0', trailing); it = t;
        trailing = 0;
        NumPut_Put(&t, it, (ios->fmtfl & 4) ? "E" : "e", 1); it = t;
        buf += ex; n -= ex;
    }
    NumPut_Putgrouped(f, &t, it, n, sep, buf); it = t;
    NumPut_Rep(&t, it, '0', trailing); it = t;
    ios->wide = 0;
    NumPut_Rep(r, it, (char)fill, fillcount);
    if (gs.res >= 0x10 && gs.bx.ptr) free(gs.bx.ptr);
    gs.res = 0xF; gs.size = 0; gs.bx.buf[0] = 0;
    if (grouping.res >= 0x10 && grouping.bx.ptr) free(grouping.bx.ptr);
    return r;
}
