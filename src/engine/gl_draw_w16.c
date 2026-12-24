/* gl_draw_w16.c - texture loading of the Xbox engine (gl_draw.c: GL_Bind, GL_LoadTexture), agent w16.
 * The qgl* pointers are the Xbox's GL layer over D3D; the decompiled renderer replaces them behind the same names.
 * gltexture_t as in gl_texture_w10.c (w10), which keeps it private: candidate for a shared header. */
#define W16_DEFINES_GL_LoadTexture   /* the other w16 files call the original in tests */
#include "model_w10.h"
#include "w16_test_redirect.h"

typedef struct { int id, refcount; void *palette; } paletteslot_t;     /* 0x0C */
typedef struct {
    int texnum;
    short servercount, paletteslot;     /* +4, +6 */
    int width, height;                  /* +8 */
    int mipmap;                         /* +10 */
    char identifier[64];                /* +14 */
} gltexture_t;                          /* 0x54 */
_Static_assert(sizeof(gltexture_t) == 0x54, "gltexture_t");
#define MAX_GLTEXTURES 1500
#define GLT_WORLD 4
#define GLT_SPRITE 5
#define TEX_TYPE_RGBA 4
#define TEX_TYPE_ALPHA 1
#define TEX_TYPE_LUM 3

#ifdef DECOMP_TEST
#define GLAPI __attribute__((stdcall))
#else
#define GLAPI
#endif
typedef void (GLAPI *pfnglBindTexture_t)(int target, int texture);
GLOBAL(pfnglBindTexture_t, qglBindTexture);     /* 6A8AA0 */
GLOBAL(gltexture_t, gltextures[MAX_GLTEXTURES]);   /* 723280 */
GLOBAL(int, gl_defaulttexnum);          /* 741F30: char_texture, bound instead of everything with gl_nobind */
GLOBAL(int, gl_servercount);            /* 551D98 */
GLOBAL(float, gl_nobind_value);         /* 372954: gl_nobind.value */
GLOBAL(int, currenttexture);            /* 372A24 */
GLOBAL(char, gl_lasttexturename[64]);   /* 526BE8: the identifier of the last GL_LoadTexture call */
typedef void (*loadtexturehook_t)(const char *identifier, int width, int height, byte *data);
GLOBAL(loadtexturehook_t, gl_loadtexture_hook);   /* 43EB48 */
GLOBAL(int, loadscreen_off);            /* 5520B4 */
GLOBAL(int, loadscreen_count);          /* 37A5B8: textures loaded (loading screen progress) */
GLOBAL(int, loadscreen_max);            /* 5520A8 */

void Sys_Error(const char *fmt, ...);                                      /* 0AC090 */
int GL_LoadXboxTexture(const char *name, int mipmap, int textureType, int texnum, int xprnum);   /* 0725E0 */
void GL_SelectPalette(int slot);                                            /* 048830 (eax = slot), gl_texture_w10.c */
void GL_ComputeScaledSize(int width, int height, int *scaled_width, int *scaled_height);   /* 047990 (eax, ebx; stack) */
void GL_Upload32(byte *data, int width, int height, int mipmap, int iType, int filter);   /* 0480F0 */
void GL_Upload16(byte *data, int width, int height, int mipmap, int iType, int filter, byte *pPal);   /* 048420 (esi = pPal), gl_upload_w16.c */
void LoadScreen_Progress(const char *name, int count, int frac);            /* 0C2FE0: the level loading screen */
#undef GL_Bind
#undef GL_LoadTexture
void GL_Bind(int texnum);
int GL_LoadTexture(const char *identifier, int textureType, int width, int height, byte *data, int mipmap, int iType,
                   byte *pPal, int filter);

/* 046900: GL_Bind (ecx = texnum): the texture number in the low 16 bits, the palette slot + 1 above */
void GL_Bind(int texnum)
{
    int paletteIndex = (texnum >> 16) - 1;
    texnum &= 0xFFFF;
    if (gl_nobind_value != 0.0f) texnum = gl_defaulttexnum;
    currenttexture = texnum;
    qglBindTexture(0x0DE1 /* GL_TEXTURE_2D */, texnum);
    if (paletteIndex >= 0) GL_SelectPalette(paletteIndex);
}

/* 048880: GL_LoadTexture: the .xpr texture of that name if the map's bundle has one; otherwise a slot of gltextures
 * (the same identifier and size is reused, a name used with another size gets its 4th character bumped) and an
 * upload of the data.  Returns the texture number, with the palette slot + 1 in the high 16 bits. */
int GL_LoadTexture(const char *identifier, int textureType, int width, int height, byte *data, int mipmap, int iType,
                   byte *pPal, int filter)
{
    gltexture_t *glt, *slot;
    char *name = (char *)identifier;    /* bumped in place on a size clash */
    int i, n, scaled_width, scaled_height, texnum;

    texnum = GL_LoadXboxTexture(identifier, mipmap, textureType, numgltextures, xpr_numtextures);
    if (texnum != -1) {
        numgltextures++;
        xpr_numtextures++;
        if (numgltextures < MAX_GLTEXTURES) {
            currenttexture = -1;
            return texnum;
        }
        numgltextures--;
    }
    for (i = 0; (gl_lasttexturename[i] = identifier[i]) != 0; i++)
        ;

    slot = 0;
    if (name[0]) {
retry:
        for (i = 0, glt = gltextures; i < numgltextures; i++, glt++) {
            if (glt->servercount < 0) {
                if (slot) continue;
                slot = glt;
                continue;
            }
            if (strcmp(name, glt->identifier)) continue;
            if (width == glt->width && height == glt->height) {
                if (glt->servercount > 0) glt->servercount = gl_servercount;
                if (glt->paletteslot < 0) return glt->texnum;
                return (glt->paletteslot + 1) << 16 | glt->texnum;
            }
            name[3]++;
            if (name[0]) goto retry;
            break;
        }
    }
    glt = slot;
    if (!glt) {
        glt = &gltextures[numgltextures++];
        if (numgltextures >= MAX_GLTEXTURES) Sys_Error("Texture Overflow: MAX_GLTEXTURES");
        glt->texnum = xpr_numtextures++;
    }

    /* Q_strncpy(glt->identifier, name, 63) */
    {
        char *d = glt->identifier;
        const char *s = name;
        n = 63;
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
    glt->width = width;
    glt->mipmap = mipmap;
    glt->identifier[63] = 0;
    glt->height = height;
    glt->paletteslot = -1;
    glt->servercount = textureType == GLT_WORLD ? gl_servercount : 0;
    GL_Bind(glt->texnum);
    currenttexture = -1;
    GL_ComputeScaledSize(width, height, &scaled_width, &scaled_height);
    if (gl_loadtexture_hook) gl_loadtexture_hook(name, width, height, data);
    if (textureType == GLT_SPRITE && iType == TEX_TYPE_RGBA) GL_Upload32(data, width, height, mipmap, TEX_TYPE_RGBA, filter);
    else GL_Upload16(data, width, height, mipmap, iType, filter, pPal);
    if (!loadscreen_off) {
        if (loadscreen_count < 0) loadscreen_count = 0;
        loadscreen_count++;
        if (loadscreen_count > loadscreen_max) loadscreen_max = loadscreen_count;
        LoadScreen_Progress(name, loadscreen_count, 0x3F800000);   /* the bits of 1.0f: kept as an int (g_iLoadBarParam) */
    }
    if (glt->paletteslot < 0) return glt->texnum;
    return (glt->paletteslot + 1) << 16 | glt->texnum;
}


