/* draw_w16.c - the cache wads of the Xbox engine (draw.c: Draw_CacheIndex, Draw_CacheGet) and decal textures
 * (gl_draw.c: Draw_MiptexTexture), agent w16. */
#include "model_w10.h"
#include "w16_test_redirect.h"
#ifdef DECOMP_TEST
#undef GL_LoadTexture
#define GL_LoadTexture w16o_GL_LoadTexture   /* the tests stub the original (gl_draw_w16.c decompiles it) */
#endif
void Sys_Error(const char *fmt, ...);           /* 0AC090 */
int GL_LoadTexture(const char *identifier, int textureType, int width, int height, byte *data, int mipmap, int iType,
                   byte *pPal, int filter);                 /* 048880 */
/* the Xbox cache wads (draw.c): +20 is tempWad here (model_w10.h's cachewad_t calls it numpaths) */
typedef struct { int filepos, disksize, size; char type, compression, pad1, pad2; char name[16]; } lumpinfo_t;   /* 0x20 */
typedef struct { char name[64]; cache_user_t cache; } cacheentry_t;    /* 0x44 */
typedef struct {
    char *name;
    cacheentry_t *cache;
    int cacheCount, cacheMax;           /* +08 */
    lumpinfo_t *lumps;                  /* +10 */
    int lumpCount;                      /* +14 */
    int cacheExtra;                     /* +18 */
    void (*pfnCacheCallback)(void *wad, byte *data);   /* +1C */
    int tempWad;                        /* +20: pics in the temporary hunk, not the cache */
} cachewad_xbox_t;
#define DECAL_EXTRASIZE 0x20            /* sizeof(texture_t) - sizeof(miptex_t) */
#define GLT_DECAL 1
#define TEX_TYPE_ALPHA 1
#define TEX_TYPE_LUM 3
GLOBAL(int, gfCustomBuild);             /* 55192C: building the player's custom decal */
GLOBAL(char, szCustName[16]);           /* 743FC0 */
void W_CleanupName(const char *in, char *out);                             /* 0B6860 (edx = in, eax = out) */
int Draw_CacheReload(cachewad_xbox_t *wad, FileHandle_t file, cacheentry_t *pic, cacheentry_t *pic2, lumpinfo_t *pLump);   /* 043970 (ebx = pLump) */
void *Cache_Check(cache_user_t *c);                                         /* 0C9080 */
void COM_FileBase(const char *in, char *out);                               /* 03EED0 (edi = in, ebx = out) */
void GL_UnloadTexture(const char *identifier);                              /* 048740 (eax), gl_texture_w10.c */
#undef Draw_CacheIndex
#undef Draw_CacheGet
#undef Draw_MiptexTexture
int Draw_CacheIndex(cachewad_t *wad, const char *name);
void *Draw_CacheGet(cachewad_t *wad, int index);
void Draw_MiptexTexture(cachewad_t *wad, byte *data);
/* model_w10.h declares these with its cachewad_t (same layout, +20 named numpaths there) */

/* Q_strncpy (inlined everywhere it is used here) */
static void Draw_strncpy(char *d, const char *s, int n)
{
    if (*s) {
        for (;;) {
            if (n-- == 0) break;
            *d = *s;
            d++;
            if (!*++s) break;
        }
        if (n > 0) *d = 0;
    } else
        *d = 0;
}

/* 043CF0: Draw_CacheIndex (eax = wad): the cache slot of a name, added if new */
int Draw_CacheIndex(cachewad_t *wad_, const char *path)
{
    cachewad_xbox_t *wad = (cachewad_xbox_t *)wad_;
    cacheentry_t *pic = wad->cache;
    int i;
    for (i = 0; i < wad->cacheCount; i++, pic++)
        if (!strcmp(path, pic->name)) return i;
    if (wad->cacheCount == wad->cacheMax) Sys_Error("Cache wad (%s) out of %d entries", wad->name, wad->cacheMax);
    wad->cacheCount++;
    Draw_strncpy(pic->name, path, 63);
    pic->name[63] = 0;
    return i;
}

/* 043790: Draw_CacheGet (ecx = index): the cached lump, loaded from the wad file when not in the cache */
void *Draw_CacheGet(cachewad_t *wad_, int index)
{
    cachewad_xbox_t *wad = (cachewad_xbox_t *)wad_;
    cacheentry_t *pic;
    lumpinfo_t *pLump;
    FileHandle_t file;
    char name[16], clean[16];
    void *dat;
    int i, ok;

    if (index >= wad->cacheCount) Sys_Error("Cache wad indexed before load %s: %d", wad->name, index);
    pic = &wad->cache[index];
    if (!wad->tempWad && (dat = Cache_Check(&pic->cache)) != 0) return dat;
    COM_FileBase(pic->name, name);
    W_CleanupName(name, clean);
    for (i = 0, pLump = wad->lumps; i < wad->lumpCount; i++, pLump++)
        if (!strcmp(clean, pLump->name)) break;
    if (i >= wad->lumpCount) return 0;
    file = FS_Open(wad->name, "rb", 0);
    if (!file) return 0;
    ok = Draw_CacheReload(wad, file, pic, pic, pLump);
    FS_Close(file);
    if (!ok) return 0;
    if (!pic->cache.data) Sys_Error("Draw_CacheGet: failed to load %s", pic->name);
    return pic->cache.data;
}

/* 048BD0: Draw_MiptexTexture: a decal wad's miptex becomes a texture_t in place (the cache entry has
 * DECAL_EXTRASIZE bytes in front of it); '{' textures are transparent where the palette's last colour is blue */
void Draw_MiptexTexture(cachewad_t *wad_, byte *data)
{
    cachewad_xbox_t *wad = (cachewad_xbox_t *)wad_;
    texture_t *tex = (texture_t *)data;
    miptex_t tmp;
    byte *pal;
    int i, pix, paloffset, iType;

    if (wad->cacheExtra != DECAL_EXTRASIZE) Sys_Error("Draw_MiptexTexture: Bad cached wad %s\n", wad->name);
    for (i = 0; i < (int)(sizeof(tmp) / 4); i++) ((int *)&tmp)[i] = ((int *)(data + wad->cacheExtra))[i];
    for (i = 0; i < 4; i++) ((int *)tex->name)[i] = ((int *)tmp.name)[i];
    tex->width = tmp.width;
    tex->height = tmp.height;
    tex->anim_max = tex->anim_min = tex->anim_total = 0;
    tex->alternate_anims = tex->anim_next = 0;
    for (i = 0; i < 4; i++) tex->offsets[i] = wad->cacheExtra + tmp.offsets[i];
    pix = tex->width * tex->height;
    paloffset = (pix >> 4) + tex->offsets[0] + (pix >> 6) + (pix >> 2) + pix + 2;
    pal = data + paloffset;
    if (gfCustomBuild) {
        Draw_strncpy(tex->name, szCustName, 15);
        tex->name[15] = 0;
    }
    if (pal[765] == 0 && pal[766] == 0 && pal[767] == 255) {
        tex->name[0] = '{';
        iType = TEX_TYPE_ALPHA;
    } else {
        tex->name[0] = '}';
        if (gfCustomBuild) GL_UnloadTexture(tex->name);
        iType = TEX_TYPE_LUM;
    }
    tex->gl_texturenum = GL_LoadTexture(tex->name, GLT_DECAL, tex->width, tex->height, data + tex->offsets[0], 1, iType,
                                        pal, gl_texture_filter);
}
