/* gl_rlight_w22.c - dynamic lights and light sampling of the renderer (GoldSrc gl_rlight.c), agent w22. */
#include "r_w22.h"

/* 04B620: R_RenderDlight (esi = light): a flash-blend glow, a fan of 16 segments facing the viewer */
void R_RenderDlight(dlight_t *light)
{
    int i, j;
    float rad, v[3];
    double drad, s;
    xreal a, c;

    rad = light->radius * 0.35;
    v[0] = light->origin[0] - r_origin[0];
    v[1] = light->origin[1] - r_origin[1];
    v[2] = light->origin[2] - r_origin[2];
    if (R_sqrt((xreal)v[0] * v[0] + (xreal)v[1] * v[1] + (xreal)v[2] * v[2]) < rad) {
        /* the view is inside the light */
        AddLightBlend(1, 0.5, 0, light->radius * 0.0003);
        return;
    }
    qglBegin(GL_TRIANGLE_FAN);
    qglColor3f(0.2f, 0.1f, 0.0f);
    for (i = 0; i < 3; i++)
        v[i] = light->origin[i] - vpn[i] * rad;
    qglVertex3fv(v);
    qglColor3f(0, 0, 0);
    drad = rad;
    for (i = 16; i >= 0; i--) {
        a = i * (M_PI * 2 / 16);
        s = R_sin(a);
        c = R_cos(a);
        for (j = 0; j < 3; j++)
            v[j] = ((xreal)vright[j] * c + vup[j] * s) * drad + light->origin[j];
        qglVertex3fv(v);
    }
    qglEnd();
}

/* 04B790: R_RenderDlights: the glows of all live dynamic lights (gl_flashblend) */
void R_RenderDlights(void)
{
    int i;
    dlight_t *l;

    if (gl_flashblend_value == 0)
        return;
    r_dlightframecount = r_framecount + 1;   /* because the count hasn't advanced yet for this frame */
    qglDepthMask(0);
    qglDisable(GL_TEXTURE_2D);
    qglShadeModel(GL_SMOOTH);
    qglEnable(GL_BLEND);
    qglBlendFunc(GL_ONE, GL_ONE);
    l = cl_dlights;
    for (i = 0; i < MAX_DLIGHTS; i++, l++) {
        if (l->die < cl_time || l->radius == 0)
            continue;
        R_RenderDlight(l);
    }
    qglColor3f(1, 1, 1);
    qglDisable(GL_BLEND);
    qglEnable(GL_TEXTURE_2D);
    qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    qglDepthMask(1);
}
