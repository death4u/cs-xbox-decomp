/* cl_events_w30.c - client events (cl_events.c) continued, svc_voicedata, PM_TraceTexture; agent w30 */
#include "cl_w30.h"
#include "plat_svt.h"

/* 031170: CL_ResetEvent (esi = ei) - frees the slot (packet_index and entindex stay) */
void CL_ResetEvent(event_info_t *ei)
{
    ei->index = 0;
    memset(&ei->args, 0, sizeof(ei->args));
    ei->fire_time = 0.0f;
    ei->flags = 0;
}

/* 0311D0: CL_GetEntityVelocity (eax = entindex, edx = velocity) - a player's velocity: the local player's from the
 * client data, the others' from their last two states */
void CL_GetEntityVelocity(int entindex, float *velocity)
{
    byte *ent, *f;
    float dy;
    xreal dx, dz, dt, scale;

    velocity[0] = 0;
    velocity[1] = 0;
    velocity[2] = 0;
    if (entindex < 1 || entindex > cl_maxclients)
        return;
    if (entindex - 1 == cl_playernum) {
        f = FRAME(cl_parsecountmod) + FRAME_CLIENTDATA;
        velocity[0] = EF(f, 0x0C, float);
        velocity[1] = EF(f, 0x10, float);
        velocity[2] = EF(f, 0x14, float);
        return;
    }
    ent = cl_entities + entindex * CL_ENTITY_SIZE;
    /* curstate and prevstate: the vec3 at +67 of entity_state_t over the animtime difference */
    dx = (xreal)EF(ent, ENT_CURSTATE + 0x67, float) - EF(ent, ENT_PREVSTATE + 0x67, float);
    dy = (float)((xreal)EF(ent, ENT_CURSTATE + 0x6B, float) - EF(ent, ENT_PREVSTATE + 0x6B, float));
    dz = (xreal)EF(ent, ENT_CURSTATE + 0x6F, float) - EF(ent, ENT_PREVSTATE + 0x6F, float);
    dt = (xreal)EF(ent, ENT_CURSTATE + ES_ANIMTIME, float) - EF(ent, ENT_PREVSTATE + ES_ANIMTIME, float);
    if (dt == 0.0f) {
        velocity[0] = EF(ent, ENT_CURSTATE + 0x67, float);
        velocity[1] = EF(ent, ENT_CURSTATE + 0x6B, float);
        velocity[2] = EF(ent, ENT_CURSTATE + 0x6F, float);
        return;
    }
    scale = 1.0f / dt;
    velocity[0] = (float)(scale * dx);
    velocity[1] = (float)(dy * scale);
    velocity[2] = (float)(scale * dz);
}

/* 0312D0: CL_FireEvents - runs the queued events that are due through the client dll's hooks */
void CL_FireEvents(void)
{
    event_info_t *ev;
    event_hook_t *hook;
    const char *name;
    int i;

    for (i = 0, ev = cl_events; ev < cl_events + MAX_EVENT_QUEUE; ev++, i++) {
        if (!ev->index)
            continue;
        if (!(ev->fire_time == 0.0f) && ev->fire_time > cl_time)
            continue;
        hook = CL_FindEventHook(cl_event_precache[ev->index].filename);
        if (hook) {
            name = cl_event_precache[ev->index].filename;
            if (cl_showevents.value != 0.0f && name)
                Con_NPrintf(i & 31, "%i %f %s", i, cl_time, name);
            hook->pfnEvent(&ev->args);
        }
        CL_ResetEvent(ev);
    }
}

/* 031420: CL_ParseEvent - svc_event: events of the server; the arguments are deltas from the previous event's */
void CL_ParseEvent(void)
{
    delta_t **ppdesc;
    event_args_t nullargs, eargs;
    byte *pe, *state;
    int num_events, event_index, packet_ent;
    float delay = 0;

    ppdesc = DELTA_LookupRegistration("event_t");
    memset(&nullargs, 0, sizeof(nullargs));
    memset(&eargs, 0, sizeof(eargs));
    MSG_StartBitReadingInline(&net_message);
    num_events = MSG_ReadBits(5);
    for (; num_events > 0; num_events--) {
        event_index = MSG_ReadBits(10);
        packet_ent = -1;
        if (MSG_ReadBits(1))
            packet_ent = MSG_ReadBits(11);
        if (MSG_ReadBits(1))
            DELTA_ParseDelta((byte *)&nullargs, (byte *)&eargs, *ppdesc);
        if (MSG_ReadBits(1))
            delay = (float)((xreal)(unsigned int)MSG_ReadBits(16) * 0.01);
        if (packet_ent == -1)
            continue;
        pe = FRAME(cl_parsecountmod) + FRAME_PACKET_ENTITIES;
        if (packet_ent < ((packet_entities_t *)pe)->num_entities) {
            state = ((packet_entities_t *)pe)->entities + packet_ent * ES_SIZE;
            eargs.entindex = EF(state, ES_NUMBER, short);
            if (eargs.origin[0] == vec3_origin[0] && eargs.origin[1] == vec3_origin[1] && eargs.origin[2] == vec3_origin[2]) {
                eargs.origin[0] = EF(state, ES_ORIGIN, float);
                eargs.origin[1] = EF(state, ES_ORIGIN + 4, float);
                eargs.origin[2] = EF(state, ES_ORIGIN + 8, float);
            }
            if (eargs.angles[0] == vec3_origin[0] && eargs.angles[1] == vec3_origin[1] && eargs.angles[2] == vec3_origin[2]) {
                eargs.angles[0] = EF(state, ES_ANGLES, float);
                eargs.angles[1] = EF(state, ES_ANGLES + 4, float);
                eargs.angles[2] = EF(state, ES_ANGLES + 8, float);
            }
            NormalizeAngles(eargs.angles);
            if (EF(state, ES_NUMBER, short) >= 1 && eargs.entindex <= cl_maxclients) {
                eargs.angles[0] = (float)((xreal)eargs.angles[0] * -3.0);   /* the player model's pitch */
                CL_GetEntityVelocity(eargs.entindex, eargs.velocity);
                eargs.ducking = EF(state, 0x8F, int) == 1;   /* usehull */
            }
        } else if (eargs.entindex && eargs.entindex >= 1 && eargs.entindex <= cl_maxclients)
            eargs.angles[0] = (float)((xreal)eargs.angles[0] * -3.0);
        CL_QueueEvent(0, event_index, delay, &eargs);
    }
    MSG_EndBitReadingInline(&net_message);
}

/* 031780: CL_ParseReliableEvent - svc_event_reliable: one event, delta from zero */
void CL_ParseReliableEvent(void)
{
    delta_t **ppdesc;
    event_args_t nullargs, eargs;
    int event_index;
    float delay = 0;

    ppdesc = DELTA_LookupRegistration("event_t");
    memset(&nullargs, 0, sizeof(nullargs));
    memset(&eargs, 0, sizeof(eargs));
    MSG_StartBitReadingInline(&net_message);
    event_index = MSG_ReadBits(10);
    DELTA_ParseDelta((byte *)&nullargs, (byte *)&eargs, *ppdesc);
    if (MSG_ReadBits(1))
        delay = (float)((xreal)(unsigned int)MSG_ReadBits(16) * 0.01);
    if (eargs.entindex >= 1 && eargs.entindex <= cl_maxclients)
        eargs.angles[0] = (float)((xreal)eargs.angles[0] * -3.0);
    CL_QueueEvent(FEV_RELIABLE, event_index, delay, &eargs);
    MSG_EndBitReadingInline(&net_message);
}

/* 031B80: CL_ParseVoiceData - svc_voicedata: (entity - 1, size, data) for the voice channels */
void CL_ParseVoiceData(void)
{
    char chReceived[8192];
    int start = msg_readcount, entindex, size;

    entindex = MSG_ReadByteInline() + 1;
    if (msg_readcount + 2 > net_message.cursize) {
        msg_badread = 1;
        size = 0x2000;
    } else {
        size = (short)(net_message.data[msg_readcount] + (net_message.data[msg_readcount + 1] << 8));
        msg_readcount += 2;
        if ((unsigned int)size >= 0x2000)
            size = 0x2000;
    }
    if (msg_readcount + size > net_message.cursize)
        msg_badread = 1;
    else {
        Q_memcpy(chReceived, net_message.data + msg_readcount, size);
        msg_readcount += size;
    }
    FRAME_MSGBYTES(FRAME(cl_parsecountmod), FRAME_MSGBYTES_VOICE) += (short)(msg_readcount - start);
    if (entindex < 0 || entindex >= cl_num_entities)
        return;
    if (entindex == cl_playernum + 1)
        Voice_LocalPlayerTalkingAck();
    if (size) {
        int ch = Voice_GetChannel(entindex);
        if (ch == -1) {
            ch = Voice_AssignChannel(entindex);
            if (ch == -1)
                return;
        }
        Voice_AddIncomingData(ch, chReceived, size);
    }
}

/* 031F40: PM_TraceTexture - the name of the texture the segment vstart-vend hits on the physent `ground` (the brush
 * model's frame for an entity other than the world) */
const char *PM_TraceTexture(int ground, float *vstart, float *vend)
{
    PLAT_SVT_SCREEN_PM();            /* the screen during the overlap: pmove / trace hulls (docs/server_thread.md S5) */
    byte *pe, *model;
    float start_l[3], end_l[3], forward[3], right[3], up[3], ox, t[3];
    xreal oy, oz;
    int firstnode = 0;
    void *surf;

    if (ground < 0 || ground >= EF(pmove, PM_NUMPHYSENT, int))
        return 0;
    pe = (byte *)pmove + PM_PHYSENTS + ground * PHYSENT_SIZE;
    model = EF(pe, PE_MODEL, byte *);
    if (!model)
        return 0;
    if (ground >= 1) {
        ox = (float)((xreal)EF(model, MOD_HULL0_CLIP_MINS, float) + EF(pe, PE_ORIGIN, float));
        oy = (xreal)EF(model, MOD_HULL0_CLIP_MINS + 4, float) + EF(pe, PE_ORIGIN + 4, float);
        oz = (xreal)EF(model, MOD_HULL0_CLIP_MINS + 8, float) + EF(pe, PE_ORIGIN + 8, float);
        start_l[0] = vstart[0] - ox;
        start_l[1] = (float)(vstart[1] - oy);
        start_l[2] = (float)(vstart[2] - oz);
        end_l[0] = vend[0] - ox;
        end_l[1] = (float)(vend[1] - oy);
        end_l[2] = (float)(vend[2] - oz);
        firstnode = EF(model, MOD_HULL0_FIRSTCLIPNODE, int);
        if (EV(pe, PE_ANGLES)[0] != 0.0f || EV(pe, PE_ANGLES)[1] != 0.0f || EV(pe, PE_ANGLES)[2] != 0.0f) {
            AngleVectors(EV(pe, PE_ANGLES), forward, right, up);
            t[0] = start_l[0]; t[1] = start_l[1]; t[2] = start_l[2];
            start_l[0] = (float)((xreal)forward[2] * t[2] + (xreal)forward[1] * t[1] + (xreal)forward[0] * t[0]);
            start_l[1] = (float)-((xreal)right[0] * t[0] + (xreal)right[2] * t[2] + (xreal)right[1] * t[1]);
            start_l[2] = (float)((xreal)up[1] * t[1] + (xreal)up[0] * t[0] + (xreal)up[2] * t[2]);
            t[0] = end_l[0]; t[1] = end_l[1]; t[2] = end_l[2];
            end_l[0] = (float)((xreal)forward[2] * t[2] + (xreal)forward[1] * t[1] + (xreal)forward[0] * t[0]);
            end_l[1] = (float)-((xreal)right[0] * t[0] + (xreal)right[2] * t[2] + (xreal)right[1] * t[1]);
            end_l[2] = (float)((xreal)up[1] * t[1] + (xreal)up[0] * t[0] + (xreal)up[2] * t[2]);
        }
    } else {
        start_l[0] = vstart[0]; start_l[1] = vstart[1]; start_l[2] = vstart[2];
        end_l[0] = vend[0]; end_l[1] = vend[1]; end_l[2] = vend[2];
    }
    model = EF(pe, PE_MODEL, byte *);
    if (!model || EF(model, MOD_TYPE, int) != 0 || !EF(model, MOD_NODES, byte *))
        return 0;
    surf = SurfaceAtPoint(model, EF(model, MOD_NODES, byte *) + firstnode * 0x34, start_l, end_l);
    if (!surf)
        return 0;
    return EF(EF(surf, 0x2C, byte *), 0x24, const char *);   /* surf->texinfo->texture->name */
}
