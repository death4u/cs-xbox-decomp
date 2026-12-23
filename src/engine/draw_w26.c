/* draw_w26.c - draw.c's wad caches (agent w26) */
#include "w26.h"

/* 042BF0: Draw_AllocateCacheSpace (ebx = wad, eax = cacheMax) */
void Draw_AllocateCacheSpace(w20_cachewad_t *wad, int cacheMax, int tempWad)
{
    int len = cacheMax * (int)sizeof(w26_cachepic_t);
    wad->cache = malloc(len);
    memset(wad->cache, 0, len > 0 ? len : 0);   /* Q_memset, inlined */
    wad->numpaths = tempWad;                    /* tempWad */
}

/* 042C50: Draw_CacheWadInitFromFile (edx = len, ecx = cacheMax: reads the lump directory of an opened WAD3 file) */
void Draw_CacheWadInitFromFile(void *fp, int len, const char *name, int cacheMax, w20_cachewad_t *wad)
{
    struct { char identification[4]; int numlumps; int infotableofs; } header;
    byte *lump_p;
    int i;
    FS26(Read, &header, sizeof header, fp);
    if (header.identification[0] != 'W' || header.identification[1] != 'A' || header.identification[2] != 'D'
        || header.identification[3] != '3')
        Sys_Error("Wad file %s doesn't have WAD3 id\n", name);
    wad->lumps = malloc(len - header.infotableofs);
    FS26(Seek, fp, header.infotableofs, 0);
    FS26(Read, wad->lumps, len - header.infotableofs, fp);
    for (i = 0, lump_p = wad->lumps; i < header.numlumps; i++, lump_p += 0x20)
        W_CleanupName((char *)lump_p + 0x10, (char *)lump_p + 0x10);
    wad->lumpCount = header.numlumps;
    wad->cacheCount = 0;
    wad->cacheMax = cacheMax;
    wad->name = X_StrDup(name);
    Draw_AllocateCacheSpace(wad, cacheMax, 0);   /* inlined in the original */
    wad->numpaths = 0;
    wad->pfnCacheCallback = 0;
    wad->cacheExtra = 0;
}

/* 043050: Draw_FreeWad (esi = wad) */
void Draw_FreeWad(w20_cachewad_t *wad)
{
    int i;
    w26_cachepic_t *pic;
    if (!wad)
        return;
    if (wad->lumps)
        free(wad->lumps);
    wad->lumps = 0;
    free(wad->name);
    if (wad->cache) {
        if (!wad->numpaths) {   /* not a tempWad */
            for (i = 0, pic = wad->cache; i < wad->cacheCount; i++, pic++) {
                if (Cache_Check(&pic->cache))
                    Cache_Free(&pic->cache);
            }
        }
        free(wad->cache);
    }
}
