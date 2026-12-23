/* r_w36.h - the engine renderer, continued (agent w36): decal clipping and drawing, lightmap building, gl_warp.c,
 * screen, view, particles, client studio rendering.  Builds on r_w22.h, r_w25.h, r_w28.h, r_w31.h. */
#ifndef R_W36_H
#define R_W36_H
#include "w36_test_redirect.h"
#include "r_w31.h"

/* ---- decals: clipping to the decal square and drawing ---- */
#define FDECAL_CLIPTEST 0x20        /* (r_w31.h's FDECAL_NOCLIP): clip test still to do */
#define FDECAL_UNCLIPPED 0x40       /* the clipped polygon is the whole decal square (HL's FDECAL_NOCLIP): cached */
#define MAX_DECALCLIPVERT 32
GLOBAL(float, g_DecalClipVerts[MAX_DECALCLIPVERT][VERTEXSIZE]);    /* 43A910 */
GLOBAL(float, g_DecalClipVerts2[MAX_DECALCLIPVERT][VERTEXSIZE]);   /* 43D3C0 */

#define D3DRS_POLYGONOFFSETZOFFSET 77
#define D3DRS_POLYGONOFFSETZSLOPESCALE 78
#define D3DRS_SOLIDOFFSETENABLE 81
/* ---- lightmaps (gl_rsurf.c) ---- */
#define MAXLIGHTMAPS 4
#define BLOCKLIGHTS_SIZE (18 * 18)
GLOBAL(int, blocklights[BLOCKLIGHTS_SIZE][4]);  /* 6E63A0: r g b sums per luxel (the 4th unused) */
GLOBAL(unsigned, g_dlightActive);           /* 6E88C0: mask of the dynamic lights that are lit (cl_w19.h) */
GLOBAL(int, lineargammatable[1024]);        /* 5E4340 (w20.h) */
GLOBAL(cvar_t, v_lightgamma);               /* 37A1AC (lightgamma) */
GLOBAL(float, filterColor[3]);              /* 3775E0 */
GLOBAL(float, filterBrightness);            /* 3775EC */
/* pow with the arguments as the original passes them to _CIpow (22EC8C): unrounded x87 values (as w20.h) */
double pow(double x, double y);
#if defined(DECOMP_TEST) && defined(XREAL_X87)
static __attribute__((noinline, unused)) xreal pow_x87_w36(xreal x, xreal y)
{
    xreal r;
    __asm__ volatile("call *%3" : "=t"(r) : "0"(y), "u"(x), "r"(0x22EC8C) : "st(1)", "ecx", "edx", "cc", "memory");
    return r;
}
#else
#define pow_x87_w36(x, y) pow((x), (y))
#endif

/* ---- gl_warp.c ---- */
#define SUBDIVIDE_SIZE 64.0f
GLOBAL(msurface_t *, warpface);             /* 6CE180 */
glpoly_t *AllocGLPoly(int numverts);                /* 0B34E0: a glpoly_t (0x14) and its vertices on the hunk */
double floor(double x);

unsigned long GetTickCount(void);                   /* 200487 (XAPI) */
void *memcpy(void *d, const void *s, unsigned n);

/* ---- this module ---- */
void R_AddDynamicLights(msurface_t *surf);
void BoundPoly(int numverts, float *verts, vec3_t mins, vec3_t maxs);
void SubdividePolygon(int numverts, float *verts);
void GL_SubdivideSurface(msurface_t *fa);
int R_DecalClipInside(float *vert, int edge);
void R_DecalClipIntersect(float *one, float *two, int edge, float *out);
int R_DecalClipEdge(int edge, float *vert, int vertCount, float *out);
void R_DecalVertsLight(float *v, msurface_t *psurf, int vertCount);
float *R_DecalVertsClip(float *pOutVerts, decal_t *pdecal, msurface_t *psurf, texture_t *ptexture, int *pvertCount);
float *R_DecalVertsNoclip(decal_t *pdecal, msurface_t *psurf, texture_t *ptexture, int multitexture);
void R_DecalPoly(float *v, texture_t *ptexture, int vertCount);
void R_DecalMPoly(float *v, texture_t *ptexture, msurface_t *psurf, int vertCount);
#endif
