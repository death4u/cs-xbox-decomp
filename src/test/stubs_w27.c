/* stubs_w27.c: test stand-ins for w27's tests (transcript: w5's printf transcript) */
#ifdef DECOMP_TEST
void w5_printf_log(const char *fmt, ...);
/* the Live receipt maker (*(5EF184)): out = a mix of the key, length from the key's first byte (0..0x80) */
int w27_receipt(const unsigned char *in, int len, unsigned char *out, int outsize)
{
    int n, i;
    if (*(volatile int *)0x748524) {   /* msg_badread: the key was not read (stack garbage) */
        w5_printf_log("Kbad|");
        for (i = 0; i < 5; i++) out[i] = (unsigned char)(0xA0 + i);
        return 5;
    }
    w5_printf_log("K%d,%d:", len, outsize);
    for (i = 0; i < len; i++) w5_printf_log("%x.", in[i]);
    n = len ? in[0] % 0x81 : 0;
    for (i = 0; i < n; i++) out[i] = (unsigned char)(in[i % len] ^ (i * 7));
    w5_printf_log("|");
    return n;
}
/* CL_BuildMapPreloadList (02E440): logs its arguments, *ppList = a fixed pointer, returns 1 unless the map cycle starts with 'n' */
int w27_preload(char **ppList, const char *cycle, const char *curmap)
{
    w5_printf_log("L%s,%s|", cycle, curmap);
    *ppList = cycle[0] == 'z' ? 0 : (char *)0x0C00F000;
    return cycle[0] != 'n';
}
#endif
#ifdef DECOMP_TEST
/* IFileSystem::Write (vtable +58, thiscall): logs the bytes */
int __attribute__((thiscall)) w27_fswrite(void *fs, const unsigned char *buf, int n, int f)
{
    w5_printf_log("W%x,%d,%x:", (unsigned)fs, n, f);
    for (int i = 0; i < n && i < 64; i++) w5_printf_log("%x.", buf[i]);
    w5_printf_log("|");
    return n;
}
/* IFileSystem::Open (vtable +2C, thiscall): logs the name and mode, returns 0x777 unless the name starts with 'n' */
int __attribute__((thiscall)) w27_fsopen(void *fs, const char *name, const char *mode, const char *path)
{
    w5_printf_log("O%s,%s,%x|", name, mode, (unsigned)path);
    return name[0] == 'n' ? 0 : 0x777;
}
#endif
#ifdef DECOMP_TEST
/* *(543170): the client's aim angles */
void w27_aim(int *out) { w5_printf_log("A|"); out[0] = 0x11223344; out[1] = 0x55667788; }
#endif
#ifdef DECOMP_TEST
/* IFileSystem::Read (vtable +54, thiscall): from the stream at 0x0C00E100 (cursor at 0x0C00E000, end at 0x0C00E004) */
int __attribute__((thiscall)) w27_fsread(void *fs, unsigned char *buf, int n, int f)
{
    int *cur = (int *)0x0C00E000, end = ((int *)0x0C00E000)[1], i;
    w5_printf_log("R%d,%x|", n, f);
    for (i = 0; i < n && *cur < end; i++) buf[i] = ((unsigned char *)0x0C00E100)[(*cur)++];
    return i;
}
#endif
