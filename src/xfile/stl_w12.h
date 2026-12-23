/* stl_w12.h - other MSVC 7.1 container instantiations of the game (vector, deque of pointers) (agent w12) */
#ifndef STL_W12_H
#define STL_W12_H
#include "mstring_w12.h"
/* vector<T>: allocator, first, last, end */
typedef struct { void *alval; void *first, *last, *end; } msvc_vec;
/* deque<T *>: blocks of 4 pointers (16 bytes) */
typedef struct { void *alval; void ***map; unsigned mapsize, off, size; } msvc_ptrdeque;
#define DEQUE_PTR_BLOCK 4
/* a logic_error / runtime_error: vtable, exception's what/doFree, then its message string */
typedef struct { void *vtbl; const char *m_what; int m_doFree; msvc_string str; } msvc_stdexc;

/* map<string, int> (node 0x30) */
typedef struct mapsi_node_s {
    struct mapsi_node_s *left, *parent, *right;   /* 00 */
    msvc_string key;                              /* 0C */
    int val;                                      /* 28 */
    char color, isnil;                            /* 2C */
} mapsi_node;
typedef struct { msvc_string key; int val; } mapsi_pair;
typedef struct { void *alval; mapsi_node *head; unsigned size; } mapsi_map;
/* a tree whose nodes hold 8 bytes (node 0x18) */
typedef struct treei_node_s { struct treei_node_s *left, *parent, *right; int key, val; char color, isnil; } treei_node;
/* two strings and four ints */
typedef struct { msvc_string a, b; int i[4]; } strpair4;

const char *StdExc_What(const msvc_stdexc *e);                                                  /* 012350 */
void Deque_Tidy_Thunk(msvc_ptrdeque *d);                                                        /* 0123D0 */
void VecPair_Tidy(msvc_vec v[2]);                                                               /* 012460 */
msvc_string *MStr_ConstructCopy(msvc_string *s, const msvc_string *src);                        /* 012B90 */
void MStr_Destroy(msvc_string *s);                                                              /* 012BC0 */
void Vec_Tidy(msvc_vec *v);                                                                     /* 012BF0 */
void DequePtr_Init(msvc_ptrdeque *d);                                                           /* 012C20 */
msvc_string *MStr_AssignCStr(msvc_string *s, const char *p);                                    /* 012D20 */
void Vec16_ConstructN(msvc_vec *v, unsigned n, const void *val);                               /* 012DB0 */
void VecPtr_ConstructN(msvc_vec *v, unsigned n, void *const *val);                             /* 012E50 */
void DequePtr_PushBack(msvc_ptrdeque *d, void *const *val);                                    /* 012EC0 */
void DequePtr_Tidy(msvc_ptrdeque *d);                                                           /* 012F40 */
void DequePtr_Growmap(msvc_ptrdeque *d, unsigned count);                                        /* 0131C0 */
void Vec16_Ufill(void *dest, unsigned n, const void *val);                                     /* 0134F0 */
void DequePtr_Xlen(void);                                                                       /* 0133D0 */
msvc_string *MStr_ConstructCStr(msvc_string *s, const char *p);                                 /* 0134B0 */
strpair4 *StrPair4_Construct(strpair4 *o, const msvc_string *a, const msvc_string *b, int i0, int i1, int i2, int i3); /* 013530 */
msvc_string *MStr_ConstructCopyEsi(msvc_string *s, const msvc_string *src);                     /* 0135C0 */
msvc_string *MStr_ConstructSecond(msvc_string *s, const msvc_string *pair);                     /* 0135F0 */
mapsi_pair *MapSI_PairConstruct(mapsi_pair *p, const msvc_string *key, const int *val);        /* 014850 */
void TreeI_EraseSub(void *tree, treei_node *n);                                                 /* 014880 */
void MapSI_EraseSub(mapsi_map *m, mapsi_node *n);                                               /* 0148C0 */
msvc_string *MStr_AppendSub(msvc_string *s, const msvc_string *src, unsigned pos, unsigned n);  /* 014930 */
void MapSI_Rrotate(mapsi_node *where, mapsi_map *m);                                            /* 014B20 */
mapsi_node *MapSI_BuyNode(mapsi_node *l, mapsi_node *p, mapsi_node *r, const mapsi_pair *val, char color); /* 014B80 */
mapsi_node *MapSI_BuyHead(void);                                                                /* 014C30 */
void MapSI_Dec(mapsi_node **it);                                                                /* 014C70 */
msvc_string *MStr_Concat(msvc_string *out, const msvc_string *a, const msvc_string *b);         /* 014CF0 */
mapsi_pair *MapSI_PairCopy(mapsi_pair *dst, const mapsi_pair *src);                             /* 014D90 */
void **VecPtr_Copy(void **first, void **last, void **dest);                                     /* 014DC0 */
void MapSI_DestroyVal(mapsi_node *n);                                                           /* 014DF0 */
/* map<int, string> (node 0x30) */
typedef struct mapis_node_s {
    struct mapis_node_s *left, *parent, *right;   /* 00 */
    int key;                                      /* 0C */
    msvc_string val;                              /* 10 */
    char color, isnil;                            /* 2C */
} mapis_node;
typedef struct { int key; msvc_string val; } mapis_pair;
msvc_string *MStr_AppendPtr(msvc_string *s, const char *p, unsigned n);                         /* 018560 */
msvc_string *MStr_InsertCh(msvc_string *s, unsigned pos, unsigned n, int ch);                   /* 018730 */
mapis_node *MapIS_BuyNode(const mapis_pair *val, mapis_node *l, mapis_node *p, mapis_node *r, char color); /* 0AEAA0 */
void MapSI_Inc(mapsi_node **it);                                                                /* 0AEB50 */
mapsi_node *MapSI_Max(mapsi_node *n);                                                           /* 0AEBB0 */
msvc_string *MStr_ConcatCS(msvc_string *out, const char *a, const msvc_string *b);              /* 0AEBD0 */
msvc_string *MStr_ConcatSC(msvc_string *out, const msvc_string *a, const char *b);              /* 0AF920 */
msvc_string *MStr_ConstructSub(msvc_string *s, const msvc_string *src, unsigned pos, unsigned n); /* 0BB7C0 */
mapsi_pair *MapSI_PairConstructV(mapsi_pair *p, const msvc_string *key, int val);              /* 0C92C0 */
msvc_string *VecStr_Ucopy2(msvc_string *first, msvc_string *last, msvc_string *dest);           /* 0DE810 */
msvc_string *StrPair_Construct(msvc_string pair[2], const msvc_string *a, const msvc_string *b); /* 1B7140 */
msvc_string *StrPair_Copy(msvc_string pair[2], const msvc_string src[2]);                       /* 1B7B20 */
/* basic_string<wchar_t> (2-byte characters): 0x1C bytes, shorter than 8 characters in the object */
typedef struct {
    void *alval;                                   /* 00 */
    union { unsigned short buf[8]; unsigned short *ptr; } bx; /* 04 */
    unsigned size;                                 /* 14 */
    unsigned res;                                  /* 18: < 8 = in buf */
} msvc_wstring;
#define WSTR(s) ((s)->res < 8 ? (s)->bx.buf : (s)->bx.ptr)
msvc_wstring *WStr_Erase(msvc_wstring *s, unsigned pos, unsigned n);                            /* 0BC370 */
int WStr_Compare(const msvc_wstring *s, unsigned pos, unsigned n, const unsigned short *p, unsigned cnt); /* 0D9C10 */
msvc_strvec *VecStr_CopyConstruct(msvc_strvec *v, const msvc_strvec *src);                      /* 0DCF70 */
int VecStr_Buy(msvc_strvec *v, unsigned n);                                                     /* 0DD3C0 */
int Vec120_Buy(msvc_vec *v, unsigned n);                                                        /* 0DD470 */
#endif
