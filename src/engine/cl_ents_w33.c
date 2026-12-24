/* cl_ents_w33.c - client entities: players, physents (cl_ents.c 0x024B10, 0x0254B0-0x0264E0), agent w33 */
#include <stddef.h>
#include <stdint.h>
#include "cl_w33.h"
#include "plat_svt.h"

/* 024B10: CL_PlayerFlashlight - the local player's flashlight (EF_BRIGHTLIGHT: a light around him; EF_DIMLIGHT: a
 * spot where his view hits, traced through pmove, sized by the distance), and the view model's muzzle flash.
 * CL_LinkPlayers ends with it (Ghidra counts it into 0254B0). */
void CL_PlayerFlashlight(void)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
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

/* Q_strncpy(dst, src, 32) as the Xbox build inlines it (no terminator when src fills the buffer) */
static void w33_copyname(char *d, const char *s)
{
    int count = 32;

    while (*s) {
        if (count-- == 0)
            break;
        *d++ = *s++;
    }
    if (count > 0)
        *d = 0;
}

/* 0258C0: CL_AddStateToPhysEnt (esi = pe) - a physent for pmove from an entity state: bounds, solidity, the model to
 * clip against (a brush model, or for SOLID_BBOX the studio model if it traces hitboxes) and the user fields */
void CL_AddStateToPhysEnt(const byte *state, byte *pe)
{
    byte *mod;
    int num = EF(state, ES_NUMBER, short);

    EF(pe, PE_INFO, int) = num;
    if (num >= 1 && num <= cl_maxclients)
        EF(pe, PE_PLAYER, int) = num;
    memcpy(pe + PE_ORIGIN, state + ES_ORIGIN, 12);
    memcpy(pe + PE_ANGLES, state + ES_ANGLES, 12);
    memcpy(pe + PE_MINS, state + ES_MINS, 12);
    memcpy(pe + PE_MAXS, state + ES_MAXS, 12);
    EF(pe, PE_FRAME, int) = EF(state, ES_FRAME_W33, int);
    EF(pe, PE_SEQUENCE, int) = state[ES_SEQUENCE];
    EF(pe, PE_RENDERMODE, int) = EF(state, ES_RENDERMODE, int);
    EF(pe, PE_SKIN, int) = EF(state, ES_SKIN, short);
    EF(pe, PE_SOLID, int) = state[ES_SOLID];
    memcpy(pe + PE_CONTROLLER, state + ES_CONTROLLER, 4);
    memcpy(pe + PE_BLENDING, state + ES_BLENDING, 2);
    EF(pe, PE_MOVETYPE, int) = state[ES_MOVETYPE];
    EF(pe, PE_TAKEDAMAGE, int) = 0;
    EF(pe, PE_BLOODDECAL, int) = 0;
    if (EF(pe, PE_SOLID, int) == SOLID_BSP_W33) {
        mod = (byte *)CL_GetModelByIndex(EF(state, ES_MODELINDEX, int));
        EF(pe, PE_MODEL, byte *) = mod;
        EF(pe, PE_STUDIOMODEL, byte *) = NULL;
        w33_copyname((char *)pe + PE_NAME, (const char *)mod);
        pe[PE_NAME + 31] = 0;
    } else if (EF(pe, PE_SOLID, int) == SOLID_BBOX_W33) {
        EF(pe, PE_MODEL, byte *) = NULL;
        EF(pe, PE_STUDIOMODEL, byte *) = NULL;
        mod = (byte *)CL_GetModelByIndex(EF(state, ES_MODELINDEX, int));
        w33_copyname((char *)pe + PE_NAME, (const char *)mod);
        pe[PE_NAME + 31] = 0;
        if (EF(mod, MOD_FLAGS, int) & MOD_STUDIO_TRACE_HITBOX)
            EF(pe, PE_STUDIOMODEL, byte *) = mod;
    } else {
        mod = (byte *)CL_GetModelByIndex(EF(state, ES_MODELINDEX, int));
        if (EF(mod, MOD_TYPE, int) == MOD_STUDIO_W33) {
            EF(pe, PE_MODEL, byte *) = NULL;
            mod = (byte *)CL_GetModelByIndex(EF(state, ES_MODELINDEX, int));
            EF(pe, PE_STUDIOMODEL, byte *) = mod;
        } else {
            mod = (byte *)CL_GetModelByIndex(EF(state, ES_MODELINDEX, int));
            EF(pe, PE_MODEL, byte *) = mod;
            EF(pe, PE_STUDIOMODEL, byte *) = NULL;
        }
        w33_copyname((char *)pe + PE_NAME, (const char *)mod);
        pe[PE_NAME + 31] = 0;
    }
    memcpy(pe + PE_IUSER1, state + ES_IUSER1, 0x44);
    memcpy(pe + PE_BLENDING, state + ES_BLENDING, 2);
    memcpy(pe + PE_CONTROLLER, state + ES_CONTROLLER, 4);
    EF(pe, PE_RENDERMODE, int) = EF(state, ES_RENDERMODE, int);
    EF(pe, PE_SEQUENCE, int) = state[ES_SEQUENCE];
    EF(pe, PE_TEAM, int) = state[ES_TEAM];
    EF(pe, PE_CLASSNUMBER, int) = state[ES_PLAYERCLASS];
}

/* 025BF0: CL_SetSolidEntities - points pmove at the client's playermove_t and fills its lists from the current packet:
 * the world, every entity with clipping hulls or a studio model (moveents), the solid ones (physents) and ladders
 * (visents); not players, not the local player's own entities */
void CL_SetSolidEntities(void)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    byte *pm = g_clmove, *pe0 = g_clmove + PM_PHYSENTS, *state, *mod, *pe;
    packet_entities_t *pack;
    int i;
    xreal dx, dy, dz;

    memset(pe0, 0, PHYSENT_SIZE);
    memset(pm + PM_MOVEENTS, 0, PHYSENT_SIZE);
    pmove = pm;
    EF(pe0, PE_MODEL, model_t *) = cl_worldmodel;
    if (cl_worldmodel) {
        w33_copyname((char *)pe0 + PE_NAME, (const char *)cl_worldmodel);
        pe0[PE_NAME + 31] = 0;
    }
    memcpy(pe0 + PE_ORIGIN, vec3_origin, 12);
    EF(pe0, PE_TAKEDAMAGE, int) = 1;
    EF(pm, PM_NUMPHYSENT, int) = 1;
    EF(pm, PM_NUMMOVEENT, int) = 1;
    EF(pe0, PE_INFO, int) = 0;
    EF(pe0, PE_SOLID, int) = SOLID_BSP_W33;
    EF(pe0, PE_MOVETYPE, int) = 0;
    EF(pe0, PE_BLOODDECAL, int) = 0;
    memcpy(pm + PM_MOVEENTS, pe0, PHYSENT_SIZE);
    EF(pm, PM_NUMVISENT, int) = 0;

    pack = (packet_entities_t *)(FRAME(cl_parsecountmod) + FRAME_PACKET_ENTITIES);
    for (i = 0; i < pack->num_entities; i++) {
        state = pack->entities + i * ES_SIZE;
        if (EF(state, ES_NUMBER, short) >= 1 && EF(state, ES_NUMBER, short) <= cl_maxclients)
            continue;   /* players: CL_SetSolidPlayers */
        if (!EF(state, ES_MODELINDEX, int))
            continue;
        mod = (byte *)CL_GetModelByIndex(EF(state, ES_MODELINDEX, int));
        if (!mod)
            continue;
        if (state[ES_OWNER] && state[ES_OWNER] - 1 == cl_playernum)
            continue;   /* our own entities do not block us */
        if (EF(mod, MOD_HULL1_CLIPNODES, int) || EF(mod, MOD_TYPE, int) == MOD_STUDIO_W33) {
            pe = (byte *)pmove + PM_MOVEENTS + EF((byte *)pmove, PM_NUMMOVEENT, int)++ * PHYSENT_SIZE;
            CL_AddStateToPhysEnt(state, pe);
        }
        if (state[ES_SOLID] == SOLID_TRIGGER_W33)
            continue;
        if (state[ES_SOLID] == 0 && EF(state, ES_SKIN, short) >= -1)
            continue;   /* SOLID_NOT and not a liquid or ladder */
        if (EV(state, ES_MINS)[2] == 0.0 && EV(state, ES_MAXS)[2] == 1.0)   /* a point entity */
            continue;
        dx = (xreal)EV(state, ES_MAXS)[0] - EV(state, ES_MINS)[0];
        dy = (xreal)EV(state, ES_MAXS)[1] - EV(state, ES_MINS)[1];
        dz = (xreal)EV(state, ES_MAXS)[2] - EV(state, ES_MINS)[2];
        if (w33_sqrt(dx * dx + dy * dy + dz * dz) == 0.0)
            continue;
        if (!EF(mod, MOD_HULL1_CLIPNODES, int) && EF(mod, MOD_TYPE, int) != MOD_STUDIO_W33)
            continue;
        if (state[ES_SOLID] == 0 && EF(state, ES_SKIN, short) == CONTENTS_LADDER_W33) {
            if (EF((byte *)pmove, PM_NUMVISENT, int) >= MAX_MOVEENTS_W33)
                continue;
            pe = (byte *)pmove + PM_VISENTS + EF((byte *)pmove, PM_NUMVISENT, int)++ * PHYSENT_SIZE;
        } else {
            if (EF((byte *)pmove, PM_NUMPHYSENT, int) >= MAX_PHYSENTS_W33)
                continue;
            pe = (byte *)pmove + PM_PHYSENTS + EF((byte *)pmove, PM_NUMPHYSENT, int)++ * PHYSENT_SIZE;
        }
        CL_AddStateToPhysEnt(state, pe);
    }
}

/* 025EC0: CL_SetUpPlayerPrediction - the other players' positions for the prediction: the local player's from the
 * packet, the others' interpolated (CL_ComputePlayerOrigin); EF_NODRAW players only if bIncludeLocalClient or not us */
void CL_SetUpPlayerPrediction(int bIncludeLocalClient)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    byte *state = FRAME(cl_parsecountmod) + FRAME_PLAYERSTATE, *ent, *ps;
    predicted_player_t *pp = predicted_players;
    int j;

    pmove = g_clmove;
    for (j = 0; j < MAX_CLIENTS_W33; j++, pp++, state += ES_SIZE) {
        pp->active = 0;
        if (EF(state, ES_MESSAGENUM, int) != cl_parsecount)
            continue;
        if (!EF(state, ES_MODELINDEX, int))
            continue;
        if (EF(state, ES_EFFECTS_W33, signed char) < 0 && !bIncludeLocalClient && j == cl_playernum)
            continue;   /* EF_NODRAW */
        pp->movetype = state[ES_MOVETYPE];
        pp->active = 1;
        pp->solid = state[ES_SOLID];
        pp->usehull = EF(state, ES_USEHULL, int);
        if (j == cl_playernum) {
            ps = FRAME(cl_parsecountmod) + FRAME_PLAYERSTATE + cl_playernum * ES_SIZE;
            memcpy(pp->origin, ps + ES_ORIGIN, 12);
            memcpy(pp->angles, ps + ES_ANGLES, 12);
        } else {
            ent = cl_entities + (j + 1) * CL_ENTITY_SIZE;
            CL_ComputePlayerOrigin(ent);
            memcpy(pp->origin, ent + ENT_ORIGIN, 12);
            memcpy(pp->angles, ent + ENT_ANGLES, 12);
        }
    }
}

/* 026000: CL_SetSolidPlayers - the predicted players as solid physents (all but `playernum`; -1: all, the local player
 * even when inactive), when cl_solid_players is set */
void CL_SetSolidPlayers(int playernum)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    predicted_player_t *pp = predicted_players;
    byte *pe, *state;
    int j;

    if (cv_cl_solid_players.value == 0.0f)
        return;
    pe = (byte *)pmove + PM_PHYSENTS + EF((byte *)pmove, PM_NUMPHYSENT, int) * PHYSENT_SIZE;
    state = FRAME(cl_parsecountmod) + FRAME_PLAYERSTATE;
    for (j = 0; j < MAX_CLIENTS_W33; j++, pp++, state += ES_SIZE) {
        if (!(playernum == -1 && j == cl_playernum) && !pp->active)
            continue;
        if (j == playernum && playernum != -1)
            continue;   /* not against himself */
        if (!pp->solid)
            continue;
        memset(pe, 0, PHYSENT_SIZE);
        EF(pe, PE_MODEL, void *) = NULL;
        EF(pe, PE_PLAYER, int) = 1;
        memcpy(pe + PE_ORIGIN, pp->origin, 12);
        memcpy(pe + PE_MINS, player_mins[pp->usehull], 12);
        memcpy(pe + PE_MAXS, player_maxs[pp->usehull], 12);
        Q_snprintf((char *)pe + PE_NAME, 32, "player %i", j);
        EF(pe, PE_SOLID, int) = pp->solid;
        EF(pe, PE_SKIN, int) = 0;
        EF(pe, PE_INFO, int) = j + 1;
        EF(pe, PE_MOVETYPE, int) = pp->movetype;
        EF(pe, PE_BLOODDECAL, int) = 0;
        EF(pe, PE_TAKEDAMAGE, int) = 1;
        memcpy(pe + PE_ANGLES, pp->angles, 12);
        memcpy(pe + PE_IUSER1, state + ES_IUSER1, 0x44);
        memcpy(pe + PE_BLENDING, state + ES_BLENDING, 2);
        memcpy(pe + PE_CONTROLLER, state + ES_CONTROLLER, 4);
        EF(pe, PE_FRAME, int) = EF(state, ES_FRAME_W33, int);
        EF(pe, PE_RENDERMODE, int) = EF(state, ES_RENDERMODE, int);
        EF(pe, PE_SEQUENCE, int) = state[ES_SEQUENCE];
        EF(pe, PE_TEAM, int) = state[ES_TEAM];
        EF(pe, PE_CLASSNUMBER, int) = state[ES_PLAYERCLASS];
        EF((byte *)pmove, PM_NUMPHYSENT, int)++;
        pe += PHYSENT_SIZE;
    }
}

/* 026290: CL_MoveAiments - entities following another (MOVETYPE_FOLLOW) take its origin */
void CL_MoveAiments(void)
{
    byte *ent;
    int i, aim;

    for (i = 0; i < cl_numvisedicts; i++) {
        ent = g_worldEntities[i];
        aim = EF(ent, ENT_CURSTATE + ES_AIMENT, short);
        if (aim && ent[ENT_CURSTATE + ES_MOVETYPE] == MOVETYPE_FOLLOW_W33)
            memcpy(ent + ENT_ORIGIN, cl_entities + aim * CL_ENTITY_SIZE + ENT_ORIGIN, 12);
    }
}

#ifdef DECOMP_TEST   /* CL_EmitEntities' test stubs the originals of these */
#define CL_LinkPlayers w33o_CL_LinkPlayers
#define CL_MoveAiments w33o_CL_MoveAiments
#define CL_TempEntUpdate w33o_CL_TempEntUpdate
void CL_LinkPlayers(void);
void CL_MoveAiments(void);
void CL_TempEntUpdate(void);
#endif

/* 0264E0: CL_EmitEntities - once a frame while connected: the visible entity list (players, packet entities, the
 * client dll's and the temp entities), the spectator's PVS, then the due events */
void CL_EmitEntities(void)
{
    struct mleaf_s *leaf;
    byte *pvs;

    cl_numvisedicts = 0;
    cl_numbeamentities = 0;
    if (cls_state != ca_active || !cl_validsequence)
        return;
    if (EF(FRAME(cl_parsecountmod), FRAME_INVALID, int))
        return;
    g_fClientSide = 1;
    EF(cl_commands + (cl_update_backup + cls_outgoing_sequence - 1) % cl_update_backup * CMD_SIZE, CMD_FRAME_LERP, float)
        = (float)CL_LerpPoint();
    if (cls_spectator) {
        leaf = Mod_PointInLeaf(cl_simorg, cl_worldmodel);
        pvs = Mod_LeafPVS(leaf, cl_worldmodel);
        PVSMark(cl_worldmodel, pvs);
    }
    CL_LinkPlayers();
    CL_LinkPacketEntities();
    CL_MoveAiments();
    if (cl_funcs_pCreateEntities)
        cl_funcs_pCreateEntities();
    CL_TempEntUpdate();
    if (cls_spectator) {
        r_oldviewleaf = NULL;
        R_MarkLeaves();
    }
    CL_FireEvents();
    g_fClientSide = 0;
}
