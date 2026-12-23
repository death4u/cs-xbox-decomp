/* stubs_w30.c: test stand-ins for w30's tests (transcript: w5's printf transcript) */
#ifdef DECOMP_TEST
void w5_printf_log(const char *fmt, ...);
int w24o_MSG_ReadBits(int n);
/* DELTA_ParseDelta (0448F0) for event_args_t: 4 bits say which fields follow */
static float w30_rf(void) { int v = w24o_MSG_ReadBits(3); return v < 2 ? 0.0f : (float)(w24o_MSG_ReadBits(12) - 2048) * 0.37f; }
int w30_parsedelta(unsigned char *from, unsigned char *to, unsigned fields)
{
    int sel = w24o_MSG_ReadBits(4), *t = (int *)to;
    float *f = (float *)to;
    if (sel & 1) t[1] = w24o_MSG_ReadBits(6) - 4;
    if (sel & 2) for (int i = 0; i < 3; i++) f[2 + i] = w30_rf();
    if (sel & 4) for (int i = 0; i < 3; i++) f[5 + i] = w30_rf();
    if (sel & 8) { t[0] = w24o_MSG_ReadBits(8); f[0x30 / 4] = w30_rf(); t[0x38 / 4] = w24o_MSG_ReadBits(8); }
    w5_printf_log("P%x,%x,%x|", sel, fields, from[0] | from[0x47]);
    return 0;
}
#endif
#ifdef DECOMP_TEST
/* SurfaceAtPoint (0770C0): logs its arguments, returns the dword at SCRATCH+F0 */
void *w30_surfatpoint(void *model, void *node, const unsigned *start, const unsigned *end)
{
    w5_printf_log("S%x,%x,%x,%x,%x,%x,%x,%x|", (unsigned)model, (unsigned)node, start[0], start[1], start[2], end[0], end[1], end[2]);
    return *(void **)0x0C0000F0;
}
#endif
