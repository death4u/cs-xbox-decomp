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
#ifdef DECOMP_TEST
/* NET_StringToAdr (06B7F0, ecx = s; stack: adr): 0 for names starting with 'x'; port 0 unless the name has a ':' */
__asm__(".globl w30_strtoadr\nw30_strtoadr:\n push %ecx\n call w30_strtoadr_c\n add $4, %esp\n ret\n");
int w30_strtoadr_c(const char *s, unsigned ret, unsigned char *adr)
{
    unsigned h = 5381; int colon = 0;
    w5_printf_log("A%s|", s);
    for (const char *p = s; *p; p++) { h = h * 33 + (unsigned char)*p; if (*p == ':') colon = 1; }
    for (int i = 0; i < 20; i++) adr[i] = (unsigned char)(h >> (i % 4 * 8)) + i;
    if (!colon) adr[18] = adr[19] = 0;
    return s[0] != 'x';
}
#endif
#ifdef DECOMP_TEST
/* efx R_RocketTrail (3714C0): logs start (by value), end and type */
void w30_rockettrail(const unsigned *start, const unsigned *end, int type)
{
    w5_printf_log("T%x,%x,%x,%x,%d|", start[0], start[1], start[2], (unsigned)end, type);
}
#endif
