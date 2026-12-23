/* stubs_w19.c: test stand-ins for w19's tests */
#ifdef DECOMP_TEST
void w5_printf_log(const char *fmt, ...);
/* va (03F300) -> its text into w5's printf transcript (the original's %f needs the CRT's float support, never set up
 * in the test image); returns a fixed string */
char *w19_va_log(const char *fmt, unsigned a, unsigned b, unsigned c, unsigned d)
{
    static char s[] = "VA";
    w5_printf_log(fmt, a, b, c, d);
    return s;
}
#endif
