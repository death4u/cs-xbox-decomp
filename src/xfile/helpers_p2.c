/* helpers_p2.c (p2, round 8): two small separate functions of the game range that the fragment list kept apart:
 * the compiler's `vector constructor iterator` and the jump into XLiveMatch's destructor. */
#include "p2_test_redirect.h"
typedef void (
#ifdef DECOMP_TEST
    __attribute__((thiscall))
#endif
    *vci_ctor_t)(void *);
void XLiveMatch_Destruct(void *self);              /* 0FCAB0 (src/ui/xlive_match_c2.c) */

/* 071520: VectorCtorIterator (stack: ptr, size, count, ctor; ret 10h) - MSVC `vector constructor iterator` (??_H):
 * the default constructor (thiscall) of count objects of size bytes from ptr. The game's callers (MatrixStack_Push,
 * StudioSetupBones) have it as a plain loop in their C. */
void VectorCtorIterator(void *ptr, unsigned size, int count, vci_ctor_t ctor)
{
    char *p = ptr;
    int n;
    if (count - 1 < 0) return;
    for (n = count; n; n--) { ctor(p); p += size; }
}

/* 0F2AC0: XLiveMatch_DestructJump (ecx = self) - jmp 0FCAB0 */
void XLiveMatch_DestructJump(void *self)
{
    XLiveMatch_Destruct(self);
}
