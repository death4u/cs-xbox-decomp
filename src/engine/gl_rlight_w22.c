/* gl_rlight_w22.c - dynamic lights and light sampling of the renderer (GoldSrc gl_rlight.c), agent w22. */
#include "r_w22.h"

/* 04B620: R_RenderDlight (esi = light): a flash-blend glow, a fan of 16 segments facing the viewer */
void R_RenderDlight(dlight_t *light)
{
    int i, j;
    float rad, v[3];
    double drad, s;
    xreal a, c;

    rad = light->radius * 0.35;
    v[0] = light->origin[0] - r_origin[0];
    v[1] = light->origin[1] - r_origin[1];
    v[2] = light->origin[2] - r_origin[2];
    if (R_sqrt((xreal)v[0] * v[0] + (xreal)v[1] * v[1] + (xreal)v[2] * v[2]) < rad) {
        /* the view is inside the light */
        AddLightBlend(1, 0.5, 0, light->radius * 0.0003);
        return;
    }
    qglBegin(GL_TRIANGLE_FAN);
    qglColor3f(0.2f, 0.1f, 0.0f);
    for (i = 0; i < 3; i++)
        v[i] = light->origin[i] - vpn[i] * rad;
    qglVertex3fv(v);
    qglColor3f(0, 0, 0);
    drad = rad;
    for (i = 16; i >= 0; i--) {
        a = i * (M_PI * 2 / 16);
        s = R_sin(a);
        c = R_cos(a);
        for (j = 0; j < 3; j++)
            v[j] = ((xreal)vright[j] * c + vup[j] * s) * drad + light->origin[j];
        qglVertex3fv(v);
    }
    qglEnd();
}

/* 04B790: R_RenderDlights: the glows of all live dynamic lights (gl_flashblend) */
void R_RenderDlights(void)
{
    int i;
    dlight_t *l;

    if (gl_flashblend_value == 0)
        return;
    r_dlightframecount = r_framecount + 1;   /* because the count hasn't advanced yet for this frame */
    qglDepthMask(0);
    qglDisable(GL_TEXTURE_2D);
    qglShadeModel(GL_SMOOTH);
    qglEnable(GL_BLEND);
    qglBlendFunc(GL_ONE, GL_ONE);
    l = cl_dlights;
    for (i = 0; i < MAX_DLIGHTS; i++, l++) {
        if (l->die < cl_time || l->radius == 0)
            continue;
        R_RenderDlight(l);
    }
    qglColor3f(1, 1, 1);
    qglDisable(GL_BLEND);
    qglEnable(GL_TEXTURE_2D);
    qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    qglDepthMask(1);
}

/* 04BA10: R_PushDlights: marks the world surfaces each live dynamic light reaches (not with gl_flashblend) */
void R_PushDlights(void)
{
    int i;
    dlight_t *l;

    if (gl_flashblend_value != 0)
        return;
    r_dlightframecount = r_framecount + 1;   /* because the count hasn't advanced yet for this frame */
    l = cl_dlights;
    for (i = 0; i < MAX_DLIGHTS; i++, l++) {
        if (l->die < cl_time || l->radius == 0)
            continue;
        R_MarkLights(l, 1 << i, cl_worldmodel->nodes);
    }
}

/* p4: the light-lookup cache (R_LightVec, and the sky test of R_StudioDynamicLightEngine), see LightCache_* below.
 * RecursiveLightPoint records the one thing its result depends on besides the light styles: the lightmap sample it
 * returns from (and whether it set lightspot / lightplane) */
static const color24 *s_lpSample; static msurface_t *s_lpSurf; static int s_lpSpot;
extern int g_lightCache;
colorVec LightCache_Point(const vec3_t start, const vec3_t end);

/* 04BA90: RecursiveLightPoint: the light at the first world surface the line start..end hits */
RETAGG colorVec RecursiveLightPoint(mnode_t *node, const vec3_t start, const vec3_t end)
{
    colorVec c;
    xreal front, frac;
    float back;
    int side, i, s, t, ds, dt, maps, size;
    mplane_t *plane;
    vec3_t mid;
    msurface_t *surf;
    mtexinfo_t *tex;
    color24 *lightmap;
    unsigned r, g, b;

    if (node->contents < 0) {
        c.r = c.g = c.b = c.a = 0;   /* didn't hit anything */
        return c;
    }
    /* calculate mid point */
    plane = node->plane;
    front = (xreal)plane->normal[2] * start[2] + (xreal)plane->normal[1] * start[1] + (xreal)plane->normal[0] * start[0] - plane->dist;
    back = (xreal)plane->normal[0] * end[0] + (xreal)plane->normal[2] * end[2] + (xreal)plane->normal[1] * end[1] - plane->dist;
    side = front < 0;
    if ((back < 0) == side)
        return RecursiveLightPoint(node->children[side], start, end);
    frac = front / (front - back);
    mid[0] = (end[0] - start[0]) * frac + start[0];
    mid[1] = (end[1] - start[1]) * frac + start[1];
    mid[2] = (end[2] - start[2]) * frac + start[2];

    /* go down front side */
    c = RecursiveLightPoint(node->children[side], start, mid);
    if (c.r || c.g || c.b)
        return c;   /* hit something */
    if ((back < 0) == side)
        return c;   /* didn't hit anything */

    /* check for impact on this node */
    VectorCopy(mid, lightspot);
    lightplane = plane;
    s_lpSpot = 1;
    surf = cl_worldmodel->surfaces + node->firstsurface;
    for (i = 0; i < node->numsurfaces; i++, surf++) {
        if (surf->flags & SURF_DRAWTILED)
            continue;   /* no lightmaps */
        tex = surf->texinfo;
        s = Q_ftol((xreal)mid[2] * tex->vecs[0][2] + (xreal)mid[1] * tex->vecs[0][1] + (xreal)mid[0] * tex->vecs[0][0] + tex->vecs[0][3]);
        t = Q_ftol((xreal)mid[2] * tex->vecs[1][2] + (xreal)mid[1] * tex->vecs[1][1] + (xreal)mid[0] * tex->vecs[1][0] + tex->vecs[1][3]);
        if (s < surf->texturemins[0] || t < surf->texturemins[1])
            continue;
        ds = s - surf->texturemins[0];
        dt = t - surf->texturemins[1];
        if (ds > surf->extents[0] || dt > surf->extents[1])
            continue;
        if (!surf->samples)
            return c;
        ds >>= 4;
        dt >>= 4;
        size = (surf->extents[0] >> 4) + 1;
        lightmap = (color24 *)surf->samples + dt * size + ds;
        s_lpSample = lightmap; s_lpSurf = surf;
        r = c.r; g = c.g; b = c.b;
        for (maps = 0; maps < MAXLIGHTMAPS && surf->styles[maps] != 255; maps++) {
            int scale = d_lightstylevalue[surf->styles[maps]];
            r += lightmap->r * scale;
            g += lightmap->g * scale;
            b += lightmap->b * scale;
            lightmap += ((surf->extents[1] >> 4) + 1) * size;
        }
        c.r = r >> 8;
        c.g = g >> 8;
        c.b = b >> 8;
        if (!c.r)
            c.r = 1;
        return c;
    }
    /* go down back side */
    return RecursiveLightPoint(node->children[!side], mid, end);
}

/* 04BE50: R_LightVec (edi = result): the light along start..end plus the ambient light, 255 without light data */
RETAGG colorVec R_LightVec(const vec3_t start, const vec3_t end)
{
    colorVec c;

    if (!cl_worldmodel->lightdata) {
        c.r = c.g = c.b = 255;
        c.a = 0;
        return c;
    }
    c = g_lightCache ? LightCache_Point(start, end) : RecursiveLightPoint(cl_worldmodel->nodes, start, end);
    c.r += r_refdef_ambientlight.r;
    c.g += r_refdef_ambientlight.g;
    c.b += r_refdef_ambientlight.b;
    if (c.r > 255) c.r = 255;
    if (c.g > 255) c.g = 255;
    if (c.b > 255) c.b = 255;
    return c;
}

/* 04BF10: R_LightPoint (eax = p, esi = result): the light on the floor below p */
RETAGG colorVec R_LightPoint(const vec3_t p)
{
    vec3_t end;

    end[0] = p[0];
    end[1] = p[1];
    end[2] = p[2] - 2048;
    return R_LightVec(p, end);
}

/* ---- p4: light-lookup cache (not in the original; docs/v3k.md "Round 14").
 * R_StudioDynamicLightEngine makes five world lookups per studio model per frame (the sky test along sv_skyvec with
 * SurfaceAtPoint, then four R_LightVec rays), each a walk down the world's node tree. For a given world and ray the
 * walk always ends at the same place, so the cache keeps, per ray (the six coordinates' bits), what the walk found:
 * - RecursiveLightPoint: the lightmap sample it returned from (or none), and the lightspot / lightplane it left;
 *   the colour is then recomputed from that sample with the current d_lightstylevalue, exactly as the walk does,
 *   so animated light styles stay exact;
 * - SurfaceAtPoint (world nodes): the surface (a pure function of the ray).
 * A new world (GL_BuildLightmaps) bumps the generation. Off in the test build (its tests change the world between
 * cases without a new map); test_lightcache_real_p4 runs it on real maps against the original. */
#ifdef DECOMP_TEST
int g_lightCache = 0;
#else
int g_lightCache = 1;
#endif
unsigned g_lightCacheGen = 1;
#define LC_SIZE 512
typedef struct {
    unsigned key[6], gen;
    const void *nodes;
    const color24 *sample;      /* RecursiveLightPoint: where it returned (NULL: no light found) */
    msurface_t *surf;           /* its surface; SurfaceAtPoint: the result */
    int spot;                   /* lightspot / lightplane were set by the walk: their final values */
    vec3_t lightspot;
    mplane_t *lightplane;
} lightcache_t;
static lightcache_t s_lcPoint[LC_SIZE], s_lcSurf[LC_SIZE];
static inline lightcache_t *LightCache_Find(lightcache_t *table, const float *start, const float *end, int *hit)
{
    const unsigned *a = (const unsigned *)start, *b = (const unsigned *)end;     /* the bits (-fno-strict-aliasing) */
    unsigned k[6] = { a[0], a[1], a[2], b[0], b[1], b[2] }, h = 2166136261u;
    for (int i = 0; i < 6; i++) h = (h ^ k[i]) * 16777619u;
    lightcache_t *e = &table[(h ^ (h >> 15)) & (LC_SIZE - 1)];
    *hit = e->gen == g_lightCacheGen && e->nodes == cl_worldmodel->nodes && e->key[0] == k[0] && e->key[1] == k[1]
        && e->key[2] == k[2] && e->key[3] == k[3] && e->key[4] == k[4] && e->key[5] == k[5];
    if (!*hit) {
        for (int i = 0; i < 6; i++) e->key[i] = k[i];
        e->gen = g_lightCacheGen; e->nodes = cl_worldmodel->nodes;
    }
    return e;
}
/* RecursiveLightPoint(cl_worldmodel->nodes, start, end), same result and same lightspot / lightplane */
colorVec LightCache_Point(const vec3_t start, const vec3_t end)
{
    colorVec c;
    int hit;
    lightcache_t *e = LightCache_Find(s_lcPoint, start, end, &hit);
    if (!hit) {
        s_lpSample = 0; s_lpSurf = 0; s_lpSpot = 0;
        c = RecursiveLightPoint(cl_worldmodel->nodes, start, end);
        e->sample = s_lpSample; e->surf = s_lpSurf; e->spot = s_lpSpot;
        if (s_lpSpot) { VectorCopy(lightspot, e->lightspot); e->lightplane = lightplane; }
        return c;
    }
    if (e->spot) { VectorCopy(e->lightspot, lightspot); lightplane = e->lightplane; }
    c.r = c.g = c.b = c.a = 0;
    if (!e->sample) return c;
    /* as RecursiveLightPoint's return from the surface */
    const msurface_t *surf = e->surf;
    const color24 *lightmap = e->sample;
    int size = (surf->extents[0] >> 4) + 1, maps;
    unsigned r = 0, g = 0, b = 0;
    for (maps = 0; maps < MAXLIGHTMAPS && surf->styles[maps] != 255; maps++) {
        int scale = d_lightstylevalue[surf->styles[maps]];
        r += lightmap->r * scale;
        g += lightmap->g * scale;
        b += lightmap->b * scale;
        lightmap += ((surf->extents[1] >> 4) + 1) * size;
    }
    c.r = r >> 8;
    c.g = g >> 8;
    c.b = b >> 8;
    if (!c.r)
        c.r = 1;
    return c;
}
msurface_t *SurfaceAtPoint(model_t *pModel, mnode_t *node, const float *start, const float *end);   /* 0770C0 */
/* SurfaceAtPoint(cl_worldmodel, cl_worldmodel->nodes, start, end) */
msurface_t *LightCache_Surface(const float *start, const float *end)
{
    int hit;
    lightcache_t *e = LightCache_Find(s_lcSurf, start, end, &hit);
    if (!hit) e->surf = SurfaceAtPoint(cl_worldmodel, cl_worldmodel->nodes, start, end);
    return e->surf;
}
