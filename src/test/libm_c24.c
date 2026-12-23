/* libm_c24.c: more libm functions for the flat test image only (x87 like the original) */
#ifdef DECOMP_TEST
__attribute__((weak)) double tan(double x) { double r, o; __asm__("fptan" : "=t"(o), "=u"(r) : "0"(x)); return r; }
__attribute__((weak)) double atan2(double y, double x) { double r; __asm__("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }
double sqrt(double);
__attribute__((weak)) double acos(double x) { return atan2(sqrt(1 - x * x), x); }
#endif
#ifdef DECOMP_TEST
__attribute__((weak)) int isalpha(int c) { return (c | 0x20) >= 'a' && (c | 0x20) <= 'z'; }      /* "C" locale */
#endif
