/* gl_decalcreate_w31.c - placing a decal on a surface (GoldSrc r_decal.c), agent w31 */
#define W31_DEFINES_R_DecalCreate
#include "r_w31.h"

/* 054000: R_DecalIntersect (ecx = surf): the non-permanent decals of the surface that the new one (gDecalTexture at
 * x, y in surface fractions) would mostly cover: counted in *pcount; returns the closest */
decal_t *R_DecalIntersect(msurface_t *surf, int *pcount, float x, float y)
{
    texture_t *tex = surf->texinfo->texture, *ptex;
    decal_t *pdecal, *plast = 0;
    float texWidth, texHeight, maxWidth;
    int lastArea = 0xFFFF, dx, dy, dist;

    *pcount = 0;
    texWidth = (xreal)tex->width;
    texHeight = (xreal)tex->height;
    pdecal = surf->pdecals;
    x = texWidth * x + (xreal)(gDecalTexture->width >> 1);
    y = (xreal)(gDecalTexture->height >> 1) + texHeight * y;
    maxWidth = (xreal)gDecalTexture->width * 1.5;
    for (; pdecal; pdecal = pdecal->pnext) {
        ptex = Draw_DecalTexture(pdecal->texture);
        if (pdecal->flags & FDECAL_PERMANENT)
            continue;
        if (!((xreal)ptex->width <= maxWidth))
            continue;
        dx = Q_ftol(x - (texWidth * pdecal->dx + (xreal)(ptex->width >> 1)));
        if (dx < 0)
            dx = -dx;
        dy = Q_ftol(y - (texHeight * pdecal->dy + (xreal)(ptex->height >> 1)));
        if (dy < 0)
            dy = -dy;
        if (dy > dx)
            dist = Q_ftol(dx * 0.5 + dy);
        else
            dist = Q_ftol(dy * 0.5 + dx);
        if ((xreal)dist * pdecal->scale < 8.0f) {
            (*pcount)++;
            if (!plast || dist <= lastArea) {
                plast = pdecal;
                lastArea = dist;
            }
        }
    }
    return plast;
}

/* 0541E0: R_DecalCreate (esi = psurface): a new decal on the surface (replacing the closest one it covers when it
 * covers 4 or more), appended to the surface's list */
void R_DecalCreate(msurface_t *psurface, int textureIndex, float scale, float x, float y)
{
    decal_t *pdecal, *pold, *tmp;
    int count;

    pold = R_DecalIntersect(psurface, &count, x, y);
    if (count < 4)
        pold = 0;
    pdecal = R_DecalAlloc(pold);
    pdecal->flags = gDecalFlags;
    pdecal->dx = x;
    pdecal->dy = y;
    pdecal->texture = textureIndex;
    pdecal->pnext = 0;
    if (!psurface->pdecals) {
        psurface->pdecals = pdecal;
    } else {
        for (tmp = psurface->pdecals; tmp->pnext; tmp = tmp->pnext)
            ;
        tmp->pnext = pdecal;
    }
    pdecal->psurface = psurface;
    pdecal->scale = scale;
    pdecal->entityIndex = gDecalEntity;
}
