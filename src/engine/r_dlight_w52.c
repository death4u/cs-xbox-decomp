/* r_dlight_w52.c - the engine's R_StudioDynamicLight (agent w52) */
#define W48_DEFINES_R_StudioDynamicLightEngine
#include "r_w52.h"
extern int g_lightCache;                         /* gl_rlight_w22.c (p4): the light-lookup cache */
msurface_t *LightCache_Surface(const float *start, const float *end);

/* 08FDA0: R_StudioDynamicLightEngine (GoldSrc R_StudioDynamicLight; Ghidra splits it at 08FDF1): the entity's
 * ambient / shade light, light colour and direction: the sky light when the sky is seen straight up along sv_skyvec
 * (or STUDIO_FORCESKYLIGHT), else four light samples below the entity whose differences give the direction; the
 * renderfx light multiplier; every dynamic light; v_direct; the cl_brighten boost of other players near the view */
void R_StudioDynamicLightEngine(cl_entity_t *ent, alight_t *plight)
{
    vec3_t lightvec, start, end, dir, sq;
    float lum[3], fcolor[3], fshade, dist, add, finv;
    unsigned r, g, b, a = 0, m;
    msurface_t *surf;
    colorVec c;
    xreal lum3, f, total, lv0, lv2, R, G, k, t, scale;
    int i, shade, ambient;
    dlight_t *dl;
    cl_entity_t *e;

    if (r_fullbright.value == 1.0f) {
        plight->shadelight = 0;
        plight->ambientlight = 192;
        plight->plightvec[0] = 0;
        plight->plightvec[1] = 0;
        plight->plightvec[2] = -1.0f;
        plight->color[0] = 1.0f;
        plight->color[1] = 1.0f;
        plight->color[2] = 1.0f;
        return;
    }
    lightvec[1] = 0;
    lightvec[0] = 0;
    lightvec[2] = 1.0f;
    if (!(ent->curstate.effects & EF_INVLIGHT))
        lightvec[2] = -1.0f;
    start[0] = ent->origin[0];
    start[1] = ent->origin[1];
    start[2] = ent->origin[2] - lightvec[2] * 8.0f;
    r = g = b = 0;
    if ((xreal)w52_movevars_sky.skycolor[2] + w52_movevars_sky.skycolor[1] + w52_movevars_sky.skycolor[0] != 0.0f) {
        end[0] = ent->origin[0] - w52_movevars_sky.skyvec[0] * 8192.0f;
        end[1] = ent->origin[1] - w52_movevars_sky.skyvec[1] * 8192.0f;
        end[2] = ent->origin[2] - w52_movevars_sky.skyvec[2] * 8192.0f;
        surf = g_lightCache ? LightCache_Surface(start, end) : SurfaceAtPoint(cl_worldmodel, cl_worldmodel->nodes, start, end);
        if ((ent->model->flags & STUDIO_FORCESKYLIGHT) || (surf && (surf->flags & SURF_DRAWSKY))) {
            r = Q_ftol(w52_movevars_sky.skycolor[0]);
            g = Q_ftol(w52_movevars_sky.skycolor[1]);
            b = Q_ftol(w52_movevars_sky.skycolor[2]);
            lightvec[0] = w52_movevars_sky.skyvec[0];
            lightvec[1] = w52_movevars_sky.skyvec[1];
            lightvec[2] = w52_movevars_sky.skyvec[2];
        }
    }
    if (g + b + r == 0) {
        /* the light below the entity, and its gradient from four samples 16 units around it */
        end[2] = lightvec[2] * 2048.0f;
        end[0] = (xreal)lightvec[0] * 2048.0f + start[0];
        end[1] = (xreal)lightvec[1] * 2048.0f + start[1];
        end[2] = end[2] + start[2];
        c = R_LightVec(start, end);
        r = c.r;
        g = c.g;
        b = c.b;
        a = c.a;
        start[0] = start[0] - 16.0f;
        start[1] = start[1] - 16.0f;
        end[0] = end[0] - 16.0f;
        end[1] = end[1] - 16.0f;
        c = R_LightVec(start, end);
        lum[0] = (xreal)(c.b + c.g + c.r) * (double)(1.0 / 768);
        start[0] = start[0] + 32.0f;
        end[0] = end[0] + 32.0f;
        c = R_LightVec(start, end);
        lum[1] = (xreal)(c.b + c.g + c.r) * (double)(1.0 / 768);
        start[1] = start[1] + 32.0f;
        end[1] = end[1] + 32.0f;
        c = R_LightVec(start, end);
        lum[2] = (xreal)(c.b + c.g + c.r) * (double)(1.0 / 768);
        start[0] = start[0] - 32.0f;
        end[0] = end[0] - 32.0f;
        c = R_LightVec(start, end);
        lum3 = (xreal)(c.b + c.g + c.r) * (double)(1.0 / 768);
        lightvec[0] = (xreal)lum[0] - lum[1] - lum[2] + lum3;
        lightvec[1] = (xreal)lum[1] + lum[0] - lum[2] - lum3;
        VectorNormalize(lightvec);
        if (r > g && r > b)
            r = g = b = Q_ftol((xreal)(g + b + r) * (float)(1.0f / 3));
    }
    e = r_currententity;
    if (e->curstate.renderfx == kRenderFxLightMultiplier && e->curstate.renderamt != 10) {
        f = (xreal)e->curstate.renderamt * 0.1f;
        r = Q_ftol((xreal)r * f);
        g = Q_ftol((xreal)g * f);
        b = Q_ftol((xreal)b * f);
        e = r_currententity;
    }
    e->cvFloorColor.r = r;
    e->cvFloorColor.g = g;
    e->cvFloorColor.b = b;
    e->cvFloorColor.a = a;                      /* the first sample's (uninitialised in the original without one) */

    R = (xreal)r;
    G = (xreal)g;
    fcolor[1] = G;
    fcolor[2] = (xreal)b;
    m = r > g ? r : g;
    total = (xreal)m;
    if (!(total > fcolor[2]))
        total = fcolor[2];
    if (total == 0.0f)
        total = 1.0f;
    lightvec[0] = lightvec[0] * total;
    lightvec[1] = lightvec[1] * total;
    lightvec[2] = lightvec[2] * total;
    lv0 = lightvec[0];
    lv2 = lightvec[2];
    for (i = 0, dl = cl_dlights; i < MAX_DLIGHTS; i++, dl++) {
        if (dl->die < cl_time)
            continue;
        dir[0] = ent->origin[0] - dl->origin[0];
        dir[1] = ent->origin[1] - dl->origin[1];
        dir[2] = ent->origin[2] - dl->origin[2];
        dist = R_sqrt((xreal)dir[0] * dir[0] + (xreal)dir[1] * dir[1] + (xreal)dir[2] * dir[2]);
        t = (xreal)dl->radius - dist;
        add = t;
        if (!(t > 0.0f))
            continue;
        k = add;
        if (dist > 1.0)
            k = k / dist;
        total = total + add;
        t = dir[0] * k;
        dir[1] = k * dir[1];
        dir[2] = k * dir[2];
        lv0 = lv0 + t;
        lightvec[1] = dir[1] + lightvec[1];
        lv2 = lv2 + dir[2];
        R = R + (xreal)dl->color[0] * add * (double)(1.0 / 256);
        G = G + (xreal)dl->color[1] * add * (double)(1.0 / 256);
        fcolor[2] = (xreal)dl->color[2] * add * (double)(1.0 / 256) + fcolor[2];
    }
    fcolor[1] = G;
    if (ent->model->flags & STUDIO_AMBIENTLIGHT)
        scale = 0.6f;
    else {
        scale = v_direct.value;
        if (1.0 < scale)
            scale = 1.0;
        if (0.75 > scale)
            scale = 0.75;
    }
    lightvec[0] = scale * lv0;
    lightvec[1] = lightvec[1] * scale;
    lightvec[2] = scale * lv2;
    sq[0] = lightvec[0] * lightvec[0];
    sq[1] = lightvec[1] * lightvec[1];
    sq[2] = lightvec[2] * lightvec[2];
    shade = Q_ftol(R_sqrt((xreal)sq[0] + sq[1] + sq[2]));
    plight->shadelight = shade;
    fshade = shade;
    ambient = Q_ftol(total - fshade);
    plight->ambientlight = ambient;
    t = R > G ? R : G;
    if (!(t > fcolor[2]))
        t = fcolor[2];
    if (t == 0.0f) {
        plight->color[0] = 1.0f;
        plight->color[1] = 1.0f;
        plight->color[2] = 1.0f;
    } else {
        t = 1.0 / t;
        finv = t;
        plight->color[0] = t * R;
        plight->color[1] = finv * fcolor[1];
        plight->color[2] = finv * fcolor[2];
    }

    if (ent->player && cv_brighten.value != 0.0f) {
        /* other players are lit up between cl_brighten_minrange and _maxrange from the view */
        xreal d0 = (xreal)ent->origin[0] - v_origin[0], d1 = (xreal)ent->origin[1] - v_origin[1],
              d2 = (xreal)ent->origin[2] - v_origin[2];
        dist = R_sqrt(d2 * d2 + d1 * d1 + d0 * d0);
        if (dist > cv_brighten_maxrange.value) {
            t = (xreal)cv_brighten_ambient.value + ambient;
            add = t;
            t = (xreal)ambient;
            plight->ambientlight = Q_ftol(t > (cv_brighten_maxambient.value < add ? cv_brighten_maxambient.value : add) ? t
                                          : (cv_brighten_maxambient.value < add ? cv_brighten_maxambient.value : add));
            t = (xreal)fshade + cv_brighten_shade.value;
        } else if (dist > cv_brighten_minrange.value) {
            f = ((xreal)dist - cv_brighten_minrange.value)
              / ((xreal)cv_brighten_maxrange.value - cv_brighten_minrange.value);
            t = (xreal)ambient;
            add = (xreal)cv_brighten_ambient.value * f + t;
            plight->ambientlight = Q_ftol(t > (cv_brighten_maxambient.value < add ? cv_brighten_maxambient.value : add) ? t
                                          : (cv_brighten_maxambient.value < add ? cv_brighten_maxambient.value : add));
            t = f * cv_brighten_shade.value + fshade;
        } else
            goto clamp;
        k = cv_brighten_maxshade.value < t ? (xreal)cv_brighten_maxshade.value : t;
        plight->shadelight = Q_ftol(fshade > k ? (xreal)fshade : k);
    }
clamp:
    if (plight->ambientlight > 128)
        plight->ambientlight = 128;
    if (plight->ambientlight + plight->shadelight > 255)
        plight->shadelight = 255 - plight->ambientlight;
    t = R_sqrt((xreal)sq[0] + sq[1] + sq[2]);
    if (t != 0.0f) {
        t = 1.0f / t;
        lightvec[0] = lightvec[0] * t;
        lightvec[1] = lightvec[1] * t;
        lv2 = t * lightvec[2];
    } else
        lv2 = lightvec[2];
    plight->plightvec[0] = lightvec[0];
    plight->plightvec[1] = lightvec[1];
    plight->plightvec[2] = lv2;
}
