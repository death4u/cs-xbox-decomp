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
