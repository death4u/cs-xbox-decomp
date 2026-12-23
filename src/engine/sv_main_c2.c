/* sv_main_c2.c - the server (GoldSrc sv_main.c), first part: statistics, the entity states of the clients' frames, sounds and
 * multicast messages.  094D50-096500. */
#include "server_c2.h"

/* 094D50: SV_LookupDelta: the delta table that delta.lst gives this name */
delta_t *SV_LookupDelta(const char *name)
{
    delta_info_t *p;
    for (p = g_sv_delta; p; p = p->next)
        if (!Q_strcasecmp(name, p->name)) return p->delta;
    Sys_Error("Couldn't find delta for %s\n", name);
    return 0;
}

/* 094DE0: SV_PrintSecurityDownload (the PC game's anti-cheat module; the text is put together at run time) */
void SV_PrintSecurityDownload(void)
{
    Con_Printf("Downloading Security Module from Speakeasy.net ...\n");
}

/* 094F00: SV_GatherStatistics: once a minute, over an hour */
void SV_GatherStatistics(void)
{
    int players, c, i;
    xreal latency;
    if (realtime > svs.next_cleartime) {
        SV_CountPlayers(&players);
        svs.next_cleartime = realtime + 3600.0;
        memset(&svs.stats, 0, sizeof(svs.stats));
        svs.stats.maxusers = players;
        svs.stats.minusers = players;
        return;
    }
    if (realtime < svs.next_sampletime) return;
    svs.next_sampletime = realtime + 60.0;
    svs.stats.num_samples++;
    SV_CountPlayers(&players);
    svs.stats.cumulative_occupancy += (xreal)players * 100.0 / svs.maxclients;
    if (svs.stats.num_samples >= 1) svs.stats.occupancy = svs.stats.cumulative_occupancy / svs.stats.num_samples;
    if (players < svs.stats.minusers) svs.stats.minusers = players;
    else if (players > svs.stats.maxusers) svs.stats.maxusers = players;
    if (players >= svs.maxclients - 1) svs.stats.at_capacity++;
    if (players <= 1) svs.stats.at_empty++;
    if (svs.stats.num_samples >= 1) {
        svs.stats.capacity_percent = (xreal)svs.stats.at_capacity * 100.0 / svs.stats.num_samples;
        svs.stats.empty_percent = (xreal)svs.stats.at_empty * 100.0 / svs.stats.num_samples;
    }
    latency = 0;
    for (i = 0, c = 0; i < svs.maxclients; i++) {
        client_t *cl = &svs.clients[i];
        if (!cl->active || cl->fakeclient) continue;
        latency += cl->latency;
        c++;
    }
    if (c) latency /= c;
    else latency = 0;
    svs.stats.cumulative_latency += latency;
    if (svs.stats.num_samples >= 1) svs.stats.average_latency = svs.stats.cumulative_latency / svs.stats.num_samples;
    if (svs.stats.num_sessions >= 1) svs.stats.average_session_len = svs.stats.cumulative_sessiontime / svs.stats.num_sessions;
}

GLOBAL(edict_t **, g_moved_edict);          /* 5EF7A8: entities a pusher moved (sv_phys_w1.c) */
GLOBAL(vec3_t *, g_moved_from);             /* 5EF7AC */
/* 095140: SV_ReallocateDynamicData */
void SV_ReallocateDynamicData(void)
{
    int nSize;
    if (!sv.max_edicts) return;
    nSize = sv.max_edicts;
    if (g_moved_edict) Con_Printf("Reallocate on moved_edict\n");
    g_moved_edict = malloc(nSize * sizeof(edict_t *));
    memset(g_moved_edict, 0, nSize * sizeof(edict_t *));
    if (g_moved_from) Con_Printf("Reallocate on moved_from\n");
    g_moved_from = malloc(nSize * sizeof(vec3_t));
    memset(g_moved_from, 0, nSize * sizeof(vec3_t));
}

/* 0951E0: SV_AllocClientFrames */
void SV_AllocClientFrames(void)
{
    int i;
    for (i = 0; i < svs.maxclientslimit; i++) {
        svs.clients[i].frames = malloc(SV_UPDATE_BACKUP * sizeof(client_frame_t));
        memset(svs.clients[i].frames, 0, SV_UPDATE_BACKUP * sizeof(client_frame_t));
    }
}

/* The entity states that the frames of all clients refer to.  Clients that see the same entity in the same server frame share one
 * state; a state is free when its refcount is 0. */
#define MAX_ENTITY_STATES 0x10000
#define ENTITY_STATE_BLOCK 256
GLOBAL(unsigned int, g_maxEntityStates);                    /* 3791F8 */
GLOBAL(shared_entity_t *, g_entityStateBlocks[256]);        /* 379200 */
#define ENTITY_STATE(n) (&g_entityStateBlocks[(n) / ENTITY_STATE_BLOCK][(n) % ENTITY_STATE_BLOCK])
GLOBAL(shared_entity_t *, g_frameEntities[1024]);           /* 6381A0: the states made in this server frame */
GLOBAL(unsigned int, g_frameEntityCount);                   /* 551F30 */
GLOBAL(unsigned int, g_nextEntityState);                    /* 551F34 */
GLOBAL(unsigned int, g_entityStatesActive);                 /* 551F44 */
GLOBAL(unsigned int, g_entityStatesActivePeak);             /* 551F48 */
GLOBAL(int, g_entityStatesShared);                          /* 551F4C */
GLOBAL(int, g_entityStatesCollected);                       /* 551F54 */
GLOBAL(unsigned int, g_entityStatesClientPeak);             /* 551F58 */
GLOBAL(unsigned int, g_entityStatesFramePeak);              /* 551F5C */
GLOBAL(unsigned int, g_entityStatesSharedPercent);          /* 4E04B0 */

/* 095250: SV_ClearPacketEntities */
void SV_ClearPacketEntities(client_frame_t *frame)
{
    packet_entities_t *pack;
    int i;
    if (!frame) return;
    pack = &frame->entities;
    if (pack->num_entities) {
        for (i = 0; i < pack->num_entities; i++) {
            if (!pack->entities[i]->refcount) Sys_Error("Refcount problem: entity was already deallocated!!\n");
            else if (--pack->entities[i]->refcount == 0) g_entityStatesActive--;
            else g_entityStatesShared--;
            pack->entities[i] = 0;
        }
    }
    pack->num_entities = 0;
}

/* frees the states that no frame of a connected client refers to; inlined below */
static int SV_CollectEntityStates(void)
{
    int i, j, k, freed = 0;
    for (i = 0; i < svs.maxclients; i++) {
        client_t *cl = &svs.clients[i];
        if (!CLIENT_IN_USE(cl) || cl->fakeclient) continue;
        for (j = 0; j < SV_UPDATE_BACKUP; j++) {
            client_frame_t *frame = &cl->frames[j];
            if (!frame) continue;
            for (k = 0; k < frame->entities.num_entities; k++) {
                shared_entity_t *ent = frame->entities.entities[k];
                if (ent && ent->refcount) ent->refcount |= 0x80000000;
            }
        }
    }
    for (i = 0; i < (int)g_maxEntityStates; i++) {
        shared_entity_t *ent = ENTITY_STATE((unsigned int)i);
        if (ent->refcount & 0x80000000)
            ent->refcount &= 0x7FFFFFFF;
        else if (ent->refcount) {
            g_entityStatesShared += 1 - ent->refcount;
            g_entityStatesActive--;
            ent->refcount = 0;
            freed++;
        }
    }
    g_entityStatesCollected += freed;
    return freed;
}

/* 0952D0: SV_AllocPacketEntities: puts numents packed entity states into a client's frame */
void SV_AllocPacketEntities(client_frame_t *frame, int numents, const entity_state_t *states)
{
    int i, collected = 0;
    unsigned int n;
    frame->entities.num_entities = numents;
    for (i = 0; i != numents; i++, states++) {
        shared_entity_t *slot;
        for (n = 0; n != g_frameEntityCount; n++)
            if (g_frameEntities[n]->state.number == states->number) break;
        if (n != g_frameEntityCount) {
            slot = g_frameEntities[n];
            slot->refcount++;
            frame->entities.entities[i] = slot;
            g_entityStatesShared++;
            continue;
        }
        slot = ENTITY_STATE(g_nextEntityState);
        g_nextEntityState = (g_nextEntityState + 1) % g_maxEntityStates;
        while (slot->refcount) {
            shared_entity_t *start = slot;
            slot = ENTITY_STATE(g_nextEntityState);
            while (slot != start) {
                g_nextEntityState = (g_nextEntityState + 1) % g_maxEntityStates;
                if (!slot->refcount) break;
                slot = ENTITY_STATE(g_nextEntityState);
            }
            if (slot != start) break;
            if (!collected) {
                collected = 1;
                if (SV_CollectEntityStates()) {
                    g_nextEntityState = (g_nextEntityState + 1) % g_maxEntityStates;
                    continue;
                }
            }
            /* all in use: another block */
            if (g_entityStatesActive != g_maxEntityStates)
                Sys_Error("Entity space mismatch (%d != %d)!!!\n", g_entityStatesActive, g_maxEntityStates);
            else if (g_maxEntityStates == MAX_ENTITY_STATES)
                Sys_Error("Ran out of space for the entities (%d)!!!\n", MAX_ENTITY_STATES);
            g_nextEntityState = g_maxEntityStates;
            n = g_maxEntityStates / ENTITY_STATE_BLOCK;
            g_maxEntityStates += ENTITY_STATE_BLOCK;
            g_entityStateBlocks[n] = Mem_ZeroMalloc(ENTITY_STATE_BLOCK * sizeof(shared_entity_t));
            slot = &g_entityStateBlocks[n - 1][ENTITY_STATE_BLOCK - 1];     /* in use: the loop goes on to the new block */
        }
        slot->state = *states;
        g_entityStatesActive++;
        slot->refcount = 1;
        frame->entities.entities[i] = slot;
        if (g_frameEntityCount < ARRAYSIZE(g_frameEntities)) g_frameEntities[g_frameEntityCount++] = slot;
        else Sys_Error("Too many entities fort one frame!!\n");
    }
    g_entityStatesSharedPercent = (unsigned int)(g_entityStatesShared * 100) / g_entityStatesActive;
    if ((unsigned int)numents > g_entityStatesClientPeak) g_entityStatesClientPeak = numents;
    if (g_frameEntityCount > g_entityStatesFramePeak) g_entityStatesFramePeak = g_frameEntityCount;
    if (g_entityStatesActive > g_entityStatesActivePeak) g_entityStatesActivePeak = g_entityStatesActive;
}

/* 0956E0: SV_ClearFrames */
void SV_ClearFrames(client_frame_t **frames)
{
    client_frame_t *f = *frames;
    int i;
    if (!f) return;
    for (i = 0; i < SV_UPDATE_BACKUP; i++, f++) {
        SV_ClearPacketEntities(f);
        f->senttime = 0.0;
        f->ping_time = -1.0f;
    }
    free(*frames);
    *frames = 0;
}

/* 095740: SV_Serverinfo_f: "serverinfo [key value]" */
void SV_Serverinfo_f(void)
{
    const char *value;
    cvar_t *var;
    if (Cmd_Argc_inl() == 1) {
        Con_Printf("Server info settings:\n");
        Info_Print(serverinfo);
        return;
    }
    if (Cmd_Argc_inl() != 3) {
        Con_Printf("usage: serverinfo [ <key> <value> ]\n");
        return;
    }
    if (Cmd_Argv_inl(1)[0] == '*') {
        Con_Printf("Star variables cannot be changed.\n");
        return;
    }
    value = Engine_CmdArgv(2);
    Info_SetValueForKey_inl(serverinfo, Engine_CmdArgv(1), value, 512);
    var = Cvar_FindVar(Engine_CmdArgv(1));
    if (var) {
        Z_Free((void *)var->string);
        var->string = CopyString(Engine_CmdArgv(2));
        var->value = Q_atof(var->string);
    }
    SV_BroadcastCommand("fullserverinfo \"%s\"\n", serverinfo);
}

/* 095860: SV_Localinfo_f: "localinfo [key value]" */
void SV_Localinfo_f(void)
{
    const char *value;
    if (Cmd_Argc_inl() == 1) {
        Con_Printf("Local info settings:\n");
        Info_Print(localinfo);
        return;
    }
    if (Cmd_Argc_inl() != 3) {
        Con_Printf("usage: localinfo [ <key> <value> ]\n");
        return;
    }
    if (Cmd_Argv_inl(1)[0] == '*') {
        Con_Printf("Star variables cannot be changed.\n");
        return;
    }
    value = Engine_CmdArgv(2);
    Info_SetValueForKey_inl(localinfo, Engine_CmdArgv(1), value, 512);  /* sic: localinfo has room for 32768 */
}

/* 095930: SV_User_f: "user <name or userid>": prints a player's user info */
void SV_User_f(void)
{
    client_t *cl;
    int i, uid;
    if (!sv.active) {
        Con_Printf("Can't 'user', not running a server\n");
        return;
    }
    if (Cmd_Argc_inl() != 2) {
        Con_Printf("Usage: user <username / userid>\n");
        return;
    }
    uid = Q_atoi(Cmd_Argv_inl(1));
    for (i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++) {
        if (!CLIENT_IN_USE(cl) || cl->fakeclient || !cl->name[0]) continue;
        if (cl->userid == uid || !Q_strcmp(cl->name, Cmd_Argv_inl(1))) {
            Info_Print(cl->userinfo);
            return;
        }
    }
    Con_Printf("User not in server.\n");
}

/* 095A60: SV_Users_f */
void SV_Users_f(void)
{
    client_t *cl;
    int i, c = 0;
    if (!sv.active) {
        Con_Printf("Can't 'users', not running a server\n");
        return;
    }
    Con_Printf("userid : uniqueid : name\n");
    Con_Printf("------ : ---------: ----\n");
    for (i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++) {
        if (!CLIENT_IN_USE(cl) || cl->fakeclient || !cl->name[0]) continue;
        Con_Printf("%6i : %s : %s\n", cl->userid, SV_GetClientIDString(cl), cl->name);
        c++;
    }
    Con_Printf("%i users\n", c);
}

/* 095B10: SV_CountPlayers */
void SV_CountPlayers(int *clients)
{
    int i;
    *clients = 0;
    for (i = 0; i < svs.maxclients; i++)
        if (CLIENT_IN_USE(&svs.clients[i])) ++*clients;
}

/* 095B50: SV_CountProxies */
void SV_CountProxies(int *proxies)
{
    int i;
    *proxies = 0;
    for (i = 0; i < svs.maxclients; i++)
        if (CLIENT_IN_USE(&svs.clients[i]) && svs.clients[i].proxy) ++*proxies;
}

GLOBAL(int, sv_playermodel);                /* 636DD8 */
/* 095BA0: SV_FindModelNumbers */
void SV_FindModelNumbers(void)
{
    int i;
    sv_playermodel = -1;
    for (i = 0; i < MAX_PRECACHE; i++) {
        if (!sv.model_precache[i]) return;
        if (!Q_strcasecmp(sv.model_precache[i], "models/player.mdl")) sv_playermodel = i;
    }
}

/* 095BE0: SV_StartParticle */
void SV_StartParticle(const float *org, const float *dir, int color, int count)
{
    int i, v;
    if (sv.datagram.cursize > MAX_DATAGRAM - 32) return;
    MSG_WriteByte(&sv.datagram, svc_particle);
    MSG_WriteCoord(&sv.datagram, org[0]);
    MSG_WriteCoord(&sv.datagram, org[1]);
    MSG_WriteCoord(&sv.datagram, org[2]);
    for (i = 0; i < 3; i++) {
        v = Q_ftol(dir[i] * 16.0f);
        if (v > 127) v = 127;
        else if (v < -128) v = -128;
        MSG_WriteChar(&sv.datagram, v);
    }
    MSG_WriteByte(&sv.datagram, count);
    MSG_WriteByte(&sv.datagram, color);
}

/* 095CF0: SV_StartSound: recipients 1: not to the client that made it */
void SV_StartSound(int recipients, edict_t *entity, int channel, const char *sample, int volume, float attenuation, int fFlags, int pitch)
{
    vec3_t origin;
    int i, flags, usepas;
    for (i = 0; i < 3; i++) origin[i] = ((xreal)entity->v.maxs[i] + entity->v.mins[i]) * 0.5 + entity->v.origin[i];
    if (!SV_BuildSoundMsg(entity, channel, sample, volume, attenuation, fFlags, pitch, origin, &sv.multicast)) return;
    usepas = channel != CHAN_STATIC && !(fFlags & SND_STOP);
    flags = recipients == 1 ? MSG_FL_ONE : 0;
    if (usepas) SV_Multicast(entity, origin, flags | MSG_FL_PAS, 0);
    else if (SV_IS_SINGLE_PLAYER()) SV_Multicast(entity, origin, flags | MSG_FL_BROADCAST, 0);
    else SV_Multicast(entity, origin, flags | MSG_FL_BROADCAST, 1);
}

/* 095E10: SV_BuildSoundMsg: writes svc_sound to buffer; 0 when the sound is not known */
int SV_BuildSoundMsg(edict_t *entity, int channel, const char *sample, int volume, float attenuation, int fFlags, int pitch, const float *origin, sizebuf_t *buffer)
{
    int ent, sound_num, field_mask = fFlags;
    if (volume < 0 || volume > 255) Sys_Error("SV_StartSound: volume = %i", volume);
    if (attenuation < 0.0f || attenuation > 4.0f) Sys_Error("SV_StartSound: attenuation = %f", attenuation);
    if (channel < 0 || channel > 7) Sys_Error("SV_StartSound: channel = %i", channel);
    if (pitch < 0 || pitch > 255) Sys_Error("SV_StartSound: pitch = %i", pitch);
    if (sample && *sample == '!') {             /* a sentence by its number */
        field_mask |= SND_SENTENCE;
        sound_num = Q_atoi(sample + 1);
        if (sound_num >= CVOXFILESENTENCEMAX) {
            Con_Printf("invalid sentence number: %s", sample + 1);
            return 0;
        }
    } else if (sample && *sample == '#') {
        field_mask |= SND_SENTENCE;
        sound_num = Q_atoi(sample + 1) + CVOXFILESENTENCEMAX;
    } else {
        sound_num = SV_LookupSoundIndex(sample);
        if (!sound_num || !sv.sound_precache[sound_num]) return 0;
    }
    ent = NUM_FOR_EDICT_inl(entity);
    if (volume != 255) field_mask |= SND_VOLUME;
    if (attenuation != 1.0) field_mask |= SND_ATTENUATION;
    if (pitch != 100) field_mask |= SND_PITCH;
    if (sound_num > 255) field_mask |= SND_LARGE_INDEX;
    MSG_WriteByte(buffer, svc_sound);
    MSG_StartBitWriting(buffer);
    MSG_WriteBits(field_mask, 9);
    if (field_mask & SND_VOLUME) MSG_WriteBits(volume, 8);
    if (field_mask & SND_ATTENUATION) MSG_WriteBits(Q_ftol((xreal)attenuation * 64.0), 8);
    MSG_WriteBits(channel, 3);
    MSG_WriteBits(ent, 11);
    MSG_WriteBits(sound_num, sound_num > 255 ? 16 : 8);
    MSG_WriteBitVec3Coord(origin);
    if (field_mask & SND_PITCH) MSG_WriteBits(pitch, 8);
    MSG_EndBitWriting();
    return 1;
}

/* the hash table of the sound names: entries are indexes into sv.sound_precache, 0 is empty */
GLOBAL(int, hashstrings_collisions);        /* 551F60 */

/* 096050: SV_HashString */
int SV_HashString(const char *string, int iBounds)
{
    unsigned int hash = 0;
    while (*string) hash = tolower(*string++) + hash * 2;
    return hash % (unsigned int)iBounds;
}

/* 096090: SV_LookupSoundIndex */
int SV_LookupSoundIndex(const char *sample)
{
    int index, starting_index = SV_HashString(sample, SOUND_HASH_SIZE);
    if (!sv.sound_precache_hashedlookup_built) {
        if (sv.state == SS_LOADING) {           /* still precaching */
            for (index = 1; index < MAX_PRECACHE && sv.sound_precache[index]; index++)
                if (!Q_strcasecmp(sample, sv.sound_precache[index])) return index;
            return 0;
        }
        SV_BuildHashedSoundLookupTable();
    }
    index = starting_index;
    while (sv.sound_precache_hashedlookup[index]) {
        if (!Q_strcasecmp(sample, sv.sound_precache[sv.sound_precache_hashedlookup[index]])) return sv.sound_precache_hashedlookup[index];
        if (++index >= SOUND_HASH_SIZE) index = 0;
        if (index == starting_index) return 0;
    }
    return 0;
}

/* 0961C0: SV_BuildHashedSoundLookupTable */
void SV_BuildHashedSoundLookupTable(void)
{
    int index;
    memset(sv.sound_precache_hashedlookup, 0, sizeof(sv.sound_precache_hashedlookup));
    for (index = 0; index < MAX_PRECACHE; index++) {
        if (!sv.sound_precache[index]) break;
        SV_AddSampleToHashedLookupTable(sv.sound_precache[index], index);
    }
    sv.sound_precache_hashedlookup_built = 1;
}

/* 096220: SV_AddSampleToHashedLookupTable */
void SV_AddSampleToHashedLookupTable(const char *pszSample, int iSampleIndex)
{
    int starting_index = SV_HashString(pszSample, SOUND_HASH_SIZE), index = starting_index;
    while (sv.sound_precache_hashedlookup[index]) {
        index++;
        hashstrings_collisions++;
        if (index >= SOUND_HASH_SIZE) index = 0;
        if (index == starting_index) Sys_Error("SV_AddSampleToHashedLookupTable: NO FREE SLOTS IN SOUND LOOKUP TABLE");
    }
    sv.sound_precache_hashedlookup[index] = iSampleIndex;
}

/* 096280: SV_ValidClientMulticast: whether a client is to get a multicast message from soundLeaf */
qboolean SV_ValidClientMulticast(client_t *client, int soundLeaf, int to)
{
    byte *mask;
    int destination, bit;
    if (SV_IS_SINGLE_PLAYER() || client->proxy) return 1;
    destination = to & ~MSG_FL_ONE;
    if (destination == MSG_FL_BROADCAST) return 1;
    if (destination == MSG_FL_PVS) mask = CM_LeafPVS(soundLeaf);
    else if (destination == MSG_FL_PAS) mask = CM_LeafPAS(soundLeaf);
    else {
        Con_Printf("MULTICAST: Error %d!\n", to);
        return 0;
    }
    if (!mask) return 1;
    bit = SV_PointLeafnum(client->edict->v.origin) - 1;
    return (mask[bit >> 3] & (1 << (bit & 7))) != 0;
}

GLOBAL(int, sv_multicast_culled);           /* 551F20: bytes not sent */
#define GROUP_OP_AND 0
#define GROUP_OP_NAND 1
/* 096330: SV_Multicast: sends sv.multicast to the clients that can see or hear origin */
void SV_Multicast(edict_t *ent, const float *origin, int to, qboolean reliable)
{
    client_t *save = host_client, *cl;
    mleaf_t *leaf = Mod_PointInLeaf(origin, sv.worldmodel);
    int i, leafnum = leaf ? leaf - sv.worldmodel->leafs : 0;
    if (ent && !(host_client && host_client->edict == ent)) {
        for (i = 0; i < svs.maxclients; i++) {
            if (svs.clients[i].edict == ent) {
                host_client = &svs.clients[i];
                break;
            }
        }
    }
    for (i = 0, cl = svs.clients; i < svs.maxclients; i++, cl++) {
        if (!cl->active) continue;
        if ((to & MSG_FL_ONE) && cl == host_client) continue;
        if (ent && ent->v.groupinfo && cl->edict->v.groupinfo) {
            if (sv_groupop == GROUP_OP_AND) {
                if (!(cl->edict->v.groupinfo & ent->v.groupinfo)) continue;
            } else if (sv_groupop == GROUP_OP_NAND) {
                if (cl->edict->v.groupinfo & ent->v.groupinfo) continue;
            }
        }
        if (!SV_ValidClientMulticast(cl, leafnum, to)) {
            sv_multicast_culled += sv.multicast.cursize;
            continue;
        }
        {
            sizebuf_t *pBuffer = reliable ? &cl->netchan.message : &cl->datagram;
            if (pBuffer->cursize + sv.multicast.cursize < pBuffer->maxsize) MSG_WriteBuf(pBuffer, sv.multicast.data, sv.multicast.cursize);
        }
    }
    SZ_Clear_inl(&sv.multicast);
    host_client = save;
}
