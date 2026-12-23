/* r_bent_w43.c - the beam entities (custom beams) of a frame, agent w43 */
#define W43_DEFINES_R_DrawCustomBeams
#include "r_w43.h"

/* 0871D0: R_DrawCustomBeams: the beam entities of this frame (env_beam / env_laser: FL_CUSTOMENTITY) as temporary
 * beams: origin to angles (rendermode & 15 == 1: an entity at the end (skin); 2: entities at both ends (sequence,
 * skin)), width = scale, noise = body / 100, brightness = the render fx blend, speed = animtime; the beam flags
 * from rendermode's high nibble.  The other types keep whatever type / flags the stack held. */
void R_DrawCustomBeams(float frametime)
{
    BEAM beam;
    cl_entity_t *ent;
    int i, type, blend;

    for (i = 0; i < cl_numbeamentities; i++) {
        ent = (cl_entity_t *)cl_beamentities[i];
        type = ent->curstate.rendermode & 0xF;
        blend = CL_FxBlend((byte *)ent);
        R_BeamSetup(&beam, ent->curstate.movetype /* (the beam's sprite index) */, ent->curstate.angles, ent->origin, 0,
                    ent->curstate.scale, ent->curstate.body * 0.01, blend * (1.0 / 255), ent->curstate.animtime);
        beam.frameRate = 0;
        beam.frame = Q_ftol(ent->curstate.frame);
        beam.r = ent->curstate.rendercolor[0] * (1.0 / 255);
        beam.g = ent->curstate.rendercolor[1] * (1.0 / 255);
        beam.b = ent->curstate.rendercolor[2] * (1.0 / 255);
        if (type == 1) {
            beam.endEntity = ent->curstate.skin;
            beam.type = 0;
            beam.flags = FBEAM_ENDENTITY;
            beam.startEntity = 0;
        } else if (type == 2) {
            beam.startEntity = ent->curstate.sequence;
            beam.endEntity = ent->curstate.skin;
            beam.type = 0;
            beam.flags = FBEAM_STARTENTITY | FBEAM_ENDENTITY;
        }
        if (ent->curstate.rendermode & 0x10)
            beam.flags |= FBEAM_SINENOISE;
        if (ent->curstate.rendermode & 0x20)
            beam.flags |= FBEAM_SOLID;
        if (ent->curstate.rendermode & 0x40)
            beam.flags |= FBEAM_SHADEIN;
        if (ent->curstate.rendermode & 0x80)
            beam.flags |= FBEAM_SHADEOUT;
        beam.pFollowModel = 0;
        R_DrawBeam(&beam, frametime);
    }
}
