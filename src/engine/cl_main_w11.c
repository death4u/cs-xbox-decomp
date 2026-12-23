/* cl_main_w11.c - client main (cl_main.c, 0x026AB0-0x02BA10), agent w11 */
#include "cl_w11.h"
#ifdef DECOMP_TEST
/* w5's tests pass the original's address to Netchan_Setup (globals_w5.ld maps the name to it) */
#define CL_GetFragmentSize w11c_CL_GetFragmentSize
#endif
GLOBAL(cvar_t, cl_dlmax);                 /* 371C6C */

/* 027280: CL_GetFragmentSize - the netchan's fragment size: cl_dlmax (16..1024) once connected, else 128 */
int CL_GetFragmentSize(void *state)
{
    if (*(int *)state != 5)
        return 128;
    if (!(cl_dlmax.value >= 16.0f))
        return 128;
    if (cl_dlmax.value > 1024.0)
        return Q_ftol(1024.0);
    return Q_ftol(cl_dlmax.value);
}
