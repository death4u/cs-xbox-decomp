/* r_bcull_w43.c - beam visibility and the studio models' shadow quad, agent w43 */
#define W42_DEFINES_R_BeamCull
#include "r_w43.h"

/* 0894C0: R_BeamCull (edx = start, ecx = end): 1 when the box around the beam (at least 1 unit thick on every axis)
 * touches the PVS and, unless pvsOnly, is not outside one of the four frustum planes (R_CullBox inlined) */
int R_BeamCull(const float *start, const float *end, int pvsOnly)
{
    vec3_t mins, maxs;
    int i;

    if (!cl_worldmodel)
        return 0;
    for (i = 0; i < 3; i++) {
        if (start[i] <= end[i]) {
            mins[i] = start[i];
            maxs[i] = end[i];
        } else {
            mins[i] = end[i];
            maxs[i] = start[i];
        }
        if (mins[i] == maxs[i])
            maxs[i] = maxs[i] + 1.0f;
    }
    if (!PVSNode(cl_worldmodel->nodes, mins, maxs))
        return 0;
    if (!pvsOnly) {
        for (i = 0; i < 4; i++)
            if (BoxOnPlaneSide(mins, maxs, &frustum[i]) == 2)
                return 0;
    }
    return 1;
}

/* 089600: R_DrawShadowQuad (eax = modelindex): the blob shadow under a model (the client's StudioDrawPlayer /
 * hostages: sprites/gas_puff_01.spr) as one quad p1..p4 in the shadow render mode and colour (alpha, black) */
void R_DrawShadowQuad(const float *p1, const float *p2, const float *p3, const float *p4, int modelindex)
{
    model_t *mod;

    if (!(short)modelindex)
        return;
    mod = CL_GetModelByIndex((short)modelindex);
    if (!mod)
        return;
    if (!W43_TRI->SpriteTexture(mod, r_shadowSpriteFrame))
        return;
    W43_TRI->RenderMode(r_shadowRenderMode);
    W43_TRI->Color4f(r_shadowColor[0], r_shadowColor[1], r_shadowColor[2], r_shadowColor[3]);
    W43_TRI->Begin(TRI_QUADS);
    W43_TRI->TexCoord2f(0, 0);
    W43_TRI->Vertex3fv(p1);
    W43_TRI->TexCoord2f(0, 1.0f);
    W43_TRI->Vertex3fv(p2);
    W43_TRI->TexCoord2f(1.0f, 1.0f);
    W43_TRI->Vertex3fv(p3);
    W43_TRI->TexCoord2f(1.0f, 0);
    W43_TRI->Vertex3fv(p4);
    W43_TRI->End();
    W43_TRI->RenderMode(0);
}
