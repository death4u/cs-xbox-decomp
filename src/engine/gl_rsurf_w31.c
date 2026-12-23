/* gl_rsurf_w31.c - surfaces (GoldSrc gl_rsurf.c), agent w31: the texture-sorted surface drawer, the water chain and
 * the render modes of brush entities.  DrawTextureChains and R_DrawBrushModel (their callers) are in files of their own. */
#define W31_DEFINES_R_RenderBrushPolyTexSort
#define W31_DEFINES_R_DrawWaterChain
#define W31_DEFINES_R_SetRenderMode
#include "r_w31.h"

/* 0513C0: R_RenderBrushPolyTexSort: one surface of a texture chain without multitexture (gl_texsort): the texture,
 * then its polygon goes on the chain of its lightmap page for R_BlendLightmaps; a lightmap that changed (light
 * styles, dynamic lights) is rebuilt into the page */
void R_RenderBrushPolyTexSort(msurface_t *fa)
{
    int maps;

    c_brush_polys++;
    if (fa->flags & SURF_DRAWSKY)
        return;
    GL_Bind(R_TextureAnimation(fa)->gl_texturenum);
    if (fa->flags & SURF_DRAWTURB) {
        R_DrawSurfaceVerticesUP(fa, 0);
        EmitWaterPolys(fa, 0);
        return;
    }
    if (fa->flags & SURF_UNDERWATER) {
        DrawGLWaterPoly(fa->polys);
    } else if (r_currententity->curstate.rendermode == kRenderTransColor_) {
        qglDisable(GL_TEXTURE_2D);
        DrawGLSolidPoly(fa->polys);
        qglEnable(GL_TEXTURE_2D);
    } else if (fa->flags & SURF_DRAWTILED) {
        DrawGLPolyScroll(fa, r_currententity);
    } else {
        DrawGLPoly(fa->polys);
    }

    ((glpoly_t *)fa->polys)->chain = lightmap_polys[fa->lightmaptexturenum];
    lightmap_polys[fa->lightmaptexturenum] = fa->polys;

    if (fa->pdecals) {
        gDecalSurfs[gDecalSurfCount] = fa;
        if (++gDecalSurfCount > MAX_DECALSURFS)
            Sys_Error("Too many decal surfaces!\n");
    }

    for (maps = 0; maps < MAXLIGHTMAPS && fa->styles[maps] != 255; maps++)
        if (d_lightstylevalue[fa->styles[maps]] != fa->cached_light[maps])
            goto dynamic;
    if (fa->dlightframe == r_framecount || fa->cached_dlight) {
dynamic:
        if (r_dynamic.value != 0) {
            lightmap_modified[fa->lightmaptexturenum] = 1;
            R_BuildLightMap(fa, lightmaps + ((fa->lightmaptexturenum * BLOCK_HEIGHT + fa->light_t) * BLOCK_WIDTH
                                             + fa->light_s) * lightmap_bytes, BLOCK_WIDTH * lightmap_bytes);
        }
    }
}

/* 051550: R_DrawWaterChain (eax = s): the water surfaces collected while drawing without texture sorting */
void R_DrawWaterChain(msurface_t *s)
{
    if (!s)
        return;
    qglColor4ub(255, 255, 255, 255);
    for (; s; s = s->texturechain) {
        GL_Bind_inline(s->texinfo->texture->gl_texturenum);
        R_DrawSurfaceVerticesUP(s, 0);
        EmitWaterPolys(s, 0);
    }
}

/* 051780: R_SetRenderMode (eax = e): the blend state of a brush entity's render mode */
void R_SetRenderMode(cl_entity_t *e)
{
    switch (e->curstate.rendermode) {
    case kRenderNormal:
        qglColor4f(1, 1, 1, 1);
        break;
    case kRenderTransColor_:
        qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        qglEnable(GL_ALPHA_TEST);
        qglAlphaFunc(GL_GREATER, 0.01f);
        qglTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ALPHA);
        qglEnable(GL_BLEND);
        break;
    case kRenderTransAdd:
        qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
        qglBlendFunc(GL_ONE, GL_ONE);
        qglColor4f(r_blend, r_blend, r_blend, 1);
        qglDepthMask(0);
        qglEnable(GL_BLEND);
        break;
    case kRenderTransAlpha:
        qglColor4f(1, 1, 1, 1);
        qglEnable(GL_ALPHA_TEST);
        qglAlphaFunc(GL_GREATER, gl_alphamin.value);
        qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
        qglDisable(GL_BLEND);
        break;
    default:
        qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
        qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        qglEnable(GL_ALPHA_TEST);
        qglAlphaFunc(GL_GREATER, 0.01f);
        qglColor4f(1, 1, 1, r_blend);
        qglDepthMask(0);
        qglEnable(GL_BLEND);
        break;
    }
}
