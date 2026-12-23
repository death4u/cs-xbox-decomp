/* gl_vid_w39.c - the GL start-up of the Xbox engine (GoldSrc gl_vidnt.c), agent w39 */
#define W39_DEFINES_GL_BeginRendering
#include "r_w39.h"

/* 056A10: GL_BeginRendering (esi = x, edx = y, ecx = width, stack = height): the whole window, as vid.width/height
 * and the console size too */
void GL_BeginRendering(int *x, int *y, int *width, int *height)
{
    *y = 0;
    *x = 0;
    *width = window_rect.right - window_rect.left;
    *height = window_rect.bottom - window_rect.top;
    vid_conwidth = vid_width = *width;
    vid_conheight = vid_height = *height;
    qglViewport(*x, *y, *width, *height);
    GLimp_LogNewFrame();
}
