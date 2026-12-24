/* cl_parse_w27.c - client message parsing continued (cl_parse.c 0x02E780..), agent w27 */
#include "cl_w27.h"

/* 02E780: CL_ParseServerInfo - svc_serverinfo: protocol, server count, map checksum, player slots, game directory and
 * map name.  Xbox: loads the map's D:\<map>.sxwad, preloads the map cycle's reslists, and answers the server's Live
 * receipt request (a module hash that differs from the expected one asks for "!ModuleC.dll" and ends the session). */
void CL_ParseServerInfo(void)
{
    char szWad[260] = "D:\\";
    char szName[512];
    byte receipt[0x80];
    char szCurMap[260];
    char cmd[64];
    byte key[256];
    byte keylen;
    char *mapcycle, *pList = 0, *base, *end, *d;
    const char *s;
    int i, n;

    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
    HPAK_CheckSize("custom");
    if (g_37A5B8 < 0)
        g_37A5B8 = 0;
    sprintf(g_progressText, "PROGRESS BAR: changed status text to %s\n", "#GameUI_ParseServerInfo");
    CL_ClearState();
    ClientDLL_HudVidInit();
    cls_demowaiting = 0;
    i = MSG_ReadLong();
    if (i != PROTOCOL_VERSION && !cls_demoplayback) {
        Con_Printf("Server returned version %i, not %i\n", i, PROTOCOL_VERSION);
        return;
    }
    cl_servercount = MSG_ReadLong();
    if (cls_demoplayback)
        cl_servercount = gl_servercount;
    cl_mapCRC = MSG_ReadLong();
    if (msg_readcount + 16 > net_message.cursize)   /* MSG_ReadBuf, inlined */
        msg_badread = 1;
    else {
        Q_memcpy(cl_clientdllhash, net_message.data + msg_readcount, 16);
        msg_readcount += 16;
    }
    cl_maxclients = MSG_ReadByteInline();
    if (cl_maxclients < 1 || cl_maxclients > CL_MAXPLAYERS) {
        Con_Printf("Bad maxclients (%u) from server\n", cl_maxclients);
        return;
    }
    if (cl_maxclients > 1 && mp_decals.value < r_decals.value)
        Cvar_SetValue("r_decals", mp_decals.value);
    CL_FreeEntities();
    CL_ReallocateDynamicData(cl_maxclients);
    cl_playernum = MSG_ReadByte();
    COM_UnMunge3((byte *)&cl_mapCRC, 4, (-1 - cl_playernum) & 0xFF);
    for (i = 0; i < CL_MAXPLAYERS; i++)
        COM_ClearCustomizationList(CL_PLAYERCUSTOM(i), 1);
    cl_gametype = MSG_ReadByteInline();
    CL_CheckGameDirectory(MSG_ReadString());
    MSG_ReadString();   /* the host name */
    Q_strncpyInline(cl_levelname, MSG_ReadString(), 39);
    cl_levelname[39] = 0;

    /* the map's base name (COM_FileBase inlined: anything but a .bsp keeps its whole tail) */
    n = Q_strlenInline(cl_levelname);
    base = cl_levelname + n - 1;
    end = cl_levelname + n - 4;
    if (base != cl_levelname) {
        do {
            if (*base == '\\' || *base == '/') {
                if (base != cl_levelname)
                    base++;
                break;
            }
            base--;
        } while (base != cl_levelname);
    }
    if (base >= end || Q_strncasecmp(".bsp", end, 99999) || (n = end - base) > 259)
        n = 259;
    strncpy(szName, base, n);
    szName[n] = 0;
    for (d = szWad; *d; d++)   /* strcat, inlined twice */
        ;
    for (s = szName; (*d++ = *s++) != 0;)
        ;
    for (d = szWad; *d; d++)
        ;
    for (s = ".sxwad"; (*d++ = *s++) != 0;)
        ;
    SXWad_Load(szWad);
    Q_snprintf(szName, 260, "%s\\%s", com_gamedir, cl_levelname);
    ((xobj_strfn_t)g_pFileSystemXboxObj->vtbl[1])(g_pFileSystemXboxObj, szName);
    ((xobj_voidfn_t)g_pFileSystemXboxObj->vtbl[6])(g_pFileSystemXboxObj);
    mapcycle = MSG_ReadString();
    COM_FileBase(cl_levelname, szCurMap);
    Unk_0C3E90(szCurMap);
    if (cl_maxclients > 1) {
        /* the original leaves pList uninitialised (CL_BuildMapPreloadList does not set it for an empty map cycle) */
        if (CL_BuildMapPreloadList(&pList, mapcycle, szCurMap))
            ((fs_str2fn_t)((void *const *)g_pFileSystem->vtbl)[0xA4 / 4])(g_pFileSystem, pList, 1);
        if (pList)
            free(pList);
        ((fs_strfn_t)((void *const *)g_pFileSystem->vtbl)[0x98 / 4])(g_pFileSystem, szCurMap);
    }
    if (!CL_CheckCRCs())
        return;
    gl_servercount = cl_servercount;
    cls_state = 3;   /* ca_connected */
    if (cls_demoheader)
        ((fs_ptrfn_t)((void *const *)g_pFileSystem->vtbl)[0x30 / 4])(g_pFileSystem, (void *)cls_demoheader);
    cl_liveReceipt = MSG_ReadByteInline();
    if (cl_liveReceipt) {
        MSG_ReadBuf(1, &keylen);
        MSG_ReadBuf(keylen, key);
        n = g_pfnMakeReceipt(key, keylen, receipt, sizeof(receipt));
        for (i = 0; i < n; i++)
            Q_snprintf(szWad + 2 * i, 0x102 - 2 * i, "%02x", receipt[i]);
        szWad[2 * n] = 0;
        MSG_WriteByteInline(&cls_netchan_message, clc_stringcmd);
        Q_snprintf(szName, 0x1FF, "receipt %s", szWad);
        n = Q_strlenInline(szName) + 1;
        Q_memcpy(SZ_GetSpace(&cls_netchan_message, n), szName, n);   /* SZ_Write */
        if (msg_readcount + 16 > net_message.cursize)
            msg_badread = 1;
        else {
            Q_memcpy(cl_moduleHash, net_message.data + msg_readcount, 16);
            msg_readcount += 16;
        }
        if (cls_demoplayback) {
            cl_liveVerifyPending = 0;
            return;
        }
        if (!Q_memeqInline(cl_moduleHash, g_43EB9C, 16)) {
            cl_liveVerifyPending = 1;
            MSG_WriteByteInline(&cls_netchan_message, clc_stringcmd);
            Q_snprintf(cmd, 63, "%s %s", "dlfile", "!ModuleC.dll");
            cmd[63] = 0;
            MSG_WriteString(&cls_netchan_message, cmd);
            CL_LiveSessionEnd((int)cl_moduleHash);   /* 0B24E0's ecx is a 16-byte key (or 0) */
            return;
        }
        if (!g_43EB9C[4]) {
            cl_liveVerifyPending = 0;
            CL_Disconnect();
            return;
        }
    } else
        cl_liveVerifyPending = 0;
    MSG_WriteByteInline(&cls_netchan_message, clc_stringcmd);
    MSG_WriteString(&cls_netchan_message, "sendres");
    if (fs_startup_timings.value != 0.0f)
        Sys_FloatTime();
}

/* 02F160: CL_ParseStaticSound - svc_spawnstaticsound: queued while the level's sounds are not loaded yet */
void CL_ParseStaticSound(void)
{
    vec3_t org;
    int sound_num, ent, pitch, flags;
    float vol, atten;
    char name[64];
    const char *sfx;
    queuedstatic_t *q;

    org[0] = MSG_ReadCoordInline();
    org[1] = MSG_ReadCoordInline();
    org[2] = MSG_ReadCoordInline();
    sound_num = MSG_ReadShortInline();
    vol = (float)((xreal)MSG_ReadByteInline() * (double)(1.0 / 255));
    atten = (float)((xreal)MSG_ReadByteInline() * (1.0 / 64));
    ent = MSG_ReadShortInline();
    pitch = MSG_ReadByteInline();
    flags = MSG_ReadByteInline();
    if (flags & SND_SENTENCE) {
        Q_snprintf(name, sizeof(name), "!%s", g_sentenceNames[sound_num]);
        sfx = name;
    } else
        sfx = cl_sound_precache[sound_num];
    if (!g_bLevelSoundsLoaded5518A4 && cl_numQueuedStatic < 50) {
        q = &cl_queuedStatic[cl_numQueuedStatic++];
        q->origin[0] = org[0];
        q->origin[1] = org[1];
        q->origin[2] = org[2];
        q->sound_num = sound_num;
        q->vol = vol;
        q->atten = atten;
        q->ent = ent;
        q->pitch = pitch;
        q->flags = flags;
        return;
    }
    S_StartStaticSound(ent, 6, sfx, org, vol, atten, flags, pitch);   /* CHAN_STATIC */
}

/* 02F420: CL_StartQueuedStaticSounds - starts the static sounds queued by CL_ParseStaticSound */
void CL_StartQueuedStaticSounds(void)
{
    int i;
    vec3_t org;
    char name[64];
    const char *sfx;
    queuedstatic_t *q;

    for (i = 0; i < cl_numQueuedStatic; i++) {
        q = &cl_queuedStatic[i];
        org[0] = q->origin[0];
        org[1] = q->origin[1];
        org[2] = q->origin[2];
        if (q->flags & SND_SENTENCE) {
            Q_snprintf(name, sizeof(name), "!%s", g_sentenceNames[q->sound_num]);
            sfx = name;
        } else
            sfx = cl_sound_precache[q->sound_num];
        S_StartStaticSound(q->ent, 6, sfx, org, q->vol, q->atten, q->flags, q->pitch);
    }
}

/* 02F500: CL_ParseMovevars - svc_newmovevars: the floats are read without a bounds check (MSG_ReadFloat inlined) */
void CL_ParseMovevars(void)
{
    const byte *p = net_message.data;
    int c = msg_readcount, i;
    float *f = &movevars.gravity;

    for (i = 0; i < 16; i++, c += 4)   /* gravity .. waveHeight */
        MSG_GetFloatInline(&f[i], p + c);
    if (c + 1 > net_message.cursize) {
        msg_badread = 1;
        movevars.footsteps = -1;
    } else
        movevars.footsteps = p[c++];
    f = &movevars.rollangle;
    for (i = 0; i < 8; i++, c += 4)    /* rollangle .. skyvec_z */
        MSG_GetFloatInline(&f[i], p + c);
    msg_readcount = c;
    Q_strncpyInline(movevars.skyName, MSG_ReadString(), 31);
    movevars.skyName[31] = 0;
    if (movevars.zmax != gl_zmax.value)
        Cvar_SetValue("gl_zmax", movevars.zmax);
    if (movevars.waveHeight != gl_wateramp.value)
        Cvar_SetValue("gl_wateramp", movevars.waveHeight);
    if (cl_entities)
        *(float *)(cl_entities + 0x222) = gl_wateramp.value;   /* cl_entities[0] (the world), unaligned as in the original */
}

/* 02FA10: CL_ParseSoundFade - svc_soundfade */
void CL_ParseSoundFade(void)
{
    int percent = MSG_ReadByteInline();
    int hold = MSG_ReadByteInline();
    int out = MSG_ReadByteInline();
    int in = MSG_ReadByteInline();

    cl_fade_out = out;
    cl_fade_start = realtime;
    cl_fade_maxalpha = percent;
    cl_fade_hold = hold;
    cl_fade_in = in;
}

/* 02FAE0: CL_ParseDeltaDescription - svc_deltadescription: replaces a registered delta description */
void CL_ParseDeltaDescription(void)
{
    byte nullbuf[DELTA_DESCRIPTION_SIZE];
    char szDesc[256];
    char *s;
    delta_t **ppdesc;
    w27_delta_t *d;
    byte *pFields;
    int c, i;

    memset(nullbuf, 0, sizeof(nullbuf));
    s = MSG_ReadString();
    if (!s || !*s) {
        Host_Error("CL_Parse_DeltaDescription:  Illegible description name\n");
        return;
    }
    Q_strncpyInline(szDesc, s, 255);
    szDesc[255] = 0;
    ppdesc = DELTA_LookupRegistration(szDesc);
    if (ppdesc && *ppdesc)
        DELTA_FreeDescription(ppdesc);
    MSG_StartBitReading(&net_message);
    c = MSG_ReadBits(16);
    d = malloc(sizeof(w27_delta_t));
    memset(d, 0, sizeof(w27_delta_t));
    *ppdesc = (delta_t *)d;
    pFields = malloc(c * DELTA_DESCRIPTION_SIZE);
    memset(pFields, 0, c * DELTA_DESCRIPTION_SIZE);
    ((w27_delta_t *)*ppdesc)->dynamic = 1;
    ((w27_delta_t *)*ppdesc)->fieldCount = c;
    for (i = 0; i < c; i++)
        DELTA_ParseDelta(nullbuf, pFields + DELTA_DESCRIPTION_SIZE * i, (delta_t *)g_MetaDelta);
    ((w27_delta_t *)*ppdesc)->pdd = pFields;
    MSG_EndBitReadingInline(&net_message);
}

/* 02FEA0: CL_DumpMessageLoad_f - the messages received of each type and their size */
void CL_DumpMessageLoad_f(void)
{
    int i, total = 0;

    Con_Printf("-------- Message Load ---------\n");
    for (i = 0; i < 63; i++) {
        if (!msg_buckets[i])
            continue;
        Con_Printf("%i:%s: %i msgs:%.2fK\n", i, i <= SVC_LASTMSG ? cl_parsefuncs[i].pszname : "bogus #", msg_buckets[i],
            (double)((xreal)total_data[i] * (float)(1.0f / 1024)));
        total += msg_buckets[i];
    }
    Con_Printf("User messages:  %i:%.2fK\n", msg_buckets[63], (double)((xreal)total_data[63] * (float)(1.0f / 1024)));
    Con_Printf("------ End:  %i Total----\n", msg_buckets[63] + total);
}

/* 02FF50: CL_AddFrameMessageData - adds this frame's message bytes to the totals */
void CL_AddFrameMessageData(void)
{
    int i;
    for (i = 0; i < 64; i++)
        total_data[i] += frame_data[i];
}

/* 02FFB0: CL_ResetFrame (eax = frame) - a frame_t (0x1B60) for a newly received packet */
void CL_ResetFrame(byte *frame)
{
    *(double *)(frame + 8) = 0.0;          /* latency */
    *(int *)(frame + 0x10) = 0;
    *(double *)frame = realtime;           /* receivedtime */
    *(int *)(frame + 0x14) = 0;            /* choked */
    *(short *)(frame + 0x1B48) = 0;
    *(short *)(frame + 0x1B4C) = 0;
    *(short *)(frame + 0x1B4E) = 0;
    *(short *)(frame + 0x1B4A) = 0;
    *(short *)(frame + 0x1B50) = 0;
    *(short *)(frame + 0x1B54) = 0;
    *(short *)(frame + 0x1B52) = 0;
    *(short *)(frame + 0x1B58) = 0;
    *(double *)(frame + 0x10C8) = cl_mtime0;   /* time */
}

/* 030010: CL_MsgName (eax = cmd) - an svc_ or user message's name ("???" when unknown) */
char *CL_MsgName(int cmd)
{
    clUserMsg_t *p;

    Q_strcpyInline(cl_msgname, "???");
    if (cmd <= SVC_LASTMSG)
        Q_strncpyInline(cl_msgname, cl_parsefuncs[cmd].pszname, 255);
    else {
        for (p = gClientUserMsgs; p; p = p->next)
            if (p->iMsg == cmd)
                break;
        if (!p)
            return cl_msgname;
        Q_strncpyInline(cl_msgname, p->szName, 255);
    }
    cl_msgname[255] = 0;
    return cl_msgname;
}

/* 0300C0: CL_WriteErrorMessage (ebx = msg) - writes the message that failed to buffer.dat */
void CL_WriteErrorMessage(sizebuf_t *msg, int starting_count, int current_count)
{
    char name[260];
    char *p;
    FileHandle_t f;

    Q_snprintf(name, sizeof(name), "%s", "buffer.dat");
    for (p = name; *p; p++)
        if (*p == '/')
            *p = '\\';
    COM_CreatePath(name);
    f = FS_OpenW27(name, "wb");
    if (!f)
        return;
    FS_WriteW27(&starting_count, 4, f);
    FS_WriteW27(&current_count, 4, f);
    FS_WriteW27(msg->data, msg->cursize, f);
    FS_CloseW27(f);
    Con_Printf("Wrote erroneous message to %s\n", "buffer.dat");
}

/* 0301B0: CL_WriteMessageHistory - the last messages parsed, after a bad one (cmd) */
void CL_WriteMessageHistory(int starting_count, int cmd)
{
    int i;
    oldcmd_t *old;

    Con_Printf("Last %i messages parsed.\n", MSG_COUNT);
    for (i = MSG_COUNT - 1; i >= 1; i--) {
        old = &oldcmd[(currentcmd - i - 1) & (MSG_COUNT - 1)];
        Con_Printf("%i %04i %s\n", old->frame_number, old->starting_offset, CL_MsgName(old->command));
    }
    Con_Printf("BAD:  %3i:%s\n", msg_readcount - 1, CL_MsgName(cmd));
    if (developer.value != 0.0f)
        CL_WriteErrorMessage(&net_message, starting_count, msg_readcount - 1);
}

/* 030260: CL_ParseServerMessage - dispatches the svc_ messages of a packet (user messages above SVC_LASTMSG) and
 * counts their bytes */
void CL_ParseServerMessage(int normal_message)
{
    int starting_count = msg_readcount, cmd, start, i, bits;
    byte *frame;
    oldcmd_t *old;

    if (cl_shownet.value == 1.0f)
        Con_Printf("%i ", net_message.cursize);
    else if (cl_shownet.value == 2.0f)
        Con_Printf("------------------\n");
    memset(frame_data, 0, sizeof(frame_data));
    if (normal_message) {
        i = cls_incoming_sequence % cl_update_backup;
        if (cls_state == ca_active) {
            *(int *)(FRAME(i) + 0x10) = 1;   /* invalid */
            *(int *)(FRAME(i) + 0x14) = 0;   /* choked */
        } else
            CL_ResetFrame(FRAME(i));
    }
    for (;;) {
        if (msg_badread)
            Host_Error("CL_ParseServerMessage: Bad server message");
        start = msg_readcount;
        cmd = MSG_ReadByteInline();
        if (cmd == -1)
            break;
        if (cmd != 1) {   /* svc_nop */
            old = &oldcmd[currentcmd & (MSG_COUNT - 1)];
            old->command = cmd;
            old->starting_offset = start;
            old->frame_number = host_framecount;
            currentcmd++;
        }
        if (cmd > SVC_LASTMSG) {
            msg_buckets[63]++;
            DispatchUserMsg(cmd);
            frame_data[63] += msg_readcount - start;
            FRAME_MSGBYTES(FRAME(cl_parsecountmod), FRAME_MSGBYTES_USR) += msg_readcount - start;
            continue;
        }
        if (cl_shownet.value == 2.0f && Q_strlenInline(cl_parsefuncs[cmd].pszname) > 1)
            Con_Printf("%3i:%s\n", msg_readcount - 1, cl_parsefuncs[cmd].pszname);
        msg_buckets[cmd]++;
        if (cmd == 0) {   /* svc_bad */
            CL_WriteMessageHistory(starting_count, cmd);
            Host_Error("CL_ParseServerMessage: Illegible server message - %s\n", cl_parsefuncs[0].pszname);
        } else if (cl_parsefuncs[cmd].pfnParse)
            cl_parsefuncs[cmd].pfnParse();
        frame_data[cmd] += msg_readcount - start;
        frame = FRAME(cl_parsecountmod);
        switch (cmd) {
        case 40:   /* svc_packetentities */
        case 41:   /* svc_deltapacketentities: the player bits counted apart */
            FRAME_MSGBYTES(frame, FRAME_MSGBYTES_PACKETENTITIES) += msg_readcount - start;
            bits = cls_playerbits / 8;
            FRAME_MSGBYTES(FRAME(cl_parsecountmod), FRAME_MSGBYTES_PACKETENTITIES) -= bits;
            FRAME_MSGBYTES(FRAME(cl_parsecountmod), FRAME_MSGBYTES_PLAYERINFO) += bits;
            break;
        case 23:   /* svc_temp_entity */
            FRAME_MSGBYTES(frame, FRAME_MSGBYTES_TENTITY) += msg_readcount - start;
            break;
        case 6:    /* svc_sound */
            FRAME_MSGBYTES(frame, FRAME_MSGBYTES_SOUND) += msg_readcount - start;
            break;
        case 15:   /* svc_clientdata */
            FRAME_MSGBYTES(frame, FRAME_MSGBYTES_CLIENTDATA) += msg_readcount - start;
            break;
        case 3:    /* svc_event */
        case 21:   /* svc_event_reliable */
            FRAME_MSGBYTES(frame, FRAME_MSGBYTES_EVENT) += msg_readcount - start;
            break;
        }
    }
    if (cl_shownet.value == 2.0f && Q_strlenInline("END OF MESSAGE") > 1)
        Con_Printf("%3i:%s\n", msg_readcount - 1, "END OF MESSAGE");
    if (cls_state == ca_active)
        FRAME_MSGBYTES(FRAME(cl_parsecountmod), FRAME_MSGBYTES_TOTAL) += net_message.cursize;
    CL_AddFrameMessageData();
    if (!cls_demoplayback) {
        if (cls_state != ca_active)
            CL_WriteDemoStartup(starting_count, &net_message);
        if (cls_demorecording && !cls_demowaiting)
            CL_WriteDemoMessage(starting_count, &net_message);
    }
}

/* 030650: CL_ParseHLTV - svc_hltv: a proxy's commands */
void CL_ParseHLTV(void)
{
    switch (MSG_ReadByteInline()) {
    case 0:   /* HLTV_ACTIVE */
        cls_spectator = 1;
        break;
    case 1:   /* HLTV_STATUS: skipped */
        MSG_ReadLong();
        MSG_ReadShort();
        MSG_ReadWord();
        MSG_ReadLong();
        MSG_ReadLong();
        MSG_ReadWord();
        break;
    case 2:   /* HLTV_LISTEN */
        cls_signon = 2;
        NET_StringToAdr(MSG_ReadString(), &cls_hltvAddr);
        host_6CE278 = 0;
        host_6CE240 = 0;
        host_6CE288 = 0;
        break;
    default:
        Con_Printf(" CL_Parse_HLTV: unknown HLTV command.\n");
        break;
    }
}

/* 030700: CL_AdjustClock - moves cl.time toward the server clock by at most cl_fixtimerate ms a frame */
void CL_AdjustClock(void)
{
    double ad;
    xreal m, sign, adjust;
    int msec;

    if (cl_tdelta == 0.0 || cl_fixtimerate.value == 0.0f)
        return;
    ad = cl_tdelta < 0 ? -cl_tdelta : cl_tdelta;
    if (ad < 0.001)
        return;
    if (cl_fixtimerate.value < 0.0)
        cl_fixtimerate.value = 7.5f;
    msec = Q_ftol((xreal)cl_tdelta * 1000.0);
    sign = (xreal)msec < 0.0 ? 1.0 : -1.0;
    m = msec < 0 ? -(xreal)msec : (xreal)msec;
    if (!(m < cl_fixtimerate.value))
        m = cl_fixtimerate.value;
    adjust = m * 0.001 * sign;
    if ((adjust < 0 ? -adjust : adjust) < ad) {
        cl_tdelta = cl_tdelta + adjust;
        cl_time = cl_time + adjust;
    }
    if (cl_time < cl_oldtime)
        cl_oldtime = cl_time;
}

/* 030820: CL_ParseTime - svc_time (the float is read without a bounds check) */
void CL_ParseTime(void)
{
    float t;
    xreal d;

    cl_mtime1 = cl_mtime0;
    MSG_GetFloatInline(&t, net_message.data + msg_readcount);
    msg_readcount += 4;
    cl_mtime0 = t;
    if (cl_maxclients == 1)
        cl_time = cl_mtime0;
    d = (xreal)cl_time - cl_mtime0;
    if (cl_clockreset.value < (d < 0 ? -d : d)) {
        cl_time = cl_mtime0;
        cl_tdelta = 0.0;
    } else if (d != 0.0)
        cl_tdelta = d;
    if (cl_time < cl_oldtime)
        cl_oldtime = cl_time;
}

/* 030960: CL_ParseSendExtraInfo - svc_sendextrainfo: the fallback directory (only tested; the Xbox sets up its own
 * game directory) and the cheats flag (skipped: sv_cheats is set to 0) */
void CL_ParseSendExtraInfo(void)
{
    char *fallback = MSG_ReadString();
    char buf[32];

    if (msg_readcount + 1 > net_message.cursize)
        msg_badread = 1;
    else
        msg_readcount++;
    g_638198 = 0;
    Q_snprintf(buf, sizeof(buf), "%d", 0);
    Cvar_DirectSet(&sv_cheats, buf);
    if (fallback && *fallback)
        FileSystem_SetGameDirectory(fallback, com_gamedir[0] ? com_gamedir : 0);   /* COM_AddDefaultDir(fallback), inlined */
}

/* 030AB0: CL_ParseSetAngle - svc_setangle */
void CL_ParseSetAngle(void)
{
    int aim[2];

    cl_viewangles[0] = (float)((xreal)MSG_ReadShortInline() * (360.0 / 65536));
    cl_viewangles[1] = (float)((xreal)MSG_ReadShortInline() * (360.0 / 65536));
    cl_viewangles[2] = (float)((xreal)MSG_ReadShortInline() * (360.0 / 65536));
    g_pfnClient543170(aim);
    g_flAimYaw = aim[1];
    g_flAimPitch = aim[0];
}

/* 030BF0: CL_ParseCrosshairAngle - svc_crosshairangle (signed bytes, 1/5 degree) */
void CL_ParseCrosshairAngle(void)
{
    int c;

    if (msg_readcount + 1 > net_message.cursize) {
        msg_badread = 1;
        c = -1;
    } else
        c = (signed char)net_message.data[msg_readcount++];
    cl_crosshairangle[0] = (float)((xreal)c * 0.2);
    if (msg_readcount + 1 > net_message.cursize) {
        msg_badread = 1;
        c = -1;
    } else
        c = (signed char)net_message.data[msg_readcount++];
    cl_crosshairangle[1] = (float)((xreal)c * 0.2);
}

/* 030C90: CL_ParseLightStyle - svc_lightstyle */
void CL_ParseLightStyle(void)
{
    int i = MSG_ReadByteInline();

    if (i >= MAX_LIGHTSTYLES)
        Sys_Error("svc_lightstyle > MAX_LIGHTSTYLES");
    Q_strncpyInline(cl_lightstyle[i].map, MSG_ReadString(), 63);
    cl_lightstyle[i].map[63] = 0;
    cl_lightstyle[i].length = Q_strlenInline(cl_lightstyle[i].map);
}

/* 030DE0: CL_ParseSignonNum - svc_signonnum */
void CL_ParseSignonNum(void)
{
    int i = MSG_ReadByteInline();

    if (i <= cls_signon) {
        Con_Printf("Received signon %i when at %i\n", i, cls_signon);
        CL_Disconnect();
        if (sv_active)
            Host_ShutdownServer(0);
        return;
    }
    cls_signon = i;
    CL_SignonReply();
}

/* 030E60: CL_ParseCDTrack - svc_cdtrack */
void CL_ParseCDTrack(void)
{
    cl_cdtrack = MSG_ReadByteInline();
    cl_looptrack = MSG_ReadByteInline();
}

/* 030EE0: CL_ParseWeaponAnim - svc_weaponanim */
void CL_ParseWeaponAnim(void)
{
    int body;

    cl_weaponstarttime = 0;
    cl_weaponsequence = MSG_ReadByteInline();
    body = MSG_ReadByteInline();
    memcpy(cl_viewent_body, &body, 4);
}

/* 030F60: CL_ParseDecalName - svc_decalname */
void CL_ParseDecalName(void)
{
    int i = MSG_ReadByteInline();
    Draw_DecalSetName(i, MSG_ReadString());
}

/* 030FB0: CL_ParseRoomType - svc_roomtype */
void CL_ParseRoomType(void)
{
    Cvar_SetValue("room_type", (float)MSG_ReadShortInline());
}

/* 030900: CL_Parse_ClientData - svc_clientdata */
void CL_Parse_ClientData(void) { CL_ParseClientdata(); }
/* 030D70: CL_Parse_Particle - svc_particle */
void CL_Parse_Particle(void) { R_ParseParticleEffect(); }
/* 030D80: CL_Parse_SpawnBaseline - svc_spawnbaseline */
void CL_Parse_SpawnBaseline(void) { CL_ParseBaseline(); }
/* 030D90: CL_Parse_TempEntity - svc_temp_entity */
void CL_Parse_TempEntity(void) { CL_ParseTEnt(); }
/* 030E50: CL_Parse_SpawnStaticSound - svc_spawnstaticsound */
void CL_Parse_SpawnStaticSound(void) { CL_ParseStaticSound(); }
/* 031010: CL_Parse_NewUserMsg - svc_newusermsg */
void CL_Parse_NewUserMsg(void) { CL_ParseNewUserMsg(); }
/* 031020: CL_Parse_UpdateUserinfo - svc_updateuserinfo */
void CL_Parse_UpdateUserinfo(void) { CL_UpdateUserinfo(); }
/* 031120: CL_Parse_ResourceList - svc_resourcelist */
void CL_Parse_ResourceList(void) { CL_ParseResourceList(); }
/* 031130: CL_Parse_NewMovevars - svc_newmovevars */
void CL_Parse_NewMovevars(void) { CL_ParseMovevars(); }
/* 031140: CL_Parse_ResourceRequest - svc_resourcerequest */
void CL_Parse_ResourceRequest(void) { CL_SendResourceListBlock(); }
/* 031150: CL_Parse_Customization - svc_customization */
void CL_Parse_Customization(void) { CL_ParseCustomization(); }
/* 031160: CL_Parse_SoundFade - svc_soundfade */
void CL_Parse_SoundFade(void) { CL_ParseSoundFade(); }
/* 031A90: CL_Parse_HLTV - svc_hltv */
void CL_Parse_HLTV(void) { CL_ParseHLTV(); }
/* 031B70: CL_Parse_VoiceInit - svc_voiceinit: the codec name is skipped */
void CL_Parse_VoiceInit(void) { MSG_ReadString(); }

/* 02FCC0: CL_Restore (edx = fileName) - svc_restore: the decals saved with the game ("VALV" files), then the names
 * of the maps whose decals are loaded */
void CL_Restore(const char *fileName)
{
    FileHandle_t f;
    int header, version, decalCount, i, mapCount, index, texture;
    char name[16];
    short entity;
    byte depth, flags;
    vec3_t pos;
    void *tex;

    f = FS_OpenW27(fileName, "rb");
    if (f) {
        FS_SetVBufW27(f, 0, 0, 0x1000);
        FS_ReadW27(&header, 4, f);
        FS_ReadW27(&version, 4, f);
        if (header == 0x564C4156) {   /* "VALV" */
            FS_ReadW27(&decalCount, 4, f);
            for (i = 0; i < decalCount; i++) {
                FS_ReadW27(name, 16, f);
                FS_ReadW27(&entity, 2, f);
                FS_ReadW27(&depth, 1, f);
                FS_ReadW27(&flags, 1, f);
                FS_ReadW27(pos, 12, f);
                if (r_decals.value != 0.0f) {
                    index = Draw_DecalIndexFromName(name);
                    texture = Draw_DecalIndex(index);
                    tex = Draw_DecalTexture(texture);
                    R_DecalShoot_(tex, texture, entity, 0, pos, flags);
                }
            }
        }
        FS_CloseW27(f);
    }
    mapCount = MSG_ReadByteInline();
    for (i = 0; i < mapCount; i++)
        Con_Printf("Loading decals from %s\n", MSG_ReadString());
}
