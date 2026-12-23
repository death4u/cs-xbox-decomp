/* fs_w4.c: a fake IFileSystem for tests (tests/w4util.py points the original's g_pFileSystem 438C28 at w4_test_fs).
 * Write appends {file, size, bytes} records to a log in the scratch area; Read takes bytes from an input stream. */
#define LOG_POS (*(unsigned int *)0x0C006FFC)
#define LOG ((unsigned char *)0x0C007000)
#define IN_POS (*(unsigned char **)0x0C006FF8)
static int __attribute__((thiscall)) fs_write(void *fs, const void *buf, int size, void *file)
{
    unsigned char *p = LOG + LOG_POS;
    *(void **)p = file; *(int *)(p + 4) = size;
    for (int i = 0; i < size; i++) p[8 + i] = ((const unsigned char *)buf)[i];
    LOG_POS += 8 + size;
    return size;
}
static int __attribute__((thiscall)) fs_read(void *fs, void *buf, int size, void *file)
{
    for (int i = 0; i < size; i++) ((unsigned char *)buf)[i] = IN_POS[i];
    IN_POS += size;
    return size;
}
static void __attribute__((thiscall)) fs_close(void *fs, void *file) { *(void **)(LOG + 0x1FF0) = file; }
static unsigned int __attribute__((thiscall)) fs_tell(void *fs, void *file) { return (unsigned int)IN_POS - 0x0C009000; }
static void fs_bad(void) { for (;;) __asm__ volatile("hlt"); }
static void *fs_vtbl[64] = {
    fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_bad,
    fs_close, fs_bad, fs_tell, fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_read, fs_write,
};
void *w4_test_fs[1] = { fs_vtbl };
