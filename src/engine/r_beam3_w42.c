/* r_beam3_w42.c - the efx beam entry points (callers of R_BeamLightning), agent w42 */
#include "r_w42.h"

#define FBEAM_STARTENTITY 0x1
#define FBEAM_ENDENTITY 0x2
#define FBEAM_FOREVER 0x80000000
#define TE_BEAMPOINTS 0
#define TE_BEAMFOLLOW 22
#define TE_BEAMRING 24

/* 087670: R_BeamPoints: a beam between two points (skipped when it cannot be seen; life 0 = forever) */
BEAM *R_BeamPoints(const float *start, const float *end, int modelIndex, float life, float width, float amplitude,
                   float brightness, float speed, int startFrame, float framerate, float r, float g, float b)
{
    BEAM *beam;

    if (life != 0.0f && !R_BeamCull(start, end, 1))
        return 0;
    beam = R_BeamLightning(start, end, modelIndex, life, width, amplitude, brightness, speed);
    if (!beam)
        return 0;
    if (life == 0.0f)
        beam->flags |= FBEAM_FOREVER;
    beam->frameRate = framerate;
    beam->frame = startFrame;
    beam->r = r;
    beam->g = g;
    beam->b = b;
    return beam;
}

/* 087720: R_BeamCirclePoints: a beam of the given type between two points */
BEAM *R_BeamCirclePoints(int type, const float *start, const float *end, int modelIndex, float life, float width,
                         float amplitude, float brightness, float speed, int startFrame, float framerate, float r, float g,
                         float b)
{
    BEAM *beam = R_BeamLightning(start, end, modelIndex, life, width, amplitude, brightness, speed);

    if (!beam)
        return 0;
    beam->type = type;
    if (life == 0.0f)
        beam->flags |= FBEAM_FOREVER;
    beam->frameRate = framerate;
    beam->frame = startFrame;
    beam->r = r;
    beam->g = g;
    beam->b = b;
    return beam;
}

/* 0877A0: R_BeamFollow: a trail behind an entity (the life is passed as the amplitude too) */
BEAM *R_BeamFollow(int startEnt, int modelIndex, float life, float width, float r, float g, float b, float brightness)
{
    BEAM *beam = R_BeamLightning(vec3_origin, vec3_origin, modelIndex, life, width, life, brightness, 1.0f);

    if (!beam)
        return 0;
    beam->startEntity = startEnt;
    beam->r = r;
    beam->type = TE_BEAMFOLLOW;
    beam->flags = FBEAM_STARTENTITY;
    beam->frame = 0;
    beam->frameRate = 1.0f;
    beam->g = g;
    beam->b = b;
    return beam;
}

/* 087410: R_BeamEnts: a beam between two entities (both need models unless it lives forever) */
BEAM *R_BeamEnts(int startEnt, int endEnt, int modelIndex, float life, float width, float amplitude, float brightness,
                 float speed, int startFrame, float framerate, float r, float g, float b)
{
    cl_entity_t *e1 = R_BeamGetEntity(startEnt), *e2 = R_BeamGetEntity(endEnt);
    BEAM *beam;

    if (!e1 || !e2)
        return 0;
    if (life != 0.0f && (!e1->model || !e2->model))
        return 0;
    beam = R_BeamLightning(vec3_origin, vec3_origin, modelIndex, life, width, amplitude, brightness, speed);
    if (!beam)
        return 0;
    beam->type = TE_BEAMPOINTS;
    beam->flags = FBEAM_STARTENTITY | FBEAM_ENDENTITY;
    if (life == 0.0f)
        beam->flags = FBEAM_FOREVER | FBEAM_STARTENTITY | FBEAM_ENDENTITY;
    beam->endEntity = endEnt;
    beam->frameRate = framerate;
    beam->frame = startFrame;
    beam->r = r;
    beam->startEntity = startEnt;
    beam->g = g;
    beam->b = b;
    return beam;
}

/* 087570: R_BeamEntPoint: a beam from an entity to a point */
BEAM *R_BeamEntPoint(int startEnt, const float *end, int modelIndex, float life, float width, float amplitude,
                     float brightness, float speed, int startFrame, float framerate, float r, float g, float b)
{
    cl_entity_t *e1 = R_BeamGetEntity(startEnt);
    BEAM *beam;

    if (!e1)
        return 0;
    if (life != 0.0f && !e1->model)
        return 0;
    beam = R_BeamLightning(vec3_origin, end, modelIndex, life, width, amplitude, brightness, speed);
    if (!beam)
        return 0;
    beam->type = TE_BEAMPOINTS;
    beam->flags = FBEAM_STARTENTITY;
    if (life == 0.0f)
        beam->flags = FBEAM_FOREVER | FBEAM_STARTENTITY;
    beam->frameRate = framerate;
    beam->frame = startFrame;
    beam->r = r;
    beam->startEntity = startEnt;
    beam->g = g;
    beam->endEntity = 0;
    beam->b = b;
    return beam;
}

/* 087810: R_BeamRing: a ring between two entities */
BEAM *R_BeamRing(int startEnt, int endEnt, int modelIndex, float life, float width, float amplitude, float brightness,
                 float speed, int startFrame, float framerate, float r, float g, float b)
{
    cl_entity_t *e1 = R_BeamGetEntity(startEnt), *e2 = R_BeamGetEntity(endEnt);
    BEAM *beam;

    if (!e1 || !e2)
        return 0;
    if (life != 0.0f && (!e1->model || !e2->model))
        return 0;
    beam = R_BeamLightning(vec3_origin, vec3_origin, modelIndex, life, width, amplitude, brightness, speed);
    if (!beam)
        return 0;
    beam->type = TE_BEAMRING;
    beam->flags = FBEAM_STARTENTITY | FBEAM_ENDENTITY;
    if (life == 0.0f)
        beam->flags = FBEAM_FOREVER | FBEAM_STARTENTITY | FBEAM_ENDENTITY;
    beam->endEntity = endEnt;
    beam->frameRate = framerate;
    beam->frame = startFrame;
    beam->r = r;
    beam->startEntity = startEnt;
    beam->g = g;
    beam->b = b;
    return beam;
}
