/* gl_decal_w31.c - the decal pool (GoldSrc r_decal.c), agent w31 */
#define W31_DEFINES_R_DecalUnlink
#define W31_DEFINES_R_DecalAlloc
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
