/* hashpak_w34.c - hashpak.c (agent w34): the hash paks (custom.hpk: the players' logos and sprays by MD5) */
#include "w34.h"

/* 059490: HPAK_FindResource (eax = pDir, edx = hash) - the directory entry with the MD5 hash (copied out) */
int HPAK_FindResource(w34_hpakdir_t *pDir, const byte *hash, w34_resource_t *pResourceEntry)
{
    int i, j;
    for (i = 0; i < pDir->nEntries; i++) {
        for (j = 16; j > 0; j--)
            if (hash[j - 1] != pDir->p_rgEntries[i].resource.rgucMD5_hash[j - 1])
                break;
        if (j == 0) {
            if (pResourceEntry)
                *pResourceEntry = pDir->p_rgEntries[i].resource;
            return 1;
        }
    }
    return 0;
}

/* 059500: HPAK_AddToQueue (eax = pakname) - queues a lump for HPAK_FlushHostQueue (data copied from pData or read
 * from fpSource) */
void HPAK_AddToQueue(const char *pakname, w34_resource_t *pResource, void *pData, w20_FileHandle_t fpSource)
{
    w34_hpakqueue_t *n;
    char *s;
    int len;

    n = malloc(sizeof(w34_hpakqueue_t));
    if (!n)
        Sys_Error("Unable to allocate %i bytes for hpak queue!", (int)sizeof(w34_hpakqueue_t));
    memset(n, 0, sizeof(w34_hpakqueue_t));
    s = NULL;
    if (pakname) {
        len = strlen(pakname);
        if (len) {
            s = malloc(len + 1);
            if (s)
                memcpy(s, pakname, len + 1);
        }
    }
    n->pakname = s;
    n->resource = *pResource;
    n->datasize = pResource->nDownloadSize;
    n->data = malloc(pResource->nDownloadSize);
    if (!n->data)
        Sys_Error("Unable to allocate %i bytes for hpak queue!", n->datasize);
    if (pData)
        Q_memcpy(n->data, pData, n->datasize);
    else if (fpSource)
        FS34_Read(n->data, n->datasize, fpSource);
    else
        Sys_Error("Add to Queue called without data or file pointer!");
    n->next = hash_pak_queue;
    hash_pak_queue = n;
}
