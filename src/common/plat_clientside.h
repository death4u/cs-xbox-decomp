/* g_fClientSide (7D6D4C) per thread on the Vita (p1, round 8; the plat_svt_split.h mechanism).
 * The client sets it around client-side prediction, events and studio calls (cl_pred_w35, cl_ents_w33, cl_main_w33,
 * r_studio_c2) while the listen server's frame runs on core 1 (plat_svt.c).  The shared game-DLL code reads it
 * everywhere (traces, precaches, weapons): a bot on the server thread that read the client's 1 took
 * ClientSide_TraceLine (pHit NULL) and faulted in IsWalkableTraceLineClear.  The server thread has its own copy
 * (svt_sv_g_fClientSide, plat_svt.c); every other thread uses the original global.  Included after the declaration. */
#if defined(PLATFORM_VITA) && !defined(DECOMP_TEST) && !defined(g_fClientSide)
#include "plat_svt_split.h"
SVT_SPLIT_EXTERN(g_fClientSide);
#define g_fClientSide SVT_SEL(g_fClientSide)
#endif
