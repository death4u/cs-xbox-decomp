/* r_w28.h - the engine renderer, continued (agent w28): gl_rsurf.c (surfaces, texture chains, lightmaps, the world),
 * gl_warp.c, decals, screen, view, particles.  Builds on r_w22.h and r_w25.h. */
#ifndef R_W28_H
#define R_W28_H
#include "w28_test_redirect.h"
#include "r_w25.h"

#define GL_LINE_LOOP 2
#define GL_UNSIGNED_BYTE 0x1401
#define TEXTURE0_SGIS 0x835E
#define GL_MODULATE_F 8448.0f
#define SURF_UNDERWATER 0x80
#define MAX_DECALSURFS 500
#define MOD_FRAMES 20
#define BLOCK_WIDTH 128
#define BLOCK_HEIGHT 128
#define VERTEXSIZE 7

/* glpoly_t (Xbox: the vertices are a pointer, x y z s t ls lt each) */
typedef struct glpoly_s {
    struct glpoly_s *next, *chain;  /* 00, 04 */
    int numverts;                   /* 08 */
    int flags;                      /* 0C */
    float (*verts)[VERTEXSIZE];     /* 10 */
} glpoly_t;
/* the part of a lightmap page that changed since the last upload */
typedef struct { int l, t, w, h; } glRect_t;

/* ---- globals of the original ---- */
GLOBAL(double, realtime);                   /* 6CE040 */
GLOBAL(int, rtable[MOD_FRAMES][MOD_FRAMES]);   /* 43CD80: R_TextureAnimation's random table ('-' textures) */
GLOBAL(float, gl_wireframe_value);          /* 3775D4: gl_wireframe.value */
GLOBAL(int, r_maploading);                  /* 3775DC: 1 until R_NewMap (04F640) clears it: no decals before */
GLOBAL(int, r_skipBaseTexture);             /* 5519B0: R_DrawWorld's pass that draws only lightmaps / decals */
GLOBAL(int, filterMode);                    /* 551994: the lightmaps are replaced by one fixed texture */
GLOBAL(int, r_filterTexture);               /* 741F24: that texture (046F10 sets it) */
GLOBAL(int, lightmap_textures);             /* 6E7A04: texture number of lightmap page 0 */
GLOBAL(int, lightmap_modified[64]);         /* 6E7800 */
GLOBAL(glRect_t, lightmap_rectchange[64]);  /* 6E5B80 */
GLOBAL(byte *, lightmaps);                  /* 55199C: the pages, BLOCK_WIDTH * BLOCK_HEIGHT * lightmap_bytes each */
GLOBAL(int, lightmap_bytes);                /* 6E6380 */
GLOBAL(int, gl_lightmap_format);            /* 3729AC */
GLOBAL(int, gl_texture1);                   /* 377794: TEXTURE1_SGIS */
GLOBAL(int, gDecalSurfCount);               /* 43CD60 */
GLOBAL(msurface_t *, gDecalSurfs[MAX_DECALSURFS]);   /* 43D740 */
GLOBAL(int, xgl_useTextureStages);          /* 378878: 0 while a pixel shader replaces the emulated texture environment */
GLOBAL(byte *, D3D__pDevice);               /* 316FE8 (D3DDevice) */
GLOBAL(byte, g_psBrushDetail[]);            /* 3290C8: pixel shader definition: base x lightmap x detail */
GLOBAL(byte, g_psBrush[]);                  /* 328FD8: base x lightmap */
typedef void (QGLAPI *qglMTexCoord2fSGIS_t)(int target, float s, float t);
GLOBAL(qglMTexCoord2fSGIS_t, qglMTexCoord2fSGIS);   /* 6A8B30 (Xbox: 072F80; no dll pointer: extension) */

/* ---- original functions called ---- */
void D3DDevice_SetPixelShader(const void *shader);   /* 304F70 (eax = handle; D3D8 library) */
void XGL_GetTexCoordScale(int *width, int *height);  /* 072F30 (edx = width, ecx = height): 1, 1 or the size of a linear texture */
void XGL_SetRenderState(int state, int value);       /* 06ECA0 (esi = state, edi = value) */
int DT_SetRenderState(int texnum);                    /* 014750: binds the detail texture of texnum (r_detailtextures); 0: none */
void DT_SetTextureCoordinates(float s, float t);      /* 014340: the detail texture coordinate of the next vertex */
void R_DrawSurfaceVerticesUP(msurface_t *fa);         /* 015BC0 (eax = fa): the turbulent surface through DrawVerticesUP */
void EmitWaterPolys(msurface_t *fa, int direction);   /* 057660 (eax = fa) */
void R_DrawDecals(int multitexture);                  /* 054E60 */
int RandomLong(int lLow, int lHigh);                  /* 07AB40 (pr_cmds_w6.c) */

/* ---- this module ---- */
texture_t *R_TextureAnimation(msurface_t *s);
void GL_DisableMultitexture(void);
void GL_EnableMultitexture(void);
void R_SetBrushPixelShader(int detail);
void DrawGLWaterPoly(glpoly_t *p);
void DrawGLWaterPolyLightmap(glpoly_t *p);
void DrawGLPoly(glpoly_t *p);
xreal ScrollOffset(msurface_t *psurface, cl_entity_t *pEntity);
void DrawGLPolyScroll(msurface_t *psurface, cl_entity_t *pEntity);
void DrawGLSolidPoly(glpoly_t *p);
void R_RenderBrushPoly(msurface_t *fa, int direction);
#endif
