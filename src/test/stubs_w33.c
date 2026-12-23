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
