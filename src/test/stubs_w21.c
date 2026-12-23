/* stubs_w21.c: test stand-ins for w21's tests (transcript: w5's printf transcript) */
#ifdef DECOMP_TEST
void w5_printf_log(const char *fmt, ...);
typedef union { float f; unsigned u; } fu_t;
static unsigned fbits(float f) { fu_t x; x.f = f; return x.u; }
/* S_StartDynamicSound (100F10, ecx = origin) */
__asm__(".globl w21_dynsound\nw21_dynsound:\n push %ecx\n call w21_dynsound_c\n add $4, %esp\n ret\n");
void w21_dynsound_c(const float *o, int ret, int ent, int chan, const char *name, float vol, float att, int pitch, int pos)
{
    w5_printf_log("D%d,%d,%s,%x,%x,%x,%x,%x,%d,%d|", ent, chan, name ? name : "(null)", fbits(o[0]), fbits(o[1]), fbits(o[2]), fbits(vol), fbits(att), pitch, pos);
}
/* S_StartStaticSound (1011C0, ecx = name) */
__asm__(".globl w21_statsound\nw21_statsound:\n push %ecx\n call w21_statsound_c\n add $4, %esp\n ret\n");
void w21_statsound_c(const char *name, int ret, int ent, int chan, const float *o, float vol, float att, int flags, int pitch)
{
    w5_printf_log("S%d,%d,%s,%x,%x,%x,%x,%x,%d,%d|", ent, chan, name ? name : "(null)", fbits(o[0]), fbits(o[1]), fbits(o[2]), fbits(vol), fbits(att), flags, pitch);
}
#endif
#ifdef DECOMP_TEST
/* COM_ExplainDisconnection (03DF70) -> the transcript */
void w21_explain_log(int print, const char *fmt, unsigned a, unsigned b, unsigned c)
{
    w5_printf_log("X%d:", print);
    w5_printf_log(fmt, a, b, c);
    w5_printf_log("|");
}
#endif
#ifdef DECOMP_TEST
/* Netchan_CreateFragments (06AA90, esi = chan): the message's name, size and bytes (up to 16) */
typedef struct { const char *name; int flags; unsigned char *data; int maxsize, cursize; } w21_sb_t;
__asm__(".globl w21_createfrag\nw21_createfrag:\n push %esi\n call w21_createfrag_c\n add $4, %esp\n ret\n");
void w21_createfrag_c(void *chan, int ret, int server, w21_sb_t *msg)
{
    w5_printf_log("F%x,%d,%s,%x,%d,%d:", (unsigned)chan, server, msg->name, msg->flags, msg->maxsize, msg->cursize);
    for (int i = 0; i < msg->cursize && i < 16; i++) w5_printf_log("%x.", msg->data[i]);
    w5_printf_log("|");
}
#endif
#ifdef DECOMP_TEST
#include "mathlib.h"
xreal CL_LerpPoint(void);
void w21_st0_CL_LerpPoint(void) { *(volatile long double *)0x0C00F000 = CL_LerpPoint(); }
#endif
