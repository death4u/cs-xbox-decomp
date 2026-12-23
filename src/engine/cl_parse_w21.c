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

/* 02CBE0: CL_CheckFile - whether the file is there or need not be (paths with "..", server.cfg, downloads off,
 * playing back); otherwise asks the server for it ("dlfile") and returns 0 */
int CL_CheckFile(sizebuf_t *msg, const char *filename)
{
    char name[260];
    Q_strncpyInline(name, filename, 259);
    name[259] = 0;
    if (strstr(name, ".."))
        return 1;
    if (strstr(name, "server.cfg"))
        return 1;
    if (cl_allowdownload.value == 0.0f)
        return 1;
    if (cls_state == ca_active && cl_download_ingame.value == 0.0f)
        return 1;
    if (COM_FileSize(name) != -1)
        return 1;
    if (cls_td_unk[0] || cls_demoplayback) {
        Con_Printf("Warning! File %s missing during demo playback.\n", name);
        return 1;
    }
    MSG_WriteByteInline(msg, clc_stringcmd);
    MSG_WriteString(msg, va("dlfile %s", name));
    return 0;
}

/* 02CD20: CL_IsSafeFileToDownload - no path separators or "..", exactly one '.' and a 3-letter extension that is not
 * an executable or a config */
int CL_IsSafeFileToDownload(const char *filename)
{
    const char *first, *last;
    if (!filename)
        return 0;
    if (strstr(filename, "\\") || strstr(filename, ":") || strstr(filename, ".."))
        return 0;
    first = strchr(filename, '.');
    last = strrchr(filename, '.');
    if (first != last || !first)
        return 0;
    if (Q_strlenInline(first) != 4)
        return 0;
    if (strstr(filename, ".cfg") || strstr(filename, ".lst") || strstr(filename, ".exe") || strstr(filename, ".vbs")
        || strstr(filename, ".com") || strstr(filename, ".bat"))
        return 0;
    return strstr(filename, ".dll") == 0;
}

/* 02CE20: CL_CheckCRCs - the Xbox keeps only the progress text and the (unused) client dll name (timed when
 * fs_startup_timings is set) */
int CL_CheckCRCs(void)
{
    char szDllName[64];
    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
    if (g_37A5B8 < 0)
        g_37A5B8 = 0;
    sprintf(g_progressText, "PROGRESS BAR: changed status text to %s\n", "#GameUI_CheckCRCs");
    if (!sv_active)
        cl_77F7C0 = -1;
    Q_snprintf(szDllName, sizeof(szDllName), "cl_dlls\\client.dll");
    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
    return 1;
}

/* 02CED0: CL_PrecacheBSPModels - for a map ("maps/....bsp"), loads its brush models ("*n") from the resources on
 * hand; a missing one that is fatal disconnects */
void CL_PrecacheBSPModels(const char *pfilename)
{
    resource_t *p, *n;
    if (!pfilename)
        return;
    if (Q_strncasecmp("maps/", pfilename, Q_strlenInline("maps/")))
        return;
    if (!strstr(pfilename, ".bsp"))
        return;
    for (p = cl_resourcesonhand.pNext; p != &cl_resourcesonhand; p = n) {
        n = p->pNext;
        if (p->type != 2 || p->szFileName[0] != '*')
            continue;
        cl_model_precache[p->nIndex] = Mod_LoadModel(Mod_FindName(p->szFileName, 0), 0, 0);
        if (!cl_model_precache[p->nIndex]) {
            Con_Printf("Model %s not found\n", p->szFileName);
            if (p->ucFlags & RES_FATALIFMISSING) {
                COM_ExplainDisconnection(1, "Cannot continue without model %s, disconnecting.", p->szFileName);
                CL_Disconnect();
                return;
            }
        }
    }
}

/* 02D290: CL_GetMapBaseName - the map's name without directories or extension (empty before connecting), copied
 * to dest (strncpy: size bytes); returns dest */
char *CL_GetMapBaseName(char *dest, int size)
{
    char buf[260];
    char *s, *p;
    g_pfnHook3785E8();
    Q_snprintf(buf, sizeof(buf), "%s", cls_state >= 3 ? cl_levelname : "");
    for (s = buf; *s; s++)
        if (*s == '\\')
            *s = '/';
    p = buf;
    do {
        s = p;
        if (*p == '/')
            s = p + 1;
        p = strstr(s, "/");
    } while (p);
    p = strstr(s, ".");
    if (p)
        *p = 0;
    strncpy(dest, s, size);
    return dest;
}

/* 02D490: CL_AddToResourceList - links the resource in before the list's head */
void CL_AddToResourceList(resource_t *p, resource_t *list)
{
    if (p->pPrev || p->pNext) {
        Con_Printf("Resource already linked\n");
        return;
    }
    if (!list->pPrev || !list->pNext) {
        Sys_Error("Resource list corrupted.\n");
        return;
    }
    p->pPrev = list->pPrev;
    list->pPrev->pNext = p;
    list->pPrev = p;
    p->pNext = list;
}

/* 02D500: CL_RemoveFromResourceList */
void CL_RemoveFromResourceList(resource_t *p)
{
    if (!p->pPrev || !p->pNext)
        Sys_Error("Mislinked resource in CL_RemoveFromResourceList");
    if (p->pNext == p || p->pPrev == p)
        Sys_Error("Attempt to free last entry in list.");
    p->pPrev->pNext = p->pNext;
    p->pNext->pPrev = p->pPrev;
    p->pPrev = 0;
    p->pNext = 0;
}

/* 02DE70: CL_PlayerHasCustomization - the player's customization of that resource type, if any */
customization_t *CL_PlayerHasCustomization(int playernum, int type)
{
    customization_t *pList;
    for (pList = cl_playerinfo[playernum].customdata.pNext; pList; pList = pList->pNext)
        if (pList->resource.type == type)
            return pList;
    return 0;
}

/* 02E230: CL_RequestMissingResources - moves the next needed resource that is not missing to the list on hand;
 * when none are left, downloading is over */
int CL_RequestMissingResources(void)
{
    resource_t *p;
    if (cls_dl_doneregistering || (!cls_dl_custom && cls_state != 4))
        return 0;
    p = cl_resourcesneeded.pNext;
    if (p == &cl_resourcesneeded) {
        cls_dl_custom = 0;
        cls_dl_doneregistering = 1;
        return 0;
    }
    if (p->ucFlags & RES_WASMISSING)
        return 0;
    CL_RemoveFromResourceList(p);
    CL_AddToResourceList(p, &cl_resourcesonhand);
    return 1;
}

/* 02E2A0: CL_FreeEntities - frees the entity array and the buffer at 551EF4 */
void CL_FreeEntities(void)
{
    if (cl_entities) {
        free(cl_entities);
        cl_entities = 0;
    }
    if (cl_551EF4) {
        free(cl_551EF4);
        cl_551EF4 = 0;
    }
    cl_551EF0 = 0;
}
