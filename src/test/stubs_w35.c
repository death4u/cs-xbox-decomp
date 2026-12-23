/* stubs_w35.c: test stand-ins for w35's tests */
#ifdef DECOMP_TEST
#define W35_SCR(o) ((unsigned char *)0x0C000000 + (o))
static void w35_copy(unsigned char *d, const unsigned char *s, int n) { while (n--) *d++ = *s++; }
/* the client dll's HUD_PlayerMove (cl_funcs 7D6CB8): records pmove's inputs (the call's n-th 0x400 bytes at
 * SCRATCH+0x20000), then moves the player: pmove's first 0x240 bytes from SCRATCH+0x18000 + n * 0x240 */
void w35_clientmove(unsigned char *pm, int server)
{
    unsigned n = (*(unsigned *)W35_SCR(0x7F00))++ & 7;
    unsigned char *d = W35_SCR(0x20000 + 0x400 * n);
    *(unsigned *)d = (unsigned)server;
    w35_copy(d + 4, pm, 0x240);
    w35_copy(d + 0x244, pm + 0x4190C, 0x34);
    w35_copy(d + 0x278, pm + 0x4B8A4, 0x100);
    w35_copy(d + 0x378, pm + 0x4BA64, 0x14);
    w35_copy(pm, W35_SCR(0x18000 + 0x240 * n), 0x240);
}
/* the client dll's HUD_PostRunCmd (cl_funcs 7D6D04): records from, to, the command, runfuncs, the time and the seed
 * (the call's n-th 0x1700 bytes at SCRATCH+0x30000) */
void w35_postruncmd(unsigned char *from, unsigned char *to, unsigned char *cmd, int runfuncs, double time, unsigned seed)
{
    unsigned n = (*(unsigned *)W35_SCR(0x7F04))++ & 7;
    unsigned char *d = W35_SCR(0x30000 + 0x1700 * n);
    w35_copy(d, from, 0xB4C);
    w35_copy(d + 0xB4C, to, 0xB4C);
    w35_copy(d + 0x1698, cmd, 0x34);
    *(int *)(d + 0x16CC) = runfuncs;
    *(double *)(d + 0x16D0) = time;
    *(unsigned *)(d + 0x16D8) = seed;
}
#endif
#ifdef DECOMP_TEST
void w5_printf_log(const char *fmt, ...);
/* CL_RunUsercmd (032560): logs from, to, the command, runfuncs, the time's bits and the seed; time += 0.015 */
void w35_runusercmd(unsigned char *from, unsigned char *to, unsigned char *cmd, int runfuncs, double *pfElapsed, unsigned seed)
{
    unsigned *t = (unsigned *)pfElapsed;
    w5_printf_log("RU%x,%x,%x,%d,%x%x,%x|", (unsigned)from, (unsigned)to, (unsigned)cmd, runfuncs, t[1], t[0], seed);
    *pfElapsed += 0.015;
}
#endif
#ifdef DECOMP_TEST
/* PVSNode (0779E0): logs the node and the box, returns the value at SCRATCH+0x7F08 */
int w35_pvsnode(void *node, const unsigned *mins, const unsigned *maxs)
{
    w5_printf_log("PV%x,%x,%x,%x,%x,%x,%x|", (unsigned)node, mins[0], mins[1], mins[2], maxs[0], maxs[1], maxs[2]);
    return *(int *)W35_SCR(0x7F08);
}
/* the client dll's HUD_AddEntity (7D6CF0): logs, returns the value at SCRATCH+0x7F0C */
int w35_addentity(int type, void *ent, const char *name)
{
    w5_printf_log("AE%d,%x,%x|", type, (unsigned)ent, (unsigned)name);
    return *(int *)W35_SCR(0x7F0C);
}
/* the client dll's HUD_TempEntUpdate (7D6D2C): logs its arguments */
void w35_tentupdate(double ft, double t, double g, void *pfree, void *pactive, void *add, void *snd)
{
    unsigned *a = (unsigned *)&ft, *b = (unsigned *)&t, *c = (unsigned *)&g;
    w5_printf_log("TU%x%x,%x%x,%x%x,%x,%x,%x,%x|", a[1], a[0], b[1], b[0], c[1], c[0], (unsigned)pfree, (unsigned)pactive, (unsigned)add, (unsigned)snd);
}
#endif
#ifdef DECOMP_TEST
/* S_FindName (100CF0): logs the name, returns SCRATCH+0x5000 + 0x10 * (call number) */
void *w35_findname(const char *name, int *pf)
{
    unsigned n = (*(unsigned *)W35_SCR(0x7F10))++;
    w5_printf_log("SF%s,%x|", name, (unsigned)pf);
    return W35_SCR(0x5000 + 0x10 * n);
}
/* Mod_FindName (048E40, eax = name): logs the name, returns SCRATCH+0x6000 + 0x80 * (call number) */
__asm__(".globl w35_modfindname\nw35_modfindname:\n push %eax\n call w35_modfindname_c\n add $4, %esp\n ret\n");
void *w35_modfindname_c(const char *name, int ret, int crc)
{
    unsigned n = (*(unsigned *)W35_SCR(0x7F14))++;
    w5_printf_log("MF%s,%d|", name, crc);
    return W35_SCR(0x6000 + 0x80 * n);
}
/* Mod_LoadModel (048F30, eax = mod): logs, returns mod */
__asm__(".globl w35_modload\nw35_modload:\n push %eax\n call w35_modload_c\n add $4, %esp\n ret\n");
void *w35_modload_c(void *mod, int ret, int crash, int crc)
{
    w5_printf_log("ML%x,%d,%d|", (unsigned)mod, crash, crc);
    return mod;
}
#endif
#ifdef DECOMP_TEST
/* R_TracerParticles (efx 3714FC): logs org, vel and life */
void *w35_tracerparticles(const unsigned *org, const unsigned *vel, float life)
{
    w5_printf_log("TP%x,%x,%x,%x,%x,%x,%x|", org[0], org[1], org[2], vel[0], vel[1], vel[2], *(unsigned *)&life);
    return 0;
}
#endif
