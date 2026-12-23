/* draw_w47.c - agent w47: draw.c / decals.c wad caches (042DC0-043640): decal names, custom (player logo) decal wads */
#include "w47.h"

/* strncmp(a, b, n) == 0, as the compiler inlines it */
static int w47_strneq(const char *a, const char *b, int n)
{
    do {
        if (*a != *b)
            return 0;
        if (!*a)
            return 1;
        a++, b++;
    } while (--n);
    return 1;
}

/* 042DC0: Draw_CacheWadInit (edi = name) - opens a wad and reads its directory */
void Draw_CacheWadInit(const char *name, int cacheMax, w20_cachewad_t *wad)
{
    w20_FileHandle_t fp = FS34_Open(name, "rb");
    int len;
    if (!fp)
        Sys_Error("Draw_LoadWad: Couldn't open %s\n", name);
    len = FS34_Size(fp);
    Draw_CacheWadInitFromFile(fp, len, name, cacheMax, wad);
    FS34_Close(fp);
}

/* 042E20: Draw_CustomCacheWadInit (edx = raw, ecx = nFileSize) - a one-lump WAD3 in memory (a player's logo) */
int Draw_CustomCacheWadInit(int cacheMax, w20_cachewad_t *wad, void *raw, int nFileSize)
{
    const int *header = raw;
    const char *id = raw;
    int numlumps = header[1], infotableofs = header[2], i;
    w34_lumpinfo_t *lump;
    if (id[0] != 'W' || id[1] != 'A' || id[2] != 'D' || id[3] != '3') {
        Con_Printf("Custom file doesn't have WAD3 id\n");
        return 0;
    }
    if (numlumps != 1) {
        Con_Printf("Custom file has wrong number of lumps %i\n", numlumps);
        return 0;
    }
    if (infotableofs < 1) {
        Con_Printf("Custom file has bogus infotableofs %i\n", infotableofs);
        return 0;
    }
    if (infotableofs + numlumps * 32 != nFileSize) {
        Con_Printf("Custom file has bogus infotableofs ( %i > %i )\n", infotableofs + numlumps * 32, nFileSize);
        return 0;
    }
    wad->lumps = malloc(nFileSize - infotableofs);
    Q_memcpy(wad->lumps, (byte *)raw + infotableofs, nFileSize - infotableofs);
    for (i = 0, lump = (w34_lumpinfo_t *)wad->lumps; (unsigned)i < 1; i++, lump++) {
        W_CleanupName(lump->name, lump->name);
        if (lump->size != lump->disksize) {
            Con_Printf("Custom file has mismatched lump size ( %i vs. %i )\n", lump->size, lump->disksize);
            return 0;
        }
        if (lump->disksize <= 0) {
            Con_Printf("Custom file has bogus lump size %i\n", lump->disksize);
            return 0;
        }
        if ((unsigned)lump->filepos < 12) {
            Con_Printf("Custom file has bogus lump offset %i\n", lump->filepos);
            return 0;
        }
        if (lump->filepos + lump->disksize > infotableofs) {
            Con_Printf("Custom file has bogus lump %i\n", i);
            return 0;
        }
    }
    wad->lumpCount = 1;
    wad->cacheCount = 0;
    wad->cacheMax = cacheMax;
    wad->name = X_StrDup("pldecal.wad");
    Draw_AllocateCacheSpace(wad, cacheMax, 0);
    wad->pfnCacheCallback = 0;
    wad->cacheExtra = 0;
    return 1;
}

/* 0430C0: Draw_DecalSetName (eax = decal, ecx = name) */
void Draw_DecalSetName(int decal, const char *name)
{
    char *d;
    int n = 15;
    if (decal >= 256)
        return;
    d = decal_names[decal].name;
    if (*name) {
        do {
            if (n-- == 0)
                break;
            *d++ = *name++;
        } while (*name);
        if (n > 0)
            *d = 0;
    } else
        *d = 0;
    decal_names[decal].name[15] = 0;
}

/* 043110: Draw_DecalIndex - the decal wad's cache slot of decal id ({blood is {yblood with violence_hblood 0 on a
 * client without a local server) */
int Draw_DecalIndex(int id)
{
    char tmp[32];
    const char *name = decal_names[id].name;
    if (!*name)
        Sys_Error("Used decal #%d without a name\n", id);
    if (!sv_active && violence_hblood_value == 0.0f && w47_strneq(name, "{blood", 6)) {
        Q_snprintf(tmp, sizeof(tmp), "{yblood%s", name + 6);
        name = tmp;
    }
    return Draw_CacheIndex(decal_wad, name);
}

/* 0431C0: Draw_DecalTexture (ecx = index): a decal wad texture, or (index < 0) player -index - 1's custom decal */
void *Draw_DecalTexture(int index)
{
    w47_customization_t *pCust;
    byte *info;
    void *tex;
    int playernum;
    if (index >= 0)
        return Draw_CacheGet(decal_wad, index);
    playernum = -1 - index;
    info = cl_playerinfo + W47_PLAYERINFO_SIZE * playernum;
    pCust = ((w47_customization_t *)(info + 0x194))->pNext;
    if (pCust && pCust->bInUse && pCust->pInfo && pCust->pBuffer) {
        tex = Draw_CustomCacheGet(pCust->pInfo, pCust->pBuffer, *(int *)(pCust->resource + 0x48), pCust->nUserData1);
        if (!tex)
            tex = Draw_CacheGet(decal_wad, 0);
        return tex;
    }
    Sys_Error("Failed to load custom decal for player #%i:%s using default decal 0.\n", playernum, (char *)info + 0x104);
    return 0;
}

/* 043250: Draw_CacheByIndex (edi = wad, ecx = playernum): the cache slot named "<playernum><nIndex>", added if new */
int Draw_CacheByIndex(w20_cachewad_t *wad, int nIndex, int playernum)
{
    char szTestName[32];
    w34_cachepic_t *pic;
    int i;
    Q_snprintf(szTestName, sizeof(szTestName), "%03i%02i", playernum, nIndex);
    for (i = 0, pic = wad->cache; i < wad->cacheCount; i++, pic++)
        if (!strcmp(szTestName, pic->name))
            break;
    if (i == wad->cacheCount) {
        if (wad->cacheCount == wad->cacheMax)
            Sys_Error("Cache wad (%s) out of %d entries", wad->name, wad->cacheMax);
        wad->cacheCount++;
        Q_snprintf(pic->name, sizeof(pic->name), "%s", szTestName);
    }
    return i;
}

/* 043310: Draw_DecalIndexFromName - the decal number of a name ('}' names are '{' decals), 0 if unknown */
int Draw_DecalIndexFromName(const char *name)
{
    char tmp[16];
    char *d = tmp;
    const char *s = name;
    int n = 15, i;
    if (*s) {
        do {
            if (n-- == 0)
                break;
            *d++ = *s++;
        } while (*s);
        if (n > 0)
            *d = 0;
    } else
        *d = 0;
    tmp[15] = 0;
    if (tmp[0] == '}')
        tmp[0] = '{';
    for (i = 0; i < 256; i++)
        if (decal_names[i].name[0] && !strcmp(tmp, decal_names[i].name))
            return i;
    return 0;
}

/* 043560: CustomDecal_Validate (ebx = nFileSize): whether raw is a usable logo wad (the original zeroes the fake
 * wad before testing malloc's result) */
int CustomDecal_Validate(void *raw, int nFileSize)
{
    int bret;
    w20_cachewad_t *fakewad = malloc(sizeof(w20_cachewad_t));
    if (!fakewad)
        return 0;
    memset(fakewad, 0, sizeof(w20_cachewad_t));
    bret = CustomDecal_Init(fakewad, raw, nFileSize, 0);
    if (bret)
        bret = Draw_CustomCacheGet(fakewad, raw, nFileSize, 0) != 0;
    Draw_FreeWad(fakewad);
    free(fakewad);
    return bret;
}

/* 0435E0: CustomDecal_Init (eax = wad, edx = raw, ecx = nFileSize): a player's logo wad, its decal textures named by
 * Draw_CacheByIndex */
int CustomDecal_Init(w20_cachewad_t *wad, void *raw, int nFileSize, int playernum)
{
    int i;
    int bret = Draw_CustomCacheWadInit(16, wad, raw, nFileSize);
    if (bret) {
        wad->pfnCacheCallback = Draw_MiptexTexture;
        wad->cacheExtra = 0x20;   /* DECAL_EXTRASIZE */
        for (i = 0; i < wad->lumpCount; i++)
            Draw_CacheByIndex(wad, i, playernum);
    }
    return bret;
}
