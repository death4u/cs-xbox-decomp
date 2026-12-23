/* locale_w50.h - std::locale::facet and ctype<char> members instantiated in the game (agent w50).  _Lockit, _Locinfo,
 * _Getctype, _Tolower / _Toupper and ios_base are MSVC runtime code (not decompiled): linked by name
 * (docs/extern_funcs.tsv). */
#ifndef LOCALE_W50_H
#define LOCALE_W50_H
#include "w50_test_redirect.h"
typedef struct { const void *vtbl; unsigned refs; } msvc_facet;                 /* locale::facet */
typedef struct { unsigned long handle; unsigned page; const short *table; int delfl; } msvc_ctypevec;   /* _Ctypevec */
typedef struct { msvc_facet base; msvc_ctypevec ctype; } msvc_ctype_char;      /* ctype<char>: 0x18 */
typedef struct { int kind; } msvc_lockit;
typedef struct { char opaque[0x74]; } msvc_locinfo;
typedef struct { void *vtbl; char _x4[0x20]; struct { msvc_facet *ptr; } *ploc; } msvc_ios_base;   /* +24: locale * */
extern char facet_vftable[];        /* 32864C */
extern char ctype_char_vftable[];   /* 32865C */
void Lockit_Construct(msvc_lockit *l, int kind);                    /* 22BC6B (ecx, stack) */
void Lockit_Destruct(msvc_lockit *l);                               /* 22BC8C (ecx) */
void Locinfo_Construct(msvc_locinfo *li, const char *name);         /* 22BAD0 (ecx, stack) */
void Locinfo_Destruct(msvc_locinfo *li);                            /* 22BA0D (ecx) */
msvc_ctypevec *Locinfo_Getctype(msvc_ctypevec *result);             /* 22BD1E (cdecl) */
int CRT_Tolower(int ch, const msvc_ctypevec *ctype);                /* 22BCE2 (cdecl: _Tolower) */
int CRT_Toupper(int ch, const msvc_ctypevec *ctype);                /* 22BD8F (cdecl: _Toupper) */
void IosBase_Destruct(void *ios);                                   /* 22B60A (ecx) */

void Facet_Incref(msvc_facet *f);                                                  /* 014F00 */
msvc_facet *Facet_Decref(msvc_facet *f);                                           /* 014F30 */
void Facet_Destruct(msvc_facet *f);                                                /* 014F70 */
void Facet_Release(msvc_facet **pf);                                               /* 014F80 */
msvc_facet *Facet_DeletingDestruct(msvc_facet *f, unsigned flags);                /* 014FA0 */
void Facet_DestructEax(msvc_facet *f);                                             /* 014FC0 */
int CtypeChar_Getcat(msvc_facet **ppf);                                            /* 014FD0 */
void CtypeChar_Destruct(msvc_ctype_char *c);                                       /* 015090 */
char CtypeChar_DoTolower(msvc_ctype_char *c, char ch);                             /* 0150D0 */
const char *CtypeChar_DoTolowerRange(msvc_ctype_char *c, char *first, const char *last);   /* 0150F0 */
char CtypeChar_DoToupper(msvc_ctype_char *c, char ch);                             /* 015120 */
const char *CtypeChar_DoToupperRange(msvc_ctype_char *c, char *first, const char *last);   /* 015140 */
char CtypeChar_DoWiden(msvc_ctype_char *c, char ch);                               /* 015170 */
const char *CtypeChar_DoWidenRange(msvc_ctype_char *c, const char *first, const char *last, char *dest);   /* 015180 */
char CtypeChar_DoNarrow(msvc_ctype_char *c, char ch, char dflt);                   /* 0151B0 */
const char *CtypeChar_DoNarrowRange(msvc_ctype_char *c, const char *first, const char *last, char dflt, char *dest);   /* 0151C0 */
msvc_ctype_char *CtypeChar_DeletingDestruct(msvc_ctype_char *c, unsigned flags);  /* 0151F0 */
msvc_facet **IosBase_GetLoc(const msvc_ios_base *ios, msvc_facet **result);       /* 015220 */
void *IosBase_DeletingDestruct(void *ios, unsigned flags);                         /* 015260 */
#endif
