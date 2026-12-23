/* r_studio_w48.c - the engine's client studio renderer (GoldSrc r_studio.c), continued: transform, frame estimate,
 * bone set-up, drawing (agent w48) */
#define W48_DEFINES_R_StudioSetUpTransform
#define W48_DEFINES_R_StudioMergeBones
#define W48_DEFINES_R_StudioSetupBonesClient
#define W48_DEFINES_R_StudioSaveBones
#define W48_DEFINES_R_StudioSetupLighting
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

/* 08CB50: R_StudioSetupBonesClient (GoldSrc's client-side R_StudioSetupBones; the name R_StudioSetupBones is w16's
 * server default 08AFE0): the bones of the current entity at its estimated frame, the blends of the sequence mixed
 * by curstate.blending (interpolated with the latched blending), mixed over 0.2 s from the previous sequence, the
 * legs from the player's gait sequence (bones before "Bip01 Spine"); then every bone's transform (rotationmatrix for
 * the roots, with the render fx distortions) into bonetransform and lighttransform. */
void R_StudioSetupBonesClient(void)
{
    cl_entity_t *ent = r_currententity;
    mstudioseqdesc_t *pseqdesc;
    mstudioanim_t *panim;
    mstudiobone_t *pbones;
    float f, dadtf, s;
    double oneminus;
    xreal dadt;
    matrix3x4_t bonematrix;
    int i;

    if (ent->curstate.sequence >= pstudiohdr->numseq)
        ent->curstate.sequence = 0;
    pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + ent->curstate.sequence;
    f = R_StudioEstimateFrame(pseqdesc);
    panim = R_GetAnim(r_model, pseqdesc);
    R_StudioCalcRotations(sb_pos, sb_q, pseqdesc, panim, f);
    ent = r_currententity;
    if (pseqdesc->numblends > 1) {
        panim += pstudiohdr->numbones;
        R_StudioCalcRotations(sb_pos2, sb_q2, pseqdesc, panim, f);
        dadt = R_StudioEstimateInterpolant();
        dadtf = dadt;
        oneminus = 1.0 - dadt;
        s = ((xreal)ent->curstate.blending[0] * dadtf + (xreal)ent->latched.prevblending[0] * oneminus) * (double)(1.0 / 255.0);
        R_StudioSlerpBones(sb_q, sb_pos, sb_q2, sb_pos2, s);
        if (pseqdesc->numblends == 4) {
            panim += pstudiohdr->numbones;
            R_StudioCalcRotations(sb_pos3, sb_q3, pseqdesc, panim, f);
            R_StudioCalcRotations(sb_pos4, sb_q4, pseqdesc, panim + pstudiohdr->numbones, f);
            s = ((xreal)ent->curstate.blending[0] * dadtf + (xreal)ent->latched.prevblending[0] * oneminus) * (double)(1.0 / 255.0);
            R_StudioSlerpBones(sb_q3, sb_pos3, sb_q4, sb_pos4, s);
            s = ((xreal)ent->curstate.blending[1] * dadtf + (xreal)ent->latched.prevblending[1] * oneminus) * (double)(1.0 / 255.0);
            R_StudioSlerpBones(sb_q, sb_pos, sb_q3, sb_pos3, s);
        }
    }
    if (r_dointerp && ent->latched.sequencetime != 0.0f && ent->latched.sequencetime + 0.2 > cl_time
        && ent->latched.prevsequence < pstudiohdr->numseq) {
        pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + ent->latched.prevsequence;
        panim = R_GetAnim(r_model, pseqdesc);
        ent = r_currententity;
        R_StudioCalcRotations(sb_pos1b, sb_q1b, pseqdesc, panim, ent->latched.prevframe);
        if (pseqdesc->numblends > 1) {
            panim += pstudiohdr->numbones;
            R_StudioCalcRotations(sb_pos2, sb_q2, pseqdesc, panim, ent->latched.prevframe);
            s = (xreal)ent->latched.prevseqblending[0] * (double)(1.0 / 255.0);
            R_StudioSlerpBones(sb_q1b, sb_pos1b, sb_q2, sb_pos2, s);
            if (pseqdesc->numblends == 4) {
                panim += pstudiohdr->numbones;
                R_StudioCalcRotations(sb_pos3, sb_q3, pseqdesc, panim, ent->latched.prevframe);
                R_StudioCalcRotations(sb_pos4, sb_q4, pseqdesc, panim + pstudiohdr->numbones, ent->latched.prevframe);
                s = (xreal)ent->latched.prevseqblending[0] * (double)(1.0 / 255.0);
                R_StudioSlerpBones(sb_q3, sb_pos3, sb_q4, sb_pos4, s);
                s = (xreal)ent->latched.prevseqblending[1] * (double)(1.0 / 255.0);
                R_StudioSlerpBones(sb_q1b, sb_pos1b, sb_q3, sb_pos3, s);
            }
        }
        s = 1.0 - (cl_time - ent->latched.sequencetime) * 5.0;
        R_StudioSlerpBones(sb_q, sb_pos, sb_q1b, sb_pos1b, s);
    } else {
        ent->latched.prevframe = f;
    }
    pbones = (mstudiobone_t *)((byte *)pstudiohdr + pstudiohdr->boneindex);
    if (r_playerinfo && r_playerinfo->gaitsequence) {
        if (r_playerinfo->gaitsequence >= pstudiohdr->numseq)
            r_playerinfo->gaitsequence = 0;
        pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + r_playerinfo->gaitsequence;
        panim = R_GetAnim(r_model, pseqdesc);
        R_StudioCalcRotations(sb_pos2, sb_q2, pseqdesc, panim, r_playerinfo->gaitframe);
        for (i = 0; i < pstudiohdr->numbones; i++) {
            if (!strcmp(pbones[i].name, "Bip01 Spine"))
                break;
            Q_memcpy(sb_pos[i], sb_pos2[i], sizeof(sb_pos[i]));
            Q_memcpy(sb_q[i], sb_q2[i], sizeof(sb_q[i]));
        }
    }
    for (i = 0; i < pstudiohdr->numbones; i++) {
        QuaternionMatrix(sb_q[i], bonematrix);
        bonematrix[0][3] = sb_pos[i][0];
        bonematrix[1][3] = sb_pos[i][1];
        bonematrix[2][3] = sb_pos[i][2];
        if (pbones[i].parent == -1) {
            R_ConcatTransforms(rotationmatrix, bonematrix, bonetransform[i]);
            R_ConcatTransforms(rotationmatrix, bonematrix, lighttransform[i]);
            R_StudioFxTransform((byte *)r_currententity, bonetransform[i]);
        } else {
            R_ConcatTransforms(bonetransform[pbones[i].parent], bonematrix, bonetransform[i]);
            R_ConcatTransforms(lighttransform[pbones[i].parent], bonematrix, lighttransform[i]);
        }
    }
}

/* 08D1A0: R_StudioSaveBones: the names and transforms of the current model's bones, for the models that follow it */
void R_StudioSaveBones(void)
{
    mstudiobone_t *pbones = (mstudiobone_t *)((byte *)pstudiohdr + pstudiohdr->boneindex);
    const char *src;
    char *dst;
    int i, count;

    nCachedBones = pstudiohdr->numbones;
    for (i = 0; i < pstudiohdr->numbones; i++) {
        src = pbones[i].name;                            /* Q_strncpy(.., 31) inlined */
        dst = nCachedBoneNames[i];
        count = 31;
        while (*src && count--)
            *dst++ = *src++;
        if (count > 0)
            *dst = 0;
        nCachedBoneNames[i][31] = 0;
        memcpy(rgCachedBoneTransform[i], bonetransform[i], sizeof(matrix3x4_t));
        memcpy(rgCachedLightTransform[i], lighttransform[i], sizeof(matrix3x4_t));
    }
}

/* Q_strcasecmp (Q_strncasecmp with n 99999) inlined in R_StudioMergeBones: 0 when equal */
static int w48_strcasecmp(const char *s1, const char *s2)
{
    int c1, c2, n = 99999;

    do {
        c1 = *s1++;
        c2 = *s2++;
        if (!n--)
            return 0;
        if (c1 != c2) {
            if (c1 >= 'a' && c1 <= 'z')
                c1 -= 'a' - 'A';
            if (c2 >= 'a' && c2 <= 'z')
                c2 -= 'a' - 'A';
            if (c1 != c2)
                return -1;
        }
    } while (c1);
    return 0;
}

/* 08D310: R_StudioMergeBones: R_StudioSetupBones for a model that follows another (weapons on players): the bones
 * named like one of the saved bones take the saved transforms, the others are computed */
void R_StudioMergeBones(model_t *psubmodel)
{
    cl_entity_t *ent = r_currententity;
    mstudioseqdesc_t *pseqdesc;
    mstudioanim_t *panim;
    mstudiobone_t *pbones;
    matrix3x4_t bonematrix;
    float f;
    int i, j;

    if (ent->curstate.sequence >= pstudiohdr->numseq)
        ent->curstate.sequence = 0;
    pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + ent->curstate.sequence;
    f = R_StudioEstimateFrame(pseqdesc);
    panim = R_GetAnim(psubmodel, pseqdesc);
    R_StudioCalcRotations(mb_pos, mb_q, pseqdesc, panim, f);
    pbones = (mstudiobone_t *)((byte *)pstudiohdr + pstudiohdr->boneindex);
    for (i = 0; i < pstudiohdr->numbones; i++) {
        for (j = 0; j < nCachedBones; j++) {
            if (!w48_strcasecmp(pbones[i].name, nCachedBoneNames[j])) {
                memcpy(bonetransform[i], rgCachedBoneTransform[j], sizeof(matrix3x4_t));
                memcpy(lighttransform[i], rgCachedLightTransform[j], sizeof(matrix3x4_t));
                break;
            }
        }
        if (j < nCachedBones)
            continue;
        QuaternionMatrix(mb_q[i], bonematrix);
        bonematrix[0][3] = mb_pos[i][0];
        bonematrix[1][3] = mb_pos[i][1];
        bonematrix[2][3] = mb_pos[i][2];
        if (pbones[i].parent == -1) {
            R_ConcatTransforms(rotationmatrix, bonematrix, bonetransform[i]);
            R_ConcatTransforms(rotationmatrix, bonematrix, lighttransform[i]);
            R_StudioFxTransform((byte *)r_currententity, bonetransform[i]);
        } else {
            R_ConcatTransforms(bonetransform[pbones[i].parent], bonematrix, bonetransform[i]);
            R_ConcatTransforms(lighttransform[pbones[i].parent], bonematrix, lighttransform[i]);
        }
    }
}

/* R_StudioLighting inlined in R_StudioDrawHulls / R_StudioDrawAbsBBox: the brightness 0..1 of a face with this normal
 * (in the bone's space) through the light gamma table; v_lambert1 < 1 lights only the side facing the light */
static xreal w48_StudioLighting(int bone, const float *normal)
{
    xreal illum = r_ambientlight, lightcos, r;
    int i;

    if (bone == -1)
        lightcos = (xreal)r_plightvec[2] * normal[2] + (xreal)r_plightvec[1] * normal[1] + (xreal)r_plightvec[0] * normal[0];
    else
        lightcos = (xreal)normal[2] * r_blightvec[bone][2] + (xreal)normal[1] * r_blightvec[bone][1]
                 + (xreal)normal[0] * r_blightvec[bone][0];
    if (lightcos > 1.0f)
        lightcos = 1.0f;
    r = v_lambert1;
    if (r < 1.0) {
        lightcos = (r - lightcos) / (r + 1.0f);
        if (lightcos > 0.0f)
            illum = r_shadelight * lightcos + illum;
    } else {
        illum = illum + r_shadelight;
        lightcos = (lightcos + (r - 1.0f)) / r;
        if (lightcos > 0.0f)
            illum = illum - r_shadelight * lightcos;
    }
    if (illum <= 0.0f)
        illum = 0.0f;
    else if (illum > 255.0f)
        illum = 255.0f;
    i = w48_rint(illum * 4.0f);
    return (xreal)(unsigned int)(lightgammatable[i] >> 2) * (float)(1.0f / 255);
}

/* the eight corners of a hit box through its bone's light transform (as R_StudioDrawHulls) */
static void w48_HitboxCorners(const mstudiobbox_t *pbbox, vec3_t *p)
{
    float x, y, z, (*m)[4] = lighttransform[pbbox->bone];
    int j;

    for (j = 0; j < 8; j++) {
        x = (j & 1) ? pbbox->bbmin[0] : pbbox->bbmax[0];
        y = (j & 2) ? pbbox->bbmin[1] : pbbox->bbmax[1];
        z = (j & 4) ? pbbox->bbmin[2] : pbbox->bbmax[2];
        p[j][0] = (xreal)z * m[0][2] + (xreal)y * m[0][1] + (xreal)x * m[0][0] + m[0][3];
        p[j][1] = (xreal)z * m[1][2] + (xreal)y * m[1][1] + (xreal)x * m[1][0] + m[1][3];
        p[j][2] = (xreal)z * m[2][2] + (xreal)y * m[2][1] + (xreal)x * m[2][0] + m[2][3];
    }
}

/* 08D600: R_StudioDrawHulls (r_drawentities 3): every hit box as six lit quads in its group's colour */
void R_StudioDrawHulls(void)
{
    mstudiobbox_t *pbbox = (mstudiobbox_t *)((byte *)pstudiohdr + pstudiohdr->hitboxindex);
    vec3_t p[8], tmp;
    int i, j, g;

    W43_TRI->SpriteTexture(cl_sprite_white, 0);
    for (i = 0; i < pstudiohdr->numhitboxes; i++, pbbox++) {
        w48_HitboxCorners(pbbox, p);
        W43_TRI->Begin(TRI_QUADS);
        g = pbbox->group % 8;
        W43_TRI->Color4f(hullcolor[g][0], hullcolor[g][1], hullcolor[g][2], 1.0f);
        W43_TRI->TexCoord2f(0, 0);
        for (j = 0; j < 6; j++) {
            tmp[0] = tmp[1] = tmp[2] = 0;
            tmp[j % 3] = j < 3 ? 1.0 : -1.0;
            W43_TRI->Brightness(w48_StudioLighting(pbbox->bone, tmp));
            W43_TRI->Vertex3fv(p[boxpnt[j][0]]);
            W43_TRI->Vertex3fv(p[boxpnt[j][1]]);
            W43_TRI->Vertex3fv(p[boxpnt[j][2]]);
            W43_TRI->Vertex3fv(p[boxpnt[j][3]]);
        }
        W43_TRI->End();
    }
}

/* 08D920: R_StudioCalcHitboxBounds (Xbox): the world box around the corners of all hit boxes into the entity's extra
 * fields (0x730 mins, 0x73C maxs, 0x748 valid = 1; all 0 without hit boxes) - R_StudioDrawHulls with the drawing
 * replaced by a min / max over the face corners */
void R_StudioCalcHitboxBounds(void)
{
    mstudiobbox_t *pbbox = (mstudiobbox_t *)((byte *)pstudiohdr + pstudiohdr->hitboxindex);
    vec3_t p[8], mins, maxs;
    float *v;
    int i, j, k, first = 1;
    cl_entity_t *ent;

    mins[0] = mins[1] = mins[2] = 0;
    maxs[0] = maxs[1] = maxs[2] = 0;
    for (i = 0; i < pstudiohdr->numhitboxes; i++, pbbox++) {
        w48_HitboxCorners(pbbox, p);
        for (j = 0; j < 6; j++)
            for (k = 0; k < 4; k++) {
                v = p[boxpnt[j][k]];
                if (first) {
                    mins[0] = maxs[0] = v[0];
                    mins[1] = maxs[1] = v[1];
                    mins[2] = maxs[2] = v[2];
                    first = 0;
                }
                if (v[0] < mins[0])
                    mins[0] = v[0];
                else if (v[0] > maxs[0])
                    maxs[0] = v[0];
                if (v[1] < mins[1])
                    mins[1] = v[1];
                else if (v[1] > maxs[1])
                    maxs[1] = v[1];
                if (v[2] < mins[2])
                    mins[2] = v[2];
                else if (v[2] > maxs[2])
                    maxs[2] = v[2];
            }
    }
    ent = r_currententity;
    ENT_HITBOX_MINS(ent)[0] = mins[0];
    ENT_HITBOX_MINS(ent)[1] = mins[1];
    ENT_HITBOX_MINS(ent)[2] = mins[2];
    ENT_HITBOX_MAXS(ent)[0] = maxs[0];
    ENT_HITBOX_MAXS(ent)[1] = maxs[1];
    ENT_HITBOX_MAXS(ent)[2] = maxs[2];
    ENT_HITBOX_VALID(ent) = 1;
}

/* 08DDD0: R_StudioDrawAbsBBox (r_drawentities 4): the current sequence's box around the origin, additive, light blue */
void R_StudioDrawAbsBBox(void)
{
    mstudioseqdesc_t *pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex)
                               + r_currententity->curstate.sequence;
    vec3_t p[8], tmp;
    int j;

    W43_TRI->RenderMode(kRenderTransAdd);
    W43_TRI->SpriteTexture(cl_sprite_white, 0);
    for (j = 0; j < 8; j++) {
        p[j][0] = (xreal)((j & 1) ? pseqdesc->bbmin[0] : pseqdesc->bbmax[0]) + r_currententity->origin[0];
        p[j][1] = (xreal)((j & 2) ? pseqdesc->bbmin[1] : pseqdesc->bbmax[1]) + r_currententity->origin[1];
        p[j][2] = (xreal)((j & 4) ? pseqdesc->bbmin[2] : pseqdesc->bbmax[2]) + r_currententity->origin[2];
    }
    W43_TRI->Begin(TRI_QUADS);
    W43_TRI->Color4f(0.5f, 0.5f, 1.0f, 1.0f);
    for (j = 0; j < 6; j++) {
        tmp[0] = tmp[1] = tmp[2] = 0;
        tmp[j % 3] = j < 3 ? 1.0 : -1.0;
        W43_TRI->Brightness(w48_StudioLighting(-1, tmp));
        W43_TRI->Vertex3fv(p[boxpnt[j][0]]);
        W43_TRI->Vertex3fv(p[boxpnt[j][1]]);
        W43_TRI->Vertex3fv(p[boxpnt[j][2]]);
        W43_TRI->Vertex3fv(p[boxpnt[j][3]]);
    }
    W43_TRI->End();
    W43_TRI->RenderMode(kRenderNormal);
}

/* 08E060: R_StudioDrawBones (agent w52; r_drawentities 2): each bone with a parent as a lit box from the parent's
 * position to the bone's (light transforms), 2 units thick on two axes perpendicular to the bone */
void R_StudioDrawBones(void)
{
    mstudiobone_t *pbones = (mstudiobone_t *)((byte *)pstudiohdr + pstudiohdr->boneindex);
    vec3_t p[8], d, c, e, a, n;
    xreal c0, e0, e1, e2, len;
    float *b, *pp;
    int i, j, k, parent;

    W43_TRI->SpriteTexture(cl_sprite_white, 0);
    for (i = 0; i < pstudiohdr->numbones; i++) {
        parent = pbones[i].parent;
        if (parent == -1)
            continue;
        b = &lighttransform[i][0][3];
        pp = &lighttransform[parent][0][3];
        d[0] = b[0] - pp[0];
        d[1] = b[4] - pp[4];
        d[2] = b[8] - pp[8];
        a[0] = a[1] = a[2] = 1.0f;          /* the axis least along the bone is zeroed */
        if (d[0] > d[1]) {
            if (d[0] > d[2])
                a[0] = 0;
            else
                a[2] = 0;
        } else if (d[1] > d[2])
            a[1] = 0;
        else
            a[2] = 0;
        c0 = (xreal)d[1] * a[2] - (xreal)d[2] * a[1];       /* CrossProduct(d, a) */
        c[1] = (xreal)d[2] * a[0] - (xreal)d[0] * a[2];
        e2 = (xreal)d[0] * a[1] - (xreal)d[1] * a[0];
        c[2] = e2;
        len = R_sqrt(e2 * c[2] + (xreal)c[1] * c[1] + c0 * c0);
        if (len != 0.0f) {
            len = 1.0f / len;
            c0 = c0 * len;
            c[1] = c[1] * len;
            c[2] = len * c[2];
        }
        e0 = (xreal)c[2] * d[1] - (xreal)c[1] * d[2];         /* CrossProduct(c, d) */
        e1 = c0 * d[2] - (xreal)c[2] * d[0];
        e2 = (xreal)c[1] * d[0] - c0 * d[1];
        e[2] = e2;
        len = R_sqrt(e2 * e[2] + e1 * e1 + e0 * e0);
        if (len != 0.0f) {
            len = 1.0f / len;
            e0 = e0 * len;
            e1 = e1 * len;
            e[2] = len * e[2];
        }
        c[0] = c0 + c0;
        c[1] = c[1] + c[1];
        c[2] = c[2] + c[2];
        e[0] = e0 + e0;
        e[1] = e1 + e1;
        e[2] = e[2] + e[2];
        for (j = 0; j < 8; j++) {
            p[j][0] = pp[0];
            p[j][1] = pp[4];
            p[j][2] = pp[8];
            if (j & 1) {
                p[j][0] = pp[0] - c[0];
                p[j][1] = pp[4] - c[1];
                p[j][2] = pp[8] - c[2];
            } else {
                p[j][0] = pp[0] + c[0];
                p[j][1] = pp[4] + c[1];
                p[j][2] = pp[8] + c[2];
            }
            if (j & 2) {
                p[j][0] = p[j][0] - e[0];
                p[j][1] = p[j][1] - e[1];
                p[j][2] = p[j][2] - e[2];
            } else {
                p[j][0] = e[0] + p[j][0];
                p[j][1] = e[1] + p[j][1];
                p[j][2] = e[2] + p[j][2];
            }
            if (!(j & 4)) {
                p[j][0] = d[0] + p[j][0];
                p[j][1] = d[1] + p[j][1];
                p[j][2] = d[2] + p[j][2];
            }
        }
        len = R_sqrt((xreal)d[2] * d[2] + (xreal)d[1] * d[1] + (xreal)d[0] * d[0]);   /* VectorNormalize x3 */
        if (len != 0.0f) {
            len = 1.0f / len;
            d[0] = d[0] * len;
            d[1] = d[1] * len;
            d[2] = len * d[2];
        }
        len = R_sqrt((xreal)c[2] * c[2] + (xreal)c[1] * c[1] + (xreal)c[0] * c[0]);
        if (len != 0.0f) {
            len = 1.0f / len;
            c[0] = c[0] * len;
            c[1] = c[1] * len;
            c[2] = len * c[2];
        }
        len = R_sqrt((xreal)e[2] * e[2] + (xreal)e[1] * e[1] + (xreal)e[0] * e[0]);
        if (len != 0.0f) {
            len = 1.0f / len;
            e[0] = e[0] * len;
            e[1] = e[1] * len;
            e[2] = len * e[2];
        }
        W43_TRI->Begin(TRI_QUADS);
        W43_TRI->Color4f(1.0f, 1.0f, 1.0f, 1.0f);
        W43_TRI->TexCoord2f(0, 0);
        for (j = 0; j < 6; j++) {
            switch (j) {
            case 0: n[0] = c[0]; n[1] = c[1]; n[2] = c[2]; break;
            case 1: n[0] = e[0]; n[1] = e[1]; n[2] = e[2]; break;
            case 2: n[0] = d[0]; n[1] = d[1]; n[2] = d[2]; break;
            case 3: n[0] = c[0] * -1.0f; n[1] = c[1] * -1.0f; n[2] = c[2] * -1.0f; break;
            case 4: n[0] = e[0] * -1.0f; n[1] = e[1] * -1.0f; n[2] = e[2] * -1.0f; break;
            case 5: n[0] = d[0] * -1.0f; n[1] = d[1] * -1.0f; n[2] = d[2] * -1.0f; break;
            }
            W43_TRI->Brightness(w48_StudioLighting(-1, n));
            for (k = 0; k < 4; k++)
                W43_TRI->Vertex3fv(p[boxpnt[j][k]]);
        }
        W43_TRI->End();
    }
}

/* 08E7A0: R_LightStrength (edi = bone): the vectors from each local light to vert, in the bone's space (the lights'
 * positions in the bone's space are cached per drawn model) */
void R_LightStrength(int bone, const float *vert, float (*light)[4])
{
    float (*m)[4] = lighttransform[bone];
    const float *o;
    xreal t0, t1, t2;
    int i;

    if (lightbonecache[bone] != r_smodels_total) {
        for (i = 0; i < numlights; i++) {               /* VectorITransform */
            o = locallight[i];
            t0 = (xreal)o[0] - m[0][3];
            t1 = (xreal)o[1] - m[1][3];
            t2 = (xreal)o[2] - m[2][3];
            lightbonepos[bone][i][0] = t0 * m[0][0] + t2 * m[2][0] + t1 * m[1][0];
            lightbonepos[bone][i][1] = t0 * m[0][1] + t2 * m[2][1] + t1 * m[1][1];
            lightbonepos[bone][i][2] = t0 * m[0][2] + t2 * m[2][2] + t1 * m[1][2];
        }
        lightbonecache[bone] = r_smodels_total;
    }
    for (i = 0; i < numlights; i++) {
        light[i][0] = vert[0] - lightbonepos[bone][i][0];
        light[i][1] = vert[1] - lightbonepos[bone][i][1];
        light[i][2] = vert[2] - lightbonepos[bone][i][2];
        light[i][3] = 0;
    }
}

/* 08EAE0: R_StudioSetupChrome (eax = bone, edi = normal): the chrome texture coordinates of a vertex (fixed point:
 * (n + 1) * 32768) from the normal against the bone's chrome axes, which are made once per drawn model from the
 * direction of the chrome origin and vright */
void R_StudioSetupChrome(int *pchrome, int bone, const float *normal)
{
    float (*m)[4] = lighttransform[bone];
    vec3_t tmp, up, right;

    if (g_chromeage[bone] != r_smodels_total) {
        tmp[0] = (xreal)g_chromeorigin[0] * -1.0f + m[0][3];
        tmp[1] = (xreal)g_chromeorigin[1] * -1.0f + m[1][3];
        tmp[2] = (float)(g_chromeorigin[2] * -1.0f);
        tmp[2] = (xreal)tmp[2] + m[2][3];
        VectorNormalize(tmp);
        up[0] = (xreal)vright[2] * tmp[1] - (xreal)vright[1] * tmp[2];
        up[1] = (xreal)vright[0] * tmp[2] - (xreal)vright[2] * tmp[0];
        up[2] = (xreal)vright[1] * tmp[0] - (xreal)vright[0] * tmp[1];
        VectorNormalize(up);
        right[0] = (xreal)up[1] * tmp[2] - (xreal)up[2] * tmp[1];
        right[1] = (xreal)up[2] * tmp[0] - (xreal)up[0] * tmp[2];
        right[2] = (xreal)up[0] * tmp[1] - (xreal)up[1] * tmp[0];
        VectorNormalize(right);
        g_chromeup[bone][0] = (xreal)up[2] * m[2][0] + (xreal)up[1] * m[1][0] + (xreal)up[0] * m[0][0];
        g_chromeup[bone][1] = (xreal)up[2] * m[2][1] + (xreal)up[1] * m[1][1] + (xreal)up[0] * m[0][1];
        g_chromeage[bone] = r_smodels_total;
        g_chromeup[bone][2] = (xreal)up[2] * m[2][2] + (xreal)up[1] * m[1][2] + (xreal)up[0] * m[0][2];
        g_chromeright[bone][0] = (xreal)right[2] * m[2][0] + (xreal)right[1] * m[1][0] + (xreal)right[0] * m[0][0];
        g_chromeright[bone][1] = (xreal)right[2] * m[2][1] + (xreal)right[1] * m[1][1] + (xreal)right[0] * m[0][1];
        g_chromeright[bone][2] = (xreal)right[2] * m[2][2] + (xreal)right[1] * m[1][2] + (xreal)right[0] * m[0][2];
    }
    pchrome[0] = Q_ftol(((xreal)g_chromeright[bone][1] * normal[1] + (xreal)g_chromeright[bone][0] * normal[0]
                         + (xreal)g_chromeright[bone][2] * normal[2] + 1.0) * 32768.0);
    pchrome[1] = Q_ftol(((xreal)g_chromeup[bone][1] * normal[1] + (xreal)g_chromeup[bone][0] * normal[0]
                         + (xreal)g_chromeup[bone][2] * normal[2] + 1.0) * 32768.0);
}

/* Q_strncpy inlined: at most count characters, terminated when room is left */
static void w48_strncpy(char *dst, const char *src, int count)
{
    while (*src && count--)
        *dst++ = *src++;
    if (count > 0)
        *dst = 0;
}

/* 08ED70: R_LoadTextures (ecx = psubmodel): the studio header holding the textures: the model's own, or the one of
 * "<name>T.mdl", loaded once and kept in psubmodel->texinfo */
studiohdr_full_t *R_LoadTextures(model_t *psubmodel)
{
    char modelname[260];
    model_t *texmodel;
    studiohdr_full_t *ptexturehdr;
    int len;

    if (pstudiohdr->textureindex)
        return pstudiohdr;
    texmodel = (model_t *)psubmodel->texinfo;
    if (texmodel && Cache_Check(&texmodel->cache))
        return texmodel->cache.data;
    w48_strncpy(modelname, psubmodel->name, 258);
    modelname[258] = 0;
    for (len = 0; modelname[len]; len++)
        ;
    strcpy(&modelname[len - 4], "T.mdl");
    texmodel = Mod_LoadModel(Mod_FindName(modelname, 0), 1, 0);
    psubmodel->texinfo = (mtexinfo_t *)texmodel;
    ptexturehdr = texmodel->cache.data;
    w48_strncpy(ptexturehdr->name, modelname, 63);
    ptexturehdr->name[63] = 0;
    return texmodel->cache.data;
}

/* 08EEA0: R_StudioSetupSkin: bind texture index of ptexturehdr (not with g_ForcedFaceFlags 2) */
void R_StudioSetupSkin(studiohdr_full_t *ptexturehdr, int index)
{
    if (g_ForcedFaceFlags & 2)
        return;
    GL_Bind(((mstudiotexture_t *)((byte *)ptexturehdr + ptexturehdr->textureindex))[index].index);
}

/* 08EED0: R_StudioSetupLighting: the entity's light: levels, direction (also per bone in bone space), colour */
void R_StudioSetupLighting(alight_t *plighting)
{
    float (*m)[4];
    int i;

    r_ambientlight = plighting->ambientlight;
    r_plightvec[0] = plighting->plightvec[0];
    r_plightvec[1] = plighting->plightvec[1];
    r_shadelight = plighting->shadelight;
    r_plightvec[2] = plighting->plightvec[2];
    for (i = 0; i < pstudiohdr->numbones; i++) {        /* VectorIRotate */
        m = lighttransform[i];
        r_blightvec[i][0] = (xreal)r_plightvec[2] * m[2][0] + (xreal)r_plightvec[0] * m[0][0] + (xreal)r_plightvec[1] * m[1][0];
        r_blightvec[i][1] = (xreal)r_plightvec[2] * m[2][1] + (xreal)r_plightvec[1] * m[1][1] + (xreal)r_plightvec[0] * m[0][1];
        r_blightvec[i][2] = (xreal)r_plightvec[2] * m[2][2] + (xreal)r_plightvec[1] * m[1][2] + (xreal)r_plightvec[0] * m[0][2];
    }
    r_lightcolorfixed[0] = Q_ftol(plighting->color[0] * 49407.0f) & 0xFF00;
    r_lightcolorfixed[1] = Q_ftol(plighting->color[1] * 49407.0f) & 0xFF00;
    r_lightcolorfixed[2] = Q_ftol(plighting->color[2] * 49407.0f) & 0xFF00;
    r_lightcolorint[0] = Q_ftol(plighting->color[0] * 255.0f);
    r_lightcolorint[1] = Q_ftol(plighting->color[1] * 255.0f);
    r_lightcolorint[2] = Q_ftol(plighting->color[2] * 255.0f);
    r_colormix[0] = plighting->color[0];
    r_colormix[1] = plighting->color[1];
    r_colormix[2] = plighting->color[2];
}

/* 08F050: R_StudioSetupModel (eax = bodypart): the submodel of the body part chosen by curstate.body */
void R_StudioSetupModel(int bodypart)
{
    int index;

    if (bodypart >= pstudiohdr->numbodyparts)
        bodypart = 0;
    r_pbodypart = (w48_mstudiobodyparts_t *)((byte *)pstudiohdr + pstudiohdr->bodypartindex) + bodypart;
    index = r_currententity->curstate.body / r_pbodypart->base;
    index = index % r_pbodypart->nummodels;
    r_psubmodel = (w45_mstudiomodel_t *)((byte *)pstudiohdr + r_pbodypart->modelindex) + index;
}
