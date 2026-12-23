/* fs_w10.c: a fake IFileSystem for the w10 (model loading) tests: Open / Size / Read / Close / GetReadBuffer /
 * ReleaseReadBuffer driven by a config block in the scratch area; every call is logged there. */
#define CFG ((unsigned int *)0x0C008F00)   /* [0] handle Open returns, [1] read buffer GetReadBuffer returns, [2] its size,
                                              [3] file size, [4] file data, [5] log count, then the log (4 dwords each) */
#define FLOG(a, b, c, d) do { unsigned int *l = CFG + 8 + 4 * (CFG[5] & 31); l[0] = (a); l[1] = (unsigned int)(b); l[2] = (unsigned int)(c); l[3] = (unsigned int)(d); CFG[5]++; } while (0)
static unsigned int crc(const char *s) { unsigned int h = 0; while (*s) h = h * 31 + (unsigned char)*s++; return h; }
static void *__attribute__((thiscall)) w10fs_open(void *fs, const char *name, const char *mode, const char *path)
{ FLOG(1, crc(name), crc(mode), path); return (void *)CFG[0]; }
static void __attribute__((thiscall)) w10fs_close(void *fs, void *f) { FLOG(2, f, 0, 0); }
static unsigned __attribute__((thiscall)) w10fs_size(void *fs, void *f) { FLOG(3, f, 0, 0); return CFG[3]; }
static int __attribute__((thiscall)) w10fs_read(void *fs, void *buf, int size, void *f)
{
    FLOG(4, buf, size, f);
    for (int i = 0; i < size; i++) ((unsigned char *)buf)[i] = ((unsigned char *)CFG[4])[i];
    return size;
}
static void *__attribute__((thiscall)) w10fs_getbuf(void *fs, void *f, int *size, int fail)
{ FLOG(5, f, 0, fail); if (CFG[1]) *size = CFG[2]; return (void *)CFG[1]; }
static void __attribute__((thiscall)) w10fs_release(void *fs, void *f, void *buf) { FLOG(6, f, buf, 0); }
static void w10fs_bad(void) { for (;;) __asm__ volatile("hlt"); }
#define B w10fs_bad
static void *w10fs_vtbl[32] = {
    B, B, B, B, B, B, B, B, B, B, B, w10fs_open, w10fs_close, B, B, w10fs_size, B, B, B, B, B, w10fs_read, B, B, B,
    w10fs_getbuf, w10fs_release, B, B, B, B, B,
};
void *w10_test_fs[1] = { w10fs_vtbl };
