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

/* 024DA0: CL_EntityTrails (eax = doTrail, ecx = ent) - the particle trail of the entity's model flags (a rocket
 * also lights a short dynamic light keyed `key`) */
void CL_EntityTrails(int doTrail, byte *ent, int key)
{
    float oldorigin[3];
    int flags;
    byte *dl;

    if (!doTrail)
        return;
    oldorigin[0] = EV(ent, ENT_PREVORIGIN)[0];
    oldorigin[1] = EV(ent, ENT_PREVORIGIN)[1];
    oldorigin[2] = EV(ent, ENT_PREVORIGIN)[2];
    flags = EF(EF(ent, ENT_MODEL, byte *), MOD_FLAGS, int);
    if (flags & EF_GIB)
        efx_R_RocketTrail(oldorigin, EV(ent, ENT_ORIGIN), 2);
    else if (flags & EF_ZOMGIB)
        efx_R_RocketTrail(oldorigin, EV(ent, ENT_ORIGIN), 4);
    else if (flags & EF_TRACER)
        efx_R_RocketTrail(oldorigin, EV(ent, ENT_ORIGIN), 3);
    else if (flags & EF_TRACER2)
        efx_R_RocketTrail(oldorigin, EV(ent, ENT_ORIGIN), 5);
    else if (flags & EF_ROCKET) {
        efx_R_RocketTrail(oldorigin, EV(ent, ENT_ORIGIN), 0);
        dl = efx_CL_AllocDlight(key);
        EV(dl, 0)[0] = EV(ent, ENT_ORIGIN)[0];
        EV(dl, 0)[1] = EV(ent, ENT_ORIGIN)[1];
        EV(dl, 0)[2] = EV(ent, ENT_ORIGIN)[2];
        EF(dl, 0xC, float) = 200.0f;
        dl[0x12] = 200;
        dl[0x11] = 200;
        dl[0x10] = 200;
        EF(dl, 0x14, float) = (float)(cl_time + 0.01);
    } else if (flags & EF_GRENADE)
        efx_R_RocketTrail(oldorigin, EV(ent, ENT_ORIGIN), 1);
    else if (flags & EF_TRACER3)
        efx_R_RocketTrail(oldorigin, EV(ent, ENT_ORIGIN), 6);
}
