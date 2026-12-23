/* gl_rchain_w31.c - DrawTextureChains (GoldSrc gl_rsurf.c), agent w31: a file of its own so that its test calls the
 * original R_RenderBrushPolyTexSort and R_DrawWaterChain (tests/w31_thunks.py FORCE; on w28's FORCE list itself) */
#define W28_DEFINES_DrawTextureChains
#include "r_w31.h"

/* 051630: DrawTextureChains: the world's surfaces texture by texture (sky through R_DrawSkyChain; the mirror texture
 * only marks the mirror plane; translucent water waits for its own pass); every 100 textures the sound gets an update */
void DrawTextureChains(void)
{
    texture_t *t;
    msurface_t *s;
    int i, counter = 100;

    r_currententity = cl_entities;
    if (!gl_texsort) {
        if (mtexenabled) {      /* GL_DisableMultitexture, inlined */
            qglDisable(GL_TEXTURE_2D);
            GL_SelectTexture(gl_texture0);
            mtexenabled = 0;
        }
        if (skychain) {
            R_DrawSkyChain(skychain);
            skychain = 0;
        }
        if (waterchain) {
            R_DrawWaterChain(waterchain);
            waterchain = 0;
        }
    }
    for (i = 0; i < cl_worldmodel->numtextures; i++) {
        t = cl_worldmodel->textures[i];
        if (!t)
            continue;
        s = t->texturechain;
        if (!s)
            continue;
        if (i == r_skytexturenum) {
            R_DrawSkyChain(s);
        } else if (i == mirrortexturenum && r_mirroralpha.value != 1.0) {
            if (!mirror) {
                mirror = 1;
                mirror_plane = s->plane;
            }
            continue;
        } else {
            if ((s->flags & SURF_DRAWTURB) && r_wateralpha.value != 1.0)
                continue;
            for (; s; s = s->texturechain)
                R_RenderBrushPolyTexSort(s);
        }
        t->texturechain = 0;
        if (counter-- == 0) {
            S_ExtraUpdate(g_553ED8);
            counter = 100;
        }
    }
}
