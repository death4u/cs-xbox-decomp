/* GameStudioModelRenderer_c2.c: how the client draws the players (hlsdk cl_dll/GameStudioModelRenderer_Sample.cpp and the
 * Counter-Strike version): walking legs under an aiming body, nine-way animation blends, client-side animation of the local player */
#include "studio_c2.h"
/* the local player's animation while it is animated by the client */
typedef struct {
    vec3_t origin, angles, realangles;
    float animtime, frame;                      /* 24 */
    int sequence, gaitsequence;                 /* 2C */
    float framerate;                            /* 34 */
    int m_fSequenceLoops, m_fSequenceFinished;
    byte controller[4], blending[2];            /* 40 */
    latchedvars_t lv;                           /* 48 */
} client_anim_state_t;
_Static_assert(__builtin_offsetof(client_anim_state_t, lv) == 0x48 && sizeof(client_anim_state_t) == 0x7C, "client_anim_state_t");
GLOBAL(client_anim_state_t, g_state);           /* 56D5A8: the state from the server, saved */
GLOBAL(client_anim_state_t, g_clientstate);     /* 56D4E8 */
GLOBAL(double, s_flOldAnimationTime);           /* 5CC430 */
GLOBAL(int, s_bonesInitialized);                /* 5C9210: guards of the static arrays below; their constructors do nothing */
GLOBAL(vec3_t, s_pos[MAXSTUDIOBONES]); GLOBAL(vec4_t, s_q[MAXSTUDIOBONES]); GLOBAL(vec3_t, s_pos2[MAXSTUDIOBONES]); GLOBAL(vec4_t, s_q2[MAXSTUDIOBONES]);
GLOBAL(vec3_t, s_pos3[MAXSTUDIOBONES]); GLOBAL(vec4_t, s_q3[MAXSTUDIOBONES]); GLOBAL(vec3_t, s_pos4[MAXSTUDIOBONES]); GLOBAL(vec4_t, s_q4[MAXSTUDIOBONES]);
GLOBAL(vec3_t, s_pos1b[MAXSTUDIOBONES]); GLOBAL(vec4_t, s_q1b[MAXSTUDIOBONES]);
GLOBAL(int, g_iPlayerSequence); GLOBAL(int, g_iPlayerGaitSequence); GLOBAL(vec3_t, g_vecPlayerOrigin); GLOBAL(vec3_t, g_vecPlayerAngles);
GLOBAL(int, r_onlyClientDraws);                 /* 551998 */
GLOBAL(int, iRenderStateChanged); GLOBAL(float, g_flStartScaleTime);
GLOBAL(cvar_t *, cl_minmodels);                 /* 552BB8 */
GLOBAL(const char *, g_pszPlayerModels[]);      /* 5430D8 */
GLOBAL(float, g_flMinPlayerLight); GLOBAL(float, g_flPlayerShadows);   /* 371C8C, 3808F8 */
GLOBAL(const char *, g_pszBoneNames[BONE_COUNT]);   /* 380900: Bip01 Head, Pelvis, Spine1, Spine2, Spine3 */
GLOBAL(int, g_StudioInterface[]);               /* 380914: version and the two draw functions */
extern void *CStudioModelRenderer_vtbl[], *CGameStudioModelRenderer_vtbl[];
void CStudioModelRenderer_StudioSetupBones(CGameStudioModelRenderer *self);
void *CStudioModelRenderer_ctor(void *self); void CStudioModelRenderer_Init(CGameStudioModelRenderer *self); int CStudioModelRenderer_StudioDrawModel(CGameStudioModelRenderer *self, int flags);
void QuaternionMatrixZXY(const float *quaternion, matrix3x4_t matrix);
void Studio_BoneMatrices(const vec4_t *q, const vec3_t *pos, int n, matrix3x4_t *out);   /* StudioModelRenderer_c2.c */
static matrix3x4_t s_gbonematrices[MAXSTUDIOBONES];
void ConcatTransforms(const matrix3x4_t in1, const matrix3x4_t in2, matrix3x4_t out);
float *Vector_Normalize(const float *v, float *result); void CrossProduct(const float *a, const float *b, float *out);
void R_DrawShadowQuad(const float *p1, const float *p2, const float *p3, const float *p4, int modelindex);
void XMemFree(void *p, int dwAllocAttributes);
enum { ANIM_WALK_SEQUENCE = 3, ANIM_JUMP_SEQUENCE = 6, ANIM_SWIM_1 = 8, ANIM_SWIM_2 = 9, ANIM_FIRST_DEATH_SEQUENCE = 101, NUM_BLENDING = 9 };
enum { kRenderFxDistort = 15, kRenderFxHologram = 16, kRenderFxExplode = 18 };

/* 190CF0: XGBuffer_Release (XGraphics library: free a buffer when the last reference is gone) */
int XGBuffer_Release(int *self)
{
    int count = --self[0];
    if (!count) {
        if (self[1])
            XMemFree((void *)self[1], 0x24870000);
        XMemFree(self, 0x24870000);
    }
    return count;
}

/* 190D20: CStudioModelRenderer_dtor */
void *CStudioModelRenderer_dtor(CGameStudioModelRenderer *self)
{
    self->vtbl = CStudioModelRenderer_vtbl;
    return self;
}

/* 190D30: CGameStudioModelRenderer_ctor */
CGameStudioModelRenderer *CGameStudioModelRenderer_ctor(CGameStudioModelRenderer *self)
{
    self = CStudioModelRenderer_ctor(self);
    self->vtbl = CGameStudioModelRenderer_vtbl;
    self->m_bLocal = FALSE;                  /* TRUE: predict the local player's animations */
    self->m_bBonesCached = FALSE;
    return self;
}

/* 190D50: CGameStudioModelRenderer_ScalarDeletingDtor */
CGameStudioModelRenderer *CGameStudioModelRenderer_ScalarDeletingDtor(CGameStudioModelRenderer *self, int flags)
{
    CStudioModelRenderer_dtor(self);
    if (flags & 1 && self)
        free(self);
    return self;
}

/* CGameStudioModelRenderer::LookupAnimation: the animation of one of the blends of a sequence */
static mstudioanim_t *LookupAnimation(CGameStudioModelRenderer *self, mstudioseqdesc_t *pseqdesc, int index)
{
    mstudioanim_t *panim = V_CStudioModelRenderer_StudioGetAnim(self, self->m_pRenderModel, pseqdesc);
    if (index > pseqdesc->numblends - 1)
        return panim;
    return panim + index * self->m_pStudioHeader->numbones;
}

/* the four of a 3 x 3 grid of animations around (s, t), mixed into pos and q */
static void NineWayBlend(CGameStudioModelRenderer *self, mstudioseqdesc_t *pseqdesc, mstudioanim_t *panim, float s, float t, float f, vec3_t *pos, vec4_t *q)
{
    static const byte blends[4][4] = {{0, 1, 3, 4}, {1, 2, 4, 5}, {3, 4, 6, 7}, {4, 5, 7, 8}};
    int cell = 0;
    if (s <= 127.0)
        s = s + s;
    else {
        s = (s - 127.0) + (s - 127.0);
        cell = 1;
    }
    if (t <= 127.0)
        t = t + t;
    else {
        t = (t - 127.0) + (t - 127.0);
        cell += 2;
    }
    if (cell)
        panim = LookupAnimation(self, pseqdesc, blends[cell][0]);
    V_CStudioModelRenderer_StudioCalcRotations(self, pos, q, pseqdesc, panim, f);
    V_CStudioModelRenderer_StudioCalcRotations(self, s_pos2, s_q2, pseqdesc, LookupAnimation(self, pseqdesc, blends[cell][1]), f);
    V_CStudioModelRenderer_StudioCalcRotations(self, s_pos3, s_q3, pseqdesc, LookupAnimation(self, pseqdesc, blends[cell][2]), f);
    V_CStudioModelRenderer_StudioCalcRotations(self, s_pos4, s_q4, pseqdesc, LookupAnimation(self, pseqdesc, blends[cell][3]), f);
    s = s * 0.0039215686274509803;           /* 1 / 255 */
    t = t * 0.0039215686274509803;
    V_CStudioModelRenderer_StudioSlerpBones(self, q, pos, s_q2, s_pos2, s);
    V_CStudioModelRenderer_StudioSlerpBones(self, s_q3, s_pos3, s_q4, s_pos4, s);
    V_CStudioModelRenderer_StudioSlerpBones(self, q, pos, s_q3, s_pos3, t);
}

/* 190D80: CGameStudioModelRenderer_StudioSetupBones */
void CGameStudioModelRenderer_StudioSetupBones(CGameStudioModelRenderer *self)
{
    int i;
    for (i = 0; i < 4; i++)
        if (!(s_bonesInitialized & 1 << i))
            s_bonesInitialized |= 1 << i;
    if (!self->m_pCurrentEntity->player) {   /* the default bone setup for nonplayers */
        CStudioModelRenderer_StudioSetupBones(self);
        return;
    }
    if (self->m_pCurrentEntity->curstate.sequence >= self->m_pStudioHeader->numseq)
        self->m_pCurrentEntity->curstate.sequence = 0;
    mstudioseqdesc_t *pseqdesc = SequenceDesc(self->m_pStudioHeader, self->m_pCurrentEntity->curstate.sequence);
    mstudioanim_t *panim = V_CStudioModelRenderer_StudioGetAnim(self, self->m_pRenderModel, pseqdesc);
    if (self->m_pPlayerInfo) {               /* a new jump starts from frame zero */
        int playerNum = self->m_pCurrentEntity->index - 1;
        if (self->m_nPlayerGaitSequences[playerNum] != ANIM_JUMP_SEQUENCE && self->m_pPlayerInfo->gaitsequence == ANIM_JUMP_SEQUENCE)
            self->m_pPlayerInfo->gaitframe = 0;
        self->m_nPlayerGaitSequences[playerNum] = self->m_pPlayerInfo->gaitsequence;
    }
    double f = V_CStudioModelRenderer_StudioEstimateFrame(self, pseqdesc);
    cl_entity_t *ent = self->m_pCurrentEntity;
    if (self->m_pPlayerInfo->gaitsequence == ANIM_WALK_SEQUENCE) {
        if (ent->curstate.blending[0] <= 26)
            ent->curstate.blending[0] = 0;
        else
            ent->curstate.blending[0] -= 26;
        ent->latched.prevseqblending[0] = ent->curstate.blending[0];
    }
    if (pseqdesc->numblends == NUM_BLENDING)
        NineWayBlend(self, pseqdesc, panim, ent->curstate.blending[0], ent->curstate.blending[1], f, s_pos, s_q);
    else
        V_CStudioModelRenderer_StudioCalcRotations(self, s_pos, s_q, pseqdesc, panim, f);

    /* are we in the process of transitioning from one sequence to another? */
    ent = self->m_pCurrentEntity;
    if (self->m_fDoInterp && ent->latched.sequencetime != 0 && ent->latched.sequencetime + 0.2 > self->m_clTime && ent->latched.prevsequence < self->m_pStudioHeader->numseq) {
        if (!(s_bonesInitialized & 0x10))
            s_bonesInitialized |= 0x10;
        float s = ent->latched.prevseqblending[0], t = ent->latched.prevseqblending[1];
        pseqdesc = SequenceDesc(self->m_pStudioHeader, ent->latched.prevsequence);
        panim = V_CStudioModelRenderer_StudioGetAnim(self, self->m_pRenderModel, pseqdesc);
        if (pseqdesc->numblends == NUM_BLENDING)
            NineWayBlend(self, pseqdesc, panim, s, t, self->m_pCurrentEntity->latched.prevframe, s_pos1b, s_q1b);
        else                                 /* clip prevframe */
            V_CStudioModelRenderer_StudioCalcRotations(self, s_pos1b, s_q1b, pseqdesc, panim, self->m_pCurrentEntity->latched.prevframe);
        /* blend the last frame of the previous sequence with the current sequence */
        V_CStudioModelRenderer_StudioSlerpBones(self, s_q, s_pos, s_q1b, s_pos1b, 1.0 - ((xreal)self->m_clTime - self->m_pCurrentEntity->latched.sequencetime) * 5.0);
    } else
        ent->latched.prevframe = f;

    const mstudiobone_t *pbones = (mstudiobone_t *)((byte *)self->m_pStudioHeader + self->m_pStudioHeader->boneindex);
    int sequence = self->m_pCurrentEntity->curstate.sequence;
    if (self->m_pPlayerInfo && sequence < ANIM_FIRST_DEATH_SEQUENCE && sequence != ANIM_SWIM_1 && sequence != ANIM_SWIM_2) {   /* the legs walk */
        int copy = 1;
        if (self->m_pPlayerInfo->gaitsequence >= self->m_pStudioHeader->numseq || self->m_pPlayerInfo->gaitsequence < 0)
            self->m_pPlayerInfo->gaitsequence = 0;
        pseqdesc = SequenceDesc(self->m_pStudioHeader, self->m_pPlayerInfo->gaitsequence);
        panim = V_CStudioModelRenderer_StudioGetAnim(self, self->m_pRenderModel, pseqdesc);
        V_CStudioModelRenderer_StudioCalcRotations(self, s_pos2, s_q2, pseqdesc, panim, self->m_pPlayerInfo->gaitframe);
        for (i = 0; i < self->m_pStudioHeader->numbones; i++) {
            if (FStrEq(pbones[i].name, "Bip01 Spine"))
                copy = 0;
            else if (FStrEq(pbones[pbones[i].parent].name, "Bip01 Pelvis"))
                copy = 1;
            if (copy) {
                VectorCopy(s_pos2[i], s_pos[i]);
                memcpy(s_q[i], s_q2[i], sizeof(vec4_t));
            }
        }
    }
    /* convert the quaternions and bone positions into matrices */
    Studio_BoneMatrices(s_q, s_pos, self->m_pStudioHeader->numbones, s_gbonematrices);   /* in parallel on the Vita (docs/jobs.md) */
    for (i = 0; i < self->m_pStudioHeader->numbones; i++) {
        float (*bonematrix)[4] = s_gbonematrices[i];
        int parent = pbones[i].parent;
        if (parent == -1) {
            if (IClientStudio.IsHardware()) {
                ConcatTransforms(*self->m_protationmatrix, bonematrix, self->m_pbonetransform[i]);
                memcpy(self->m_plighttransform[i], self->m_pbonetransform[i], sizeof(matrix3x4_t));
            } else {
                ConcatTransforms(*self->m_paliastransform, bonematrix, self->m_pbonetransform[i]);
                ConcatTransforms(*self->m_protationmatrix, bonematrix, self->m_plighttransform[i]);
            }
            V_CStudioModelRenderer_StudioFxTransform(self, self->m_pCurrentEntity, self->m_pbonetransform[i]);
        } else {
            ConcatTransforms(self->m_pbonetransform[parent], bonematrix, self->m_pbonetransform[i]);
            ConcatTransforms(self->m_plighttransform[parent], bonematrix, self->m_plighttransform[i]);
        }
    }
}

#define ONE_360TH 0.0027777778f

/* 191CE0: CGameStudioModelRenderer_StudioEstimateGait (how far and into which direction the player moved since the last frame) */
void CGameStudioModelRenderer_StudioEstimateGait(CGameStudioModelRenderer *self, const entity_state_t *pplayer)
{
    xreal d = self->m_clTime - self->m_clOldTime, est_velocity[3], movement;
    if (d < 0) d = 0;
    if (d > 1.0) d = 1.0;
    float dt = d;
    player_info_t *info = self->m_pPlayerInfo;
    if (dt == 0 || info->renderframe == self->m_nFrameCount) {
        self->m_flGaitMovement = 0;
        return;
    }
    if (self->m_fGaitEstimation) {
        const float *origin = self->m_pCurrentEntity->origin;
        est_velocity[0] = (xreal)origin[0] - info->prevgaitorigin[0];
        est_velocity[1] = (xreal)origin[1] - info->prevgaitorigin[1];
        est_velocity[2] = (xreal)origin[2] - info->prevgaitorigin[2];
        VectorCopy(origin, info->prevgaitorigin);
        movement = sqrtl(est_velocity[0] * est_velocity[0] + est_velocity[1] * est_velocity[1] + est_velocity[2] * est_velocity[2]);
        self->m_flGaitMovement = movement;
        if (dt <= 0 || movement / dt < 5) {
            self->m_flGaitMovement = 0;
            est_velocity[0] = 0;
            est_velocity[1] = 0;
        }
    } else {
        est_velocity[0] = pplayer->velocity[0];
        est_velocity[1] = pplayer->velocity[1];
        est_velocity[2] = pplayer->velocity[2];
        self->m_flGaitMovement = sqrtl(est_velocity[0] * est_velocity[0] + est_velocity[1] * est_velocity[1] + est_velocity[2] * est_velocity[2]) * dt;
    }
    if (est_velocity[1] == 0 && est_velocity[0] == 0) {   /* standing: the legs turn after the body */
        xreal flYawDiff = (xreal)self->m_pCurrentEntity->angles[YAW] - info->gaityaw;
        flYawDiff = flYawDiff - (int)(ONE_360TH * flYawDiff) * 360;
        if (flYawDiff > 180)
            flYawDiff -= 360;
        if (flYawDiff < -180)
            flYawDiff += 360;
        flYawDiff *= dt;
        if (dt < 0.25)
            flYawDiff *= 4;
        info->gaityaw = flYawDiff + info->gaityaw;
        info->gaityaw = (xreal)info->gaityaw - (int)((xreal)ONE_360TH * info->gaityaw) * 360;
        self->m_flGaitMovement = 0;
    } else {
        info->gaityaw = atan2l(est_velocity[1], est_velocity[0]) * 180 * 0.31830988618379069;   /* 1 / pi */
        if (info->gaityaw > 180)
            info->gaityaw = 180;
        if (info->gaityaw < -180)
            info->gaityaw = -180;
    }
}

/* 191F70: CGameStudioModelRenderer_StudioPlayerBlend (aim up and down by blending within 45 degrees) */
void CGameStudioModelRenderer_StudioPlayerBlend(CGameStudioModelRenderer *self, mstudioseqdesc_t *pseqdesc, int *pBlend, float *pPitch)
{
    *pBlend = (int)((xreal)*pPitch * 3.0f);
    float pitch = *pBlend;
    if (pitch <= -45) {
        *pBlend = 255;
        *pPitch = 0;
    } else if (pitch >= 45) {
        *pBlend = 0;
        *pPitch = 0;
    } else {
        *pBlend = (int)((45.0f - (xreal)pitch) * 2.8333333f);   /* 255 / 90 */
        *pPitch = 0;
    }
}

/* 192000: CGameStudioModelRenderer_CalculatePitchBlend */
void CGameStudioModelRenderer_CalculatePitchBlend(CGameStudioModelRenderer *self, const entity_state_t *pplayer)
{
    int iBlend;
    cl_entity_t *ent = self->m_pCurrentEntity;
    V_CStudioModelRenderer_StudioPlayerBlend(self, SequenceDesc(self->m_pStudioHeader, ent->curstate.sequence), &iBlend, &ent->angles[PITCH]);
    ent = self->m_pCurrentEntity;
    ent->latched.prevangles[PITCH] = ent->angles[PITCH];
    ent->curstate.blending[1] = iBlend;
    ent->latched.prevblending[1] = ent->curstate.blending[1];
    ent->latched.prevseqblending[1] = ent->curstate.blending[1];
}

/* 192080: CGameStudioModelRenderer_CalculateYawBlend (the body turns against the walking direction by blending) */
void CGameStudioModelRenderer_CalculateYawBlend(CGameStudioModelRenderer *self, const entity_state_t *pplayer)
{
    V_CStudioModelRenderer_StudioEstimateGait(self, pplayer);
    player_info_t *info = self->m_pPlayerInfo;
    cl_entity_t *ent = self->m_pCurrentEntity;
    xreal flYaw = fmodl((xreal)ent->angles[YAW] - info->gaityaw, 360.0);   /* side to side turning */
    if (flYaw < -180)
        flYaw = flYaw + 360;
    else if (flYaw > 180)
        flYaw = flYaw - 360;
    if (flYaw > 120) {                       /* walking backwards */
        info->gaityaw = info->gaityaw - 180;
        self->m_flGaitMovement = -self->m_flGaitMovement;
        flYaw = flYaw - 180;
    } else if (flYaw < -120) {
        info->gaityaw = info->gaityaw + 180;
        self->m_flGaitMovement = -self->m_flGaitMovement;
        flYaw = flYaw + 180;
    }
    xreal blend_yaw = flYaw * 0.011111111111111112 * 128.0 + 127.0;   /* 1 / 90 */
    if (blend_yaw > 255.0)
        blend_yaw = 255.0;
    if (blend_yaw < 0)
        blend_yaw = 0;
    ent->curstate.blending[0] = (int)(255.0 - blend_yaw);
    ent->latched.prevblending[0] = ent->curstate.blending[0];
    ent->latched.prevseqblending[0] = ent->curstate.blending[0];
    ent->angles[YAW] = info->gaityaw;
    if (ent->angles[YAW] < 0)
        ent->angles[YAW] += 360;
    ent->latched.prevangles[YAW] = ent->angles[YAW];
}

/* 192200: CGameStudioModelRenderer_StudioProcessGait */
void CGameStudioModelRenderer_StudioProcessGait(CGameStudioModelRenderer *self, const entity_state_t *pplayer)
{
    V_CStudioModelRenderer_CalculateYawBlend(self, pplayer);
    V_CStudioModelRenderer_CalculatePitchBlend(self, pplayer);
    xreal dt = self->m_clTime - self->m_clOldTime, advance;
    if (dt < 0) dt = 0;
    if (dt > 1.0) dt = 1.0;
    player_info_t *info = self->m_pPlayerInfo;
    const mstudioseqdesc_t *pseqdesc = SequenceDesc(self->m_pStudioHeader, pplayer->gaitsequence);
    if (pseqdesc->linearmovement[0] > 0)
        advance = (xreal)self->m_flGaitMovement / pseqdesc->linearmovement[0] * pseqdesc->numframes;
    else
        advance = (xreal)self->m_pCurrentEntity->curstate.framerate * pseqdesc->fps * dt;
    info->gaitframe = advance + info->gaitframe;
    info->gaitframe = (xreal)info->gaitframe - (int)((xreal)info->gaitframe / pseqdesc->numframes) * pseqdesc->numframes;   /* modulo */
    if (info->gaitframe < 0)
        info->gaitframe = pseqdesc->numframes + (xreal)info->gaitframe;
}

static void SaveAnimState(client_anim_state_t *st, const cl_entity_t *ent, const entity_state_t *pplayer)
{
    VectorCopy(ent->curstate.angles, st->angles);
    VectorCopy(ent->curstate.origin, st->origin);
    VectorCopy(ent->angles, st->realangles);
    st->sequence = ent->curstate.sequence;
    st->gaitsequence = pplayer->gaitsequence;
    st->animtime = ent->curstate.animtime;
    st->frame = ent->curstate.frame;
    st->framerate = ent->curstate.framerate;
    memcpy(st->blending, ent->curstate.blending, 2);
    memcpy(st->controller, ent->curstate.controller, 4);
    st->lv = ent->latched;
}
static void LoadAnimState(const client_anim_state_t *st, cl_entity_t *ent, entity_state_t *pplayer)
{
    VectorCopy(st->realangles, ent->angles);
    VectorCopy(st->angles, ent->curstate.angles);
    VectorCopy(st->origin, ent->curstate.origin);
    ent->curstate.sequence = st->sequence;
    pplayer->gaitsequence = st->gaitsequence;
    ent->curstate.animtime = st->animtime;
    ent->curstate.frame = st->frame;
    ent->curstate.framerate = st->framerate;
    memcpy(ent->curstate.blending, st->blending, 2);
    memcpy(ent->curstate.controller, st->controller, 4);
    ent->latched = st->lv;
}

/* 192300: CGameStudioModelRenderer_SavePlayerState (keep the real state of the local player while it is animated by the client) */
void CGameStudioModelRenderer_SavePlayerState(entity_state_t *pplayer)
{
    cl_entity_t *ent = IClientStudio.GetCurrentEntity();
    if (ent)
        SaveAnimState(&g_state, ent, pplayer);
}

/* 1923F0: ClientGetSequenceInfo */
void ClientGetSequenceInfo(const studiohdr_t *pstudiohdr, const client_anim_state_t *pev, float *pflFrameRate, float *pflGroundSpeed)
{
    if (!pstudiohdr)
        return;
    if (pev->sequence >= pstudiohdr->numseq || pev->sequence < 0) {
        *pflFrameRate = 0;
        *pflGroundSpeed = 0;
        return;
    }
    const mstudioseqdesc_t *pseqdesc = SequenceDesc(pstudiohdr, pev->sequence);
    if (pseqdesc->numframes > 1) {
        const float *move = pseqdesc->linearmovement;
        *pflFrameRate = (xreal)pseqdesc->fps * 256.0f / (pseqdesc->numframes - 1);
        xreal speed = sqrtl((xreal)move[2] * move[2] + (xreal)move[1] * move[1] + (xreal)move[0] * move[0]);
        *pflGroundSpeed = speed;
        *pflGroundSpeed = speed * pseqdesc->fps / (pseqdesc->numframes - 1);
    } else {
        *pflFrameRate = 256;
        *pflGroundSpeed = 0;
    }
}

static int GetSequenceFlags(const studiohdr_t *pstudiohdr, const client_anim_state_t *pev)
{
    if (!pstudiohdr || pev->sequence >= pstudiohdr->numseq || pev->sequence < 0)
        return 0;
    return SequenceDesc(pstudiohdr, pev->sequence)->flags;
}

/* 192490: StudioFrameAdvance */
float StudioFrameAdvance(client_anim_state_t *st, float framerate, float flInterval)
{
    if (flInterval == 0) {
        flInterval = gEngfuncs.GetClientTime() - (xreal)st->animtime;
        if (flInterval <= 0.001) {
            st->animtime = gEngfuncs.GetClientTime();
            return 0;
        }
    }
    if (st->animtime == 0)
        flInterval = 0;
    st->frame = (xreal)framerate * st->framerate * flInterval + st->frame;
    st->animtime = gEngfuncs.GetClientTime();
    if (st->frame < 0 || st->frame >= 256.0) {
        if (st->m_fSequenceLoops)
            st->frame = (xreal)st->frame - (int)(st->frame * 0.00390625) * 256;
        else
            st->frame = st->frame < 0 ? 0 : 255;
        st->m_fSequenceFinished = TRUE;      /* in case it was not caught in the events */
    }
    return flInterval;
}

/* 192590: CGameStudioModelRenderer_SetupClientAnimation (animate the local player with the predicted sequences) */
void CGameStudioModelRenderer_SetupClientAnimation(entity_state_t *pplayer)
{
    float fr, gs;
    client_anim_state_t *st = &g_clientstate;
    cl_entity_t *ent = IClientStudio.GetCurrentEntity();
    if (!ent)
        return;
    double curtime = gEngfuncs.GetClientTime();
    double dt = curtime - s_flOldAnimationTime;
    if (dt < 0) dt = 0;
    if (dt > 1.0) dt = 1.0;
    s_flOldAnimationTime = curtime;
    st->framerate = 1;
    int oldseq = st->sequence;
    st->sequence = g_iPlayerSequence;
    st->gaitsequence = g_iPlayerGaitSequence;
    VectorCopy(g_vecPlayerOrigin, st->origin);
    VectorCopy(g_vecPlayerAngles, st->angles);
    VectorCopy(st->angles, st->realangles);
    if (st->sequence != oldseq) {
        st->frame = 0;
        st->lv.prevsequence = oldseq;
        st->lv.sequencetime = st->animtime;
        memcpy(st->lv.prevseqblending, st->blending, 2);
        memcpy(st->lv.prevcontroller, st->controller, 4);
    }
    const studiohdr_t *pmodel = IClientStudio.Mod_Extradata(ent->model);
    ClientGetSequenceInfo(pmodel, st, &fr, &gs);
    st->m_fSequenceLoops = GetSequenceFlags(pmodel, st) & STUDIO_LOOPING;
    StudioFrameAdvance(st, fr, dt);
    LoadAnimState(st, ent, pplayer);
}

/* 192820: CGameStudioModelRenderer_RestorePlayerState */
void CGameStudioModelRenderer_RestorePlayerState(entity_state_t *pplayer)
{
    cl_entity_t *ent = IClientStudio.GetCurrentEntity();
    if (!ent)
        return;
    SaveAnimState(&g_clientstate, ent, pplayer);
    LoadAnimState(&g_state, ent, pplayer);
}

/* 1929D0: CGameStudioModelRenderer_StudioDrawPlayer */
int CGameStudioModelRenderer_StudioDrawPlayer(CGameStudioModelRenderer *self, int flags, entity_state_t *pplayer)
{
    int isLocalPlayer = FALSE;
    if (r_onlyClientDraws)
        return 0;
    if (self->m_bLocal) {
        cl_entity_t *local = gEngfuncs.GetLocalPlayer();
        isLocalPlayer = IClientStudio.GetCurrentEntity() == local;
    }
    if (isLocalPlayer) {
        CGameStudioModelRenderer_SavePlayerState(pplayer);
        CGameStudioModelRenderer_SetupClientAnimation(pplayer);
    }
    int iret = V_CStudioModelRenderer__StudioDrawPlayer(self, flags, pplayer);
    if (isLocalPlayer)
        CGameStudioModelRenderer_RestorePlayerState(pplayer);
    return iret;
}

/* 192A40: WeaponHasAttachments */
int WeaponHasAttachments(const entity_state_t *pplayer)
{
    if (!pplayer)
        return FALSE;
    const studiohdr_t *modelheader = IClientStudio.Mod_Extradata(IClientStudio.GetModelByIndex(pplayer->weaponmodel));
    return modelheader->numattachments != 0;
}

/* StudioFindShadow: a round shadow on the floor below the player, smaller and fainter further down */
int StudioFindShadow(const float *origin, float scale, vec3_t p1, vec3_t p2, vec3_t p3, vec3_t p4)
{
    vec3_t endPoint, xaxis = {1, 0, 0}, yaxis = {0, 1, 0}, right, up;
    pmtrace_t tr;
    VectorCopy(origin, endPoint);
    endPoint[2] = origin[2] - 150.0f;
    gEngfuncs.pEventAPI->EV_SetTraceHull(2);
    gEngfuncs.pEventAPI->EV_PlayerTrace((float *)origin, endPoint, 2 | 8, -1, &tr);   /* PM_STUDIO_IGNORE | PM_WORLD_ONLY */
    if (tr.startsolid || !(tr.fraction < 1))
        return FALSE;
    vec3_t unit;
    const float *n = Vector_Normalize(tr.plane.normal, unit);
    VectorCopy(n, tr.plane.normal);
    if (((xreal)tr.plane.normal[1] + tr.plane.normal[0]) * 0.0f + tr.plane.normal[2] <= 0.7)
        return FALSE;                              /* too steep */
    tr.endpos[2] = tr.endpos[2] + 1.0f;
    scale = (1.0f - (xreal)tr.fraction) * scale;
    CrossProduct(tr.plane.normal, xaxis, right);
    CrossProduct(tr.plane.normal, yaxis, up);
    for (int i = 0; i < 3; i++) {
        right[i] = right[i] * scale;
        up[i] = up[i] * scale;
        p1[i] = (xreal)tr.endpos[i] + right[i] + up[i];
        p2[i] = (xreal)tr.endpos[i] + right[i] - up[i];
        p3[i] = (xreal)tr.endpos[i] - right[i] - up[i];
        p4[i] = (xreal)tr.endpos[i] - right[i] + up[i];
    }
    return TRUE;
}
static void StudioDrawShadow(const float *origin, float scale, int modelindex)
{
    vec3_t p1, p2, p3, p4;
    if (StudioFindShadow(origin, scale, p1, p2, p3, p4))
        R_DrawShadowQuad(p1, p2, p3, p4, modelindex);
}

int CGameStudioModelRenderer_GetPlayerBoneWorldPosition(CGameStudioModelRenderer *self, int whichBone, float *pos);
void entity_state_Copy(entity_state_t *dst, const entity_state_t *src);
cl_entity_t *cl_entity_Copy(cl_entity_t *dst, const cl_entity_t *src);

/* 192A70: CGameStudioModelRenderer__StudioDrawPlayer */
int CGameStudioModelRenderer__StudioDrawPlayer(CGameStudioModelRenderer *self, int flags, entity_state_t *pplayer)
{
    alight_t lighting;
    vec3_t dir;
    int modelindex;
    self->m_pCurrentEntity = IClientStudio.GetCurrentEntity();
    IClientStudio.GetTimes(&self->m_nFrameCount, &self->m_clTime, &self->m_clOldTime);
    IClientStudio.GetViewInfo(self->m_vRenderOrigin, self->m_vUp, self->m_vRight, self->m_vNormal);
    IClientStudio.GetAliasScale(&self->m_fSoftwareXScale, &self->m_fSoftwareYScale);
    self->m_nPlayerIndex = pplayer->number - 1;
    int index = self->m_nPlayerIndex;
    if (index < 0 || index >= gEngfuncs.GetMaxClients())
        return 0;
    if (cl_minmodels && cl_minmodels->value != 0) {   /* all players of a team look the same (the PC version has another model for the VIP) */
        int team = g_PlayerExtraInfo[pplayer->number].teamnumber;
        self->m_pRenderModel = team == TERRORIST || team == CT ? gEngfuncs.CL_LoadModel(g_pszPlayerModels[team], &modelindex) : NULL;
    } else
        self->m_pRenderModel = IClientStudio.SetupPlayerModel(index);
    if (!self->m_pRenderModel)
        return 0;
    self->m_pStudioHeader = IClientStudio.Mod_Extradata(self->m_pRenderModel);
    IClientStudio.StudioSetHeader(self->m_pStudioHeader);
    IClientStudio.SetRenderModel(self->m_pRenderModel);
    if (self->m_pCurrentEntity->curstate.sequence >= self->m_pStudioHeader->numseq)
        self->m_pCurrentEntity->curstate.sequence = 0;
    if (pplayer->sequence >= self->m_pStudioHeader->numseq)
        pplayer->sequence = 0;
    if (self->m_pCurrentEntity->curstate.gaitsequence >= self->m_pStudioHeader->numseq)
        self->m_pCurrentEntity->curstate.gaitsequence = 0;
    if (pplayer->gaitsequence >= self->m_pStudioHeader->numseq)
        pplayer->gaitsequence = 0;
    if (pplayer->gaitsequence) {
        vec3_t orig_angles;
        self->m_pPlayerInfo = IClientStudio.PlayerInfo(self->m_nPlayerIndex);
        VectorCopy(self->m_pCurrentEntity->angles, orig_angles);
        V_CStudioModelRenderer_StudioProcessGait(self, pplayer);
        self->m_pPlayerInfo->gaitsequence = pplayer->gaitsequence;
        self->m_pPlayerInfo = NULL;
        V_CStudioModelRenderer_StudioSetUpTransform(self, 0);
        VectorCopy(orig_angles, self->m_pCurrentEntity->angles);
    } else {
        cl_entity_t *ent = self->m_pCurrentEntity;
        for (int i = 0; i < 4; i++)
            ent->curstate.controller[i] = 127;
        memcpy(ent->latched.prevcontroller, ent->curstate.controller, 4);
        self->m_pPlayerInfo = IClientStudio.PlayerInfo(self->m_nPlayerIndex);
        V_CStudioModelRenderer_CalculatePitchBlend(self, pplayer);
        V_CStudioModelRenderer_CalculateYawBlend(self, pplayer);
        self->m_pPlayerInfo->gaitsequence = 0;
        V_CStudioModelRenderer_StudioSetUpTransform(self, 0);
    }
    if (flags & STUDIO_RENDER) {
        if (!IClientStudio.StudioCheckBBox())   /* does the bounding box let us trivially reject? */
            return 0;
        (*self->m_pModelsDrawn)++;
        (*self->m_pStudioModelCount)++;      /* render data cache cookie */
        if (!self->m_pStudioHeader->numbodyparts)
            return 1;
    }
    self->m_pPlayerInfo = IClientStudio.PlayerInfo(self->m_nPlayerIndex);
    V_CStudioModelRenderer_StudioSetupBones(self);
    V_CStudioModelRenderer_StudioSaveBones(self);
    self->m_pPlayerInfo->renderframe = self->m_nFrameCount;
    self->m_pPlayerInfo = NULL;
    /* the attachments of the body, unless those of the weapon will be used */
    if (flags & STUDIO_EVENTS && (!(flags & STUDIO_RENDER) || !pplayer->weaponmodel || !(WeaponHasAttachments(pplayer) & 0xFF))) {
        V_CStudioModelRenderer_StudioCalcAttachments(self);
        IClientStudio.StudioClientEvents();
        if (self->m_pCurrentEntity->index > 0) {   /* copy the attachments into the global entity array */
            cl_entity_t *ent = gEngfuncs.GetEntityByIndex(self->m_pCurrentEntity->index);
            memcpy(ent->attachment, self->m_pCurrentEntity->attachment, sizeof(vec3_t) * 4);
        }
    }
    if (flags & STUDIO_RENDER) {
        lighting.plightvec = dir;
        IClientStudio.StudioDynamicLight(self->m_pCurrentEntity, &lighting);
        IClientStudio.StudioEntityLight(&lighting);
        if (lighting.ambientlight < g_flMinPlayerLight)
            lighting.ambientlight = (int)g_flMinPlayerLight;
        if (lighting.shadelight < g_flMinPlayerLight)
            lighting.shadelight = (int)g_flMinPlayerLight;
        IClientStudio.StudioSetupLighting(&lighting);   /* model and frame independent */
        self->m_pPlayerInfo = IClientStudio.PlayerInfo(self->m_nPlayerIndex);
        self->m_nTopColor = self->m_pPlayerInfo->topcolor;
        if (self->m_nTopColor < 0)
            self->m_nTopColor = 0;
        if (self->m_nTopColor > 360)
            self->m_nTopColor = 360;
        self->m_nBottomColor = self->m_pPlayerInfo->bottomcolor;
        if (self->m_nBottomColor < 0)
            self->m_nBottomColor = 0;
        if (self->m_nBottomColor > 360)
            self->m_nBottomColor = 360;
        IClientStudio.StudioSetRemapColors(self->m_nTopColor, self->m_nBottomColor);
        V_CStudioModelRenderer_StudioRenderModel(self);
        self->m_pPlayerInfo = NULL;
        if (pplayer->weaponmodel) {
            cl_entity_t saveent;
            studiohdr_t *saveheader = self->m_pStudioHeader;
            cl_entity_Copy(&saveent, self->m_pCurrentEntity);
            model_t *pweaponmodel = IClientStudio.GetModelByIndex(pplayer->weaponmodel);
            self->m_pStudioHeader = IClientStudio.Mod_Extradata(pweaponmodel);
            IClientStudio.StudioSetHeader(self->m_pStudioHeader);
            V_CStudioModelRenderer_StudioMergeBones(self, pweaponmodel);
            IClientStudio.StudioSetupLighting(&lighting);
            V_CStudioModelRenderer_StudioRenderModel(self);
            V_CStudioModelRenderer_StudioCalcAttachments(self);
            if (self->m_pCurrentEntity->index > 0)
                memcpy(saveent.attachment, self->m_pCurrentEntity->attachment, sizeof(vec3_t) * self->m_pStudioHeader->numattachments);
            memcpy(self->m_pCurrentEntity, &saveent, sizeof(saveent));
            self->m_pStudioHeader = saveheader;
            IClientStudio.StudioSetHeader(saveheader);
            if (flags & STUDIO_EVENTS)
                IClientStudio.StudioClientEvents();
        }
        vec3_t shadowpos;
        if (g_flPlayerShadows != 0 && CGameStudioModelRenderer_GetPlayerBoneWorldPosition(self, BONE_PELVIS, shadowpos) & 0xFF)
            StudioDrawShadow(shadowpos, 20, self->m_iGasPuffSprite);
    }
    if (flags & STUDIO_FINISH)
        IClientStudio.StudioFinish();
    return 1;
}

/* 193390: cl_entity_Copy (the compiler's operator=: member by member, without the padding) */
cl_entity_t *cl_entity_Copy(cl_entity_t *dst, const cl_entity_t *src)
{
    dst->index = src->index;
    dst->player = src->player;
    entity_state_Copy(&dst->baseline, &src->baseline);
    entity_state_Copy(&dst->prevstate, &src->prevstate);
    entity_state_Copy(&dst->curstate, &src->curstate);
    dst->current_position = src->current_position;
    memcpy(dst->ph, src->ph, sizeof(dst->ph));
    dst->mouth = src->mouth;
    dst->latched.prevanimtime = src->latched.prevanimtime;
    dst->latched.sequencetime = src->latched.sequencetime;
    memcpy(dst->latched.prevseqblending, src->latched.prevseqblending, 2);
    VectorCopy(src->latched.prevorigin, dst->latched.prevorigin);
    VectorCopy(src->latched.prevangles, dst->latched.prevangles);
    dst->latched.prevsequence = src->latched.prevsequence;
    dst->latched.prevframe = src->latched.prevframe;
    memcpy(dst->latched.prevcontroller, src->latched.prevcontroller, 4);
    memcpy(dst->latched.prevblending, src->latched.prevblending, 2);
    dst->lastmove = src->lastmove;
    VectorCopy(src->origin, dst->origin);
    VectorCopy(src->angles, dst->angles);
    memcpy(dst->attachment, src->attachment, sizeof(dst->attachment));
    dst->trivial_accept = src->trivial_accept;
    dst->model = src->model;
    dst->efrag = src->efrag;
    dst->topnode = src->topnode;
    dst->syncbase = src->syncbase;
    dst->visframe = src->visframe;
    dst->cvFloorColor = src->cvFloorColor;
    memcpy(dst->xbox, src->xbox, sizeof(dst->xbox));
    return dst;
}

/* 193630: entity_state_Copy (the compiler's operator=) */
void entity_state_Copy(entity_state_t *dst, const entity_state_t *src) { *dst = *src; }

/* 1938F0: CGameStudioModelRenderer_CachePlayerBoneIndices */
void CGameStudioModelRenderer_CachePlayerBoneIndices(CGameStudioModelRenderer *self)
{
    if (self->m_bBonesCached)
        return;
    const mstudiobone_t *pbones = (mstudiobone_t *)((byte *)self->m_pStudioHeader + self->m_pStudioHeader->boneindex);
    for (int boneIndex = 0; boneIndex < BONE_COUNT; boneIndex++) {
        self->m_boneIndex[boneIndex] = -1;
        for (int i = 0; i < self->m_pStudioHeader->numbones; i++)
            if (FStrEq(pbones[i].name, g_pszBoneNames[boneIndex])) {
                self->m_boneIndex[boneIndex] = i;
                break;
            }
    }
    self->m_bBonesCached = TRUE;
    self->m_iGasPuffSprite = gEngfuncs.pEventAPI->EV_FindModelIndex("sprites/gas_puff_01.spr");
}

/* 1939F0: CGameStudioModelRenderer_GetPlayerBoneWorldPosition */
int CGameStudioModelRenderer_GetPlayerBoneWorldPosition(CGameStudioModelRenderer *self, int whichBone, float *pos)
{
    CGameStudioModelRenderer_CachePlayerBoneIndices(self);
    if (!self->m_bBonesCached || self->m_boneIndex[whichBone] < 0 || self->m_boneIndex[whichBone] >= self->m_pStudioHeader->numbones)
        return FALSE;
    const matrix3x4_t *bone = &self->m_rgCachedBoneTransform[self->m_boneIndex[whichBone]];
    pos[0] = (*bone)[0][3];
    pos[1] = (*bone)[1][3];
    pos[2] = (*bone)[2][3];
    return TRUE;
}

/* 193A50: CGameStudioModelRenderer_StudioFxTransform */
void CGameStudioModelRenderer_StudioFxTransform(CGameStudioModelRenderer *self, cl_entity_t *ent, matrix3x4_t transform)
{
    int i, j;
    switch (ent->curstate.renderfx) {
    case kRenderFxDistort:
    case kRenderFxHologram:
        if (!gEngfuncs.pfnRandomLong(0, 49)) {
            int axis = gEngfuncs.pfnRandomLong(0, 1);
            if (axis == 1)                   /* choose between x and z */
                axis = 2;
            float scale = gEngfuncs.pfnRandomFloat(1, 1.484f);
            for (j = 0; j < 3; j++)
                transform[axis][j] *= scale;
        } else if (!gEngfuncs.pfnRandomLong(0, 49)) {
            gEngfuncs.pfnRandomLong(0, 1);   /* an axis, unused */
            float offset = gEngfuncs.pfnRandomFloat(-10, 10);
            transform[gEngfuncs.pfnRandomLong(0, 2)][3] += offset;
        }
        break;
    case kRenderFxExplode: {                 /* the model shrinks */
        if (iRenderStateChanged) {
            iRenderStateChanged = FALSE;
            g_flStartScaleTime = self->m_clTime;
        }
        xreal flTimeDelta = (xreal)self->m_clTime - g_flStartScaleTime;
        if (flTimeDelta > 0) {
            float flScale = 0.001f;
            if (flTimeDelta <= 2.0)
                flScale = 1.0 - flTimeDelta * 0.5;
            for (i = 0; i < 3; i++)
                for (j = 0; j < 3; j++)
                    transform[i][j] *= flScale;
        }
        break;
    }
    }
}

/* 193BC0: R_StudioDrawPlayer */
int R_StudioDrawPlayer(int flags, entity_state_t *pplayer) { return CGameStudioModelRenderer_StudioDrawPlayer(&g_StudioRenderer, flags, pplayer); }

/* 193BE0: R_StudioDrawModel */
int R_StudioDrawModel(int flags) { return CStudioModelRenderer_StudioDrawModel(&g_StudioRenderer, flags); }

/* 193BF0: HUD_GetStudioModelInterface (exchange the interfaces of the engine and the client's renderer) */
int HUD_GetStudioModelInterface(int version, void **ppinterface, const client_studio_api_t *pstudio)
{
    if (version != 1)
        return 0;
    *ppinterface = g_StudioInterface;
    IClientStudio = *pstudio;
    CStudioModelRenderer_Init(&g_StudioRenderer);   /* R_StudioInit */
    return 1;
}
