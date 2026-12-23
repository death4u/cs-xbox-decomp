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
