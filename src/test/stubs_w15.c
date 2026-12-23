/* stubs_w15.c: stand-ins for original functions in w15's tests: they append to w11's transcript (0x0C0A0000, length
 * at 0x0C0AFFFC; tests/w11util.py clear_log / LOGOUT) what the call shows that does not depend on stack addresses. */
#define LOGBUF ((unsigned char *)0x0C0A0000)
#define LOGLEN (*(unsigned *)0x0C0AFFFC)
static void put(const void *p, unsigned n) { for (unsigned i = 0; i < n && LOGLEN < 0x4000; i++) LOGBUF[LOGLEN++] = ((const unsigned char *)p)[i]; }
static void put32(unsigned v) { put(&v, 4); }
/* NET_SendPacket (06CC70: ebx = sock, ecx = data; stack: length, netadr_t) */
__asm__(".globl w15_sendpacket\nw15_sendpacket:\n push %ecx\n push %ebx\n call w15_sendpacket_c\n add $8, %esp\n ret\n");
void w15_sendpacket_c(int sock, const unsigned char *data, unsigned ret, int len, unsigned a0, unsigned a1, unsigned a2, unsigned a3, unsigned a4)
{
    put32('S'); put32(sock); put32(len); put(data, len > 0 && len < 0x1000 ? len : 0);
    put32(a0); put32(a1); put32(a2); put32(a3); put32(a4);
}
/* cl_funcs.pConnectionlessPacket (7D6D1C): logs its arguments, fills the response from 0x0C0AF000 (size at
 * 0x0C0AF800, return value at 0x0C0AF804) */
int w15_connectionless(const void *from, const char *args, unsigned char *resp, int *size)
{
    put32('C'); put32((unsigned)from); while (*args) put(args++, 1); put32(*size);
    *size = *(int *)0x0C0AF800;
    for (int i = 0; i < 64; i++) resp[i] = ((unsigned char *)0x0C0AF000)[i];
    return *(int *)0x0C0AF804;
}
/* Netchan_OutOfBandPrint (0694C0, cdecl: sock, netadr_t, fmt, ...): logs the socket, the address, the format and,
 * for "%s", the string */
void w15_oobprint(int sock, unsigned a0, unsigned a1, unsigned a2, unsigned a3, unsigned a4, const char *fmt, const char *s)
{
    put32('O'); put32(sock); put32(a0); put32(a1); put32(a2); put32(a3); put32(a4);
    while (*fmt) put(fmt++, 1);
    put32(0);
    if (fmt[-1] == 's' && fmt[-2] == '%') while (*s) put(s++, 1);
    put32(0);
}
/* COM_ExplainDisconnection (03DF70: print, fmt, ...): logs print and the format string */
void w15_explain(int print, const char *fmt) { put32('X'); put32(print); while (*fmt) put(fmt++, 1); put32(0); }
/* Netchan_Transmit (0698D0): logs the channel, the length and the data */
void w15_transmit(unsigned chan, int len, const unsigned char *data) { put32('T'); put32(chan); put32(len); put(data, len > 0 && len < 0x400 ? len : 0); }
/* a file system object whose method at vtable +0x98 logs its string (others halt) */
static void __attribute__((thiscall)) fs_strlog(void *self, const char *s) { put32('F'); while (*s) put(s++, 1); put32(0); }
static void fs_bad(void) { for (;;) __asm__ volatile("hlt"); }
static void *fs_vtbl[64] = {
    [0 ... 63] = (void *)fs_bad, [0x98 / 4] = (void *)fs_strlog };
void *w15_test_fs[1] = { fs_vtbl };
static void __attribute__((thiscall)) fs_void_a0(void *self) { put32('a'); put32((unsigned)self); }
static void __attribute__((thiscall)) fs_str_9c(void *self, const char *s) { put32('9'); while (*s) put(s++, 1); put32(0); }
static void *fs2_vtbl[64] = { [0 ... 63] = (void *)fs_bad, [0xA0 / 4] = (void *)fs_void_a0, [0x9C / 4] = (void *)fs_str_9c, [3] = (void *)fs_void_a0 };
void *w15_test_fs2[1] = { fs2_vtbl };
/* cdecl one string argument: logged */
void w15_strlog(const char *s) { put32('s'); while (*s) put(s++, 1); put32(0); }
