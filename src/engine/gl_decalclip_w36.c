/* gl_decalclip_w36.c - a decal's polygon: the surface polygon in decal coordinates, clipped to the decal square
 * (GoldSrc gl_rsurf.c: Inside, Intersect, SHClip, R_DecalVertsClip, R_DecalVertsLight, R_DecalVertsNoclip), agent w36 */
#define W36_DEFINES_R_DecalClipInside
#define W36_DEFINES_R_DecalClipIntersect
#define W36_DEFINES_R_DecalClipEdge
#define W36_DEFINES_R_DecalVertsLight
#define W36_DEFINES_R_DecalVertsClip
#define W36_DEFINES_R_DecalVertsNoclip
#include "r_w36.h"

/* 054270: R_DecalClipInside (eax = vert, ecx = edge): is the vertex on the inner side of the edge of the decal square
 * (0: s > 0, 1: s < 1, 2: t > 0, 3: t < 1) */
int R_DecalClipInside(float *vert, int edge)
{
    switch (edge) {
    case 0:
        if (vert[3] > 0.0)
            return 1;
        return 0;
    case 1:
        if (vert[3] < 1.0)
            return 1;
        return 0;
    case 2:
        if (vert[4] > 0.0)
            return 1;
        return 0;
    case 3:
        if (vert[4] < 1.0)
            return 1;
        return 0;
    }
    return 0;
}

/* 0542D0: R_DecalClipIntersect (eax = one, edx = two, esi = edge, ecx = out): where the segment one-two crosses the edge */
void R_DecalClipIntersect(float *one, float *two, int edge, float *out)
{
    xreal t;

    if (edge < 2) {
        if (edge == 0) {
            t = one[3] / (one[3] - two[3]);
            out[3] = 0;
        } else {
            t = (one[3] - 1.0) / (one[3] - two[3]);
            out[3] = 1;
        }
        out[4] = (two[4] - one[4]) * t + one[4];
    } else {
        if (edge == 2) {
            t = one[4] / (one[4] - two[4]);
            out[4] = 0;
        } else {
            t = (one[4] - 1.0) / (one[4] - two[4]);
            out[4] = 1;
        }
        out[3] = (two[3] - one[3]) * t + one[3];
    }
    out[0] = (two[0] - one[0]) * t + one[0];
    out[1] = (two[1] - one[1]) * t + one[1];
    out[2] = (two[2] - one[2]) * t + one[2];
}

/* 054380: R_DecalClipEdge (stack edge, edx = vert, eax = vertCount, ecx = out): Sutherland-Hodgman against one edge
 * (SHClip's inner step); returns the number of output vertices */
int R_DecalClipEdge(int edge, float *vert, int vertCount, float *out)
{
    int j, outCount = 0;
    float *s, *p;

    s = &vert[(vertCount - 1) * VERTEXSIZE];
    for (j = 0; j < vertCount; j++) {
        p = &vert[j * VERTEXSIZE];
        if (R_DecalClipInside(p, edge)) {
            if (R_DecalClipInside(s, edge)) {
                memcpy(out, p, sizeof(float) * VERTEXSIZE);
                outCount++;
                out += VERTEXSIZE;
            } else {
                R_DecalClipIntersect(s, p, edge, out);
                out += VERTEXSIZE;
                outCount++;
                memcpy(out, p, sizeof(float) * VERTEXSIZE);
                outCount++;
                out += VERTEXSIZE;
            }
        } else if (R_DecalClipInside(s, edge)) {
            R_DecalClipIntersect(p, s, edge, out);
            out += VERTEXSIZE;
            outCount++;
        }
        s = p;
    }
    return outCount;
}

/* 054500: R_DecalVertsLight (stack v, ecx = psurf, edx = vertCount): lightmap coordinates of the decal vertices */
void R_DecalVertsLight(float *v, msurface_t *psurf, int vertCount)
{
    int j;
    mtexinfo_t *tex;
    xreal s, t;

    for (j = 0; j < vertCount; j++, v += VERTEXSIZE) {
        tex = psurf->texinfo;
        t = (tex->vecs[1][2] * v[2] + tex->vecs[1][1] * v[1]) + tex->vecs[1][0] * v[0] + tex->vecs[1][3];
        t = t - psurf->texturemins[1] + (psurf->light_t * 16) + 8.0f;
        t = t * (1.0 / (BLOCK_HEIGHT * 16));
        s = (tex->vecs[0][2] * v[2] + tex->vecs[0][1] * v[1]) + tex->vecs[0][0] * v[0] + tex->vecs[0][3];
        s = s - psurf->texturemins[0] + (psurf->light_s * 16) + 8.0f;
        s = s * (1.0 / (BLOCK_WIDTH * 16));
        v[5] = s;
        v[6] = t;
    }
}

/* 054800: R_DecalVertsClip (stack pOutVerts, edi = pdecal, edx = psurf, ecx = ptexture, stack pvertCount): the
 * surface polygon in decal coordinates (s, t in 0..1 over the decal), clipped to the decal square; pOutVerts NULL:
 * g_DecalClipVerts.  The first time (FDECAL_CLIPTEST) a decal whose clipped polygon is exactly the square gets
 * FDECAL_UNCLIPPED (its vertices are then cached, R_DecalVertsNoclip) */
float *R_DecalVertsClip(float *pOutVerts, decal_t *pdecal, msurface_t *psurf, texture_t *ptexture, int *pvertCount)
{
    texture_t *ptex = psurf->texinfo->texture;
    glpoly_t *poly;
    float *v, sscale, tscale;
    int j, outCount, flags;

    sscale = (xreal)ptex->width * pdecal->scale / (xreal)ptexture->width;
    tscale = (xreal)ptex->height * pdecal->scale / (xreal)ptexture->height;
    if (!pOutVerts)
        pOutVerts = g_DecalClipVerts[0];
    v = ((glpoly_t *)psurf->polys)->verts[0];
    for (j = 0; j < ((glpoly_t *)psurf->polys)->numverts; j++, v += VERTEXSIZE) {
        g_DecalClipVerts[j][0] = v[0];
        g_DecalClipVerts[j][1] = v[1];
        g_DecalClipVerts[j][2] = v[2];
        g_DecalClipVerts[j][3] = (v[3] - pdecal->dx) * sscale;
        g_DecalClipVerts[j][4] = (v[4] - pdecal->dy) * tscale;
        if (pdecal->flags & FDECAL_HFLIP)
            g_DecalClipVerts[j][3] = 1.0 - g_DecalClipVerts[j][3];
        if (pdecal->flags & FDECAL_VFLIP)
            g_DecalClipVerts[j][4] = 1.0 - g_DecalClipVerts[j][4];
    }
    poly = psurf->polys;
    outCount = R_DecalClipEdge(0, g_DecalClipVerts[0], poly->numverts, g_DecalClipVerts2[0]);
    outCount = R_DecalClipEdge(1, g_DecalClipVerts2[0], outCount, g_DecalClipVerts[0]);
    outCount = R_DecalClipEdge(2, g_DecalClipVerts[0], outCount, g_DecalClipVerts2[0]);
    outCount = R_DecalClipEdge(3, g_DecalClipVerts2[0], outCount, pOutVerts);
    if (outCount && (pdecal->flags & FDECAL_CLIPTEST)) {
        flags = (unsigned short)pdecal->flags & ~FDECAL_CLIPTEST;
        pdecal->flags = flags;
        if (outCount == 4) {
            v = pOutVerts;
            for (j = 0; j < 4; j++, v += VERTEXSIZE) {
                if ((v[3] != 0.0 && v[3] != 1.0) || (v[4] != 0.0 && v[4] != 1.0))
                    break;
            }
            if (j == 4)
                pdecal->flags = flags | FDECAL_UNCLIPPED;
        }
    }
    *pvertCount = outCount;
    return pOutVerts;
}

/* 054BA0: R_DecalVertsNoclip (ecx = pdecal, ebx = psurf): the vertices of an FDECAL_UNCLIPPED decal, from the cache
 * (computed and stored there, with lightmap coordinates when multitexturing, on a miss) */
float *R_DecalVertsNoclip(decal_t *pdecal, msurface_t *psurf, texture_t *ptexture, int multitexture)
{
    int decalIndex = pdecal - gDecalPool, outCount;
    decalcache_t *cache = &gDecalCache[decalIndex & (DECAL_CACHEENTRY - 1)];
    float *vlist;

    if (cache->decalIndex == decalIndex)
        return cache->decalVert[0];
    cache->decalIndex = decalIndex;
    vlist = R_DecalVertsClip(cache->decalVert[0], pdecal, psurf, ptexture, &outCount);
    if (multitexture)
        R_DecalVertsLight(vlist, psurf, 4);
    return vlist;
}

/* ---- p4 (round 4, docs/cpu_p4.md): the clipped polygon of a decal that is not FDECAL_UNCLIPPED, kept between frames.
 * R_DrawDecals clips such a decal against the decal square every frame (four Sutherland-Hodgman passes over the
 * surface polygon); the result is a pure function of the decal's dx, dy, scale and flags, its decal texture's size,
 * the surface's texture size and its polygon, all compared on every use (and the world generation, bumped by
 * GL_BuildLightmaps, for polygons rebuilt at the same address). A hit returns the stored polygon; the caller's
 * R_DecalVertsLight then writes the same lightmap coordinates again. Off in the test build (its tests rebuild the
 * scratch world between cases); test_decal_real_p4 runs it against the original on real maps. */
#ifdef DECOMP_TEST
int g_decalClipCache = 0;
#else
int g_decalClipCache = 1;
#endif
extern unsigned g_lightCacheGen;
#define DC_SIZE 256
typedef struct {
    unsigned gen;
    const decal_t *decal;
    const msurface_t *psurf;
    const void *poly;
    int numverts;
    unsigned dx, dy, scale;             /* the floats' bits */
    int flags;
    const texture_t *ptexture, *ptex;
    int tw, th, sw, sh;
    int count;
    float v[MAX_DECALCLIPVERT][VERTEXSIZE];
} decalclip_t;
static decalclip_t s_decalClip[DC_SIZE];
static inline unsigned FBits(float f) { union { float f; unsigned u; } x; x.f = f; return x.u; }
float *R_DecalVertsClipCached(decal_t *pdecal, msurface_t *psurf, texture_t *ptexture, int *pvertCount)
{
    decalclip_t *e = &s_decalClip[(pdecal - gDecalPool) & (DC_SIZE - 1)];
    const texture_t *ptex = psurf->texinfo->texture;
    const glpoly_t *poly = psurf->polys;
    if (e->gen == g_lightCacheGen && e->decal == pdecal && e->psurf == psurf && e->poly == poly && e->numverts == poly->numverts
        && e->dx == FBits(pdecal->dx) && e->dy == FBits(pdecal->dy) && e->scale == FBits(pdecal->scale) && e->flags == pdecal->flags
        && e->ptexture == ptexture && e->ptex == ptex && e->tw == ptexture->width && e->th == ptexture->height
        && e->sw == ptex->width && e->sh == ptex->height) {
        *pvertCount = e->count;
        return e->v[0];
    }
    e->gen = g_lightCacheGen; e->decal = pdecal; e->psurf = psurf; e->poly = poly; e->numverts = poly->numverts;
    e->dx = FBits(pdecal->dx); e->dy = FBits(pdecal->dy); e->scale = FBits(pdecal->scale);
    e->flags = pdecal->flags;           /* before the call: a first clip clears FDECAL_CLIPTEST, so the next use clips again */
    e->ptexture = ptexture; e->ptex = ptex; e->tw = ptexture->width; e->th = ptexture->height; e->sw = ptex->width; e->sh = ptex->height;
    float *v = R_DecalVertsClip(e->v[0], pdecal, psurf, ptexture, &e->count);
    *pvertCount = e->count;
    return v;
}
