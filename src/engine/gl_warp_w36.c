/* gl_warp_w36.c - water and sky surfaces (GoldSrc gl_warp.c), agent w36.  The Xbox draws water through
 * R_DrawSurfaceVerticesUP; EmitWaterPolys is left with the gl_wireframe outlines. */
#define W28_DEFINES_EmitWaterPolys      /* (on w28's FORCE list) */
#define W36_DEFINES_BoundPoly
#define W36_DEFINES_SubdividePolygon
#include "r_w36.h"
#undef GL_SubdivideSurface     /* (w10's redirect: defined here) */

/* 057660: EmitWaterPolys (eax = fa): with gl_wireframe, the outlines of the warped water polygons (waves of the
 * entity's scale, downwards when seen from below); direction: the vertices in reverse order */
void EmitWaterPolys(msurface_t *fa, int direction)
{
    glpoly_t *p;
    float *v;
    float scale, nv[3];
    int i;

    if (gl_wireframe_value == 0)
        return;
    if (((glpoly_t *)fa->polys)->verts[0][2] < r_refdef_vieworg[2])
        scale = r_currententity->curstate.scale;
    else
        scale = -r_currententity->curstate.scale;
    if (gl_wireframe_value == 2.0f)
        qglDisable(GL_DEPTH_TEST);
    qglColor3f(1.0f, 1.0f, 1.0f);
    for (p = fa->polys; p; p = p->next) {
        qglBegin(GL_LINE_LOOP);
        if (direction)
            v = p->verts[p->numverts - 1];
        else
            v = p->verts[0];
        for (i = 0; i < p->numverts; i++) {
            nv[0] = v[0];
            nv[1] = v[1];
            nv[2] = ((turbsin[Q_ftol(nv[0] * 5.0f + cl_time * 171.0 - nv[1]) & 255] + 8.0f) * 0.8
                     + (turbsin[Q_ftol(cl_time * 160.0 + nv[1] + nv[0]) & 255] + 8.0f)) * scale + v[2];
            qglVertex3fv(nv);
            if (direction)
                v -= VERTEXSIZE * 2;
            v += VERTEXSIZE;
        }
        qglEnd();
    }
    if (gl_wireframe_value == 2.0f)
        qglEnable(GL_DEPTH_TEST);
}

/* 056CD0: BoundPoly (eax = numverts, edx = mins, esi = maxs) */
void BoundPoly(int numverts, float *verts, vec3_t mins, vec3_t maxs)
{
    int i, j;
    float *v;

    mins[0] = mins[1] = mins[2] = 9999;
    maxs[0] = maxs[1] = maxs[2] = -9999;
    v = verts;
    for (i = 0; i < numverts; i++)
        for (j = 0; j < 3; j++, v++) {
            if (*v < mins[j])
                mins[j] = *v;
            if (*v > maxs[j])
                maxs[j] = *v;
        }
}

/* 056D70: SubdividePolygon: the polygon cut on the 64-unit grid until no piece spans a grid line by 8 units or more;
 * each piece becomes a glpoly_t of warpface (texture s t unscaled, lightmap coordinates in the page).  verts needs room
 * for one vertex more (the wrap) */
void SubdividePolygon(int numverts, float *verts)
{
    int i, j, k, f, b;
    vec3_t mins, maxs;
    float m, *v, frac, s, t;
    vec3_t front[64], back[64];
    float dist[64];
    glpoly_t *poly;
    xreal mm;

    if (numverts > 60)
        Sys_Error("numverts = %i", numverts);
    BoundPoly(numverts, verts, mins, maxs);
    for (i = 0; i < 3; i++) {
        mm = (mins[i] + maxs[i]) * 0.5;
        m = floor(mm / SUBDIVIDE_SIZE + 0.5) * (double)SUBDIVIDE_SIZE;
        if (maxs[i] - m < 8)
            continue;
        if (m - mins[i] < 8)
            continue;
        /* cut it */
        v = verts + i;
        for (j = 0; j < numverts; j++, v += 3)
            dist[j] = *v - m;
        /* wrap cases */
        dist[j] = dist[0];
        v -= i;
        VectorCopy(verts, v);
        f = b = 0;
        v = verts;
        for (j = 0; j < numverts; j++, v += 3) {
            if (dist[j] >= 0) {
                VectorCopy(v, front[f]);
                f++;
            }
            if (dist[j] <= 0) {
                VectorCopy(v, back[b]);
                b++;
            }
            if (dist[j] == 0 || dist[j + 1] == 0)
                continue;
            if ((dist[j] > 0) != (dist[j + 1] > 0)) {
                /* clip point */
                frac = dist[j] / (dist[j] - dist[j + 1]);
                for (k = 0; k < 3; k++)
                    front[f][k] = back[b][k] = (v[3 + k] - v[k]) * frac + v[k];
                f++;
                b++;
            }
        }
        SubdividePolygon(f, front[0]);
        SubdividePolygon(b, back[0]);
        return;
    }

    poly = AllocGLPoly(numverts);
    poly->next = warpface->polys;
    poly->flags = warpface->flags;
    warpface->polys = poly;
    poly->numverts = numverts;
    /* (an emptied debug print: Con_DPrintf 1141E0, no arguments) */
    for (i = 0; i < numverts; i++, verts += 3) {
        VectorCopy(verts, poly->verts[i]);
        s = verts[0] * warpface->texinfo->vecs[0][0] + verts[1] * warpface->texinfo->vecs[0][1] + verts[2] * warpface->texinfo->vecs[0][2];
        t = verts[0] * warpface->texinfo->vecs[1][0] + verts[1] * warpface->texinfo->vecs[1][1] + verts[2] * warpface->texinfo->vecs[1][2];
        poly->verts[i][3] = s;
        poly->verts[i][4] = t;
        /* lightmap coordinates: texels of the 128 x 128 page (lightmap units of 16 texture units) */
        s = verts[0] * warpface->texinfo->vecs[0][0] + verts[1] * warpface->texinfo->vecs[0][1] + verts[2] * warpface->texinfo->vecs[0][2]
            + warpface->texinfo->vecs[0][3];
        s -= warpface->texturemins[0];
        s = ((xreal)s + warpface->light_s * BLOCK_WIDTH * 16 + 8.0f) / (BLOCK_WIDTH * 16.0f);
        t = verts[0] * warpface->texinfo->vecs[1][0] + verts[1] * warpface->texinfo->vecs[1][1] + verts[2] * warpface->texinfo->vecs[1][2]
            + warpface->texinfo->vecs[1][3];
        t -= warpface->texturemins[1];
        t = ((xreal)t + warpface->light_t * BLOCK_HEIGHT * 16 + 8.0f) / (BLOCK_HEIGHT * 16.0f);
        poly->verts[i][5] = s;
        poly->verts[i][6] = t;
    }
}

/* 057480: GL_SubdivideSurface: the turbulent surface's polygon from loadmodel's edges, subdivided (warpface = fa) */
void GL_SubdivideSurface(msurface_t *fa)
{
    vec3_t verts[64];
    int numverts, i, lindex;
    float *vec;

    warpface = fa;
    numverts = 0;
    for (i = 0; i < fa->numedges; i++) {
        lindex = loadmodel->surfedges[fa->firstedge + i];
        if (lindex > 0)
            vec = loadmodel->vertexes[loadmodel->edges[lindex].v[0]].position;
        else
            vec = loadmodel->vertexes[loadmodel->edges[-lindex].v[1]].position;
        VectorCopy(vec, verts[numverts]);
        numverts++;
    }
    SubdividePolygon(numverts, verts[0]);
}
