/* cl_parse_w21.c - client message parsing (cl_parse.c of the Xbox engine, 0x02C200..), agent w21 */
#include "engine_w4.h"
#include "cl_w21.h"

/* 02C200: CL_GetModelByIndex - cl.model_precache[index], loaded first if it is a model not loaded yet (timed when
 * fs_precache_timings is set; the time is not used) */
model_t *CL_GetModelByIndex(int index)
{
    model_t *mod = cl_model_precache[index];
    if (!mod)
        return 0;
    if (*(int *)((byte *)mod + 0x40) == 1) {   /* needload (NL_NEEDS_LOADED) */
        if (fs_precache_timings.value != 0.0f) {
            Sys_FloatTime();
            Mod_LoadModel(mod, 0, 0);
            Sys_FloatTime();
            return cl_model_precache[index];
        }
        Mod_LoadModel(mod, 0, 0);
    }
    return cl_model_precache[index];
}

/* 02C270: CL_EntityNum - cl_entities[num], growing cl.num_entities up to it (each new entity gets its index) */
byte *CL_EntityNum(int num)
{
    if (num >= cl_num_entities) {
        if (num >= cl_max_edicts)
            Host_Error("CL_EntityNum: %i is an invalid number, cl.max_edicts is %i", num, cl_max_edicts);
        while (cl_num_entities <= num) {
            *(int *)(cl_entities + num * CL_ENTITY_SIZE) = num;
            cl_num_entities++;
        }
    }
    *(int *)(cl_entities + num * CL_ENTITY_SIZE) = num;
    return cl_entities + num * CL_ENTITY_SIZE;
}

/* 02C2D0: CL_ParseNewUserMsg - svc_newusermsg: number, size (255 = variable) and a 16-character name read as four
 * longs; renumbers every message of that name, or adds it (without a hook) */
void CL_ParseNewUserMsg(void)
{
    clUserMsg_t umsg, *p;
    int found = 0, v, i;
    umsg.iMsg = MSG_ReadByteInline();
    umsg.iSize = MSG_ReadByteInline();
    umsg.pfn = 0;
    if (umsg.iSize == 255)
        umsg.iSize = -1;
    for (i = 0; i < 4; i++) {
        v = MSG_ReadLong();
        Q_strncpyInline(umsg.szName + 4 * i, (const char *)&v, 4);
    }
    p = gClientUserMsgs;
    if (p) {
        do {
            if (!Q_stricmpInline(p->szName, umsg.szName)) {
                found = 1;
                p->iMsg = umsg.iMsg;
                p->iSize = umsg.iSize;
            }
            p = p->next;
        } while (p);
        if (found)
            return;
    }
    p = malloc(sizeof(clUserMsg_t));
    Q_memcpy(p, &umsg, sizeof(clUserMsg_t));
    p->next = gClientUserMsgs;
    gClientUserMsgs = p;
}

/* 02C510: DispatchUserMsg - a user message from the server: its data (size byte first if variable) to the client
 * dll's hook */
void DispatchUserMsg(int iMsg)
{
    clUserMsg_t *p;
    int size;
    if (iMsg < 56 || iMsg >= 255) {
        Host_Error("DispatchUserMsg:  Illegal User Msg %d\n", iMsg);
        return;
    }
    for (p = gClientUserMsgs; p; p = p->next)
        if (p->iMsg == iMsg)
            break;
    if (!p) {
        Host_Error("UserMsg: Not Present on Client %d\n", iMsg);
        return;
    }
    size = p->iSize;
    if (size == -1) {
        size = MSG_ReadByteInline();
        if (size == -1)
            goto read;
    }
    if (size > 192) {
        Host_Error("DispatchUserMsg:  User Msg %s/%d sent too much data (%i bytes), %i bytes max.\n", p->szName, p->iMsg, size, 192);
        return;
    }
read:
    MSG_ReadBuf(size, cl_usermsgbuf);
    if (p->pfn)
        p->pfn(p->szName, size, cl_usermsgbuf);
}

/* 02C5E0: DispatchDirectUserMsg - a user message made by the engine itself: every hook of that name gets it (a
 * fixed-size message gets its own size); whether any had the name */
int DispatchDirectUserMsg(const char *name, int size, void *buf)
{
    clUserMsg_t *p;
    int found = 0, n;
    for (p = gClientUserMsgs; p; p = p->next) {
        if (Q_stricmpInline(name, p->szName))
            continue;
        found = 1;
        n = p->iSize;
        if (n == -1)
            n = size;
        if (p->pfn)
            p->pfn(p->szName, n, buf);
    }
    return found;
}

/* 02C690: HookServerMsg - the client dll's pfnHookUserMsg: adds a hook for the name (a copy of the last message of
 * that name, or a new one), unless that hook is there already (returned then) */
pfnUserMsgHook HookServerMsg(const char *name, pfnUserMsgHook pfn)
{
    clUserMsg_t *p, *last = 0;
    for (p = gClientUserMsgs; p; p = p->next) {
        if (Q_stricmpInline(name, p->szName))
            continue;
        last = p;
        if (p->pfn == pfn)
            return p->pfn;
    }
    p = malloc(sizeof(clUserMsg_t));
    memset(p, 0, sizeof(clUserMsg_t));
    if (last) {
        Q_memcpy(p, last, sizeof(clUserMsg_t));
    } else {
        Q_strncpyInline(p->szName, name, 15);
        p->szName[15] = 0;
    }
    p->pfn = pfn;
    p->next = gClientUserMsgs;
    gClientUserMsgs = p;
    return 0;
}

/* 02C7A0: CL_ParseStartSoundPacket - svc_sound: flags, volume, attenuation, channel, entity, sound (or sentence),
 * origin and pitch as bits; static sounds (channel 6) and dynamic ones started by name.  (The original leaves the
 * origin components that are not sent uninitialised; they are 0 here.) */
void CL_ParseStartSoundPacket(void)
{
    vec3_t pos = { 0, 0, 0 };
    char name[64];
    const char *sound;
    int flags, channel, ent, sound_num, pitch, hx, hy, hz;
    float volume, attenuation;
    MSG_StartBitReadingInline(&net_message);
    flags = MSG_ReadBits(9);
    if (flags & SND_VOLUME)
        volume = (float)((unsigned int)MSG_ReadBits(8) * (1.0 / 255.0));
    else
        volume = 1.0f;
    if (flags & SND_ATTENUATION)
        attenuation = (float)((unsigned int)MSG_ReadBits(8) * (1.0 / 64.0));
    else
        attenuation = 1.0f;
    channel = MSG_ReadBits(3);
    ent = MSG_ReadBits(11);
    sound_num = MSG_ReadBits((flags & SND_LARGE_INDEX) ? 16 : 8);
    hx = MSG_ReadOneBit();
    hy = MSG_ReadOneBit();
    hz = MSG_ReadOneBit();
    if (hx)
        pos[0] = MSG_ReadBitCoord();
    if (hy)
        pos[1] = MSG_ReadBitCoord();
    if (hz)
        pos[2] = MSG_ReadBitCoord();
    pitch = (flags & SND_PITCH) ? MSG_ReadBits(8) : 100;
    MSG_EndBitReadingInline(&net_message);
    if (ent >= cl_max_edicts)
        return;
    if (flags & SND_SENTENCE) {
        sound = name;
        if (sound_num < 0x600) {
            if (!g_sentenceNames[sound_num])
                return;
            Q_snprintf(name, sizeof(name), "!%s", g_sentenceNames[sound_num]);
        } else {
            Q_snprintf(name, sizeof(name), "!#%d", sound_num - 0x600);
        }
    } else {
        sound = cl_sound_precache[sound_num];
    }
    if (channel == CHAN_STATIC)
        S_StartStaticSound(ent, CHAN_STATIC, sound, pos, volume, attenuation, flags, pitch);
    else
        S_StartDynamicSound(ent, channel, sound, pos, volume, attenuation, pitch, 1);
}

/* 02CA00: CL_UpdateUserinfo - svc_updateuserinfo: a player's slot, userid, userinfo and cd key hash; name, model,
 * colours, HLTV and tracker id taken from the userinfo; an empty player loses its customizations */
void CL_UpdateUserinfo(void)
{
    player_info_t *player;
    int slot;
    slot = MSG_ReadByteInline();
    if (slot != -1 && slot > 16)
        Host_EndGame("CL_ParseServerMessage: svc_updateuserinfo > MAX_CLIENTS");
    player = &cl_playerinfo[slot];
    player->userid = MSG_ReadLong();
    Q_strncpyInline(player->userinfo, MSG_ReadString(), 255);
    player->userinfo[255] = 0;
    if (msg_readcount + 16 > net_message.cursize) {
        msg_badread = 1;
    } else {
        Q_memcpy(player->hashedcdkey, net_message.data + msg_readcount, 16);
        msg_readcount += 16;
    }
    Q_strncpyInline(player->name, Info_ValueForKey(player->userinfo, "name"), 31);
    player->name[31] = 0;
    Q_strncpyInline(player->model, Info_ValueForKey(player->userinfo, "model"), 63);
    player->model[63] = 0;
    player->topcolor = Q_atoi(Info_ValueForKey(player->userinfo, "topcolor"));
    player->bottomcolor = Q_atoi(Info_ValueForKey(player->userinfo, "bottomcolor"));
    player->spectator = Q_atoi(Info_ValueForKey(player->userinfo, "*hltv"));
    player->trackerID = Q_atoi(Info_ValueForKey(player->userinfo, "*tracker"));
    if (!player->userinfo[0] || !player->name[0])
        COM_ClearCustomizationList(&player->customdata, 1);
}
