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
#endif
