/* cl_ents_w11.c - client entities: delta headers, packet entities (0x023400-0x026740), agent w11 */
#include "cl_w11.h"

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
    if (needbitreading)
        MSG_EndBitReadingInline(&net_message);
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

/* 023D10: CL_ParseClientdata - a new frame: the frames dropped since the last one, timing and latency, the client's
 * prediction data handed to the client dll, then the clientdata and weapon data deltas */
void CL_ParseClientdata(void)
{
    delta_t **ppclientdata = DELTA_LookupRegistration("clientdata_t");
    delta_t **ppweapondata = DELTA_LookupRegistration("weapon_data_t");
    byte nullcd[CD_SIZE], nullwd[WD_SIZE];
    int i, command_ack, fromframe, hasfrom, idx;
    byte *frame, *cd, *from, *cmd;
    xreal latency;
    float flat;
    Q_memset(nullcd, 0, sizeof(nullcd));
    i = cls_incoming_sequence;
    command_ack = cls_incoming_acknowledged;
    /* mark the frames in between as dropped */
    for (idx = cl_last_incoming_sequence + 1; idx < i; idx++) {
        byte *f = FRAME(idx % cl_update_backup);
        if (EF(f, 0, double) >= 0.0) {
            EF(f, 0, double) = -1.0;
            EF(f, 8, double) = 0.0;
        }
    }
    cl_parsecount = i;
    cl_parsecountmod = i % cl_update_backup;
    frame = FRAME(cl_parsecountmod);
    EF(frame, FRAME_TIME, double) = cl_mtime0;
    cmd = cl_commands + (command_ack % cl_update_backup) * CMD_SIZE;
    cl_parsecounttime = EF(cmd, CMD_SENTTIME, float);
    EF(cmd, CMD_RECEIVEDTIME, float) = realtime;
    for (idx = 0; idx < 9; idx++)       /* frame->clientbytes .. graphbytes */
        EF(frame, 0x1B48 + 2 * idx, short) = 0;
    EF(frame, 0, double) = realtime;
    if (cl_last_command_ack != -1) {
        byte *ps, *pps, *pcd, *ppcd, *pwd, *ppwd;
        if (cls_spectator) {
            ps = cl_spec_playerstate;
            pps = cl_spec_playerstate;
            pcd = ppcd = cl_spec_clientdata;
            pwd = ppwd = cl_spec_weapondata;
        } else {
            byte *pf = cl_predicted_frames + ((cl_update_backup * 64 - cl_last_command_ack + cl_last_incoming_sequence + command_ack) % cl_update_backup) * PFRAME_SIZE;
            ps = frame + FRAME_PLAYERSTATE + cl_playernum * ES_SIZE;
            pps = pf;
            pcd = frame + FRAME_CLIENTDATA;
            ppcd = pf + 0xFC;
            pwd = frame + FRAME_WEAPONDATA;
            ppwd = pf + 0x2CC;
        }
        g_inDemoStopCallback = 1;
        if (cl_funcs_pTxferPredictionData)
            cl_funcs_pTxferPredictionData(ps, pps, pcd, ppcd, pwd, ppwd);
        g_inDemoStopCallback = 0;
    }
    cl_last_command_ack = command_ack;
    cl_last_incoming_sequence = cls_incoming_sequence;
    latency = realtime - cl_parsecounttime;
    flat = latency;
    EF(frame, 8, double) = latency;
    cl_latency = flat;
    if (flat >= 0.0f && latency <= 2.0) {
        if (flat < cl_minlatency)
            cl_minlatency = flat;
        else
            cl_minlatency = F32(cl_minlatency + 0.001);
        CL_CheckLatencyTimeout(cl_minlatency);
    }
    if (cls_spectator) {
        cl_stats_health = 1;
        return;
    }
    cd = frame + FRAME_CLIENTDATA;
    MSG_StartBitReading(&net_message);
    hasfrom = MSG_ReadBits(1);
    if (!hasfrom)
        from = nullcd;
    else {
        fromframe = MSG_ReadBits(8);
        from = FRAME(fromframe % cl_update_backup) + FRAME_CLIENTDATA;
    }
    DELTA_ParseDelta(from, cd, *ppclientdata);
    Q_memset(nullwd, 0, sizeof(nullwd));
    while (MSG_ReadBits(1)) {
        idx = MSG_ReadBits(5);
        from = hasfrom ? FRAME(fromframe % cl_update_backup) + FRAME_WEAPONDATA + idx * WD_SIZE : nullwd;
        DELTA_ParseDelta(from, frame + FRAME_WEAPONDATA + idx * WD_SIZE, *ppweapondata);
    }
    MSG_EndBitReadingInline(&net_message);
    {   /* Q_strncpy(cls.physinfo, cd->physinfo, 255) */
        const char *src = (const char *)cd + CD_PHYSINFO;
        char *dst = cls_physinfo;
        int n = 255;
        while (*src) {
            if (n-- == 0)
                break;
            *dst++ = *src++;
        }
        if (n > 0)
            *dst = 0;
    }
    cls_physinfo[255] = 0;
    cl_stats_health = Q_ftol(EF(cd, CD_HEALTH, float));
    cl_weapons = EF(cd, CD_WEAPONS, int);
    *(int *)&cl_maxspeed = EF(cd, CD_MAXSPEED, int);
    cl_pushmsec = EF(cd, CD_PUSHMSEC, int);
}

/* 0242F0: CL_ParsePacketEntities - svc_packetentities / svc_deltapacketentities: the entities of the new frame, each
 * a delta from the entity of the old packet, its baseline or an instanced baseline; entities the message skips are
 * copied from the old packet. playerbits counts the bits of the players' deltas. */
void CL_ParsePacketEntities(qboolean delta, int *playerbits)
{
    packet_entities_t *pack, *oldp, dummy;
    qboolean remove = 0, custom = 0, newbl = 0, full;
    int newblindex = 0, numbase = 0, offset = 0;
    int oldpacket, newnum, oldnum, oldindex, newindex, count, bits;
    delta_t **ppentity = DELTA_LookupRegistration("entity_state_t");
    delta_t **ppplayer = DELTA_LookupRegistration("entity_state_player_t");
    delta_t **ppcustom = DELTA_LookupRegistration("custom_entity_state_t");
    byte *from, *to;
    if (cls_signon == 1) {
        cls_signon = 2;
        CL_SignonReply();
    }
    pack = (packet_entities_t *)(FRAME(cl_parsecountmod) + FRAME_PACKET_ENTITIES);
    *(int *)(FRAME(cl_parsecountmod) + FRAME_INVALID) = 0;
    count = MSG_ReadShortInline();
    if (pack->entities) {
        cl_packetEntityStates -= pack->num_entities;
        free(pack->entities);
    }
    cl_packetEntityStates += count;
    if ((unsigned)cl_packetEntityStatesMax < (unsigned)cl_packetEntityStates)
        cl_packetEntityStatesMax = cl_packetEntityStates;
    pack->entities = malloc((count < 1 ? 1 : count) * ES_SIZE);
    Q_memset(pack->entities, 0, (count < 1 ? 1 : count) * ES_SIZE);
    pack->num_entities = count;
    Q_memset(pack->flags, 0, sizeof(pack->flags));
    if (delta)
        oldpacket = (byte)MSG_ReadByteInline();
    else {
        oldpacket = -1;
        if (cls_demowaiting) {
            cls_demowaiting = 0;
            *(byte *)SZ_GetSpace(&cls_netchan_message, 1) = clc_stringcmd;
            MSG_WriteString(&cls_netchan_message, "fullupdate");
        }
    }
    full = 0;
    if (!cl_max_edicts) {
        CL_FlushEntityPacket(1);
        CL_ClearPacket(pack);
        return;
    }
    if (oldpacket != -1) {
        if (((cls_incoming_sequence - oldpacket) & 0xFF) >= cl_update_mask) {
            /* the delta frame is too old */
            CL_FlushEntityPacket(1);
            CL_ClearPacket(pack);
            return;
        }
        oldp = (packet_entities_t *)(FRAME(oldpacket % cl_update_backup) + FRAME_PACKET_ENTITIES);
    } else {
        /* a full update */
        Q_memset(&dummy, 0, sizeof(dummy));
        oldp = &dummy;
        dummy.num_entities = 0;
        full = 1;
    }
    cl_validsequence = cls_incoming_sequence;
    newindex = 0;
    oldindex = 0;
    MSG_StartBitReading(&net_message);
    for (;;) {
        if (!MSG_PeekBits(16))
            newnum = MSG_ReadBits(16);
        else
            newnum = CL_ParseDeltaHeader(&numbase, &remove, &custom, &newbl, &newblindex, full, &offset);
        if (!newnum)
            break;
#define OLDNUM() (oldindex >= oldp->num_entities ? 9999 : EF(oldp->entities + oldindex * ES_SIZE, ES_NUMBER, short))
        oldnum = OLDNUM();
        if (newnum > oldnum) {
            if (full) {
                Con_Printf("WARNING: oldcopy invalid on non-delta compressed update\n");
                CL_FlushEntityPacket(0);
                CL_ClearPacket(pack);
            } else {
                /* one or more entities of the old packet unchanged */
                do {
                    if (newindex >= MAX_PACKET_ENTITIES)
                        Host_EndGame("CL_ParsePacketEntities: newindex == MAX_PACKET_ENTITIES");
                    memcpy(pack->entities + newindex * ES_SIZE, oldp->entities + oldindex * ES_SIZE, ES_SIZE);
                    newindex++;
                    oldindex++;
                    oldnum = OLDNUM();
                } while (newnum > oldnum);
            }
        }
        if (newnum < oldnum) {
            /* a new entity, from its baseline */
            if (remove) {
                if (full) {
                    Con_Printf("WARNING: remove invalid on non-delta compressed update\n");
                    CL_FlushEntityPacket(0);
                    CL_ClearPacket(pack);
                    goto done;
                }
                continue;
            }
            if (newindex >= MAX_PACKET_ENTITIES)
                Host_EndGame("CL_ParsePacketEntities: newindex == MAX_PACKET_ENTITIES");
            if (newbl)
                from = cl_instanced_baseline + newblindex * ES_SIZE;
            else if (offset)
                from = pack->entities + (newindex - offset) * ES_SIZE;
            else
                from = cl_entities + newnum * CL_ENTITY_SIZE + ENT_BASELINE;
            CL_EntityNum(newnum);
            to = pack->entities + newindex * ES_SIZE;
            if (custom) {
                DELTA_ParseDelta(from, to, *ppcustom);
                pack->entities[newindex * ES_SIZE + ES_ENTITYTYPE] = 2;
            } else {
                bits = DELTA_ParseDelta(from, to, newnum >= 1 && newnum <= cl_maxclients ? *ppplayer : *ppentity);
                pack->entities[newindex * ES_SIZE + ES_ENTITYTYPE] = 1;
                if (newnum >= 1 && newnum <= cl_maxclients && playerbits)
                    *playerbits += bits;
            }
            EF(pack->entities + newindex * ES_SIZE, ES_NUMBER, short) = newnum;
            if (!full || !cls_td_unk[0])
                pack->flags[newindex >> 3] |= 1 << (newindex & 7);
            newindex++;
            continue;
        }
        if (newnum != oldnum)
            continue;
        /* a delta from the old packet */
        if (full) {
            cl_validsequence = 0;
            Con_Printf("WARNING: delta on full update");
        }
        if (remove) {
            R_KillDeadBeams(oldnum);
            oldindex++;
            continue;
        }
        from = oldp->entities + oldindex * ES_SIZE;
        to = pack->entities + newindex * ES_SIZE;
        if (custom) {
            DELTA_ParseDelta(from, to, *ppcustom);
            pack->entities[newindex * ES_SIZE + ES_ENTITYTYPE] = 2;
        } else {
            bits = DELTA_ParseDelta(from, to, newnum >= 1 && newnum <= cl_maxclients ? *ppplayer : *ppentity);
            pack->entities[newindex * ES_SIZE + ES_ENTITYTYPE] = 1;
            if (newnum >= 1 && newnum <= cl_maxclients && playerbits)
                *playerbits += bits;
        }
        EF(pack->entities + newindex * ES_SIZE, ES_NUMBER, short) = newnum;
        newindex++;
        oldindex++;
    }
    /* the rest of the old packet, unchanged */
    while (oldindex < oldp->num_entities) {
        if (newindex >= MAX_PACKET_ENTITIES)
            Host_EndGame("CL_ParsePacketEntities: newindex == MAX_PACKET_ENTITIES");
        memcpy(pack->entities + newindex * ES_SIZE, oldp->entities + oldindex * ES_SIZE, ES_SIZE);
        newindex++;
        oldindex++;
    }
done:
    MSG_EndBitReadingInline(&net_message);
    if (msg_badread) {
        Host_EndGame("msg_badread in packetentities\n");
        return;
    }
    CL_ProcessPacket(FRAME(cl_parsecountmod));
}

/* 0266B0: CL_ClampInterpolationFraction (ecx = frac) - into [0, ex_extrapmax] */
void CL_ClampInterpolationFraction(float *frac)
{
    if (*frac < 0.0)
        *(int *)frac = 0;
    else if (*frac > ex_extrapmax.value)
        *(int *)frac = *(int *)&ex_extrapmax.value;
}

/* 0267C0: CL_GetInterpolatedPosition (ebx = ent) - origin and angles at targettime from the position history (the
 * newer entry alone when the older has no time) */
void CL_GetInterpolatedPosition(byte *ent, float targettime, float *origin, float *angles)
{
    position_history_t *ph0, *ph1;
    float t0, t1, frac, delta[3], org[3];
    int i;
    CL_FindInterpolationUpdates(ent, targettime, &ph0, &ph1, 0);
    if (!ph0 || !ph1)
        return;
    t0 = ph0->animtime;
    t1 = ph1->animtime;
    if (t0 == 0.0f) {
        VectorCopy(ph1->origin, origin);
        VectorCopy(ph1->angles, angles);
        return;
    }
    for (i = 0; i < 3; i++)
        delta[i] = ph0->origin[i] - ph1->origin[i];
    if (t1 == t0)
        frac = 1.0f;
    else
        frac = ((xreal)targettime - t1) / ((xreal)t0 - t1);
    CL_ClampInterpolationFraction(&frac);
    for (i = 0; i < 3; i++)
        org[i] = frac * delta[i] + ph1->origin[i];
    InterpolateAngles(ph1->angles, ph0->angles, delta, frac);
    VectorCopy(org, origin);
    VectorCopy(delta, angles);
}

/* 026920: CL_ComputePlayerOrigin (eax = ent) - another player's interpolated origin and angles */
void CL_ComputePlayerOrigin(byte *ent)
{
    float origin[3], angles[3];
    if (!EF(ent, ENT_ISPLAYER, int) || EF(ent, ENT_INDEX, int) - 1 == cl_playernum)
        return;
    CL_GetInterpolatedPosition(ent, F32(cl_time - ex_interp.value), origin, angles);
    VectorCopy(angles, EV(ent, ENT_ANGLES));
    VectorCopy(origin, EV(ent, ENT_ORIGIN));
}

/* 0269A0: CL_SignonComplete - connected and the second signon stage done: the client is active (cls.state 5) */
void CL_SignonComplete(void)
{
    if ((cls_state == 3 || cls_state == 4) && cls_signon == 2) {
        cls_state = 5;
        if (fs_startup_timings.value != 0.0f)
            Sys_FloatTime();
    }
}

/* 0269E0: CL_UpdateFade - the alpha of the timed fade (fade in, hold, fade out, in seconds from its start) */
void CL_UpdateFade(void)
{
    xreal elapsed;
    cl_fade_alpha = 0;
    if ((xreal)(cl_fade_out + cl_fade_hold + cl_fade_in) + cl_fade_start <= realtime)
        return;
    elapsed = realtime - cl_fade_start;
    if (cl_fade_in && elapsed < (xreal)cl_fade_in) {
        cl_fade_alpha = Q_ftol(elapsed / cl_fade_in * cl_fade_maxalpha);
        return;
    }
    if (elapsed < (xreal)(cl_fade_hold + cl_fade_in))
        cl_fade_alpha = cl_fade_maxalpha;
    else
        cl_fade_alpha = Q_ftol((1.0f - (elapsed - (cl_fade_hold + cl_fade_in)) / cl_fade_in) * cl_fade_maxalpha); /* sic: the fade-out runs at the fade-in rate */
}
