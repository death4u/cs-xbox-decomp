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
unsigned long GetTickCount(void);                   /* 200487 (XAPI) */
void *memcpy(void *d, const void *s, unsigned n);

/* ---- this module ---- */
int R_DecalClipInside(float *vert, int edge);
void R_DecalClipIntersect(float *one, float *two, int edge, float *out);
int R_DecalClipEdge(int edge, float *vert, int vertCount, float *out);
void R_DecalVertsLight(float *v, msurface_t *psurf, int vertCount);
float *R_DecalVertsClip(float *pOutVerts, decal_t *pdecal, msurface_t *psurf, texture_t *ptexture, int *pvertCount);
float *R_DecalVertsNoclip(decal_t *pdecal, msurface_t *psurf, texture_t *ptexture, int multitexture);
void R_DecalPoly(float *v, texture_t *ptexture, int vertCount);
void R_DecalMPoly(float *v, texture_t *ptexture, msurface_t *psurf, int vertCount);
#endif
