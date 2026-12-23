/* draw_w34.c - draw.c leftovers (agent w34) */
#include "w34.h"

/* 043970: Draw_CacheReload (ebx = pLump) - reads a wad lump into the picture's cache (temporary hunk or cache
 * block), NUL-terminated after cacheExtra + size bytes, and runs the wad's callback on it */
int Draw_CacheReload(w20_cachewad_t *wad, w34_lumpinfo_t *pLump, w20_FileHandle_t hFile, w34_cachepic_t *pic, const char *name)
{
    byte *buf;
    void **pcache;
    xblock_t *blk;
    int size;

    if (wad->numpaths) {
        buf = Hunk_TempAlloc(wad->cacheExtra + pLump->size + 1);
        pic->cache.data = buf;
    } else {
        size = wad->cacheExtra + pLump->size + 1;
        pcache = &pic->cache.data;
        Cache_MakeRoom(size);
        blk = malloc(size + sizeof(xblock_t));
        if (blk) {
            blk->prev = NULL;
            blk->next = NULL;
            blk->size = size;
            blk->data = NULL;
        }
        X_AddBlockToListTail(blk, &g_xblocks[2]);
        blk->data = pcache;
        buf = (byte *)(blk + 1);
        *pcache = buf;
    }
    if (!buf)
        Sys_Error("Draw_CacheGet: not enough space for %s in %s", name, wad->name);
    buf[wad->cacheExtra + pLump->size] = 0;
    FS34_Seek(hFile, pLump->filepos, 0);
    FS34_Read(buf + wad->cacheExtra, pLump->size, hFile);
    if (wad->pfnCacheCallback)
        wad->pfnCacheCallback(wad, buf);
    return 1;
}
