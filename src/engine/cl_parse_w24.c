/* cl_parse_w24.c - client message parsing continued (cl_parse.c 0x02CFA0..), agent w24 */
#include "cl_w24.h"

/* 02CFA0: CL_SendConsistencyInfo (ebx = msg) */
void CL_SendConsistencyInfo(sizebuf_t *msg)
{
    int i, start, length;
    consistency_t *pc;
    byte *p;
    char filename[260];
    vec3_t mins, maxs;
    byte md5[16];

    if (!cl_need_force_consistency_response)
        return;
    cl_need_force_consistency_response = 0;
    *(byte *)SZ_GetSpace(msg, 1) = clc_fileconsistency;
    start = msg->cursize;
    p = SZ_GetSpace(msg, 2);
    p[0] = 0;
    p[1] = 0;
    MSG_StartBitWritingInline(msg);
    for (i = 0; i < cl_num_consistency; i++) {
        pc = &cl_consistency_list[i];
        MSG_WriteBits(1, 1);
        MSG_WriteBits(pc->orig_index, 12);
        if (pc->issound)
            Q_snprintf(filename, 260, "sound/%s", pc->filename);
        else {
            Q_strncpyInline(filename, pc->filename, 259);
            filename[259] = 0;
        }
        switch (pc->check_type) {
        case 0:
            MD5_Hash_File(md5, filename, 0, 0);
            pc->value = *(int *)md5;
            MSG_WriteBits(pc->value, 32);
            break;
        case 1:
        case 2:
        case 3:
            if (!R_GetStudioBounds(filename, mins, maxs)) {
                Host_Error("Unable to find %s\n", filename);
                return;
            }
            for (int k = 0; k < 12; k++)
                MSG_WriteBits(((byte *)mins)[k], 8);
            for (int k = 0; k < 12; k++)
                MSG_WriteBits(((byte *)maxs)[k], 8);
            break;
        default:
            Host_Error("Unknown consistency type %i\n", pc->check_type);
            return;
        }
    }
    MSG_WriteBits(0, 1);
    MSG_EndBitWritingInline();
    length = msg->cursize - start - 2;
    *(short *)(msg->data + start) = length;
    COM_Munge(msg->data + start + 2, length, cl_servercount);   /* 040050 (w40: was misnamed COM_Munge2) */
}

/* 02D350: CL_RegisterResources (eax = msg) - all resources are on hand: set up the world model and ask for spawn */
void CL_RegisterResources(sizebuf_t *msg)
{
    int crc;

    if (cls_dl_custom) {
        cls_dl_custom = 0;
        return;
    }
    if (cls_signon == 2 && cls_state == ca_active)
        return;
    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
    if (!cls_demoplayback)
        CL_SendConsistencyInfo(msg);
    cl_worldmodel = cl_model_precache[1];
    *(model_t **)(cl_entities + 0x70C) = cl_model_precache[1];   /* cl_entities[0].model */
    if (!cl_worldmodel)
        Sys_Error("Client world model is NULL\n");
    Unk_0C3B10();
    CL_PrecacheBSPModels((const char *)cl_model_precache[1]);    /* its name */
    if (cls_state == 1)
        return;
    UI_LoadXPR("PieMenuUI");
    Unk_04F8D0();
    cl_551D9C = 0;
    if (!cls_td_unk[0]) {
        crc = cl_77F7C0;   /* cl.mapCRC */
        *(byte *)SZ_GetSpace(msg, 1) = clc_stringcmd;
        COM_Munge2((byte *)&crc, 4, (-1 - cl_servercount) & 0xFF);
        MSG_WriteString(msg, va("spawn %i %i", cl_servercount, crc));
    }
    Unk_033A50();
    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
}

/* 02D580: CL_BatchUploadRequest - asks the server for every missing resource it may send (files by CL_CheckFile,
 * custom decals by their MD5), moves the rest to the on-hand list, and registers the resources if nothing is asked */
void CL_BatchUploadRequest(void)
{
    resource_t *p, *n;
    sizebuf_t msg;
    char szMD5[256];
    byte data[65536];

    memset(&msg, 0, sizeof(msg));
    msg.buffername = "Client to Server Resource Batch";
    msg.data = data;
    msg.maxsize = sizeof(data);
    msg.cursize = 0;
    for (p = cl_resourcesneeded.pNext; p && p != &cl_resourcesneeded; p = n) {
        n = p->pNext;
        if (p->ucFlags & RES_WASMISSING) {
            if (cls_state != ca_active || cl_download_ingame.value != 0.0f) {
                switch (p->type) {
                case 0:   /* t_sound */
                    if (p->szFileName[0] == '*' || CL_CheckFile(&msg, va("sound/%s", p->szFileName)))
                        CL_MoveToOnHandList(p);
                    break;
                case 1:   /* t_skin */
                    CL_MoveToOnHandList(p);
                    break;
                case 2:   /* t_model */
                    if (p->szFileName[0] == '*' || CL_CheckFile(&msg, p->szFileName))
                        CL_MoveToOnHandList(p);
                    break;
                case 3:   /* t_decal: a player's logo, from custom.hpk or the server */
                    if (HPAK_GetDataPointer("custom.hpk", p, 0, 0))
                        CL_MoveToOnHandList(p);
                    else if (!(p->ucFlags & RES_REQUESTED)) {
                        Q_snprintf(szMD5, sizeof(szMD5), "!MD5%s", COM_BinPrintf(p->rgucMD5_hash, 16));
                        *(byte *)SZ_GetSpace(&msg, 1) = clc_stringcmd;
                        MSG_WriteString(&msg, va("dlfile %s", szMD5));
                        p->ucFlags |= RES_REQUESTED;
                    }
                    break;
                case 4:   /* t_generic */
                    if (!CL_IsSafeFileToDownload(p->szFileName)) {
                        CL_RemoveFromResourceList(p);
                        Con_Printf("Invalid file type...skipping download of %s\n", p->szFileName);
                        free(p);
                        break;
                    }
                    /* fall through */
                case 5:   /* t_eventscript */
                    if (CL_CheckFile(&msg, p->szFileName))
                        CL_MoveToOnHandList(p);
                    break;
                }
                continue;
            }
            Con_Printf("Skipping in game download of %s\n", p->szFileName);
        }
        CL_RemoveFromResourceList(p);
        CL_AddToResourceList(p, &cl_resourcesonhand);
    }
    if (cls_state == 1)
        return;
    if (!msg.cursize && CL_PrecacheResources())
        CL_RegisterResources(&msg);
    if (cls_td_unk[0])
        return;
    /* Netchan_CreateFragments(false, &cls.netchan, &msg), inlined */
    if (cls_netchan_message.cursize > 0) {
        Netchan_CreateFragments_(cls_netchan, &cls_netchan_message);
        cls_netchan_message.cursize = 0;
    }
    Netchan_CreateFragments_(cls_netchan, &msg);
    Netchan_FragSend(cls_netchan);
}

/* 02D800: CL_StartResourceDownloading - totals the missing resources and starts asking for them (Xbox: no message
 * argument); a custom (logo) download keeps the connection state */
void CL_StartResourceDownloading(int bCustom)
{
    resourceinfo_t ri;

    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
    cls_dl_nTotalSize = COM_SizeofResourceList(&cl_resourcesneeded, &ri);
    cls_dl_nTotalToTransfer = 0;
    if (!bCustom) {
        cls_state = 4;   /* ca_uninitialized */
        cls_dl_custom = 0;
        g_551F9C = 0;
    } else
        cls_dl_custom = 1;
    cls_dl_fLastStatusUpdate = (float)realtime;
    cls_dl_doneregistering = 0;
    cls_dl_nRemainingToTransfer = 0;
    memset(cls_dl_rgStats, 0, sizeof(cls_dl_rgStats));
    cls_dl_nCurStat = 0;
    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
    CL_BatchUploadRequest();
}

/* 02D960: CL_ParseConsistencyInfo - the resources the server wants checked (indices into the needed list, delta
 * coded); models in the list get their CRC tracked, the others stop being tracked */
void CL_ParseConsistencyInfo(void)
{
    resource_t *pResource, *pPrev = 0;
    int index, lastcheck = 0, skip, k;
    byte nullbuffer[32];
    consistency_t *pc;

    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
    memset(nullbuffer, 0, sizeof(nullbuffer));
    pResource = cl_resourcesneeded.pNext;
    cl_need_force_consistency_response = MSG_ReadBits(1) != 0;
    if (!cl_need_force_consistency_response)
        return;
    while (MSG_ReadBits(1)) {
        if (MSG_ReadBits(1))
            index = MSG_ReadBits(5) + lastcheck;
        else
            index = MSG_ReadBits(10);
        skip = index - lastcheck;
        lastcheck = index;
        for (; skip > 0; skip--) {
            if (pResource != pPrev && strstr(pResource->szFileName, "models/"))
                mod_known_info[MOD_KNOWN_INDEX(Mod_FindName(pResource->szFileName, 0))].shouldCRC = 0;
            pResource = pResource->pNext;
        }
        pPrev = pResource;
        if (strstr(pResource->szFileName, "models/"))
            mod_known_info[MOD_KNOWN_INDEX(Mod_FindName(pResource->szFileName, 0))].shouldCRC = 1;
        if (cl_num_consistency >= 512) {
            Host_Error("Consistency:  server sent too many filenames\n");
            return;
        }
        pc = &cl_consistency_list[cl_num_consistency++];
        memset(pc, 0, sizeof(*pc));
        pc->filename = pResource->szFileName;
        pc->issound = pResource->type == 0;
        pc->orig_index = index;
        pc->value = 0;
        if (pResource->type == 2) {   /* t_model: the bounds check type is in the munged reserved bytes */
            for (k = 31; k >= 0; k--)
                if (nullbuffer[k] != pResource->rguc_reserved[k])
                    break;
            if (k >= 0) {
                COM_UnMunge(pResource->rguc_reserved, 32, cl_servercount);
                pc->check_type = pResource->rguc_reserved[0];
            }
        }
    }
    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
}

/* 02DC00: CL_ParseResourceList - svc_resourcelist: the resources the server uses (bit coded), then the consistency
 * list; starts downloading what is missing */
void CL_ParseResourceList(void)
{
    int i, total, k;
    resource_t *p;

    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
    MSG_StartBitReadingInline(&net_message);
    total = MSG_ReadBits(12);
    for (i = 0; i < total; i++) {
        p = malloc(sizeof(resource_t));
        memset(p, 0, sizeof(resource_t));
        p->type = MSG_ReadBits(4);
        Q_strncpyInline(p->szFileName, MSG_ReadBitStringInline(), 63);
        p->szFileName[63] = 0;
        p->nIndex = MSG_ReadBits(12);
        p->nDownloadSize = MSG_ReadBits(24);
        p->ucFlags = MSG_ReadBits(3) & ~RES_WASMISSING;
        if (p->ucFlags & RES_CUSTOM)
            for (k = 0; k < 16; k++)
                p->rgucMD5_hash[k] = MSG_ReadBits(8);
        if (MSG_ReadBits(1))
            for (k = 0; k < 32; k++)
                p->rguc_reserved[k] = MSG_ReadBits(8);
        CL_AddToResourceList(p, &cl_resourcesneeded);
    }
    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
    CL_ParseConsistencyInfo();
    MSG_EndBitReadingInline(&net_message);
    CL_StartResourceDownloading(0);
}

/* 02DEA0: CL_RemoveCustomization - unlinks and frees one of a player's customizations (a logo: its decals and its
 * wad cache too) */
void CL_RemoveCustomization(int nPlayerNum, customization_t *pRemove)
{
    customization_t *pList = CL_PLAYERCUSTOM(nPlayerNum), *pNext;
    w24_cachewad_t *pWad;
    int i;

    while (pList->pNext) {
        if (pList->pNext != pRemove) {
            pList = pList->pNext;
            continue;
        }
        pNext = pRemove->pNext;
        if (pRemove->bInUse) {
            if (pRemove->pBuffer)
                free(pRemove->pBuffer);
            if (pRemove->bInUse && pRemove->pInfo) {
                if (pRemove->resource.type == 3) {   /* t_decal */
                    if (cls_state == ca_active)
                        R_DecalRemoveAll(~nPlayerNum);
                    pWad = pRemove->pInfo;
                    free(pWad->lumps);
                    for (i = 0; i < pWad->cacheCount; i++)
                        if (Cache_Check(&pWad->cache[i].cache))
                            Cache_Free(&pWad->cache[i].cache);
                    free(pWad->name);
                    free(pWad->cache);
                }
                free(pRemove->pInfo);
            }
        }
        free(pRemove);
        pList->pNext = pNext;
    }
}

/* 02DFE0: CL_ParseCustomization - svc_customization (to 02E22F; Ghidra splits it at 02E0D5): a player's logo; used from custom.hpk when
 * it is there, otherwise requested from the server */
void CL_ParseCustomization(void)
{
    int i, bFound = 0, k;
    resource_t *pRes;
    customization_t *pList;

    i = MSG_ReadByteInline();
    if (i < 0 || i >= CL_MAXPLAYERS) {
        Host_Error("Bogus player index during customization parsing.\n");
        return;
    }
    pRes = malloc(sizeof(resource_t));
    memset(pRes, 0, sizeof(resource_t));
    pRes->type = MSG_ReadByteInline();
    Q_strncpyInline(pRes->szFileName, MSG_ReadString(), 63);
    pRes->szFileName[63] = 0;
    pRes->nIndex = MSG_ReadShort();
    pRes->nDownloadSize = MSG_ReadLong();
    pRes->ucFlags = MSG_ReadByteInline() & ~RES_WASMISSING;
    pRes->pNext = pRes->pPrev = 0;
    if (pRes->ucFlags & RES_CUSTOM)
        MSG_ReadBuf(16, pRes->rgucMD5_hash);
    pRes->playernum = i;
    if (cl_allowdownload.value == 0.0f || (cls_state == ca_active && cl_download_ingame.value == 0.0f)) {
        free(pRes);
        return;
    }
    pList = CL_PlayerHasCustomization(i, pRes->type);
    if (pList)
        CL_RemoveCustomization(i, pList);
    for (pList = CL_PLAYERCUSTOM(pRes->playernum)->pNext; pList; pList = pList->pNext) {
        for (k = 15; k >= 0; k--)
            if (pList->resource.rgucMD5_hash[k] != pRes->rgucMD5_hash[k])
                break;
        if (k < 0) {
            bFound = 1;
            break;
        }
    }
    if (HPAK_GetDataPointer("custom.hpk", pRes, 0, 0)) {
        if (!bFound)
            COM_CreateCustomization(CL_PLAYERCUSTOM(pRes->playernum), pRes, pRes->playernum, FCUST_FROMHPAK, 0, 0);
        free(pRes);
        return;
    }
    pRes->ucFlags |= RES_WASMISSING;
    CL_AddToResourceList(pRes, &cl_resourcesneeded);
    Con_Printf("Requesting %s from server\n", pRes->szFileName);
    CL_StartResourceDownloading(1);
}

/* 02E2E0: CL_ReallocateDynamicData (eax = nMaxClients) - entity array for the server's player count */
void CL_ReallocateDynamicData(int nMaxClients)
{
    int size;

    cl_max_edicts = nMaxClients * 15 + 785;   /* COM_EntsForPlayerSlots */
    if (cl_max_edicts <= 0)
        Sys_Error("CL_ReallocateDynamicData allocating 0 entities");
    if (cl_entities)
        Con_Printf("CL_Reallocate cl_entities\n");
    size = cl_max_edicts * 0x74C;   /* sizeof(cl_entity_t) */
    cl_entities = malloc(size);
    memset(cl_entities, 0, size);
    CL_AllocEntityBuffer551EF4(cl_max_edicts);
    memset(cl_frames, 0, cl_update_backup * FRAME_SIZE);
}

/* 02E3A0: CL_CheckGameDirectory (esi = gamedir) - disconnects when the server runs another game */
void CL_CheckGameDirectory(const char *gamedir)
{
    char szGD[260];

    if (!gamedir || !gamedir[0]) {
        Con_Printf("Server didn't specify a gamedir, assuming no change\n");
        return;
    }
    COM_FileBase(com_gamedir, szGD);
    if (Q_strncasecmp(gamedir, szGD, 99999)) {
        Con_Printf("Server is running game %s.  Restart in that game to connect.\n", gamedir);
        CL_Disconnect();
        if (sv_active)
            Host_ShutdownServer(0);
    }
}

/* 02E440: CL_BuildMapPreloadList - *ppList = the reslist files to preload (Xbox): the multiplayer preloads, the
 * current map, every other existing map of the map cycle, then mp_maps.txt; 0 if out of memory */
int CL_BuildMapPreloadList(char **ppList, char *mapcycle, const char *curmap)
{
    char szLine[0x20C];
    char szGameDir[260];
    char szMap[0x200];
    char *data;
    int len = strlen(mapcycle), n;

    COM_FileBase(com_gamedir, szGameDir);
    if (!mapcycle || !len)
        return 1;
    sprintf(szLine, "%s\\%s\\%s%s\r\n%s\\%s\\%s%s\r\n", g_szReslistsDir, szGameDir, g_szPreloadsName, g_szReslistExt,
        g_szReslistsDir, szGameDir, curmap, g_szReslistExt);
    n = strlen(szLine) + 1;
    *ppList = malloc(n);
    memset(*ppList, 0, n);
    if (!*ppList)
        return 0;
    strcpy(*ppList, szLine);
    data = COM_Parse(mapcycle);
    while (strlen(eng_com_token)) {
        strncpy(szLine, eng_com_token, 0x20B);
        szLine[0x20B] = 0;
        if (COM_TokenWaiting(data))
            data = COM_Parse(data);
        if (CL_MapFileExists(szLine) && strcmp(curmap, szLine)) {
            sprintf(szMap, "%s\\%s\\%s%s\r\n", g_szReslistsDir, szGameDir, szLine, g_szReslistExt);
            *ppList = realloc(*ppList, strlen(*ppList) + strlen(szMap) + 2);
            if (!*ppList)
                return 0;
            strcpy(*ppList + strlen(*ppList), szMap);
        }
        data = COM_Parse(data);
    }
    sprintf(szLine, "%s\\%s\\mp_maps.txt\r\n", g_szReslistsDir, szGameDir);
    *ppList = realloc(*ppList, strlen(*ppList) + strlen(szLine) + 2);
    strcpy(*ppList + strlen(*ppList), szLine);
    return 1;
}

/* 02EF00: CL_ParseBaseline - svc_spawnbaseline: every entity's baseline (delta coded from a null state) and the
 * instanced baselines.  As in the original, only the last entity parsed gets its baseline copied into prevstate and
 * curstate (the original then uses an uninitialised pointer when the list is empty; here that copy is skipped). */
void CL_ParseBaseline(void)
{
    delta_t **ppentity, **ppplayer, **ppcustom;
    byte nullstate[ES_SIZE];
    byte *ent = 0;
    int newnum, entitytype, i;

    ppentity = DELTA_LookupRegistration("entity_state_t");
    ppplayer = DELTA_LookupRegistration("entity_state_player_t");
    ppcustom = DELTA_LookupRegistration("custom_entity_state_t");
    memset(nullstate, 0, sizeof(nullstate));
    MSG_StartBitReadingInline(&net_message);
    if (g_37A5B8 < 0)
        g_37A5B8 = 0;
    sprintf(g_progressText, "PROGRESS BAR: changed status text to %s\n", "#GameUI_ParseBaseline");
    cl_highentity = 0;
    while (MSG_PeekBits(16) != 0xFFFF) {
        newnum = MSG_ReadBits(11);
        if (newnum > cl_highentity)
            cl_highentity = newnum;
        ent = CL_EntityNum(newnum);
        entitytype = MSG_ReadBits(2);
        if (entitytype & ENTITY_BEAM)
            DELTA_ParseDelta(nullstate, ent + ENT_BASELINE, *ppcustom);
        else if (newnum >= 1 && newnum <= cl_maxclients)
            DELTA_ParseDelta(nullstate, ent + ENT_BASELINE, *ppplayer);
        else
            DELTA_ParseDelta(nullstate, ent + ENT_BASELINE, *ppentity);
        ent[ENT_BASELINE + ES_ENTITYTYPE] = (byte)entitytype;
    }
    MSG_ReadBits(16);
    memset(cl_instanced_baseline, 0, 0xFB0 * 4);   /* 64 states */
    cl_instanced_baseline_number = MSG_ReadBits(6);
    for (i = 0; i < cl_instanced_baseline_number; i++)
        DELTA_ParseDelta(nullstate, cl_instanced_baseline + ES_SIZE * i, *ppentity);
    MSG_EndBitReadingInline(&net_message);
    if (ent) {
        memcpy(ent + ENT_CURSTATE, ent + ENT_BASELINE, ES_SIZE);
        memcpy(ent + ENT_PREVSTATE, ent + ENT_BASELINE, ES_SIZE);
    }
}

/* 030910: CL_Parse_Disconnect - svc_disconnect */
void CL_Parse_Disconnect(void)
{
    host_6CE278 = 0;
    host_6CE240 = 0;
    host_6CE288 = 0;
    COM_ExplainDisconnection(1, "#GameUI_DisconnectedFromServer");
    Host_EndGame("Server disconnected\n");
}

/* 030940: CL_Parse_Version - svc_version */
void CL_Parse_Version(void)
{
    int i = MSG_ReadLong();
    if (i != PROTOCOL_VERSION)
        Host_Error("CL_Parse_Version: Server is protocol %i instead of %i\n", i, PROTOCOL_VERSION);
}

/* 030A00: CL_Parse_SetView - svc_setview */
void CL_Parse_SetView(void)
{
    cl_viewentity = MSG_ReadShortInline();
}

/* 030A50: CL_Parse_Print - svc_print */
void CL_Parse_Print(void)
{
    Con_Printf("%s", MSG_ReadString());
}

/* 030A70: CL_Parse_CenterPrint - svc_centerprint */
void CL_Parse_CenterPrint(void)
{
    SCR_CenterPrint(MSG_ReadString());
}

/* 030A80: CL_Parse_StuffText - svc_stufftext */
void CL_Parse_StuffText(void)
{
    Cbuf_AddText(MSG_ReadString());
}

/* 030A90: CL_Parse_ServerInfo - svc_serverinfo */
void CL_Parse_ServerInfo(void)
{
    CL_ParseServerInfo();
    vid_recalc_refdef = 1;
    g_377D00 = 1.0f;
}

/* 030BD0: CL_Parse_AddAngle - svc_addangle: turns the view (yaw) */
void CL_Parse_AddAngle(void)
{
    cl_viewangles[1] = (xreal)MSG_ReadHiresAngle() + cl_viewangles[1];
}

/* 030D40: CL_Parse_StopSound - svc_stopsound: the entity/channel short is skipped (Xbox) */
void CL_Parse_StopSound(void)
{
    if (msg_readcount + 2 > net_message.cursize) {
        msg_badread = 1;
        return;
    }
    msg_readcount += 2;
}

/* 030DA0: CL_Parse_SetPause - svc_setpause */
void CL_Parse_SetPause(void)
{
    cl_paused = MSG_ReadByteInline();
}

/* 031030: CL_Parse_Intermission - svc_intermission */
void CL_Parse_Intermission(void)
{
    int recalc = vid_recalc_refdef == 0;
    cl_intermission = 1;
    g_bShotFired = 0;
    vid_recalc_refdef = recalc;
}

/* 031060: CL_Parse_Finale - svc_finale */
void CL_Parse_Finale(void)
{
    cl_intermission = 2;
    vid_recalc_refdef = 1;
    SCR_CenterPrint(MSG_ReadString());
}

/* 031090: CL_Parse_Cutscene - svc_cutscene */
void CL_Parse_Cutscene(void)
{
    cl_intermission = 3;
    vid_recalc_refdef = 1;
    SCR_CenterPrint(MSG_ReadString());
}

/* 0310C0: CL_Parse_PacketEntities - svc_packetentities */
void CL_Parse_PacketEntities(void)
{
    cls_playerbits = 0;
    CL_ParsePacketEntities(0, &cls_playerbits);
    CL_25BF0();
}

/* 0310E0: CL_Parse_DeltaPacketEntities - svc_deltapacketentities */
void CL_Parse_DeltaPacketEntities(void)
{
    cls_playerbits = 0;
    CL_ParsePacketEntities(1, &cls_playerbits);
    CL_25BF0();
}

/* 031100: CL_Parse_Choke - svc_choke: marks the frame of the last incoming packet choked */
void CL_Parse_Choke(void)
{
    *(int *)(FRAME(cls_incoming_sequence % cl_update_backup) + 0x14) = 1;   /* frame_t.choked */
}

/* 030ED0: CL_Parse_Restore - svc_restore */
void CL_Parse_Restore(void)
{
    CL_Restore(MSG_ReadString());
}
