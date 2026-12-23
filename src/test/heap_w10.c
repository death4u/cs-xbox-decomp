/* heap_w10.c: a larger bump allocator for the w10 tests (heap_w4's area overlaps w3lib's call log): the tests patch
 * the original malloc (22D86A) to jump here.  The pointer lives in the scratch page that is cleared per case. */
#define W10_HEAP_PTR (*(unsigned int *)0x0C00FFF4)
#define W10_HEAP_BASE 0x0C400000u
void *w10_test_malloc(unsigned int n)
{
    if (!W10_HEAP_PTR) W10_HEAP_PTR = W10_HEAP_BASE;
    unsigned int p = W10_HEAP_PTR;
    W10_HEAP_PTR = (p + n + 15) & ~15u;
    return (void *)p;
}
