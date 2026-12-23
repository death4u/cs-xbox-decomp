/* gl_warp_w36.c - water and sky surfaces (GoldSrc gl_warp.c), agent w36.  The Xbox draws water through
 * R_DrawSurfaceVerticesUP; EmitWaterPolys is left with the gl_wireframe outlines. */
#define W28_DEFINES_EmitWaterPolys      /* (on w28's FORCE list) */
#include "r_w36.h"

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
