/* gl_rmisc_w52.c - gl_rmisc.c / gl_rmain.c leftovers (agent w52) */
#define W52_DEFINES_R_TimeRefresh_f
#define W52_DEFINES_R_InitParticleTexture
#define W52_DEFINES_R_InitEmptyTexture
#include "r_w52.h"

/* 04F1C0: R_InitEmptyTexture: r_notexture_mip's GL texture "**empty**" from its own data, with a black palette whose
 * last entry is magenta */
void R_InitEmptyTexture(void)
{
    byte pal[768];
    int i;

    for (i = 0; i < 768; i++)
        pal[i] = 0;
    pal[765] = 255;
    pal[767] = 255;
    pal[766] = 0;
    r_notexture_mip->gl_texturenum = GL_LoadTexture("**empty**", 0, r_notexture_mip->width, r_notexture_mip->height,
                                                    (byte *)(r_notexture_mip + 1), 1, 0, pal, gl_texture_filter);
}

/* 04F250: R_InitParticleTexture: the 8 x 8 particle texture (white, dottexture as alpha), GL_MODULATE, linear filters */
void R_InitParticleTexture(void)
{
    byte data[8][8][4];
    int x, y;

    particletexture = xpr_numtextures++;
    GL_Bind(particletexture);
    for (x = 0; x < 8; x++)
        for (y = 0; y < 8; y++) {
            data[y][x][0] = 255;
            data[y][x][1] = 255;
            data[y][x][2] = 255;
            data[y][x][3] = -dottexture[x][y];
        }
    qglTexImage2D(GL_TEXTURE_2D, 0, 4, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
    qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, 9729.0f);   /* GL_LINEAR */
    qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, 9729.0f);
}

/* 04FA70: R_TimeRefresh_f ("timerefresh"): 128 views turning round in the front buffer, the time and frame rate */
void R_TimeRefresh_f(void)
{
    float start;
    xreal t;
    int i;

    qglDrawBuffer(GL_FRONT);
    qglFinish();
    start = Sys_FloatTime();
    for (i = 0; i < 128; i++) {
        r_refdef_viewangles[1] = (xreal)i * 2.8125;   /* i / 128.0 * 360.0 */
        R_RenderView();
    }
    qglFinish();
    t = Sys_FloatTime() - start;
    Con_Printf("%f seconds (%f fps)\n", (double)t, (double)(128.0f / t));
    qglDrawBuffer(GL_BACK);
    ((void (*)(void))g_pfnLauncher5EF674)();     /* GL_EndRendering */
}

/* 053FE0: R_CustomDecalShoot (ebx = entity, ecx = position, eax = flags): a player's spray: decal index -1 - playernum */
void R_CustomDecalShoot(texture_t *ptexture, int playernum, int entity, int modelIndex, float *position, int flags)
{
    R_DecalShoot_(ptexture, -1 - playernum, entity, modelIndex, position, flags);
}
