/* cl_ents_w11.c - client entities: delta headers, packet entities (0x023400-0x026740), agent w11 */
#include "cl_w11.h"
GLOBAL(sizebuf_t, net_message);           /* 6BA580 */

/* 023400: CL_ParseDeltaHeader (eax = numbase, ebx = remove) - the header of one entity in a packet: its number
 * (+1, +6 bits or absolute 11 bits), the remove, custom and instanced-baseline flags, and in a full update the
 * offset of the entity to copy from. Returns the number (also stored into *numbase). */
int CL_ParseDeltaHeader(int *numbase, qboolean *remove, qboolean *custom, qboolean *newbl, int *newblindex, qboolean full, int *offset)
{
    int num;
    *custom = 0;
    *newbl = 0;
    if (full) {
        *remove = 0;
        if (MSG_ReadBits(1)) {
            num = *numbase + 1;
            goto done;
        }
    } else
        *remove = MSG_ReadBits(1) != 0;
    if (!MSG_ReadBits(1))
        num = *numbase + MSG_ReadBits(6);
    else
        num = MSG_ReadBits(11);
done:
    *numbase = num;
    if (!*remove) {
        *custom = MSG_ReadBits(1) != 0;
        if (cl_instanced_baseline_number) {
            *newbl = MSG_ReadBits(1) != 0;
            if (*newbl)
                *newblindex = MSG_ReadBits(6);
        } else
            *newbl = 0;
        if (full && !*newbl) {
            *offset = MSG_ReadBits(1);
            if (*offset)
                *offset = MSG_ReadBits(6);
        } else
            *offset = 0;
    }
    return num;
}

/* 023510: CL_FlushEntityPacket - skips the entities of a packet that cannot be decoded (its delta frame is gone):
 * the frame is marked invalid and each entity is parsed into a scratch state. */
void CL_FlushEntityPacket(qboolean needbitreading)
{
    byte olde[ES_SIZE], newe[ES_SIZE];
    con_nprint_t np;
    qboolean remove = 0, custom = 0;
    int num, numbase = 0;
    delta_t **ppplayer = DELTA_LookupRegistration("entity_state_player_t");
    delta_t **ppentity = DELTA_LookupRegistration("entity_state_t");
    delta_t **ppcustom = DELTA_LookupRegistration("custom_entity_state_t");
    np.index = 0;
    np.time_to_live = 1.0f;
    np.color[0] = 1.0f;
    np.color[1] = 0.2f;
    np.color[2] = 0.0f;
    Con_NXPrintf(&np, "WARNING:  CL_FlushEntityPacket");
    Q_memset(olde, 0, sizeof(olde));
    cl_validsequence = 0;
    *(int *)(FRAME(cl_parsecountmod) + FRAME_INVALID) = 1;
    if (needbitreading)
        MSG_StartBitReading(&net_message);
    for (;;) {
        if (!MSG_PeekBits(16))
            num = MSG_ReadBits(16);
        else {
            custom = 0;
            remove = MSG_ReadBits(1) != 0;
            if (!MSG_ReadBits(1))
                num = numbase + MSG_ReadBits(6);
            else
                num = MSG_ReadBits(11);
            numbase = num;
            if (!remove) {
                custom = MSG_ReadBits(1) != 0;
                if (cl_instanced_baseline_number && MSG_ReadBits(1))
                    MSG_ReadBits(6);
            }
        }
        if (msg_badread) {
            Host_EndGame("msg_badread in packetentities\n");
            break;
        }
        if (!num)
            break;
        if (remove)
            continue;
        if (custom)
            DELTA_ParseDelta(olde, newe, *ppcustom);
        else
            DELTA_ParseDelta(olde, newe, num >= 1 && num <= cl_maxclients ? *ppplayer : *ppentity);
    }
    if (needbitreading) {   /* MSG_EndBitReading */
        if (bfread.nMsgReadCount > net_message.cursize)
            msg_badread = 1;
        msg_readcount = bfread.nMsgReadCount;
        bfread.nBitFieldReadStartByte = 0;
        bfread.nCurInputBit = 0;
        bfread.nBytesRead = 0;
        bfread.pInByte = 0;
        bfread.pbuf = 0;
    }
}

/* 023740: CL_ClearPacket (esi = pack) - frees a packet's entity states */
void CL_ClearPacket(packet_entities_t *pack)
{
    if (pack->entities) {
        cl_packetEntityStates -= pack->num_entities;
        free(pack->entities);
    }
    pack->entities = 0;
    pack->num_entities = 0;
}

/* 0265D0: CL_FindInterpolationUpdates (ebx = ent) - the two position history entries around targettime (ph0 the
 * newer); returns 1 when targettime is past the newest one (extrapolation) */
int CL_FindInterpolationUpdates(byte *ent, float targettime, position_history_t **ph0, position_history_t **ph1, int *ph0index)
{
    position_history_t *ph = (position_history_t *)(ent + ENT_PH);
    int cur = EF(ent, ENT_CURRENT_POSITION, int);
    int i0 = cur & 31, i1 = (cur - 1) & 31, extrapolate = 1, i, k;
    if (targettime <= ph[i0].animtime) {
        cur = EF(ent, ENT_CURRENT_POSITION, int);
        for (i = 1, k = cur - 1; i < 31; i++, k--) {
            float t = ph[k & 31].animtime;
            if (t == 0.0)
                break;
            if (!(targettime <= t)) {
                i0 = (cur - i + 1) & 31;
                i1 = k & 31;
                extrapolate = 0;
                break;
            }
        }
    }
    if (ph0)
        *ph0 = &ph[i0];
    if (ph1)
        *ph1 = &ph[i1];
    if (ph0index)
        *ph0index = i0;
    return extrapolate;
}

/* 023770: CL_InterpolateModel (eax = ent) - origin and angles of an entity between its last two updates at
 * cl.time - ex_interp. 0 when there is nothing to interpolate between. */
int CL_InterpolateModel(byte *ent)
{
    position_history_t *ph0, *ph1;
    float targettime, t0, t1, dt, delta[3], origin[3], angles[3];
    xreal frac, d;
    int i;
    VectorCopy(EV(ent, ENT_CURSTATE + ES_ORIGIN), EV(ent, ENT_ORIGIN));
    VectorCopy(EV(ent, ENT_CURSTATE + ES_ANGLES), EV(ent, ENT_ANGLES));
    if (cls_timedemo || !EF(ent, ENT_MODEL, char *))
        return 1;
    if (*EF(ent, ENT_MODEL, char *) == '*' && r_bmodelinterp.value == 0.0f)
        return 1;
    if (cl_maxclients == 1)
        return 1;
    if (g_interpSkipActive && g_interpSkipEntity == EF(ent, ENT_INDEX, int))
        return 1;
    targettime = F32(cl_time - ex_interp.value);
    CL_FindInterpolationUpdates(ent, targettime, &ph0, &ph1, 0);
    if (!ph0 || !ph1)
        return 0;
    t1 = ph1->animtime;
    t0 = ph0->animtime;
    dt = F32(targettime - t1);
    if (dt < 0.0f)
        return 0;
    if (t1 == 0.0f || (VectorCompare(ph1->origin, vec3_origin) && !VectorCompare(ph0->origin, vec3_origin))) {
        VectorCopy(ph0->origin, EV(ent, ENT_ORIGIN));
        VectorCopy(ph0->angles, EV(ent, ENT_ANGLES));
        return 0;
    }
    if (t0 == t1) {
        VectorCopy(ph0->origin, EV(ent, ENT_ORIGIN));
        VectorCopy(ph0->angles, EV(ent, ENT_ANGLES));
        return 1;
    }
    for (i = 0; i < 3; i++)
        delta[i] = ph0->origin[i] - ph1->origin[i];
    frac = dt / ((xreal)t0 - t1);
    if (frac < 0.0)
        return 0;
    if (frac > 1.0)
        frac = 1.0f;
    for (i = 0; i < 3; i++)
        origin[i] = delta[i] * frac + ph1->origin[i];
    for (i = 0; i < 3; i++) {
        d = (xreal)ph0->angles[i] - ph1->angles[i];
        if (d > 180.0f)
            d -= 360.0f;
        else if (d < -180.0f)
            d += 360.0f;
        angles[i] = d * frac + ph1->angles[i];
    }
    NormalizeAngles(angles);
    VectorCopy(origin, EV(ent, ENT_ORIGIN));
    VectorCopy(angles, EV(ent, ENT_ANGLES));
    return 1;
}

/* 023AF0: CL_ResetLatchedState (ecx = pnum, eax = ent) - an entity flagged in the packet (teleported, new) starts
 * its interpolation over */
void CL_ResetLatchedState(int pnum, packet_entities_t *pack, byte *ent)
{
    if (pack->flags[pnum >> 3] & (1 << (pnum & 7))) {
        VectorCopy(EV(ent, ENT_CURSTATE + ES_ORIGIN), EV(ent, ENT_LATCHED_PREVORIGIN));
        VectorCopy(EV(ent, ENT_CURSTATE + ES_ANGLES), EV(ent, ENT_LATCHED_PREVANGLES));
        R_ResetLatchedFull(ent, 1);
        CL_ResetPositions(ent);
    }
}

/* 026740: CL_ResetPositions - the position history holds only the current position (twice) */
void CL_ResetPositions(byte *ent)
{
    position_history_t store;
    if (!ent)
        return;
    store = ((position_history_t *)(ent + ENT_PH))[EF(ent, ENT_CURRENT_POSITION, int)];
    EF(ent, ENT_CURRENT_POSITION, int) = 1;
    Q_memset(ent + ENT_PH, 0, 32 * sizeof(position_history_t));
    Q_memcpy(ent + ENT_PH + sizeof(position_history_t), &store, sizeof(position_history_t));
    Q_memcpy(ent + ENT_PH, &store, sizeof(position_history_t));
}

/* 023B70: CL_ProcessPacket - the entities of a new frame become the entities' current states; players' states go
 * to the frame's playerstate (through the client dll's hooks) */
void CL_ProcessPacket(byte *frame)
{
    packet_entities_t *pack = (packet_entities_t *)(frame + FRAME_PACKET_ENTITIES);
    int i;
    for (i = 0; i < pack->num_entities; i++) {
        byte *state = pack->entities + i * ES_SIZE;
        byte *ent, *ps;
        short num;
        EF(state, ES_MESSAGENUM, int) = cl_parsecount;
        EF(state, ES_MSG_TIME, float) = cl_mtime0;
        num = EF(state, ES_NUMBER, short);
        ent = cl_entities + num * CL_ENTITY_SIZE;
        EF(ent, ENT_ISPLAYER, int) = num >= 1 && num <= cl_maxclients;
        if (EF(state, ES_NUMBER, short) - 1 == cl_playernum) {
            g_inDemoStopCallback = 1;
            if (cl_funcs_pTxferLocalOverrides)
                cl_funcs_pTxferLocalOverrides(state, frame + FRAME_CLIENTDATA);
            g_inDemoStopCallback = 0;
        }
        memcpy(ent + ENT_PREVSTATE, ent + ENT_CURSTATE, ES_SIZE);
        memcpy(ent + ENT_CURSTATE, state, ES_SIZE);
        CL_ProcessEntityUpdate(ent);
        CL_ResetLatchedState(i, pack, ent);
        if (EF(ent, ENT_ISPLAYER, int)) {
            num = EF(state, ES_NUMBER, short);
            ps = FRAME(cl_parsecountmod) + FRAME_PLAYERSTATE + (num - 1) * ES_SIZE;
            EF(ps, ES_NUMBER, short) = num;
            EF(ps, ES_MESSAGENUM, int) = cl_parsecount;
            EF(ps, ES_MSG_TIME, float) = cl_mtime0;
            g_inDemoStopCallback = 1;
            if (cl_funcs_pProcessPlayerState)
                cl_funcs_pProcessPlayerState(ps, state);
            g_inDemoStopCallback = 0;
            if (num - 1 == cl_playernum)
                CL_CheckPredictionError();
        }
    }
}
