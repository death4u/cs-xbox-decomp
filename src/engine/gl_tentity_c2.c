/* gl_tentity_c2.c: the transparent entities of a picture (0x093180-0x09397F): they are drawn after everything else, the most
 * distant first */
#include "r_studio_c2.h"
#include "plat_svt.h"

/* 093180: AllocateTransObjects */
void AllocateTransObjects(int count)
{
    if (cl_transObjects) Con_Printf("Transparent objects reallocate\n");     /* sic: and the old list is lost */
    cl_transObjects = malloc(count * sizeof(transObjRef));
    cl_maxTransObjs = count;
    memset(cl_transObjects, 0, count * sizeof(transObjRef));
}

/* 0931F0: GlowBlend: the brightness of a glow sprite at r_entorigin: 0 when something hides it.  Gives the sprite a size that does
 * not depend on the distance */
float GlowBlend(cl_entity_t *ent)
{
    float dist;
    xreal dx = (xreal)r_entorigin[0] - r_origin[0], dy = (xreal)r_entorigin[1] - r_origin[1], dz = (xreal)r_entorigin[2] - r_origin[2];
    pmtrace_t trace;
    dist = xsqrt(dz * dz + dy * dy + dx * dx);
#ifdef PLATFORM_VITA
    /* server thread: the traces share pmove and the hull caches with the server's player moves; the screen meets
     * the server at a fixed point and traces with the client's pmove of this frame, as in the serial frame */
    void *svt_pm = pmove;
    if (g_plat_svt_overlap) {
        plat_svt_client_gate();
        pmove = plat_svt_client_pmove();
    }
#endif
    PM_USEHULL(pmove) = 2;
    trace = PM_PlayerTraceExt(r_origin, r_entorigin, r_traceglow.value ? PM_GLASS_IGNORE : PM_GLASS_IGNORE | PM_STUDIO_IGNORE, pmove->numphysent,
        pmove->physents, -1, NULL);
#ifdef PLATFORM_VITA
    pmove = svt_pm;
#endif
    if ((1.0 - (xreal)trace.fraction) * dist > 8.0) return 0.0f;
    if (ent->curstate.renderfx == FX_NO_DISSIPATION) return ent->curstate.renderamt * (1.0 / 255.0);
    xreal brightness = 19000.0 / ((xreal)dist * dist);
    if (brightness < 0.05) brightness = 0.05f;
    if (brightness > 1.0) brightness = 1.0f;
    ent->curstate.scale = (xreal)dist * 0.005;
    return brightness;
}

/* the square of the distance between the viewer and the middle of the entity's model */
static inline xreal EntityDistance(const cl_entity_t *ent)
{
    const model_t *model = ent->model;
    float center[3];
    xreal d[3];
    int i;
    for (i = 0; i < 3; i++) {
        center[i] = ((xreal)model->maxs[i] + model->mins[i]) * 0.5f;
        center[i] = (xreal)center[i] + ent->origin[i];
        d[i] = (xreal)r_origin[i] - center[i];
    }
    return d[2] * d[2] + d[1] * d[1] + d[0] * d[0];
}

/* 093340: AddTEntity: puts an entity in its place in the sorted list */
void AddTEntity(cl_entity_t *ent)
{
    xreal dist;
    int i;
    if (cl_numTransObjs >= cl_maxTransObjs) Sys_Error("AddTentity: Too many objects");
    if (!ent->model || ent->model->type != MODEL_BRUSH || ent->curstate.rendermode != RM_TRANS_ALPHA)
        dist = EntityDistance(ent);          /* sic: also without a model */
    else
        dist = 1000000000.0f;                /* water and glass of the map: first */
    for (i = cl_numTransObjs; i > 0 && cl_transObjects[i - 1].distance < dist; i--) cl_transObjects[i] = cl_transObjects[i - 1];
    cl_transObjects[i].distance = dist;
    cl_transObjects[i].pEnt = ent;
    cl_numTransObjs++;
}

/* 093520: AppendTEntity: the same without sorting */
void AppendTEntity(cl_entity_t *ent)
{
    if (r_onlyClientDraws) return;
    if (cl_numTransObjs >= cl_maxTransObjs) Sys_Error("AddTentity: Too many objects");
    transObjRef *ref = &cl_transObjects[cl_numTransObjs++];
    ref->pEnt = ent;
    ref->distance = EntityDistance(ent);
}

#define STUDIO_RENDER_AND_EVENTS (STUDIO_RENDER | STUDIO_EVENTS)
static inline entity_state_t *PlayerState(int index)
{
    return (entity_state_t *)&cl_playerstates[cl_parsecount % cl_update_backup][(index - 1) * (int)sizeof(entity_state_t)];
}

/* 093600: R_DrawTEntitiesOnList: draws the list and the transparent triangles of the client DLL, empties the list */
void R_DrawTEntitiesOnList(int clientOnly)
{
    int i, j;
    if (!r_drawentities.value) return;
    if (!clientOnly) {
        for (i = 0; i < cl_numTransObjs; i++) {
            qglDisable(GL_FOG);
            r_currententity = cl_transObjects[i].pEnt;
            r_blend = CL_FxBlend(r_currententity);
            if (r_blend <= 0.0f) continue;
            r_blend = (xreal)r_blend * (1.0 / 255.0);
            if (r_currententity->curstate.rendermode == RM_GLOW && r_currententity->model->type != MODEL_SPRITE) Con_Printf("Non-sprite set to glow!\n");
            if (r_onlyClientDraws) continue;
            switch (r_currententity->model->type) {
            case MODEL_BRUSH:
                if (r_fogOn && r_currententity->curstate.rendermode != RM_GLOW && r_currententity->curstate.rendermode != RM_TRANS_ADD) qglEnable(GL_FOG);
                R_DrawBrushModel(r_currententity);
                break;
            case MODEL_SPRITE:
                if (r_currententity->curstate.body) {      /* the attachment of the entity `skin' */
                    const float *attachment = R_GetAttachmentPoint(r_currententity->curstate.skin, r_currententity->curstate.body);
                    VectorCopy(attachment, r_entorigin);
                } else
                    VectorCopy(r_currententity->origin, r_entorigin);
                if (r_currententity->curstate.rendermode == RM_GLOW) r_blend = (xreal)GlowBlend(r_currententity) * r_blend;
                if (r_blend != 0.0f) R_DrawSpriteModel(r_currententity);
                break;
            case MODEL_ALIAS:
                R_DrawAliasModel(r_currententity);
                break;
            case MODEL_STUDIO:
                if (!r_currententity->curstate.renderamt) break;
                if (r_currententity->player) {
                    g_pStudioAPI->StudioDrawPlayer(STUDIO_RENDER_AND_EVENTS, PlayerState(r_currententity->index));
                    break;
                }
                if (r_currententity->curstate.movetype == MOVETYPE_FOLLOW) {      /* the bones of the entity it follows are needed first */
                    for (j = 0; j < cl_numTransObjs; j++) {
                        if (cl_transObjects[j].pEnt->index != r_currententity->curstate.aiment) continue;
                        r_currententity = cl_transObjects[j].pEnt;
                        if (r_currententity->player) g_pStudioAPI->StudioDrawPlayer(0, PlayerState(r_currententity->index));
                        else g_pStudioAPI->StudioDrawModel(0);
                        r_currententity = cl_transObjects[i].pEnt;
                        g_pStudioAPI->StudioDrawModel(STUDIO_RENDER_AND_EVENTS);
                        break;
                    }
                    break;
                }
                g_pStudioAPI->StudioDrawModel(STUDIO_RENDER_AND_EVENTS);
                break;
            }
        }
    }
    GL_DisableMultitexture();
    qglEnable(GL_ALPHA_TEST);
    GL_TexEnvMode(GL_MODULATE);
    if (r_fogOn) qglDisable(GL_FOG);
    if (!r_onlyClientDraws) {
        g_fClientSide = 1;
        if (cl_funcs_pDrawTransparentTriangles) cl_funcs_pDrawTransparentTriangles();
        tri.RenderMode(RM_NORMAL);
        g_fClientSide = 0;
    }
    if (r_fogOn) qglEnable(GL_FOG);
    cl_numTransObjs = 0;
    r_blend = 1.0f;
}
