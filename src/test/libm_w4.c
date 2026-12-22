/* libm_w4.c: x87 atan for the flat test image (weak; the Vita build links libm) */
__attribute__((weak)) long double atanl(long double x) { long double r; __asm__("fld1\n\tfpatan" : "=t"(r) : "0"(x)); return r; }
