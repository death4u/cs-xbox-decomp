/* r_tri_w43.c - world <-> screen transforms of the triangle API (GoldSrc tri.c), agent w43 */
#define W43_DEFINES_ScreenTransform
#define W43_DEFINES_ScreenToWorld
#include "r_w43.h"
#undef ScreenTransform      /* (w38 redirects it to the original) */

/* 087D20: ScreenTransform: a world point through gWorldToScreen into normalised screen x, y (divided by w when w is
 * not 0); returns 1 when the point is at or behind the eye (w <= 0, tested on 1 / w) */
int ScreenTransform(const float *point, float *screen)
{
    xreal w;

    screen[0] = (xreal)gWorldToScreen[0] * point[0] + (xreal)gWorldToScreen[8] * point[2]
                + (xreal)gWorldToScreen[4] * point[1] + gWorldToScreen[12];
    screen[1] = (xreal)gWorldToScreen[1] * point[0] + (xreal)gWorldToScreen[9] * point[2]
                + (xreal)gWorldToScreen[5] * point[1] + gWorldToScreen[13];
    w = (xreal)gWorldToScreen[3] * point[0] + (xreal)gWorldToScreen[11] * point[2]
        + (xreal)gWorldToScreen[7] * point[1] + gWorldToScreen[15];
    if (w != 0) {
        w = 1.0 / w;
        screen[0] = w * screen[0];
        screen[1] = w * screen[1];
    }
    return w <= 0;
}

/* 087DD0: ScreenToWorld: a screen point through gScreenToWorld back into the world (divided by w when w is not 0) */
void ScreenToWorld(const float *screen, float *point)
{
    xreal w;

    point[0] = (xreal)gScreenToWorld[0] * screen[0] + (xreal)gScreenToWorld[8] * screen[2]
               + (xreal)gScreenToWorld[4] * screen[1] + gScreenToWorld[12];
    point[1] = (xreal)gScreenToWorld[1] * screen[0] + (xreal)gScreenToWorld[9] * screen[2]
               + (xreal)gScreenToWorld[5] * screen[1] + gScreenToWorld[13];
    point[2] = (xreal)gScreenToWorld[2] * screen[0] + (xreal)gScreenToWorld[10] * screen[2]
               + (xreal)gScreenToWorld[6] * screen[1] + gScreenToWorld[14];
    w = (xreal)gScreenToWorld[3] * screen[0] + (xreal)gScreenToWorld[11] * screen[2]
        + (xreal)gScreenToWorld[7] * screen[1] + gScreenToWorld[15];
    if (w != 0) {
        w = 1.0 / w;
        point[0] = w * point[0];
        point[1] = w * point[1];
        point[2] = w * point[2];
    }
}
