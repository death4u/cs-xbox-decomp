/* libm_c23.c: pow for the flat test image: the original's _CIpow (x and y on the x87 stack) */
double pow(double x, double y) { double r; __asm__("call *%3" : "=t"(r) : "0"(y), "u"(x), "r"(0x22EC8C) : "st(1)", "ecx", "edx", "cc", "memory"); return r; }
/* the original computes fsin / fcos on 80-bit intermediates */
long double sinl(long double x) { __asm__("fsin" : "+t"(x)); return x; }
long double cosl(long double x) { __asm__("fcos" : "+t"(x)); return x; }
long double sqrtl(long double x) { __asm__("fsqrt" : "+t"(x)); return x; }
long double atan2l(long double y, long double x) { long double r; __asm__("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }
long double fmodl(long double x, long double y) { __asm__("1: fprem; fnstsw %%ax; sahf; jp 1b" : "+t"(x) : "u"(y) : "ax", "cc"); return x; }
long double powl(long double x, long double y) { long double r; __asm__("call *%3" : "=t"(r) : "0"(y), "u"(x), "r"(0x22EC8C) : "st(1)", "ecx", "edx", "cc", "memory"); return r; }
