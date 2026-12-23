/* gl_sprite_w52.c - gl_draw.c's sprite frame drawing (agent w52): the HUD sprites (SPR_Draw*) */
#include "r_w52.h"

/* 0473A0: AdjustSubRect (edi = pFrame, ebx = ph, eax = prcSubRect): the texture coordinates and size of the part of
 * the frame inside prcSubRect (half-texel inset); nothing when the rectangle is empty or misses the frame */
void AdjustSubRect(mspriteframe_t *pFrame, float *pfLeft, float *pfRight, float *pfTop, float *pfBottom, int *pw, int *ph,
                   const w42_wrect_t *prcSubRect)
{
    w42_wrect_t rc;
    xreal f;

    if (!prcSubRect || prcSubRect->left >= prcSubRect->right || prcSubRect->top >= prcSubRect->bottom)
        return;
    rc.left = 0;
    rc.top = 0;
    rc.right = *pw;
    rc.bottom = *ph;
    if (!IntersectWRect(&rc, prcSubRect, &rc))
        return;
    *pw = rc.right - rc.left;
    *ph = rc.bottom - rc.top;
    f = 1.0 / (xreal)pFrame->width;
    *pfLeft = ((xreal)rc.left + 0.5) * f;
    *pfRight = ((xreal)rc.right - 0.5) * f;
    f = 1.0 / (xreal)pFrame->height;
    *pfTop = ((xreal)rc.top + 0.5) * f;
    *pfBottom = ((xreal)rc.bottom - 0.5) * f;
}

/* 047470: Draw_SpriteFrame (ecx = pFrame, eax = prcSubRect): the frame (or its sub-rectangle) as a 2D quad at x y,
 * GL_MODULATE, no depth writes, inside the scissor rectangle when one is set (Draw_EnableScissor) */
void Draw_SpriteFrame(mspriteframe_t *pFrame, const w42_wrect_t *prcSubRect, int x, int y)
{
    float fLeft = 0, fRight = 1.0f, fTop = 0, fBottom = 1.0f;
    int iWidth = pFrame->width, iHeight = pFrame->height;

    if (scissor_enabled) {
        qglScissor(scissor_x, scissor_y, scissor_width, scissor_height);
        qglEnable(GL_SCISSOR_TEST);
    }
    if (prcSubRect)
        AdjustSubRect(pFrame, &fLeft, &fRight, &fTop, &fBottom, &iWidth, &iHeight, prcSubRect);
    qglDepthMask(0);
    GL_Bind(pFrame->gl_texturenum);
    qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
    qglBegin(GL_QUADS);
    qglTexCoord2f(fLeft, fTop);
    qglVertex2f(x, y);
    qglTexCoord2f(fRight, fTop);
    qglVertex2f(x + iWidth, y);
    qglTexCoord2f(fRight, fBottom);
    qglVertex2f(x + iWidth, y + iHeight);
    qglTexCoord2f(fLeft, fBottom);
    qglVertex2f(x, y + iHeight);
    qglEnd();
    qglDepthMask(1);
    qglDisable(GL_SCISSOR_TEST);
}

/* 047600: Draw_SpriteFrameHoles: alpha tested (and alpha blended with gl_spriteblend) */
void Draw_SpriteFrameHoles(mspriteframe_t *pFrame, int x, int y, const w42_wrect_t *prcSubRect)
{
    qglEnable(GL_ALPHA_TEST);
    if (gl_spriteblend_value != 0.0f) {
        qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        qglEnable(GL_BLEND);
    }
    Draw_SpriteFrame(pFrame, prcSubRect, x, y);
    qglDisable(GL_ALPHA_TEST);
    qglDisable(GL_BLEND);
}

/* 047670: Draw_SpriteFrameGeneric (esi = pFrame, eax = width, ecx = height): blended with src / dst after the frame's
 * size is set to width x height (not restored) */
void Draw_SpriteFrameGeneric(mspriteframe_t *pFrame, int width, int height, int x, int y, const w42_wrect_t *prcSubRect,
                             int src, int dst)
{
    pFrame->width = width;
    pFrame->height = height;
    qglEnable(GL_BLEND);
    qglBlendFunc(src, dst);
    Draw_SpriteFrame(pFrame, prcSubRect, x, y);
    qglDisable(GL_BLEND);
}
