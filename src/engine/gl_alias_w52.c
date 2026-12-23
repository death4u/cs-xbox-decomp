/* gl_alias_w52.c - R_DrawAliasModel (Quake's gl_rmain.c; agent w52) */
#include "r_w52.h"

void R_RotateForEntity(const vec3_t origin, cl_entity_t *e);   /* 04C350 (eax = origin, ecx = e) */
void GL_DrawAliasFrame(byte *paliashdr, int posenum);   /* 04CB00 (eax = paliashdr, ecx = posenum) */
void *Cache_Check(cache_user_t *c);         /* 0C9080 */
GLOBAL(float, r_aliasambientlight);         /* 6E889C: ambientlight */
GLOBAL(float, r_avertexnormal_dots[16][256]);   /* 3731C8 */
GLOBAL(vec3_t, shadevector);                /* 6E7FB0 */
GLOBAL(cvar_t, gl_affinemodels);            /* 37744C */
#define GL_PERSPECTIVE_CORRECTION_HINT 0x0C50
#define GL_FASTEST 0x1101
#define GL_NICEST 0x1102
#define GL_SMOOTH 0x1D01
#define GL_FLAT 0x1D00
#define AH_I(h, off) (*(int *)((byte *)(h) + (off)))
#define AH_F(h, off) (*(float *)((byte *)(h) + (off)))

/* 04CBD0: R_DrawAliasModel: an alias (.mdl) model unless its box is outside the view: the light (the view model at
 * least 24, every dynamic light adds to the ambient part, at most 128 / 192 together; the flames fully lit), the
 * shade dots and shade vector by its yaw, then its skin (with its palette) and its frame's pose */
void R_DrawAliasModel(cl_entity_t *e)
{
    cl_entity_t *ent = r_currententity;
    model_t *clmodel = ent->model;
    vec3_t mins, maxs;
    xreal shade, d0, d1, d2, add, an, len;
    byte *paliashdr;
    dlight_t *dl;
    int i, skin, pal, frame, pose, numposes;

    mins[0] = clmodel->mins[0] + ent->origin[0];
    mins[1] = clmodel->mins[1] + ent->origin[1];
    mins[2] = clmodel->mins[2] + ent->origin[2];
    maxs[0] = clmodel->maxs[0] + ent->origin[0];
    maxs[1] = clmodel->maxs[1] + ent->origin[1];
    maxs[2] = clmodel->maxs[2] + ent->origin[2];
    for (i = 0; i < 4; i++)                     /* R_CullBox */
        if (BoxOnPlaneSide(mins, maxs, &frustum[i]) == 2)
            return;
    ent = r_currententity;
    r_entorigin[0] = ent->origin[0];
    r_entorigin[1] = ent->origin[1];
    r_entorigin[2] = ent->origin[2];
    modelorg[0] = r_origin[0] - r_entorigin[0];
    modelorg[1] = r_origin[1] - r_entorigin[1];
    modelorg[2] = r_origin[2] - r_entorigin[2];

    /* get lighting information */
    if (e == &cl_viewent && r_aliasambientlight < 24.0f) {
        shade = 24.0f;
        r_aliasambientlight = 24.0f;
    } else
        shade = r_aliasshadelight;
    for (i = 0, dl = cl_dlights; i < MAX_DLIGHTS; i++, dl++) {
        if (dl->die < cl_time)
            continue;
        d0 = (xreal)ent->origin[0] - dl->origin[0];
        d1 = (xreal)ent->origin[1] - dl->origin[1];
        d2 = (xreal)ent->origin[2] - dl->origin[2];
        add = dl->radius - R_sqrt(d0 * d0 + d1 * d1 + d2 * d2);
        if (add > 0.0f)
            r_aliasambientlight = r_aliasambientlight + add;
    }
    if (r_aliasambientlight > 128.0f)           /* clamp lighting so it doesn't overbright as much */
        r_aliasambientlight = 128.0f;
    if (r_aliasambientlight + shade > 192.0f)
        shade = 192.0f - r_aliasambientlight;
    if (!strcmp(clmodel->name, "progs/flame2.mdl") || !strcmp(clmodel->name, "progs/flame.mdl")) {
        r_aliasambientlight = 256.0f;           /* always give the flame a lot of light */
        shade = 256.0f;
    }
    shadedots = r_avertexnormal_dots[Q_ftol(e->angles[1] * (double)(16.0 / 360.0)) & 15];
    r_aliasshadelight = shade * 0.005;          /* / 200.0 */
    shadevector[2] = 1.0f;
    an = -((xreal)e->angles[1] * 0.0055555557f * 3.141592653589793);
    shadevector[0] = R_cos(an);
    shadevector[1] = R_sin(an);
    len = R_sqrt((xreal)shadevector[1] * shadevector[1] + (xreal)shadevector[0] * shadevector[0] + 1.0f);
    if (len != 0.0f) {                          /* VectorNormalize */
        len = 1.0f / len;
        shadevector[0] = shadevector[0] * len;
        shadevector[1] = shadevector[1] * len;
        shadevector[2] = len;
    }

    /* locate the proper data (Mod_Extradata) */
    clmodel = r_currententity->model;
    if (!clmodel)
        paliashdr = 0;
    else {
        paliashdr = Cache_Check(&clmodel->cache);
        if (!paliashdr) {
            Mod_LoadModel(clmodel, 1, 0);
            if (!clmodel->cache.data)
                Sys_Error("Mod_Extradata: caching failed");
            paliashdr = clmodel->cache.data;
        }
    }
    c_polys += AH_I(paliashdr, 0x40);           /* numtris */

    /* draw all the triangles */
    qglPushMatrix();
    R_RotateForEntity(e->origin, e);
    qglTranslatef(AH_F(paliashdr, 0x14), AH_F(paliashdr, 0x18), AH_F(paliashdr, 0x1C));   /* scale_origin */
    qglScalef(AH_F(paliashdr, 0x08), AH_F(paliashdr, 0x0C), AH_F(paliashdr, 0x10));       /* scale */
    skin = AH_I(paliashdr, 0x64 + 4 * r_currententity->curstate.skin);   /* gl_texturenum | (palette + 1) << 16 */
    pal = (skin >> 16) - 1;
    skin &= 0xFFFF;
    if (gl_nobind_value != 0.0f)
        skin = gl_defaulttexnum;
    currenttexture = skin;                      /* GL_Bind */
    qglBindTexture(GL_TEXTURE_2D, skin);
    if (pal >= 0 && gl_currentpalette != pal && qglColorTableEXT) {
        gl_currentpalette = pal;
        qglColorTableEXT(0x81FB, 0x1907, 256, 0x1907, 0x1401, gl_paletteslots[pal].palette);
    }
    qglShadeModel(GL_SMOOTH);
    qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
    if (gl_affinemodels.value != 0.0f)
        qglHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_FASTEST);
    frame = Q_ftol(r_currententity->curstate.frame);   /* R_SetupAliasFrame */
    if (frame >= AH_I(paliashdr, 0x44) || frame < 0)
        frame = 0;
    pose = AH_I(paliashdr, 0xE4 + 0x28 * frame);
    numposes = AH_I(paliashdr, 0xE8 + 0x28 * frame);
    if (numposes > 1)
        pose += Q_ftol(cl_time / AH_F(paliashdr, 0xEC + 0x28 * frame)) % numposes;
    GL_DrawAliasFrame(paliashdr, pose);
    qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, 7681.0f);   /* GL_REPLACE */
    qglShadeModel(GL_FLAT);
    if (gl_affinemodels.value != 0.0f)
        qglHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
    qglPopMatrix();
}
