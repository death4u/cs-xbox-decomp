/* iostream_p2.h (p2, round 8): the MSVC 7.1 <sstream>/<ostream>/<xlocnum> instantiation of the game (016300..0191F0):
 * basic_streambuf<char>, basic_stringbuf<char>, basic_ostringstream<char>, num_put<char> and numpunct<char>.
 * Member functions take `this` first (ecx in the original); virtual calls through the original's vtables are thiscall
 * in the test image (the slots hold the original code there). */
#ifndef IOSTREAM_P2_H
#define IOSTREAM_P2_H
#include <stdint.h>
#ifndef GLOBAL
#define GLOBAL(type, name) extern type name
#endif
#ifdef DECOMP_TEST
#define MSTHIS __attribute__((thiscall))
#else
#define MSTHIS
#endif
typedef struct { int off; int _pad; unsigned fpos_lo, fpos_hi; int state; int _pad2; } msvc_fpos;   /* fpos<int>: 0x18 */
typedef struct msvc_streambuf {
    void *const *vtbl;
    void *mylock;           /* +04: _Mutex */
    char *gfirst, *pfirst;  /* +08, +0C */
    char **pIGfirst;        /* +10: eback */
    char **pIPfirst;        /* +14: pbase */
    char *gnext, *pnext;    /* +18, +1C */
    char **pIGnext;         /* +20: gptr */
    char **pIPnext;         /* +24: pptr */
    int gcount, pcount;     /* +28, +2C */
    int *pIGcount;          /* +30: egptr - gptr */
    int *pIPcount;          /* +34: epptr - pptr */
    void *plocale;          /* +38: locale * */
} msvc_streambuf;
typedef struct { msvc_streambuf sb; char *seekhigh; int mystate; } msvc_stringbuf;   /* +3C, +40: 0x44 */
enum { SB_ALLOCATED = 1, SB_CONSTANT = 2, SB_NOREAD = 4, SB_APPEND = 8 };
GLOBAL(const int, msvc_BADOFF);           /* 32701C: _BADOFF */
GLOBAL(const unsigned, msvc_Fpz[2]);      /* 3A6368: _Fpz */
GLOBAL(const int, msvc_Stinit);           /* 5BEAB0: _Stinit */
/* virtual slots of basic_streambuf<char> */
#define SB_VCALL(sb, slot, type) ((type)((sb)->vtbl[(slot) / 4]))
typedef int (MSTHIS *sb_int0_t)(msvc_streambuf *);
typedef int (MSTHIS *sb_int1_t)(msvc_streambuf *, int);
int Streambuf_Uflow(msvc_streambuf *sb);                                           /* 016540 */
int Streambuf_Xsgetn(msvc_streambuf *sb, char *p, int n);                          /* 016570 */
int Streambuf_Xsputn(msvc_streambuf *sb, const char *p, int n);                    /* 016610 */
msvc_fpos *Streambuf_Seekoff(msvc_streambuf *sb, msvc_fpos *ret, int off, int way, int mode);   /* 0166C0 */
msvc_fpos *Streambuf_Seekpos(msvc_streambuf *sb, msvc_fpos *ret, msvc_fpos pos, int mode);      /* 0166F0 */
msvc_streambuf *Streambuf_Setbuf(msvc_streambuf *sb, char *p, int n);              /* 016720 */
int Stringbuf_Overflow(msvc_stringbuf *sb, int meta);                              /* 0168B0 */
int Stringbuf_Pbackfail(msvc_stringbuf *sb, int meta);                             /* 016AA0 */
int Stringbuf_Underflow(msvc_stringbuf *sb);                                       /* 016B00 */
msvc_fpos *Stringbuf_Seekoff(msvc_stringbuf *sb, msvc_fpos *ret, int off, int way, int mode);  /* 016B70 */
msvc_fpos *Stringbuf_Seekpos(msvc_stringbuf *sb, msvc_fpos *ret, msvc_fpos pos, int mode);     /* 016CE0 */
#endif
