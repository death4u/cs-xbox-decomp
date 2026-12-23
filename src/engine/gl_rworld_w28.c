/* gl_rworld_w28.c - the world's BSP walk (GoldSrc gl_rsurf.c), agent w28 */
#define W25_DEFINES_R_MarkLeaves
#define W28_DEFINES_R_WalkLeafSurfaces
#define W28_DEFINES_R_RecursiveWorldNode
#include "r_w28.h"

/* 051E80: R_WalkLeafSurfaces: r_leafSurfaceFunc for every mark surface of every leaf under node (the world mesh's
 * bounds and surface list, R_DrawWorldNodes) */
void R_WalkLeafSurfaces(mnode_t *node)
{
    while (node->contents != CONTENTS_SOLID) {
        if (node->contents < 0) {
            mleaf_t *pleaf = (mleaf_t *)node;
            msurface_t **mark = pleaf->firstmarksurface;
            int c;
            for (c = pleaf->nummarksurfaces; c; c--)
                r_leafSurfaceFunc(*mark++);
            return;
        }
        R_WalkLeafSurfaces(node->children[0]);
        node = node->children[1];
    }
}

/* 051F40: R_RecursiveWorldNode: front to back through the visible, unculled nodes; marks the surfaces of the leaves
 * reached and stores their entity fragments, then on the way back draws (or, with gl_texsort, chains by texture) the
 * node's surfaces that face the viewer; sky and water surfaces go on their own chains */
void R_RecursiveWorldNode(mnode_t *node)
{
    mplane_t *plane;
    msurface_t *surf;
    double dot;
    int c, side;

    while (node->contents != CONTENTS_SOLID) {
        if (node->visframe != r_visframecount)
            return;
        if (R_CullBox(node->minmaxs + 3, node->minmaxs))   /* (the Xbox passes the corners in this order) */
            return;
        if (node->contents < 0) {
            mleaf_t *pleaf = (mleaf_t *)node;
            msurface_t **mark = pleaf->firstmarksurface;
            for (c = pleaf->nummarksurfaces; c; c--)
                (*mark++)->visframe = r_framecount;
            if (pleaf->efrags)
                R_StoreEfrags(&pleaf->efrags);
            return;
        }
        plane = node->plane;
        switch (plane->type) {
        case PLANE_X: dot = modelorg[0] - plane->dist; break;
        case PLANE_Y: dot = modelorg[1] - plane->dist; break;
        case PLANE_Z: dot = modelorg[2] - plane->dist; break;
        default: dot = modelorg[2] * plane->normal[2] + modelorg[1] * plane->normal[1] + modelorg[0] * plane->normal[0] - plane->dist; break;
        }
        side = !(dot >= 0);
        R_RecursiveWorldNode(node->children[side]);

        c = node->numsurfaces;
        if (c) {
            surf = cl_worldmodel->surfaces + node->firstsurface;
            if (dot < -BACKFACE_EPSILON)
                side = SURF_PLANEBACK;
            else if (dot > BACKFACE_EPSILON)
                side = 0;
            for (; c; c--, surf++) {
                if (surf->visframe != r_framecount)
                    continue;
                if (!(surf->flags & SURF_UNDERWATER) && ((surf->flags >> 1) & 1) != (dot < 0))
                    continue;   /* wrong side */
                if (gl_texsort) {
                    if (mirror && surf->texinfo->texture == cl_worldmodel->textures[mirrortexturenum])
                        continue;
                    surf->texturechain = surf->texinfo->texture->texturechain;
                    surf->texinfo->texture->texturechain = surf;
                } else if (surf->flags & SURF_DRAWSKY) {
                    surf->texturechain = skychain;
                    skychain = surf;
                } else if (surf->flags & SURF_DRAWTURB) {
                    surf->texturechain = waterchain;
                    waterchain = surf;
                } else {
                    r_skipBaseTexture = 1;
                    if (jcab_render_bsp_value == 0)
                        r_skipBaseTexture = 0;
                    R_RenderBrushPoly(surf, 0);
                    r_skipBaseTexture = 0;
                }
            }
        }
        node = node->children[side == 0];
    }
}

/* 052380: R_MarkLeaves: the leaves (and their parents) in the view leaf's PVS get this visframe; r_novis: all */
void R_MarkLeaves(void)
{
    byte solid[4096];
    byte *vis;
    mnode_t *node;
    int i;

    if (r_oldviewleaf == r_viewleaf && !r_novis.value)
        return;
    if (mirror)
        return;
    r_visframecount++;
    r_oldviewleaf = r_viewleaf;
    if (r_novis.value) {
        vis = solid;
        Q_memset(solid, 0xFF, (cl_worldmodel->numleafs + 7) >> 3);
    } else {
        vis = Mod_LeafPVS(r_viewleaf, cl_worldmodel);
    }
    for (i = 0; i < cl_worldmodel->numleafs; i++) {
        if (vis[i >> 3] & (1 << (i & 7))) {
            node = (mnode_t *)&cl_worldmodel->leafs[i + 1];
            do {
                if (node->visframe == r_visframecount)
                    break;
                node->visframe = r_visframecount;
                node = node->parent;
            } while (node);
        }
    }
}
