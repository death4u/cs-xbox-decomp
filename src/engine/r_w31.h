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

/* ---- decals (gl_rsurf.c / r_decal.c) ---- */
#define MAX_DECALS 300
#define DECAL_CACHEENTRY 256
#define FDECAL_PERMANENT 0x01
#define FDECAL_CUSTOM 0x04
#define FDECAL_HFLIP 0x08
#define FDECAL_VFLIP 0x10
typedef struct decal_s {
    struct decal_s *pnext;          /* 00 */
    msurface_t *psurface;           /* 04 */
    float dx, dy;                   /* 08: the decal's position on the surface */
    float scale;                    /* 10 */
    short texture;                  /* 14 */
    short flags;                    /* 16 */
    short entityIndex;              /* 18 */
} decal_t;                          /* 0x1C */
typedef struct { int decalIndex; float decalVert[4][VERTEXSIZE]; } decalcache_t;   /* 0x74 */
GLOBAL(decal_t, gDecalPool[MAX_DECALS]);    /* 43AC90 */
GLOBAL(int, gDecalCount);                   /* 43CD78: the last slot taken */
GLOBAL(decalcache_t, gDecalCache[DECAL_CACHEENTRY]);   /* 6CE540 */
GLOBAL(cvar_t, r_decals);                   /* 3772F8 */
GLOBAL(vec3_t, gDecalPos);                  /* 43CD68 */
GLOBAL(int, gDecalSize);                    /* 43A904 */
GLOBAL(model_t *, gDecalModel);             /* 43CD64 */
GLOBAL(texture_t *, gDecalTexture);         /* 43CD74 */
GLOBAL(int, gDecalFlags);                   /* 43DF10 */
GLOBAL(int, gDecalIndex);                   /* 43A908 */
GLOBAL(int, gDecalEntity);                  /* 43DF14 */
typedef struct {
    const char *name;               /* 00: the decal texture (Draw_DecalTexture; its name comes first) */
    short entityIndex;              /* 04 */
    byte depth;                     /* 06: place in its surface's decal list */
    byte flags;                     /* 07 */
    vec3_t position;                /* 08 */
} decallist_t;                      /* 0x14 (Xbox: a pointer in place of name[16]) */
#define FDECAL_DONTSAVE 0x04
GLOBAL(byte *, sv_edicts);                  /* 62B420: sv.edicts (edict_t, 0x318 bytes; entvars at +0x80) */
GLOBAL(model_t *, sv_models[512]);          /* 620110: sv.models */
GLOBAL(int, sv_active);                     /* 5EF7C0: sv.active */
#define FDECAL_NOCLIP 0x20                  /* set unless FDECAL_CUSTOM */
#define EDICT_SIZE 0x318
#define EDICT_ORIGIN 0x88
#define EDICT_ANGLES 0xD0
#define EDICT_MODELINDEX 0x134        /* (FDECAL_CUSTOM's bit: such decals are not saved) */

/* ---- original functions called ---- */
void R_BuildLightMap(msurface_t *surf, byte *dest, int stride);   /* 04FD80 (eax = dest) */
void R_DrawSkyChain(msurface_t *s);                   /* 058970 (ecx = s) */
int BrushMesh_Draw(cl_entity_t *ent);                 /* 196240 (second chat: brush_mesh_c2.c): 0 not drawn, 1 drawn, 2 drawn except water/sky */
model_t *CL_GetModelByIndex(int index);              /* 02C200 (edi = index) */
model_t *Mod_LoadModel(model_t *mod, int crash, int trackCRC);   /* 048F30 (eax = mod) */
int GL_LoadXboxTexture(const char *name, int a, int textureType, int texnum, int xprnum);   /* 0725E0: -1 if the map's .xpr has no such texture */
void LoadScreen_Progress(const char *name, int count, int frac);      /* 0C2FE0 */
void BrushMesh_Precache(model_t *model);             /* 196160 (second chat: brush_mesh_c2.c) */
void *malloc(unsigned n);
void free(void *p);
void *memset(void *d, int c, unsigned n);
int sprintf(char *s, const char *fmt, ...);
char *strstr(const char *s, const char *find);
void CrossProduct(const float *v1, const float *v2, float *cross);   /* 067830 (ecx = v1, eax = v2, edx = cross) */
void *Draw_DecalTexture(int index);                   /* 0431C0 (ecx = index) */
int R_DecalGetPosition(decal_t *pdecal, float *position);   /* 053770 (eax = pdecal, edi = position): world position, returns the entity */
void AngleVectorsTranspose(const float *angles, float *forward, float *right, float *up);   /* 067460 (eax, ecx, edx, esi; pm_math_w2.c) */
float RandomFloat(float flLow, float flHigh);         /* 07AAF0 (pr_cmds_w6.c) */
void qsort(void *base, unsigned n, unsigned size, int (*cmp)(const void *, const void *));
void R_DecalCreate(msurface_t *psurface, int textureIndex, float scale, float x, float y);   /* 0541E0 (esi = psurface) */

/* ---- this module ---- */
int AllocBlock(int w, int h, int *x, int *y);
void BuildSurfaceDisplayList(msurface_t *fa, byte **cursor);
void GL_BuildLightmaps(void);
void R_DecalInit(void);
void R_DecalUnlink(decal_t *pdecal);
decal_t *R_DecalAlloc(decal_t *pdecal);
void R_DecalRemoveAll(int textureIndex);
void R_DecalRemoveNonPermanent(int textureIndex);
void R_DecalNode(mnode_t *node, float flScale);
int DecalListAdd(decallist_t *pList, int count);
int DecalDepthCompare(const void *a, const void *b);
int DecalListCreate(decallist_t *pList);
void R_DecalShoot_(texture_t *ptexture, int index, int entity, int modelIndex, float *position, int flags);
decal_t *R_DecalIntersect(msurface_t *surf, int *pcount, float x, float y);
void R_DecalShoot(int textureIndex, int entity, int modelIndex, float *position, int flags);
void R_DecalShootScaled(int textureIndex, int entity, int modelIndex, float *position, int flags, float scale);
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
