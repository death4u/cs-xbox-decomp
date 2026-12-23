/* gl_draw_w22.c - texture helpers and 2D drawing of the renderer (GoldSrc gl_draw.c), agent w22. */
#include "r_w22.h"

/* 047990: GL_ComputeScaledSize (eax = width, ebx = height): the power-of-two texture size for an image, rounded down
 * with gl_round_down, reduced by gl_picmip and clamped to gl_max_size */
void GL_ComputeScaledSize(int width, int height, int *scaled_width, int *scaled_height)
{
    int sw, sh;

    for (sw = 1; sw < width; sw <<= 1)
        ;
    if (gl_round_down.value > 0 && width < sw
        && (gl_round_down.value == 1 || sw - width > (sw >> Q_ftol(gl_round_down.value))))
        sw >>= 1;
    for (sh = 1; sh < height; sh <<= 1)
        ;
    if (gl_round_down.value > 0 && height < sh
        && (gl_round_down.value == 1 || sh - height > (sh >> Q_ftol(gl_round_down.value))))
        sh >>= 1;

    sw >>= Q_ftol(gl_picmip.value);
    sh >>= Q_ftol(gl_picmip.value);
    if (gl_max_size.value == 0)
        gl_max_size.value = 1024;
    if ((xreal)sw > gl_max_size.value)
        sw = Q_ftol(gl_max_size.value);
    if ((xreal)sh > gl_max_size.value)
        sh = Q_ftol(gl_max_size.value);
    if (scaled_width)
        *scaled_width = sw;
    if (scaled_height)
        *scaled_height = sh;
}
