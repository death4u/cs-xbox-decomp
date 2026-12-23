/* gl_refrag_w16.c - entity fragments and light styles of the renderer (GoldSrc gl_refrag.c / gl_rlight.c),
 * from 0x04B4D0, agent w16. */
#include "model_w10.h"
#include "w16_test_redirect.h"

#define MAX_VISEDICTS 512
#define MAX_LIGHTSTYLES 64
#define ET_FRAGMENTED 4
/* the client's entity: only the fields used here (cl_entity_c2.h has the client DLL's view of the same struct) */
typedef struct {
    byte _x0[0x70C];
    model_t *model;                 /* +70C */
    byte _x710[0x71C - 0x710];
    int visframe;                   /* +71C */
    byte _x720[0x74C - 0x720];
} cl_entity_w16_t;
_Static_assert(sizeof(cl_entity_w16_t) == 0x74C, "cl_entity_t");
typedef struct efrag_s {
    mleaf_t *leaf;
    struct efrag_s *leafnext;       /* +04 */
    cl_entity_w16_t *entity;        /* +08 */
    struct efrag_s *entnext;        /* +0C */
} efrag_t;
typedef struct { int length; char map[64]; } lightstyle_t;   /* 0x44 */

GLOBAL(int, r_framecount);                      /* 6E7FA0 */
GLOBAL(int, cl_numvisedicts);                   /* 749D20 */
GLOBAL(double, cl_time);                        /* 74A290: cl.time */
GLOBAL(lightstyle_t, cl_lightstyle[MAX_LIGHTSTYLES]);   /* 7863E0 */
GLOBAL(int, d_lightstylevalue[256]);            /* 6E7BA0 */
void Sys_Error(const char *fmt, ...);           /* 0AC090 */
int CL_AddVisibleEntity(int entityType, cl_entity_w16_t *ent);   /* 01C910 (edi = type, esi = ent): the game's AddEntity */
void R_StoreEfrags(efrag_t **ppefrag);
void R_AnimateLight(void);

/* 04B4D0: R_StoreEfrags (eax = ppefrag): the entities of a visible leaf become visible entities once per frame */
void R_StoreEfrags(efrag_t **ppefrag)
{
    efrag_t *pefrag;
    cl_entity_w16_t *pent;
    while ((pefrag = *ppefrag) != 0) {
        pent = pefrag->entity;
        switch (pent->model->type) {
        case mod_brush:
        case mod_sprite:
        case mod_alias:
            if (pent->visframe != r_framecount && cl_numvisedicts < MAX_VISEDICTS && CL_AddVisibleEntity(ET_FRAGMENTED, pent))
                pent->visframe = r_framecount;
            ppefrag = &pefrag->leafnext;
            break;
        default:
            Sys_Error("R_StoreEfrags: Bad entity type %d\n", pent->model->type);
        }
    }
}

/* 04B550: R_AnimateLight: the light style values for this time, 10 steps a second ('a' = 0, 'm' = 264) */
void R_AnimateLight(void)
{
    int i = Q_ftol(cl_time * 10.0), j, k;
    for (j = 0; j < MAX_LIGHTSTYLES; j++) {
        if (!cl_lightstyle[j].length) {
            d_lightstylevalue[j] = 256;
            continue;
        }
        k = i % cl_lightstyle[j].length;
        k = cl_lightstyle[j].map[k] - 'a';
        d_lightstylevalue[j] = k * 22;
    }
}

/* ---- dynamic lights (gl_rlight.c) ---- */
typedef struct { vec3_t origin; float radius; byte color[4]; float die, decay, minlight; int key, dark; } dlight_t;   /* 0x28 */
GLOBAL(float, v_blend[4]);                      /* 5E4320 */
GLOBAL(int, r_dlightframecount);                /* 6E88AC */
GLOBAL(model_t *, cl_worldmodel);               /* 778A68: cl.worldmodel */
void AddLightBlend(float r, float g, float b, float a2);
void R_MarkLights(dlight_t *light, int bit, mnode_t *node);

/* 04B5B0: AddLightBlend: blends a colour into v_blend (the Xbox build blends red from the old green) */
void AddLightBlend(float r, float g, float b, float a2)
{
    xreal a, t, it, g1;
    a = (1.0f - (xreal)v_blend[3]) * a2 + v_blend[3];
    v_blend[3] = a;
    t = a2 / a;
    it = 1.0f - t;
    g1 = v_blend[1] * it;
    v_blend[0] = (xreal)r * t + g1;
    v_blend[1] = (xreal)g * t + g1;
    v_blend[2] = it * v_blend[2] + (xreal)b * t;
}

/* 04B870: R_MarkLights: flags the world surfaces a dynamic light reaches (dlightbits are not cleared on a new frame
 * here, unlike GoldSrc) */
void R_MarkLights(dlight_t *light, int bit, mnode_t *node)
{
    mplane_t *splitplane;
    msurface_t *surf;
    mtexinfo_t *tex;
    float dist;
    int i, s, t, rad;
    while (node->contents >= 0) {
        splitplane = node->plane;
        dist = (xreal)splitplane->normal[2] * light->origin[2] + (xreal)splitplane->normal[1] * light->origin[1]
             + (xreal)splitplane->normal[0] * light->origin[0] - splitplane->dist;
        if (dist > light->radius) {
            node = node->children[0];
            continue;
        }
        if (dist < -light->radius) {
            node = node->children[1];
            continue;
        }
        surf = cl_worldmodel->surfaces + node->firstsurface;
        for (i = 0; i < node->numsurfaces; i++, surf++) {
            xreal l = light->radius - (xreal)__builtin_fabsf(dist);
            if (l < light->minlight) continue;
            tex = surf->texinfo;
            s = Q_ftol((xreal)tex->vecs[0][2] * light->origin[2] + (xreal)tex->vecs[0][1] * light->origin[1]
                       + (xreal)light->origin[0] * tex->vecs[0][0] + tex->vecs[0][3] - (xreal)surf->texturemins[0]);
            t = Q_ftol((xreal)tex->vecs[1][0] * light->origin[0] + (xreal)tex->vecs[1][2] * light->origin[2]
                       + (xreal)tex->vecs[1][1] * light->origin[1] + tex->vecs[1][3] - (xreal)surf->texturemins[1]);
            rad = Q_ftol(l - light->minlight);
            if (s > -rad && t > -rad && s <= surf->extents[0] + rad && t <= surf->extents[1] + rad) {
                if (surf->dlightframe != r_dlightframecount) surf->dlightframe = r_dlightframecount;
                surf->dlightbits |= bit;
            }
        }
        R_MarkLights(light, bit, node->children[0]);
        node = node->children[1];
    }
}
