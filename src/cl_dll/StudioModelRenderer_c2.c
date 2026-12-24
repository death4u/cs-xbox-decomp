/* StudioModelRenderer_c2.c: bones and drawing of the studio models (hlsdk cl_dll/StudioModelRenderer.cpp) */
#include "studio_c2.h"
#define STUDIO_PACKED_VERSION 11             /* Xbox: the rotations are quaternions, x y z in 16 bits each */
enum { STUDIO_NF_CHROME = 2, STUDIO_X = 1, STUDIO_Y = 2, STUDIO_Z = 4, STUDIO_XR = 8, STUDIO_YR = 0x10, STUDIO_ZR = 0x20, STUDIO_TYPES = 0x7FFF, STUDIO_RLOOP = 0x8000 };
enum { STUDIO_LX = 0x40, STUDIO_LY = 0x80, STUDIO_LZ = 0x100, STUDIO_LOOPING_SEQ = 1 };
enum { kRenderFxDistort = 15, kRenderFxHologram = 16, kRenderFxDeadPlayer = 17, kRenderFxExplode = 18, kRenderFxGlowShell = 19 };
enum { TRI_FRONT, TRI_NONE };
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
extern void *CStudioModelRenderer_vtbl[];
/* the static arrays of the two bone functions; the guards say which ones are constructed, the constructors do nothing */
GLOBAL(int, s_boneSetupInitialized);         /* 5C4BD0 */
GLOBAL(int, s_boneMergeInitialized);         /* 5C05C0 */
static matrix3x4_t s_bonematrices[MAXSTUDIOBONES];   /* Studio_BoneMatrices' output (main thread: the renderer) */
GLOBAL(vec3_t, s_bonepos[MAXSTUDIOBONES]); GLOBAL(vec4_t, s_boneq[MAXSTUDIOBONES]); GLOBAL(vec3_t, s_bonepos2[MAXSTUDIOBONES]); GLOBAL(vec4_t, s_boneq2[MAXSTUDIOBONES]);
GLOBAL(vec3_t, s_bonepos3[MAXSTUDIOBONES]); GLOBAL(vec4_t, s_boneq3[MAXSTUDIOBONES]); GLOBAL(vec3_t, s_bonepos4[MAXSTUDIOBONES]); GLOBAL(vec4_t, s_boneq4[MAXSTUDIOBONES]);
GLOBAL(vec3_t, s_bonepos1b[MAXSTUDIOBONES]); GLOBAL(vec4_t, s_boneq1b[MAXSTUDIOBONES]);
GLOBAL(vec3_t, s_mergepos[MAXSTUDIOBONES]); GLOBAL(vec4_t, s_mergeq[MAXSTUDIOBONES]);
GLOBAL(matrix3x4_t, viewmatrix);             /* 5CBBE4 */
GLOBAL(int, r_onlyClientDraws);              /* 551998 */
GLOBAL(cvar_t *, cl_righthand);              /* 552CB0 */
GLOBAL(int, g_iRightHandValue);              /* 552CB4: cl_righthand while the shield overrides it */
GLOBAL(bool_t, g_bHoldingShield);            /* 552BA9 */
GLOBAL(float, g_flPlayerShadows);
GLOBAL(float, r_studiomesh);                 /* 3771D8: draw the models from vertex buffers; the name is a guess */
GLOBAL(cl_entity_t *, r_currententity);      /* 6E7FA4: the engine's */
GLOBAL(const mstudiobodyparts_t *, r_pbodypart);   /* 4D2F60: the engine's, set by StudioSetupModel */
GLOBAL(short, s_iShadowSprite);              /* 5D3524 */
GLOBAL(byte, s_shadowSpriteInitialized);     /* 5D3528 */
void QuaternionMatrixZXY(const float *quaternion, matrix3x4_t matrix);
void ConcatTransforms(const matrix3x4_t in1, const matrix3x4_t in2, matrix3x4_t out);
cl_entity_t *cl_entity_Copy(cl_entity_t *dst, const cl_entity_t *src);
bool_t StudioMesh_Draw(int bodypart, int model, studiohdr_t *header);
char *strstr(const char *s, const char *what); void exit(int code);
#define V_(name) V_CStudioModelRenderer_##name
static inline const mstudiobone_t *Bones(const studiohdr_t *header) { return (const mstudiobone_t *)((const byte *)header + header->boneindex); }
static inline cl_entity_t *CurrentEntity(CGameStudioModelRenderer *self) { return self->m_pCurrentEntity; }

/* ---- quaternions of the Xbox maths library, written with SSE there ---- */
/* 1FDA38: Quaternion_Dot */
float Quaternion_Dot(const float *a, const float *b) { return (xreal)a[0] * b[0] + (xreal)a[1] * b[1] + (xreal)a[2] * b[2] + (xreal)a[3] * b[3]; }

/* 1FDA6E: QuaternionRotationYawPitchRoll_xb - radians */
void QuaternionRotationYawPitchRoll_xb(float *quaternion, float yaw, float pitch, float roll)
{
    float sy = sinl((xreal)yaw * 0.5f), cy = cosl((xreal)yaw * 0.5f), sp = sinl((xreal)pitch * 0.5f), cp = cosl((xreal)pitch * 0.5f), sr = sinl((xreal)roll * 0.5f), cr = cosl((xreal)roll * 0.5f);

    quaternion[0] = (xreal)cy * sp * cr + (xreal)sy * cp * sr;
    quaternion[1] = (xreal)sy * cp * cr - (xreal)cy * sp * sr;
    quaternion[2] = (xreal)cy * cp * sr - (xreal)sy * sp * cr;
    quaternion[3] = (xreal)cy * cp * cr + (xreal)sy * sp * sr;
}

/* 1FDB46: QuaternionSlerp_xb */
void QuaternionSlerp_xb(float *out, const float *p, const float *q, float t)
{
    float dot = Quaternion_Dot(p, q), sclp = 1 - (xreal)t, sclq = t, omega;
    xreal sign = dot >= 0 ? 1 : -1;
    int i;

    dot = dot * sign;
    if (1 - (xreal)dot > 0.00001f) {
        xreal sinom = sqrtl(1 - (xreal)dot * dot);

        omega = atan2l(sinom, dot);
        sclp = sinl((xreal)omega * sclp) / sinom;
        sclq = sinl((xreal)omega * t) / sinom * sign;
    } else
        sclq = t * sign;
    for (i = 0; i < 4; i++)
        out[i] = (float)(p[i] * sclp) + (float)(q[i] * sclq);
}

/* 1CF450: AngleMatrix_cl */
void AngleMatrix_cl(const float *angles, matrix3x4_t matrix)
{
    xreal yaw = angles[YAW] * (M_PI / 180), pitch = angles[PITCH] * (M_PI / 180), roll = angles[ROLL] * (M_PI / 180);
    xreal sy = sinl(yaw), cy = cosl(yaw), sp = sinl(pitch);
    float cp = cosl(pitch), sr = sinl(roll), cr = cosl(roll);

    matrix[0][0] = cp * cy;
    matrix[1][0] = cp * sy;
    matrix[2][0] = -sp;
    matrix[0][1] = sr * sp * cy - cr * sy;
    matrix[1][1] = sr * sp * sy + cr * cy;
    matrix[2][1] = (xreal)sr * cp;
    matrix[0][2] = cr * sp * cy + sr * sy;
    matrix[1][2] = cr * sp * sy - sr * cy;
    matrix[2][2] = (xreal)cr * cp;
    matrix[0][3] = matrix[1][3] = matrix[2][3] = 0;
}

/* ---- set-up ---- */
/* 1CF510: CStudioModelRenderer_Init */
void CStudioModelRenderer_Init(CGameStudioModelRenderer *self)
{
    self->m_pCvarHiModels = IClientStudio.GetCvar("cl_himodels");
    self->m_pCvarDeveloper = IClientStudio.GetCvar("developer");
    self->m_pCvarDrawEntities = IClientStudio.GetCvar("r_drawentities");
    self->m_pChromeSprite = IClientStudio.GetChromeSprite();
    IClientStudio.GetModelCounters(&self->m_pStudioModelCount, &self->m_pModelsDrawn);
    self->m_pbonetransform = IClientStudio.StudioGetBoneTransform();
    self->m_plighttransform = IClientStudio.StudioGetLightTransform();
    self->m_paliastransform = IClientStudio.StudioGetAliasTransform();
    self->m_protationmatrix = IClientStudio.StudioGetRotationMatrix();
}

/* 1CF590: CStudioModelRenderer_ctor */
void *CStudioModelRenderer_ctor(void *object)
{
    CGameStudioModelRenderer *self = object;

    self->vtbl = CStudioModelRenderer_vtbl;
    self->m_fDoInterp = 1;
    self->m_fGaitEstimation = 1;
    self->m_pCurrentEntity = NULL;
    self->m_pCvarHiModels = self->m_pCvarDeveloper = self->m_pCvarDrawEntities = NULL;
    self->m_pChromeSprite = NULL;
    self->m_pStudioModelCount = self->m_pModelsDrawn = NULL;
    self->m_protationmatrix = self->m_paliastransform = self->m_pbonetransform = self->m_plighttransform = NULL;
    self->m_pStudioHeader = NULL;
    self->m_pBodyPart = self->m_pSubModel = NULL;
    self->m_pPlayerInfo = NULL;
    self->m_pRenderModel = NULL;
    return self;
}

/* 1CF5F0: CStudioModelRenderer_ScalarDeletingDtor */
void *CStudioModelRenderer_ScalarDeletingDtor(CGameStudioModelRenderer *self, int flags)
{
    self->vtbl = CStudioModelRenderer_vtbl;
    if (flags & 1)
        free(self);
    return self;
}

/* ---- animation ---- */
/* 1CF610: CStudioModelRenderer_StudioCalcBoneAdj */
void CStudioModelRenderer_StudioCalcBoneAdj(CGameStudioModelRenderer *self, float dadt, float *adj, const byte *pcontroller1, const byte *pcontroller2, int mouthopen)
{
    const mstudiobonecontroller_t *ctl = (const mstudiobonecontroller_t *)((byte *)self->m_pStudioHeader + self->m_pStudioHeader->bonecontrollerindex);
    int j;

    for (j = 0; j < self->m_pStudioHeader->numbonecontrollers; j++, ctl++) {
        int i = ctl->index;
        xreal value;

        if (i <= 3 && ctl->type & STUDIO_RLOOP) {        /* check for 360% wrapping */
            int difference = pcontroller1[i] - pcontroller2[i];

            if (difference > 128 || difference < -128) {
                int a = (pcontroller1[j] + 128) % 256, b = (pcontroller2[j] + 128) % 256;

                value = (b * (1 - (xreal)dadt) + (xreal)a * dadt - 128) * (360.0 / 256.0) + ctl->start;
            } else
                value = ((1 - (xreal)dadt) * pcontroller2[i] + (xreal)pcontroller1[i] * dadt) * (360.0 / 256.0) + ctl->start;
        } else {
            if (i <= 3) {
                value = ((1 - (xreal)dadt) * pcontroller2[i] + (xreal)pcontroller1[i] * dadt) * (1.0 / 255.0);
                if (value < 0)
                    value = 0;
            } else
                value = (mouthopen & 0xFF) / 64.0;       /* the mouth hardcoded at controller 4 */
            if (value > 1)
                value = 1;
            value = (1 - value) * ctl->start + value * ctl->end;
        }
        switch (ctl->type & STUDIO_TYPES) {
        case STUDIO_XR: case STUDIO_YR: case STUDIO_ZR: adj[j] = value * (M_PI / 180.0); break;
        case STUDIO_X: case STUDIO_Y: case STUDIO_Z: adj[j] = value; break;
        }
    }
}

/* the span of a run-length coded channel (`total` frames, `valid` of them stored) that holds frame *k; *k becomes relative to it */
static inline const mstudioanimvalue_t *FindAnimSpan(const mstudioanim_t *panim, int channel, int *k)
{
    const mstudioanimvalue_t *panimvalue = (const mstudioanimvalue_t *)((const byte *)panim + panim->offset[channel]);

    if (panimvalue->num.total < panimvalue->num.valid)
        *k = 0;                                          /* debug */
    while (panimvalue->num.total <= *k) {
        *k -= panimvalue->num.total;
        panimvalue += panimvalue->num.valid + 1;
        if (panimvalue->num.total < panimvalue->num.valid)
            *k = 0;
    }
    return panimvalue;
}

/* the values of frame k and the next one */
static inline void FindAnimValues(const mstudioanim_t *panim, int channel, int k, float *value1, float *value2)
{
    const mstudioanimvalue_t *panimvalue = FindAnimSpan(panim, channel, &k);

    if (panimvalue->num.valid > k) {
        *value1 = panimvalue[k + 1].value;
        if (panimvalue->num.valid > k + 1)
            *value2 = panimvalue[k + 2].value;
        else
            *value2 = panimvalue->num.total > k + 1 ? *value1 : panimvalue[panimvalue->num.valid + 2].value;
    } else {
        *value1 = panimvalue[panimvalue->num.valid].value;
        *value2 = panimvalue->num.total > k + 1 ? *value1 : panimvalue[panimvalue->num.valid + 2].value;
    }
}

/* 1CFA80: CStudioModelRenderer_StudioCalcBoneQuaterion */
void CStudioModelRenderer_StudioCalcBoneQuaterion(CGameStudioModelRenderer *self, int frame, float s, const mstudiobone_t *pbone, const mstudioanim_t *panim, const float *adj, float *quaternion)
{
    vec3_t angle1, angle2;
    int j;

    for (j = 0; j < 3; j++) {
        int controller = pbone->bonecontroller[j + 3];

        if (panim->offset[j + 3] == 0)
            angle2[j] = angle1[j] = pbone->value[j + 3];         /* default */
        else {
            FindAnimValues(panim, j + 3, frame, &angle1[j], &angle2[j]);
            angle1[j] = (xreal)pbone->scale[j + 3] * angle1[j] + pbone->value[j + 3];
            angle2[j] = (xreal)angle2[j] * pbone->scale[j + 3] + pbone->value[j + 3];
        }
        if (controller != -1) {
            angle1[j] += adj[controller];
            angle2[j] += adj[controller];
        }
    }
    if (angle1[0] != angle2[0] || angle1[1] != angle2[1] || angle1[2] != angle2[2]) {
        vec4_t quaternion1, quaternion2;

        QuaternionRotationYawPitchRoll_xb(quaternion1, angle1[2], angle1[1], angle1[0]);
        QuaternionRotationYawPitchRoll_xb(quaternion2, angle2[2], angle2[1], angle2[0]);
        QuaternionSlerp_xb(quaternion, quaternion1, quaternion2, s);
    } else
        QuaternionRotationYawPitchRoll_xb(quaternion, angle1[2], angle1[1], angle1[0]);
}

static inline void UnpackQuaternion(const float *packed, float *quaternion)
{
    int i;

    for (i = 0; i < 3; i++)
        quaternion[i] = packed[i] * 3.05185094e-05f;     /* 1 / 32767 */
    quaternion[3] = sqrtl(1 - (xreal)quaternion[0] * quaternion[0] - (xreal)quaternion[1] * quaternion[1] - (xreal)quaternion[2] * quaternion[2]);
}

/* 1CF820: CStudioModelRenderer_StudioCalcBoneQuaterionPacked - the same for models of version 11 */
void CStudioModelRenderer_StudioCalcBoneQuaterionPacked(CGameStudioModelRenderer *self, int frame, float s, const mstudiobone_t *pbone, const mstudioanim_t *panim, const float *adj, float *quaternion)
{
    vec3_t packed1, packed2;
    int j;

    for (j = 0; j < 3; j++) {
        if (panim->offset[j + 3] == 0)
            packed2[j] = packed1[j] = pbone->value[j + 3];
        else
            FindAnimValues(panim, j + 3, frame, &packed1[j], &packed2[j]);
    }
    if ((packed1[0] != packed2[0] || packed1[1] != packed2[1] || packed1[2] != packed2[2]) && s != 0) {
        vec4_t quaternion1, quaternion2;

        UnpackQuaternion(packed1, quaternion1);
        UnpackQuaternion(packed2, quaternion2);
        QuaternionSlerp_xb(quaternion, quaternion1, quaternion2, s);
    } else
        UnpackQuaternion(packed1, quaternion);
}

/* 1CFC40: CStudioModelRenderer_StudioCalcBonePosition */
void CStudioModelRenderer_StudioCalcBonePosition(CGameStudioModelRenderer *self, int frame, float s, const mstudiobone_t *pbone, const mstudioanim_t *panim, const float *adj, float *position)
{
    int j;

    for (j = 0; j < 3; j++) {
        position[j] = pbone->value[j];
        if (panim->offset[j] != 0) {
            int k = frame, valid;
            const mstudioanimvalue_t *panimvalue = FindAnimSpan(panim, j, &k);
            xreal value;

            valid = panimvalue->num.valid;
            if (valid > k) {                             /* if we're inside the span */
                value = panimvalue[k + 1].value;
                if (valid > k + 1)                       /* and there's more data in the span */
                    value = value * (1 - (xreal)s) + (xreal)s * panimvalue[k + 2].value;
            } else {
                value = panimvalue[valid].value;
                if (panimvalue->num.total <= k + 1)      /* are we at the end of the repeating values section and there's another section with data? */
                    value = value * (1 - (xreal)s) + (xreal)s * panimvalue[valid + 2].value;
            }
            position[j] += value * pbone->scale[j];
        }
        if (pbone->bonecontroller[j] != -1 && adj)
            position[j] += adj[pbone->bonecontroller[j]];
    }
}

/* the bones [begin, end) of StudioSlerpBones: each writes only its own quat1[i] and position1[i] */
typedef struct { vec4_t *quat1; vec3_t *position1; vec4_t *quat2; vec3_t *position2; float s, s1; } slerpbones_t;
static inline void SlerpBones_Range(const slerpbones_t *c, int begin, int end)
{
    int i, j;
    for (i = begin; i < end; i++) {
        vec4_t blended;

        QuaternionSlerp_xb(blended, c->quat1[i], c->quat2[i], c->s);
        memcpy(c->quat1[i], blended, sizeof(vec4_t));
        for (j = 0; j < 3; j++)
            c->position1[i][j] = (xreal)c->position1[i][j] * c->s1 + (xreal)c->position2[i][j] * c->s;
    }
}
#ifdef PLATFORM_VITA
#include "plat_jobs.h"
static void SlerpBones_Job(void *ctx, int begin, int end) { SlerpBones_Range(ctx, begin, end); }
#endif

/* 1CFD80: CStudioModelRenderer_StudioSlerpBones */
void CStudioModelRenderer_StudioSlerpBones(CGameStudioModelRenderer *self, vec4_t *quat1, vec3_t *position1, vec4_t *quat2, vec3_t *position2, float s)
{
    float s1;

    if (s < 0)
        s = 0;
    else if (s > 1)
        s = 1;
    s1 = 1 - (xreal)s;
    {
        slerpbones_t c = { quat1, position1, quat2, position2, s, s1 };
#ifdef PLATFORM_VITA
        plat_jobs_for(self->m_pStudioHeader->numbones, SlerpBones_Job, &c);   /* the bones in parallel (docs/jobs.md) */
#else
        SlerpBones_Range(&c, 0, self->m_pStudioHeader->numbones);
#endif
    }
}

/* 1CFEA0: CStudioModelRenderer_StudioGetAnim - the animation of a sequence; the file of its group is loaded when it is needed */
mstudioanim_t *CStudioModelRenderer_StudioGetAnim(CGameStudioModelRenderer *self, model_t *model, const mstudioseqdesc_t *pseqdesc)
{
    mstudioseqgroup_t *pseqgroup = (mstudioseqgroup_t *)((byte *)self->m_pStudioHeader + self->m_pStudioHeader->seqgroupindex) + pseqdesc->seqgroup;
    cache_user_t **groups, *sequences;

    if (pseqdesc->seqgroup == 0)
        return (mstudioanim_t *)((byte *)self->m_pStudioHeader + pseqgroup->data + pseqdesc->animindex);
    groups = (cache_user_t **)((byte *)model + 0x7C);    /* model_t.submodels */
    sequences = *groups;
    if (!sequences) {
        sequences = IClientStudio.Mem_Calloc(16, sizeof(cache_user_t));      /* UNDONE: leak! */
        *groups = sequences;
    }
    if (!IClientStudio.Cache_Check(&sequences[pseqdesc->seqgroup])) {
        gEngfuncs.Con_DPrintf("loading %s\n", pseqgroup->name);
        IClientStudio.LoadCacheFile(pseqgroup->name, &sequences[pseqdesc->seqgroup]);
    }
    return (mstudioanim_t *)((byte *)sequences[pseqdesc->seqgroup].data + pseqdesc->animindex);
}

/* 1CFF40: CStudioModelRenderer_StudioPlayerBlend - look up and down */
void CStudioModelRenderer_StudioPlayerBlend(CGameStudioModelRenderer *self, const mstudioseqdesc_t *pseqdesc, int *pBlend, float *pPitch)
{
    float blend;

    *pBlend = (int)(*pPitch * 3);                        /* calc up/down pointing */
    blend = *pBlend;
    if (blend < pseqdesc->blendstart[0]) {
        *pPitch -= pseqdesc->blendstart[0] * (1 / 3.0);
        *pBlend = 0;
    } else if (blend > pseqdesc->blendend[0]) {
        *pPitch -= pseqdesc->blendend[0] * (1 / 3.0);
        *pBlend = 255;
    } else {
        if ((xreal)pseqdesc->blendend[0] - pseqdesc->blendstart[0] < 0.1)    /* catch qc error */
            *pBlend = 127;
        else
            *pBlend = (int)(((xreal)blend - pseqdesc->blendstart[0]) * 255 / ((xreal)pseqdesc->blendend[0] - pseqdesc->blendstart[0]));
        *pPitch = 0;
    }
}

/* 1D0020: CStudioModelRenderer_StudioSetUpTransform */
void CStudioModelRenderer_StudioSetUpTransform(CGameStudioModelRenderer *self, int trivial_accept)
{
    cl_entity_t *ent = self->m_pCurrentEntity;
    vec3_t angles, modelpos;
    int i;

    VectorCopy(ent->origin, modelpos);
    VectorCopy(ent->curstate.angles, angles);
    if (ent->curstate.movetype)
        VectorCopy(ent->angles, angles);
    angles[PITCH] = -angles[PITCH];
    AngleMatrix_cl(angles, *self->m_protationmatrix);
    if (!IClientStudio.IsHardware()) {
        VectorCopy(self->m_vRight, viewmatrix[0]);
        for (i = 0; i < 3; i++)
            viewmatrix[1][i] = -self->m_vUp[i];
        VectorCopy(self->m_vNormal, viewmatrix[2]);
        for (i = 0; i < 3; i++)
            (*self->m_protationmatrix)[i][3] = modelpos[i] - self->m_vRenderOrigin[i];
        ConcatTransforms(viewmatrix, *self->m_protationmatrix, *self->m_paliastransform);
        if (trivial_accept)                              /* scale up to software screen coordinates */
            for (i = 0; i < 4; i++) {
                (*self->m_paliastransform)[0][i] *= self->m_fSoftwareXScale * (1.0 / (0x8000 * 65536.0));
                (*self->m_paliastransform)[1][i] *= self->m_fSoftwareYScale * (1.0 / (0x8000 * 65536.0));
                (*self->m_paliastransform)[2][i] *= 1.0 / (0x8000 * 65536.0);
            }
    }
    for (i = 0; i < 3; i++)
        (*self->m_protationmatrix)[i][3] = modelpos[i];
}

/* 1D02D0: CStudioModelRenderer_StudioEstimateInterpolant */
float CStudioModelRenderer_StudioEstimateInterpolant(CGameStudioModelRenderer *self)
{
    cl_entity_t *ent = self->m_pCurrentEntity;
    xreal dadt = 1;

    if (self->m_fDoInterp && ent->curstate.animtime >= ent->latched.prevanimtime + 0.01) {
        dadt = (self->m_clTime - ent->curstate.animtime) * 10.0;
        if (dadt > 2.0)
            dadt = 2;
    }
    return dadt;
}

/* one bone of StudioCalcRotations: its quaternion and position from the animation (reads only the model and the
 * animation; writes only quaternions[i] and positions[i]) */
typedef struct {
    CGameStudioModelRenderer *self;
    vec3_t *positions;
    vec4_t *quaternions;
    const mstudiobone_t *pbone;
    const mstudioanim_t *panim;
    const float *adj;
    float s;
    int frame, packed;
} calcrot_t;
static inline void CalcRotations_Bones(const calcrot_t *c, int begin, int end)
{
    int i;
    for (i = begin; i < end; i++) {
        if (c->packed)
            V_(StudioCalcBoneQuaterionPacked)(c->self, c->frame, c->s, (void *)(c->pbone + i), (void *)(c->panim + i), c->adj, c->quaternions[i]);
        else
            V_(StudioCalcBoneQuaterion)(c->self, c->frame, c->s, (void *)(c->pbone + i), (void *)(c->panim + i), c->adj, c->quaternions[i]);
        V_(StudioCalcBonePosition)(c->self, c->frame, c->s, (void *)(c->pbone + i), (void *)(c->panim + i), c->adj, c->positions[i]);
    }
}
#ifdef PLATFORM_VITA
#include "plat_jobs.h"
/* the bones of one sequence in parallel: the main thread and the job workers on cores 1 and 2 (docs/jobs.md) */
static void CalcRotations_Job(void *ctx, int begin, int end) { CalcRotations_Bones(ctx, begin, end); }
#endif

/* the first half of the bone-matrix loops of StudioSetupBones (both renderers): each bone's quaternion and position as
 * a matrix, out[i] only (the parent concat that follows stays serial, in bone order) */
typedef struct { const vec4_t *q; const vec3_t *pos; matrix3x4_t *out; } bonemats_t;
static inline void BoneMatrices_Range(const bonemats_t *c, int begin, int end)
{
    int i, j;
    for (i = begin; i < end; i++) {
        QuaternionMatrixZXY(c->q[i], c->out[i]);
        for (j = 0; j < 3; j++)
            c->out[i][j][3] = c->pos[i][j];
    }
}
#ifdef PLATFORM_VITA
static void BoneMatrices_Job(void *ctx, int begin, int end) { BoneMatrices_Range(ctx, begin, end); }
#endif
void Studio_BoneMatrices(const vec4_t *q, const vec3_t *pos, int n, matrix3x4_t *out)
{
    bonemats_t c = { q, pos, out };
#ifdef PLATFORM_VITA
    plat_jobs_for(n, BoneMatrices_Job, &c);                  /* docs/jobs.md */
#else
    BoneMatrices_Range(&c, 0, n);
#endif
}

/* 1D0330: CStudioModelRenderer_StudioCalcRotations */
void CStudioModelRenderer_StudioCalcRotations(CGameStudioModelRenderer *self, vec3_t *positions, vec4_t *quaternions, const mstudioseqdesc_t *pseqdesc, const mstudioanim_t *panim, float f)
{
    cl_entity_t *ent = self->m_pCurrentEntity;
    const mstudiobone_t *pbone;
    float adj[4], s, dadt;
    xreal move;
    int frame;

    if (f > pseqdesc->numframes - 1)
        f = 0;                                           /* bah, fix this bug with changing sequences too fast */
    else if (f < -0.01)
        f = -0.01f;                                      /* BUG: large negative values make the animation run backwards */
    frame = (int)f;
    dadt = V_(StudioEstimateInterpolant)(self);
    s = f - frame;
    pbone = Bones(self->m_pStudioHeader);
    V_(StudioCalcBoneAdj)(self, dadt, adj, ent->curstate.controller, ent->latched.prevcontroller, ent->mouth.mouthopen);
    {
        calcrot_t c = { self, positions, quaternions, pbone, panim, adj, s, frame, self->m_pStudioHeader->version == STUDIO_PACKED_VERSION };
#ifdef PLATFORM_VITA
        plat_jobs_for(self->m_pStudioHeader->numbones, CalcRotations_Job, &c);
#else
        CalcRotations_Bones(&c, 0, self->m_pStudioHeader->numbones);
#endif
    }
    if (pseqdesc->motiontype & STUDIO_X)
        positions[pseqdesc->motionbone][0] = 0;
    if (pseqdesc->motiontype & STUDIO_Y)
        positions[pseqdesc->motionbone][1] = 0;
    if (pseqdesc->motiontype & STUDIO_Z)
        positions[pseqdesc->motionbone][2] = 0;
    move = 0 * ((1.0 - (f - (int)f)) / pseqdesc->numframes) * self->m_pCurrentEntity->curstate.framerate;
    if (pseqdesc->motiontype & STUDIO_LX)
        positions[pseqdesc->motionbone][0] += move * pseqdesc->linearmovement[0];
    if (pseqdesc->motiontype & STUDIO_LY)
        positions[pseqdesc->motionbone][1] += move * pseqdesc->linearmovement[1];
    if (pseqdesc->motiontype & STUDIO_LZ)
        positions[pseqdesc->motionbone][2] += move * pseqdesc->linearmovement[2];
}

/* 1D0540: CStudioModelRenderer_StudioFxTransform */
void CStudioModelRenderer_StudioFxTransform(CGameStudioModelRenderer *self, cl_entity_t *ent, matrix3x4_t transform)
{
    xreal scale;
    int axis, i;

    switch (ent->curstate.renderfx) {
    case kRenderFxDistort:
    case kRenderFxHologram:
        if (gEngfuncs.pfnRandomLong(0, 49) == 0) {
            axis = gEngfuncs.pfnRandomLong(0, 1);
            if (axis == 1)                               /* choose between x and z */
                axis = 2;
            scale = gEngfuncs.pfnRandomFloat(1, 1.484f);
            for (i = 0; i < 3; i++)
                transform[axis][i] *= scale;
        } else if (gEngfuncs.pfnRandomLong(0, 49) == 0) {
            float offset;

            gEngfuncs.pfnRandomLong(0, 1);
            offset = gEngfuncs.pfnRandomFloat(-10, 10);
            transform[gEngfuncs.pfnRandomLong(0, 2)][3] += offset;
        }
        break;
    case kRenderFxExplode:
        scale = 1.0 + (self->m_clTime - ent->curstate.animtime) * 10.0;
        if (scale > 2)                                   /* don't blow up more than 200% */
            scale = 2;
        transform[0][1] *= scale;
        transform[1][1] *= scale;
        transform[2][1] *= scale;
        break;
    }
}

/* 1D0660: CStudioModelRenderer_StudioEstimateFrame */
xreal CStudioModelRenderer_StudioEstimateFrame(CGameStudioModelRenderer *self, const mstudioseqdesc_t *pseqdesc)
{
    const cl_entity_t *ent = self->m_pCurrentEntity;
    int numframes = pseqdesc->numframes;
    xreal dfdt = 0, f = 0;

    if (self->m_fDoInterp && !(ent->curstate.animtime > self->m_clTime))
        dfdt = ((xreal)self->m_clTime - ent->curstate.animtime) * ent->curstate.framerate * pseqdesc->fps;
    if (numframes > 1)
        f = (xreal)(numframes - 1) * ent->curstate.frame * (1 / 256.0);
    f += dfdt;
    if (pseqdesc->flags & STUDIO_LOOPING) {
        if (numframes > 1)
            f -= (int)(f / (numframes - 1)) * (numframes - 1);
        if (f < 0)
            f += numframes - 1;
    } else {
        double last = numframes - 1.001;

        if (f >= last)
            f = last;
        if (f < 0)
            f = 0;
    }
    return f;
}

/* one blend of the current animation: position and rotation of all bones for the panim-th set of the sequence */
#define BLEND(set) (panim + (set) * self->m_pStudioHeader->numbones)

/* 1D0760: CStudioModelRenderer_StudioSetupBones */
void CStudioModelRenderer_StudioSetupBones(CGameStudioModelRenderer *self)
{
    const mstudiobone_t *pbones;
    mstudioseqdesc_t *pseqdesc;
    mstudioanim_t *panim;
    cl_entity_t *ent;
    bool_t isViewModel;
    float f;
    int i, j;

    for (i = 0; i < 4; i++)
        if (!(s_boneSetupInitialized & 1 << i))
            s_boneSetupInitialized |= 1 << i;
    if (CurrentEntity(self)->curstate.sequence >= self->m_pStudioHeader->numseq)
        CurrentEntity(self)->curstate.sequence = 0;
    pseqdesc = SequenceDesc(self->m_pStudioHeader, CurrentEntity(self)->curstate.sequence);
    {
        double frame = V_(StudioEstimateFrame)(self, pseqdesc);

        panim = V_(StudioGetAnim)(self, self->m_pRenderModel, pseqdesc);
        f = frame;
    }
    V_(StudioCalcRotations)(self, s_bonepos, s_boneq, pseqdesc, panim, f);
    if (pseqdesc->numblends > 1) {
        float dadt, s;
        double prev;

        V_(StudioCalcRotations)(self, s_bonepos2, s_boneq2, pseqdesc, BLEND(1), f);
        dadt = V_(StudioEstimateInterpolant)(self);
        prev = 1.0 - dadt;
        ent = CurrentEntity(self);
        s = (ent->curstate.blending[0] * (xreal)dadt + ent->latched.prevblending[0] * prev) * (1 / 255.0);
        V_(StudioSlerpBones)(self, s_boneq, s_bonepos, s_boneq2, s_bonepos2, s);
        if (pseqdesc->numblends == 4) {
            V_(StudioCalcRotations)(self, s_bonepos3, s_boneq3, pseqdesc, BLEND(2), f);
            V_(StudioCalcRotations)(self, s_bonepos4, s_boneq4, pseqdesc, BLEND(3), f);
            ent = CurrentEntity(self);
            s = (ent->curstate.blending[0] * (xreal)dadt + ent->latched.prevblending[0] * prev) * (1 / 255.0);
            V_(StudioSlerpBones)(self, s_boneq3, s_bonepos3, s_boneq4, s_bonepos4, s);
            ent = CurrentEntity(self);
            s = (ent->curstate.blending[1] * (xreal)dadt + ent->latched.prevblending[1] * prev) * (1 / 255.0);
            V_(StudioSlerpBones)(self, s_boneq, s_bonepos, s_boneq3, s_bonepos3, s);
        }
    }

    ent = CurrentEntity(self);
    if (self->m_fDoInterp && ent->latched.sequencetime != 0 && ent->latched.sequencetime + 0.2 > self->m_clTime && ent->latched.prevsequence < self->m_pStudioHeader->numseq) {
        /* blend from last sequence */
        if (!(s_boneSetupInitialized & 0x10))
            s_boneSetupInitialized |= 0x10;
        pseqdesc = SequenceDesc(self->m_pStudioHeader, ent->latched.prevsequence);
        panim = V_(StudioGetAnim)(self, self->m_pRenderModel, pseqdesc);
        /* clip prevframe */
        V_(StudioCalcRotations)(self, s_bonepos1b, s_boneq1b, pseqdesc, panim, CurrentEntity(self)->latched.prevframe);
        if (pseqdesc->numblends > 1) {
            V_(StudioCalcRotations)(self, s_bonepos2, s_boneq2, pseqdesc, BLEND(1), CurrentEntity(self)->latched.prevframe);
            V_(StudioSlerpBones)(self, s_boneq1b, s_bonepos1b, s_boneq2, s_bonepos2, CurrentEntity(self)->latched.prevseqblending[0] * (1 / 255.0));
            if (pseqdesc->numblends == 4) {
                V_(StudioCalcRotations)(self, s_bonepos3, s_boneq3, pseqdesc, BLEND(2), CurrentEntity(self)->latched.prevframe);
                V_(StudioCalcRotations)(self, s_bonepos4, s_boneq4, pseqdesc, BLEND(3), CurrentEntity(self)->latched.prevframe);
                V_(StudioSlerpBones)(self, s_boneq3, s_bonepos3, s_boneq4, s_bonepos4, CurrentEntity(self)->latched.prevseqblending[0] * (1 / 255.0));
                V_(StudioSlerpBones)(self, s_boneq1b, s_bonepos1b, s_boneq3, s_bonepos3, CurrentEntity(self)->latched.prevseqblending[1] * (1 / 255.0));
            }
        }
        V_(StudioSlerpBones)(self, s_boneq, s_bonepos, s_boneq1b, s_bonepos1b, 1.0 - ((xreal)self->m_clTime - CurrentEntity(self)->latched.sequencetime) * 5.0);
    } else
        ent->latched.prevframe = f;

    pbones = Bones(self->m_pStudioHeader);
    if (self->m_pPlayerInfo && self->m_pPlayerInfo->gaitsequence != 0) {     /* calc gait animation */
        pseqdesc = SequenceDesc(self->m_pStudioHeader, self->m_pPlayerInfo->gaitsequence);
        panim = V_(StudioGetAnim)(self, self->m_pRenderModel, pseqdesc);
        V_(StudioCalcRotations)(self, s_bonepos2, s_boneq2, pseqdesc, panim, self->m_pPlayerInfo->gaitframe);
        for (i = 0; i < self->m_pStudioHeader->numbones; i++) {
            if (FStrEq(pbones[i].name, "Bip01 Spine"))
                break;
            VectorCopy(s_bonepos2[i], s_bonepos[i]);
            memcpy(s_boneq[i], s_boneq2[i], sizeof(vec4_t));
        }
    }

    ent = gEngfuncs.GetViewModel();
    isViewModel = ent && ent == self->m_pCurrentEntity;
    Studio_BoneMatrices(s_boneq, s_bonepos, self->m_pStudioHeader->numbones, s_bonematrices);
    for (i = 0; i < self->m_pStudioHeader->numbones; i++) {
        int parent = pbones[i].parent;
        matrix3x4_t bonematrix;

        memcpy(bonematrix, s_bonematrices[i], sizeof(matrix3x4_t));
        if (parent == -1) {
            if (cl_righthand && cl_righthand->value > 0 && isViewModel == TRUE && IClientStudio.IsHardware())
                for (j = 0; j < 4; j++)                  /* the weapon in the other hand: mirrored */
                    bonematrix[1][j] = -bonematrix[1][j];
            if (IClientStudio.IsHardware()) {
                ConcatTransforms(*self->m_protationmatrix, bonematrix, self->m_pbonetransform[i]);
                memcpy(self->m_plighttransform[i], self->m_pbonetransform[i], sizeof(matrix3x4_t));      /* MatrixCopy should be faster... */
            } else {
                ConcatTransforms(*self->m_paliastransform, bonematrix, self->m_pbonetransform[i]);
                ConcatTransforms(*self->m_protationmatrix, bonematrix, self->m_plighttransform[i]);
            }
            V_(StudioFxTransform)(self, self->m_pCurrentEntity, self->m_pbonetransform[i]);      /* apply client-side effects to the transformation matrix */
        } else {
            ConcatTransforms(self->m_pbonetransform[parent], bonematrix, self->m_pbonetransform[i]);
            ConcatTransforms(self->m_plighttransform[parent], bonematrix, self->m_plighttransform[i]);
        }
    }
}

/* 1D0F20: CStudioModelRenderer_StudioSaveBones */
void CStudioModelRenderer_StudioSaveBones(CGameStudioModelRenderer *self)
{
    const mstudiobone_t *pbones = Bones(self->m_pStudioHeader);
    int i;

    self->m_nCachedBones = self->m_pStudioHeader->numbones;
    for (i = 0; i < self->m_pStudioHeader->numbones; i++) {
        strcpy_(self->m_nCachedBoneNames[i], pbones[i].name);
        memcpy(self->m_rgCachedBoneTransform[i], self->m_pbonetransform[i], sizeof(matrix3x4_t));
        memcpy(self->m_rgCachedLightTransform[i], self->m_plighttransform[i], sizeof(matrix3x4_t));
    }
}

/* 1D0FD0: CStudioModelRenderer_StudioMergeBones - bones that the owner has too move with the owner's */
void CStudioModelRenderer_StudioMergeBones(CGameStudioModelRenderer *self, model_t *m_pSubModel)
{
    const mstudiobone_t *pbones;
    mstudioseqdesc_t *pseqdesc;
    mstudioanim_t *panim;
    double f;
    int i, j;

    if (!(s_boneMergeInitialized & 1))
        s_boneMergeInitialized |= 1;
    if (CurrentEntity(self)->curstate.sequence >= self->m_pStudioHeader->numseq)
        CurrentEntity(self)->curstate.sequence = 0;
    pseqdesc = SequenceDesc(self->m_pStudioHeader, CurrentEntity(self)->curstate.sequence);
    f = V_(StudioEstimateFrame)(self, pseqdesc);
    panim = V_(StudioGetAnim)(self, m_pSubModel, pseqdesc);
    V_(StudioCalcRotations)(self, s_mergepos, s_mergeq, pseqdesc, panim, f);
    pbones = Bones(self->m_pStudioHeader);
    for (i = 0; i < self->m_pStudioHeader->numbones; i++) {
        int parent = pbones[i].parent;
        matrix3x4_t bonematrix;

        for (j = 0; j < self->m_nCachedBones; j++)
            if (stricmp(pbones[i].name, self->m_nCachedBoneNames[j]) == 0) {
                memcpy(self->m_pbonetransform[i], self->m_rgCachedBoneTransform[j], sizeof(matrix3x4_t));
                memcpy(self->m_plighttransform[i], self->m_rgCachedLightTransform[j], sizeof(matrix3x4_t));
                break;
            }
        if (j < self->m_nCachedBones)
            continue;
        QuaternionMatrixZXY(s_mergeq[i], bonematrix);
        for (j = 0; j < 3; j++)
            bonematrix[j][3] = s_mergepos[i][j];
        if (parent == -1) {
            if (IClientStudio.IsHardware()) {
                ConcatTransforms(*self->m_protationmatrix, bonematrix, self->m_pbonetransform[i]);
                memcpy(self->m_plighttransform[i], self->m_pbonetransform[i], sizeof(matrix3x4_t));
            } else {
                ConcatTransforms(*self->m_paliastransform, bonematrix, self->m_pbonetransform[i]);
                ConcatTransforms(*self->m_protationmatrix, bonematrix, self->m_plighttransform[i]);
            }
            V_(StudioFxTransform)(self, self->m_pCurrentEntity, self->m_pbonetransform[i]);
        } else {
            ConcatTransforms(self->m_pbonetransform[parent], bonematrix, self->m_pbonetransform[i]);
            ConcatTransforms(self->m_plighttransform[parent], bonematrix, self->m_plighttransform[i]);
        }
    }
}

/* 1D2460: CStudioModelRenderer_StudioCalcAttachments */
void CStudioModelRenderer_StudioCalcAttachments(CGameStudioModelRenderer *self)
{
    const mstudioattachment_t *pattachment;
    int i, j;

    if (self->m_pStudioHeader->numattachments > 4) {
        gEngfuncs.Con_DPrintf("Too many attachments on %s\n", self->m_pCurrentEntity->model);
        exit(-1);
    }
    pattachment = (const mstudioattachment_t *)((byte *)self->m_pStudioHeader + self->m_pStudioHeader->attachmentindex);
    for (i = 0; i < self->m_pStudioHeader->numattachments; i++)
        for (j = 0; j < 3; j++) {
            const float *row = self->m_plighttransform[pattachment[i].bone][j], *org = pattachment[i].org;

            self->m_pCurrentEntity->attachment[i][j] = (xreal)row[2] * org[2] + (xreal)row[1] * org[1] + (xreal)row[0] * org[0] + row[3];
        }
}

/* ---- walking ---- */
#define ONE_360TH 0.0027777778f
/* seconds since the last frame, 0 to 1 */
static inline float FrameTime(const CGameStudioModelRenderer *self)
{
    float dt = self->m_clTime - self->m_clOldTime;

    return dt < 0 ? 0 : dt > 1.0 ? 1 : dt;
}

/* 1D1AA0: CStudioModelRenderer_StudioEstimateGait */
void CStudioModelRenderer_StudioEstimateGait(CGameStudioModelRenderer *self, const entity_state_t *pplayer)
{
    player_info_t *info = self->m_pPlayerInfo;
    float dt = FrameTime(self);
    xreal est_velocity[3];
    int i;

    if (dt == 0 || info->renderframe == self->m_nFrameCount) {
        self->m_flGaitMovement = 0;
        return;
    }
    if (self->m_fGaitEstimation) {
        const float *origin = self->m_pCurrentEntity->origin;
        xreal movement;

        for (i = 0; i < 3; i++)
            est_velocity[i] = (xreal)origin[i] - info->prevgaitorigin[i];
        VectorCopy(origin, info->prevgaitorigin);
        movement = sqrtl(est_velocity[0] * est_velocity[0] + est_velocity[1] * est_velocity[1] + est_velocity[2] * est_velocity[2]);
        self->m_flGaitMovement = movement;
        if (dt <= 0 || movement / dt < 5) {
            self->m_flGaitMovement = 0;
            est_velocity[0] = 0;
            est_velocity[1] = 0;
        }
    } else {
        for (i = 0; i < 3; i++)
            est_velocity[i] = pplayer->velocity[i];
        self->m_flGaitMovement = sqrtl(est_velocity[0] * est_velocity[0] + est_velocity[1] * est_velocity[1] + est_velocity[2] * est_velocity[2]) * dt;
    }
    if (est_velocity[1] == 0 && est_velocity[0] == 0) {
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
        info->gaityaw = atan2l(est_velocity[1], est_velocity[0]) * 180 / M_PI;
        if (info->gaityaw > 180)
            info->gaityaw = 180;
        if (info->gaityaw < -180)
            info->gaityaw = -180;
    }
}

/* 1D1D20: CStudioModelRenderer_StudioProcessGait */
void CStudioModelRenderer_StudioProcessGait(CGameStudioModelRenderer *self, const entity_state_t *pplayer)
{
    cl_entity_t *ent = self->m_pCurrentEntity;
    const mstudioseqdesc_t *pseqdesc;
    player_info_t *info;
    xreal flYaw, advance;
    int iBlend, i;
    float dt;

    V_(StudioPlayerBlend)(self, SequenceDesc(self->m_pStudioHeader, ent->curstate.sequence), &iBlend, &ent->angles[PITCH]);
    ent = self->m_pCurrentEntity;
    ent->latched.prevangles[PITCH] = ent->angles[PITCH];
    ent->curstate.blending[0] = iBlend;
    ent->latched.prevblending[0] = ent->curstate.blending[0];
    ent->latched.prevseqblending[0] = ent->curstate.blending[0];
    dt = FrameTime(self);
    V_(StudioEstimateGait)(self, (void *)pplayer);
    ent = self->m_pCurrentEntity;
    info = self->m_pPlayerInfo;
    flYaw = (xreal)ent->angles[YAW] - info->gaityaw;     /* side to side turning */
    flYaw = flYaw - (int)(ONE_360TH * flYaw) * 360;
    if (flYaw < -180)
        flYaw += 360;
    if (flYaw > 180)
        flYaw -= 360;
    if (flYaw > 120) {
        info->gaityaw = info->gaityaw - 180;
        self->m_flGaitMovement = -self->m_flGaitMovement;
        flYaw -= 180;
    } else if (flYaw < -120) {
        info->gaityaw = info->gaityaw + 180;
        self->m_flGaitMovement = -self->m_flGaitMovement;
        flYaw += 180;
    }
    for (i = 0; i < 4; i++) {                            /* adjust torso */
        ent->curstate.controller[i] = (int)((flYaw * 0.25 + 30.0) * 4.25);   /* 255 / 60 */
        ent->latched.prevcontroller[i] = ent->curstate.controller[i];
    }
    ent->angles[YAW] = info->gaityaw;
    if (ent->angles[YAW] < 0)
        ent->angles[YAW] += 360;
    ent->latched.prevangles[YAW] = ent->angles[YAW];

    pseqdesc = SequenceDesc(self->m_pStudioHeader, pplayer->gaitsequence);
    if (pseqdesc->linearmovement[0] > 0)                 /* calc gait frame */
        advance = (xreal)self->m_flGaitMovement / pseqdesc->linearmovement[0] * pseqdesc->numframes;
    else
        advance = (xreal)dt * pseqdesc->fps;
    info->gaitframe = advance + info->gaitframe;
    info->gaitframe = (xreal)info->gaitframe - (int)((xreal)info->gaitframe / pseqdesc->numframes) * pseqdesc->numframes;   /* do modulo */
    if (info->gaitframe < 0)
        info->gaitframe = pseqdesc->numframes + (xreal)info->gaitframe;
}

/* ---- drawing ---- */
static inline void GetViewParameters(CGameStudioModelRenderer *self)
{
    IClientStudio.GetTimes(&self->m_nFrameCount, &self->m_clTime, &self->m_clOldTime);
    IClientStudio.GetViewInfo(self->m_vRenderOrigin, self->m_vUp, self->m_vRight, self->m_vNormal);
    IClientStudio.GetAliasScale(&self->m_fSoftwareXScale, &self->m_fSoftwareYScale);
}

static inline void CalcAttachmentsAndEvents(CGameStudioModelRenderer *self)
{
    V_(StudioCalcAttachments)(self);
    IClientStudio.StudioClientEvents();
    if (self->m_pCurrentEntity->index > 0) {             /* copy attachments into global entity array */
        cl_entity_t *ent = gEngfuncs.GetEntityByIndex(self->m_pCurrentEntity->index);

        memcpy(ent->attachment, self->m_pCurrentEntity->attachment, sizeof(vec3_t) * 4);
    }
}

/* 1D1270: CStudioModelRenderer_StudioDrawModel */
int CStudioModelRenderer_StudioDrawModel(CGameStudioModelRenderer *self, int flags)
{
    bool_t isViewModel = FALSE;
    cl_entity_t *ent;
    alight_t lighting;
    vec3_t dir;

    self->m_pCurrentEntity = IClientStudio.GetCurrentEntity();
    ent = gEngfuncs.GetViewModel();
    if (ent && ent == self->m_pCurrentEntity)
        isViewModel = TRUE;
    if (g_bHoldingShield == TRUE && isViewModel == TRUE && (flags & STUDIO_RENDER)) {    /* the shield is always in the left hand */
        g_iRightHandValue = (int)cl_righthand->value;
        cl_righthand->value = 1;
    }
    if (isViewModel == TRUE && (flags & STUDIO_RENDER) && cl_righthand->value > 0)
        gEngfuncs.pTriAPI->CullFace(TRI_NONE);           /* mirrored */
    if (gHUD.m_iFOV < 90) {                              /* no weapon while looking through a scope */
        const char *name = (const char *)self->m_pCurrentEntity->model;

        if (strstr(name, "v_awp") || strstr(name, "v_scout") || strstr(name, "v_g3sg1") || strstr(name, "v_sg550"))
            return 0;
    }
    GetViewParameters(self);
    ent = self->m_pCurrentEntity;
    if (ent->curstate.renderfx == kRenderFxDeadPlayer) { /* renderamt: whose body it is */
        int result, save_interp;
        entity_state_t deadplayer;

        if (ent->curstate.renderamt <= 0 || ent->curstate.renderamt > gEngfuncs.GetMaxClients())
            return 0;
        /* get copy of player */
        deadplayer = *IClientStudio.GetPlayerState(ent->curstate.renderamt - 1);     /* cl.frames[cl.parsecount & CL_UPDATE_MASK].playerstate[..] */
        ent = self->m_pCurrentEntity;
        /* clear weapon, movement state */
        deadplayer.number = ent->curstate.renderamt;
        deadplayer.weaponmodel = 0;
        deadplayer.gaitsequence = 0;
        deadplayer.movetype = 0;
        VectorCopy(ent->curstate.angles, deadplayer.angles);
        VectorCopy(ent->curstate.origin, deadplayer.origin);
        save_interp = self->m_fDoInterp;
        self->m_fDoInterp = 0;
        result = V_(StudioDrawPlayer)(self, flags, &deadplayer);     /* draw as though it were a player */
        self->m_fDoInterp = save_interp;
        return result;
    }

    self->m_pRenderModel = ent->model;
    self->m_pStudioHeader = IClientStudio.Mod_Extradata(self->m_pRenderModel);
    IClientStudio.StudioSetHeader(self->m_pStudioHeader);
    IClientStudio.SetRenderModel(self->m_pRenderModel);
    V_(StudioSetUpTransform)(self, 0);
    if (flags & STUDIO_RENDER) {
        if (!IClientStudio.StudioCheckBBox())            /* see if the bounding box lets us trivially reject, also sets */
            return 0;
        (*self->m_pModelsDrawn)++;
        (*self->m_pStudioModelCount)++;                  /* render data cache cookie */
        if (self->m_pStudioHeader->numbodyparts == 0)
            return 1;
    }
    if (self->m_pCurrentEntity->curstate.movetype == MOVETYPE_FOLLOW)
        V_(StudioMergeBones)(self, self->m_pRenderModel);
    else
        V_(StudioSetupBones)(self);
    V_(StudioSaveBones)(self);
    if (flags & STUDIO_EVENTS)
        CalcAttachmentsAndEvents(self);
    if (flags & STUDIO_RENDER) {
        lighting.plightvec = dir;
        IClientStudio.StudioDynamicLight(self->m_pCurrentEntity, &lighting);
        IClientStudio.StudioEntityLight(&lighting);
        IClientStudio.StudioSetupLighting(&lighting);    /* model and frame independant */
        self->m_nTopColor = self->m_pCurrentEntity->curstate.colormap & 0xFF;        /* get remap colors */
        self->m_nBottomColor = self->m_pCurrentEntity->curstate.colormap >> 8 & 0xFF;
        IClientStudio.StudioSetRemapColors(self->m_nTopColor, self->m_nBottomColor);
        V_(StudioRenderModel)(self);
    }
    if (strstr((const char *)self->m_pCurrentEntity->model, "hostage") && (flags & STUDIO_RENDER) && g_flPlayerShadows != 0) {
        vec3_t p1, p2, p3, p4;

        if (StudioFindShadow(self->m_pCurrentEntity->origin, 12, p1, p2, p3, p4)) {
            if (!(s_shadowSpriteInitialized & 1)) {
                s_shadowSpriteInitialized |= 1;
                s_iShadowSprite = gEngfuncs.pEventAPI->EV_FindModelIndex("sprites/gas_puff_01.spr");
            }
            R_DrawShadowQuad(p1, p2, p3, p4, s_iShadowSprite);
        }
    }
    if (flags & STUDIO_FINISH)
        IClientStudio.StudioFinish();
    if (isViewModel == TRUE && (flags & STUDIO_RENDER) && cl_righthand->value > 0)
        gEngfuncs.pTriAPI->CullFace(TRI_FRONT);
    if (g_bHoldingShield == TRUE && isViewModel == TRUE && (flags & STUDIO_RENDER))
        cl_righthand->value = g_iRightHandValue;
    return 1;
}

/* 1D2000: CStudioModelRenderer_StudioDrawPlayer - Counter-Strike draws its players with the subclass's version */
int CStudioModelRenderer_StudioDrawPlayer(CGameStudioModelRenderer *self, int flags, entity_state_t *pplayer)
{
    alight_t lighting;
    vec3_t dir;
    int i;

    if (r_onlyClientDraws)
        return 0;
    self->m_pCurrentEntity = IClientStudio.GetCurrentEntity();
    GetViewParameters(self);
    self->m_nPlayerIndex = pplayer->number - 1;
    if (self->m_nPlayerIndex < 0 || self->m_nPlayerIndex >= gEngfuncs.GetMaxClients())
        return 0;
    self->m_pRenderModel = IClientStudio.SetupPlayerModel(self->m_nPlayerIndex);
    if (!self->m_pRenderModel)
        return 0;
    self->m_pStudioHeader = IClientStudio.Mod_Extradata(self->m_pRenderModel);
    IClientStudio.StudioSetHeader(self->m_pStudioHeader);
    IClientStudio.SetRenderModel(self->m_pRenderModel);
    if (pplayer->gaitsequence) {
        vec3_t orig_angles;

        self->m_pPlayerInfo = IClientStudio.PlayerInfo(self->m_nPlayerIndex);
        VectorCopy(self->m_pCurrentEntity->angles, orig_angles);
        V_(StudioProcessGait)(self, pplayer);
        self->m_pPlayerInfo->gaitsequence = pplayer->gaitsequence;
        self->m_pPlayerInfo = NULL;
        V_(StudioSetUpTransform)(self, 0);
        VectorCopy(orig_angles, self->m_pCurrentEntity->angles);
    } else {
        for (i = 0; i < 4; i++) {
            self->m_pCurrentEntity->curstate.controller[i] = 127;
            self->m_pCurrentEntity->latched.prevcontroller[i] = 127;
        }
        self->m_pPlayerInfo = IClientStudio.PlayerInfo(self->m_nPlayerIndex);
        self->m_pPlayerInfo->gaitsequence = 0;
        V_(StudioSetUpTransform)(self, 0);
    }
    if (flags & STUDIO_RENDER) {
        if (!IClientStudio.StudioCheckBBox())            /* see if the bounding box lets us trivially reject, also sets */
            return 0;
        (*self->m_pModelsDrawn)++;
        (*self->m_pStudioModelCount)++;                  /* render data cache cookie */
        if (self->m_pStudioHeader->numbodyparts == 0)
            return 1;
    }
    self->m_pPlayerInfo = IClientStudio.PlayerInfo(self->m_nPlayerIndex);
    V_(StudioSetupBones)(self);
    V_(StudioSaveBones)(self);
    self->m_pPlayerInfo->renderframe = self->m_nFrameCount;
    self->m_pPlayerInfo = NULL;
    if (flags & STUDIO_EVENTS)
        CalcAttachmentsAndEvents(self);
    if (flags & STUDIO_RENDER) {
        if (self->m_pCvarHiModels->value != 0 && self->m_pRenderModel != self->m_pCurrentEntity->model)
            self->m_pCurrentEntity->curstate.body = 255; /* show highest resolution multiplayer model */
        if (!(self->m_pCvarDeveloper->value == 0 && gEngfuncs.GetMaxClients() == 1) && self->m_pRenderModel == self->m_pCurrentEntity->model)
            self->m_pCurrentEntity->curstate.body = 1;   /* force helmet */
        lighting.plightvec = dir;
        IClientStudio.StudioDynamicLight(self->m_pCurrentEntity, &lighting);
        IClientStudio.StudioEntityLight(&lighting);
        IClientStudio.StudioSetupLighting(&lighting);    /* model and frame independant */
        self->m_pPlayerInfo = IClientStudio.PlayerInfo(self->m_nPlayerIndex);
        self->m_nTopColor = self->m_pPlayerInfo->topcolor;           /* get remap colors */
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
        V_(StudioRenderModel)(self);
        self->m_pPlayerInfo = NULL;
        if (pplayer->weaponmodel) {
            cl_entity_t saveent;
            model_t *pweaponmodel;

            cl_entity_Copy(&saveent, self->m_pCurrentEntity);
            pweaponmodel = IClientStudio.GetModelByIndex(pplayer->weaponmodel);
            self->m_pStudioHeader = IClientStudio.Mod_Extradata(pweaponmodel);
            IClientStudio.StudioSetHeader(self->m_pStudioHeader);
            V_(StudioMergeBones)(self, pweaponmodel);
            IClientStudio.StudioSetupLighting(&lighting);
            V_(StudioRenderModel)(self);
            V_(StudioCalcAttachments)(self);
            *self->m_pCurrentEntity = saveent;
        }
    }
    if (flags & STUDIO_FINISH)
        IClientStudio.StudioFinish();
    return 1;
}

/* 1D2530: CStudioModelRenderer_StudioRenderModel */
void CStudioModelRenderer_StudioRenderModel(CGameStudioModelRenderer *self)
{
    IClientStudio.SetChromeOrigin();
    IClientStudio.SetForceFaceFlags(0);
    if (self->m_pCurrentEntity->curstate.renderfx != kRenderFxGlowShell) {
        V_(StudioRenderFinal)(self);
        return;
    }
    self->m_pCurrentEntity->curstate.renderfx = 0;       /* kRenderFxNone */
    V_(StudioRenderFinal)(self);
    if (!IClientStudio.IsHardware())
        gEngfuncs.pTriAPI->RenderMode(kRenderTransAdd);
    IClientStudio.SetForceFaceFlags(STUDIO_NF_CHROME);
    gEngfuncs.pTriAPI->SpriteTexture(self->m_pChromeSprite, 0);
    self->m_pCurrentEntity->curstate.renderfx = kRenderFxGlowShell;
    V_(StudioRenderFinal)(self);
    if (!IClientStudio.IsHardware())
        gEngfuncs.pTriAPI->RenderMode(kRenderNormal);
}

/* 1D27F0: CStudioModelRenderer_StudioRenderFinal */
void CStudioModelRenderer_StudioRenderFinal(CGameStudioModelRenderer *self)
{
    if (IClientStudio.IsHardware())
        V_(StudioRenderFinal_Hardware)(self);
    else
        V_(StudioRenderFinal_Software)(self);
}

/* 1D25D0: CStudioModelRenderer_StudioRenderFinal_Software */
void CStudioModelRenderer_StudioRenderFinal_Software(CGameStudioModelRenderer *self)
{
    int i;

    IClientStudio.SetupRenderer(0);                      /* note, rendermode set here has effect in SW */
    if (self->m_pCvarDrawEntities->value == 2)
        IClientStudio.StudioDrawBones();
    else if (self->m_pCvarDrawEntities->value == 3)
        IClientStudio.StudioDrawHulls();
    else
        for (i = 0; i < self->m_pStudioHeader->numbodyparts; i++) {
            IClientStudio.StudioSetupModel(i, &self->m_pBodyPart, &self->m_pSubModel);
            IClientStudio.StudioDrawPoints();
        }
    if (self->m_pCvarDrawEntities->value == 4) {
        gEngfuncs.pTriAPI->RenderMode(kRenderTransAdd);
        IClientStudio.StudioDrawHulls();
        gEngfuncs.pTriAPI->RenderMode(kRenderNormal);
    }
    if (self->m_pCvarDrawEntities->value == 5)
        IClientStudio.StudioDrawAbsBBox();
    IClientStudio.RestoreRenderer();
}

/* 1D26A0: CStudioModelRenderer_StudioRenderFinal_Hardware */
void CStudioModelRenderer_StudioRenderFinal_Hardware(CGameStudioModelRenderer *self)
{
    int i, rendermode = IClientStudio.GetForceFaceFlags() ? kRenderTransAdd : self->m_pCurrentEntity->curstate.rendermode;

    IClientStudio.SetupRenderer(rendermode);
    if (self->m_pCvarDrawEntities->value == 2)
        IClientStudio.StudioDrawBones();
    else if (self->m_pCvarDrawEntities->value == 3)
        IClientStudio.StudioDrawHulls();
    else
        for (i = 0; i < self->m_pStudioHeader->numbodyparts; i++) {
            IClientStudio.StudioSetupModel(i, &self->m_pBodyPart, &self->m_pSubModel);
            if (self->m_fDoInterp)                       /* interpolation messes up bounding boxes */
                self->m_pCurrentEntity->trivial_accept = 0;
            IClientStudio.GL_SetRenderMode(rendermode);
            if (r_studiomesh != 0 && StudioMesh_Draw(i, r_currententity->curstate.body / r_pbodypart->base % r_pbodypart->nummodels, self->m_pStudioHeader))
                continue;
            IClientStudio.StudioDrawPoints();
        }
    if (self->m_pCvarDrawEntities->value == 4) {
        gEngfuncs.pTriAPI->RenderMode(kRenderTransAdd);
        IClientStudio.StudioDrawHulls();
        gEngfuncs.pTriAPI->RenderMode(kRenderNormal);
    }
    IClientStudio.RestoreRenderer();
}
