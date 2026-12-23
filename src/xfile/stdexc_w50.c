/* stdexc_w50.c - std::logic_error / length_error (agent w50) */
#include "stdexc_w50.h"
void free(void *p);

/* 0122F0: StdLogicError_Construct (ecx = e) - logic_error(const string &message) */
msvc_stdexc *StdLogicError_Construct(msvc_stdexc *e, const msvc_string *message)
{
    StdException_Construct(e);
    e->vtbl = length_error_vftable;
    MSTR_INIT(&e->str);
    MStr_AssignSub(&e->str, message, 0, MSTR_NPOS);
    return e;
}

/* 012360: StdLogicError_DeletingDestruct (ecx = e) - the vtable's destructor: delete when flags & 1 */
msvc_stdexc *StdLogicError_DeletingDestruct(msvc_stdexc *e, unsigned flags)
{
    StdLogicError_Destruct(e);
    if ((flags & 1) && e) free(e);
    return e;
}

/* 012390: StdLogicError_Destruct (ecx = e) - ~logic_error() */
void StdLogicError_Destruct(msvc_stdexc *e)
{
    e->vtbl = length_error_vftable;
    if (e->str.res >= 16 && e->str.bx.ptr) free(e->str.bx.ptr);
    e->str.res = 15;
    e->str.size = 0;
    e->str.bx.buf[0] = 0;
    StdException_Destruct(e);
}

/* 013440: StdLogicError_CopyConstruct (ecx = e) - logic_error(const logic_error &) */
msvc_stdexc *StdLogicError_CopyConstruct(msvc_stdexc *e, const msvc_stdexc *src)
{
    StdException_CopyConstruct(e, src);
    e->vtbl = length_error_vftable;
    MSTR_INIT(&e->str);
    MStr_AssignSub(&e->str, &src->str, 0, MSTR_NPOS);
    return e;
}

/* 014CD0: StdLengthError_CopyConstruct (ecx = e) - length_error(const length_error &) */
msvc_stdexc *StdLengthError_CopyConstruct(msvc_stdexc *e, const msvc_stdexc *src)
{
    StdLogicError_CopyConstruct(e, src);
    e->vtbl = length_error_vftable;
    return e;
}
