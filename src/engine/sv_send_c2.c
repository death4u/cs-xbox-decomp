/* sv_send_c2.c - what the server sends to its clients (GoldSrc sv_main.c): the messages of a new connection, client data, packet
 * entities, events, pings and the per-frame messages.  096500-098200, 09C900-09E6C0. */
#include "server_c2.h"
#define PROTOCOL_VERSION 46

typedef struct movevars_s {
    float gravity, stopspeed, maxspeed, spectatormaxspeed, accelerate, airaccelerate, wateraccelerate, friction;
    float edgefriction, waterfriction, entgravity, bounce, stepsize, maxvelocity, zmax, waveHeight;
    int footsteps;                          /* 40 */
    char skyName[32];
    float rollangle, rollspeed;
    float skycolor_r, skycolor_g, skycolor_b;
    float skyvec_x, skyvec_y, skyvec_z;
} movevars_t;
_Static_assert(sizeof(movevars_t) == 0x84, "movevars_t");
GLOBAL(movevars_t, movevars);               /* 6A9500 */
GLOBAL(cvar_t, sv_gravity); GLOBAL(cvar_t, sv_stopspeed); GLOBAL(cvar_t, sv_maxspeed); GLOBAL(cvar_t, sv_spectatormaxspeed); GLOBAL(cvar_t, sv_accelerate);
GLOBAL(cvar_t, sv_airaccelerate); GLOBAL(cvar_t, sv_wateraccelerate); GLOBAL(cvar_t, sv_friction); GLOBAL(cvar_t, sv_edgefriction); GLOBAL(cvar_t, sv_waterfriction);
GLOBAL(cvar_t, sv_bounce); GLOBAL(cvar_t, sv_stepsize); GLOBAL(cvar_t, sv_maxvelocity); GLOBAL(cvar_t, sv_zmax); GLOBAL(cvar_t, sv_wateramp); GLOBAL(cvar_t, sv_footsteps);
GLOBAL(cvar_t, sv_rollangle); GLOBAL(cvar_t, sv_rollspeed); GLOBAL(cvar_t, sv_skyname); GLOBAL(cvar_t, sv_skycolor_r); GLOBAL(cvar_t, sv_skycolor_g); GLOBAL(cvar_t, sv_skycolor_b);
GLOBAL(cvar_t, sv_skyvec_x); GLOBAL(cvar_t, sv_skyvec_y); GLOBAL(cvar_t, sv_skyvec_z);

/* 096500: SV_WriteMovevarsToClient */
void SV_WriteMovevarsToClient(sizebuf_t *message)
{
    MSG_WriteByte(message, svc_newmovevars);
    MSG_WriteFloat(message, movevars.gravity);
    MSG_WriteFloat(message, movevars.stopspeed);
    MSG_WriteFloat(message, movevars.maxspeed);
    MSG_WriteFloat(message, movevars.spectatormaxspeed);
    MSG_WriteFloat(message, movevars.accelerate);
    MSG_WriteFloat(message, movevars.airaccelerate);
    MSG_WriteFloat(message, movevars.wateraccelerate);
    MSG_WriteFloat(message, movevars.friction);
    MSG_WriteFloat(message, movevars.edgefriction);
    MSG_WriteFloat(message, movevars.waterfriction);
    MSG_WriteFloat(message, movevars.entgravity);
    MSG_WriteFloat(message, movevars.bounce);
    MSG_WriteFloat(message, movevars.stepsize);
    MSG_WriteFloat(message, movevars.maxvelocity);
    MSG_WriteFloat(message, movevars.zmax);
    MSG_WriteFloat(message, movevars.waveHeight);
    MSG_WriteByte(message, movevars.footsteps != 0);
    MSG_WriteFloat(message, movevars.rollangle);
    MSG_WriteFloat(message, movevars.rollspeed);
    MSG_WriteFloat(message, movevars.skycolor_r);
    MSG_WriteFloat(message, movevars.skycolor_g);
    MSG_WriteFloat(message, movevars.skycolor_b);
    MSG_WriteFloat(message, movevars.skyvec_x);
    MSG_WriteFloat(message, movevars.skyvec_y);
    MSG_WriteFloat(message, movevars.skyvec_z);
    MSG_WriteString(message, movevars.skyName);
}

/* 096980: SV_WriteDeltaDescriptionsToClient: the delta tables themselves, as deltas against an empty field description */
void SV_WriteDeltaDescriptionsToClient(sizebuf_t *msg)
{
    delta_description_t nulldesc;
    delta_info_t *p;
    int i, count;
    memset(&nulldesc, 0, sizeof(nulldesc));
    for (p = g_sv_delta; p; p = p->next) {
        MSG_WriteByte(msg, svc_deltadescription);
        MSG_WriteString(msg, p->name);
        count = p->delta->fieldCount;
        MSG_StartBitWriting(msg);
        MSG_WriteBits(count, 16);
        for (i = 0; i < count; i++) DELTA_WriteDelta_inl(&nulldesc, &p->delta->pdd[i], 1, &g_MetaDelta, 0);
        MSG_EndBitWriting_inl();
    }
}

/* 096C30: SV_SetMoveVars */
void SV_SetMoveVars(void)
{
    movevars.gravity = sv_gravity.value;
    movevars.stopspeed = sv_stopspeed.value;
    movevars.maxspeed = sv_maxspeed.value;
    movevars.spectatormaxspeed = sv_spectatormaxspeed.value;
    movevars.accelerate = sv_accelerate.value;
    movevars.airaccelerate = sv_airaccelerate.value;
    movevars.wateraccelerate = sv_wateraccelerate.value;
    movevars.friction = sv_friction.value;
    movevars.edgefriction = sv_edgefriction.value;
    movevars.waterfriction = sv_waterfriction.value;
    movevars.entgravity = 1.0f;
    movevars.bounce = sv_bounce.value;
    movevars.stepsize = sv_stepsize.value;
    movevars.maxvelocity = sv_maxvelocity.value;
    movevars.zmax = sv_zmax.value;
    movevars.waveHeight = sv_wateramp.value;
    movevars.footsteps = Q_ftol(sv_footsteps.value);
    movevars.rollangle = sv_rollangle.value;
    movevars.rollspeed = sv_rollspeed.value;
    movevars.skycolor_r = sv_skycolor_r.value;
    movevars.skycolor_g = sv_skycolor_g.value;
    movevars.skycolor_b = sv_skycolor_b.value;
    movevars.skyvec_x = sv_skyvec_x.value;
    movevars.skyvec_y = sv_skyvec_y.value;
    movevars.skyvec_z = sv_skyvec_z.value;
    Q_strncpy(movevars.skyName, sv_skyname.string, sizeof(movevars.skyName));
}

/* 096DA0: SV_QueryMovevarsChanged: tells the clients when a movement cvar changes */
void SV_QueryMovevarsChanged(void)
{
    client_t *cl;
    int i;
    if (movevars.maxspeed == sv_maxspeed.value && movevars.gravity == sv_gravity.value && movevars.stopspeed == sv_stopspeed.value
        && movevars.spectatormaxspeed == sv_spectatormaxspeed.value && movevars.accelerate == sv_accelerate.value
        && movevars.airaccelerate == sv_airaccelerate.value && movevars.wateraccelerate == sv_wateraccelerate.value
        && movevars.friction == sv_friction.value && movevars.edgefriction == sv_edgefriction.value
        && movevars.waterfriction == sv_waterfriction.value && movevars.entgravity == 1.0 && movevars.bounce == sv_bounce.value
        && movevars.stepsize == sv_stepsize.value && movevars.maxvelocity == sv_maxvelocity.value && movevars.zmax == sv_zmax.value
        && movevars.waveHeight == sv_wateramp.value && movevars.footsteps == sv_footsteps.value && movevars.rollangle == sv_rollangle.value
        && movevars.rollspeed == sv_rollspeed.value && movevars.skycolor_r == sv_skycolor_r.value && movevars.skycolor_g == sv_skycolor_g.value
        && movevars.skycolor_b == sv_skycolor_b.value && movevars.skyvec_x == sv_skyvec_x.value && movevars.skyvec_y == sv_skyvec_y.value
        && movevars.skyvec_z == sv_skyvec_z.value && !Q_strcmp(sv_skyname.string, movevars.skyName))
        return;
    SV_SetMoveVars();
    for (i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++)
        if (!cl->fakeclient && CLIENT_IN_USE(cl)) SV_WriteMovevarsToClient(&cl->netchan.message);
}

GLOBAL(cvar_t, developer);                  /* 377DC0 */
GLOBAL(cvar_t, deathmatch);                 /* 377DFC */
GLOBAL(cvar_t, coop);                       /* 377E10 */
GLOBAL(int, g_bSecureServer);               /* 636DC8: (anti-cheat module of the PC game) */
GLOBAL(byte, g_secureModuleHash[16]);       /* 636D80 */
GLOBAL(int, g_secureModuleSize);            /* 5E6444 */
GLOBAL(int, allow_cheats);                  /* 638198 */
GLOBAL(char, com_clientfallback[]);         /* 748300 */
typedef void (*memhook_t)(void **p);
GLOBAL(memhook_t, g_pfnFreeFileHook);       /* 378604: an empty function */
void COM_Munge3(byte *data, int len, int seq);              /* 040430 (eax = len) */

/* 097060: SV_SendServerinfo: the first message of a new connection */
void SV_SendServerinfo(sizebuf_t *msg, client_t *client)
{
    char message[2048];
    int playernum, len;
    unsigned int mungebuffer;
    byte *buf;
    if (developer.value != 0.0f || svs.maxclients > 1) {
        MSG_WriteByte(msg, svc_print);
        _snprintf(message, sizeof(message), "%c\nBUILD %d SERVER (%i CRC)\nServer # %i\n", 2, build_number(), 0, svs.spawncount);
        MSG_WriteString(msg, message);
    }
    MSG_WriteByte(msg, svc_serverinfo);
    MSG_WriteLong(msg, PROTOCOL_VERSION);
    MSG_WriteLong(msg, svs.spawncount);
    playernum = NUM_FOR_EDICT_inl(client->edict) - 1;
    mungebuffer = sv.worldmapCRC;
    COM_Munge3((byte *)&mungebuffer, sizeof(mungebuffer), (-1 - playernum) & 0xFF);
    MSG_WriteLong(msg, mungebuffer);
    MSG_WriteBuf(msg, sv.clientdllmd5, sizeof(sv.clientdllmd5));
    MSG_WriteByte(msg, svs.maxclients);
    MSG_WriteByte(msg, playernum);
    if (coop.value == 0.0f && deathmatch.value != 0.0f) MSG_WriteByte(msg, 1);
    else MSG_WriteByte(msg, 0);
    COM_FileBase(com_gamedir, message);
    MSG_WriteString(msg, message);
    MSG_WriteString(msg, Cvar_VariableString_inl("hostname"));
    MSG_WriteString(msg, sv.modelname);
    buf = COM_LoadFileForMe("mapcycle.txt", &len);
    if (buf && len) {
        void *p;
        MSG_WriteString(msg, (char *)buf);
        p = buf;
        g_pfnFreeFileHook(&p);
        if (p) free(p);
    } else
        MSG_WriteString(msg, "mapcycle failure");
    MSG_WriteByte(msg, g_bSecureServer);
    if (g_bSecureServer) {
        MSG_WriteByte(msg, 4);
        MSG_WriteBuf(msg, &g_secureModuleSize, 4);
        MSG_WriteBuf(msg, g_secureModuleHash, 16);
    }
    MSG_WriteByte(msg, svc_sendextrainfo);
    MSG_WriteString(msg, com_clientfallback);
    MSG_WriteByte(msg, allow_cheats);
    SV_WriteDeltaDescriptionsToClient(msg);
    SV_SetMoveVars();
    SV_WriteMovevarsToClient(msg);
    MSG_WriteByte(msg, svc_cdtrack);
    MSG_WriteByte(msg, gGlobalVariables.cdAudioTrack);
    MSG_WriteByte(msg, gGlobalVariables.cdAudioTrack);
    MSG_WriteByte(msg, svc_setview);
    MSG_WriteShort(msg, NUM_FOR_EDICT_inl(client->edict));
    client->spawned = 0;
    client->connected = 1;
    client->fully_connected = 0;
}

/* 097490: SV_SendResources: the files a client needs */
void SV_SendResources(sizebuf_t *msg)
{
    static const byte nullbuffer[32];
    resource_t *r;
    int i, j;
    MSG_WriteByte(msg, svc_resourcerequest);
    MSG_WriteLong(msg, svs.spawncount);
    MSG_WriteLong(msg, 0);
    MSG_WriteByte(msg, svc_resourcelist);
    MSG_StartBitWriting(msg);
    MSG_WriteBits(sv.num_resources, 12);
    for (i = 0, r = sv.resourcelist; i < sv.num_resources; i++, r++) {
        MSG_WriteBits(r->type, 4);
        MSG_WriteBitString(r->szFileName);
        MSG_WriteBits(r->nIndex, 12);
        MSG_WriteBits(r->nDownloadSize, 24);
        MSG_WriteBits(r->ucFlags & (RES_FATALIFMISSING | RES_WASMISSING), 3);
        if (r->ucFlags & RES_CUSTOM) MSG_WriteBitData(r->rgucMD5_hash, sizeof(r->rgucMD5_hash));
        for (j = 0; j < 32; j++)
            if (r->rguc_reserved[j] != nullbuffer[j]) break;
        if (j < 32) {
            MSG_WriteBits(1, 1);
            MSG_WriteBitData(r->rguc_reserved, 32);
        } else
            MSG_WriteBits(0, 1);
    }
    SV_SendConsistencyList();
    MSG_EndBitWriting_inl();
}

/* 0976F0: SV_WriteClientdataToMessage: view angles, then the player's own state and weapons, delta compressed */
void SV_WriteClientdataToMessage(client_t *client, sizebuf_t *msg)
{
    static const weapon_data_t nullweapon;
    clientdata_t baseline;
    weapon_data_t nullweapondata, *from, *to, *fdata, *tdata;
    clientdata_t *f;
    client_frame_t *frame = &client->frames[client->netchan.outgoing_sequence % SV_UPDATE_BACKUP];
    edict_t *ent = client->edict;
    int i;
    memset(&baseline, 0, sizeof(baseline));
    frame->senttime = realtime;
    frame->ping_time = -1.0f;
    if (client->chokecount) {
        MSG_WriteByte(msg, svc_choke);
        client->chokecount = 0;
    }
    if (ent->v.fixangle) {
        if (ent->v.fixangle == 2) {
            MSG_WriteByte(msg, svc_addangle);
            MSG_WriteHiresAngle(msg, ent->v.avelocity[1]);
            ent->v.avelocity[1] = 0;
        } else {
            MSG_WriteByte(msg, svc_setangle);
            MSG_WriteHiresAngle(msg, ent->v.angles[0]);
            MSG_WriteHiresAngle(msg, ent->v.angles[1]);
            MSG_WriteHiresAngle(msg, ent->v.angles[2]);
        }
        ent->v.fixangle = 0;
    }
    memset(&frame->clientdata, 0, sizeof(frame->clientdata));
    gEntityInterface.pfnUpdateClientData(ent, host_client->lw != 0, &frame->clientdata);
    MSG_WriteByte(msg, svc_clientdata);
    if (client->proxy) return;
    MSG_StartBitWriting(msg);
    if (host_client->delta_sequence == -1) {
        f = &baseline;
        MSG_WriteBits(0, 1);
    } else {
        f = &host_client->frames[host_client->delta_sequence % SV_UPDATE_BACKUP].clientdata;
        MSG_WriteBits(1, 1);
        MSG_WriteBits(host_client->delta_sequence, 8);
    }
    DELTA_WriteDelta(f, &frame->clientdata, 1, g_pclientdelta, 0);
    if (host_client->lw) {
        memset(&nullweapondata, 0, sizeof(nullweapondata));
        if (gEntityInterface.pfnGetWeaponData(host_client->edict, frame->weapondata)) {
            /* both lists hold the weapons in the order of their numbers */
            fdata = host_client->frames[host_client->delta_sequence % SV_UPDATE_BACKUP].weapondata;     /* sic: also for -1 */
            tdata = frame->weapondata;
            for (i = 0; i < 32; i++) {
                if (host_client->delta_sequence == -1)
                    from = &nullweapondata;
                else if (fdata - host_client->frames[host_client->delta_sequence % SV_UPDATE_BACKUP].weapondata < MAX_FRAME_WEAPONS && fdata->m_iId <= i) {
                    if (fdata->m_iId == i) from = fdata++;
                    else {
                        from = (weapon_data_t *)&nullweapon;
                        Sys_Error("Badness in the weapon_data_t(fdata) stuff\nCall JCAB\n", 1);
                    }
                } else
                    from = (weapon_data_t *)&nullweapon;
                if (tdata - frame->weapondata < MAX_FRAME_WEAPONS && tdata->m_iId <= i) {
                    if (tdata->m_iId == i) to = tdata++;
                    else {
                        to = (weapon_data_t *)&nullweapon;
                        Sys_Error("Badness in the weapon_data_t(tdata) stuff\nCall JCAB\n", 1);
                    }
                } else
                    to = (weapon_data_t *)&nullweapon;
                if (DELTA_CheckDelta(from, to, g_pweapondelta)) {
                    MSG_WriteBits(1, 1);
                    MSG_WriteBits(i, 5);
                    DELTA_WriteDelta(from, to, 1, g_pweapondelta, 0);
                }
            }
        }
    }
    MSG_WriteBits(0, 1);
    MSG_EndBitWriting_inl();
}

/* SAVERESTOREDATA (hlsdk eiface.h), the fields the engine uses here */
typedef struct { char mapName[32]; char landmarkName[32]; edict_t *pentLandmark; vec3_t vecLandmarkOrigin; } LEVELLIST;
typedef struct {
    int _x00[9];
    int connectionCount;                    /* 24 */
    void *pTable;
    LEVELLIST levelList[16];                /* 2C */
    int fUseLandmark;
    char szLandmarkName[20];
    vec3_t vecLandmarkOffset;
    float time;
    char szCurrentMapName[32];
} SAVERESTOREDATA;
_Static_assert(sizeof(SAVERESTOREDATA) == 0x574, "SAVERESTOREDATA");
GLOBAL(char, szSaveGameDir[260]);           /* 43E110 */
#define FL_PROXY (1 << 20)

/* 097B60: SV_WriteSpawn: puts the player into the game (or continues a saved one) and tells the client the state of the level */
void SV_WriteSpawn(sizebuf_t *msg)
{
    SAVERESTOREDATA SaveData;
    char name[256];
    client_t *cl;
    edict_t *ent;
    int i;
    if (!sv.loadgame) {
        sv.state = SS_LOADING;
        ent = sv_player;
        if (ent->pvPrivateData) {           /* ReleaseEntityDLLFields */
            if (gNewDLLFunctions) gNewDLLFunctions(ent);
            free(ent->pvPrivateData);
        }
        ent = sv_player;
        ent->pvPrivateData = 0;
        memset(&ent->v, 0, sizeof(ent->v)); /* InitEntityDLLFields */
        ent->v.pContainingEntity = ent;
        i = NUM_FOR_EDICT_inl(ent);
        ent = sv_player;
        ent->v.colormap = i;
        ent->v.netname = host_client->name - pr_strings;
        if (host_client->proxy) ent->v.flags |= FL_PROXY;
        gGlobalVariables.time = sv.time;
        gEntityInterface.pfnClientPutInServer(ent);
        sv.state = SS_ACTIVE;
    } else {
        if (host_client->proxy) {
            Con_Printf("ERROR! Spectator mode doesn't work with saved game.\n");
            return;
        }
        sv.paused = 0;
    }
    SZ_Clear_inl(&host_client->netchan.message);
    SZ_Clear_inl(&host_client->datagram);
    MSG_WriteByte(msg, svc_time);
    MSG_WriteFloat(msg, sv.time);
    host_client->sendinfo = 1;
    for (i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++)
        if (cl == host_client || CLIENT_IN_USE(cl)) SV_FullClientUpdate(cl, msg);
    for (i = 0; i < 64; i++) {
        MSG_WriteByte(msg, svc_lightstyle);
        MSG_WriteByte(msg, i);
        MSG_WriteString(msg, sv.lightstyles[i]);
    }
    if (!host_client->proxy) {
        MSG_WriteByte(msg, svc_setangle);
        for (i = 0; i < 2; i++) MSG_WriteHiresAngle(msg, sv_player->v.v_angle[i]);
        MSG_WriteHiresAngle(msg, 0.0f);
        SV_WriteClientdataToMessage(host_client, msg);
        if (sv.loadgame) {
            memset(&SaveData, 0, sizeof(SaveData));
            gGlobalVariables.pSaveData = &SaveData;
            gEntityInterface.pfnParmsChangeLevel();
            MSG_WriteByte(msg, svc_restore);
            memset(szSaveGameDir, 0, sizeof(szSaveGameDir));    /* Host_SaveGameDirectory */
            _snprintf(szSaveGameDir, sizeof(szSaveGameDir), "SAVE/");
            _snprintf(name, sizeof(name), "%s%s.HL2", szSaveGameDir, sv.name);
            COM_FixSlashes(name);
            MSG_WriteString(msg, name);
            MSG_WriteByte(msg, SaveData.connectionCount);
            for (i = 0; i < SaveData.connectionCount; i++) MSG_WriteString(msg, SaveData.levelList[i].mapName);
            sv.loadgame = 0;
            gGlobalVariables.pSaveData = 0;
        }
    }
    MSG_WriteByte(msg, svc_signonnum);
    MSG_WriteByte(msg, 1);
    host_client->active = 1;
    host_client->connecttime = 0.0;
    host_client->ignorecmdtime = 0.0;
    host_client->cmdtime = 0.0;
    host_client->spawned = 1;
    host_client->connected = 1;
    host_client->fully_connected = 0;
}

/* 098120: SV_SendUserReg: the user messages registered since the last time */
void SV_SendUserReg(sizebuf_t *sb)
{
    UserMsg *pMsg;
    for (pMsg = sv_gpNewUserMsgs; pMsg; pMsg = pMsg->next) {
        MSG_WriteByte(sb, svc_newusermsg);
        MSG_WriteByte(sb, pMsg->iMsg);
        MSG_WriteByte(sb, pMsg->iSize);
        MSG_WriteLong(sb, *(int *)&pMsg->szName[0]);
        MSG_WriteLong(sb, *(int *)&pMsg->szName[4]);
        MSG_WriteLong(sb, *(int *)&pMsg->szName[8]);
        MSG_WriteLong(sb, *(int *)&pMsg->szName[12]);
    }
}

/* 09C900: SV_CalcPing: milliseconds, over the last frames (5 for a bot) */
int SV_CalcPing(client_t *cl)
{
    xreal ping = 0;
    int i, count = 0, back;
    if (cl->fakeclient) return 5;
    back = SV_UPDATE_BACKUP / 2;
    if (back >= 16) back = 16;
    for (i = 0; i < back; i++) {
        client_frame_t *frame = &cl->frames[(cl->netchan.incoming_acknowledged + (SV_UPDATE_BACKUP << 6) - i - 1) % SV_UPDATE_BACKUP];
        if (frame->ping_time > 0.0f) {
            ping += frame->ping_time;
            count++;
        }
    }
    if (!count) return 0;
    ping /= count;
    if (ping < 0.0f) ping = 0.0f;
    return Q_ftol(ping * 1000.0f);
}

/* 09CAC0: SV_FullClientUpdate: a player's user info for the others */
void SV_FullClientUpdate(client_t *cl, sizebuf_t *sb)
{
    char info[256];
    byte digest[16];
    MD5Context_t ctx;
    int i = cl - svs.clients;
    Q_strncpy(info, cl->userinfo, sizeof(info));
    Info_RemovePrefixedKeys(info, '_');
    MSG_WriteByte(sb, svc_updateuserinfo);
    MSG_WriteByte(sb, i);
    MSG_WriteLong(sb, cl->userid);
    MSG_WriteString(sb, info);
    MD5Init(&ctx);
    MD5Update(&ctx, (byte *)cl->hashedcdkey, sizeof(cl->hashedcdkey));
    MD5Final(digest, &ctx);
    MSG_WriteBuf(sb, digest, sizeof(digest));
}

/* 09CC20: SV_EmitEvents: the events queued for a client; pack: the entities sent with them */
void SV_EmitEvents(client_t *cl, packet_entities_t *pack, sizebuf_t *msg)
{
    event_args_t nullargs;
    event_info_t *info;
    int ev, i, ev_count = 0, c;
    memset(&nullargs, 0, sizeof(nullargs));
    for (ev = 0; ev < MAX_EVENT_QUEUE; ev++)
        if (cl->events.ei[ev].index) ev_count++;
    if (!ev_count) return;
    if (ev_count > 31) ev_count = 31;
    for (ev = 0; ev < MAX_EVENT_QUEUE; ev++) {
        info = &cl->events.ei[ev];
        if (!info->index) continue;
        for (i = 0; i < pack->num_entities; i++)
            if (pack->entities[i]->state.number == info->entity_index) break;
        if (i < pack->num_entities) {       /* the client knows where the entity is */
            info->packet_index = i;
            info->args.ducking = 0;
            if (!(info->args.flags & FEVENT_ORIGIN)) info->args.origin[0] = info->args.origin[1] = info->args.origin[2] = 0;
            if (!(info->args.flags & FEVENT_ANGLES)) info->args.angles[0] = info->args.angles[1] = info->args.angles[2] = 0;
        } else {
            info->packet_index = pack->num_entities;
            info->args.entindex = info->entity_index;
        }
    }
    MSG_WriteByte(msg, svc_event);
    MSG_StartBitWriting(msg);
    MSG_WriteBits(ev_count, 5);
    for (ev = 0, c = 0; ev < MAX_EVENT_QUEUE; ev++) {
        info = &cl->events.ei[ev];
        if (info->index) {
            if (c < ev_count) {
                MSG_WriteBits(info->index, 10);
                if (info->packet_index == -1)
                    MSG_WriteBits(0, 1);
                else {
                    MSG_WriteBits(1, 1);
                    MSG_WriteBits(info->packet_index, 11);
                    for (i = sizeof(event_args_t) - 1; i >= 0; i--)
                        if (((byte *)&nullargs)[i] != ((byte *)&info->args)[i]) break;
                    if (i >= 0) {
                        MSG_WriteBits(1, 1);
                        DELTA_WriteDelta(&nullargs, &info->args, 1, g_peventdelta, 0);
                    } else
                        MSG_WriteBits(0, 1);
                }
                if (info->fire_time == 0.0)
                    MSG_WriteBits(0, 1);
                else {
                    MSG_WriteBits(1, 1);
                    MSG_WriteBits(Q_ftol((xreal)info->fire_time * 100.0), 16);
                }
            }
            info->index = 0;
            c++;
        }
        info->packet_index = -1;
        info->entity_index = -1;
    }
    MSG_EndBitWriting_inl();
}

GLOBAL(int, fatbytes);                      /* 6399C0 */
GLOBAL(byte, fatpvs[1024]);                 /* 6420C0 */
GLOBAL(int, fatpasbytes);                   /* 637C00 */
GLOBAL(byte, fatpas[1024]);                 /* 636E00 */
GLOBAL(byte *, gPAS);                       /* 5518E8 */
GLOBAL(int, gPVSRowBytes);                  /* 4257F0 */
GLOBAL(byte, mod_novis[1024]);              /* 4253F0 */

/* 09CF10: SV_AddToFatPVS: adds the PVS of all leafs within 8 units of org */
void SV_AddToFatPVS(const float *org, mnode_t *node)
{
    mplane_t *plane;
    byte *pvs;
    xreal d;
    int i;
    while (node->contents >= 0) {
        plane = node->plane;
        d = (xreal)plane->normal[2] * org[2] + (xreal)plane->normal[1] * org[1] + (xreal)plane->normal[0] * org[0] - plane->dist;
        if (d > 8.0f) node = node->children[0];
        else {
            if (d >= -8.0f) SV_AddToFatPVS(org, node->children[0]);
            node = node->children[1];
        }
    }
    if (node->contents != CONTENTS_SOLID) {
        pvs = Mod_LeafPVS((mleaf_t *)node, sv.worldmodel);
        for (i = 0; i < fatbytes; i++) fatpvs[i] |= pvs[i];
    }
}

/* 09CFC0: SV_FatPVS */
byte *SV_FatPVS(const float *org)
{
    fatbytes = (sv.worldmodel->numleafs + 31) >> 3;
    if ((fatbytes & 3) == 0) memset(fatpvs, 0, (sv.worldmodel->numleafs + 31) >> 5 << 2);
    else if (fatbytes > 0) memset(fatpvs, 0, fatbytes);
    SV_AddToFatPVS(org, sv.worldmodel->nodes);
    return fatpvs;
}

/* 09D030: SV_AddToFatPAS */
void SV_AddToFatPAS(const float *org, mnode_t *node)
{
    mplane_t *plane;
    byte *pas;
    xreal d;
    int i;
    while (node->contents >= 0) {
        plane = node->plane;
        d = (xreal)plane->normal[2] * org[2] + (xreal)plane->normal[1] * org[1] + (xreal)plane->normal[0] * org[0] - plane->dist;
        if (d > 8.0f) node = node->children[0];
        else {
            if (d >= -8.0f) SV_AddToFatPAS(org, node->children[0]);
            node = node->children[1];
        }
    }
    if (node->contents != CONTENTS_SOLID) {
        pas = gPAS ? gPAS + ((mleaf_t *)node - sv.worldmodel->leafs) * gPVSRowBytes : mod_novis;   /* CM_LeafPAS */
        for (i = 0; i < fatpasbytes; i++) fatpas[i] |= pas[i];
    }
}

/* 09D100: SV_FatPAS */
byte *SV_FatPAS(const float *org)
{
    fatpasbytes = (sv.worldmodel->numleafs + 31) >> 3;
    if ((fatpasbytes & 3) == 0) memset(fatpas, 0, (sv.worldmodel->numleafs + 31) >> 5 << 2);
    else if (fatpasbytes > 0) memset(fatpas, 0, fatpasbytes);
    SV_AddToFatPAS(org, sv.worldmodel->nodes);
    return fatpas;
}

/* 09D170: SV_PointLeafnum */
int SV_PointLeafnum(const float *p)
{
    mleaf_t *mleaf = Mod_PointInLeaf(p, sv.worldmodel);
    return mleaf ? mleaf - sv.worldmodel->leafs : 0;
}

/* 09D1B0: SV_WriteDeltaHeader: the entity number and what the client is to compare the following delta with */
void SV_WriteDeltaHeader(int num, qboolean remove, qboolean custom, int *numbase, qboolean newbl, int newblindex, qboolean full, int offset)
{
    int delta = num - *numbase;
    if (full && delta == 1)
        MSG_WriteBits(1, 1);                /* the next entity: one bit */
    else {
        MSG_WriteBits(full ? 0 : remove != 0, 1);
        if (delta <= 0 || delta > 63) {
            MSG_WriteBits(1, 1);
            MSG_WriteBits(num, 11);
        } else {
            MSG_WriteBits(0, 1);
            MSG_WriteBits(delta, 6);
        }
    }
    *numbase = num;
    if (remove) return;
    MSG_WriteBits(custom != 0, 1);
    if (sv.instance_baselines->number) {
        if (newbl) {
            MSG_WriteBits(1, 1);
            MSG_WriteBits(newblindex, 6);
        } else
            MSG_WriteBits(0, 1);
    }
    if (full && !newbl) {
        if (offset) {
            MSG_WriteBits(1, 1);
            MSG_WriteBits(offset, 6);
        } else
            MSG_WriteBits(0, 1);
    }
}

/* the arguments of SV_WriteDeltaHeader for the delta that is being written */
typedef struct { int *numbase; int num; qboolean remove, custom, newbl; int newblindex; qboolean full; int offset; } delta_callback_t;
GLOBAL(delta_callback_t, g_svdeltacallback);    /* 6424C0 */
static inline void SV_SetCallback(int num, qboolean remove, qboolean custom, int *numbase, qboolean full, int offset)
{
    g_svdeltacallback.numbase = numbase;
    g_svdeltacallback.num = num;
    g_svdeltacallback.remove = remove;
    g_svdeltacallback.custom = custom;
    g_svdeltacallback.newbl = 0;
    g_svdeltacallback.newblindex = 0;
    g_svdeltacallback.full = full;
    g_svdeltacallback.offset = offset;
}

/* 09D2B0: SV_InvokeCallback */
void SV_InvokeCallback(void)
{
    SV_WriteDeltaHeader(g_svdeltacallback.num, g_svdeltacallback.remove, g_svdeltacallback.custom, g_svdeltacallback.numbase, g_svdeltacallback.newbl,
                        g_svdeltacallback.newblindex, g_svdeltacallback.full, g_svdeltacallback.offset);
}

static inline qboolean SV_IsPlayerIndex(int num) { return num >= 1 && num <= svs.maxclients; }
static inline delta_t *SV_EntityDelta(int num, qboolean custom) { return custom ? g_pcustomentitydelta : SV_IsPlayerIndex(num) ? g_pplayerdelta : g_pentitydelta; }

/* 09D300: SV_FindBestBaseline: an earlier entity of the same packet that is more like to[index] than its own baseline; returns how far back */
int SV_FindBestBaseline(int index, entity_state_t **baseline, shared_entity_t **to, int num, qboolean custom)
{
    int bestbitnumber, bitnumber, bestfound = index, i;
    bestbitnumber = DELTA_TestDelta(*baseline, &to[index]->state, SV_EntityDelta(num, custom)) - 6;
    for (i = index - 1; bestbitnumber > 0 && i >= 0 && index - i < 63; i--) {
        if (to[index]->state.entityType != to[i]->state.entityType) continue;
        bitnumber = DELTA_TestDelta(&to[i]->state, &to[index]->state, SV_EntityDelta(num, custom));
        if (bitnumber < bestbitnumber) {
            bestbitnumber = bitnumber;
            bestfound = i;
        }
    }
    if (index != bestfound) *baseline = &to[bestfound]->state;
    return index - bestfound;
}

GLOBAL(cvar_t, sv_instancedbaseline);       /* 379614 */
/* 09D3F0: SV_CreatePacketEntities: type 1: as a delta against the frame that the client has acknowledged */
int SV_CreatePacketEntities(int type, client_t *client, packet_entities_t *to, sizebuf_t *msg)
{
    packet_entities_t *from;
    int oldindex, newindex, oldnum, newnum, oldmax, numbase = 0;
    if (type == 1) {
        from = &client->frames[client->delta_sequence % SV_UPDATE_BACKUP].entities;
        oldmax = from->num_entities;
        MSG_WriteByte(msg, svc_deltapacketentities);
        MSG_WriteShort(msg, to->num_entities);
        MSG_WriteByte(msg, client->delta_sequence);
    } else {
        from = 0;
        oldmax = 0;
        MSG_WriteByte(msg, svc_packetentities);
        MSG_WriteShort(msg, to->num_entities);
    }
    MSG_StartBitWriting(msg);
    oldindex = 0;
    newindex = 0;
    while (newindex < to->num_entities || oldindex < oldmax) {
        newnum = newindex < to->num_entities ? to->entities[newindex]->state.number : 9999;
        oldnum = oldindex < oldmax ? from->entities[oldindex]->state.number : 9999;
        if (newnum == oldnum) {
            entity_state_t *state = &to->entities[newindex]->state;
            qboolean custom = (state->entityType & ENTITY_BEAM) != 0;
            SV_SetCallback(newnum, 0, custom, &numbase, 0, 0);
            DELTA_WriteDelta_inl(&from->entities[oldindex]->state, state, 0, SV_EntityDelta(newnum, custom), SV_InvokeCallback);
            oldindex++;
            newindex++;
        } else if (newnum < oldnum) {       /* a new entity: against its baseline */
            entity_state_t *baseline;
            qboolean custom;
            edict_t *ent;
            int i, offset;
            if (newnum < 0 || newnum >= sv.max_edicts) Sys_Error("EDICT_NUM: bad number %i", newnum);
            ent = &sv.edicts[newnum];
            custom = (to->entities[newindex]->state.entityType & ENTITY_BEAM) != 0;
            baseline = &sv.baselines[newnum];
            SV_SetCallback(newnum, 0, custom, &numbase, from == 0, 0);
            if (sv_instancedbaseline.value != 0.0f && sv.instance_baselines->number && newnum > sv_lastnum) {
                for (i = 0; i < sv.instance_baselines->number; i++) {
                    if (sv.instance_baselines->classname[i] == ent->v.classname) {
                        g_svdeltacallback.newbl = 1;
                        g_svdeltacallback.newblindex = i;
                        baseline = &sv.instance_baselines->baseline[i];
                        break;
                    }
                }
            } else if (!from) {
                offset = SV_FindBestBaseline(newindex, &baseline, to->entities, newnum, custom);
                if (offset) SV_SetCallback(newnum, 0, custom, &numbase, 1, offset);
            }
            DELTA_WriteDelta(baseline, &to->entities[newindex]->state, 1, SV_EntityDelta(newnum, custom), SV_InvokeCallback);
            newindex++;
        } else if (newnum > oldnum) {       /* gone */
            int delta = oldnum - numbase;
            MSG_WriteBits(1, 1);
            if (delta <= 0 || delta > 63) {
                MSG_WriteBits(1, 1);
                MSG_WriteBits(oldnum, 11);
            } else {
                MSG_WriteBits(0, 1);
                MSG_WriteBits(delta, 6);
            }
            numbase = oldnum;
            oldindex++;
        }
    }
    MSG_WriteBits(0, 16);
    MSG_EndBitWriting_inl();
    return msg->cursize;
}

/* 09D9F0: SV_ShouldUpdatePing: a client that shows the scoreboard, a proxy every two seconds */
int SV_ShouldUpdatePing(client_t *cl)
{
    if (cl->proxy) {
        if (realtime < cl->nextping) return 0;
        cl->nextping = realtime + 2.0;
        return 1;
    }
    SV_CalcPing(cl);
    return cl->lastcmd.buttons & IN_SCORE;
}

GLOBAL(unsigned short, g_clientPings[32]);  /* 4E0448 */
GLOBAL(byte, g_clientPacketLoss[32]);       /* 4E449C */
/* 09DA40: SV_GetNetInfo: ping and packet loss, updated every two seconds */
void SV_GetNetInfo(client_t *client, int *ping, int *packet_loss)
{
    int i = client - svs.clients;
    if (realtime >= client->nextping) {
        client->nextping = realtime + 2.0;
        g_clientPings[i] = SV_CalcPing(client);
        g_clientPacketLoss[i] = Q_ftol(client->packet_loss);
    }
    *ping = g_clientPings[i];
    *packet_loss = g_clientPacketLoss[i];
}

int CM_HeadnodeVisible(mnode_t *node, byte *visbits, int *pLeafnum);        /* 03D470 */
/* 09DAC0: SV_CheckVisibility: whether an entity is in a PVS; a leaf that was found is remembered (2) */
int SV_CheckVisibility(edict_t *entity, byte *pset)
{
    int i, leaf;
    if (!pset) return 1;
    if (entity->headnode < 0) {
        for (i = 0; i < entity->num_leafs; i++)
            if (pset[entity->leafnums[i] >> 3] & (1 << (entity->leafnums[i] & 7))) break;
        return i < entity->num_leafs;
    }
    for (i = 0; i < MAX_ENT_LEAFS; i++) {
        leaf = entity->leafnums[i];
        if (leaf == -1) break;
        if (pset[leaf >> 3] & (1 << (leaf & 7))) return 1;
    }
    if (!CM_HeadnodeVisible(&sv.worldmodel->nodes[entity->headnode], pset, &leaf)) return 0;
    entity->leafnums[entity->num_leafs] = leaf;
    entity->num_leafs = (entity->num_leafs + 1) % MAX_ENT_LEAFS;
    return 2;
}

/* 09DBE0: SV_EmitPings */
void SV_EmitPings(sizebuf_t *msg)
{
    int i, ping, packet_loss;
    MSG_WriteByte(msg, svc_pings);
    MSG_StartBitWriting(msg);
    for (i = 0; i < svs.maxclients; i++) {
        client_t *cl = &svs.clients[i];
        if (!cl->active) continue;
        SV_GetNetInfo(cl, &ping, &packet_loss);
        MSG_WriteBits(1, 1);
        MSG_WriteBits(i, 5);
        MSG_WriteBits(ping, 12);
        MSG_WriteBits(packet_loss, 7);
    }
    MSG_WriteBits(0, 1);
    MSG_EndBitWriting_inl();
}

/* 09DCE0: SV_WriteEntitiesToClient */
void SV_WriteEntitiesToClient(client_t *client, sizebuf_t *msg)
{
    entity_state_t packed[MAX_PACKET_ENTITIES];
    client_frame_t *frame = &client->frames[client->netchan.outgoing_sequence % SV_UPDATE_BACKUP];
    packet_entities_t *pack;
    byte *pvs = 0, *pas = 0;
    int e, num = 0, player, flags;
    qboolean sendping;
    gEntityInterface.pfnSetupVisibility(client->pViewEntity, client->edict, &pvs, &pas);
    SV_ClearPacketEntities(frame);
    pack = &frame->entities;
    sendping = SV_ShouldUpdatePing(client);
    flags = client->lw != 0;
    for (e = 1; e < sv.num_edicts; e++) {
        edict_t *ent = &sv.edicts[e];
        player = 0;
        if (SV_IsPlayerIndex(e)) {
            client_t *cl = &svs.clients[e - 1];
            if ((!cl->active && !cl->spawned) || cl->proxy) continue;
            player = 1;
        }
        if (num >= MAX_PACKET_ENTITIES) break;
        if (gEntityInterface.pfnAddToFullPack(&packed[num], e, ent, host_client->edict, flags, player, pvs)) num++;
    }
    SV_AllocPacketEntities(frame, num, packed);
    if (client->delta_sequence == -1) SV_CreatePacketEntities(0, client, pack, msg);
    else SV_CreatePacketEntities(1, client, pack, msg);
    SV_EmitEvents(client, pack, msg);
    if (sendping) SV_EmitPings(msg);
}

/* 09DF30: SV_SendClientDatagram */
qboolean SV_SendClientDatagram(client_t *client)
{
    byte buf[MAX_DATAGRAM];
    sizebuf_t msg;
    msg.data = buf;
    msg.buffername = "Client Datagram";
    msg.maxsize = sizeof(buf);
    msg.cursize = 0;
    msg.flags = FSB_ALLOWOVERFLOW;
    MSG_WriteByte(&msg, svc_time);
    MSG_WriteFloat(&msg, sv.time);
    SV_WriteClientdataToMessage(client, &msg);
    SV_WriteEntitiesToClient(client, &msg);
    if (client->datagram.flags & FSB_OVERFLOWED) Con_Printf("WARNING: datagram overflowed for %s\n", client->name);
    else MSG_WriteBuf(&msg, client->datagram.data, client->datagram.cursize);
    SZ_Clear_inl(&client->datagram);
    if (msg.flags & FSB_OVERFLOWED) {
        Con_Printf("WARNING: msg overflowed for %s\n", client->name);
        SZ_Clear_inl(&msg);
    }
    Netchan_Transmit(&client->netchan, msg.cursize, buf);
    return 1;
}

/* 09E080: SV_UpdateToReliableMessages: gives the messages for everybody to the clients */
void SV_UpdateToReliableMessages(void)
{
    client_t *cl;
    UserMsg *pMsg;
    int i;
    for (i = 0, host_client = svs.clients; i < svs.maxclients; i++, host_client++) {
        if (!host_client->edict) continue;
        if (host_client->sendinfo && host_client->sendinfo_time <= (float)realtime) {
            host_client->sendinfo = 0;
            host_client->sendinfo_time = realtime + 1.0;
            SV_ExtractFromUserinfo(host_client);
            SV_FullClientUpdate(host_client, &sv.reliable_datagram);
        }
        if (!host_client->fakeclient && (host_client->active || host_client->connected) && sv_gpNewUserMsgs) SV_SendUserReg(&host_client->netchan.message);
    }
    if (sv_gpNewUserMsgs) {
        if (sv_gpUserMsgs) {
            for (pMsg = sv_gpUserMsgs; pMsg->next; pMsg = pMsg->next) ;
            pMsg->next = sv_gpNewUserMsgs;
        } else
            sv_gpUserMsgs = sv_gpNewUserMsgs;
        sv_gpNewUserMsgs = 0;
    }
    if (sv.datagram.flags & FSB_OVERFLOWED) SZ_Clear_inl(&sv.datagram);
    if (sv.spectator.flags & FSB_OVERFLOWED) SZ_Clear_inl(&sv.spectator);
    for (i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++) {
        if (cl->fakeclient || !cl->active) continue;
        if (cl->netchan.message.cursize + sv.reliable_datagram.cursize < cl->netchan.message.maxsize)
            MSG_WriteBuf(&cl->netchan.message, sv.reliable_datagram.data, sv.reliable_datagram.cursize);
        else
            Netchan_CreateFragments(&cl->netchan, &sv.reliable_datagram);
        if (cl->datagram.cursize + sv.datagram.cursize < cl->datagram.maxsize)
            MSG_WriteBuf(&cl->datagram, sv.datagram.data, sv.datagram.cursize);
        if (cl->proxy && cl->datagram.cursize + sv.spectator.cursize < cl->datagram.maxsize)
            MSG_WriteBuf(&cl->datagram, sv.spectator.data, sv.spectator.cursize);
    }
    SZ_Clear_inl(&sv.reliable_datagram);
    SZ_Clear_inl(&sv.datagram);
    SZ_Clear_inl(&sv.spectator);
}

/* 09E390: SV_SkipUpdates */
void SV_SkipUpdates(void)
{
    client_t *cl;
    int i;
    for (i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++)
        if (CLIENT_IN_USE(cl) && !host_client->fakeclient) cl->skip_message = 1;    /* sic: host_client */
}

GLOBAL(cvar_t, host_limitlocal);            /* 377DD4 */
GLOBAL(cvar_t, net_chokeloop);              /* 3786D4 */
GLOBAL(cvar_t, sv_failuretime);             /* 37977C */
GLOBAL(int, net_sendempty);                 /* 3799CC: 0: Netchan_Transmit sends nothing when there is nothing to send */
GLOBAL(double, host_frametime);             /* 6CE0E0 */
#define EF_MUZZLEFLASH 2
#define EF_NOINTERP 32
/* 09E3F0: SV_SendClientMessages */
void SV_SendClientMessages(void)
{
    int i;
    SV_UpdateToReliableMessages();
    g_frameEntityCount = 0;
    for (i = 0, host_client = svs.clients; i < svs.maxclients; i++, host_client++) {
        if (!CLIENT_IN_USE(host_client) || host_client->fakeclient) continue;
        if (host_client->skip_message) {
            host_client->skip_message = 0;
            continue;
        }
        if (host_limitlocal.value == 0.0f && host_client->netchan.remote_address.type == NA_LOOPBACK) host_client->send_message = 1;
        if (host_client->active && host_client->spawned && host_client->fully_connected && realtime + host_frametime >= host_client->next_messagetime)
            host_client->send_message = 1;
        if (host_client->netchan.message.flags & FSB_OVERFLOWED) {
            SZ_Clear_inl(&host_client->netchan.message);
            SZ_Clear_inl(&host_client->datagram);
            SV_BroadcastPrintf("%s overflowed\n", host_client->name);
            Con_Printf("WARNING: reliable overflow for %s\n", host_client->name);
            SV_DropClient(host_client, 0, "Reliable channel overflowed");
            host_client->send_message = 1;
            host_client->netchan.cleartime = 0.0;
        } else if (!host_client->send_message)
            continue;
        else if (sv_failuretime.value < realtime - (xreal)host_client->netchan.last_received)
            host_client->send_message = 0;      /* nothing heard from it for a while */
        if (!host_client->send_message) continue;
        if (net_chokeloop.value == 0.0f && host_client->netchan.remote_address.type == NA_LOOPBACK)
            host_client->netchan.cleartime = realtime;
        else if (!(host_client->netchan.cleartime < realtime)) {    /* no bandwidth left */
            host_client->chokecount++;
            if (host_client->netchan.fragbufs[FRAG_NORMAL_STREAM]) {
                int save = Q_ftol(host_client->netchan.cleartime);  /* sic: whole seconds */
                host_client->send_message = 0;
                net_sendempty = 0;
                host_client->next_messagetime = realtime + ((xreal)host_client->next_messageinterval + host_frametime);
                Netchan_Transmit(&host_client->netchan, 0, 0);
                net_sendempty = 1;
                host_client->netchan.cleartime = save;
            }
            continue;
        }
        host_client->send_message = 0;
        host_client->next_messagetime = realtime + ((xreal)host_client->next_messageinterval + host_frametime);
        if (host_client->active && host_client->spawned && host_client->fully_connected) SV_SendClientDatagram(host_client);
        else Netchan_Transmit(&host_client->netchan, 0, 0);
    }
    for (i = 1; i < sv.num_edicts; i++) sv.edicts[i].v.effects &= ~(EF_MUZZLEFLASH | EF_NOINTERP);
}
