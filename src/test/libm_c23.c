/* libm_c23.c: pow for the flat test image: the original's _CIpow (x and y on the x87 stack) */
double pow(double x, double y) { double r; __asm__("call *%3" : "=t"(r) : "0"(y), "u"(x), "r"(0x22EC8C) : "st(1)", "ecx", "edx", "cc", "memory"); return r; }
