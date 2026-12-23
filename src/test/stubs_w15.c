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
