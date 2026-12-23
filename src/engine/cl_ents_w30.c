/* cl_ents_w30.c - client entities (cl_ents.c 0x024A90-0x0264E0), agent w30 */
#include "cl_w30.h"

/* 024A90: R_ParticlePoint - one particle at org (+ zoffset), rising at zvel, for `life` seconds (074A70's lines) */
void R_ParticlePoint(const float *org, short color, float life, int zoffset, int zvel)
{
    w30_particle_t *p = free_particles;

    if (!p)
        return;
    free_particles = p->next;
    p->next = active_particles;
    active_particles = p;
    p->die = (float)((xreal)life + cl_time);
    p->packedColor = 0;
    p->type = 0;
    p->color = color;
    p->vel[0] = vec3_origin[0];
    p->vel[1] = vec3_origin[1];
    p->vel[2] = vec3_origin[2];
    p->vel[2] = (float)((xreal)zvel + p->vel[2]);
    p->org[0] = org[0];
    p->org[1] = org[1];
    p->org[2] = (float)((xreal)zoffset + org[2]);
}
