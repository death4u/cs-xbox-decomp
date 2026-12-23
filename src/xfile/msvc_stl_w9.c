/* msvc_stl_w9.c - std::string helpers of the game's C++ (MSVC 7.1) that the SXWad code uses (agent w9) */
#include "sxdir_w9.h"
void free(void *p);

/* 0DA140: MStr_DestroyRange (eax = first, edi = last) - _Destroy_range<string> */
void MStr_DestroyRange(msvc_string *first, msvc_string *last)
{
    for (; first != last; first++) {
        if (first->res >= 16 && first->bx.ptr) free(first->bx.ptr);
        first->res = 15;
        first->size = 0;
        first->bx.buf[0] = 0;
    }
}

/* 0DE740: MStr_CopyRange (eax = first, ecx = dest, ebx = last) - std::copy of strings; returns the end of dest */
msvc_string *MStr_CopyRange(msvc_string *first, msvc_string *dest, msvc_string *last)
{
    for (; first != last; first++, dest++) MStr_AssignSub(dest, first, 0, 0xFFFFFFFFu);
    return dest;
}
