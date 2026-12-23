/* gl_rsurf_w28.c - surfaces (GoldSrc gl_rsurf.c), agent w28: texture animation, the multitexture switches and the
 * polygon emitters.  The surface drawers live in gl_rpoly_w28.c (their tests call these originals). */
#define W28_DEFINES_R_TextureAnimation
#define W28_DEFINES_ScrollOffset
#define W28_DEFINES_DrawGLPolyScroll
#define W28_DEFINES_DrawGLSolidPoly
#include "r_w28.h"

double fmod(double x, double y);

/* 050180: R_TextureAnimation: the frame of an animated texture ('+' by time, '-' by a random table per position);
 * the entity's frame picks the alternate animation */
texture_t *R_TextureAnimation(msurface_t *s)
{
    texture_t *base = s->texinfo->texture;
    int reletive, count, i, j;

    if (rtable[0][0] == 0) {
        for (i = 0; i < MOD_FRAMES; i++)
            for (j = 0; j < MOD_FRAMES; j++)
                rtable[i][j] = RandomLong(0, 0x7FFF);
    }
    if (r_currententity && r_currententity->curstate.frame != 0 && base->alternate_anims)
        base = base->alternate_anims;
    if (!base->anim_total)
        return base;
    if (base->name[0] == '-') {
        int tx = (int)((unsigned)(s->texturemins[0] + (base->width << 16)) / base->width) % MOD_FRAMES;
        int ty = (int)((unsigned)(s->texturemins[1] + (base->height << 16)) / base->height) % MOD_FRAMES;
        reletive = rtable[tx][ty] % base->anim_total;
    } else {
        reletive = Q_ftol(cl_time * 10.0) % base->anim_total;
    }
    count = 0;
    while (base->anim_min > reletive || base->anim_max <= reletive) {
        base = base->anim_next;
        if (!base)
            Sys_Error("R_TextureAnimation: broken cycle");
        if (++count > 100)
            Sys_Error("R_TextureAnimation: infinite cycle");
    }
    return base;
}

/* 050370: GL_DisableMultitexture */
void GL_DisableMultitexture(void)
{
    if (mtexenabled) {
        qglDisable(GL_TEXTURE_2D);
        GL_SelectTexture(gl_texture0);
        mtexenabled = 0;
    }
}

/* 0503A0: GL_EnableMultitexture */
void GL_EnableMultitexture(void)
{
    if (gl_mtexable) {
        GL_SelectTexture(gl_texture1);
        qglEnable(GL_TEXTURE_2D);
        mtexenabled = 1;
    }
}

/* 0503D0: R_SetBrushPixelShader (eax = detail): the device's own pixel shader object gets the brush program (texture x
 * lightmap, x detail texture with r_detailtextures); the emulated texture environment is off until the caller resets
 * xgl_useTextureStages */
void R_SetBrushPixelShader(int detail)
{
    byte *device = D3D__pDevice;
    *(int *)(device + 0x928) = 0;
    *(int *)(device + 0x924) = 1;
    *(void **)(device + 0x92C) = detail ? g_psBrushDetail : g_psBrush;
    D3DDevice_SetPixelShader(device + 0x924);
    xgl_useTextureStages = 0;
}

/* 050C10: DrawGLWaterPoly (ebx = p): the warped water surface (texture coordinates s t) */
void DrawGLWaterPoly(glpoly_t *p)
{
    float (*v)[VERTEXSIZE] = p->verts;
    vec3_t nv;
    int i;

    qglBegin(GL_TRIANGLE_FAN);
    for (i = 0; i < p->numverts; i++, v++) {
        qglTexCoord2f(v[0][3], v[0][4]);
        nv[0] = R_sin(v[0][2] * 0.05 + realtime) * R_sin(v[0][1] * 0.05 + realtime) * 8.0 + v[0][0];
        nv[1] = R_sin(v[0][2] * 0.05 + realtime) * R_sin(v[0][0] * 0.05 + realtime) * 8.0 + v[0][1];
        nv[2] = v[0][2];
        qglVertex3fv(nv);
    }
    qglEnd();
}

/* 050CD0: DrawGLWaterPolyLightmap (ebx = p): the same with the lightmap coordinates */
void DrawGLWaterPolyLightmap(glpoly_t *p)
{
    float (*v)[VERTEXSIZE] = p->verts;
    vec3_t nv;
    int i;

    qglBegin(GL_TRIANGLE_FAN);
    for (i = 0; i < p->numverts; i++, v++) {
        qglTexCoord2f(v[0][5], v[0][6]);
        nv[0] = R_sin(v[0][2] * 0.05 + realtime) * R_sin(v[0][1] * 0.05 + realtime) * 8.0 + v[0][0];
        nv[1] = R_sin(v[0][2] * 0.05 + realtime) * R_sin(v[0][0] * 0.05 + realtime) * 8.0 + v[0][1];
        nv[2] = v[0][2];
        qglVertex3fv(nv);
    }
    qglEnd();
}

/* 050D90: DrawGLPoly (ebx = p) */
void DrawGLPoly(glpoly_t *p)
{
    float (*v)[VERTEXSIZE] = p->verts;
    int i;

    qglBegin(GL_POLYGON);
    for (i = 0; i < p->numverts; i++, v++) {
        qglTexCoord2f(v[0][3], v[0][4]);
        qglVertex3fv(v[0]);
    }
    qglEnd();
}

/* 050DD0: ScrollOffset (eax = pEntity): the texture scroll of a conveyor (rendercolor: speed g*256+b / 16, r = 0
 * backwards), in texture widths: fmod(cl.time * speed / width, 1) */
xreal ScrollOffset(msurface_t *psurface, cl_entity_t *pEntity)
{
    xreal speed = (xreal)((pEntity->curstate.rendercolor[1] << 8) + pEntity->curstate.rendercolor[2]) * 0.0625;
    xreal x;
    float sOffset;

    if (!pEntity->curstate.rendercolor[0])
        speed = -speed;
    x = (1.0 / (xreal)psurface->texinfo->texture->width) * speed * cl_time;
    sOffset = x;
    if (x < 0)
        return fmod(sOffset, -1.0);
    return fmod(sOffset, 1.0);
}

/* 050E60: DrawGLPolyScroll (ecx = psurface, eax = pEntity) */
void DrawGLPolyScroll(msurface_t *psurface, cl_entity_t *pEntity)
{
    float sOffset = ScrollOffset(psurface, pEntity);
    glpoly_t *p = psurface->polys;
    float (*v)[VERTEXSIZE] = p->verts;
    int i;

    qglBegin(GL_POLYGON);
    for (i = 0; i < p->numverts; i++, v++) {
        qglTexCoord2f(sOffset + v[0][3], v[0][4]);
        qglVertex3fv(v[0]);
    }
    qglEnd();
}

/* 050ED0: DrawGLSolidPoly (esi = p): kRenderTransColor brushes: the polygon in the entity's colour, gl_wireframe
 * outlines it (2: through walls) */
void DrawGLSolidPoly(glpoly_t *p)
{
    float (*v)[VERTEXSIZE];
    int i;

    qglColor4f(r_currententity->curstate.rendercolor[0] * (1.0 / 256), r_currententity->curstate.rendercolor[1] * (1.0 / 256),
               r_currententity->curstate.rendercolor[2] * (1.0 / 256), r_blend);
    qglBegin(GL_POLYGON);
    for (i = 0, v = p->verts; i < p->numverts; i++, v++)
        qglVertex3fv(v[0]);
    qglEnd();
    if (gl_wireframe_value != 0) {
        if (gl_wireframe_value == 2)
            qglDisable(GL_DEPTH_TEST);
        qglColor3f(1, 1, 1);
        qglBegin(GL_LINE_LOOP);
        for (i = 0, v = p->verts; i < p->numverts; i++, v++)
            qglVertex3fv(v[0]);
        qglEnd();
        if (gl_wireframe_value == 2)
            qglEnable(GL_DEPTH_TEST);
    }
}
