/* qgl_w39.c - the QGL layer (Quake 2 style qgl_win.c in the GoldSrc engine), agent w39 */
#define W39_DEFINES_GLimp_LogNewFrame
#include "r_w39.h"

/* 082E30: GLimp_LogNewFrame: marks the frame in the gl_log file */
void GLimp_LogNewFrame(void)
{
    if (glw_log_fp)
        FS_FPrintf(glw_log_fp, "*** R_BeginFrame ***\n");
}
