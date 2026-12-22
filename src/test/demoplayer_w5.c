/* demoplayer_w5.c: a fake IDemoPlayer for tests (w5_test_demoplayer); its methods write to the printf transcript */
void w5_printf_log(const char *fmt, ...);
#define TC __attribute__((thiscall))
static void TC dp_settimescale(void *p, float s) { w5_printf_log("SetTimeScale %x", *(unsigned *)&s); }
static void TC dp_setpaused(void *p, int b) { w5_printf_log("SetPaused %i", b); }
static int TC dp_load(void *p, const char *name, int unk) { w5_printf_log("LoadGame %s %i", name, unk); return *(int *)0x0C006F00; }
static void TC dp_stop(void *p) { w5_printf_log("Stop"); }
static int TC dp_readmsg(void *p, unsigned char *data, int max) { w5_printf_log("ReadMsg %x %i", (unsigned)data, max); for (int i = 0; i < 8; i++) data[i] = i; return *(int *)0x0C006F04; }
static void TC dp_getseq(void *p, int *a, int *b, int *c, int *d, int *e, int *f, int *g) { *a = 1; *b = 2; *c = 3; *d = 4; *e = 5; *f = 6; *g = 7; w5_printf_log("GetSeq"); }
static void dp_bad(void) { for (;;) __asm__ volatile("hlt"); }
static void *dp_vtbl[64] = {
    dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad,
    dp_settimescale, dp_setpaused, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad,
    dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_bad, dp_load, dp_stop, dp_bad, dp_readmsg, dp_getseq,
};
void *w5_test_demoplayer[1] = { dp_vtbl };
