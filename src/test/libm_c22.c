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
