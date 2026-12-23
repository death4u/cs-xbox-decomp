/* libm_c22.c: fmod for the flat test image (x87 like the original's _CIfmod); weak, the other builds use the real libm */
__attribute__((weak)) double fmod(double x, double y)
{
    long double r = x;
    unsigned short status;
    do __asm__("fprem; fnstsw %1" : "+t"(r), "=a"(status) : "u"((long double)y)); while (status & 0x400);
    return r;
}
__attribute__((weak)) double acos(double x)
{
    long double r, s;
    __asm__("fsqrt" : "=t"(s) : "0"((1.0L - x) * (1.0L + x)));
    __asm__("fpatan" : "=t"(r) : "0"((long double)x), "u"(s) : "st(1)");
    return r;
}
__attribute__((weak)) double pow(double x, double y)
{
    long double l, i, f;
    if (x == 0) return 0;
    __asm__("fyl2x" : "=t"(l) : "0"((long double)x), "u"((long double)y) : "st(1)");
    __asm__("frndint" : "=t"(i) : "0"(l));
    __asm__("f2xm1" : "=t"(f) : "0"(l - i));
    __asm__("fscale" : "=t"(f) : "0"(f + 1), "u"(i));
    return f;
}
