/* gl_rlmap_w31.c - lightmap pages and surface polygons at map load (GoldSrc gl_rsurf.c), agent w31 */
#define W31_DEFINES_AllocBlock
#define W31_DEFINES_BuildSurfaceDisplayList
#include "r_w31.h"

/* 0524A0: AllocBlock (ecx = w): a w x h place in a lightmap page, in steps of 4 texels (the Xbox pages are 128 x 128
 * texels, 32 columns); returns the page */
int AllocBlock(int w, int h, int *x, int *y)
{
    int i, j, best, best2, bestx = 0, texnum;

    w = (w + 3) >> 2;
    h = (h + 3) >> 2;
    for (texnum = 0; texnum < MAX_LIGHTMAPS; texnum++) {
        best = BLOCK_WIDTH / 4;
        for (i = 0; i < BLOCK_WIDTH / 4 - w; i++) {
            best2 = 0;
            for (j = 0; j < w; j++) {
                if (allocated[texnum][i + j] >= best)
                    break;
                if (allocated[texnum][i + j] > best2)
                    best2 = allocated[texnum][i + j];
            }
            if (j == w) {
                *x = i * 4;
                *y = best2 * 4;
                bestx = i;
                best = best2;
            }
        }
        if (best + h > BLOCK_HEIGHT / 4)
            continue;
        for (i = 0; i < w; i++)
            allocated[texnum][bestx + i] = best + h;
        return texnum;
    }
    Sys_Error("AllocBlock: full");
    return 0;
}

/* 0525B0: BuildSurfaceDisplayList (ecx = fa, eax = cursor): the surface's polygon (vertex positions, texture and
 * lightmap coordinates) taken from the block at *cursor; without gl_keeptjunctions colinear vertices are removed */
void BuildSurfaceDisplayList(msurface_t *fa, byte **cursor)
{
    medge_t *pedges = currentmodel->edges;
    int lnumverts = fa->numedges;
    glpoly_t *poly;
    float *vec;
    int i, j, lindex;

    poly = (glpoly_t *)*cursor;
    *cursor = (byte *)poly + sizeof(glpoly_t);
    poly->verts = (void *)*cursor;
    *cursor += lnumverts * VERTEXSIZE * sizeof(float);
    poly->next = fa->polys;
    poly->flags = fa->flags;
    fa->polys = poly;
    poly->numverts = lnumverts;

    for (i = 0; i < lnumverts; i++) {
        mtexinfo_t *ti;
        xreal s, t;
        lindex = currentmodel->surfedges[fa->firstedge + i];
        if (lindex > 0)
            vec = r_pcurrentvertbase[pedges[lindex].v[0]].position;
        else
            vec = r_pcurrentvertbase[pedges[-lindex].v[1]].position;
        ti = fa->texinfo;
        s = ((xreal)ti->vecs[0][1] * vec[1] + (xreal)ti->vecs[0][2] * vec[2] + (xreal)ti->vecs[0][0] * vec[0] + ti->vecs[0][3])
            / (xreal)ti->texture->width;
        t = ((xreal)ti->vecs[1][1] * vec[1] + (xreal)ti->vecs[1][2] * vec[2] + (xreal)ti->vecs[1][0] * vec[0] + ti->vecs[1][3])
            / (xreal)ti->texture->height;
        VectorCopy(vec, poly->verts[i]);
        poly->verts[i][3] = s;
        poly->verts[i][4] = t;

        ti = fa->texinfo;
        t = ((xreal)ti->vecs[1][1] * vec[1] + (xreal)ti->vecs[1][2] * vec[2] + (xreal)ti->vecs[1][0] * vec[0] + ti->vecs[1][3]
             - fa->texturemins[1] + fa->light_t * 16 + 8.0f) * (float)(1.0 / (BLOCK_HEIGHT * 16));
        s = ((xreal)ti->vecs[0][1] * vec[1] + (xreal)ti->vecs[0][2] * vec[2] + (xreal)ti->vecs[0][0] * vec[0] + ti->vecs[0][3]
             - fa->texturemins[0] + fa->light_s * 16 + 8.0f) * (float)(1.0 / (BLOCK_WIDTH * 16));
        poly->verts[i][5] = s;
        poly->verts[i][6] = t;
    }

    if (gl_keeptjunctions.value == 0 && !(fa->flags & SURF_UNDERWATER)) {
        for (i = 0; i < lnumverts; i++) {
            float *prev = poly->verts[(i + lnumverts - 1) % lnumverts];
            float *this = poly->verts[i];
            float *next = poly->verts[(i + 1) % lnumverts];
            xreal x1, x2, len, z;
            float y1, z1, y2, z2;

            /* the two directions, normalised; x stays on the x87 stack */
            x1 = (xreal)this[0] - prev[0];
            y1 = (xreal)this[1] - prev[1];
            z = (xreal)this[2] - prev[2];
            z1 = z;
            len = R_sqrt(z * z1 + (xreal)y1 * y1 + x1 * x1);
            if (len != 0) {
                len = 1.0f / len;
                x1 = x1 * len;
                y1 = y1 * len;
                z1 = len * z1;
            }
            x2 = (xreal)next[0] - prev[0];
            y2 = (xreal)next[1] - prev[1];
            z = (xreal)next[2] - prev[2];
            z2 = z;
            len = R_sqrt(z * z2 + (xreal)y2 * y2 + x2 * x2);
            if (len != 0) {
                len = 1.0f / len;
                x2 = x2 * len;
                y2 = y2 * len;
                z2 = len * z2;
            }
            if (__builtin_fabsl(x1 - x2) <= 0.001 && __builtin_fabsl((xreal)y1 - y2) <= 0.001
                && __builtin_fabsl((xreal)z1 - z2) <= 0.001) {
                for (j = i + 1; j < lnumverts; j++) {
                    int k;
                    for (k = 0; k < VERTEXSIZE; k++)
                        poly->verts[j - 1][k] = poly->verts[j][k];
                }
                nColinElim++;
                lnumverts--;
                i--;
            }
        }
    }
    poly->numverts = lnumverts;
}
