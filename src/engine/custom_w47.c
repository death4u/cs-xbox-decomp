/* custom_w47.c - agent w47: common.c customization lists and the server PVS test (03D470-03D618) */
#include "delta_w40.h"   /* COM_LoadFile_w40 */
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
void COM_ClearCustomizationList(void *pHead_, int bCleanDecals)
{
    w47_customization_t *pHead = pHead_;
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

/* 03D620: COM_CreateCustomization - a customization (logo decal ...) from the hpak or its file, added after
 * pListHead unless it is bad; the original guards CustomDecal_Init with __try / __except (an exception is an error) */
int COM_CreateCustomization(w47_customization_t *pListHead, byte *pResource, int playernumber, int flags,
                            w47_customization_t **pCustomization, int *nLumps)
{
    w47_customization_t *pCust;
    w20_cachewad_t *pWad;
    int bError = 0;
    int nDownloadSize = *(int *)(pResource + 0x48);
    if (pCustomization)
        *pCustomization = 0;
    pCust = malloc(sizeof(w47_customization_t));
    memset(pCust, 0, sizeof(w47_customization_t));
    memcpy(pCust->resource, pResource, 0x88);
    if (nDownloadSize <= 0) {
        bError = 1;
        goto done;
    }
    pCust->bInUse = 1;
    if (flags & 1) {   /* FCUST_FROMHPAK */
        if (!HPAK_GetDataPointer("custom.hpk", (w34_resource_t *)pResource, (byte **)&pCust->pBuffer, 0)) {
            bError = 1;
            goto done;
        }
    } else
        pCust->pBuffer = COM_LoadFile_w40((const char *)pResource, 5, 0);
    if ((pCust->resource[0x4C] & 4) && *(int *)(pCust->resource + 0x40) == 3) {   /* RES_CUSTOM, t_decal */
        pCust->resource[0x5D] = (byte)playernumber;
        if (!CustomDecal_Validate(pCust->pBuffer, nDownloadSize)) {
            bError = 1;
            goto done;
        }
        if (flags & 4)   /* FCUST_IGNOREINIT */
            goto done;
        pCust->pInfo = Mem_ZeroMalloc(sizeof(w20_cachewad_t));
        pWad = pCust->pInfo;
        if (nDownloadSize < 0x400 || nDownloadSize > 0x4000) {
            bError = 1;
            goto done;
        }
        bError = !CustomDecal_Init(pWad, pCust->pBuffer, nDownloadSize, playernumber);
        if (bError)
            goto done;
        if (pWad->lumpCount <= 0) {
            bError = 1;
            goto done;
        }
        if (nLumps)
            *nLumps = pWad->lumpCount;
        pCust->bTranslated = 1;
        pCust->nUserData1 = 0;
        pCust->nUserData2 = pWad->lumpCount;
        if (flags & 2) {   /* FCUST_WIPEDATA */
            free(pWad->name);
            free(pWad->cache);
            free(pWad->lumps);
            free(pCust->pInfo);
            pCust->pInfo = 0;
        }
    }
done:
    if (!bError) {
        if (pCustomization)
            *pCustomization = pCust;
        pCust->pNext = pListHead->pNext;
        pListHead->pNext = pCust;
    } else {
        if (pCust->pBuffer)
            free(pCust->pBuffer);
        if (pCust->pInfo)
            free(pCust->pInfo);
        free(pCust);
    }
    return !bError;
}
