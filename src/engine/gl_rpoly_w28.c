/* gl_rpoly_w28.c - R_RenderBrushPoly (GoldSrc gl_rsurf.c), agent w28: a file of its own so that its test calls the
 * original R_TextureAnimation, ScrollOffset, DrawGLPolyScroll, DrawGLSolidPoly (tests/w28_thunks.py FORCE) */
#define W28_DEFINES_R_RenderBrushPoly
#include "r_w28.h"

static void R_DrawWireframePoly(glpoly_t *p, int disableTexture)
{
    float (*v)[VERTEXSIZE];
    int i;

    if (disableTexture)
        qglDisable(GL_TEXTURE_2D);
    qglColor3f(1, 1, 1);
    if (gl_wireframe_value == 2)
        qglDisable(GL_DEPTH_TEST);
    qglBegin(GL_LINE_LOOP);
    for (i = 0, v = p->verts; i < p->numverts; i++, v++)
        qglVertex3fv(v[0]);
    qglEnd();
    qglEnable(GL_TEXTURE_2D);
    if (gl_wireframe_value == 2)
        qglEnable(GL_DEPTH_TEST);
}

static void R_AddDecalSurface(msurface_t *fa)
{
    gDecalSurfs[gDecalSurfCount] = fa;
    if (++gDecalSurfCount > MAX_DECALSURFS)
        Sys_Error("Too many decal surfaces!\n");
}

/* 050420: R_RenderBrushPoly (eax = direction): one surface.  kRenderTransColor brushes are drawn untextured in their
 * colour; water goes through R_DrawSurfaceVerticesUP and EmitWaterPolys; otherwise the texture and its lightmap in one
 * multitexture pass (a changed lightmap page is uploaded first, the detail texture is a third stage through the
 * pixel shader), or without multitexture the lightmap as a second blended pass.  Surfaces with decals are collected
 * for R_DrawDecals.  r_skipBaseTexture leaves the surface itself out (the original then reads its polygon pointer
 * from an uninitialised local for the wireframe and lightmap passes: here fa->polys). */
void R_RenderBrushPoly(msurface_t *fa, int direction)
{
    int rendermode = r_currententity->curstate.rendermode;
    glpoly_t *p = fa->polys;
    float (*v)[VERTEXSIZE];
    texture_t *t;
    int i;

    if (rendermode == kRenderTransColor && !r_onlyClientDraws) {
        GL_DisableMultitexture();
        qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        qglEnable(GL_BLEND);
        qglEnable(GL_ALPHA_TEST);
        qglAlphaFunc(GL_GREATER, 0.01f);
        GL_Bind(R_TextureAnimation(fa)->gl_texturenum);
        qglDisable(GL_TEXTURE_2D);
        DrawGLSolidPoly(fa->polys);
        qglEnable(GL_TEXTURE_2D);
        GL_EnableMultitexture();
        return;
    }
    if (fa->flags & (SURF_UNDERWATER | SURF_DRAWTURB | SURF_DRAWSKY)) {
        if (fa->flags & SURF_DRAWTURB) {
            GL_DisableMultitexture();
            GL_Bind(fa->texinfo->texture->gl_texturenum);
            R_DrawSurfaceVerticesUP(fa, direction);
            EmitWaterPolys(fa, direction);
        }
        return;
    }

    if (gl_mtexable && (rendermode == kRenderNormal || rendermode == kRenderTransAlpha)) {
        if (!r_skipBaseTexture) {
            int width = 1, height = 1, detail;
            glRect_t *theRect;
            double ws, hs;

            t = R_TextureAnimation(fa);
            GL_SelectTexture(gl_texture0);
            GL_Bind(t->gl_texturenum);
            qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
            if (r_currententity->curstate.rendermode == kRenderTransColor)
                qglDisable(GL_TEXTURE_2D);
            GL_EnableMultitexture();
            GL_Bind(filterMode ? r_filterTexture : lightmap_textures + fa->lightmaptexturenum);
            XGL_GetTexCoordScale(&width, &height);
            i = fa->lightmaptexturenum;
            if (lightmap_modified[i]) {
                lightmap_modified[i] = 0;
                theRect = &lightmap_rectchange[i];
                qglTexSubImage2D(GL_TEXTURE_2D, 0, 0, theRect->t, BLOCK_WIDTH, theRect->h, gl_lightmap_format, GL_UNSIGNED_BYTE,
                                 lightmaps + (i * BLOCK_HEIGHT + theRect->t) * lightmap_bytes * BLOCK_WIDTH);
                theRect->l = BLOCK_WIDTH;
                theRect->t = BLOCK_HEIGHT;
                theRect->h = 0;
                theRect->w = 0;
            }
            qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
            if (r_currententity->curstate.rendermode == kRenderTransAlpha && !r_onlyClientDraws) {
                qglEnable(GL_BLEND);
                qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                qglEnable(GL_ALPHA_TEST);
                qglAlphaFunc(GL_GREATER, 0.01f);
            } else {
                qglDisable(GL_BLEND);
                qglEnable(GL_ALPHA_TEST);
                qglAlphaFunc(GL_GREATER, 0.5f);
            }
            detail = DT_SetRenderState(t->gl_texturenum);
            R_SetBrushPixelShader(detail != 0);
            qglBegin(GL_POLYGON);
            v = p->verts;
            if (fa->flags & SURF_DRAWTILED) {
                float sOffset = ScrollOffset(fa, r_currententity);
                if (p->numverts > 0) {
                    hs = (unsigned)height;
                    ws = (unsigned)width;
                    for (i = 0; i < p->numverts; i++, v++) {
                        qglMTexCoord2fSGIS(gl_texture0, sOffset + v[0][3], v[0][4]);
                        qglMTexCoord2fSGIS(gl_texture1, v[0][5] * ws * (1.0 / BLOCK_WIDTH), v[0][6] * hs * (1.0 / BLOCK_HEIGHT));
                        if (detail)
                            DT_SetTextureCoordinates(sOffset + v[0][3], v[0][4]);
                        qglVertex3fv(v[0]);
                    }
                }
            } else if (p->numverts > 0) {
                hs = (unsigned)height;
                ws = (unsigned)width;
                for (i = 0; i < p->numverts; i++, v++) {
                    qglMTexCoord2fSGIS(gl_texture0, v[0][3], v[0][4]);
                    qglMTexCoord2fSGIS(gl_texture1, v[0][5] * ws * (1.0 / BLOCK_WIDTH), v[0][6] * hs * (1.0 / BLOCK_HEIGHT));
                    if (detail)
                        DT_SetTextureCoordinates(v[0][3], v[0][4]);
                    qglVertex3fv(v[0]);
                }
            }
            qglEnd();
            xgl_useTextureStages = 1;
            D3DDevice_SetPixelShader(0);
            if (r_currententity->curstate.rendermode == kRenderTransAlpha && !r_onlyClientDraws)
                XGL_SetRenderState(0x3B, 0);   /* D3DRS_ALPHABLENDENABLE */
        }
        if (!gl_texsort && fa->pdecals) {
            R_AddDecalSurface(fa);
            if (r_currententity->curstate.rendermode == kRenderNormal && !r_onlyClientDraws)
                R_DrawDecals(1);
        }
        if (gl_wireframe_value != 0)
            R_DrawWireframePoly(p, 1);
        return;
    }

    /* no multitexture: texture pass, then the lightmap blended over it */
    if (!r_skipBaseTexture) {
        t = R_TextureAnimation(fa);
        GL_DisableMultitexture();
        GL_Bind(t->gl_texturenum);
        if (fa->flags & SURF_DRAWTILED) {
            DrawGLPolyScroll(fa, r_currententity);
        } else {
            qglBegin(GL_POLYGON);
            for (i = 0, v = p->verts; i < p->numverts; i++, v++) {
                qglTexCoord2f(v[0][3], v[0][4]);
                qglVertex3fv(v[0]);
            }
            qglEnd();
        }
    }
    if (!gl_texsort && fa->pdecals) {
        R_AddDecalSurface(fa);
        R_DrawDecals(0);
    }
    if (gl_wireframe_value != 0)
        R_DrawWireframePoly(p, 1);
    if (r_currententity->curstate.rendermode == kRenderNormal) {
        GL_Bind(filterMode ? r_filterTexture : lightmap_textures + fa->lightmaptexturenum);
        if (!r_onlyClientDraws)
            qglEnable(GL_BLEND);
        qglBegin(GL_POLYGON);
        for (i = 0, v = p->verts; i < p->numverts; i++, v++) {
            qglTexCoord2f(v[0][5], v[0][6]);
            qglVertex3fv(v[0]);
        }
        qglEnd();
        if (!r_onlyClientDraws)
            qglDisable(GL_BLEND);
    }
}
