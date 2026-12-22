/* heap_w4.c: a bump allocator for tests; tests/w4util.py patches the original malloc (22D86A) and free (22C609) to jump
 * here, since the image's heap is never initialised in the test machine.  State lives in the scratch area (reset per run). */
typedef unsigned int size_t;
#define HEAP_PTR (*(unsigned int *)0x0C00FFFC)
#define HEAP_BASE 0x0C00C000u
void *w4_test_malloc(size_t n)
{
    if (!HEAP_PTR) HEAP_PTR = HEAP_BASE;
    unsigned int p = HEAP_PTR;
    HEAP_PTR = (p + n + 15) & ~15u;
    return (void *)p;
}
/* free only logs the pointer (count at 0x0C00BFFC, pointers from 0x0C00B000) so tests can compare what was freed */
void w4_test_free(void *p)
{
    unsigned int *n = (unsigned int *)0x0C00BFFC;
    if (*n < 0x3FF) ((void **)0x0C00B000)[(*n)++] = p;
}
