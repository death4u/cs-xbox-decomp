/* gl_rblend_w31.c - R_BlendLightmaps (GoldSrc gl_rsurf.c), agent w31: a file of its own (on w28's FORCE list) */
#define W28_DEFINES_R_BlendLightmaps
#include "r_w31.h"

/* the lightmap coordinates of a warped (SURF_DRAWTURB) polygon chain: the height moves with two sine waves */
static void R_DrawTurbLightmapPolys(glpoly_t *p)
{
    float (*v)[VERTEXSIZE];
    vec3_t nv;
    int i;

    for (; p; p = p->next) {
        qglBegin(GL_POLYGON);
        v = p->verts;
        qglColor3f(1, 1, 1);
        for (i = 0; i < p->numverts; i++, v++) {
            xreal z;
            qglTexCoord2f(v[0][5], v[0][6]);
            nv[0] = v[0][0];
            nv[1] = v[0][1];
            z = v[0][2];
            z = z + gl_wateramp.value * turbsin[Q_ftol(cl_time * 160.0 + nv[1] + nv[0]) & 255];
            nv[2] = z + turbsin[Q_ftol(nv[0] * 5.0f + cl_time * 171.0 - nv[1]) & 255] * gl_wateramp.value * 0.8;
            qglVertex3fv(nv);
        }
        qglEnd();
    }
}

/* 051000: R_BlendLightmaps: with texture sorting, the lightmaps of every surface drawn this frame as a second pass
 * blended over the textures (page by page; a page changed by dynamic lights is uploaded first) */
void R_BlendLightmaps(void)
{
    glpoly_t *p;
    float (*v)[VERTEXSIZE];
    int i, j;

    if (filterMode)
        return;
    if (r_fullbright.value != 0)
        return;
    if (!gl_texsort)
        return;

    qglDepthMask(0);
    if (gl_lightmap_format == GL_LUMINANCE) {
        qglBlendFunc(GL_ZERO_, GL_ONE_MINUS_SRC_COLOR);
    } else if (gl_lightmap_format != GL_INTENSITY && gl_lightmap_format == GL_RGBA && gl_monolights.value == 0) {
        qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
        if (gl_overbright.value != 0) {
            qglBlendFunc(GL_DST_COLOR, GL_SRC_COLOR);
            qglColor4f(0.6666667f, 0.6666667f, 0.6666667f, 1.0f);
        } else {
            qglBlendFunc(GL_ZERO_, GL_SRC_COLOR);
        }
    } else {
        qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
        qglColor4f(0, 0, 0, 1);
        qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    if (r_lightmap.value == 0)
        qglEnable(GL_BLEND);

    for (i = 0; i < MAX_LIGHTMAPS; i++) {
        p = lightmap_polys[i];
        if (!p)
            continue;
        GL_Bind(lightmap_textures + i);
        qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_F);
        qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR_F);
        if (lightmap_modified[i]) {
            lightmap_modified[i] = 0;
            qglTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, BLOCK_WIDTH, BLOCK_HEIGHT, gl_lightmap_format, GL_UNSIGNED_BYTE,
                             lightmaps + i * lightmap_bytes * BLOCK_WIDTH * BLOCK_HEIGHT);
        }
        for (; p; p = p->chain) {
            if (p->flags & SURF_UNDERWATER) {
                DrawGLWaterPolyLightmap(p);
            } else if (p->flags & SURF_DRAWTURB) {
                R_DrawTurbLightmapPolys(p);
            } else {
                qglBegin(GL_POLYGON);
                v = p->verts;
                for (j = 0; j < p->numverts; j++, v++) {
                    qglTexCoord2f(v[0][5], v[0][6]);
                    qglVertex3fv(v[0]);
                }
                qglEnd();
            }
        }
    }

    qglDisable(GL_BLEND);
    if (gl_lightmap_format == GL_LUMINANCE) {
        qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    } else if (gl_lightmap_format == GL_INTENSITY || gl_monolights.value != 0) {
        qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE_F);
        qglColor4f(1, 1, 1, 1);
    }
    qglDepthMask(1);
}
