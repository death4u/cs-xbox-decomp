/* r_w31.h - the engine renderer, continued (agent w31): the rest of gl_rsurf.c (texture chains, blended lightmaps,
 * brush models, lightmap building), decals, gl_warp.c, screen, view, particles.  Builds on r_w22.h, r_w25.h, r_w28.h. */
#ifndef R_W31_H
#define R_W31_H
#include "w31_test_redirect.h"
#include "r_w28.h"

#define GL_ZERO_ 0
#define GL_DST_COLOR 0x306
#define GL_ONE_MINUS_SRC_COLOR 0x301
#define GL_LUMINANCE 0x1909
#define GL_RGBA 0x1908
#define GL_RGB 0x1907
#define GL_INTENSITY 0x8049
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_LINEAR_F 9729.0f
#define GL_SHARED_TEXTURE_PALETTE_EXT 0x81FB
#define kRenderTransColor_ 1
#define kRenderTransTexture 2
#define kRenderGlow 3
#define kRenderTransAlpha 4
#define kRenderTransAdd 5

/* ---- globals of the original ---- */
GLOBAL(float, turbsin[256]);                /* 3777C0: gl_warp.c's sine table (scaled by 8) */
GLOBAL(cvar_t, gl_overbright);              /* 377578 */
GLOBAL(cvar_t, gl_wateramp);                /* 3774C4 */
GLOBAL(cvar_t, r_wateralpha);               /* 377348 */
GLOBAL(cvar_t, jcab_render_brush);          /* 3771F4: brush models as prebuilt meshes (BrushMesh_Draw) */
GLOBAL(cvar_t, gl_lightholes);              /* 377514 */
GLOBAL(cvar_t, gl_watersides);              /* 377564 */
GLOBAL(int, r_skytexturenum);               /* 6E77E4: skytexturenum */
GLOBAL(float, gl_nobind_value);             /* 372954: gl_nobind.value */
GLOBAL(int, gl_defaulttexnum);              /* 741F30 */
GLOBAL(int, gl_currentpalette);             /* 372A20 */
typedef struct { int id, refcount; void *palette; } paletteslot_w31_t;     /* 0x0C (gl_texture_w10.c's paletteslot_t) */
GLOBAL(paletteslot_w31_t, gl_paletteslots[]);    /* 741F40 */
typedef void (QGLAPI *qglColorTableEXT_t)(int target, int internalformat, int width, int format, int type, const void *data);
GLOBAL(qglColorTableEXT_t, qglColorTableEXT);   /* 6A88D8 (extension) */

GLOBAL(int, allocated[MAX_LIGHTMAPS][128]);      /* 6D5B80: per lightmap page, the filled height of every 4-texel column (32 used) */
GLOBAL(model_t *, currentmodel);            /* 6E77E0 */
GLOBAL(mvertex_t *, r_pcurrentvertbase);    /* 6D5940 */
GLOBAL(int, nColinElim);                    /* 6D5B60 */
GLOBAL(cvar_t, gl_keeptjunctions);          /* 37749C */
GLOBAL(model_t *, cl_model_precache[512]);  /* 772228 */
GLOBAL(int, numgltextures);                 /* 723268 */
GLOBAL(int, xpr_numtextures);               /* 377788: textures taken from the .xpr */
GLOBAL(char, gl_lasttexturename[64]);       /* 526BE8 */
GLOBAL(int, loadscreen_off);                /* 5520B4 */
GLOBAL(int, loadscreen_count);              /* 37A5B8 */
GLOBAL(int, loadscreen_max);                /* 5520A8 */
GLOBAL(cvar_t, fs_precache_timings);        /* 371CA8 */
GLOBAL(int, r_lightmapSampleBytes);         /* 6E7A08: GL_BuildLightmaps sets 3, or 4 with gl_monolights (not read in 0x47000-0x58000) */
GLOBAL(memlist_t, g_surfacePolyBlocks);   /* 552324: the blocks holding the surface polygons (freed with the map) */
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_CLAMP_F 10496.0f
#define TEX_SPECIAL 1

/* ---- original functions called ---- */
void R_BuildLightMap(msurface_t *surf, byte *dest, int stride);   /* 04FD80 (eax = dest) */
void R_DrawSkyChain(msurface_t *s);                   /* 058970 (ecx = s) */
int BrushMesh_Draw(cl_entity_t *ent);                 /* 196240 (second chat: brush_mesh_c2.c): 0 not drawn, 1 drawn, 2 drawn except water/sky */
model_t *CL_GetModelByIndex(int index);              /* 02C200 (edi = index) */
model_t *Mod_LoadModel(model_t *mod, int crash, int trackCRC);   /* 048F30 (eax = mod) */
int GL_LoadXboxTexture(const char *name, int a, int textureType, int texnum, int xprnum);   /* 0725E0: -1 if the map's .xpr has no such texture */
void LoadScreen_Progress(const char *name, int count, float frac);   /* 0C2FE0 */
void BrushMesh_Precache(model_t *model);             /* 196160 (second chat: brush_mesh_c2.c) */
void *malloc(unsigned n);
void free(void *p);
void *memset(void *d, int c, unsigned n);
int sprintf(char *s, const char *fmt, ...);
char *strstr(const char *s, const char *find);

/* ---- this module ---- */
int AllocBlock(int w, int h, int *x, int *y);
void BuildSurfaceDisplayList(msurface_t *fa, byte **cursor);
void GL_BuildLightmaps(void);
void R_BlendLightmaps(void);
void R_RenderBrushPolyTexSort(msurface_t *fa);
void R_DrawWaterChain(msurface_t *s);
void DrawTextureChains(void);
void R_SetRenderMode(cl_entity_t *e);

/* GL_Bind (046900) as the original inlines it */
static inline void GL_Bind_inline(int texnum)
{
    int pal = (texnum >> 16) - 1;
    texnum &= 0xFFFF;
    if (gl_nobind_value != 0)
        texnum = gl_defaulttexnum;
    currenttexture = texnum;
    qglBindTexture(GL_TEXTURE_2D, texnum);
    if (pal >= 0 && gl_currentpalette != pal && qglColorTableEXT) {
        gl_currentpalette = pal;
        qglColorTableEXT(GL_SHARED_TEXTURE_PALETTE_EXT, GL_RGB, 256, GL_RGB, GL_UNSIGNED_BYTE, gl_paletteslots[pal].palette);
    }
}
#endif
