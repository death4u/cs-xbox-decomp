/* gl_decal_w31.c - the decal pool (GoldSrc r_decal.c), agent w31 */
#define W31_DEFINES_R_DecalUnlink
#define W31_DEFINES_R_DecalAlloc
#define W31_DEFINES_R_DecalGetPosition
#include "r_w31.h"

/* 053020: R_DecalInit: the pool emptied, the vertex cache invalidated */
void R_DecalInit(void)
{
    int i;

    memset(gDecalPool, 0, sizeof(gDecalPool));
    gDecalCount = 0;
    for (i = 0; i < DECAL_CACHEENTRY; i++)
        gDecalCache[i].decalIndex = -1;
}

/* 053060: R_DecalUnlink (edi = pdecal): off its surface's decal list; its cached vertices invalidated */
void R_DecalUnlink(decal_t *pdecal)
{
    decal_t *tmp;
    int index = pdecal - gDecalPool;

    if (gDecalCache[index & (DECAL_CACHEENTRY - 1)].decalIndex == index)     /* R_DecalCacheClear */
        gDecalCache[index & (DECAL_CACHEENTRY - 1)].decalIndex = -1;
    if (pdecal->psurface) {
        if (pdecal->psurface->pdecals == pdecal) {
            pdecal->psurface->pdecals = pdecal->pnext;
        } else {
            tmp = pdecal->psurface->pdecals;
            if (!tmp)
                Sys_Error("Bad decal list");
            while (tmp->pnext) {
                if (tmp->pnext == pdecal) {
                    tmp->pnext = pdecal->pnext;
                    break;
                }
                tmp = tmp->pnext;
            }
        }
    }
    pdecal->psurface = 0;
}

/* 0530F0: R_DecalAlloc (eax = pdecal): a slot for a new decal (round robin over r_decals slots, permanent decals
 * kept while there are others), unlinked; NULL with r_decals 0 */
decal_t *R_DecalAlloc(decal_t *pdecal)
{
    int limit = MAX_DECALS, count, d;

    if (r_decals.value < MAX_DECALS) {
        limit = Q_ftol(r_decals.value);
        if (!limit)
            return 0;
    }
    if (!pdecal) {
        count = 0;
        d = gDecalCount;
        do {
            d++;
            if (d >= limit)
                d = 0;
            pdecal = &gDecalPool[d];
            count++;
        } while ((pdecal->flags & FDECAL_PERMANENT) && count < limit);
        gDecalCount = d;
    }
    R_DecalUnlink(pdecal);
    return pdecal;
}

/* 053160: R_DecalRemoveAll (esi = textureIndex): every decal of that texture */
void R_DecalRemoveAll(int textureIndex)
{
    decal_t *pdecal;

    for (pdecal = gDecalPool; pdecal < &gDecalPool[MAX_DECALS]; pdecal++) {
        if (pdecal->texture == textureIndex) {
            R_DecalUnlink(pdecal);
            memset(pdecal, 0, sizeof(decal_t));
        }
    }
}

/* 0531C0: R_DecalRemoveNonPermanent: every decal of that texture that is not permanent */
void R_DecalRemoveNonPermanent(int textureIndex)
{
    decal_t *pdecal;

    for (pdecal = gDecalPool; pdecal < &gDecalPool[MAX_DECALS]; pdecal++) {
        if (pdecal->texture == textureIndex && !(pdecal->flags & FDECAL_PERMANENT)) {
            R_DecalUnlink(pdecal);
            memset(pdecal, 0, sizeof(decal_t));
        }
    }
}

/* 053770: R_DecalGetPosition (eax = pdecal, edi = position): the world position of a decal (from its place in
 * texture space and its surface's plane; on a brush entity rotated and moved with it); returns its entity
 * (-1 without a surface, 0 when the entity has no brush model) */
int R_DecalGetPosition(decal_t *pdecal, float *position)
{
    msurface_t *surf;
    mtexinfo_t *tinfo;
    texture_t *ptex;
    float s, t, scale, p2;
    vec3_t forward, right, up;
    xreal S, T, len;
    int entity;

    if (!pdecal || !pdecal->psurface)
        return -1;
    surf = pdecal->psurface;
    tinfo = surf->texinfo;
    s = (xreal)tinfo->texture->width * pdecal->dx - surf->texturemins[0];
    t = (xreal)tinfo->texture->height * pdecal->dy - surf->texturemins[1];
    scale = R_sqrt((xreal)tinfo->vecs[0][0] * tinfo->vecs[0][0] + (xreal)tinfo->vecs[0][1] * tinfo->vecs[0][1]
                   + (xreal)tinfo->vecs[0][2] * tinfo->vecs[0][2]) * 0.5;
    ptex = Draw_DecalTexture(pdecal->texture);
    S = (xreal)ptex->width * scale + pdecal->psurface->texturemins[0] + s - tinfo->vecs[0][3];
    t = (xreal)ptex->height * scale + pdecal->psurface->texturemins[1] + t - tinfo->vecs[1][3];
    len = __builtin_fabsl(R_sqrt((xreal)tinfo->vecs[0][0] * tinfo->vecs[0][0] + (xreal)tinfo->vecs[0][1] * tinfo->vecs[0][1]
                                 + (xreal)tinfo->vecs[0][2] * tinfo->vecs[0][2]));
    if (len != 0) {
        len = 1.0 / len;
        scale = len * len;
    }
    S = S * scale;
    position[0] = S * tinfo->vecs[0][0];
    position[1] = S * tinfo->vecs[0][1];
    position[2] = S * tinfo->vecs[0][2];
    T = (xreal)scale * t;
    position[0] = T * tinfo->vecs[1][0] + position[0];
    position[1] = T * tinfo->vecs[1][1] + position[1];
    position[2] = T * tinfo->vecs[1][2] + position[2];
    T = pdecal->psurface->plane->dist;
    position[0] = T * pdecal->psurface->plane->normal[0] + position[0];
    position[1] = T * pdecal->psurface->plane->normal[1] + position[1];
    position[2] = p2 = T * pdecal->psurface->plane->normal[2] + position[2];

    entity = pdecal->entityIndex;
    if (entity) {
        byte *pEnt = sv_edicts + entity * EDICT_SIZE;
        float *angles = (float *)(pEnt + EDICT_ANGLES);
        int modelindex = *(int *)(pEnt + EDICT_MODELINDEX);
        model_t *model;

        if (!modelindex)
            return 0;
        model = sv_models[modelindex];
        if (!model || model->type != mod_brush)
            return 0;
        if (angles[0] != 0 || angles[1] != 0 || angles[2] != 0) {
            float p0 = position[0], p1 = position[1];
            AngleVectorsTranspose(angles, forward, right, up);
            position[0] = (xreal)forward[2] * p2 + (xreal)forward[1] * p1 + (xreal)forward[0] * p0;
            position[1] = (xreal)right[2] * p2 + (xreal)right[1] * p1 + (xreal)right[0] * p0;
            position[2] = (xreal)up[2] * p2 + (xreal)up[1] * p1 + (xreal)up[0] * p0;
        }
        if (model->firstmodelsurface) {
            float *clip_mins = model->hulls[0].clip_mins;
            float *origin = (float *)(pEnt + EDICT_ORIGIN);
            position[0] = clip_mins[0] + position[0];
            position[1] = clip_mins[1] + position[1];
            position[2] = clip_mins[2] + position[2];
            position[0] = origin[0] + position[0];
            position[1] = origin[1] + position[1];
            position[2] = origin[2] + position[2];
        }
    }
    return entity;
}
