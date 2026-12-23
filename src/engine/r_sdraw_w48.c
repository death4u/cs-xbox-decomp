/* r_sdraw_w48.c - the engine's studio model entry point R_StudioDrawModelEngine (r_studio_interface StudioDrawModel), agent w48 */
#include "r_w48.h"

/* 08F0A0: R_StudioDrawModelEngine (GoldSrc R_StudioDrawModel, r_studio_interface StudioDrawModel; that name is the
 * client DLL's, 193BE0): STUDIO_RENDER culls, sets up the bones
 * (merged onto the followed model's for MOVETYPE_FOLLOW), lights and draws; STUDIO_EVENTS computes the attachments
 * and runs the client events.  A kRenderFxDeadPlayer corpse is drawn as the player renderamt with that player's last
 * state, without interpolation. */
int R_StudioDrawModelEngine(int flags)
{
    cl_entity_t *ent = r_currententity;
    entity_state_t deadplayer;
    alight_t lighting;
    vec3_t dir;
    int save_interp, result;

    if (ent->curstate.renderfx == kRenderFxDeadPlayer) {
        if (!ent->curstate.renderamt || ent->curstate.renderamt > cl_maxclients)
            return 0;
        deadplayer = *(entity_state_t *)(cl_frames + (cl_parsecount % cl_update_backup) * CL_FRAME_SIZE + CL_FRAME_PLAYERSTATE
                                         + (ent->curstate.renderamt - 1) * sizeof(entity_state_t));
        deadplayer.number = ent->curstate.renderamt;
        deadplayer.weaponmodel = 0;
        deadplayer.gaitsequence = 0;
        deadplayer.movetype = 0;
        deadplayer.angles[0] = ent->curstate.angles[0];
        deadplayer.angles[1] = ent->curstate.angles[1];
        deadplayer.angles[2] = ent->curstate.angles[2];
        deadplayer.origin[0] = ent->curstate.origin[0];
        deadplayer.origin[1] = ent->curstate.origin[1];
        deadplayer.origin[2] = ent->curstate.origin[2];
        save_interp = r_dointerp;
        r_dointerp = 0;
        result = R_StudioDrawPlayerEngine(flags, &deadplayer);
        r_dointerp = save_interp;
        return result;
    }
    r_model = ent->model;
    pstudiohdr = Mod_Extradata(r_model);
    R_StudioSetUpTransform();
    if (flags & STUDIO_RENDER) {
        if (!R_StudioCheckBBox())
            return 0;
        r_amodels_drawn++;
        r_smodels_total++;
        if (!pstudiohdr->numbodyparts)
            return 1;
    }
    if (r_currententity->curstate.movetype == MOVETYPE_FOLLOW)
        R_StudioMergeBones(r_model);
    else
        R_StudioSetupBonesClient();
    R_StudioSaveBones();
    ent = r_currententity;
    if (flags & STUDIO_EVENTS) {
        R_StudioCalcAttachments();
        R_StudioClientEvents();
        ent = r_currententity;
        if (ent->index > 0)
            Q_memcpy(cl_entities[ent->index].attachment, ent->attachment, sizeof(ent->attachment));
    }
    if (flags & STUDIO_RENDER) {
        lighting.plightvec = dir;
        R_StudioDynamicLightEngine(ent, &lighting);
        R_StudioEntityLight(&lighting);
        R_StudioSetupLighting(&lighting);
        r_topcolor = ent->curstate.colormap & 0xFF;
        r_bottomcolor = (unsigned short)ent->curstate.colormap >> 8;
        R_StudioRenderModel();
    }
    return 1;
}
