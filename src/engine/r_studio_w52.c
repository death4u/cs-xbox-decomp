/* r_studio_w52.c - the engine's client studio renderer, continued (agent w52): player gait */
#define W52_DEFINES_R_StudioProcessGait
#include "r_w52.h"

/* 08F310: R_StudioEstimateGait (edx = pplayer): how far and in which direction the player moved since the last frame
 * (r_gaitmovement, m_pPlayerInfo->gaityaw); from the origin's change with cl_gaitestimation, else from the velocity.
 * Standing still turns gaityaw towards the body's yaw. */
void R_StudioEstimateGait(entity_state_t *pplayer)
{
    w48_player_info_t *pi;
    cl_entity_t *ent;
    float dt;
    xreal t, e0, e1, e2, d;

    t = cl_time - cl_oldtime;
    dt = t;
    if (t < 0.0f) {
        r_gaitmovement = 0;
        return;
    }
    if (dt > 1.0)
        dt = 1.0f;
    else if (dt == 0.0f) {
        r_gaitmovement = 0;
        return;
    }
    pi = r_playerinfo;
    if (pi->renderframe == r_framecount) {
        r_gaitmovement = 0;
        return;
    }
    ent = r_currententity;
    if (cv_cl_gaitestimation.value != 0.0f) {
        e0 = (xreal)ent->origin[0] - pi->prevgaitorigin[0];
        e1 = (xreal)ent->origin[1] - pi->prevgaitorigin[1];
        e2 = (xreal)ent->origin[2] - pi->prevgaitorigin[2];
        pi->prevgaitorigin[0] = ent->origin[0];
        pi->prevgaitorigin[1] = ent->origin[1];
        pi->prevgaitorigin[2] = ent->origin[2];
        r_gaitmovement = R_sqrt(e0 * e0 + e1 * e1 + e2 * e2);
        if (dt <= 0.0f || r_gaitmovement / dt < 5.0f)
            goto turn;                          /* too slow: as if standing */
    } else {
        e0 = pplayer->velocity[0];
        e1 = pplayer->velocity[1];
        e2 = pplayer->velocity[2];
        r_gaitmovement = R_sqrt(e0 * e0 + e1 * e1 + e2 * e2) * dt;
    }
    if (e1 != 0.0f || e0 != 0.0f) {
        d = w52_atan2(e1, e0) * (double)(180 / M_PI);
        pi->gaityaw = d;
        if (d > 180.0f)
            pi->gaityaw = 180.0f;
        if (pi->gaityaw < -180.0f)
            pi->gaityaw = -180.0f;
        return;
    }
turn:
    d = (xreal)ent->angles[1] - pi->gaityaw;
    d = d - Q_ftol(d * (float)(1.0f / 360)) * 360;
    if (d > 180.0f)
        d -= 360.0f;
    if (d < -180.0f)
        d += 360.0f;
    if (dt < 0.25) {
        d = d * dt;
        d = d * 4.0f;
    } else
        d = d * dt;
    d = d + pi->gaityaw;
    pi->gaityaw = d - (xreal)(Q_ftol(d * (float)(1.0f / 360)) * 360);
    r_gaitmovement = 0;
}

/* 08F570: R_StudioProcessGait: the player's aim pitch into blending[0], the difference between body and gait yaw into
 * the four controllers (turning the gait round when walking backwards), the gait sequence's frame advanced */
void R_StudioProcessGait(entity_state_t *pplayer)
{
    cl_entity_t *ent = r_currententity;
    mstudioseqdesc_t *pseqdesc;
    w48_player_info_t *pi;
    int iBlend, blend, n;
    float dt;
    xreal t, yaw, f;

    if (ent->curstate.sequence >= pstudiohdr->numseq)
        ent->curstate.sequence = 0;
    pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + ent->curstate.sequence;
    R_StudioPlayerBlend(pseqdesc, &iBlend, &ent->angles[0]);
    ent->curstate.blending[0] = iBlend;
    ent->latched.prevblending[0] = iBlend;
    ent->latched.prevseqblending[0] = iBlend;
    ent->latched.prevangles[0] = ent->angles[0];
    t = cl_time - cl_oldtime;
    dt = t;
    if (t < 0.0f)
        dt = 0;
    else if (dt > 1.0)
        dt = 1.0f;
    R_StudioEstimateGait(pplayer);
    pi = r_playerinfo;
    yaw = (xreal)ent->angles[1] - pi->gaityaw;
    yaw = yaw - Q_ftol(yaw * (float)(1.0f / 360)) * 360;
    if (yaw < -180.0f)
        yaw += 360.0f;
    if (yaw > 180.0f)
        yaw -= 360.0f;
    if (yaw > 120.0f) {                         /* walking backwards */
        pi->gaityaw = pi->gaityaw - 180.0f;
        r_gaitmovement = -r_gaitmovement;
        yaw -= 180.0f;
    } else if (yaw < -120.0f) {
        pi->gaityaw = pi->gaityaw + 180.0f;
        r_gaitmovement = -r_gaitmovement;
        yaw += 180.0f;
    }
    blend = Q_ftol((yaw * 0.25 + 30.0) * 4.25);
    ent->curstate.controller[0] = blend;
    ent->curstate.controller[1] = blend;
    ent->curstate.controller[2] = blend;
    ent->curstate.controller[3] = blend;
    ent->latched.prevcontroller[0] = blend;
    ent->latched.prevcontroller[1] = blend;
    ent->latched.prevcontroller[2] = blend;
    ent->latched.prevcontroller[3] = blend;
    ent->angles[1] = pi->gaityaw;
    if (pi->gaityaw < 0.0f)
        ent->angles[1] = (xreal)pi->gaityaw + 360.0f;
    ent->latched.prevangles[1] = ent->angles[1];

    pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + pplayer->gaitsequence;
    if (pseqdesc->linearmovement[0] > 0.0f)
        f = (xreal)r_gaitmovement / pseqdesc->linearmovement[0] * pseqdesc->numframes;
    else
        f = (xreal)dt * pseqdesc->fps;
    pi->gaitframe = f + pi->gaitframe;
    n = pseqdesc->numframes;
    f = pi->gaitframe - (xreal)(Q_ftol(pi->gaitframe / (xreal)n) * n);
    pi->gaitframe = f;
    if (f < 0.0f)
        pi->gaitframe = (xreal)pseqdesc->numframes + f;
}

/* 08F800: R_StudioWeaponHasAttachments (eax = pplayer): whether the player's weapon model (pplayer->weaponmodel) has attachments */
int R_StudioWeaponHasAttachments(entity_state_t *pplayer)
{
    if (!pplayer)
        return 0;
    return ((studiohdr_full_t *)Mod_Extradata(CL_GetModelByIndex(pplayer->weaponmodel)))->numattachments != 0;
}
