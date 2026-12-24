/* gl_decaldraw_w36.c - drawing the decals of the surfaces collected this frame (GoldSrc gl_rsurf.c: R_DecalPoly,
 * R_DecalMPoly, R_DrawDecals; Xbox: the decals are drawn with a D3D polygon offset in place of glPolygonOffset), agent w36 */
#define W36_DEFINES_R_DecalPoly
#define W36_DEFINES_R_DecalMPoly
#include "r_w36.h"
#undef R_DrawDecals             /* (w28's redirect: R_DrawDecals is defined here) */

/* 054C20: R_DecalPoly (edx = v, ecx = vertCount): the decal polygon with its texture only */
void R_DecalPoly(float *v, texture_t *ptexture, int vertCount)
{
    int i;

    GL_Bind(ptexture->gl_texturenum);
    qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
    qglBegin(GL_POLYGON);
    for (i = 0; i < vertCount; i++, v += VERTEXSIZE) {
        qglTexCoord2f(v[3], v[4]);
        qglVertex3fv(v);
    }
    qglEnd();
}

/* 054C80: R_DecalMPoly (ecx = v): the decal polygon with its texture on stage 0 and the surface's lightmap on stage 1,
 * through the brush pixel shader (texture x lightmap) */
void R_DecalMPoly(float *v, texture_t *ptexture, msurface_t *psurf, int vertCount)
{
    int i;
    int width, height;
    float fw, fh;

    GL_SelectTexture_inline(gl_texture0);
    GL_Bind(ptexture->gl_texturenum);
    qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
    GL_EnableMultitexture();
    GL_Bind(lightmap_textures + psurf->lightmaptexturenum);
    R_SetBrushPixelShader(0);
    XGL_GetTexCoordScale(&width, &height);      /* (inlined) */
    qglBegin(GL_POLYGON);
    if (vertCount > 0) {
        fh = (xreal)(unsigned)height;
        fw = (xreal)(unsigned)width;
        for (i = 0; i < vertCount; i++, v += VERTEXSIZE) {
            qglMTexCoord2fSGIS(gl_texture0, v[3], v[4]);
            qglMTexCoord2fSGIS(gl_texture1, fw * v[5] * (1.0f / 128), fh * v[6] * (1.0f / 128));
            qglVertex3fv(v);
        }
    }
    qglEnd();
    xgl_useTextureStages = 1;
    D3DDevice_SetPixelShader(0);
}

/* 054E60: R_DrawDecals: the decals of every surface in gDecalSurfs (blended, alpha tested, no depth writes, pushed
 * towards the viewer with the D3D solid polygon offset); multitexture: with the surface's lightmap (R_DecalMPoly) */
extern int g_decalClipCache;
float *R_DecalVertsClipCached(decal_t *pdecal, msurface_t *psurf, texture_t *ptexture, int *pvertCount);
void R_DrawDecals(int multitexture)
{
    float slope = -5000.0f, offset = 0;
    msurface_t *psurf;
    decal_t *plist;
    texture_t *ptexture;
    float *v;
    int i, outCount;

    GetTickCount();                     /* (result unused: a profiling leftover) */
    if (!gDecalSurfCount)
        return;
    qglEnable(GL_BLEND);
    qglEnable(GL_ALPHA_TEST);
    qglAlphaFunc(GL_GREATER, 0.05f);
    qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    qglDepthMask(0);
    qglEnable(GL_DEPTH_TEST);
    XGL_SetRenderState(D3DRS_SOLIDOFFSETENABLE, 1);            /* (all three inlined) */
    XGL_SetRenderState(D3DRS_POLYGONOFFSETZSLOPESCALE, *(int *)&slope);
    XGL_SetRenderState(D3DRS_POLYGONOFFSETZOFFSET, *(int *)&offset);
    for (i = 0; i < gDecalSurfCount; i++) {
        psurf = gDecalSurfs[i];
        for (plist = psurf->pdecals; plist; plist = plist->pnext) {
            ptexture = Draw_DecalTexture(plist->texture);
            if (!(plist->flags & FDECAL_UNCLIPPED)) {
                v = g_decalClipCache ? R_DecalVertsClipCached(plist, psurf, ptexture, &outCount)    /* p4: kept between frames */
                                     : R_DecalVertsClip(0, plist, psurf, ptexture, &outCount);
                if (outCount && multitexture)
                    R_DecalVertsLight(v, psurf, outCount);
                if (!(plist->flags & FDECAL_UNCLIPPED)) {
                    if (!outCount)
                        continue;
                    goto draw;
                }
            }
            v = R_DecalVertsNoclip(plist, psurf, ptexture, multitexture);
            outCount = 4;
        draw:
            if (multitexture)
                R_DecalMPoly(v, ptexture, psurf, outCount);
            else
                R_DecalPoly(v, ptexture, outCount);
        }
    }
    qglDisable(GL_ALPHA_TEST);
    qglDisable(GL_BLEND);
    qglDepthMask(1);
    gDecalSurfCount = 0;
    slope = 0;
    offset = 0;
    XGL_SetRenderState(D3DRS_SOLIDOFFSETENABLE, 0);
    XGL_SetRenderState(D3DRS_POLYGONOFFSETZSLOPESCALE, *(int *)&slope);
    XGL_SetRenderState(D3DRS_POLYGONOFFSETZOFFSET, *(int *)&offset);
}
