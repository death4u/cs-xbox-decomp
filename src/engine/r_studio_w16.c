/* r_studio_w16.c - the server side of the engine's studio code (GoldSrc r_studio.c): hit box hulls of studio models
 * for traces, the cache of recent hulls, the default bone set-up, bone positions and attachments.
 * 0x08A210-0x08C400, agent w16. */
#include "r_studio_w16.h"
#include "plat_svt.h"
#ifdef PLATFORM_VITA                 /* the server thread's own copies (src/common/plat_svt_split.h, docs/server_thread.md 10) */
#include "plat_svt_split.h"
SVT_SPLIT_DEFINE(studio_hull);
SVT_SPLIT_DEFINE(studio_planes);
SVT_SPLIT_DEFINE(studio_clipnodes);
SVT_SPLIT_DEFINE(studio_hull_hitgroup);
SVT_SPLIT_DEFINE(cache_hull);
SVT_SPLIT_DEFINE(cache_planes);
SVT_SPLIT_DEFINE(cache_hull_hitgroup);
SVT_SPLIT_DEFINE(rgStudioCache);
SVT_SPLIT_DEFINE(r_cachecurrent);
SVT_SPLIT_DEFINE(nCurrentHull);
SVT_SPLIT_DEFINE(nCurrentPlane);
SVT_SPLIT_DEFINE(pstudiohdr);
SVT_SPLIT_DEFINE(rotationmatrix);
SVT_SPLIT_DEFINE(bonetransform);
SVT_SPLIT_DEFINE(r_slerp_cosom);
SVT_SPLIT_DEFINE(r_slerp_omega);
SVT_SPLIT_DEFINE(r_slerp_sinom);
SVT_SPLIT_DEFINE(r_slerp_sclp);
SVT_SPLIT_DEFINE(r_slerp_sclq);
SVT_SPLIT_DEFINE(r_boneq);
SVT_SPLIT_DEFINE(r_bonepos);
SVT_SPLIT_DEFINE(r_boneq2);
SVT_SPLIT_DEFINE(r_bonepos2);
#define studio_hull SVT_SEL(studio_hull)
#define studio_planes SVT_SEL(studio_planes)
#define studio_clipnodes SVT_SEL(studio_clipnodes)
#define studio_hull_hitgroup SVT_SEL(studio_hull_hitgroup)
#define cache_hull SVT_SEL(cache_hull)
#define cache_planes SVT_SEL(cache_planes)
#define cache_hull_hitgroup SVT_SEL(cache_hull_hitgroup)
#define rgStudioCache SVT_SEL(rgStudioCache)
#define r_cachecurrent SVT_SEL(r_cachecurrent)
#define nCurrentHull SVT_SEL(nCurrentHull)
#define nCurrentPlane SVT_SEL(nCurrentPlane)
#define pstudiohdr SVT_SEL(pstudiohdr)
#define rotationmatrix SVT_SEL(rotationmatrix)
#define bonetransform SVT_SEL(bonetransform)
#define r_slerp_cosom SVT_SEL(r_slerp_cosom)
#define r_slerp_omega SVT_SEL(r_slerp_omega)
#define r_slerp_sinom SVT_SEL(r_slerp_sinom)
#define r_slerp_sclp SVT_SEL(r_slerp_sclp)
#define r_slerp_sclq SVT_SEL(r_slerp_sclq)
#define r_boneq SVT_SEL(r_boneq)
#define r_bonepos SVT_SEL(r_bonepos)
#define r_boneq2 SVT_SEL(r_boneq2)
#define r_bonepos2 SVT_SEL(r_bonepos2)
#endif
#ifdef XREAL_X87
#define XFABS(x) __builtin_fabsl(x)
#else
#define XFABS(x) __builtin_fabs(x)
#endif

/* 08A210: SV_InitStudioHull: the clip nodes of a box (six planes), shared by all studio hulls */
void SV_InitStudioHull(void)
{
    int i, side;
    if (studio_hull[0].planes) return;
    for (i = 0; i < 6; i++) {
        studio_clipnodes[i].planenum = i;
        side = i & 1;
        studio_clipnodes[i].children[side] = CONTENTS_EMPTY;
        if (i != 5) studio_clipnodes[i].children[side ^ 1] = i + 1;
        else studio_clipnodes[i].children[side ^ 1] = CONTENTS_SOLID;
    }
    for (i = 0; i < MAX_STUDIO_HULLS; i++) {
        studio_hull[i].planes = &studio_planes[i * 6];
        studio_hull[i].clipnodes = studio_clipnodes;
        studio_hull[i].firstclipnode = 0;
        studio_hull[i].lastclipnode = 5;
    }
}

/* 08A2B0: R_CheckStudioCache: the cached hulls of the same model in the same pose, newest first */
r_studiocache_t *R_CheckStudioCache(model_t *pModel, float frame, int sequence, const float *angles, const float *origin,
                                    const float *size, const byte *controller, const byte *blending)
{
    int i, j;
    for (i = 0; i < STUDIO_CACHESIZE; i++) {
        r_studiocache_t *c = &rgStudioCache[(r_cachecurrent - i) & STUDIO_CACHEMASK];
        if (c->pModel != pModel || c->frame != frame || c->sequence != sequence) continue;
        for (j = 0; j < 3; j++)
            if (c->angles[j] != angles[j]) break;
        if (j < 3) continue;
        if (!VectorCompare(c->origin, origin) || !VectorCompare(c->size, size)) continue;
        for (j = 3; j >= 0; j--)
            if (c->controller[j] != controller[j]) break;
        if (j >= 0) continue;
        for (j = 1; j >= 0; j--)
            if (c->blending[j] != blending[j]) break;
        if (j >= 0) continue;
        return c;
    }
    return 0;
}

/* 08A390: R_AddToStudioCache (eax = origin, edx = size); flushes the whole cache when the hulls do not fit */
void R_AddToStudioCache(float frame, int sequence, const float *angles, const float *origin, const float *size,
                        const byte *controller, const byte *blending, model_t *pModel, hull_t *pHulls, int numhulls)
{
    r_studiocache_t *c;
    int i;
    if (nCurrentHull + numhulls >= MAX_STUDIO_HULLS) {      /* R_FlushStudioCache */
        for (i = 0; i < (int)(sizeof(rgStudioCache) / 4); i++) ((int *)rgStudioCache)[i] = 0;
        r_cachecurrent = 0;
        nCurrentHull = 0;
        nCurrentPlane = 0;
    }
    r_cachecurrent++;
    c = &rgStudioCache[r_cachecurrent & STUDIO_CACHEMASK];
    c->frame = frame;
    c->sequence = sequence;
    for (i = 0; i < 3; i++) ((int *)c->angles)[i] = ((const int *)angles)[i];
    for (i = 0; i < 3; i++) ((int *)c->origin)[i] = ((const int *)origin)[i];
    for (i = 0; i < 3; i++) ((int *)c->size)[i] = ((const int *)size)[i];
    for (i = 0; i < 4; i++) c->controller[i] = controller[i];
    for (i = 0; i < 2; i++) c->blending[i] = blending[i];
    c->pModel = pModel;
    c->nStartHull = nCurrentHull;
    c->nStartPlane = nCurrentPlane;
    Q_memcpy(&cache_hull[nCurrentHull], pHulls, numhulls * sizeof(hull_t));
    for (i = 0; i < numhulls * 6 * (int)sizeof(mplane_t) / 4; i++)
        ((int *)&cache_planes[nCurrentPlane])[i] = ((int *)studio_planes)[i];
    for (i = 0; i < numhulls; i++) cache_hull_hitgroup[nCurrentHull + i] = studio_hull_hitgroup[i];
    nCurrentHull += numhulls;
    c->numhulls = numhulls;
    nCurrentPlane += numhulls * 6;
}

/* a side of a hit box: column k of the bone's matrix, at distance dist from the bone's origin */
static void SV_SetStudioHullPlane(mplane_t *p, int bone, int k, float dist)
{
    matrix3x4_t *b = &bonetransform[bone];
    p->type = 5;
    p->normal[0] = (*b)[0][k];
    p->normal[1] = (*b)[1][k];
    p->normal[2] = (*b)[2][k];
    p->dist = (xreal)p->normal[2] * (*b)[2][3] + (xreal)p->normal[1] * (*b)[1][3] + (xreal)p->normal[0] * (*b)[0][3] + dist;
}

/* 08B310: Mod_HullForStudio (R_StudioHull; esi = size): one box hull per hit box, grown by size (the mover's half
 * extents); with bSkipShield == 1 hit box 21 (the shield) is left out, and its planes and the next box's slot skipped */
hull_t *Mod_HullForStudio(model_t *pModel, float frame, int sequence, const float *angles, const float *origin,
                          const float *size, const byte *pcontroller, const byte *pblending, int *pNumHulls,
                          const struct edict_s *pEdict, int bSkipShield)
{
    vec3_t angles2;
    mstudiobbox_t *pbbox;
    mplane_t *p;
    r_studiocache_t *c;
    int i, n;

    SV_InitStudioHull();
    if (r_cachestudio_value != 0.0f) {
        c = R_CheckStudioCache(pModel, frame, sequence, angles, origin, size, pcontroller, pblending);
        if (c) {
            Q_memcpy(studio_planes, &cache_planes[c->nStartPlane], c->numhulls * 6 * sizeof(mplane_t));
            Q_memcpy(studio_hull, &cache_hull[c->nStartHull], c->numhulls * sizeof(hull_t));
            Q_memcpy(studio_hull_hitgroup, &cache_hull_hitgroup[c->nStartHull], c->numhulls * sizeof(int));
            *pNumHulls = c->numhulls;
            return studio_hull;
        }
    }

    pstudiohdr = Mod_Extradata(pModel);
    angles2[0] = -angles[0];
    ((int *)angles2)[1] = ((const int *)angles)[1];
    ((int *)angles2)[2] = ((const int *)angles)[2];
    g_pSvBlendingAPI->SV_StudioSetupBones(pModel, frame, sequence, angles2, origin, pcontroller, pblending, -1, pEdict);

    pbbox = (mstudiobbox_t *)((byte *)pstudiohdr + pstudiohdr->hitboxindex);
    p = studio_planes;
    for (i = 0; i < pstudiohdr->numhitboxes; i++, p += 6) {
        if (bSkipShield == 1 && i == 21) {
            p += 6;
            continue;
        }
        studio_hull_hitgroup[i] = pbbox[i].group;
        SV_SetStudioHullPlane(&p[0], pbbox[i].bone, 0, pbbox[i].bbmax[0]);
        SV_SetStudioHullPlane(&p[1], pbbox[i].bone, 0, pbbox[i].bbmin[0]);
        SV_SetStudioHullPlane(&p[2], pbbox[i].bone, 1, pbbox[i].bbmax[1]);
        /* the original sums this one's distance in another order */
        {
            matrix3x4_t *b = &bonetransform[pbbox[i].bone];
            p[3].type = 5;
            p[3].normal[0] = (*b)[0][1];
            p[3].normal[1] = (*b)[1][1];
            p[3].normal[2] = (*b)[2][1];
            p[3].dist = (xreal)p[3].normal[0] * (*b)[0][3] + (xreal)p[3].normal[1] * (*b)[1][3]
                      + (xreal)p[3].normal[2] * (*b)[2][3] + pbbox[i].bbmin[1];
        }
        SV_SetStudioHullPlane(&p[4], pbbox[i].bone, 2, pbbox[i].bbmax[2]);
        SV_SetStudioHullPlane(&p[5], pbbox[i].bone, 2, pbbox[i].bbmin[2]);
        for (n = 0; n < 6; n += 2) {
            p[n].dist = XFABS((xreal)size[0] * p[n].normal[0]) + XFABS((xreal)p[n].normal[2] * size[2])
                      + XFABS((xreal)size[1] * p[n].normal[1]) + p[n].dist;
            p[n + 1].dist = p[n + 1].dist - (XFABS((xreal)size[0] * p[n + 1].normal[0]) + XFABS((xreal)p[n + 1].normal[2] * size[2])
                      + XFABS((xreal)size[1] * p[n + 1].normal[1]));
        }
    }
    n = pstudiohdr->numhitboxes;
    if (bSkipShield == 1) n--;
    *pNumHulls = n;
    if (r_cachestudio_value != 0.0f)
        R_AddToStudioCache(frame, sequence, angles, origin, size, pcontroller, pblending, pModel, studio_hull, n);
    return studio_hull;
}

/* ---- the engine's default bone set-up (GoldSrc r_studio.c; the game DLL's blending interface normally replaces
 * it: Counter-Strike's is SV_StudioSetupBones 132680 in animation_c2.c).  The game DLL has its own copies of the
 * math (animation_c2.c), hence the R_ names. ---- */
#ifdef XREAL_X87
static inline xreal XSIN(xreal x) { __asm__("fsin" : "+t"(x)); return x; }
static inline xreal XCOS(xreal x) { __asm__("fcos" : "+t"(x)); return x; }
#else
double sin(double), cos(double), acos(double);
#define XSIN(x) sin(x)
#define XCOS(x) cos(x)
#endif
#ifdef DECOMP_TEST
xreal w16o_CIacos(double x);    /* the original _CIacos (22EAC8), tests/w16_thunks.py */
#define R_ACOS(x) w16o_CIacos(x)
#else
#define R_ACOS(x) acos(x)
#endif

/* 08A560: R_AngleQuaternion (ecx = angles, eax = quaternion) */
void R_AngleQuaternion(const float *angles, float *quaternion)
{
    xreal angle = angles[ROLL] * 0.5, sy = XSIN(angle), cy = XCOS(angle);
    angle = angles[YAW] * 0.5;
    xreal sp = XSIN(angle), cp = XCOS(angle);
    angle = angles[PITCH] * 0.5;
    float sr = XSIN(angle), cr = XCOS(angle);
    float srcp = sr * cp, crsp = cr * sp, crcp;
    quaternion[0] = srcp * cy - crsp * sy;
    quaternion[1] = crsp * cy + srcp * sy;
    crcp = cr * cp;
    xreal spsr = sp * sr;
    quaternion[2] = crcp * sy - spsr * cy;
    quaternion[3] = spsr * sy + crcp * cy;
}

/* 08A610: R_QuaternionSlerp (edi = p, esi = q, ebx = qt; t on the stack); q is negated when nearer that way */
void R_QuaternionSlerp(const float *p, float *q, float t, float *qt)
{
    xreal a = 0, b = 0, cosom;
    double cosd;
    int i;
    for (i = 0; i < 4; i++) a += ((xreal)p[i] - q[i]) * ((xreal)p[i] - q[i]);
    for (i = 0; i < 4; i++) b += ((xreal)p[i] + q[i]) * ((xreal)p[i] + q[i]);
    if (a > b)
        for (i = 0; i < 4; i++) q[i] = -q[i];
    cosom = (xreal)q[2] * p[2] + (xreal)q[1] * p[1] + (xreal)p[3] * q[3] + (xreal)p[0] * q[0];
    r_slerp_cosom = cosom;
    cosd = cosom;
    if (cosom + 1.0 > 0.000001) {
        if (1.0 - cosd > 0.000001) {
            xreal omega = R_ACOS(cosd), sinom;
            r_slerp_omega = omega;
            sinom = XSIN(omega);
            r_slerp_sinom = sinom;
            r_slerp_sclp = XSIN((1.0 - (xreal)t) * omega) / sinom;
            r_slerp_sclq = XSIN((xreal)r_slerp_omega * t) / sinom;
        } else {
            r_slerp_sclp = 1.0 - (xreal)t;
            r_slerp_sclq = t;
        }
        for (i = 0; i < 4; i++) qt[i] = (xreal)r_slerp_sclp * p[i] + (xreal)r_slerp_sclq * q[i];
    } else {
        qt[0] = -q[1];
        qt[1] = q[0];
        qt[2] = -q[3];
        qt[3] = q[2];
        r_slerp_sclp = XSIN((1.0 - (xreal)t) * (0.5 * M_PI));
        r_slerp_sclq = XSIN((xreal)t * (0.5 * M_PI));
        for (i = 0; i < 3; i++) qt[i] = (xreal)r_slerp_sclp * p[i] + (xreal)r_slerp_sclq * qt[i];
    }
}

/* 08A840: QuaternionMatrix (eax = quaternion, ecx = matrix) */
void QuaternionMatrix(const float *q, float (*m)[4])
{
    xreal x = q[0], y = q[1], z = q[2], w = q[3];
    m[0][0] = (1.0 - 2 * (y * y)) - 2 * (z * z);
    m[1][0] = 2 * (z * w + x * y);
    m[2][0] = 2 * (z * x) - 2 * (w * y);
    m[0][1] = 2 * (x * y) - 2 * (z * w);
    m[1][1] = (1.0 - 2 * (x * x)) - 2 * (z * z);
    m[2][1] = 2 * (z * y + x * w);
    m[0][2] = 2 * (z * x + w * y);
    m[1][2] = 2 * (z * y) - 2 * (x * w);
    m[2][2] = (1.0 - 2 * (x * x)) - 2 * (y * y);
}

/* 08A920: R_StudioCalcBoneAdj (ebx = pcontroller1): bone controller values (the 360 degree wrap reads the
 * controllers at the controller's number, not its index, as in the SDK) */
void R_StudioCalcBoneAdj(float dadt, float *adj, const byte *pcontroller1, const byte *pcontroller2, byte mouthopen)
{
    mstudiobonecontroller_t *ctl = (mstudiobonecontroller_t *)((byte *)pstudiohdr + pstudiohdr->bonecontrollerindex);
    int j;
    for (j = 0; j < pstudiohdr->numbonecontrollers; j++, ctl++) {
        int i = ctl->index;
        xreal value;
        if (i <= 3) {
            if (ctl->type & STUDIO_RLOOP) {
                int c1 = pcontroller1[i], c2 = pcontroller2[i], d = c1 - c2;
                if ((d < 0 ? -d : d) > 128) {
                    int a = (pcontroller1[j] + 128) % 256, b = (pcontroller2[j] + 128) % 256;
                    value = ((xreal)b * (1.0f - (xreal)dadt) + (xreal)a * dadt - 128.0f) * (360.0 / 256.0) + ctl->start;
                } else
                    value = ((1.0 - (xreal)dadt) * c2 + (xreal)c1 * dadt) * (360.0 / 256.0) + ctl->start;
                goto store;
            }
            value = ((xreal)pcontroller2[i] * (1.0 - (xreal)dadt) + (xreal)pcontroller1[i] * dadt) * (1.0 / 255.0);
            if (value < 0) value = 0.0f;
        } else
            value = (xreal)mouthopen * (1.0 / 64.0);
        if (value > 1.0) value = 1.0f;
        value = (1.0 - value) * ctl->start + value * ctl->end;
store:
        switch (ctl->type & STUDIO_TYPES) {
        case STUDIO_XR: case STUDIO_YR: case STUDIO_ZR: adj[j] = value * (M_PI / 180.0); break;
        case STUDIO_X: case STUDIO_Y: case STUDIO_Z: adj[j] = value; break;
        }
    }
}

/* the frame's two values of one compressed animation channel */
static const mstudioanimvalue_t *R_AnimSpan(const mstudioanimvalue_t *value, int *pk)
{
    int k = *pk;
    if (value->num.total < value->num.valid) k = 0;
    while (value->num.total <= k) {
        k -= value->num.total;
        value += value->num.valid + 1;
        if (value->num.total < value->num.valid) k = 0;
    }
    *pk = k;
    return value;
}

/* 08AB30: R_StudioCalcBoneQuaterion */
void R_StudioCalcBoneQuaterion(int frame, float s, mstudiobone_t *pbone, mstudioanim_t *panim, float *adj, float *q)
{
    vec3_t angle1, angle2;
    vec4_t q1, q2;
    int j, k;
    for (j = 0; j < 3; j++) {
        if (panim->offset[j + 3] == 0)
            angle2[j] = angle1[j] = pbone->value[j + 3];
        else {
            const mstudioanimvalue_t *value = (const mstudioanimvalue_t *)((byte *)panim + panim->offset[j + 3]);
            k = frame;
            value = R_AnimSpan(value, &k);
            if (value->num.valid > k) {
                angle1[j] = value[k + 1].value;
                if (value->num.valid > k + 1) angle2[j] = value[k + 2].value;
                else if (value->num.total > k + 1) angle2[j] = angle1[j];
                else angle2[j] = value[value->num.valid + 2].value;
            } else {
                angle1[j] = value[value->num.valid].value;
                if (value->num.total > k + 1) angle2[j] = angle1[j];
                else angle2[j] = value[value->num.valid + 2].value;
            }
            angle1[j] = (xreal)pbone->scale[j + 3] * angle1[j] + pbone->value[j + 3];
            angle2[j] = (xreal)pbone->scale[j + 3] * angle2[j] + pbone->value[j + 3];
        }
        if (pbone->bonecontroller[j + 3] != -1) {
            angle1[j] = (xreal)angle1[j] + adj[pbone->bonecontroller[j + 3]];
            angle2[j] = (xreal)angle2[j] + adj[pbone->bonecontroller[j + 3]];
        }
    }
    for (j = 0; j < 3; j++)
        if (angle1[j] != angle2[j]) break;
    if (j < 3) {
        R_AngleQuaternion(angle1, q1);
        R_AngleQuaternion(angle2, q2);
        R_QuaternionSlerp(q1, q2, s, q);
    } else
        R_AngleQuaternion(angle1, q);
}

/* 08ACD0: R_StudioCalcBonePosition (eax = pbone) */
void R_StudioCalcBonePosition(int frame, float s, mstudiobone_t *pbone, mstudioanim_t *panim, float *adj, float *pos)
{
    int j, k;
    for (j = 0; j < 3; j++) {
        xreal base = pos[j] = pbone->value[j];
        if (panim->offset[j]) {
            const mstudioanimvalue_t *value = (const mstudioanimvalue_t *)((byte *)panim + panim->offset[j]);
            k = frame;
            value = R_AnimSpan(value, &k);
            if (value->num.valid > k) {
                if (value->num.valid > k + 1)
                    pos[j] = base + ((1.0 - (xreal)s) * value[k + 1].value + (xreal)value[k + 2].value * s) * pbone->scale[j];
                else
                    pos[j] = base + (xreal)value[k + 1].value * pbone->scale[j];
            } else if (value->num.total <= k + 1)
                pos[j] = base + ((1.0 - (xreal)s) * value[value->num.valid].value + (xreal)value[value->num.valid + 2].value * s) * pbone->scale[j];
            else
                pos[j] = base + (xreal)value[value->num.valid].value * pbone->scale[j];
        }
        if (pbone->bonecontroller[j] != -1 && adj) pos[j] = (xreal)adj[pbone->bonecontroller[j]] + pos[j];
    }
}

/* 08AE10: R_StudioSlerpBones (edx = pos1, ecx = pos2) */
void R_StudioSlerpBones(vec4_t *q1, vec3_t *pos1, vec4_t *q2, vec3_t *pos2, float s)
{
    vec4_t q3;
    float s1;
    int i, k;
    if (s < 0) s = 0;
    else if (s > 1.0) s = 1.0f;
    s1 = 1.0 - (xreal)s;
    for (i = 0; i < pstudiohdr->numbones; i++) {
        R_QuaternionSlerp(q1[i], q2[i], s, q3);
        for (k = 0; k < 4; k++) ((int *)q1[i])[k] = ((int *)q3)[k];
        for (k = 0; k < 3; k++) pos1[i][k] = (xreal)s1 * pos1[i][k] + (xreal)s * pos2[i][k];
    }
}

/* 08AF40: R_GetAnim (ebx = pseqdesc): the animations of a sequence, loaded on demand for the sequence groups */
mstudioanim_t *R_GetAnim(model_t *psubmodel, mstudioseqdesc_t *pseqdesc)
{
    mstudioseqgroup_t *pseqgroup = (mstudioseqgroup_t *)((byte *)pstudiohdr + pstudiohdr->seqgroupindex) + pseqdesc->seqgroup;
    cache_user_t *paSequences;
    int i;
    if (pseqdesc->seqgroup == 0)
        return (mstudioanim_t *)((byte *)pstudiohdr + pseqgroup->data + pseqdesc->animindex);
    PLAT_SVT_GATE();                 /* sequence groups: the model's shared list and the cache (docs/server_thread.md 10) */
    paSequences = (cache_user_t *)psubmodel->submodels;
    if (!paSequences) {
        paSequences = malloc(16 * sizeof(cache_user_t));
        for (i = 0; i < 16; i++) paSequences[i].data = 0;
        psubmodel->submodels = (dmodel_t *)paSequences;
    }
    if (!Cache_Check(&paSequences[pseqdesc->seqgroup]))
        COM_LoadCacheFile(pseqgroup->name, &paSequences[pseqdesc->seqgroup]);
    return (mstudioanim_t *)((byte *)paSequences[pseqdesc->seqgroup].data + pseqdesc->animindex);
}

/* the per-bone halves of R_StudioSetupBones, over the chain (each bone once, any order): the animation of bone chain[i]
 * into q[j] / pos[j], and its quaternion and position as a matrix into mats[j]; the parent concat stays serial */
typedef struct { const int *chain; int n, frame; float s; mstudiobone_t *pbones; mstudioanim_t *panim; float *adj; vec4_t *q; vec3_t *pos; matrix3x4_t *mats; } svbones_t;
static void SVBones_Anim(void *ctx, int begin, int end)
{
    const svbones_t *c = ctx;
    int i;
    for (i = begin; i < end; i++) {
        int j = c->chain[c->n - 1 - i];                  /* item 0 is the chain's last bone, as the serial loop goes */
        R_StudioCalcBoneQuaterion(c->frame, c->s, &c->pbones[j], &c->panim[j], c->adj, c->q[j]);
        R_StudioCalcBonePosition(c->frame, c->s, &c->pbones[j], &c->panim[j], c->adj, c->pos[j]);
    }
}
static void SVBones_Matrices(void *ctx, int begin, int end)
{
    const svbones_t *c = ctx;
    int i;
    for (i = begin; i < end; i++) {
        int j = c->chain[c->n - 1 - i];
        QuaternionMatrix(c->q[j], c->mats[j]);
        c->mats[j][0][3] = c->pos[j][0];
        c->mats[j][1][3] = c->pos[j][1];
        c->mats[j][2][3] = c->pos[j][2];
    }
}
#ifdef PLATFORM_VITA
#include "plat_jobs.h"
#define SVBONES_FOR(n, fn, ctx) plat_jobs_for(n, fn, ctx)   /* on the server thread: its own job slot (docs/jobs.md) */
#else
#define SVBONES_FOR(n, fn, ctx) fn(ctx, 0, n)
#endif
static matrix3x4_t sv_bonematrices[2][MAXSTUDIOBONES];   /* [0]: the main thread, [1]: anyone else (the server thread) */
int plat_svt_on_server(void);

/* 08AFE0: R_StudioSetupBones: the engine's default SV_StudioSetupBones (bones of the chain up to iBone, or all with -1) */
void R_StudioSetupBones(model_t *pModel, float frame, int sequence, const float *angles, const float *origin,
                         const byte *pcontroller, const byte *pblending, int iBone, const struct edict_s *pEdict)
{
    int i, j, chainlength = 0, iframe;
    int chain[MAXSTUDIOBONES];
    float adj[MAXSTUDIOCONTROLLERS], s;
    mstudiobone_t *pbones;
    mstudioseqdesc_t *pseqdesc;
    mstudioanim_t *panim;
    xreal f;

    if (sequence < 0 || sequence >= pstudiohdr->numseq) sequence = 0;
    pseqdesc = (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + sequence;
    pbones = (mstudiobone_t *)((byte *)pstudiohdr + pstudiohdr->boneindex);
    panim = R_GetAnim(pModel, pseqdesc);
    if (iBone < -1 || iBone >= pstudiohdr->numbones) iBone = 0;
    if (iBone == -1) {
        chainlength = pstudiohdr->numbones;
        for (i = 0; i < chainlength; i++) chain[chainlength - i - 1] = i;
    } else
        for (i = iBone; i != -1; i = pbones[i].parent) chain[chainlength++] = i;

    if (pseqdesc->numframes > 1) f = (xreal)(pseqdesc->numframes - 1) * frame * (1.0 / 256.0);
    else f = 0.0f;
    iframe = Q_ftol(f);
    s = f - (xreal)iframe;
    R_StudioCalcBoneAdj(0, adj, pcontroller, pcontroller, 0);
    {
        svbones_t c = { chain, chainlength, iframe, s, pbones, panim, adj, r_boneq, r_bonepos, 0 };
        SVBONES_FOR(chainlength, SVBones_Anim, &c);
    }
    if (pseqdesc->numblends > 1) {
        panim = R_GetAnim(pModel, (mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + sequence);
        panim += pstudiohdr->numbones;
        {
            svbones_t c = { chain, chainlength, iframe, s, pbones, panim, adj, r_boneq2, r_bonepos2, 0 };
            SVBONES_FOR(chainlength, SVBones_Anim, &c);
        }
        R_StudioSlerpBones(r_boneq, r_bonepos, r_boneq2, r_bonepos2, (xreal)pblending[0] * (1.0 / 255.0));
    }
    AngleMatrix(angles, rotationmatrix);
    rotationmatrix[0][3] = origin[0];
    rotationmatrix[1][3] = origin[1];
    rotationmatrix[2][3] = origin[2];
    {
#ifdef PLATFORM_VITA
        matrix3x4_t *mats = sv_bonematrices[plat_svt_on_server() ? 1 : 0];
#else
        matrix3x4_t *mats = sv_bonematrices[0];
#endif
        svbones_t c = { chain, chainlength, 0, 0, pbones, 0, 0, r_boneq, r_bonepos, mats };
        SVBONES_FOR(chainlength, SVBones_Matrices, &c);
        for (i = chainlength - 1; i >= 0; i--) {
            j = chain[i];
            if (pbones[j].parent == -1) R_ConcatTransforms(rotationmatrix, mats[j], bonetransform[j]);
            else R_ConcatTransforms(bonetransform[pbones[j].parent], mats[j], bonetransform[j]);
        }
    }
}

/* 08C320: R_StudioTransformByRotation (eax = in, ecx = out): a point through rotationmatrix (the entity's frame) */
void R_StudioTransformByRotation(const float *in, float *out)
{
    int i;
    for (i = 0; i < 3; i++)
        out[i] = (xreal)rotationmatrix[i][0] * in[0] + (xreal)rotationmatrix[i][2] * in[2] + (xreal)rotationmatrix[i][1] * in[1]
               + rotationmatrix[i][3];
}
