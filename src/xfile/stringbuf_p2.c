/* stringbuf_p2.c (p2, round 7): basic_stringbuf<char>::seekpos, the one member of the MSVC 7.1 iostream instantiation
 * (016300..0191F0, docs/fragments_c2.tsv "library, replaced") that the fragment list missed. Its only use is through
 * the stringbuf vtable (3286A4 = 328680 + 0x24), which only the replaced ostringstream code of Water_LoadBumpMap
 * (015EC0, detail_load_w50.c) installs; the port never reaches it (tools/progress.py). */
#include <stdint.h>
#ifndef GLOBAL
#define GLOBAL(type, name) extern type name
#endif
typedef struct { int off; int _pad; unsigned fpos_lo, fpos_hi; int state; int _pad2; } msvc_fpos;   /* fpos<int>: 0x18 */
typedef struct {
    const void *vtbl;
    char _x4[0xC];
    char **pIGfirst;        /* +10: eback */
    char _x14[0xC];
    char **pIGnext;         /* +20: gptr */
    char **pIPnext;         /* +24: pptr */
    char _x28[8];
    int *pIGcount;          /* +30 */
    int *pIPcount;          /* +34 */
    char _x38[4];
    char *seekhigh;         /* +3C: _Seekhigh */
} msvc_stringbuf;
GLOBAL(const int, msvc_BADOFF);           /* 32701C: _BADOFF */
GLOBAL(const unsigned, msvc_Fpz[2]);      /* 3A6368: _Fpz */
GLOBAL(const int, msvc_Stinit);           /* 5BEAB0: _Stinit */

/* 016CE0: Stringbuf_Seekpos (ecx = sb; the result through ret, returned; ret 20h) */
msvc_fpos *Stringbuf_Seekpos(msvc_stringbuf *sb, msvc_fpos *ret, msvc_fpos pos, int mode)
{
    int off = pos.off + (int)pos.fpos_lo;
    char *pnext = *sb->pIPnext;
    if (pnext && sb->seekhigh < pnext) sb->seekhigh = pnext;
    if (off != msvc_BADOFF) {
        if ((mode & 1) && *sb->pIGnext) {
            if (off < 0 || off > (int)(sb->seekhigh - *sb->pIGfirst)) off = msvc_BADOFF;
            else {
                int d = (int)(*sb->pIGfirst - *sb->pIGnext) + off;       /* gbump */
                *sb->pIGcount -= d; *sb->pIGnext += d;
                if ((mode & 2) && *sb->pIPnext) {                         /* setp(pbase, gptr, epptr) */
                    char *p = *sb->pIPnext, *g = *sb->pIGnext;
                    int c = *sb->pIPcount + (int)(intptr_t)p;
                    *sb->pIPnext = g; *sb->pIPcount = c - (int)(intptr_t)g;
                }
            }
        } else if ((mode & 2) && *sb->pIPnext) {
            if (off < 0 || off > (int)(sb->seekhigh - *sb->pIGfirst)) off = msvc_BADOFF;
            else {
                int d = (int)(*sb->pIGfirst - *sb->pIPnext) + off;       /* pbump */
                *sb->pIPcount -= d; *sb->pIPnext += d;
            }
        } else off = msvc_BADOFF;
    }
    ret->off = off; ret->fpos_lo = msvc_Fpz[0]; ret->fpos_hi = msvc_Fpz[1]; ret->state = msvc_Stinit;
    return ret;
}
