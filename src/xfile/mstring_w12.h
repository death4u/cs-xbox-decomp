/* mstring_w12.h - the MSVC 7.1 std::string / std::vector<std::string> instantiations of the game (agent w12).
 * The originals are thiscall (or LTCG register calls); here they are plain C functions taking the object first.
 * Library throws (_Xran / _Xlen / vector _Xlen) become Sys_Error. */
#ifndef MSTRING_W12_H
#define MSTRING_W12_H
/* basic_string<char>: 0x1C bytes, strings shorter than 16 characters live in the object */
typedef struct {
    void *alval;                          /* 00: allocator (empty) */
    union { char buf[16]; char *ptr; } bx;/* 04 */
    unsigned size;                        /* 14 */
    unsigned res;                         /* 18: capacity; < 16 = in buf */
} msvc_string;
#define MSTR(s) ((s)->res < 16 ? (s)->bx.buf : (s)->bx.ptr)
/* constructing an empty string / _Tidy(true) */
#define MSTR_INIT(s) ((s)->res = 15, (s)->size = 0, (s)->bx.buf[0] = 0)
#define MSTR_NPOS 0xFFFFFFFFu
/* vector<string> */
typedef struct { void *alval; msvc_string *first, *last, *end; } msvc_strvec;

msvc_string *MStr_AssignSub(msvc_string *s, const msvc_string *src, unsigned pos, unsigned n);   /* 012C30 */
msvc_string *MStr_AssignPtr(msvc_string *s, const char *p, unsigned n);                          /* 012FB0 */
void MStr_TidyN(msvc_string *s, int built, unsigned newsize);                                   /* 012D50 */
msvc_string *MStr_Erase(msvc_string *s, unsigned pos, unsigned n);                              /* 0130A0 */
int MStr_Grow(msvc_string *s, unsigned n, int trim);                                            /* 013120 */
void MStr_Copy(msvc_string *s, unsigned newsize, unsigned oldlen);                              /* 013310 */
int MStr_Less(const msvc_string *a, const msvc_string *b);                                      /* 014900 */
int MStr_Compare(const msvc_string *s, unsigned pos, unsigned n, const char *p, unsigned cnt);  /* 014E20 */
void MStr_AppendCh(msvc_string *s, unsigned n, int ch);                                         /* 018660 */
void MStr_ConstructRange(const char *first, msvc_string *s, const char *last);                  /* 1B7BA0 */
unsigned VecStr_Size(const msvc_strvec *v);                                                     /* 0D9760 */
void VecStr_InsertN(void *v, msvc_string *where, unsigned n, const msvc_string *val);           /* 0DD570 */
void VecStr_FillAssign(msvc_string *first, msvc_string *last, const msvc_string *val);          /* 0DDFC0 */
msvc_string *VecStr_CopyBackward(msvc_string *first, msvc_string *last, msvc_string *dlast);    /* 0DDFE0 */
void VecStr_Ufill(msvc_string *dest, unsigned n, const msvc_string *val);                       /* 0DE4E0 */
msvc_string *VecStr_Ucopy(msvc_string *first, msvc_string *last, msvc_string *dest);            /* 0DE940 */
#endif
