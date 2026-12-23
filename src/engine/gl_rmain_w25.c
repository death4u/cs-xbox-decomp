/* gl_rmain_w25.c - the renderer's frame, continued (GoldSrc gl_rmain.c: R_SetupGL, R_RenderScene, R_RenderView,
 * entities, view model), agent w25. */
#define W25_DEFINES_R_SetupGL
#define W25_DEFINES_R_DrawEntitiesOnList
#define W25_DEFINES_R_DrawViewModel
#define W25_DEFINES_R_PreDrawViewModel
#define W25_DEFINES_R_PolyBlend
#include "r_w25.h"

/* 04E030: R_SetupGL: viewport, projection (perspective, 16:9 with r_anamorphic, an orthographic dev_overview),
 * mirror flip, the world matrix and the combined world-to-screen matrix with its inverse */
void R_SetupGL(void)
{
    int x, x2, y, y2, w, h, i, j;
    float screenaspect, fov_y;
    float *p = r_projection_matrix, *m = r_world_matrix;

    qglMatrixMode(GL_PROJECTION);
    qglLoadIdentity();
    x = r_refdef_vrect.x;
    x2 = r_refdef_vrect.x + r_refdef_vrect.width;
    y2 = glheight - r_refdef_vrect.height - r_refdef_vrect.y;
    y = glheight - r_refdef_vrect.y;
    /* fudge around because of frac screen scale */
    if (x > 0) x--;
    if (x2 < glwidth) x2++;
    if (y2 < 0) y2--;
    if (y < glheight) y++;
    w = x2 - x;
    h = y - y2;
    if (envmap) {
        x = y2 = 0;
        w = h = Q_ftol(gl_envmapsize.value);
        glheight = h;
        glwidth = h;
    }
    qglViewport(glx + x, gly + y2, w, h);

    screenaspect = (float)r_refdef_vrect.width / (float)r_refdef_vrect.height;
    if (r_anamorphic.value == 1.0)
        screenaspect = 16.0f / 9.0f;
    fov_y = CalcFov(scr_fov_value, (float)r_refdef_vrect.width, (float)r_refdef_vrect.height);
    if (r_refdef_onlyClientDraws) {
        xreal t = R_tan(fov_y * (double)(M_PI / 360.0));
        double bottom = -t;
        qglFrustum(bottom * screenaspect, t * screenaspect, bottom, t, 1.0, 16000.0);
    } else if (dev_overview.value != 0 && (r_allow_drawentities_cheat || cls_spectator)) {
        int wo = Q_ftol(4096.0f / gDevOverview.zoom);
        int ho = Q_ftol(4096.0f / (gDevOverview.zoom * screenaspect));
        qglOrtho(-wo, wo, -ho, ho, 16000.0f - gDevOverview.z_min, 16000.0f - gDevOverview.z_max);
    } else {
        MYgluPerspective(fov_y, screenaspect, 1.0, r_farclip);
    }

    if (mirror) {
        if (mirror_plane->normal[2] != 0)
            qglScalef(1, -1, 1);
        else
            qglScalef(-1, 1, 1);
        qglCullFace(GL_BACK);
    } else
        qglCullFace(GL_FRONT);
    qglGetFloatv(GL_PROJECTION_MATRIX, r_projection_matrix);

    qglMatrixMode(GL_MODELVIEW);
    qglLoadIdentity();
    qglRotatef(-90, 1, 0, 0);   /* put Z going up */
    qglRotatef(90, 0, 0, 1);    /* put Z going up */
    qglRotatef(-r_refdef_viewangles[2], 1, 0, 0);
    qglRotatef(-r_refdef_viewangles[0], 0, 1, 0);
    qglRotatef(-r_refdef_viewangles[1], 0, 0, 1);
    qglTranslatef(-r_refdef_vieworg[0], -r_refdef_vieworg[1], -r_refdef_vieworg[2]);
    qglGetFloatv(GL_MODELVIEW_MATRIX, r_world_matrix);

    if (gl_cull.value != 0)
        qglEnable(GL_CULL_FACE);
    else
        qglDisable(GL_CULL_FACE);
    qglDisable(GL_BLEND);
    qglDisable(GL_ALPHA_TEST);
    qglEnable(GL_DEPTH_TEST);

    /* world-to-screen: projection x world (column-major); gl_flipmatrix multiplies the transposes */
    if (gl_flipmatrix.value != 0) {
        for (j = 0; j < 4; j++)
            for (i = 0; i < 4; i++)
                gWorldToScreen[4 * j + i] = (xreal)p[4 * i + 3] * m[12 + j] + (xreal)p[4 * i] * m[j]
                                          + (xreal)p[4 * i + 2] * m[8 + j] + (xreal)p[4 * i + 1] * m[4 + j];
    } else {
        for (j = 0; j < 4; j++)
            for (i = 0; i < 4; i++)
                gWorldToScreen[4 * j + i] = (xreal)p[i] * m[4 * j] + (xreal)p[12 + i] * m[4 * j + 3]
                                          + (xreal)p[8 + i] * m[4 * j + 2] + (xreal)p[4 + i] * m[4 * j + 1];
    }
    InvertMatrix(gWorldToScreen, gScreenToWorld);
    D3D_UpdateViewProjInverse();
}

static entity_state_t *R_PlayerState(cl_entity_t *e)
{
    return (entity_state_t *)(cl_frames + (cl_parsecount % cl_update_backup) * CL_FRAME_SIZE + CL_FRAME_PLAYERSTATE)
           + (e->index - 1);
}

/* 04D0D0: R_DrawEntitiesOnList: the solid entities (brush models, studio models through the client DLL; a model that
 * follows another is drawn after it), translucent ones go to the sorted list; then the sprites */
void R_DrawEntitiesOnList(void)
{
    int i, j;

    if (r_drawentities.value == 0)
        return;
    for (i = 0; i < cl_numvisedicts; i++) {
        r_currententity = g_worldEntities[i];
        if (r_currententity->curstate.rendermode != kRenderNormal) {
            R_AddTEntity(r_currententity);
            continue;
        }
        switch (r_currententity->model->type) {
        case mod_brush:
            R_DrawBrushModel(r_currententity);
            break;
        case mod_studio:
            if (r_currententity->player) {
                pStudioAPI->StudioDrawPlayer(STUDIO_RENDER | STUDIO_EVENTS, R_PlayerState(r_currententity));
            } else if (r_currententity->curstate.movetype == MOVETYPE_FOLLOW) {
                for (j = 0; j < cl_numvisedicts; j++) {
                    if (g_worldEntities[j]->index == r_currententity->curstate.aiment) {
                        r_currententity = g_worldEntities[j];
                        if (r_currententity->player)
                            pStudioAPI->StudioDrawPlayer(0, R_PlayerState(r_currententity));
                        else
                            pStudioAPI->StudioDrawModel(0);
                        r_currententity = g_worldEntities[i];
                        pStudioAPI->StudioDrawModel(STUDIO_RENDER | STUDIO_EVENTS);
                        break;
                    }
                }
            } else {
                pStudioAPI->StudioDrawModel(STUDIO_RENDER | STUDIO_EVENTS);
            }
            break;
        }
    }

    r_blend = 1.0f;
    for (i = 0; i < cl_numvisedicts; i++) {
        r_currententity = g_worldEntities[i];
        if (r_currententity->curstate.rendermode != kRenderNormal || r_currententity->model->type != mod_sprite)
            continue;
        if (r_currententity->curstate.body) {
            VectorCopy(cl_entities[r_currententity->curstate.skin].attachment[r_currententity->curstate.body - 1], r_entorigin);
        } else {
            VectorCopy(r_currententity->origin, r_entorigin);
        }
        R_DrawSpriteModel(r_currententity);
    }
}

/* 04D300: R_DrawViewModel: the weapon in a third of the depth range; studio view models animate from the weapon's
 * start time with the player's colours, alias ones get R_LightPoint plus the dynamic lights.  Otherwise only the light
 * level under the view model is updated (the HUD's light meter) */
void R_DrawViewModel(void)
{
    float lightvec[3] = { -1, 0, 0 };
    colorVec c;
    int j, lnum;
    dlight_t *dl;
    vec3_t dist;
    xreal add;
    byte *pi;

    r_currententity = &cl_viewent;
    if (r_drawviewmodel.value == 0 || (cl_funcs_CL_IsThirdPerson && cl_funcs_CL_IsThirdPerson())
        || chase_active.value != 0 || envmap || r_drawentities.value == 0 || cl_stats_health <= 0
        || !r_currententity->model || cl_viewentity > cl_maxclients) {
        c = R_LightPoint(r_currententity->origin);
        cl_light_level = (c.r + c.g + c.b) / 3;
        return;
    }

    /* hack the depth range to prevent view model from poking into walls */
    qglDepthRange(gldepthmin, (gldepthmax - gldepthmin) * 0.3 + gldepthmin);
    R_Clear();
    switch (r_currententity->model->type) {
    case mod_brush:
        R_DrawBrushModel(r_currententity);
        break;
    case mod_alias:
        c = R_LightPoint(r_currententity->origin);
        j = (c.r + c.g + c.b) / 3;
        if (j < 24)
            j = 24;   /* always give some light on gun */
        r_viewlighting.ambientlight = j;
        r_viewlighting.shadelight = j;
        /* add dynamic lights */
        for (lnum = 0; lnum < MAX_DLIGHTS; lnum++) {
            dl = &cl_dlights[lnum];
            if (dl->radius == 0 || dl->die < cl_time)
                continue;
            dist[0] = r_currententity->origin[0] - dl->origin[0];
            dist[1] = r_currententity->origin[1] - dl->origin[1];
            dist[2] = r_currententity->origin[2] - dl->origin[2];
            add = dl->radius - Length(dist);
            if (add > 0)
                r_viewlighting.ambientlight = Q_ftol(r_viewlighting.ambientlight + add);
        }
        if (r_viewlighting.ambientlight > 128)
            r_viewlighting.ambientlight = 128;
        if (r_viewlighting.ambientlight + j > 192)
            r_viewlighting.shadelight = 192 - r_viewlighting.ambientlight;
        r_viewlighting.plightvec = lightvec;
        R_DrawAliasModel(r_currententity);
        break;
    case mod_studio:
        if (cl_weaponstarttime == 0)
            cl_weaponstarttime = cl_time;
        r_currententity->curstate.sequence = cl_weaponsequence;
        r_currententity->curstate.frame = 0;
        r_currententity->curstate.framerate = 1;
        r_currententity->curstate.animtime = cl_weaponstarttime;
        pi = cl_playerinfo + cl_playernum * PLAYERINFO_SIZE;
        r_currententity->curstate.colormap = *(unsigned short *)(pi + 0x170) & 0xFF;
        r_currententity->curstate.colormap = (pi[0x174] << 8) | (*(unsigned short *)(pi + 0x170) & 0xFF);
        cl_light_level = 128;
        pStudioAPI->StudioDrawModel(STUDIO_RENDER);
        break;
    }
    qglDepthRange(gldepthmin, gldepthmax);
    qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE_F);
}

/* 04D650: R_PreDrawViewModel: runs the studio view model's events (muzzle flashes, sounds) before the scene is drawn;
 * its attachments start at the view entity's origin */
void R_PreDrawViewModel(void)
{
    cl_entity_t *e;
    int i;

    r_currententity = &cl_viewent;
    if (r_drawviewmodel.value == 0 || (cl_funcs_CL_IsThirdPerson && cl_funcs_CL_IsThirdPerson()))
        return;
    e = r_currententity;
    if (chase_active.value != 0 || envmap || r_drawentities.value == 0 || cl_stats_health <= 0 || !e->model
        || cl_viewentity > cl_maxclients || e->model->type != mod_studio)
        return;
    if (cl_weaponstarttime == 0)
        cl_weaponstarttime = cl_time;
    e->curstate.sequence = cl_weaponsequence;
    e->curstate.frame = 0;
    e->curstate.framerate = 1;
    e->curstate.animtime = cl_weaponstarttime;
    for (i = 0; i < 4; i++) {
        e->attachment[i][0] = cl_entities[e->index].origin[0];
        e->attachment[i][1] = cl_entities[e->index].origin[1];
        e->attachment[i][2] = cl_entities[e->index].origin[2];
    }
    pStudioAPI->StudioDrawModel(STUDIO_EVENTS);
}

/* 04D860: R_PolyBlend: the screen fade (V_FadeAlpha) as a full-screen quad, blended or modulating */
void R_PolyBlend(void)
{
    int alpha;
    byte color[4];

    alpha = V_FadeAlpha();
    if (!alpha)
        return;
    qglDisable(GL_ALPHA_TEST);
    qglEnable(GL_BLEND);
    qglDisable(GL_DEPTH_TEST);
    qglColor4f(1, 1, 1, 1);
    GL_Bind(g_iWhiteTexture);
    if (cl_sf.fadeFlags & FFADE_MODULATE) {
        qglBlendFunc(GL_ZERO, GL_SRC_COLOR);
        color[0] = ((cl_sf.fader - 255) * alpha + 65025) >> 8;
        color[1] = ((cl_sf.fadeg - 255) * alpha + 65025) >> 8;
        color[2] = ((cl_sf.fadeb - 255) * alpha + 65025) >> 8;
        color[3] = 255;
    } else {
        qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        color[0] = cl_sf.fader;
        color[1] = cl_sf.fadeg;
        color[2] = cl_sf.fadeb;
        color[3] = alpha;
    }
    qglViewport(glx, gly, glwidth, glheight);
    qglMatrixMode(GL_PROJECTION);
    qglPushMatrix();
    qglLoadIdentity();
    qglOrtho(0, glwidth, glheight, 0, -99999, 99999);
    qglMatrixMode(GL_MODELVIEW);
    qglPushMatrix();
    qglLoadIdentity();
    qglDisable(GL_CULL_FACE);
    qglColor4ubv(color);
    qglBegin(GL_QUADS);
    qglTexCoord2f(0.5f, 0.5f);
    qglVertex2f(0, 0);
    qglVertex2f(0, glheight);
    qglVertex2f(glwidth, glheight);
    qglVertex2f(glwidth, 0);
    qglEnd();
    qglPopMatrix();
    qglMatrixMode(GL_PROJECTION);
    qglPopMatrix();
    qglEnable(GL_ALPHA_TEST);
    qglEnable(GL_DEPTH_TEST);
    qglEnable(GL_TEXTURE_2D);
    qglEnable(GL_CULL_FACE);
}
