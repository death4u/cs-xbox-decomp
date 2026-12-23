/* r_beam2_w42.c - beams: callers of FORCE-listed functions, agent w42 */
#define W42_DEFINES_R_BeamLightning
#include "r_w42.h"

/* 087040: R_BeamLightning: a beam from start to end (no beam setup when modelIndex < 0: the beam stays allocated, NULL) */
BEAM *R_BeamLightning(const float *start, const float *end, int modelIndex, float life, float width, float amplitude,
                      float brightness, float speed)
{
    BEAM *b = cl_free_beams;

    if (!b)
        return 0;
    cl_free_beams = b->next;
    b->next = cl_active_beams;
    b->die = cl_time;
    cl_active_beams = b;
    if (modelIndex < 0)
        return 0;
    R_BeamSetup(b, modelIndex, end, start, life, width, amplitude, brightness, speed);
    return b;
}
