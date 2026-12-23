/* r_dplayer_w52.c - the engine's R_StudioDrawPlayer (agent w52) */
#define W48_DEFINES_R_StudioDrawPlayerEngine
#include "r_w52.h"

/* 08F830: R_StudioDrawPlayerEngine (GoldSrc R_StudioDrawPlayer): a player with his own model (models/player/<model>/
 * <model>.mdl, unless single player without developer), gait and aim blending, bones, events, lighting, the model and
 * then the weapon model merged onto its bones (the weapon's attachments become the entity's) */
int R_StudioDrawPlayerEngine(int flags, entity_state_t *pplayer)
{
    w48_player_info_t *pi;
    w52_player_model_t *st;
    cl_entity_t *ent, saveent;
    studiohdr_full_t *phdr;
    model_t *pweaponmodel;
    struct { alight_t l; vec3_t dir; } lt;     /* the light direction right after the lighting, as the original */
    vec3_t angles;
    const char *s;
    char *d;
    int n, maxclients;

    r_playerindex = pplayer->number - 1;
    if (r_playerindex < 0 || r_playerindex >= cl_maxclients)
        return 0;
    if (developer.value == 0.0f) {
        maxclients = cl_maxclients;             /* Host_IsSinglePlayerGame inlined */
        if (sv_active)
            maxclients = svs_maxclients;
        if (maxclients == 1)
            goto nomodel;
    }
    pi = W52_PLAYERINFO(r_playerindex);
    if (!pi->model[0])
        goto nomodel;
    st = &DM_PlayerState[r_playerindex];
    if (Q_strcmp(st->name, pi->model)) {
        s = pi->model;                          /* Q_strncpy(st->name, pi->model, 259) */
        d = st->name;
        n = 259;
        if (*s) {
            do {
                if (n-- == 0)
                    break;
                *d++ = *s++;
            } while (*s);
            if (n > 0)
                *d = 0;
        } else
            *d = 0;
        st->name[259] = 0;
        Q_snprintf(st->modelname, sizeof(st->modelname), "models/player/%s/%s.mdl", pi->model, pi->model);
        DM_PlayerState[r_playerindex].model = Mod_LoadModel(Mod_FindName(DM_PlayerState[r_playerindex].modelname, 1), 0, 1);
        if (!DM_PlayerState[r_playerindex].model)
            DM_PlayerState[r_playerindex].model = r_currententity->model;
    }
    goto havemodel;
nomodel:
    st = &DM_PlayerState[r_playerindex];
    st->name[0] = 0;
    if (st->model != r_currententity->model)
        st->model = r_currententity->model;
havemodel:
    r_model = DM_PlayerState[r_playerindex].model;
    if (!r_model)
        return 0;
    pstudiohdr = Mod_Extradata(r_model);
    if (pplayer->gaitsequence) {
        ent = r_currententity;
        angles[0] = ent->angles[0];
        angles[1] = ent->angles[1];
        angles[2] = ent->angles[2];
        pi = W52_PLAYERINFO(r_playerindex);
        r_playerinfo = pi;
        R_StudioProcessGait(pplayer);
        pi->gaitsequence = pplayer->gaitsequence;
        r_playerinfo = 0;
        R_StudioSetUpTransform();
        ent->angles[0] = angles[0];
        ent->angles[1] = angles[1];
        ent->angles[2] = angles[2];
    } else {
        ent = r_currententity;
        ent->curstate.controller[0] = 127;
        ent->curstate.controller[1] = 127;
        ent->curstate.controller[2] = 127;
        ent->curstate.controller[3] = 127;
        ent->latched.prevcontroller[0] = 127;
        ent->latched.prevcontroller[1] = 127;
        ent->latched.prevcontroller[2] = 127;
        ent->latched.prevcontroller[3] = 127;
        W52_PLAYERINFO(r_playerindex)->gaitsequence = 0;
        R_StudioSetUpTransform();
    }
    if (flags & STUDIO_RENDER) {
        if (!R_StudioCheckBBox())
            return 0;
        r_amodels_drawn++;
        r_smodels_total++;
        if (!pstudiohdr->numbodyparts)
            return 1;
    }
    r_playerinfo = W52_PLAYERINFO(r_playerindex);
    R_StudioSetupBonesClient();
    R_StudioSaveBones();
    r_playerinfo->renderframe = r_framecount;
    r_playerinfo = 0;
    if ((flags & STUDIO_EVENTS)
        && (!(flags & STUDIO_RENDER) || !pplayer->weaponmodel || !R_StudioWeaponHasAttachments(pplayer))) {
        R_StudioCalcAttachments();
        R_StudioClientEvents();
        ent = r_currententity;
        if (ent->index > 0)
            Q_memcpy(cl_entities[ent->index].attachment, ent->attachment, sizeof(ent->attachment));
    }
    ent = r_currententity;
    if (!(flags & STUDIO_RENDER))
        return 1;
    if (cv_cl_himodels.value != 0.0f && DM_PlayerState[r_playerindex].model != ent->model)
        ent->curstate.body = 255;
    if ((developer.value != 0.0f || !Host_IsSinglePlayerGame()) && DM_PlayerState[r_playerindex].name[0]
        && DM_PlayerState[r_playerindex].model == ent->model)
        ent->curstate.body = 1;
    lt.l.plightvec = lt.dir;
    R_StudioDynamicLightEngine(ent, &lt.l);
    R_StudioEntityLight(&lt.l);
    R_StudioSetupLighting(&lt.l);
    pi = W52_PLAYERINFO(r_playerindex);
    r_playerinfo = pi;
    r_topcolor = pi->topcolor;
    if (r_topcolor < 0)
        r_topcolor = 0;
    else if (r_topcolor > 360)
        r_topcolor = 360;
    r_bottomcolor = pi->bottomcolor;
    if (r_bottomcolor < 0)
        r_bottomcolor = 0;
    else if (r_bottomcolor > 360)
        r_bottomcolor = 360;
    R_StudioRenderModel();
    r_playerinfo = 0;
    if (pplayer->weaponmodel) {
        phdr = pstudiohdr;
        saveent = *r_currententity;
        pweaponmodel = CL_GetModelByIndex(pplayer->weaponmodel);
        pstudiohdr = Mod_Extradata(pweaponmodel);
        R_StudioMergeBones(pweaponmodel);
        R_StudioSetupLighting(&lt.l);
        R_StudioRenderModel();
        R_StudioCalcAttachments();
        ent = r_currententity;
        if (ent->index > 0)
            Q_memcpy(saveent.attachment, ent->attachment, pstudiohdr->numattachments * sizeof(vec3_t));
        *ent = saveent;
        pstudiohdr = phdr;
        if (flags & STUDIO_EVENTS)
            R_StudioClientEvents();
    }
    return 1;
}
