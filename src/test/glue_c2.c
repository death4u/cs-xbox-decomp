/* glue_c2.c: test-image helpers of the game-DLL modules */
#ifdef DECOMP_TEST
__attribute__((weak)) void *memset(void *d, int c, unsigned n) { char *p = d; while (n--) *p++ = c; return d; }
#endif
