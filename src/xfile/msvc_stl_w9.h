/* msvc_stl_w9.h - std::string of the game's C++ (MSVC 7.1 basic_string<char>, 0x1C bytes: short strings live in the
 * object), and the string helpers the original instantiated at 0x012000-0x019000 (called by name; thiscall in the
 * original, plain C here). */
#ifndef MSVC_STL_W9_H
#define MSVC_STL_W9_H
#include "w9_test_redirect.h"
#include "mathlib.h"
#include "mstring_w12.h"   /* msvc_string, MSTR, MSTR_INIT (agent w12) */

msvc_string *MStr_AssignSub(msvc_string *s, const msvc_string *src, unsigned pos, unsigned n);   /* 012C30 */
msvc_string *MStr_AssignPtr(msvc_string *s, const char *p, unsigned n);                          /* 012FB0 */
int MStr_Compare(const msvc_string *s, unsigned pos, unsigned n, const char *p, unsigned cnt);  /* 014E20 */
int MStr_Less(const msvc_string *a, const msvc_string *b);                                      /* 014900 */
void MStr_ConstructRange(const char *first, msvc_string *s, const char *last);                  /* 1B7BA0 */
#endif
