/* stdexc_w50.h - std::logic_error / length_error members instantiated in the game (agent w50).  The std::exception
 * base members are MSVC runtime code (not decompiled): the port links them by name (docs/extern_funcs.tsv). */
#ifndef STDEXC_W50_H
#define STDEXC_W50_H
#include "w50_test_redirect.h"
#include "stl_w12.h"
extern char length_error_vftable[];      /* 328540 (shared by logic_error and length_error: identical vtables folded) */
void StdException_Construct(msvc_stdexc *e);                                   /* 22C32F (ecx): exception() */
void StdException_CopyConstruct(msvc_stdexc *e, const msvc_stdexc *src);       /* 22C385 (ecx, stack): exception(const exception &) */
void StdException_Destruct(msvc_stdexc *e);                                    /* 22C3D4 (ecx): ~exception() */

msvc_stdexc *StdLogicError_Construct(msvc_stdexc *e, const msvc_string *message);   /* 0122F0 */
msvc_stdexc *StdLogicError_DeletingDestruct(msvc_stdexc *e, unsigned flags);        /* 012360 */
void StdLogicError_Destruct(msvc_stdexc *e);                                        /* 012390 */
msvc_stdexc *StdLogicError_CopyConstruct(msvc_stdexc *e, const msvc_stdexc *src);   /* 013440 */
msvc_stdexc *StdLengthError_CopyConstruct(msvc_stdexc *e, const msvc_stdexc *src);  /* 014CD0 */
#endif
