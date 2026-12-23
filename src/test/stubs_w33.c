/* stubs_w33.c: test stand-ins for w33's tests (transcript: w5's printf transcript) */
#ifdef DECOMP_TEST
void w5_printf_log(const char *fmt, ...);
/* PM_PlayerTrace (076030, returns pmtrace_t through a hidden pointer the caller pops): logs start, end, flags and
 * ignore_pe, returns the 0x44 bytes at SCRATCH+0x6000 */
typedef struct { unsigned d[17]; } w33_tr_t;
__attribute__((callee_pop_aggregate_return(0))) w33_tr_t w33_playertrace(const unsigned *start, const unsigned *end, int flags, int ignore)
{
    w5_printf_log("PT%x,%x,%x,%x,%x,%x,%x,%d|", start[0], start[1], start[2], end[0], end[1], end[2], flags, ignore);
    return *(w33_tr_t *)0x0C006000;
}
#endif
#ifdef DECOMP_TEST
/* Netchan_Transmit (0698D0): logs the channel, the length and the data */
void w33_nettransmit(void *chan, int len, const unsigned char *data)
{
    w5_printf_log("NT%x,%d:", (unsigned)chan, len);
    for (int i = 0; i < len && i < 1200; i += 4) {
        unsigned v = 0;
        for (int k = 0; k < 4 && i + k < len; k++) v |= (unsigned)data[i + k] << (8 * k);
        w5_printf_log("%x", v);
    }
}
/* Con_NXPrintf (040CE0): logs the con_nprint_t and the text */
void w33_nxprintf(const unsigned *info, const char *fmt)
{
    w5_printf_log("NX%x,%x,%x,%x,%x:%s|", info[0], info[1], info[2], info[3], info[4], fmt);
}
#endif
#ifdef DECOMP_TEST
/* MSG_WriteUsercmd (03E080, eax = buf; stack: to, from): logs to and from (16 bytes each) and appends 2 bytes */
__asm__(".globl w33_writeusercmd\nw33_writeusercmd:\n push %eax\n call w33_writeusercmd_c\n add $4, %esp\n ret\n");
void w33_writeusercmd_c(int *buf, unsigned ret, const unsigned *to, const unsigned *from)
{
    unsigned char *data = *(unsigned char **)(buf + 2);
    w5_printf_log("WU%x,%x,%x,%x,%x/%x,%x,%x,%x", buf[4], to[0], to[1], to[2], to[3], from[0], from[1], from[2], from[3]);
    if (buf[4] + 2 <= buf[3]) { data[buf[4]] = (unsigned char)(to[0] ^ from[1]); data[buf[4] + 1] = (unsigned char)(to[2] >> 3); buf[4] += 2; }
}
#endif
#ifdef DECOMP_TEST
/* PM_PlayerTraceExt (0756D0, hidden return pointer): logs its arguments, returns the n-th 0x44 bytes at SCRATCH+0x6000 */
__attribute__((callee_pop_aggregate_return(0))) w33_tr_t w33_tracext(const unsigned *start, const unsigned *end, int flags, int numents, void *ents, int ignore, void *filter)
{
    unsigned n = (*(unsigned *)0x0C005FFC)++;
    w5_printf_log("TX%x,%x,%x,%x,%x,%x,%x,%x,%x,%d,%x|", start[0], start[1], start[2], end[0], end[1], end[2], flags, numents, (unsigned)ents, ignore, (unsigned)filter);
    return ((w33_tr_t *)0x0C006000)[n & 7];
}
#endif
