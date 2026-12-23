/* gl_rdraw_w28.c - R_DrawWorld (GoldSrc gl_rsurf.c), agent w28: a file of its own so that its test calls the original
 * R_DrawWorldNodes, R_BlendLightmaps, DrawTextureChains (tests/w28_thunks.py FORCE) */
#define W25_DEFINES_R_DrawWorld
#include "r_w28.h"

void *memset(void *d, int c, unsigned n);

/* 0521B0: R_DrawWorld: the world as a temporary entity (rendercolor from r_worldRenderColor), its texture chains,
 * decals and the blended lightmaps (not in dev_overview unless cheats or spectating) */
void R_DrawWorld(void)
{
    cl_entity_t ent;

    memset(&ent, 0, sizeof(ent));
    ent.model = cl_worldmodel;
    VectorCopy(r_refdef_vieworg, modelorg);
    r_currententity = &ent;
    currenttexture = -1;
    ent.curstate.rendercolor[0] = (byte)r_worldRenderColor[0];
    ent.curstate.rendercolor[1] = (byte)r_worldRenderColor[1];
    ent.curstate.rendercolor[2] = (byte)r_worldRenderColor[2];
    qglColor3f(1, 1, 1);
    memset(lightmap_polys, 0, sizeof(lightmap_polys));
    R_ClearSkyBox();
    if (!gl_texsort) {
        switch (gl_lightmap_format) {
        case 0x1909:   /* GL_LUMINANCE */
            qglBlendFunc(GL_ZERO, 0x301);   /* GL_ONE_MINUS_SRC_COLOR */
            break;
        case 0x8049:   /* GL_INTENSITY */
            qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
            qglColor4f(0, 0, 0, 1);
            qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            break;
        case 0x1908:   /* GL_RGBA */
            qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
            break;
        }
    }
    qglEnable(GL_ALPHA_TEST);
    qglAlphaFunc(GL_GREATER, gl_alphamin_value);
    R_DrawWorldNodes(cl_worldmodel->nodes);
    DT_ClearRenderState();
    gDecalSurfCount = 0;
    DrawTextureChains();
    S_ExtraUpdate(g_553ED8);
    if (dev_overview_value == 0 || (!r_allow_drawentities_cheat && !cls_spectator)) {
        R_DrawDecals(0);
        R_BlendLightmaps();
    }
}
