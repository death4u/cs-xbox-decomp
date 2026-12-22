/* libm_x87.c: the few libm functions the decompiled code calls, for the flat test image only (x87 like the
 * original: fsin/fcos/fsqrt on the 80-bit stack).  The Vita and host builds link the real libm. */
double sin(double x) { double r; __asm__("fsin" : "=t"(r) : "0"(x)); return r; }
double cos(double x) { double r; __asm__("fcos" : "=t"(r) : "0"(x)); return r; }
double sqrt(double x) { double r; __asm__("fsqrt" : "=t"(r) : "0"(x)); return r; }
float sinf(float x) { return (float)sin(x); }
float cosf(float x) { return (float)cos(x); }
float sqrtf(float x) { return (float)sqrt(x); }
