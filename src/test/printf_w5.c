/* printf_w5.c: a stand-in for the original's printf-like functions (Con_Printf, Host_EndGame, ...) in tests
 * (tests/w5util.py patch_printf).  Each call appends its expanded text to a transcript at 0x0C010000 (length at
 * 0x0C010FFC), so arguments that point at stack buffers compare by content.  Floats are written as their bits. */
#define OUT ((char *)0x0C010000)
#define POS (*(unsigned int *)0x0C010FFC)
static void put(char c) { if (POS < 0xFF0) OUT[POS++] = c; }
static void puthex(unsigned long long v, int n) { for (int i = n - 1; i >= 0; i--) put("0123456789abcdef"[(v >> (4 * i)) & 15]); }
static void putint(int v) { char b[12]; int n = 0; unsigned u = v < 0 ? -(unsigned)v : v; if (v < 0) put('-'); do b[n++] = '0' + u % 10; while (u /= 10); while (n) put(b[--n]); }
void w5_printf_log(const char *fmt, ...)
{
    unsigned int *ap = (unsigned int *)&fmt + 1;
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
/* Cbuf_AddText (03B970, edi = text) -> the same transcript, marked with '>' */
__asm__(".globl w5_cbuf_log\nw5_cbuf_log:\n push %edi\n call w5_cbuf_log_c\n add $4, %esp\n ret\n");
void w5_cbuf_log_c(const char *text) { put('>'); while (*text) put(*text++); put('|'); }
/* cdecl functions taking strings (remove 238F72, rename 22CBBB, ...) -> the transcript, marked with '#' */
int w5_strlog1(const char *a) { put('#'); while (*a) put(*a++); put('|'); return 0; }
int w5_strlog2(const char *a, const char *b) { put('#'); while (*a) put(*a++); put(','); while (*b) put(*b++); put('|'); return 0; }
