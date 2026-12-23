/* cl_ents_w33.c - client entities: players, physents (cl_ents.c 0x024B10, 0x0254B0-0x0264E0), agent w33 */
#include <stddef.h>
#include <stdint.h>
#include "cl_w33.h"

/* 024B10: CL_PlayerFlashlight - the local player's flashlight (EF_BRIGHTLIGHT: a light around him; EF_DIMLIGHT: a
 * spot where his view hits, traced through pmove, sized by the distance), and the view model's muzzle flash.
 * CL_LinkPlayers ends with it (Ghidra counts it into 0254B0). */
void CL_PlayerFlashlight(void)
{
    byte *ent = cl_entities + (cl_playernum + 1) * CL_ENTITY_SIZE;
    dlight_t *dl;
    float end[3], dir[3];
    w33_pmtrace_t trace;
    byte *pe;
    xreal z, len;
    float f;
    int idx;

    if ((ent[ENT_CURSTATE + ES_EFFECTS_W33] & (EF_BRIGHTLIGHT | EF_DIMLIGHT)) && cl_worldmodel) {
        dl = cl_flashlight;
        if (!dl || dl->key != 1)
            dl = (dlight_t *)efx_CL_AllocDlight(1);
        if (ent[ENT_CURSTATE + ES_EFFECTS_W33] & EF_BRIGHTLIGHT) {
            dl->color[2] = dl->color[1] = dl->color[0] = 250;
            dl->radius = 400.0f;
            dl->origin[0] = EV(ent, ENT_ORIGIN)[0];
            dl->origin[1] = EV(ent, ENT_ORIGIN)[1];
            dl->origin[2] = (float)((xreal)EV(ent, ENT_ORIGIN)[2] + 16.0f);
        } else {
            dl->origin[0] = EV(ent, ENT_ORIGIN)[0];
            dl->origin[1] = EV(ent, ENT_ORIGIN)[1];
            dl->origin[2] = EV(ent, ENT_ORIGIN)[2];
            dl->origin[0] = (float)((xreal)cl_viewheight[0] + dl->origin[0]);
            dl->origin[1] = (float)((xreal)cl_viewheight[1] + dl->origin[1]);
            z = (xreal)cl_viewheight[2] + dl->origin[2];
            dl->origin[2] = (float)z;
            end[0] = (float)((xreal)vpn[0] * 1000.0f + dl->origin[0]);
            end[1] = (float)((xreal)vpn[1] * 1000.0f + dl->origin[1]);
            EF(pmove, PM_USEHULL, int) = 2;
            end[2] = (float)((xreal)vpn[2] * 1000.0f + z);
            trace = PM_PlayerTrace(dl->origin, end, PM_STUDIO_BOX_W33, -1);
            if (trace.ent > 0) {
                pe = (byte *)pmove + PM_PHYSENTS + trace.ent * PHYSENT_SIZE;
                if (EF(pe, PE_STUDIOMODEL, void *)) {
                    trace.endpos[0] = EV(pe, PE_ORIGIN)[0];
                    trace.endpos[1] = EV(pe, PE_ORIGIN)[1];
                    trace.endpos[2] = EV(pe, PE_ORIGIN)[2];
                }
            }
            dir[0] = (float)((xreal)trace.endpos[0] - dl->origin[0]);
            dl->origin[0] = trace.endpos[0];
            dir[1] = (float)((xreal)trace.endpos[1] - dl->origin[1]);
            dl->origin[1] = trace.endpos[1];
            dir[2] = (float)((xreal)trace.endpos[2] - dl->origin[2]);
            dl->origin[2] = trace.endpos[2];
            f = (float)(1.0f - (xreal)trace.fraction);
            len = VectorNormalize(dir);
            dl->radius = (float)(w33_tan((double)0.6f) * len);
            dl->color[2] = dl->color[1] = dl->color[0] = (byte)Q_ftol((xreal)f * f * 255.0f);
        }
        cl_flashlight = dl;
        dl->die = (float)(cl_time + 0.2);
        idx = (int)(dl - CL_DLIGHTS);
        if (idx >= 0 && idx < 32)
            g_dlightChanged |= 1u << idx;
    } else {
        if (cl_flashlight && cl_flashlight->key == 1)
            cl_flashlight->die = (float)cl_time;
        cl_flashlight = NULL;
    }
    if ((cl_entities + cl_viewentity * CL_ENTITY_SIZE)[ENT_CURSTATE + ES_EFFECTS_W33] & EF_MUZZLEFLASH)
        cl_viewent_effects |= EF_MUZZLEFLASH;
}

/* 0254B0: CL_LinkPlayers - the players of the current packet: their state, origin (the local player's from the
 * prediction), the lights of their effects, then the visible entity list; then the flashlight */
void CL_LinkPlayers(void)
{
    byte *state = FRAME(cl_parsecountmod) + FRAME_PLAYERSTATE;
    byte *ent;
    dlight_t *dl;
    int i;
    /* the source passes key 4 to CL_AllocDlight; the Xbox build passes a stale register (the address of the first
     * player state's modelindex) until the first CL_AddVisibleEntity call */
    int key = (int)(intptr_t)(state + ES_MODELINDEX);

    for (i = 0; i < MAX_CLIENTS_W33; i++, state += ES_SIZE) {
        if (EF(state, ES_MESSAGENUM, int) != cl_parsecount)
            continue;
        if (!cl_funcs_CL_IsThirdPerson || !cl_funcs_CL_IsThirdPerson()) {
            if (i == cl_viewentity - 1 && chase_active.value == 0.0f)
                continue;   /* our own body, seen from inside */
        }
        if (!EF(state, ES_MODELINDEX, int) || EF(state, ES_EFFECTS_W33, signed char) < 0)
            continue;   /* EF_NODRAW */
        if (cl_numvisedicts >= MAX_VISEDICTS)
            break;
        ent = cl_entities + (i + 1) * CL_ENTITY_SIZE;
        if (EF(ent, ENT_INDEX, int) != i + 1)
            EF(ent, ENT_INDEX, int) = i + 1;
        if (i == cl_playernum) {
            EV(ent, ENT_ORIGIN)[0] = EV(state, ES_ORIGIN)[0];
            EV(ent, ENT_ORIGIN)[1] = EV(state, ES_ORIGIN)[1];
            EV(ent, ENT_ORIGIN)[2] = EV(state, ES_ORIGIN)[2];
            memcpy(ent + ENT_CURSTATE + ES_ORIGIN, state + ES_ORIGIN, 12);
            memcpy(ent + ENT_PREVSTATE + ES_ORIGIN, state + ES_ORIGIN, 12);
            memcpy(ent + ENT_ANGLES, ent + ENT_CURSTATE + ES_ANGLES, 12);
        }
        if (ent[ENT_CURSTATE + ES_EFFECTS_W33] & EF_NOINTERP) {
            float t = (float)cl_mtime0;
            EF(ent, ENT_CURSTATE + ES_ANIMTIME, float) = t;
            EF(ent, ENT_LATCHED_PREVANIMTIME, float) = t;
            EF(ent, ENT_LATCHED_PREVFRAME, int) = ent[ENT_CURSTATE + ES_FRAME];
            memcpy(ent + ENT_PREVORIGIN, ent + ENT_CURSTATE + ES_ORIGIN, 12);
            memcpy(ent + ENT_PREVANGLES, ent + ENT_CURSTATE + ES_ANGLES, 12);
        }
        if (CL_EntityTeleported(ent)) {
            memcpy(ent + ENT_PREVORIGIN, ent + ENT_CURSTATE + ES_ORIGIN, 12);
            memcpy(ent + ENT_PREVANGLES, ent + ENT_CURSTATE + ES_ANGLES, 12);
            CL_ResetPositions(ent);
        }
        if (i == cl_playernum) {
            EV(ent, ENT_ORIGIN)[0] = cl_simorg[0];
            EV(ent, ENT_ORIGIN)[1] = cl_simorg[1];
            EV(ent, ENT_ORIGIN)[2] = cl_simorg[2];
        } else {
            memcpy(ent + ENT_ORIGIN, ent + ENT_CURSTATE + ES_ORIGIN, 12);
            memcpy(ent + ENT_ANGLES, ent + ENT_CURSTATE + ES_ANGLES, 12);
            CL_ComputePlayerOrigin(ent);
        }
        if (i != cl_viewentity - 1) {
            if (ent[ENT_CURSTATE + ES_EFFECTS_W33] & EF_BRIGHTLIGHT) {
                dl = (dlight_t *)efx_CL_AllocDlight(key);
                dl->origin[0] = EV(ent, ENT_ORIGIN)[0];
                dl->origin[1] = EV(ent, ENT_ORIGIN)[1];
                dl->origin[2] = (float)((xreal)EV(ent, ENT_ORIGIN)[2] + 16.0f);
                dl->color[2] = dl->color[1] = dl->color[0] = 250;
                dl->radius = RandomFloat(400.0f, 431.0f);
                dl->die = (float)(cl_time + 0.001);
            }
            if (ent[ENT_CURSTATE + ES_EFFECTS_W33] & EF_DIMLIGHT) {
                dl = (dlight_t *)efx_CL_AllocDlight(key);
                memcpy(dl->origin, ent + ENT_ORIGIN, 12);
                dl->color[2] = dl->color[1] = dl->color[0] = 100;
                dl->radius = RandomFloat(200.0f, 231.0f);
                dl->die = (float)(cl_time + 0.001);
            }
        }
        for (int k = 0; k < 4; k++)
            memcpy(EV(ent, ENT_ATTACHMENT0) + 3 * k, ent + ENT_ORIGIN, 12);
        key = 4;
        CL_AddVisibleEntity(ET_PLAYER, ent);
    }
    CL_PlayerFlashlight();
}
