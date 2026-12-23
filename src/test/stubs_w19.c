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
#ifdef DECOMP_TEST
/* a transcript of its own calls in w5's printf transcript (0x0C010000, length at 0x0C010FFC; patch_printf clears it) */
#define OUT ((char *)0x0C010000)
#define POS (*(unsigned int *)0x0C010FFC)
static void put(char c) { if (POS < 0xFF0) OUT[POS++] = c; }
static void puts_(const char *s) { if (!s) s = "(null)"; while (*s) put(*s++); }
static void puthex(unsigned v) { for (int i = 7; i >= 0; i--) put("0123456789abcdef"[(v >> (4 * i)) & 15]); }
#define RET (*(int *)0x0C006F00)
/* a fake IFileSystem: FileExists (+20) returns RET; RemoveFile (+18), Close (+30) are logged */
static int __attribute__((thiscall)) fs_exists(void *fs, const char *n) { put('E'); puts_(n); put('|'); return RET; }
static void __attribute__((thiscall)) fs_remove(void *fs, const char *n, const char *p) { put('R'); puts_(n); put(','); puts_(p); put('|'); }
static void __attribute__((thiscall)) fs_close(void *fs, void *f) { put('C'); puthex((unsigned)f); put('|'); }
static void fs_bad(void) { for (;;) __asm__ volatile("hlt"); }
static void *fs_vtbl[64] = { [0 ... 63] = (void *)fs_bad, [0x18 / 4] = (void *)fs_remove, [0x20 / 4] = (void *)fs_exists, [0x30 / 4] = (void *)fs_close };
void *w19_test_fs[1] = { fs_vtbl };
/* the client dll's GetHullBounds: logs, fills mins/maxs, returns hull < RET */
int w19_hull(int i, float *mins, float *maxs)
{
    put('H'); put('0' + i); put('|');
    for (int k = 0; k < 3; k++) { mins[k] = -16 - i - k; maxs[k] = 16 + i * 2 + k; }
    return i < RET;
}
#endif
#ifdef DECOMP_TEST
/* DispatchDirectUserMsg (02C5E0) -> the transcript: name, size and the bytes (up to 64) */
void w19_usermsg_log(const char *name, int size, const unsigned char *buf)
{
    put('U'); puts_(name); put(','); puthex(size); put(',');
    for (int i = 0; i < size && i < 64; i++) { put("0123456789abcdef"[buf[i] >> 4]); put("0123456789abcdef"[buf[i] & 15]); }
    put('|');
}
#endif
