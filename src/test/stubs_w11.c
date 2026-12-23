/* stubs_w11.c: stand-ins for original functions in w11's tests (tests/w11util.py): each appends to a transcript at
 * 0x0C0A0000 (length at 0x0C0AFFFC) what the call shows that does not depend on stack addresses. */
#define LOGBUF ((unsigned char *)0x0C0A0000)
#define LOGLEN (*(unsigned *)0x0C0AFFFC)
static void w11_put(const void *p, unsigned n) { for (unsigned i = 0; i < n && LOGLEN < 0x4000; i++) LOGBUF[LOGLEN++] = ((const unsigned char *)p)[i]; }
static void w11_put32(unsigned v) { w11_put(&v, 4); }
static void w11_puts(const char *s) { unsigned n = 0; while (s[n]) n++; w11_put(s, n + 1); }
/* DELTA_ParseDelta(from, to, fields): logs fields and *from; fills *to (0xFB bytes) from a counter */
int w11_ParseDelta(unsigned char *from, unsigned char *to, void *fields)
{
    static unsigned seed;
    w11_put32('D'); w11_put32((unsigned)fields); w11_put(from, 0xFB);
    seed = LOGLEN * 2654435761u;
    for (int i = 0; i < 0xFB; i++) { seed = seed * 1103515245u + 12345; to[i] = seed >> 16; }
    return 0;
}
/* printf-like: the format and the first 4 stack words after it */
void w11_printf(const char *fmt, unsigned a, unsigned b, unsigned c, unsigned d) { w11_put32('P'); w11_puts(fmt); }
void w11_nxprintf(int *np, const char *fmt) { w11_put32('N'); w11_put(np, 20); w11_puts(fmt); }
/* a hook with two pointer arguments, and the callback flag (7D6D4C) as it was during the call */
void w11_hook2(unsigned a, unsigned b) { w11_put32('H'); w11_put32(a); w11_put32(b); w11_put32(*(unsigned *)0x7D6D4C); }
void w11_hook6(unsigned a, unsigned b, unsigned c, unsigned d, unsigned e, unsigned f)
{ w11_put32('6'); w11_put32(a); w11_put32(b); w11_put32(c); w11_put32(d); w11_put32(e); w11_put32(f); w11_put32(*(unsigned *)0x7D6D4C); }
void w11_hook1(unsigned a) { w11_put32('1'); w11_put32(a); }
