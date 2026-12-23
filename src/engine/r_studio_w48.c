/* r_studio_w48.c - the engine's client studio renderer (GoldSrc r_studio.c), continued: transform, frame estimate,
 * bone set-up, drawing (agent w48) */
#include "r_w48.h"

/* 08C590: R_StudioSetUpTransform: rotationmatrix from the entity's angles (pitch negated) and origin; MOVETYPE_STEP
 * monsters are interpolated between their latched and current position and angles (r_dointerp), others with a
 * movetype take ent->angles instead of curstate.angles. */
void R_StudioSetUpTransform(void)
{
    cl_entity_t *ent = r_currententity;
    vec3_t modelpos, angles;
    xreal pitch, f, d;

    modelpos[0] = ent->origin[0];
    modelpos[1] = ent->origin[1];
    modelpos[2] = ent->origin[2];
    pitch = ent->curstate.angles[0];
    angles[1] = ent->curstate.angles[1];
    angles[2] = ent->curstate.angles[2];
    if (ent->curstate.movetype == MOVETYPE_STEP) {
        f = 0;
        if ((xreal)ent->curstate.animtime + 1.0f > cl_time && ent->curstate.animtime != ent->latched.prevanimtime)
            f = (cl_time - ent->curstate.animtime) / ((xreal)ent->curstate.animtime - ent->latched.prevanimtime);
        if (r_dointerp)
            f = f - 1.0;
        else
            f = 0;
        modelpos[0] = ((xreal)ent->origin[0] - ent->latched.prevorigin[0]) * f + modelpos[0];
        modelpos[1] = ((xreal)ent->origin[1] - ent->latched.prevorigin[1]) * f + modelpos[1];
        modelpos[2] = ((xreal)ent->origin[2] - ent->latched.prevorigin[2]) * f + modelpos[2];
        d = (xreal)ent->angles[0] - ent->latched.prevangles[0];
        if (d > 180)
            d -= 360;
        else if (d < -180)
            d += 360;
        pitch = d * f + pitch;
        d = (xreal)ent->angles[1] - ent->latched.prevangles[1];
        if (d > 180)
            d -= 360;
        else if (d < -180)
            d += 360;
        angles[1] = d * f + angles[1];
        d = (xreal)ent->angles[2] - ent->latched.prevangles[2];
        if (d > 180)
            d -= 360;
        else if (d < -180)
            d += 360;
        angles[2] = d * f + angles[2];
    } else if (ent->curstate.movetype) {
        angles[1] = ent->angles[1];
        angles[2] = ent->angles[2];
        pitch = ent->angles[0];
    }
    angles[0] = -pitch;
    AngleMatrix(angles, rotationmatrix);
    rotationmatrix[0][3] = modelpos[0];
    rotationmatrix[1][3] = modelpos[1];
    rotationmatrix[2][3] = modelpos[2];
}

/* 08C7A0: R_StudioEstimateInterpolant: how far between the last two animation updates (r_dointerp): 1 + 10 x the time
 * since the last, at most 2 */
xreal R_StudioEstimateInterpolant(void)
{
    cl_entity_t *ent = r_currententity;
    xreal dadt;

    if (r_dointerp && ent->curstate.animtime >= ent->latched.prevanimtime + 0.01) {
        dadt = (cl_time - ent->curstate.animtime) * 10.0;
        if (dadt > 2.0)
            return 2.0f;
        return dadt;
    }
    return 1.0f;
}

/* 08C800: R_StudioCalcRotations (eax = panim): every bone's rotation and position at frame f of the sequence (with the
 * controllers interpolated); the motion bone's movement removed */
void R_StudioCalcRotations(float (*pos)[3], float (*q)[4], mstudioseqdesc_t *pseqdesc, mstudioanim_t *panim, float f)
{
    mstudiobone_t *pbone;
    float adj[MAXSTUDIOCONTROLLERS], s, dadt;
    int i, frame;
    xreal move;

    if (f > pseqdesc->numframes - 1)
        f = 0;
    else if (f < -0.01)
        f = -0.01f;
    frame = Q_ftol(f);
    pbone = (mstudiobone_t *)((byte *)pstudiohdr + pstudiohdr->boneindex);
    s = f - (xreal)frame;
    dadt = R_StudioEstimateInterpolant();
    R_StudioCalcBoneAdj(dadt, adj, r_currententity->curstate.controller, r_currententity->latched.prevcontroller,
                        r_currententity->mouth.mouthopen);
    for (i = 0; i < pstudiohdr->numbones; i++, pbone++, panim++) {
        R_StudioCalcBoneQuaterion(frame, s, pbone, panim, adj, q[i]);
        R_StudioCalcBonePosition(frame, s, pbone, panim, adj, pos[i]);
    }
    if (pseqdesc->motiontype & STUDIO_X)
        pos[pseqdesc->motionbone][0] = 0;
    if (pseqdesc->motiontype & STUDIO_Y)
        pos[pseqdesc->motionbone][1] = 0;
    if (pseqdesc->motiontype & STUDIO_Z)
        pos[pseqdesc->motionbone][2] = 0;
    move = (1.0 - (f - (xreal)frame)) / pseqdesc->numframes * r_currententity->curstate.framerate * 0.0;
    if (pseqdesc->motiontype & STUDIO_LX)
        pos[pseqdesc->motionbone][0] = move * pseqdesc->linearmovement[0] + pos[pseqdesc->motionbone][0];
    if (pseqdesc->motiontype & STUDIO_LY)
        pos[pseqdesc->motionbone][1] = move * pseqdesc->linearmovement[1] + pos[pseqdesc->motionbone][1];
    if (pseqdesc->motiontype & STUDIO_LZ)
        pos[pseqdesc->motionbone][2] = move * pseqdesc->linearmovement[2] + pos[pseqdesc->motionbone][2];
}

/* 08C9F0: R_StudioEstimateFrame (ecx = pseqdesc): the frame now, from curstate.frame advanced by the time since the
 * last animation update; wrapped for looping sequences, else clamped to the last frame */
xreal R_StudioEstimateFrame(mstudioseqdesc_t *pseqdesc)
{
    cl_entity_t *ent = r_currententity;
    int numframes;
    xreal dfdt, f;
    double last;

    if (r_dointerp && !(ent->curstate.animtime > cl_time))
        dfdt = (cl_time - ent->curstate.animtime) * ent->curstate.framerate * pseqdesc->fps;
    else
        dfdt = 0.0;
    numframes = pseqdesc->numframes;
    if (numframes <= 1)
        f = 0.0;
    else
        f = (xreal)(numframes - 1) * ent->curstate.frame * (1 / 256.0);
    f = dfdt + f;
    if (pseqdesc->flags & STUDIO_LOOPING) {
        if (numframes > 1)
            f = f - (xreal)(Q_ftol(f / (numframes - 1)) * (numframes - 1));
        if (f < 0.0)
            f = f + (numframes - 1);
        return f;
    }
    last = numframes - 1.001;
    if (f >= last)
        f = last;
    if (f < 0.0)
        f = 0.0;
    return f;
}

/* 08CAF0: CL_StudioEstimateFrame (eax = ent): R_StudioEstimateFrame of the entity's current sequence (0 for anything
 * but a loaded studio model); R_ResetLatched keeps it as latched.prevframe */
xreal CL_StudioEstimateFrame(cl_entity_t *ent)
{
    cl_entity_t *saved = r_currententity;
    studiohdr_full_t *hdr;
    xreal f;

    if (!ent->model || ent->model->type != mod_studio || !(hdr = Mod_Extradata(ent->model)))
        return 0.0f;
    r_currententity = ent;
    f = R_StudioEstimateFrame((mstudioseqdesc_t *)((byte *)hdr + hdr->seqindex) + ent->curstate.sequence);
    r_currententity = saved;
    return f;
}
