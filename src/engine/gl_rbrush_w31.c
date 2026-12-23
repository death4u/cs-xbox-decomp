/* gl_rbrush_w31.c - R_DrawBrushModel (GoldSrc gl_rsurf.c), agent w31: a file of its own (on w25's FORCE list; its
 * test calls the original R_RenderBrushPolyTexSort, R_SetRenderMode, R_BlendLightmaps) */
#define W25_DEFINES_R_DrawBrushModel
#include "r_w31.h"

void *memset(void *d, int c, unsigned n);

#define GL_EQUAL 0x202
#define GL_LEQUAL 0x203
#define GL_NOTEQUAL 0x205
#define GL_GEQUAL 0x206

/* 051900: R_DrawBrushModel: a brush entity (doors, platforms, water volumes): culled by its box (or its radius when
 * rotated), its dynamic lights marked in the model's own nodes, the view position moved into the model's frame;
 * with jcab_render_brush the prebuilt mesh draws it (BrushMesh_Draw; 2: only water and sky are left), otherwise
 * every surface facing the view (water also from below, with direction 1), then decals and the blended lightmaps */
void R_DrawBrushModel(cl_entity_t *e)
{
    model_t *clmodel = e->model;
    msurface_t *psurf;
    mplane_t *pplane;
    vec3_t mins, maxs, temp, forward, right, up;
    int i, rotated, drawn = 1;
    xreal dot;

    r_currententity = e;
    currenttexture = -1;
    if (e->angles[0] != 0 || e->angles[1] != 0 || e->angles[2] != 0) {
        rotated = 1;
        for (i = 0; i < 3; i++) {
            mins[i] = e->origin[i] - clmodel->radius;
            maxs[i] = e->origin[i] + clmodel->radius;
        }
    } else {
        rotated = 0;
        for (i = 0; i < 3; i++) {
            mins[i] = clmodel->mins[i] + e->origin[i];
            maxs[i] = clmodel->maxs[i] + e->origin[i];
        }
    }
    for (i = 0; i < 4; i++)             /* R_CullBox, inlined */
        if (BoxOnPlaneSide(mins, maxs, &frustum[i]) == 2)
            return;

    qglColor3f(1, 1, 1);
    memset(lightmap_polys, 0, sizeof(lightmap_polys));
    modelorg[0] = r_refdef_vieworg[0] - e->origin[0];
    modelorg[1] = r_refdef_vieworg[1] - e->origin[1];
    modelorg[2] = r_refdef_vieworg[2] - e->origin[2];
    if (rotated) {
        VectorCopy(modelorg, temp);
        AngleVectors(e->angles, forward, right, up);
        modelorg[0] = forward[2] * temp[2] + forward[1] * temp[1] + forward[0] * temp[0];
        modelorg[1] = -(right[2] * temp[2] + right[1] * temp[1] + right[0] * temp[0]);
        modelorg[2] = up[2] * temp[2] + up[1] * temp[1] + up[0] * temp[0];
    }

    if (clmodel->firstmodelsurface != 0 && gl_flashblend_value == 0) {
        for (i = 0; i < MAX_DLIGHTS; i++) {
            dlight_t *dl = &cl_dlights[i];
            if (dl->die < cl_time || dl->radius == 0)
                continue;
            VectorCopy(dl->origin, temp);
            dl->origin[0] -= e->origin[0];
            dl->origin[1] -= e->origin[1];
            dl->origin[2] -= e->origin[2];
            R_MarkLights(dl, 1 << i, clmodel->nodes + clmodel->hulls[0].firstclipnode);
            VectorCopy(temp, dl->origin);
        }
    }

    qglPushMatrix();
    R_RotateForEntity(e->origin, e);
    R_SetRenderMode(e);
    if (jcab_render_brush.value != 0) {
        drawn = BrushMesh_Draw(e);
        if (!drawn)
            goto done;
    }

    psurf = &clmodel->surfaces[clmodel->firstmodelsurface];
    for (i = 0; i < clmodel->nummodelsurfaces; i++, psurf++) {
        if (drawn == 2 && !(psurf->flags & (SURF_UNDERWATER | SURF_DRAWTURB | SURF_DRAWSKY)))
            continue;
        pplane = psurf->plane;
        if (psurf->flags & SURF_DRAWTURB) {
            if (pplane->type != PLANE_Z && gl_watersides.value == 0)
                continue;
            if (!(mins[2] + 1.0f < pplane->dist))
                continue;
        }
        dot = (xreal)modelorg[2] * pplane->normal[2] + (xreal)modelorg[1] * pplane->normal[1]
            + (xreal)modelorg[0] * pplane->normal[0] - pplane->dist;
        if (((psurf->flags & SURF_PLANEBACK) && dot < -0.01) || (!(psurf->flags & SURF_PLANEBACK) && dot > 0.01)) {
            if (gl_texsort) {
                R_RenderBrushPolyTexSort(psurf);
            } else {
                R_SetRenderMode(e);
                R_RenderBrushPoly(psurf, 0);
            }
        } else if (psurf->flags & SURF_DRAWTURB) {
            R_SetRenderMode(e);
            R_RenderBrushPoly(psurf, 1);
        }
    }

    if (r_currententity->curstate.rendermode != kRenderNormal) {
        qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
        qglDisable(GL_BLEND);
    }
    if (gl_texsort || r_currententity->curstate.rendermode == kRenderTransColor_) {
        if (r_currententity->curstate.rendermode != kRenderTransAlpha) {
            R_DrawDecals(0);
            if (r_currententity->curstate.rendermode == kRenderNormal)
                R_BlendLightmaps();
        } else if (gl_lightholes.value != 0) {
            qglDepthFunc(GL_EQUAL);
            R_BlendLightmaps();
            if (gl_ztrick.value != 0 && !(gldepthmin < 0.5))
                qglDepthFunc(GL_GEQUAL);
            else
                qglDepthFunc(GL_LEQUAL);
        }
    }
done:
    qglPopMatrix();
    qglDepthMask(1);
    qglDisable(GL_ALPHA_TEST);
    qglAlphaFunc(GL_NOTEQUAL, 0);
    qglDisable(GL_BLEND);
    DT_ClearRenderState();
}
