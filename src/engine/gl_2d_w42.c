/* gl_2d_w42.c - the 2D drawing state (GoldSrc gl_vidnt.c GL_Set2D / GL_Finish2D), agent w42 */
#include "r_w42.h"
#undef GL_Set2D         /* (w39's CDECL list redirects both names unconditionally) */
#undef GL_Finish2D


/* 058F70: GL_Set2D: the whole window as a 2D ortho projection (y down), no depth test, culling or blending, alpha
 * test on (> 0.05), white */
void GL_Set2D(void)
{
    qglViewport(glx, gly, glwidth, glheight);
    qglMatrixMode(GL_PROJECTION);
    qglPushMatrix();
    qglLoadIdentity();
    qglOrtho(0, glwidth, glheight, 0, -99999, 99999);
    qglMatrixMode(GL_MODELVIEW);
    qglPushMatrix();
    qglLoadIdentity();
    qglDisable(GL_DEPTH_TEST);
    qglDisable(GL_CULL_FACE);
    qglDisable(GL_BLEND);
    qglEnable(GL_ALPHA_TEST);
    qglAlphaFunc(GL_GREATER, 0.05f);
    qglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

/* 059060: GL_Finish2D: both matrices back, depth test, culling and blending on */
void GL_Finish2D(void)
{
    qglMatrixMode(GL_PROJECTION);
    qglPopMatrix();
    qglMatrixMode(GL_MODELVIEW);
    qglPopMatrix();
    qglEnable(GL_DEPTH_TEST);
    qglEnable(GL_CULL_FACE);
    qglEnable(GL_BLEND);
}
