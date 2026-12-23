/* misc_p4.c - engine leftovers (agent p4): mod_print, the dirty-disc jump */
#include "p4_test_redirect.h"
#include "w32.h"
#undef Mod_Print
#undef FUN_000bf330
GLOBAL(byte, mod_known[]);                     /* 6E88E0: model_t[], 188h bytes each (model_w10.h) */
GLOBAL(int, mod_numknown);                     /* 551984 */
void DirtyDisc_ShowScreen(void);               /* 108470 */

/* 04B480: Mod_Print - "mod_print": the cached models */
void Mod_Print(void)
{
    int i;
    byte *mod;
    Con_Printf("Cached models:\n");
    for (i = 0, mod = mod_known; i < mod_numknown; i++, mod += 0x188)
        Con_Printf("%8p : %s\n", *(void **)(mod + 0x184), (char *)mod);   /* cache.data, name */
}

/* 0BF330: FUN_000bf330 - the "dirty disc" callback the start-up installs: jmp DirtyDisc_ShowScreen */
void FUN_000bf330(void) { DirtyDisc_ShowScreen(); }

#undef GL_Dump_f
GLOBAL(const char *, gl_vendor);               /* 6CE22C */
GLOBAL(const char *, gl_renderer);             /* 6CE224 */
GLOBAL(const char *, gl_version);              /* 6CE238 */
GLOBAL(const char *, gl_extensions);           /* 6CE228 */

/* 04F060: GL_Dump_f - "gl_dump": the strings of the GL driver that are set */
void GL_Dump_f(void)
{
    if (gl_vendor) Con_Printf("GL Vendor: %s\n", gl_vendor);
    if (gl_renderer) Con_Printf("GL Renderer: %s\n", gl_renderer);
    if (gl_version) Con_Printf("GL Version: %s\n", gl_version);
    if (gl_extensions) Con_Printf("GL Extensions: %s\n", gl_extensions);
}
