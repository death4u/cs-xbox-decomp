/* libc_w4.c: CRT functions the original inlines (weak, so another module's copy wins) */
typedef unsigned int size_t;
__attribute__((weak)) int strcmp(const char *a, const char *b)
{
    while (*a && *a == *b) a++, b++;
    return *(unsigned char *)a < *(unsigned char *)b ? -1 : *(unsigned char *)a > *(unsigned char *)b;
}
__attribute__((weak)) size_t strlen(const char *s) { const char *p = s; while (*p) p++; return p - s; }
