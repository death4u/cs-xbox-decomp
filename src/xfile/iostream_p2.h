/* iostream_p2.h (p2, round 8): the MSVC 7.1 <sstream>/<ostream>/<xlocnum> instantiation of the game (016300..0191F0):
 * basic_streambuf<char>, basic_stringbuf<char>, basic_ostringstream<char>, num_put<char> and numpunct<char>.
 * Member functions take `this` first (ecx in the original); virtual calls through the original's vtables are thiscall
 * in the test image (the slots hold the original code there). */
#ifndef IOSTREAM_P2_H
#define IOSTREAM_P2_H
#include <stdint.h>
#include "locale_w50.h"
#include "mstring_w12.h"
#include "p2_test_redirect.h"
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
/* basic_ios<char> (ios_base + 0xC): 0x34 */
typedef struct {
    void *const *vtbl;
    int stdstr;             /* +04 */
    int state;              /* +08: 1 bad, 2 eof, 4 fail */
    int except;             /* +0C */
    int fmtfl;              /* +10 */
    int prec;               /* +14 */
    int wide;               /* +18: width */
    void *arr, *calls;      /* +1C, +20 */
    msvc_facet **ploc;      /* +24: locale * */
    msvc_streambuf *strbuf; /* +28 */
    void *tiestr;           /* +2C: basic_ostream * */
    char fillch;            /* +30 */
} msvc_ios;
/* basic_ostream / basic_ostringstream: a virtual base basic_ios; +0 the vbtable ({0, offset of the basic_ios}).
 * basic_ostringstream<char>: +04 its basic_stringbuf, +4C the basic_ios: 0x80 */
#define OS_IOS(os) ((msvc_ios *)((char *)(os) + (*(const int *const *)(os))[1]))
typedef struct { void *os; char ok; } msvc_sentry;      /* basic_ostream::sentry */
GLOBAL(const int, msvc_vbt_ostringstream[]);      /* 328650: basic_ostringstream<char> vbtable */
GLOBAL(void *const, msvc_vt_ostringstream_ios[]); /* 328658: basic_ostringstream<char> (in its basic_ios) */
GLOBAL(void *const, msvc_vt_stringbuf[]);         /* 328680: basic_stringbuf<char> */
GLOBAL(void *const, msvc_vt_ostream_ios[]);       /* 3286B4: basic_ostream<char> (in its basic_ios) */
GLOBAL(void *const, msvc_vt_streambuf[]);         /* 3286B8: basic_streambuf<char> */
GLOBAL(void *const, msvc_vt_basic_ios[]);         /* 3286EC: basic_ios<char> */
GLOBAL(unsigned, msvc_locale_id_counter);         /* 3A63B4: locale::id::_Id_cnt */
GLOBAL(unsigned, msvc_ctype_char_id);             /* 3A63BC: ctype<char>::id */
GLOBAL(msvc_facet *, msvc_ctype_char_psave);      /* 5BD96C: use_facet<ctype<char>>'s cached facet */
GLOBAL(char, msvc_TI_bad_cast[]);                 /* 367BAC: the throw info of std::bad_cast */
/* MSVC runtime (C++ library, outside the game range: native on the Vita, the originals in the test image) */
void Mutex_Construct(void *m);                    /* 22BC9E (ecx) */
void Mutex_Destruct(void *m);                     /* 22BCB6 (ecx) */
void Mutex_Lock(void *m);                         /* 22BCCB (ecx) */
void Mutex_Unlock(void *m);                       /* 22BCD4 (ecx) */
void *Locale_Construct(void *loc);                /* 22BBFC (ecx): locale() - the global locale, referenced */
msvc_facet *Locale_Getfacet(const void *loc, unsigned id);   /* 22B8D4 (ecx, stack) */
void Facet_Register(msvc_facet *f);               /* 22B94C (ecx): deleted at exit */
void IosBase_Init(msvc_ios *ios);                 /* 22B815 (ecx) */
void IosBase_Clear(msvc_ios *ios, int state, int reraise);   /* 22B6F4 (ecx, stack) */
void *BadCast_Construct(void *e, const char *what);          /* 22C3F7 (ecx, stack) */
int UncaughtException(void);                      /* 22BCDD */
void CxxThrowException(void *object, void *throwInfo);       /* 23048F */
msvc_facet **IosBase_GetLoc(const msvc_ios_base *ios, msvc_facet **result);   /* 015220 (eax, edi) */
void Ostringstream_Destroy(void *ss);                                          /* 0162D0 (eax) */
void Ostream_Destruct(void *os_ios);                                           /* 0162F0 (ecx) */
void *Ostream_Flush(void *os);                                                 /* 016470 (esi) */
void BasicIos_Destruct(msvc_ios *ios);                                         /* 0164C0 (ecx) */
void Streambuf_Destruct(msvc_streambuf *sb);                                   /* 0164D0 (ecx) */
void *Ostringstream_Construct(void *ss, int mode, int most_derived);           /* 016730 (stack, stack, ecx) */
void Ostringstream_Destruct(void *ss_ios);                                     /* 016800 (ecx = the basic_ios) */
msvc_string *Ostringstream_Str(void *ss, msvc_string *result);                 /* 016870 (eax, ecx) */
void Stringbuf_Destruct(msvc_stringbuf *sb);                                   /* 016890 (ecx) */
void *Ostream_DeletingDestruct(void *os_ios, unsigned flags);                  /* 016DD0 (ecx) */
msvc_ios *BasicIos_DeletingDestruct(msvc_ios *ios, unsigned flags);            /* 016E10 (ecx) */
msvc_streambuf *Streambuf_DeletingDestruct(msvc_streambuf *sb, unsigned flags);/* 016E40 (ecx) */
void *Ostringstream_DeletingDestruct(void *ss_ios, unsigned flags);            /* 016E70 (ecx) */
msvc_stringbuf *Stringbuf_DeletingDestruct(msvc_stringbuf *sb, unsigned flags);/* 016EB0 (ecx) */
msvc_stringbuf *Stringbuf_Construct(msvc_stringbuf *sb, int mode);             /* 016EE0 (esi, stack) */
msvc_string *Stringbuf_Str(msvc_string *result, const msvc_stringbuf *sb);     /* 016F50 (esi, stack) */
void Stringbuf_Tidy(msvc_stringbuf *sb);                                       /* 017080 (esi) */
msvc_sentry *OstreamSentry_Construct(void *os, msvc_sentry *s);                /* 0170E0 (edi, stack) */
void OstreamSentry_Destruct(msvc_sentry *s);                                   /* 017160 (stack) */
char BasicIos_Widen(msvc_ios *ios, int c);                                     /* 018840 */
void Streambuf_InitPtrs(msvc_streambuf *sb);                                   /* 0188F0 (eax) */
msvc_facet *UseFacet_CtypeChar(const void *loc);                               /* 018A10 */
/* numpunct<char>: 0x18; num_put<char>: 0x10 */
typedef struct { void *const *vtbl; unsigned refs; char *grouping; char decpt, sep; char _pad[2]; char *falsename, *truename; } msvc_numpunct;
typedef struct { void *const *vtbl; unsigned refs; unsigned cvt_handle, cvt_page; } msvc_numput;
GLOBAL(void *const, msvc_vt_numpunct[]);          /* 3286F0: numpunct<char> */
GLOBAL(void *const, msvc_vt_numput[]);            /* 328708: num_put<char, ostreambuf_iterator> */
GLOBAL(unsigned, msvc_numpunct_id);               /* 5D45C0: numpunct<char>::id */
GLOBAL(unsigned, msvc_numput_id);                 /* 5D45C4: num_put<char>::id */
GLOBAL(msvc_facet *, msvc_numpunct_psave);        /* 5BD964 */
GLOBAL(msvc_facet *, msvc_numput_psave);          /* 5BD968 */
typedef struct { const char *decimal_point, *thousands_sep, *grouping; } msvc_lconv;   /* struct lconv (head) */
msvc_lconv *CRT_Localeconv(void);                 /* 22C71D */
unsigned long long Locinfo_Getcvt(void);          /* 22B56D: _Getcvt() - { handle, code page } in edx:eax */
void OstreamSentry_Unlock(msvc_sentry *s);                                     /* 0179C0 (eax) */
msvc_numput *NumPut_DeletingDestruct(msvc_numput *f, unsigned flags);          /* 017990 (ecx) */
void Numpunct_Destruct(msvc_numpunct *np);                                     /* 0183D0 (ecx) */
char Numpunct_DoDecimalPoint(const msvc_numpunct *np);                         /* 018420 (ecx) */
char Numpunct_DoThousandsSep(const msvc_numpunct *np);                         /* 018430 (ecx) */
msvc_string *Numpunct_DoGrouping(const msvc_numpunct *np, msvc_string *r);     /* 018440 (ecx, stack) */
msvc_string *Numpunct_DoFalsename(const msvc_numpunct *np, msvc_string *r);    /* 018490 (ecx, stack) */
msvc_string *Numpunct_DoTruename(const msvc_numpunct *np, msvc_string *r);     /* 0184E0 (ecx, stack) */
msvc_numpunct *Numpunct_DeletingDestruct(msvc_numpunct *np, unsigned flags);   /* 018530 (ecx) */
msvc_facet *UseFacet_NumPut(const void *loc);                                  /* 018D20 */
msvc_facet *UseFacet_Numpunct(const void *loc);                                /* 018E20 */
int NumPut_Getcat(msvc_facet **ppf);                                           /* 018F20 (esi) */
int Numpunct_Getcat(msvc_facet **ppf);                                         /* 018F80 (esi) */
msvc_numput *NumPut_Construct(msvc_numput *f, unsigned refs);                  /* 018FE0 (stack, stack) */
msvc_numpunct *Numpunct_Construct(msvc_numpunct *np, unsigned refs);           /* 019060 (stack, stack) */
void Numpunct_Init(msvc_numpunct *np);                                         /* 0190F0 (stack) */
/* ostreambuf_iterator<char>: { bool _Failed (passed on as a whole dword); streambuf * } - by value as two dwords */
typedef struct { unsigned failed; msvc_streambuf *sb; } msvc_osbit;
#define OSBIT_FAIL(it) (*(unsigned char *)&(it).failed = 1)
int sprintf(char *buf, const char *fmt, ...);
char *NumPut_Ifmt(char *buf, const char *spec, int flags);                     /* 017F80 (eax, edi, ecx) */
msvc_osbit *NumPut_Put(msvc_osbit *result, msvc_osbit it, const char *p, unsigned n);   /* 0182A0 (stack, ecx, eax) */
msvc_osbit *NumPut_Rep(msvc_osbit *result, msvc_osbit it, char ch, unsigned n);         /* 018320 (stack, bl, eax) */
msvc_string *Numpunct_Falsename(const msvc_numpunct *np, msvc_string *r);       /* 018390 (ecx, esi) */
msvc_string *Numpunct_Truename(const msvc_numpunct *np, msvc_string *r);        /* 0183B0 (ecx, esi) */
msvc_string *Numpunct_Grouping(const msvc_numpunct *np, msvc_string *r);        /* 0189F0 (ecx, esi) */
msvc_osbit *NumPut_DoPutLong(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, long v);           /* 0173D0 */
msvc_osbit *NumPut_DoPutULong(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, unsigned long v); /* 017450 */
msvc_osbit *NumPut_DoPutInt64(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, long long v);     /* 0174D0 */
msvc_osbit *NumPut_DoPutUInt64(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, unsigned long long v);   /* 017550 */
msvc_osbit *NumPut_DoPutPtr(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, const void *v);     /* 017930 */
msvc_osbit *NumPut_Iput(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, char *buf, unsigned n); /* 018000 */
msvc_osbit *NumPut_Putgrouped(msvc_numput *f, msvc_osbit *r, msvc_osbit it, unsigned n, char sep, const char *buf);  /* 018950 (stack, eax = buf) */
msvc_osbit *NumPut_DoPutBool(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, int v);  /* 0171E0 */
void *Ostream_PutInt(void *os, int v);                                         /* 016300 (stack) */
void *Ostream_PutCStr(void *os, const char *s);                                /* 018B10 */
#ifdef DECOMP_TEST
typedef long double xreal_p2;                     /* the x87's 80-bit intermediate of the original */
#else
typedef double xreal_p2;
#endif
msvc_osbit *NumPut_DoPutDouble(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, double v);       /* 0175D0 */
msvc_osbit *NumPut_DoPutLongDouble(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, double v);   /* 017780 */
msvc_osbit *NumPut_Fput(msvc_numput *f, msvc_osbit *r, msvc_osbit it, msvc_ios *ios, int fill, const char *buf,
                        unsigned before, unsigned after, unsigned trailing, unsigned n);                             /* 0179E0 */
#endif
