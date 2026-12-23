/* custom_w47.c - agent w47: common.c customization lists and the server PVS test (03D470-03D618) */
#include "w47.h"

/* 03D470: SV_HeadnodeVisible - whether a leaf under node is set in visbits (its number to *visframe) */
int SV_HeadnodeVisible(int *node, const byte *visbits, int *visframe)
{
    int leafnum;
    while (node && node[0] != -2) {   /* CONTENTS_SOLID */
        if (node[0] < 0) {
            leafnum = (int)((byte *)node - *(byte **)((byte *)sv_worldmodel + 0x8C)) / 0x3C - 1;
            if (!(visbits[leafnum >> 3] & (1 << (leafnum & 7))))
                return 0;
            if (visframe)
                *visframe = leafnum;
            return 1;
        }
        if (SV_HeadnodeVisible((int *)node[10], visbits, visframe))   /* children[0] (+28) */
            return 1;
        node = (int *)node[11];                                       /* children[1] (+2C) */
    }
    return 0;
}

/* 03D500: COM_ClearCustomizationList - frees the customizations after pHead (and a decal's wad, removing its
 * decals from the world if asked and connected) */
void COM_ClearCustomizationList(w47_customization_t *pHead, int bCleanDecals)
{
    w47_customization_t *pCurrent = pHead->pNext, *pNext;
    w20_cachewad_t *pWad;
    w34_cachepic_t *pic;
    int i;
    while (pCurrent) {
        pNext = pCurrent->pNext;
        if (pCurrent->bInUse) {
            if (pCurrent->pBuffer)
                free(pCurrent->pBuffer);
            if (pCurrent->bInUse && pCurrent->pInfo) {
                if (*(int *)(pCurrent->resource + 0x40) == 3) {   /* resource.type == t_decal */
                    if (bCleanDecals && cls_state == 5)              /* ca_active */
                        R_DecalRemoveAll(-1 - pCurrent->resource[0x5D]);   /* resource.playernum */
                    pWad = pCurrent->pInfo;
                    free(pWad->lumps);
                    for (i = 0, pic = pWad->cache; i < pWad->cacheCount; i++, pic++)
                        if (Cache_Check(&pic->cache))
                            Cache_Free(&pic->cache);
                    free(pWad->name);
                    free(pWad->cache);
                }
                free(pCurrent->pInfo);
            }
        }
        free(pCurrent);
        pCurrent = pNext;
    }
    pHead->pNext = 0;
}
