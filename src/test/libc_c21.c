/* libc_c21.c: string functions for the flat test image only; the Vita and host builds link the real ones */
#ifdef DECOMP_TEST
__attribute__((weak, optimize("no-tree-loop-distribute-patterns"))) int strcmp(const char *a, const char *b)
{
    while (*a && *a == *b) a++, b++;
    return *(const unsigned char *)a - *(const unsigned char *)b;
}
__attribute__((weak, optimize("no-tree-loop-distribute-patterns"))) char *strcpy(char *to, const char *from)
{
    char *p = to;
    while ((*p++ = *from++)) ;
    return to;
}
__attribute__((weak, optimize("no-tree-loop-distribute-patterns"))) __SIZE_TYPE__ strlen(const char *s)
{
    __SIZE_TYPE__ n = 0;
    while (s[n]) n++;
    return n;
}
__attribute__((weak)) double fmod(double x, double y)
{
    double r;
    __asm__("1: fprem\n fnstsw %%ax\n testb $4, %%ah\n jnz 1b" : "=t"(r) : "0"(x), "u"(y) : "ax", "cc");
    return r;
}
#endif
