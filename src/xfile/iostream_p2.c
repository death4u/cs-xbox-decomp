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
