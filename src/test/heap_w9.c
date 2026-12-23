/* heap_w9.c: a larger bump allocator for the w9 tests (the SXWad reader allocates two 128 KB buffers).  Pointer at
 * 0x0C00FFE8 (zeroed with the scratch area per run), blocks from 0x0C400000 (tests/w9util.py zeroes them); free logs
 * the pointer (count at 0x0C3F0000, pointers after it). */
typedef unsigned int size_t;
#define HEAP9_PTR (*(unsigned int *)0x0C00FFE8)
void *w9_test_malloc(size_t n)
{
    if (!HEAP9_PTR) HEAP9_PTR = 0x0C400000u;
    unsigned int p = HEAP9_PTR;
    HEAP9_PTR = (p + n + 15) & ~15u;
    return (void *)p;
}
void w9_test_free(void *p)
{
    unsigned int *n = (unsigned int *)0x0C3F0000;
    if (*n < 0x3FF) ((void **)0x0C3F0004)[(*n)++] = p;
}
/* XMemAlloc / XMemFree (202E9A / 202F3A, stdcall; zlib's default allocator on the Xbox) -> the same heap */
__attribute__((stdcall)) void *w9_test_xmemalloc(size_t n, unsigned attr) { return w9_test_malloc(n); }
__attribute__((stdcall)) void w9_test_xmemfree(void *p, unsigned attr) { w9_test_free(p); }
