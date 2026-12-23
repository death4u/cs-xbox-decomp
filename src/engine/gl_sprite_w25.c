/* gl_sprite_w25.c - sprites (GoldSrc gl_rmain.c R_DrawSpriteModel), agent w25 */
#define W25_DEFINES_R_DrawSpriteModel
#include "r_w25.h"

/* 04C570: R_DrawSpriteModel: a sprite frame as a quad facing the viewer (axes from R_GetSpriteAxes), pulled toward the
 * eye by a quarter of its size so that it does not cut into walls; render modes pick the blending */
void R_DrawSpriteModel(cl_entity_t *e)
{
    msprite_w25_t *psprite = (msprite_w25_t *)e->model->cache.data;
    mspriteframe_w25_t *frame;
    int framenum, rendermode;
    float scale, r;
    colorVec color;
    vec3_t forward, right, up, point, v;
    xreal sd, sl;

    /* R_GetSpriteFrame, inlined */
    framenum = Q_ftol(e->curstate.frame);
    if (!psprite) {
        Con_Printf("Sprite:  no pSprite!!!\n");
        Sys_Error("R_DrawSpriteModel:  couldn't get sprite frame for %s\n", e->model);
        return;
    }
    if (framenum >= psprite->numframes || framenum < 0) {
        Con_Printf("Sprite: no such frame %d\n", framenum);
        framenum = 0;
    }
    if (psprite->frames[framenum].type != SPR_SINGLE || !(frame = psprite->frames[framenum].frameptr)) {
        Sys_Error("R_DrawSpriteModel:  couldn't get sprite frame for %s\n", e->model);
        return;
    }

    if (e->curstate.scale > 0)
        scale = e->curstate.scale;
    else
        scale = 1.0f;
    rendermode = e->curstate.rendermode;
    if (rendermode == kRenderNormal)
        r_blend = 1.0f;
    R_SpriteColor(&color, e, Q_ftol(r_blend * 255.0f));

    if (gl_spriteblend_value == 0 && rendermode == kRenderNormal) {
        qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
        qglColor4ub(color.r, color.g, color.b, 255);
        qglDisable(GL_BLEND);
        qglAlphaFunc(GL_GREATER, 0.5f);
    } else {
        if (rendermode == kRenderTransColor) {
            qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            qglTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ALPHA);
            qglColor4ub(color.r, color.g, color.b, Q_ftol(r_blend * 255.0f));
        } else if (rendermode == kRenderTransAdd || rendermode == kRenderGlow) {
            qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
            qglBlendFunc(GL_ONE, GL_ONE);
            qglColor4ub(color.r, color.g, color.b, 255);
            qglDepthMask(0);
        } else {
            qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
            qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            if (rendermode == kRenderTransAlpha) {
                qglColor4ub(color.r, color.g, color.b, Q_ftol(r_blend * 255.0f));
                qglDepthMask(0);
            } else
                qglColor4ub(color.r, color.g, color.b, Q_ftol(r_blend * 255.0f));
        }
        qglEnable(GL_BLEND);
        qglAlphaFunc(GL_GREATER, 0.05f);
    }

    R_GetSpriteAxes(e, psprite->type, forward, right, up);
    if (mtexenabled) {
        qglDisable(GL_TEXTURE_2D);
        GL_SelectTexture(gl_texture0);
        mtexenabled = 0;
    }
    GL_Bind(frame->gl_texturenum);

    r = (__builtin_fabsl((xreal)frame->right - frame->left) + __builtin_fabsl((xreal)frame->down - frame->up)) * scale * 0.25;
    point[0] = r_origin[0] - r_entorigin[0];
    point[1] = r_origin[1] - r_entorigin[1];
    point[2] = r_origin[2] - r_entorigin[2];
    VectorNormalize(point);
    point[0] = point[0] * r + r_entorigin[0];
    point[1] = point[1] * r + r_entorigin[1];
    point[2] = point[2] * r + r_entorigin[2];

    qglEnable(GL_ALPHA_TEST);
    qglBegin(GL_QUADS);
#define SPRITE_VERTEX(s, t, a, b) \
    qglTexCoord2f(s, t); \
    sd = scale * frame->a; \
    v[0] = up[0] * sd + point[0]; v[1] = up[1] * sd + point[1]; v[2] = up[2] * sd + point[2]; \
    sl = scale * frame->b; \
    v[0] = right[0] * sl + v[0]; v[1] = right[1] * sl + v[1]; v[2] = right[2] * sl + v[2]; \
    qglVertex3fv(v)
    SPRITE_VERTEX(0, 1, down, left);
    SPRITE_VERTEX(0, 0, up, left);
    SPRITE_VERTEX(1, 0, up, right);
    SPRITE_VERTEX(1, 1, down, right);
#undef SPRITE_VERTEX
    qglEnd();
    qglDisable(GL_ALPHA_TEST);
    qglDepthMask(1);
    if (e->curstate.rendermode != kRenderNormal || gl_spriteblend_value != 0) {
        qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE_F);
        qglDisable(GL_BLEND);
        qglEnable(GL_DEPTH_TEST);
    }
}

/* 04CB00: GL_DrawAliasFrame (eax = paliashdr, ecx = posenum): the alias model's triangle strips and fans, each vertex
 * lit by its normal's dot product with the shade vector */
void GL_DrawAliasFrame(byte *paliashdr, int posenum)
{
    trivertx_t *verts;
    int *order, count;
    float l;

    lastposenum = posenum;
    verts = (trivertx_t *)(paliashdr + *(int *)(paliashdr + ALIAS_POSEDATA)) + posenum * *(int *)(paliashdr + ALIAS_POSEVERTS);
    order = (int *)(paliashdr + *(int *)(paliashdr + ALIAS_COMMANDS));
    while ((count = *order++) != 0) {
        /* get the vertex count and primitive type */
        if (count < 0) {
            count = -count;
            qglBegin(GL_TRIANGLE_FAN);
        } else
            qglBegin(GL_TRIANGLE_STRIP);
        do {
            /* texture coordinates come from the draw list */
            qglTexCoord2f(((float *)order)[0], ((float *)order)[1]);
            order += 2;
            /* normals and vertexes come from the frame list */
            l = shadedots[verts->lightnormalindex] * r_aliasshadelight;
            qglColor3f(l, l, l);
            qglVertex3f(verts->v[0], verts->v[1], verts->v[2]);
            verts++;
        } while (--count);
        qglEnd();
    }
}
