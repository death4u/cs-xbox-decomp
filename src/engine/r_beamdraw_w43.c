/* r_beamdraw_w43.c - drawing one beam (GoldSrc r_beam.c R_BeamDraw), agent w43 */
#define W43_DEFINES_R_DrawBeam
#include "r_w43.h"

/* 0896E0: R_DrawBeam: one beam of the active list (or a beam entity's temporary beam): the noise table (sine or
 * fractal), the end points from the start / end entities (a beam whose end entity has no model dies; one whose start
 * entity lost its model stops following it, unless FBEAM_FOREVER), the segment count from the length, the PVS /
 * frustum test for point beams, the sprite frame, egon sparks along sine-noise beams, the fade, then the shape:
 * segments, torus, disk, cylinder, follow trail or ring (triangle API). */
void R_DrawBeam(BEAM *pbeam, float frametime)
{
    model_t *model;
    cl_entity_t *ent;
    float *pos;
    vec3_t org, dir;
    particle_t *p;
    int i, frame;
    xreal x, amp, s, len, inv;

    if (pbeam->modelIndex < 0) {
        pbeam->die = cl_time;
        return;
    }
    model = CL_GetModelByIndex(pbeam->modelIndex);
    if (!model)
        return;
    W43_TRI->RenderMode((pbeam->flags & FBEAM_SOLID) ? 0 : kRenderTransAdd);
    pbeam->freq = frametime + pbeam->freq;
    rgNoise[0] = 0;
    rgNoise[NOISE_DIVISIONS] = 0;
    if (pbeam->amplitude != 0) {
        if (pbeam->flags & FBEAM_SINENOISE) {
            x = 0;
            for (i = 0; i < NOISE_DIVISIONS; i++) {
                rgNoise[i] = R_sin(x);
                x = x + 0x1.921fb6p-6f;   /* (float)(2 pi / 256) */
            }
        } else
            FracNoise(rgNoise, NOISE_DIVISIONS);
    }
    if (pbeam->flags & (FBEAM_STARTENTITY | FBEAM_ENDENTITY)) {
        if (pbeam->flags & FBEAM_STARTENTITY) {
            ent = R_BeamGetEntity(pbeam->startEntity);
            if (!ent)
                return;
            if (ent->model && (!pbeam->pFollowModel || pbeam->pFollowModel == ent->model)) {
                model_t *follow = pbeam->pFollowModel;
                pos = R_BeamEntityPosition(pbeam->startEntity, ent);
                pbeam->source[0] = pos[0];
                pbeam->source[1] = pos[1];
                pbeam->source[2] = pos[2];
                pbeam->flags |= FBEAM_STARTVISIBLE;
                if (!follow)
                    pbeam->pFollowModel = ent->model;
            } else if (!(pbeam->flags & FBEAM_FOREVER))
                pbeam->flags &= ~FBEAM_STARTENTITY;
        }
        if (pbeam->flags & FBEAM_ENDENTITY) {
            ent = R_BeamGetEntity(pbeam->endEntity);
            if (!ent)
                return;
            if (!ent->model) {
                if (pbeam->flags & FBEAM_FOREVER)
                    return;
                pbeam->flags &= ~FBEAM_ENDENTITY;
                pbeam->die = cl_time;
                return;
            }
            pos = R_BeamEntityPosition(pbeam->endEntity, ent);
            pbeam->target[0] = pos[0];
            pbeam->target[1] = pos[1];
            pbeam->target[2] = pos[2];
            pbeam->flags |= FBEAM_ENDVISIBLE;
        }
        if ((pbeam->flags & FBEAM_STARTENTITY) && !(pbeam->flags & FBEAM_STARTVISIBLE))
            return;
        pbeam->delta[0] = pbeam->target[0] - pbeam->source[0];
        pbeam->delta[1] = pbeam->target[1] - pbeam->source[1];
        pbeam->delta[2] = pbeam->target[2] - pbeam->source[2];
        if (pbeam->amplitude >= 0.5)
            pbeam->segments = Q_ftol(Length(pbeam->delta) * 0.25 + 3.0);
        else
            pbeam->segments = Q_ftol(Length(pbeam->delta) * 0.075 + 3.0);
    }
    if (pbeam->type == TE_BEAMPOINTS && !R_BeamCull(pbeam->source, pbeam->target, 0))
        return;
    frame = Q_ftol((xreal)pbeam->frameRate * cl_time + pbeam->frame) % pbeam->frameCount;
    if (!W43_TRI->SpriteTexture(model, frame))
        return;
    if ((pbeam->flags & FBEAM_SINENOISE) && egon_amplitude.value > 0) {
        /* sparks off the end of the beam, circling around it */
        x = (xreal)pbeam->freq * 10.0f;
        amp = (xreal)egon_amplitude.value * pbeam->amplitude;
        s = R_sin(x) * amp;
        org[0] = vup[0] * s + pbeam->target[0];
        org[1] = vup[1] * s + pbeam->target[1];
        org[2] = vup[2] * s + pbeam->target[2];
        s = R_cos(x) * amp;
        org[0] = vright[0] * s + org[0];
        org[1] = vright[1] * s + org[1];
        org[2] = vright[2] * s + org[2];
        dir[0] = pbeam->source[0] - org[0];
        dir[1] = pbeam->source[1] - org[1];
        dir[2] = pbeam->source[2] - org[2];
        len = Length(dir);
        if (len != 0) {
            inv = 1000.0 / len;
            dir[0] = dir[0] * inv;
            dir[1] = dir[1] * inv;
            dir[2] = inv * dir[2];
        }
        p = R_TracerParticles(org, dir, len * 0.001);
        if (p)
            p->color = 7;
    }
    x = ((xreal)pbeam->die - cl_time) + pbeam->freq;
    pbeam->t = x;
    if (x != 0)
        pbeam->t = 1.0 - pbeam->freq / x;
    if (pbeam->flags & FBEAM_FADEIN)
        W43_TRI->Color4f(pbeam->r, pbeam->g, pbeam->b, (xreal)pbeam->brightness * pbeam->t);
    else if (pbeam->flags & FBEAM_FADEOUT)
        W43_TRI->Color4f(pbeam->r, pbeam->g, pbeam->b, (1.0 - pbeam->t) * pbeam->brightness);
    else
        W43_TRI->Color4f(pbeam->r, pbeam->g, pbeam->b, pbeam->brightness);
    switch (pbeam->type) {
    case TE_BEAMPOINTS:
        W43_TRI->Begin(TRI_QUADS);
        R_DrawSegs(pbeam->source, pbeam->delta, pbeam->width, pbeam->amplitude, pbeam->freq, pbeam->speed,
                   pbeam->segments, pbeam->flags);
        W43_TRI->End();
        break;
    case TE_BEAMTORUS:
        W43_TRI->Begin(TRI_QUAD_STRIP);
        R_DrawTorus(pbeam->source, pbeam->delta, pbeam->width, pbeam->amplitude, pbeam->freq, pbeam->speed,
                    pbeam->segments);
        W43_TRI->End();
        break;
    case TE_BEAMDISK:
        W43_TRI->Begin(TRI_QUAD_STRIP);
        R_DrawDisk(pbeam->source, pbeam->delta, pbeam->freq, pbeam->speed, pbeam->segments);
        W43_TRI->End();
        break;
    case TE_BEAMCYLINDER:
        W43_TRI->Begin(TRI_QUAD_STRIP);
        R_DrawCylinder(pbeam->source, pbeam->delta, pbeam->width, pbeam->freq, pbeam->speed, pbeam->segments);
        W43_TRI->End();
        break;
    case TE_BEAMFOLLOW:
        W43_TRI->Begin(TRI_QUADS);
        R_DrawBeamFollow(pbeam);
        W43_TRI->End();
        break;
    case TE_BEAMRING:
        W43_TRI->Begin(TRI_QUAD_STRIP);
        R_DrawRing(pbeam->source, pbeam->delta, pbeam->width, pbeam->amplitude, pbeam->freq, pbeam->speed,
                   pbeam->segments);
        W43_TRI->End();
        break;
    }
}
