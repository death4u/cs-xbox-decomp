/* sv_user_c2.c: the messages of the clients (sv_user.c, decompiled from default.xbe).  Their movement: sv_pmove_c2.c */
#include "sv_user_c2.h"
/* the bit reader (common.c) */
typedef struct {
    int nMsgReadCount;
    sizebuf_t *pbuf;
    int nBitFieldReadStartByte, nBytesRead, nCurInputBit;
    byte *pInByte;
} bf_read_t;
GLOBAL(bf_read_t, bfread);                       /* 42FFF8 */
GLOBAL(int, g_balreadyfoundmove);                /* 551F90: one move per packet */
GLOBAL(int, g_551F94);                       /* 551F94 */
GLOBAL(sizebuf_t, cls_netchan_message);          /* 781344 */
enum { svc_voicedata = 53 };
#define MAX_VOICE_CLIENTS 17

/* MSG_ReadByte, MSG_ReadShort, MSG_ReadBuf as the compiler inlines them */
static inline int MSG_ReadByte_inl(void)
{
    if (msg_readcount + 1 > net_message.cursize) {
        msg_badread = TRUE;
        return -1;
    }
    return net_message.data[msg_readcount++];
}
static inline int MSG_ReadShort_inl(void)
{
    int c;
    if (msg_readcount + 2 > net_message.cursize) {
        msg_badread = TRUE;
        return -1;
    }
    c = (short)(net_message.data[msg_readcount] | net_message.data[msg_readcount + 1] << 8);
    msg_readcount += 2;
    return c;
}
static inline void MSG_ReadBuf_inl(int size, void *buf)
{
    if (msg_readcount + size > net_message.cursize) {
        msg_badread = TRUE;
        return;
    }
    memcpy(buf, &net_message.data[msg_readcount], size);
    msg_readcount += size;
}
static inline void MSG_StartBitReading_inl(sizebuf_t *buf)
{
    bfread.nCurInputBit = 0;
    bfread.nBytesRead = 0;
    bfread.nBitFieldReadStartByte = msg_readcount;
    bfread.pbuf = buf;
    bfread.pInByte = buf->data + msg_readcount;
    bfread.nMsgReadCount = msg_readcount + 1;
    if (msg_readcount + 1 > buf->cursize) msg_badread = TRUE;
}
static inline void MSG_EndBitReading_inl(sizebuf_t *buf)
{
    if (bfread.nMsgReadCount > buf->cursize) msg_badread = TRUE;
    msg_readcount = bfread.nMsgReadCount;
    bfread.nBitFieldReadStartByte = 0;
    bfread.nCurInputBit = 0;
    bfread.nBytesRead = 0;
    bfread.pInByte = NULL;
    bfread.pbuf = NULL;
}

/* ---- files that must be the same on the client */
/* 0A8650: SV_FileInConsistencyList */
qboolean SV_FileInConsistencyList(const char *filename, consistency_t **ppconsist)
{
    for (int i = 0; sv.consistency_list[i].filename; i++)
        if (!Q_strcasecmp(filename, sv.consistency_list[i].filename)) {
            if (ppconsist) *ppconsist = &sv.consistency_list[i];
            return TRUE;
        }
    return FALSE;
}

/* 0A8710: SV_TransferConsistencyInfo (checksums and bounds into the resource list; returns the number of files) */
int SV_TransferConsistencyInfo(void)
{
    int total = 0;
    for (int i = 0; i < sv.num_resources; i++) {
        resource_t *r = &sv.resourcelist[i];
        consistency_t *pc;
        char filename[260];
        if ((r->ucFlags & RES_CHECKFILE) || !SV_FileInConsistencyList(r->szFileName, &pc)) continue;
        r->ucFlags |= RES_CHECKFILE;
        if (r->type == t_sound) _snprintf(filename, sizeof(filename), "sound/%s", r->szFileName);
        else Q_strncpy(filename, r->szFileName, sizeof(filename));
        MD5_Hash_File(r->rgucMD5_hash, filename, FALSE, FALSE);
        if (r->type == t_model) {
            vec3_t mins, maxs;
            if (pc->check_type == force_model_samebounds) {
                if (!R_GetStudioBounds(filename, mins, maxs)) {
                    Host_Error("Server unable to get bounds for %s\n", filename);
                    return 0;
                }
                memcpy(&r->rguc_reserved[1], mins, sizeof(vec3_t));
                memcpy(&r->rguc_reserved[13], maxs, sizeof(vec3_t));
                r->rguc_reserved[0] = pc->check_type;
                COM_Munge(r->rguc_reserved, 32, svs.spawncount);
            } else if (pc->check_type == force_model_specifybounds || pc->check_type == force_model_specifybounds_if_avail) {
                memcpy(&r->rguc_reserved[1], pc->mins, sizeof(vec3_t));
                memcpy(&r->rguc_reserved[13], pc->maxs, sizeof(vec3_t));
                r->rguc_reserved[0] = pc->check_type;
                COM_Munge(r->rguc_reserved, 32, svs.spawncount);
            }
        }
        total++;
    }
    return total;
}

/* 0A8900: SV_SendConsistencyList (which of the resources the client must check) */
void SV_SendConsistencyList(void)
{
    int lastcheck = 0;
    host_client->has_force_unmodified = FALSE;
    if (svs.maxclients == 1 || mp_consistency.value == 0 || !sv.num_consistency || host_client->proxy) {
        MSG_WriteBits(0, 1);
        return;
    }
    host_client->has_force_unmodified = TRUE;
    MSG_WriteBits(1, 1);
    for (int i = 0; i < sv.num_resources; i++) {
        if (!(sv.resourcelist[i].ucFlags & RES_CHECKFILE)) continue;
        MSG_WriteBits(1, 1);
        if (i - lastcheck < 32) {
            MSG_WriteBits(1, 1);
            MSG_WriteBits(i - lastcheck, 5);
        } else {
            MSG_WriteBits(0, 1);
            MSG_WriteBits(i, 10);
        }
        lastcheck = i;
    }
    MSG_WriteBits(0, 1);
}

/* the client's model is not larger than allowed */
static qboolean BoundsAllowed(const float *mins, const float *maxs, const float *allowedMins, const float *allowedMaxs)
{
    for (int i = 0; i < 3; i++)
        if (mins[i] < allowedMins[i] || maxs[i] > allowedMaxs[i]) return FALSE;
    return TRUE;
}

/* 0A80E0: SV_ParseConsistencyResponse */
void SV_ParseConsistencyResponse(client_t *pSenderClient)
{
    static const byte nullbuffer[32];
    int length, c = 0, ret = 0, i;               /* ret: number of the bad file + 1, -1: garbage */
    length = MSG_ReadShort_inl();
    COM_UnMunge(&net_message.data[msg_readcount], length, svs.spawncount);
    MSG_StartBitReading_inl(&net_message);
    while (MSG_ReadBits(1)) {
        int idx = MSG_ReadBits(12);
        resource_t *r;
        byte resbuffer[32];
        if (idx < 0 || idx >= sv.num_resources || !(sv.resourcelist[idx].ucFlags & RES_CHECKFILE)) {
            ret = -1;
            break;
        }
        r = &sv.resourcelist[idx];
        memcpy(resbuffer, r->rguc_reserved, 32);
        for (i = 0; i < 32 && resbuffer[i] == nullbuffer[i]; i++) ;
        if (i == 32) {
            if (MSG_ReadBits(32) != *(int *)r->rgucMD5_hash) ret = idx + 1;
        } else {
            vec3_t mins, maxs, cmins, cmaxs;
            qboolean ok = TRUE;
            for (i = 0; i < 12; i++) ((byte *)mins)[i] = MSG_ReadBits(8);
            for (i = 0; i < 12; i++) ((byte *)maxs)[i] = MSG_ReadBits(8);
            memcpy(resbuffer, r->rguc_reserved, 32);
            COM_UnMunge(resbuffer, 32, svs.spawncount);
            memcpy(cmins, &resbuffer[1], sizeof(vec3_t));
            memcpy(cmaxs, &resbuffer[13], sizeof(vec3_t));
            switch (resbuffer[0]) {
            case force_model_samebounds: ok = VectorCompare(mins, cmins) && VectorCompare(maxs, cmaxs); break;
            case force_model_specifybounds: ok = BoundsAllowed(mins, maxs, cmins, cmaxs); break;
            case force_model_specifybounds_if_avail:      /* all -1: the client does not have the file */
                if (mins[0] != -1.0 || mins[1] != -1.0 || mins[2] != -1.0 || maxs[0] != -1.0 || maxs[1] != -1.0 || maxs[2] != -1.0)
                    ok = BoundsAllowed(mins, maxs, cmins, cmaxs);
                break;
            default:
                msg_badread = TRUE;
                ok = FALSE;
            }
            if (!ok) ret = idx + 1;
        }
        if (msg_badread) break;
        c++;
    }
    MSG_EndBitReading_inl(&net_message);
    if (ret < 0 || c != sv.num_consistency) {
        msg_badread = TRUE;
        Con_Printf("SV_ParseConsistencyResponse:  %s:%s sent bad file data\n", host_client->name, NET_AdrToString(host_client->netchan.remote_address));
        SV_DropClient(host_client, FALSE, "Bad file data");
        return;
    }
    if (ret > 0) {
        char dropmessage[256];
        dropmessage[0] = 0;
        if (gEntityInterface.pfnInconsistentFile(host_client->edict, sv.resourcelist[ret - 1].szFileName, dropmessage)) {
            if (strlen_(dropmessage) > 0) SV_ClientPrintf("%s", dropmessage);
            SV_DropClient(host_client, FALSE, "Bad file %s", dropmessage);
        }
        return;
    }
    host_client->has_force_unmodified = FALSE;
}

/* ---- */
/* 0A9440: SV_ForceFullClientsUpdate (all players' data for this client) */
void SV_ForceFullClientsUpdate(void)
{
    byte data[4896];
    sizebuf_t msg;
    netchan_t *chan;
    memset(&msg, 0, sizeof(msg));
    msg.buffername = "Force Update";
    msg.data = data;
    msg.maxsize = sizeof(data);
    msg.cursize = 0;
    for (int i = 0; i < svs.maxclients; i++) {
        client_t *cl = &svs.clients[i];
        if (cl == host_client || CLIENT_IN_USE(cl)) SV_FullClientUpdate(cl, &msg);
    }
    chan = &host_client->netchan;
    if (chan->message.cursize > 0) {
        Netchan_CreateFragments_(chan, &chan->message);
        chan->message.cursize = 0;
    }
    Netchan_CreateFragments_(chan, &msg);
    Netchan_FragSend(&host_client->netchan);
}

/* 0AA680: SV_ValidateClientCommand (one of the engine's own commands, not the game's) */
int SV_ValidateClientCommand(char *pszCommand)
{
    static const char *const clcommands[] = { "status", "god", "notarget", "fly", "name", "noclip", "kill", "pause", "spawn", "new", "sendres", "dropclient",
        "kick", "ping", "dlfile", "nextdl", "setinfo", "showinfo", "sendents", "fullupdate", "setpause", "unpause", "setheadnumber", NULL };
    eng_COM_Parse(pszCommand);
    for (int i = 0; clcommands[i]; i++)
        if (!Q_strcasecmp(eng_com_token, clcommands[i])) return 1;
    return 0;
}

/* 0AA700: SV_CalcLatency (the average ping of the last frames; 0 if it varies too much for lag compensation) */
xreal SV_CalcLatency(client_t *cl)
{
    xreal latency = 0, maxping = -9999.0;
    float minping = 9999.0f;
    int i, count = 0, samples = (int)sv_unlagsamples.value, last = cl->netchan.incoming_acknowledged + SV_UPDATE_BACKUP * 64;
    if (samples < 1) samples = 1;
    if (samples >= (SV_UPDATE_BACKUP > 16 ? 16 : SV_UPDATE_BACKUP)) samples = SV_UPDATE_BACKUP > 16 ? 16 : SV_UPDATE_BACKUP;
    for (i = 0; i < samples; i++) {
        client_frame_t *frame = &cl->frames[(last - i) % SV_UPDATE_BACKUP];
        if (frame->ping_time > 0) {
            count++;
            latency += frame->ping_time;
        }
    }
    if (!count) return 0;
    latency /= count;
    for (i = 0; i < (SV_UPDATE_BACKUP > 4 ? 4 : SV_UPDATE_BACKUP); i++) {
        client_frame_t *frame = &cl->frames[(last - i) % SV_UPDATE_BACKUP];
        if (frame->ping_time > 0) {
            if (frame->ping_time < minping) minping = frame->ping_time;
            if (maxping < frame->ping_time) maxping = frame->ping_time;
        }
    }
    if (maxping < minping || fabs_x(maxping - minping) <= 0.2) return latency;
    return 0;
}

/* ---- the messages */
/* 0AB4E0: SV_ParseStringCommand */
void SV_ParseStringCommand(client_t *pSenderClient)
{
    char *s = MSG_ReadString();
    int ret = SV_ValidateClientCommand(s);
    if (ret == 1) {
        Cmd_ExecuteString(s, src_client);
    } else if (ret == 2) {
        Cbuf_InsertText(s);
    } else {
        if (strlen_(s) > 127) s[127] = 0;
        Cmd_TokenizeString(s);
        gEntityInterface.pfnClientCommand(pSenderClient->edict);
    }
}

/* 0AB550: SV_ParseDelta (the frame that the client wants deltas from) */
void SV_ParseDelta(client_t *pSenderClient) { host_client->delta_sequence = MSG_ReadByte_inl(); }

/* 0AB5A0: SV_EstablishTimeBase (the time at which the first of the commands runs) */
void SV_EstablishTimeBase(client_t *cl, usercmd_t *cmds, int dropped, int numbackup, int numcmds)
{
    xreal runcmd_time = 0;
    int i;
    if (dropped < CMD_MAXBACKUP) {
        for (; dropped > numbackup; dropped--) runcmd_time += cl->lastcmd.msec * 0.001;
        for (; dropped > 0; dropped--) runcmd_time += cmds[dropped + numcmds - 1].msec * 0.001;
    }
    for (i = numcmds - 1; i >= 0; i--) runcmd_time += cmds[i].msec * 0.001;
    cl->svtimebase = (xreal)host_frametime + sv.time - runcmd_time;
}

/* 0AB710: SV_ParseMove */
void SV_ParseMove(client_t *pSenderClient)
{
    client_frame_t *frame;
    usercmd_t nullcmd, *from = &nullcmd, cmds[CMD_MAXBACKUP + 6];
    int i, placeholder, mlen, cbchecksum, packetLossByte, numbackup, numcmds, totalcmds;
    float packet_loss;
    edict_t *player;
    g_551F94++;
    if (g_balreadyfoundmove) {
        msg_badread = TRUE;
        return;
    }
    g_balreadyfoundmove = TRUE;
    frame = &host_client->frames[host_client->netchan.incoming_acknowledged % SV_UPDATE_BACKUP];
    memset(&nullcmd, 0, sizeof(nullcmd));
    placeholder = msg_readcount + 1;
    mlen = MSG_ReadByte_inl();
    cbchecksum = MSG_ReadByte_inl();
    COM_UnMunge(&net_message.data[placeholder + 1], mlen, host_client->netchan.incoming_sequence);
    packetLossByte = MSG_ReadByte_inl();
    packet_loss = packetLossByte & ~0x80;
    pSenderClient->m_bLoopback = packetLossByte >> 7 & 1;
    numbackup = MSG_ReadByte_inl();
    numcmds = MSG_ReadByte_inl();
    totalcmds = numcmds + numbackup;
    net_drop += 1 - numcmds;
    if (totalcmds < 0 || totalcmds >= CMD_MAXBACKUP + 5) {
        Con_Printf("SV_ReadClientMessage: too many cmds %i sent for %s/%s\n", totalcmds, host_client->name, NET_AdrToString(host_client->netchan.remote_address));
        SV_DropClient(host_client, FALSE, "CMD_MAXBACKUP hit");
        msg_badread = TRUE;
        return;
    }
    for (i = totalcmds - 1; i >= 0; i--) {
        MSG_ReadUsercmd(&cmds[i], from);
        from = &cmds[i];
    }
    if (!sv.active || (!host_client->active && !host_client->spawned)) return;
    if (msg_badread) {
        Con_Printf("Client %s:%s sent a bogus command packet\n", host_client->name, NET_AdrToString(host_client->netchan.remote_address));
        return;
    }
    if (COM_BlockSequenceCRCByte(&net_message.data[placeholder + 1], msg_readcount - placeholder - 1, host_client->netchan.incoming_sequence) != (byte)cbchecksum) {
        NET_AdrToString(host_client->netchan.remote_address);     /* for a message that is gone */
        msg_badread = TRUE;
        return;
    }
    host_client->packet_loss = packet_loss;
    player = sv_player;
    if (!sv.paused && (svs.maxclients > 1 || !key_dest_menu) && !(player->v.flags & FL_FROZEN)) {
        VectorCopy(cmds[0].viewangles, player->v.v_angle);
    } else {                                     /* nobody moves */
        for (i = 0; i < numcmds; i++) {
            cmds[i].msec = 0;
            cmds[i].forwardmove = 0;
            cmds[i].sidemove = 0;
            cmds[i].upmove = 0;
            cmds[i].buttons = 0;
            if (player->v.flags & FL_FROZEN) cmds[i].impulse = 0;
            VectorCopy(player->v.v_angle, cmds[i].viewangles);
        }
        net_drop = 0;
    }
    player->v.button = cmds[0].buttons;
    player->v.light_level = cmds[0].lightlevel;
    SV_EstablishTimeBase(host_client, cmds, net_drop, numbackup, numcmds);
    if (net_drop < CMD_MAXBACKUP) {              /* run the lost commands again */
        while (net_drop > numbackup) {
            SV_RunCmd(&host_client->lastcmd, 0);
            net_drop--;
        }
        while (net_drop > 0) {
            i = numcmds - 1 + net_drop;
            SV_RunCmd(&cmds[i], host_client->netchan.incoming_sequence - i);
            net_drop--;
        }
    }
    for (i = numcmds - 1; i >= 0; i--) SV_RunCmd(&cmds[i], host_client->netchan.incoming_sequence - i);
    host_client->lastcmd = cmds[0];
    {
        xreal ping = frame->ping_time - host_client->lastcmd.msec * 0.0005;
        frame->ping_time = ping;                 /* minus half a frame of the client */
        if (ping < 0.0) frame->ping_time = 0;
    }
    if (sv_player->v.animtime > (xreal)host_frametime + sv.time) sv_player->v.animtime = (xreal)host_frametime + sv.time;
}

/* 0ABCC0: SV_ParseVoiceData (hands the voice packet of a client to those who listen) */
void SV_ParseVoiceData(client_t *pClient)
{
    byte chReceived[4096];
    int iClient = pClient - svs.clients, nDataLength;
    if (msg_readcount + 2 > net_message.cursize) {
        msg_badread = TRUE;
        Host_Error("SV_ParseVoiceData: invalid incoming packet.\n");
        return;
    }
    nDataLength = MSG_ReadShort_inl();
    if ((unsigned int)nDataLength > sizeof(chReceived)) {
        Host_Error("SV_ParseVoiceData: invalid incoming packet.\n");
        return;
    }
    MSG_ReadBuf_inl(nDataLength, chReceived);
    if (sv_voiceenable.value == 0) return;
    for (int i = 0; i < MAX_VOICE_CLIENTS; i++) {    /* sic: always all 17 */
        client_t *pDestClient = &svs.clients[i];
        qboolean bLocal = pDestClient == pClient;
        int nSendLength = nDataLength;
        if (!(pClient->m_VoiceStreams[i >> 5] & 1u << (i & 31)) && !bLocal) continue;
        if (!pDestClient->active && !pDestClient->connected && !bLocal) continue;
        if (bLocal && !pDestClient->m_bLoopback) nSendLength = 0;   /* the speaker only hears that the server got it */
        if (pDestClient->datagram.cursize + 6 + nDataLength >= pDestClient->datagram.maxsize) continue;
        MSG_WriteByte(&pDestClient->datagram, svc_voicedata);
        MSG_WriteByte(&pDestClient->datagram, iClient);
        MSG_WriteShort(&pDestClient->datagram, nSendLength);
        SZ_Write(&pDestClient->datagram, chReceived, nSendLength);
    }
}

typedef struct { byte opcode; const char *pszname; void (*pfnParse)(client_t *cl); } clc_func_t;
static const clc_func_t sv_clcfuncs[] = {
    { 0, "clc_bad", NULL }, { 1, "clc_nop", NULL }, { 2, "clc_move", SV_ParseMove }, { 3, "clc_stringcmd", SV_ParseStringCommand },
    { 4, "clc_delta", SV_ParseDelta }, { 5, "clc_resourcelist", SV_ParseResourceList }, { 6, "clc_tmove", NULL },
    { 7, "clc_fileconsistency", SV_ParseConsistencyResponse }, { 8, "clc_voicedata", SV_ParseVoiceData }, { 0xFF, "End of List", NULL }
};

/* 0ABEC0: SV_ExecuteClientMessage */
void SV_ExecuteClientMessage(client_t *cl)
{
    client_frame_t *frame = &cl->frames[cl->netchan.incoming_acknowledged % SV_UPDATE_BACKUP];
    g_balreadyfoundmove = FALSE;
    frame->ping_time = (xreal)realtime - frame->senttime - cl->next_messageinterval;
    if (frame->senttime == 0) frame->ping_time = 0;
    if ((xreal)realtime - cl->connection_started < 2.0 && frame->ping_time > 0.0) frame->ping_time = 0;
    cl->latency = SV_CalcLatency(cl);
    host_client = cl;
    sv_player = host_client->edict;
    cl->delta_sequence = -1;
    pmove = &g_svmove;
    for (;;) {
        int c;
        if (msg_badread) {
            Con_Printf("SV_ReadClientMessage: badread\n");
            SV_DropClient(cl, FALSE, "Bad parse in client command");
            return;
        }
        do {
            c = MSG_ReadByte_inl();
            if (c == -1) return;
            if (c < 0 || c > 9) {
                Con_Printf("SV_ReadClientMessage: unknown command char (%d)\n", c);
                SV_DropClient(cl, FALSE, "Bad command character in client command");
                return;
            }
        } while (!sv_clcfuncs[c].pfnParse);
        sv_clcfuncs[c].pfnParse(cl);
    }
}

/* ---- console commands (of a client, or passed on to the server) */
/* 0AC000: SV_ShowServerinfo_f */
void SV_ShowServerinfo_f(void)
{
    if (cmd_source == src_command) Cmd_ForwardToServerInternal(&cls_netchan_message);
    else Info_Print(serverinfo);
}

/* 0AC020: SV_SendEnts_f (the client is ready for entities) */
void SV_SendEnts_f(void)
{
    if (cmd_source == src_command) {
        Cmd_ForwardToServerInternal(&cls_netchan_message);
        return;
    }
    if (host_client->active && host_client->spawned && host_client->connected) host_client->fully_connected = TRUE;
}

/* 0AC060: SV_FullUpdate_f */
void SV_FullUpdate_f(void)
{
    if (cmd_source == src_command) {
        Cmd_ForwardToServerInternal(&cls_netchan_message);
        return;
    }
    SV_ForceFullClientsUpdate();
    gEntityInterface.pfnClientCommand(sv_player);
}

/* 0AC3B0: Voice_GetClientListening (engine function of the game DLL: does one hear the other?) */
qboolean Voice_GetClientListening(int iReceiver, int iSender)
{
    iReceiver--;
    iSender--;
    if (iReceiver < 0 || iReceiver >= svs.maxclients || iSender < 0 || iSender >= svs.maxclients) return FALSE;
    return (svs.clients[iSender].m_VoiceStreams[iReceiver >> 5] != 0) & 1 << (iReceiver & 31);   /* sic: only right for the first receiver */
}

/* 0AC410: Voice_SetClientListening */
qboolean Voice_SetClientListening(int iReceiver, int iSender, qboolean bListen)
{
    iReceiver--;
    iSender--;
    if (iReceiver < 0 || iReceiver >= svs.maxclients || iSender < 0 || iSender >= svs.maxclients) return FALSE;
    if (bListen) svs.clients[iSender].m_VoiceStreams[iReceiver >> 5] |= 1u << (iReceiver & 31);
    else svs.clients[iSender].m_VoiceStreams[iReceiver >> 5] &= ~(1u << (iReceiver & 31));
    return TRUE;
}
