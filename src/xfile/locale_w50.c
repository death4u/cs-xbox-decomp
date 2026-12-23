/* locale_w50.c - locale::facet and ctype<char> (agent w50) */
#include "locale_w50.h"
void *malloc(unsigned n);
void free(void *p);
void *memcpy(void *d, const void *s, unsigned n);

/* 014F00: Facet_Incref (ecx = f) */
void Facet_Incref(msvc_facet *f)
{
    msvc_lockit lock;
    Lockit_Construct(&lock, 0);
    if (f->refs < 0xFFFFFFFFu) f->refs++;
    Lockit_Destruct(&lock);
}

/* 014F30: Facet_Decref (ecx = f) - f when the last reference went, else NULL */
msvc_facet *Facet_Decref(msvc_facet *f)
{
    msvc_lockit lock;
    msvc_facet *r;
    Lockit_Construct(&lock, 0);
    if (f->refs > 0 && f->refs < 0xFFFFFFFFu) f->refs--;
    r = f->refs ? 0 : f;
    Lockit_Destruct(&lock);
    return r;
}

/* 014F70: Facet_Destruct (ecx = f) - ~facet() */
void Facet_Destruct(msvc_facet *f)
{
    f->vtbl = facet_vftable;
}

/* 014F80: Facet_Release (ecx = pf) - drop a reference, delete the facet with the last one */
void Facet_Release(msvc_facet **pf)
{
    msvc_facet *f = *pf;
    if (f && (f = Facet_Decref(f)) != 0) {
#ifdef DECOMP_TEST
        typedef void *(__attribute__((thiscall)) *dtor_t)(msvc_facet *, unsigned);
#else
        typedef void *(*dtor_t)(msvc_facet *, unsigned);
#endif
        (*(dtor_t const *)f->vtbl)(f, 1);
    }
}

/* 014FA0: Facet_DeletingDestruct (ecx = f) */
msvc_facet *Facet_DeletingDestruct(msvc_facet *f, unsigned flags)
{
    f->vtbl = facet_vftable;
    if (flags & 1) free(f);
    return f;
}

/* 014FC0: Facet_DestructEax (eax = f) - ~facet(), another copy */
void Facet_DestructEax(msvc_facet *f)
{
    f->vtbl = facet_vftable;
}

/* 014FD0: CtypeChar_Getcat (ebx = ppf) - use_facet's factory: a new ctype<char> for the "C" locale; 2 = LC_CTYPE */
int CtypeChar_Getcat(msvc_facet **ppf)
{
    msvc_ctype_char *c;
    msvc_locinfo li;
    msvc_ctypevec tmp;
    if (ppf && !*ppf) {
        c = malloc(sizeof(msvc_ctype_char));
        if (c) {
            c->base.refs = 0;
            c->base.vtbl = ctype_char_vftable;
            Locinfo_Construct(&li, "C");
            memcpy(&c->ctype, Locinfo_Getctype(&tmp), sizeof(c->ctype));
            Locinfo_Destruct(&li);
        }
        *ppf = &c->base;
    }
    return 2;
}

/* 015090: CtypeChar_Destruct (ecx = c) - ~ctype<char>(): the table freed when owned */
void CtypeChar_Destruct(msvc_ctype_char *c)
{
    c->base.vtbl = ctype_char_vftable;
    if (c->ctype.delfl > 0)
        free((void *)c->ctype.table);
    else if (c->ctype.delfl < 0 && c->ctype.table)
        free((void *)c->ctype.table);
    c->base.vtbl = facet_vftable;
}

/* 0150D0: CtypeChar_DoTolower (ecx = c) */
char CtypeChar_DoTolower(msvc_ctype_char *c, char ch)
{
    return (char)CRT_Tolower((unsigned char)ch, &c->ctype);
}

/* 0150F0: CtypeChar_DoTolowerRange (ecx = c) */
const char *CtypeChar_DoTolowerRange(msvc_ctype_char *c, char *first, const char *last)
{
    for (; first != last; first++) *first = (char)CRT_Tolower((unsigned char)*first, &c->ctype);
    return first;
}

/* 015120: CtypeChar_DoToupper (ecx = c) */
char CtypeChar_DoToupper(msvc_ctype_char *c, char ch)
{
    return (char)CRT_Toupper((unsigned char)ch, &c->ctype);
}

/* 015140: CtypeChar_DoToupperRange (ecx = c) */
const char *CtypeChar_DoToupperRange(msvc_ctype_char *c, char *first, const char *last)
{
    for (; first != last; first++) *first = (char)CRT_Toupper((unsigned char)*first, &c->ctype);
    return first;
}

/* 015170: CtypeChar_DoWiden (ecx = c) */
char CtypeChar_DoWiden(msvc_ctype_char *c, char ch)
{
    (void)c;
    return ch;
}

/* 015180: CtypeChar_DoWidenRange (ecx = c) */
const char *CtypeChar_DoWidenRange(msvc_ctype_char *c, const char *first, const char *last, char *dest)
{
    (void)c;
    memcpy(dest, first, last - first);
    return last;
}

/* 0151B0: CtypeChar_DoNarrow (ecx = c) */
char CtypeChar_DoNarrow(msvc_ctype_char *c, char ch, char dflt)
{
    (void)c; (void)dflt;
    return ch;
}

/* 0151C0: CtypeChar_DoNarrowRange (ecx = c) */
const char *CtypeChar_DoNarrowRange(msvc_ctype_char *c, const char *first, const char *last, char dflt, char *dest)
{
    (void)c; (void)dflt;
    memcpy(dest, first, last - first);
    return last;
}

/* 0151F0: CtypeChar_DeletingDestruct (ecx = c) */
msvc_ctype_char *CtypeChar_DeletingDestruct(msvc_ctype_char *c, unsigned flags)
{
    CtypeChar_Destruct(c);
    if ((flags & 1) && c) free(c);
    return c;
}

/* 015220: IosBase_GetLoc (eax = ios, edi = result) - ios_base::getloc(): a copy of the stream's locale */
msvc_facet **IosBase_GetLoc(const msvc_ios_base *ios, msvc_facet **result)
{
    msvc_lockit lock;
    msvc_facet *imp = ios->ploc->ptr;
    *result = imp;
    Lockit_Construct(&lock, 0);
    if (imp->refs < 0xFFFFFFFFu) imp->refs++;
    Lockit_Destruct(&lock);
    return result;
}

/* 015260: IosBase_DeletingDestruct (ecx = ios) */
void *IosBase_DeletingDestruct(void *ios, unsigned flags)
{
    IosBase_Destruct(ios);
    if ((flags & 1) && ios) free(ios);
    return ios;
}
