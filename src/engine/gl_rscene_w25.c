/* gl_rscene_w25.c - R_RenderScene (GoldSrc gl_rmain.c), agent w25: a file of its own so that its test calls the
 * original R_SetupGL, R_DrawEntitiesOnList ... (tests/w25_thunks.py FORCE) */
#define W25_DEFINES_R_RenderScene
#include "r_w25.h"

#define GL_FRONT_AND_BACK_XBOX 0   /* the Xbox GL layer's glPolygonMode takes face 0 */
#define GL_LINE 0x1B01
#define GL_FILL 0x1B02
#define NV097_SET_DEPTH_MASK 0x4035C   /* push-buffer method: one dword, depth writes on/off */
#define GL_ZERO 0

/* 04EC60: R_RenderScene: the world, the entities, the client's normal triangles, translucent entities, glows and
 * particles; with the Xbox edgeAA the opaque part is drawn twice, the second time as antialiased wireframe edges */
void R_RenderScene(void)
{
    int aa, passes;

    if (r_edgeAA_allowed[0] == 1 && r_edgeAA_allowed[1] == 1) {
        aa = Q_ftol(edgeAA.value);
        passes = aa ? 2 : 1;
    } else {
        aa = 0;
        passes = 1;
    }
    if (dev_overview.value != 0 && (r_allow_drawentities_cheat || cls_spectator))
        V_RefApplyOverview(&r_refdef_vrect);
    R_SetupFrame();
    R_SetFrustum();
    R_SetupGL();
    R_MarkLeaves();

    for (; passes; passes--) {
        if (passes == 1 && (r_onlyClientDraws = 1, aa))
            ;
        else
            r_onlyClientDraws = 0;
        if (!r_refdef_onlyClientDraws) {
            if (dev_overview.value != 0 && (r_allow_drawentities_cheat || cls_spectator)) {
                qglClearColor(0, 1, 0, 0);
                qglClear(GL_COLOR_BUFFER_BIT);
            }
            R_DrawWorld();
            S_ExtraUpdate(g_553ED8);
            R_DrawEntitiesOnList();
        }
        if (g_bUserFogOn)
            R_RenderFinalFog();
        g_bClientDllCall = 1;
        if (cl_funcs_DrawNormalTriangles)
            cl_funcs_DrawNormalTriangles();
        gTriAPI.RenderMode(0);   /* kRenderNormal */
        g_bClientDllCall = 0;
        if ((cl_waterlevel > 2 && !r_refdef_onlyClientDraws) || !g_bUserFogOn)
            qglDisable(GL_FOG);
        r_onlyClientDraws = 0;
        if (passes == 2) {
            /* the edge pass: wireframe, edge antialiasing, no depth writes */
            int show;
            qglEnable(GL_BLEND);
            show = Q_ftol(edgeAAShow.value);
            if (show == 1)
                qglBlendFunc(GL_ZERO, GL_ZERO);
            else if (show == 2)
                qglBlendFunc(GL_ONE, GL_ONE);
            else
                qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            qglPolygonMode(GL_FRONT_AND_BACK_XBOX, GL_LINE);
            D3DDevice_SetRenderState_EdgeAntiAlias(1);
            D3DDevice_SetRenderState_Simple(NV097_SET_DEPTH_MASK, 0);
            D3D__RenderState_ZWRITEENABLE = 0;
        }
    }
    if (aa) {
        D3DDevice_SetRenderState_Simple(NV097_SET_DEPTH_MASK, 1);
        D3D__RenderState_ZWRITEENABLE = 1;
        D3DDevice_SetRenderState_EdgeAntiAlias(0);
        qglPolygonMode(GL_FRONT_AND_BACK_XBOX, GL_FILL);
        qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        qglDisable(GL_BLEND);
    }
    R_DrawTEntitiesOnList(r_refdef_onlyClientDraws);
    S_ExtraUpdate(g_553ED8);
    if (!r_refdef_onlyClientDraws) {
        R_RenderDlights();
        GL_DisableMultitexture_inline();
        R_DrawParticles();
    }
}

