/* libm_c21.c: 80-bit libm functions for the flat test image only (x87 like the original) */
#ifdef DECOMP_TEST
__attribute__((weak)) long double sinl(long double x) { long double r; __asm__("fsin" : "=t"(r) : "0"(x)); return r; }
__attribute__((weak)) long double cosl(long double x) { long double r; __asm__("fcos" : "=t"(r) : "0"(x)); return r; }
__attribute__((weak)) long double sqrtl(long double x) { long double r; __asm__("fsqrt" : "=t"(r) : "0"(x)); return r; }
__attribute__((weak)) long double atan2l(long double y, long double x) { long double r; __asm__("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }
#endif
