/* fs_w5.c: a fake IFileSystem with Open/Seek for tests (tests/w5util.py patch_fs5 points g_pFileSystem 438C28 at
 * w5_test_fs).  Same log and input stream as fs_w4.c; Open/Close/Seek are logged too ({tag, size, bytes} records).
 * Open returns the next handle of the list at 0x0C006FD0 (counter 0x0C006FE0); Seek moves in the input stream,
 * whose size is at 0x0C006FEC. */
#define LOG_POS (*(unsigned int *)0x0C006FFC)
#define LOG ((unsigned char *)0x0C007000)
#define IN_POS (*(unsigned char **)0x0C006FF8)
#define IN_BASE ((unsigned char *)0x0C009000)
#define IN_SIZE (*(int *)0x0C006FEC)
#define HANDLES ((void **)0x0C006FD0)
#define NOPEN (*(int *)0x0C006FE0)
static void log_rec(unsigned int tag, const void *buf, int size)
{
    unsigned char *p = LOG + LOG_POS;
    *(unsigned int *)p = tag; *(int *)(p + 4) = size;
    for (int i = 0; i < size; i++) p[8 + i] = ((const unsigned char *)buf)[i];
    LOG_POS += 8 + size;
}
static int slen(const char *s) { int n = 0; while (s[n]) n++; return n; }
static void *__attribute__((thiscall)) fs_open(void *fs, const char *name, const char *mode, const char *path)
{
    char b[300]; int n = 0;
    for (int i = 0; name[i] && n < 260; i++) b[n++] = name[i];
    b[n++] = '|';
    for (int i = 0; mode[i] && n < 290; i++) b[n++] = mode[i];
    log_rec(0x4E45504F, b, n);
    return HANDLES[NOPEN++ & 3];
}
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
static void __attribute__((thiscall)) fs_close(void *fs, void *file) { log_rec(0x534F4C43, &file, 4); }
static void __attribute__((thiscall)) fs_seek(void *fs, void *file, int pos, int whence)
{
    int r[3] = { (int)file, pos, whence };
    log_rec(0x4B454553, r, 12);
    if (whence == 0) IN_POS = IN_BASE + pos;
    else if (whence == 1) IN_POS += pos;
    else IN_POS = IN_BASE + IN_SIZE + pos;
}
static void __attribute__((thiscall)) fs_flush(void *fs, void *file) { log_rec(0x48534C46, &file, 4); }
static unsigned int __attribute__((thiscall)) fs_tell(void *fs, void *file) { return IN_POS - IN_BASE; }
static void fs_bad(void) { for (;;) __asm__ volatile("hlt"); }
static void *fs_vtbl[64] = {
    fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_bad, fs_open,
    fs_close, fs_seek, fs_tell, fs_bad, fs_bad, fs_bad, fs_bad, fs_flush, fs_bad, fs_read, fs_write,
};
void *w5_test_fs[1] = { fs_vtbl };
