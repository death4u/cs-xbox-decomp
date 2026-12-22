/* printf_w5.c: a stand-in for the original's printf-like functions (Con_Printf, Host_EndGame, ...) in tests
 * (tests/w5util.py patch_printf).  Each call appends its expanded text to a transcript at 0x0C010000 (length at
 * 0x0C010FFC), so arguments that point at stack buffers compare by content.  Floats are written as their bits. */
#define OUT ((char *)0x0C010000)
#define POS (*(unsigned int *)0x0C010FFC)
static void put(char c) { if (POS < 0xFF0) OUT[POS++] = c; }
static void puthex(unsigned long long v, int n) { for (int i = n - 1; i >= 0; i--) put("0123456789abcdef"[(v >> (4 * i)) & 15]); }
static void putint(int v) { char b[12]; int n = 0; unsigned u = v < 0 ? -(unsigned)v : v; if (v < 0) put('-'); do b[n++] = '0' + u % 10; while (u /= 10); while (n) put(b[--n]); }
static void fmt_out(const char *fmt, unsigned int *ap)
{
    for (const char *p = fmt; *p; p++) {
        if (*p != '%') { put(*p); continue; }
        p++;
        while (*p == '-' || *p == '+' || *p == ' ' || *p == '#' || *p == '0' || *p == '.' || (*p >= '1' && *p <= '9') || *p == 'l' || *p == 'h') put(*p++);
        switch (*p) {
        case 's': { const char *s = (const char *)*ap++; if (!s) s = "(null)"; while (*s) put(*s++); break; }
        case 'd': case 'i': case 'u': case 'c': putint((int)*ap++); break;
        case 'x': case 'X': case 'p': puthex(*ap++, 8); break;
        case 'f': case 'g': case 'e': { unsigned long long v = ap[0] | (unsigned long long)ap[1] << 32; ap += 2; put('<'); puthex(v, 16); put('>'); break; }
        case '%': put('%'); break;
        case 0: return;
        default: put('?'); put(*p);
        }
    }
    put('\n'); put('|');
}
void w5_printf_log(const char *fmt, ...) { fmt_out(fmt, (unsigned int *)&fmt + 1); }
/* FS_FPrintf (0468A0) -> the transcript, prefixed with the file handle */
void w5_fprintf_log(void *f, const char *fmt, ...) { put('@'); puthex((unsigned)f, 8); put(':'); fmt_out(fmt, (unsigned int *)&fmt + 1); }
/* Cbuf_AddText (03B970, edi = text) -> the same transcript, marked with '>' */
__asm__(".globl w5_cbuf_log\nw5_cbuf_log:\n push %edi\n call w5_cbuf_log_c\n add $4, %esp\n ret\n");
void w5_cbuf_log_c(const char *text) { put('>'); while (*text) put(*text++); put('|'); }
/* cdecl functions taking strings (remove 238F72, rename 22CBBB, ...) -> the transcript, marked with '#' */
int w5_strlog1(const char *a) { put('#'); while (*a) put(*a++); put('|'); return 0; }
int w5_strlog2(const char *a, const char *b) { put('#'); while (*a) put(*a++); put(','); while (*b) put(*b++); put('|'); return 0; }
/* the same for a one-string function that returns the value at 0x0C005FF8 (Cvar_FindVar ...) */
int w5_strlog1_ret(const char *a) { w5_strlog1(a); return *(int *)0x0C005FF8; }
/* Cvar_DirectSet (041F90) and the like: a pointer and a string */
void w5_ptrstr_log(void *p, const char *s) { put('$'); puthex((unsigned)p, 8); put(','); while (*s) put(*s++); put('|'); }
/* a client callback (size, buffer): logs the size and the buffer's bytes as hex */
void w5_buflog(int size, unsigned char *b) { put('B'); putint(size); put(':'); for (int i = 0; i < size && i < 0x200; i++) puthex(b[i], 2); put('|'); }
/* the client's demo client-data callback: logs the time's bits, returns the value at 0x0C006F00 */
int w5_cdata_cb(unsigned char *cdata, float time) { put('C'); puthex(*(unsigned *)&time, 8); put('|'); return *(int *)0x0C006F00; }
/* an engine-destination hook (pointers to the arguments): logs the first five pointed-to dwords */
void w5_hook_log(unsigned *a, unsigned *b, unsigned *c, unsigned *d, unsigned *e) { put('H'); puthex(*a, 8); put('|'); }
/* w5_reglog_gen: a stand-in for an original register-argument function (tests/w5util.py patch_reglog jumps the
 * original to a trampoline "push mask; push n; jmp w5_reglog_gen").  Writes the registers in mask (bits: eax ecx edx
 * ebx esi edi) and n stack arguments to the transcript; returns the value at 0x0C005FF8. */
void w5_reglog_c(unsigned *r)
{
    static const int order[6] = { 7, 6, 5, 4, 1, 0 };   /* pushal: edi esi ebp esp ebx edx ecx eax */
    unsigned n = r[8], mask = r[9];
    put('R');
    for (int i = 0; i < 6; i++) if (mask & (1 << i)) { puthex(r[order[i]], 8); put(' '); }
    for (unsigned i = 0; i < n; i++) { puthex(r[11 + i], 8); put(' '); }
    put('|');
}
__asm__(".globl w5_reglog_gen\nw5_reglog_gen:\n pushal\n push %esp\n call w5_reglog_c\n add $4, %esp\n popal\n add $8, %esp\n"
        " mov 0x0C005FF8, %eax\n ret\n");
/* qglColor4f (stdcall pointer 6A8DE0) -> the transcript */
void __attribute__((stdcall)) w5_color4f(float r, float g, float b, float a)
{
    put('G'); puthex(*(unsigned *)&r, 8); puthex(*(unsigned *)&g, 8); puthex(*(unsigned *)&b, 8); puthex(*(unsigned *)&a, 8); put('|');
}
void w5_hook0_log(void) { put('H'); put('|'); }
