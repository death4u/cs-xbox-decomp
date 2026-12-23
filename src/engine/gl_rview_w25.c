/* gl_rview_w25.c - R_RenderView (GoldSrc gl_rmain.c), agent w25: a file of its own so that its test calls the
 * original R_RenderScene, R_DrawViewModel ... (tests/w25_thunks.py FORCE) */
#include "r_w25.h"

/* 04EF00: R_RenderView: one view: clear, scene, view model, screen blend; r_speeds prints the frame's counters */
void R_RenderView(void)
{
    double time1 = 0, time2;
    float fps;

    if (r_norefresh.value != 0)
        return;
    if (!r_worldentity_model || !cl_worldmodel)
        Sys_Error("R_RenderView: NULL worldmodel");
    if (r_speeds.value != 0) {
        qglFinish();
        time1 = Sys_FloatTime();
        c_brush_polys = 0;
        c_polys = 0;
    }
    mirror = 0;
    r_frameSeq17 = Q_ftol(Timer_GetSeconds(g_frameTimer) * g_frameTimerRate) % 17;
    R_Clear();
    if (!r_refdef_onlyClientDraws)
        R_PreDrawViewModel();
    R_RenderScene();
    if (!r_refdef_onlyClientDraws) {
        R_DrawViewModel();
        R_PolyBlend();
    }
    S_ExtraUpdate(g_553ED8);
    if (r_speeds.value != 0) {
        fps = cl_time - cl_oldtime;
        if (fps > 0)
            fps = 1.0f / fps;
        time2 = Sys_FloatTime();
        Con_Printf("%3ifps %3i ms  %4i wpoly %4i epoly\n", Q_ftol(fps + 0.5), Q_ftol((time2 - time1) * 1000.0),
                   c_brush_polys, c_polys);
    }
}
