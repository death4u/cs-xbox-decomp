/* r_beam_w42.c - beams (GoldSrc r_beam.c / cl_tent.c beams), agent w42 */
#define W42_DEFINES_R_BeamSetup
#include "r_w42.h"

/* 0870B0: R_BeamSetup (esi = pbeam, eax = modelIndex, ebx = end): the beam from start to end with the sprite's frame
 * count, life, width, amplitude, brightness and speed; segments from its length (finer when amplitude >= 0.5) */
void R_BeamSetup(BEAM *pbeam, int modelIndex, const float *end, const float *start, float life, float width, float amplitude,
                 float brightness, float speed)
{
    model_t *sprite = CL_GetModelByIndex(modelIndex);
    int frames;
    xreal dx, dy, dz, len;

    if (!sprite)
        return;
    pbeam->type = 0;
    pbeam->frame = 0;
    pbeam->frameRate = 0;
    pbeam->modelIndex = modelIndex;
    frames = 1;
    if (sprite->type == mod_sprite) {
        frames = ((int *)sprite->cache.data)[3];   /* msprite_t numframes */
        if (frames < 1)
            frames = 1;
    } else if (sprite->type == mod_studio) {
        frames = R_StudioBodyVariations(sprite);
        if (frames < 1)
            frames = 1;
    }
    pbeam->frameCount = frames;
    VectorCopy(start, pbeam->source);
    VectorCopy(end, pbeam->target);
    pbeam->delta[0] = end[0] - start[0];
    pbeam->delta[1] = end[1] - start[1];
    pbeam->delta[2] = end[2] - start[2];
    pbeam->freq = speed * cl_time;
    pbeam->die = life + cl_time;
    pbeam->width = width;
    pbeam->amplitude = amplitude;
    pbeam->brightness = brightness;
    pbeam->speed = speed;
    dx = pbeam->delta[0];
    dy = pbeam->delta[1];
    dz = pbeam->delta[2];
    len = R_sqrt(dx * dx + dy * dy + dz * dz);
    if (amplitude >= 0.5)
        pbeam->segments = Q_ftol(len * 0.25 + 3.0);
    else
        pbeam->segments = Q_ftol(len * 0.075 + 3.0);
    pbeam->flags = 0;
    pbeam->pFollowModel = 0;
}

/* 087390: R_BeamGetEntity (eax = index): the client entity, or the client dll's user entity for a negative index */
cl_entity_t *R_BeamGetEntity(int index)
{
    if (index >= 0)
        return &cl_entities[index & 0xFFF];
    if (cl_funcs_pGetUserEntity)
        return cl_funcs_pGetUserEntity(-index & 0xFFF);
    return 0;
}

/* 0873D0: R_BeamEntityPosition (eax = index, ecx = ent): the attachment (index >> 12) of the entity, else its origin
 * (the predicted one for the local player) */
float *R_BeamEntityPosition(int index, cl_entity_t *ent)
{
    int attachment;

    if (index < 0)
        index = -index;
    attachment = (index >> 12) & 0xF;
    if (attachment)
        return ent->attachment[attachment - 1];
    if (ent->index == cl_playernum + 1)
        return cl_simorg;
    return ent->origin;
}

/* 087970: R_KillDeadBeams: free the beams that start at deadEntity (their particles die now) except follow beams, which
 * only lose their entity flags; the surviving list comes out in reverse order */
void R_KillDeadBeams(int deadEntity)
{
    BEAM *beam, *next, *newlist = 0;
    particle_t *p;

    for (beam = cl_active_beams; beam; beam = next) {
        next = beam->next;
        if (beam->startEntity == deadEntity) {
            beam->flags &= ~3;
            if (beam->type != 22 /* TE_BEAMFOLLOW */) {
                beam->die = cl_time - 0.1;
                for (p = beam->particles; p; p = p->next)
                    p->die = cl_time - 0.1;
                R_FreeDeadParticles(&beam->particles);
                memset(beam, 0, sizeof(*beam));
                beam->next = cl_free_beams;
                cl_free_beams = beam;
                continue;
            }
        }
        beam->next = newlist;
        newlist = beam;
    }
    cl_active_beams = newlist;
}

/* 087A90: R_BeamKill: the beams attached to deadEntity lose it (and FBEAM_FOREVER) and die now (follow beams keep
 * their time) */
void R_BeamKill(int deadEntity)
{
    BEAM *beam;

    for (beam = cl_active_beams; beam; beam = beam->next) {
        if ((beam->flags & 1) && beam->startEntity == deadEntity) {
            beam->flags &= 0x7FFFFFFE;
            if (beam->type != 22)
                beam->die = cl_time;
        }
        if ((beam->flags & 2) && beam->endEntity == deadEntity) {
            beam->flags &= 0x7FFFFFFD;
            beam->die = cl_time;
        }
    }
}

/* 087CB0: FracNoise: midpoint displacement noise over noise[0..divs] (the beams' wiggle) */
void FracNoise(float *noise, int divs)
{
    int div2;
    xreal rf;

    while (divs >= 2) {
        div2 = divs >> 1;
        rf = RandomFloat(-0.125f, 0.125f) * (xreal)divs;
        noise[div2] = ((xreal)noise[divs] + noise[0]) * 0.5 + rf;
        if (div2 <= 1)
            return;
        FracNoise(&noise[div2], div2);
        divs = div2;
    }
}
