/* gl_rlmap_w36.c - building a surface's lightmap from its light samples, light styles and dynamic lights
 * (GoldSrc gl_rsurf.c: R_AddDynamicLights, R_BuildLightMap), agent w36 */
#define W36_DEFINES_R_AddDynamicLights
#include "r_w36.h"
#undef R_BuildLightMap          /* (w31's redirect: defined here) */

/* 04FB10: R_AddDynamicLights: the dynamic lights touching the surface (surf->dlightbits) added to blocklights */
void R_AddDynamicLights(msurface_t *surf)
{
    int lnum, sd, td, s, t, smax, tmax, dist, i;
    float rad, minlight, local[2];
    vec3_t impact;
    mtexinfo_t *tex = surf->texinfo;
    dlight_t *dl;
    xreal ls, lt;

    smax = (surf->extents[0] >> 4) + 1;
    tmax = (surf->extents[1] >> 4) + 1;
    for (lnum = 0; lnum < MAX_DLIGHTS; lnum++) {
        if (!(surf->dlightbits & (1 << lnum)))
            continue;
        dl = &cl_dlights[lnum];
        impact[0] = dl->origin[0] - r_currententity->origin[0];
        impact[1] = dl->origin[1] - r_currententity->origin[1];
        impact[2] = dl->origin[2] - r_currententity->origin[2];
        rad = dl->radius - __builtin_fabsl((impact[2] * surf->plane->normal[2] + impact[1] * surf->plane->normal[1])
                                 + impact[0] * surf->plane->normal[0] - surf->plane->dist);
        if (!(rad < dl->minlight)) {
            minlight = rad - dl->minlight;
            ls = (impact[2] * tex->vecs[0][2] + impact[1] * tex->vecs[0][1]) + impact[0] * tex->vecs[0][0] + tex->vecs[0][3];
            lt = (impact[2] * tex->vecs[1][2] + impact[1] * tex->vecs[1][1]) + impact[0] * tex->vecs[1][0] + tex->vecs[1][3];
            local[0] = ls - surf->texturemins[0];
            local[1] = lt - surf->texturemins[1];
            for (t = 0, i = 0; t < tmax; t++, i += smax) {
                td = Q_ftol(local[1] - t * 16);
                if (td < 0)
                    td = -td;
                for (s = 0; s < smax; s++) {
                    sd = Q_ftol(local[0] - s * 16);
                    if (sd < 0)
                        sd = -sd;
                    if (sd > td)
                        dist = sd + (td >> 1);
                    else
                        dist = td + (sd >> 1);
                    if ((xreal)dist < minlight) {
                        int brightness = Q_ftol((rad - dist) * 256.0f);
                        blocklights[i + s][0] += (dl->color[0] * brightness) >> 8;
                        blocklights[i + s][1] += (dl->color[1] * brightness) >> 8;
                        blocklights[i + s][2] += (dl->color[2] * brightness) >> 8;
                    }
                }
            }
        }
    }
}

/* 04FD80: R_BuildLightMap (stack surf, eax = dest, stack stride): the surface's lightmap texels: the light samples
 * scaled by their styles, plus dynamic lights, through the light gamma table (GL_RGBA; gl_monolights: white with
 * the brightness inverted in alpha) or as inverted luminance (GL_LUMINANCE, GL_INTENSITY).  filterMode: one colour;
 * r_fullbright or a map without light data: full bright.  The light is scaled by 2^(1/lightgamma) unless
 * gl_overbright with gl_texsort does it in the blend */
void R_BuildLightMap(msurface_t *surf, byte *dest, int stride)
{
    int smax, tmax, t, i, j, size, maps, scale, lscale, r, g, b, v;
    byte *lightmap;
    int *bl;

    if (gl_overbright.value != 0 && gl_texsort)
        lscale = 256;
    else
        lscale = Q_ftol(pow_x87_w36(2.0, 1.0 / v_lightgamma.value) * 256.0 + 0.5);
    surf->cached_dlight = surf->dlightbits = surf->dlightbits & g_dlightActive;
    smax = (surf->extents[0] >> 4) + 1;
    tmax = (surf->extents[1] >> 4) + 1;
    size = smax * tmax;
    lightmap = surf->samples;
    if (size > BLOCKLIGHTS_SIZE) {
        Sys_Error("Error: lightmap for texture %s too large (%d x %d = %d luxels); cannot exceed %d\n",
                  surf->texinfo->texture->name, smax, tmax, size, BLOCKLIGHTS_SIZE);
        return;
    }
    if (filterMode) {
        if (size > 0) {
            r = Q_ftol(filterBrightness * filterColor[0] * 65280.0f);
            g = Q_ftol(filterColor[1] * filterBrightness * 65280.0f);
            b = Q_ftol(filterColor[2] * filterBrightness * 65280.0f);
            for (i = 0; i < size; i++) {
                blocklights[i][0] = r;
                blocklights[i][1] = g;
                blocklights[i][2] = b;
            }
        }
    } else if (r_fullbright.value == 0 && cl_worldmodel->lightdata) {
        for (i = 0; i < size; i++) {
            blocklights[i][0] = 0;
            blocklights[i][1] = 0;
            blocklights[i][2] = 0;
        }
        if (lightmap) {
            for (maps = 0; maps < MAXLIGHTMAPS && surf->styles[maps] != 255; maps++) {
                scale = d_lightstylevalue[surf->styles[maps]];
                surf->cached_light[maps] = scale;
                for (i = 0; i < size; i++) {
                    blocklights[i][0] += lightmap[i * 3 + 0] * scale;
                    blocklights[i][1] += lightmap[i * 3 + 1] * scale;
                    blocklights[i][2] += lightmap[i * 3 + 2] * scale;
                }
                lightmap += size * 3;
            }
        }
        if (surf->dlightframe == r_framecount)
            R_AddDynamicLights(surf);
    } else {
        for (i = 0; i < size; i++) {
            blocklights[i][0] = 0xFF00;
            blocklights[i][1] = 0xFF00;
            blocklights[i][2] = 0xFF00;
        }
    }

    switch (gl_lightmap_format) {
    case GL_RGBA:
        stride -= smax * 4;
        bl = blocklights[0];
        for (i = 0; i < tmax; i++, dest += stride) {
            for (j = 0; j < smax; j++) {
                v = (unsigned)(bl[0] * lscale) >> 14;
                if (v > 1023)
                    v = 1023;
                dest[0] = lineargammatable[v] >> 2;
                v = (unsigned)(bl[1] * lscale) >> 14;
                if (v > 1023)
                    v = 1023;
                dest[1] = lineargammatable[v] >> 2;
                v = (unsigned)(bl[2] * lscale) >> 14;
                if (v > 1023)
                    v = 1023;
                dest[2] = lineargammatable[v] >> 2;
                bl += 4;
                if (gl_monolights.value == 0) {
                    dest[3] = 255;
                } else {
                    dest[3] = 255 - ((dest[2] * 29 + dest[1] * 149 + dest[0] * 76) >> 8);
                    dest[2] = 255;
                    dest[1] = 255;
                    dest[0] = 255;
                }
                dest += 4;
            }
        }
        break;
    case GL_LUMINANCE:
    case GL_INTENSITY:
        bl = blocklights[0];
        for (i = 0; i < tmax; i++, dest += stride) {
            for (j = 0; j < smax; j++) {
                t = bl[0] >> 8;
                bl += 4;
                if (t > 255)
                    t = 255;
                dest[j] = 255 - t;
            }
        }
        break;
    default:
        Sys_Error("Bad lightmap format");
        return;
    }
}
