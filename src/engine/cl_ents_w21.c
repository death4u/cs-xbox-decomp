/* cl_ents_w21.c - client entities (cl_ents.c of the Xbox engine, 0x024A90..0x0264E0), agent w21 */
#include "engine_w4.h"
#include "cl_w21.h"

/* 026450: CL_LerpPoint - the fraction of the way from the last packet to the next one (by ex_interp); 1 when the
 * two packets have the same time or in a timedemo, which also snaps cl.time to the packet's (and in a demo keeps
 * the frame length) */
xreal CL_LerpPoint(void)
{
    xreal d;
    if (cl_mtime0 - cl_mtime1 != 0.0 && !cls_timedemo) {
        if (ex_interp.value > 0.001)
            return ((xreal)cl_time - cl_mtime0) / ex_interp.value;
        return 1.0;
    }
    d = (xreal)cl_time - cl_oldtime;
    cl_time = cl_mtime0;
    if (cls_demoplayback)
        cl_oldtime = cl_mtime0 - d;
    return 1.0f;
}
