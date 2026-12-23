/* gl_decalnode_w31.c - R_DecalNode (GoldSrc r_decal.c), agent w31: a file of its own so that its test calls the
 * original R_DecalCreate (tests/w31_thunks.py FORCE) */
#define W31_DEFINES_R_DecalNode
#include "r_w31.h"

/* 053230: R_DecalNode: the decal (gDecalPos, gDecalSize, gDecalTexture...) put on every surface of the model's nodes
 * within 4 units of its position whose texture space covers it; with FDECAL_CUSTOM the flips follow the texture axes */
void R_DecalNode(mnode_t *node, float flScale)
{
    mplane_t *splitplane;
    msurface_t *surf;
    mtexinfo_t *tex;
    float dist, scale, s, t, texmin0, texmin1;
    vec3_t normal, cross;
    int i, w, h;
    xreal d;

    if (!node)
        return;
    while (node->contents >= 0) {
        splitplane = node->plane;
        dist = (xreal)gDecalPos[2] * splitplane->normal[2] + (xreal)gDecalPos[1] * splitplane->normal[1]
             + (xreal)gDecalPos[0] * splitplane->normal[0] - splitplane->dist;
        if ((xreal)gDecalSize < dist) {
            node = node->children[0];
        } else if ((xreal)-gDecalSize > dist) {
            node = node->children[1];
        } else {
            if (dist < 4.0f && dist > -4.0f) {
                surf = gDecalModel->surfaces + node->firstsurface;
                for (i = 0; i < node->numsurfaces; i++, surf++) {
                    if (surf->flags & (SURF_DRAWTILED | SURF_DRAWTURB))
                        continue;
                    tex = surf->texinfo;
                    if (flScale == -1.0f)
                        scale = Length(tex->vecs[0]);
                    else
                        scale = flScale;
                    if (scale == 0)
                        continue;
                    w = Q_ftol((xreal)gDecalTexture->width * scale);
                    h = Q_ftol((xreal)gDecalTexture->height * scale);
                    texmin0 = surf->texturemins[0];
                    texmin1 = surf->texturemins[1];
                    s = (xreal)gDecalPos[2] * tex->vecs[0][2] + (xreal)gDecalPos[1] * tex->vecs[0][1]
                      + (xreal)gDecalPos[0] * tex->vecs[0][0] + tex->vecs[0][3] - texmin0 - w * 0.5;
                    t = (xreal)gDecalPos[2] * tex->vecs[1][2] + (xreal)gDecalPos[1] * tex->vecs[1][1]
                      + (xreal)gDecalPos[0] * tex->vecs[1][0] + tex->vecs[1][3] - texmin1 - h * 0.5;
                    if (!((xreal)-w < s) || !((xreal)-h < t))
                        continue;
                    if ((xreal)(surf->extents[0] + w) < s || (xreal)(surf->extents[1] + h) < t)
                        continue;
                    scale = 1.0 / scale;
                    s = ((xreal)texmin0 + s) / (xreal)tex->texture->width;
                    t = ((xreal)texmin1 + t) / (xreal)tex->texture->height;
                    if (gDecalFlags & FDECAL_CUSTOM) {
                        if (surf->flags & SURF_PLANEBACK) {
                            normal[0] = surf->plane->normal[0] * -1.0f;
                            normal[1] = surf->plane->normal[1] * -1.0f;
                            normal[2] = surf->plane->normal[2] * -1.0f;
                        } else {
                            VectorCopy(surf->plane->normal, normal);
                        }
                        CrossProduct(tex->vecs[0], normal, cross);
                        d = (xreal)cross[2] * surf->texinfo->vecs[1][2] + (xreal)cross[1] * surf->texinfo->vecs[1][1]
                          + (xreal)cross[0] * surf->texinfo->vecs[1][0];
                        if (d < 0)
                            gDecalFlags |= FDECAL_HFLIP;
                        else
                            gDecalFlags &= ~FDECAL_HFLIP;
                        CrossProduct(tex->vecs[1], normal, cross);
                        d = (xreal)cross[2] * surf->texinfo->vecs[0][2] + (xreal)cross[1] * surf->texinfo->vecs[0][1]
                          + (xreal)cross[0] * surf->texinfo->vecs[0][0];
                        if (gDecalFlags & FDECAL_HFLIP)
                            d = -d;
                        if (d > 0)
                            gDecalFlags |= FDECAL_VFLIP;
                        else
                            gDecalFlags &= ~FDECAL_VFLIP;
                    }
                    R_DecalCreate(surf, gDecalIndex, scale, s, t);
                }
            }
            R_DecalNode(node->children[0], flScale);
            node = node->children[1];
        }
        if (!node)
            return;
    }
}
