/* r_bdraw_w43.c - the beam list each frame (GoldSrc r_beam.c R_DrawBeams), agent w43 */
#define W42_DEFINES_R_DrawBeams
#include "r_w43.h"

/* 089C60: R_DrawBeams: frees the beams that died (not FBEAM_FOREVER), draws the others and the beam entities, without
 * alpha test, depth writes or culling.  (The head of the list goes when die < cl.time, the others when die <= cl.time.) */
void R_DrawBeams(void)
{
    BEAM *pbeam, *pnext;
    float frametime;

    if (!cl_active_beams && !cl_numbeamentities)
        return;
    frametime = cl_time - cl_oldtime;
    qglDisable(GL_ALPHA_TEST);
    qglDepthMask(0);
    W43_TRI->CullFace(TRI_NONE);
    while ((pbeam = cl_active_beams) != 0 && !(pbeam->flags & FBEAM_FOREVER) && pbeam->die < cl_time) {
        cl_active_beams = pbeam->next;
        pbeam->next = cl_free_beams;
        cl_free_beams = pbeam;
    }
    for (pbeam = cl_active_beams; pbeam; pbeam = pbeam->next) {
        while ((pnext = pbeam->next) != 0 && !(pnext->flags & FBEAM_FOREVER) && pnext->die <= cl_time) {
            pbeam->next = pnext->next;
            pnext->next = cl_free_beams;
            cl_free_beams = pnext;
        }
        R_DrawBeam(pbeam, frametime);
    }
    R_DrawCustomBeams(frametime);
    qglDepthMask(1);
    W43_TRI->CullFace(TRI_FRONT);
    W43_TRI->RenderMode(0);
}
