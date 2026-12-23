/* r_studio_w16.c - the server side of the engine's studio code (GoldSrc r_studio.c): hit box hulls of studio models
 * for traces, the cache of recent hulls, the default bone set-up, bone positions and attachments.
 * 0x08A210-0x08C400, agent w16. */
#include "r_studio_w16.h"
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
