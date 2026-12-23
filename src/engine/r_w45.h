/* r_w45.h - the engine renderer, continued (agent w45): beam shapes, client studio rendering, gl_draw / gl_rmain
 * leftovers.  Builds on r_w43.h. */
#ifndef R_W45_H
#define R_W45_H
#include "w45_test_redirect.h"
#include "r_w43.h"

double fmod(double x, double y);

/* ---- client studio rendering ---- */
GLOBAL(float, r_studio_defaultbox[6]);      /* 378AF0: -16 -16 -16, 16 16 16 */
GLOBAL(cvar_t, r_cullsequencebox);          /* 378ADC */
GLOBAL(int, sv_active);                     /* 5EF7C0 */
GLOBAL(int, svs_maxclients);                /* 636CE8 */
int R_StudioCheckBBox(void);                /* 08BF60 */
#endif
