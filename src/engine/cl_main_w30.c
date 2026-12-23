/* cl_main_w30.c - client main (cl_main.c) continued; agent w30 */
#include "cl_w30.h"

/* 029310: CL_SendConnectPacket - "connect <protocol> <challenge> <protinfo> <userinfo>" (and the Steam key) */
void CL_SendConnectPacket(void)
{
    char data[2048];
    char szServerName[260];
    char protinfo[1024];
    char szProt[1024];
    byte authdata[1024 - 4];
    netadr_t adr;
    int len = 0, uniqueid = -1, steam = 0, port;

    memset(protinfo, 0, sizeof(protinfo));
    if (fs_startup_timings.value != 0.0f)
        g_connectStartTime = Sys_FloatTime();
    Q_strncpyInline(szServerName, cls_servername, sizeof(szServerName));
    szServerName[sizeof(szServerName) - 1] = 0;
    if (!Q_strcasecmp("local", cls_servername))
        Q_snprintf(szServerName, sizeof(szServerName), "%s", "localhost");
    if (!NET_StringToAdr(szServerName, &adr)) {
        Con_Printf("Unable to resolve %s\n", szServerName);
        cls_connect_time = -99999;
        cls_7847C8 = 0;
        cls_state = 1;   /* ca_disconnected */
        return;
    }
    if (adr.port == 0) {
        port = Q_atoi(PORT_SERVER);
        adr.port = (unsigned short)(((port & 0xFF) << 8) + ((port >> 8) & 0xFF));   /* BigShort */
    }
    switch (cls_authprotocol) {
    case 1:   /* a certificate */
        if (!g_pfnGetAuthData(authdata, &len)) {
            Con_Printf("Error retrieving connection auth data\n");
            CL_Disconnect_f();
            return;
        }
        uniqueid = g_pfnGetUniqueId();
        Q_strncpyInline(szProt, COM_BinPrintf(authdata, len), sizeof(szProt) - 1);
        szProt[sizeof(szProt) - 1] = 0;
        break;
    case 3:   /* Steam */
        if (!COM_CheckParm("-steam")) {
            Con_Printf("Can't construct appropriate connection request, must be running through STEAM\n");
            CL_Disconnect_f();
            return;
        }
        steam = 1;
        if ((unsigned int)cls_785B9C > 800) {
            Con_Printf("Error retrieving STEAM connection auth data, steamkeybuffersize is bogus (%i)\n", cls_785B9C);
            CL_Disconnect_f();
            return;
        }
        break;
    default:
        cls_authprotocol = 2;
        /* fall through */
    case 2:   /* the hashed CD key */
        len = strlen(CL_GetCDKeyHash());   /* (unused) */
        Q_strncpyInline(szProt, CL_GetCDKeyHash(), sizeof(szProt) - 1);
        szProt[sizeof(szProt) - 1] = 0;
        break;
    }
    Info_SetValueForStarKey(protinfo, "prot", va("%i", cls_authprotocol), sizeof(protinfo));
    Info_SetValueForStarKey(protinfo, "unique", va("%i", steam ? -1 : uniqueid), sizeof(protinfo));
    Info_SetValueForStarKey(protinfo, "raw", steam ? "steam" : szProt, sizeof(protinfo));
    if (cls_authprotocol != 2)
        Info_SetValueForStarKey(protinfo, "cdkey", CL_GetCDKeyHash(), sizeof(protinfo));
    cls_connect_time = realtime;
    Q_snprintf(data, sizeof(data), "%c%c%c%cconnect %i %i \"%s\" \"%s\"\n", 255, 255, 255, 255, PROTOCOL_VERSION,
        cls_challenge, protinfo, cls_userinfo);
    len = strlen(data);
    if (steam) {
        if ((unsigned int)(len + cls_785B9C) > sizeof(data)) {
            Con_Printf("CL_SendConnectPacket:  Potential buffer overrun (%i/%i>%i) copying steamkeybuffer into connection packet\n", len, cls_785B9C, (int)sizeof(data));
            CL_Disconnect();
            if (sv_active)
                Host_ShutdownServer(0);
            return;
        }
        memcpy(data + len, cls_steamkey, cls_785B9C);
        len += cls_785B9C;
    }
    NET_SendPacket(0, len, data, adr);   /* NS_CLIENT */
}

#ifdef DECOMP_TEST   /* the callers' tests stub the original */
void w30o_CL_SendConnectPacket(void);
#define CL_SendConnectPacket w30o_CL_SendConnectPacket
#endif

/* 0298F0: CL_CheckForResend - resends the challenge request (or the connect to the local server) */
void CL_CheckForResend(void)
{
    char szServerName[260];
    char data[2048];
    netadr_t adr;
    int port;

    if (cls_state == 1) {   /* ca_disconnected: a local game connects at once */
        if (!sv_active)
            return;
        cls_state = 2;   /* ca_connecting */
        g_551F9C = 0;
        Q_strncpyInline(cls_servername, "localhost", 0x103);
        cls_servername[0x103] = 0;
        cls_authprotocol = 2;
        CL_SendConnectPacket();
        return;
    }
    if (cls_state != 2)
        return;
    if (cls_multicastConnect) {
        if (!(realtime - cls_connect_time > 30.0))
            return;
        if (cls_challenge) {
            Con_Printf("Multicast failed. Falling back to unicast...\n");
            cls_multicastConnect = 0;
            CL_SendConnectPacket();
            return;
        }
        COM_ExplainDisconnection(1, "Joining multicast group failed after %.0f seconds.", 30.0);
        cls_connect_time = -99999;
        cls_7847C8 = 0;
        cls_state = 1;
        cls_multicastConnect = 0;
        return;
    }
    if (cl_resend.value < 1.5f)
        Cvar_SetValue("cl_resend", 1.5f);
    else if (cl_resend.value > 20.0f)
        Cvar_SetValue("cl_resend", 20.0f);
    if ((xreal)cl_resend.value > realtime - cls_connect_time)
        return;
    Q_strncpyInline(szServerName, cls_servername, sizeof(szServerName));
    szServerName[sizeof(szServerName) - 1] = 0;
    if (!Q_strcasecmp("local", cls_servername))
        Q_snprintf(szServerName, sizeof(szServerName), "%s", "localhost");
    if (!NET_StringToAdr(szServerName, &adr)) {
        Con_Printf("Bad server address\n");
        cls_state = 1;
        return;
    }
    if (adr.port == 0) {
        port = Q_atoi(PORT_SERVER);
        adr.port = (unsigned short)(((port & 0xFF) << 8) + ((port >> 8) & 0xFF));   /* BigShort */
    }
    if (cls_7847C8 >= 4) {   /* the connect retries */
        COM_ExplainDisconnection(1, "#GameUI_ConnectionFailed");
        cls_connect_time = -99999;
        cls_7847C8 = 0;
        cls_state = 1;
        return;
    }
    cls_connect_time = realtime;
    if (Q_strcasecmp("localhost", szServerName))
        Con_Printf(cls_7847C8 == 0 ? "Connecting to %s...\n" : "Retrying %s...\n", szServerName);
    cls_7847C8++;
    Q_snprintf(data, sizeof(data), COM_CheckParm("-steam") ? "%c%c%c%cgetchallenge steam\n" : "%c%c%c%cgetchallenge\n", 255, 255, 255, 255);
    NET_SendPacket(0, strlen(data), data, adr);
}

/* 02A280: CL_Rcon_f - "rcon <command>": asks the server (or rcon_address) for a challenge; CL_SendRcon sends the
 * command when it comes */
void CL_Rcon_f(void)
{
    netadr_t to;
    int port;

    if (!rcon_password.string) {
        Con_Printf("You must set 'rcon_password' before\nissuing an rcon command.\n");
        return;
    }
    if (!cmd_args_w30) {
        Con_Printf("Rcon:  Empty rcon string\n");
        return;
    }
    if (cls_state >= 3) {   /* ca_connected */
        if (strlen(rcon_address_cvar.string)) {
            if (!NET_StringToAdr(rcon_address_cvar.string, &to)) {
                Con_Printf("Unable to resolve rcon address %s\n", rcon_address_cvar.string);
                return;
            }
        } else
            to = cls_netchan_remote_address;
    } else {
        if (net_old_config != 1) {   /* NET_Config(true) */
            net_old_config = 1;
            if (!noip)
                NET_OpenIP();
            if (net_first_config) {
                net_first_config = 0;
                NET_GetLocalAddress();
            }
            net_configured = 1;
        }
        if (!strlen(rcon_address_cvar.string)) {
            Con_Printf("You must either be connected,\nor set the 'rcon_address' cvar\nto issue rcon commands\n");
            return;
        }
        if (!NET_StringToAdr(rcon_address_cvar.string, &to)) {
            Con_Printf("Unable to resolve rcon address %s\n", rcon_address_cvar.string);
            return;
        }
    }
    port = Q_ftol(rcon_port.value);
    if (!(short)port) {
        if (cls_state >= 3) {
            port = cls_netchan_remote_address.port;
            port = ((port & 0xFF) << 8) + ((port >> 8) & 0xFF);
        } else
            port = Q_atoi(PORT_SERVER);
    }
    to.port = (unsigned short)(((port & 0xFF) << 8) + ((port >> 8) & 0xFF));   /* BigShort */
    Q_strncpyInline(rcon_message, cmd_args_w30, sizeof(rcon_message) - 1);
    rcon_message[sizeof(rcon_message) - 1] = 0;
    rcon_address = to;
    Netchan_OutOfBandPrint(0, to, "challenge rcon\n");
}

/* the client's userinfo (Info_SetValueForKey as the compiler inlines it) */
static inline void Info_SetValueForKeyW30(char *s, const char *key, const char *value, int maxsize)
{
    if (key[0] == '*') {
        Con_Printf("Can't set * keys\n");
        return;
    }
    Info_SetValueForStarKey(s, key, value, maxsize);
}

/* 1141E0: an empty function (the dgamma commands) */
static void CL_Nop_f(void)
{
}

/* 02BA10: CL_Init - the client's userinfo, cvars and commands; clears the client state */
void CL_Init(void)
{
    int len;
    byte *titles;

    Info_SetValueForKeyW30(cls_userinfo, "name", "unnamed", MAX_INFO_STRING);
    Info_SetValueForKeyW30(cls_userinfo, "topcolor", "0", MAX_INFO_STRING);
    Info_SetValueForKeyW30(cls_userinfo, "bottomcolor", "0", MAX_INFO_STRING);
    Info_SetValueForKeyW30(cls_userinfo, "rate", "2500", MAX_INFO_STRING);
    Info_SetValueForKeyW30(cls_userinfo, "cl_updaterate", "20", MAX_INFO_STRING);
    Info_SetValueForStarKey(cls_userinfo, "cl_lw", "1", MAX_INFO_STRING);
    Info_SetValueForKeyW30(cls_userinfo, "cl_lc", "1", MAX_INFO_STRING);
    Info_SetValueForKeyW30(cls_userinfo, "_ah", ((g_fOnlineGame || g_bLive || g_iGameMode != 2) && g_552FA8) ? "1" : "0", MAX_INFO_STRING);
    g_netapi_requests = 0;
    g_netapi_responses = 0;
    CL_InitTEnts();
    Cvar_RegisterVariable(&ex_interp);
    Cvar_RegisterVariable(&ex_extrapmax);
    if (cl_551FF8) {
        free(cl_551FF8);
        cl_551FF8 = 0;
    }
    titles = COM_LoadFile("titles.txt", 2, &len);
    if (titles)
        TextMessageParse(titles, len);
    Sequence_ParseFile("global", 1);
    XBUI_InitCommands();
    Cvar_RegisterVariable(&cl_fixtimerate);
    Cvar_RegisterVariable(&cv_cl_showmessages);
    Cvar_RegisterVariable(&cl_name);
    Cvar_RegisterVariable(&cv_password);
    Cvar_RegisterVariable(&cv_team);
    Cvar_RegisterVariable(&cv_model);
    Cvar_RegisterVariable(&cv_skin);
    Cvar_RegisterVariable(&cv_topcolor);
    Cvar_RegisterVariable(&cv_bottomcolor);
    Cvar_RegisterVariable(&rate_cvar);
    Cvar_RegisterVariable(&cl_updaterate);
    Cvar_RegisterVariable(&cv_cl_lw);
    Cvar_RegisterVariable(&cv_cl_lc);
    Cvar_RegisterVariable(&cl_dlmax);
    Cvar_RegisterVariable(&fs_startup_timings);
    Cvar_RegisterVariable(&fs_lazy_precache);
    Cvar_RegisterVariable(&fs_precache_timings);
    Cvar_RegisterVariable(&cv_fs_perf_warnings);
    Cvar_RegisterVariable(&cv_cl_latency);
    Cvar_RegisterVariable(&cl_clockreset);
    Cvar_RegisterVariable(&cl_showevents);
    Cvar_RegisterVariable(&cv_cl_himodels);
    Cvar_RegisterVariable(&cv_cl_gaitestimation);
    Cvar_RegisterVariable(&cv_cl_idealpitchscale);
    Cvar_RegisterVariable(&cl_resend);
    Cvar_RegisterVariable(&cl_timeout);
    if (g_bTestMode)
        cl_timeout.value = 300.0f;
    Cvar_RegisterVariable(&cv_cl_cmdbackup);
    Cvar_RegisterVariable(&cl_shownet);
    Cvar_RegisterVariable(&rcon_address_cvar);
    Cvar_RegisterVariable(&rcon_port);
    Cvar_RegisterVariable(&cv_cl_solid_players);
    Cvar_RegisterVariable(&cv_cl_slist);
    Cvar_RegisterVariable(&cl_download_ingame);
    Cvar_RegisterVariable(&cl_allowdownload);
    Cvar_RegisterVariable(&cv_cl_allowupload);
    Cvar_RegisterVariable(&cl_gg);
    Cvar_RegisterVariable(&cv_cl_cmdrate);
    Cvar_RegisterVariable(&cv_cl_lightmin);
    Cvar_RegisterVariable(&cv_cl_aimrate);
    Cvar_RegisterVariable(&cv_cl_logresources);
    Cvar_RegisterVariable(&cv_cl_hdrbloom);
    Cvar_RegisterVariable(&cv_cl_hdrblur);
    Cvar_RegisterVariable(&cv_cl_dynamicgamma);
    Cvar_RegisterVariable(&cv_cl_dynamicgamma_bias);
    Cvar_RegisterVariable(&cv_cl_dynamicgamma_darkclamp);
    Cvar_RegisterVariable(&cv_cl_dynamicgamma_lightclamp);
    Cvar_RegisterVariable(&cv_cl_dynamicgamma_darkadjustdt);
    Cvar_RegisterVariable(&cv_cl_dynamicgamma_lightadjustdt);
    Cvar_RegisterVariable(&cv_cl_dynamicgamma_contrastadjustdt);
    Cvar_RegisterVariable(&cv_cl_dynamicgamma_darkthreshold);
    Cvar_RegisterVariable(&cv_cl_dynamicgamma_lightthreshold);
    Cvar_RegisterVariable(&cv_brighten_minrange);
    Cvar_RegisterVariable(&cv_brighten_maxrange);
    Cvar_RegisterVariable(&cv_brighten_ambient);
    Cvar_RegisterVariable(&cv_brighten_shade);
    Cvar_RegisterVariable(&cv_brighten_maxambient);
    Cvar_RegisterVariable(&cv_brighten_maxshade);
    Cvar_RegisterVariable(&cv_brighten);
    Cvar_RegisterVariable(&cv_r_shadows);
    Cvar_RegisterVariable(&cv_cl_exportprecaches);
    Cvar_RegisterVariable(&cv_cl_showfps);
    Cvar_RegisterVariable(&cv_cl_needinstanced);
    Cvar_RegisterVariable(&dev_overview);
    Cvar_RegisterVariable(&cv_cl_logofile);
    Cvar_RegisterVariable(&cv_cl_logocolor);
    ClientDLL_HudInit();
    Cmd_AddCommand("cl_rate", CL_Rate_f);
    Cmd_AddCommand("gamedir", CL_GameDir_f);
    Cmd_AddCommand("connect", CL_Connect_f);
    Cmd_AddCommand("increaseSensitivity", CL_IncreaseSensitivity_f);
    Cmd_AddCommand("decreaseSensitivity", CL_DecreaseSensitivity_f);
    Cmd_AddCommand("setNormalJoystickMode", CL_SetNormalJoystickMode_f);
    Cmd_AddCommand("setInvertedJoystickMode", CL_SetInvertedJoystickMode_f);
    Cmd_AddCommand("fullserverinfo", CL_FullServerinfo_f);
    Cmd_AddCommand("retry", CL_Retry_f);
    Cmd_AddCommand("disconnect", CL_Disconnect_f);
    Cmd_AddCommand("record", CL_Record_f);
    Cmd_AddCommand("stop", CL_Stop_f);
    Cmd_AddCommand("playdemo", CL_PlayDemo_f);
    Cmd_AddCommand("viewdemo", CL_ViewDemo_f);
    Cmd_AddCommand("dem_play", CL_DemPlay_f);
    Cmd_AddCommand("dem_pause", CL_DemPause_f);
    Cmd_AddCommand("dem_speed", CL_DemSpeed_f);
    Cmd_AddCommand("dem_start", CL_DemStart_f);
    Cmd_AddCommand("dem_back", CL_DemStart_f);
    Cmd_AddCommand("timedemo", CL_TimeDemo_f);
    Cmd_AddCommand("gg", CL_GG_f);
    Cmd_AddCommand("listdemo", CL_ListDemo_f);
    Cmd_AddCommand("appenddemo", CL_AppendDemo_f);
    Cmd_AddCommand("removedemo", CL_RemoveDemo_f);
    Cmd_AddCommand("swapdemo", CL_SwapDemo_f);
    Cmd_AddCommand("setdemoinfo", CL_SetDemoInfo_f);
    Cmd_AddCommand("listen", CL_Listen_f);
    Cmd_AddCommand("commentator", CL_Commentator_f);
    Cmd_AddCommand("snapshot", CL_TakeSnapshot_f);
    Cmd_AddCommand("startmovie", CL_StartMovie_f);
    Cmd_AddCommand("endmovie", CL_EndMovie_f);
    Cmd_AddCommand("entities", CL_PrintEntities_f);
    Cmd_AddCommand("rcon", CL_Rcon_f);
    Cmd_AddCommand("cl_messages", CL_DumpMessageLoad_f);
    Cmd_AddCommand("upload", CL_BeginUpload_f);
    Cmd_AddCommand("dgamma", CL_Nop_f);
    Cmd_AddCommand("dgamma_cleartargets", CL_Nop_f);
    Cmd_AddCommand("dgamma_addtarget", CL_Nop_f);
    Cvar_RegisterVariable(&cv_cl_smoothtime);
    Cvar_RegisterVariable(&cv_cl_nosmooth);
    Cvar_RegisterVariable(&cv_cl_showerror);
    memset(cl_state, 0, sizeof(cl_state));
    cl_resourcesneeded.pNext = cl_resourcesneeded.pPrev = &cl_resourcesneeded;
    cl_resourcesonhand.pNext = cl_resourcesonhand.pPrev = &cl_resourcesonhand;
    cls_datagram.buffername = "cls.datagram";
    cls_datagram.data = cls_datagram_buf;
    cls_datagram.maxsize = sizeof(cls_datagram_buf);
    cls_datagram.cursize = 0;
    *(short *)&cls_datagram.flags = 0;   /* a 16-bit store */
    cls_785BA0 = 0;
    cls_785BA4 = 0;
    DELTA_RegisterDescription("clientdata_t");
    DELTA_RegisterDescription("entity_state_t");
    DELTA_RegisterDescription("entity_state_player_t");
    DELTA_RegisterDescription("custom_entity_state_t");
    DELTA_RegisterDescription("usercmd_t");
    DELTA_RegisterDescription("weapon_data_t");
    DELTA_RegisterDescription("event_t");
}

/* 029EA0: CL_IncreaseSensitivity_f - cl_aimrate * 1.05, up to 2 */
void CL_IncreaseSensitivity_f(void)
{
    xreal v = (xreal)cv_cl_aimrate.value * 1.05f;

    if (!(v > 2.0f))
        cv_cl_aimrate.value = (float)v;
}

/* 029ED0: CL_DecreaseSensitivity_f - cl_aimrate / 1.05, down to 0.5 */
void CL_DecreaseSensitivity_f(void)
{
    xreal v = (xreal)cv_cl_aimrate.value * 0x1.e79e7cp-1f /* 0.95238101f: the float nearest 1/1.05, rounded up */;

    if (!(v < 0.5f))
        cv_cl_aimrate.value = (float)v;
}

/* 029F00: CL_SetNormalJoystickMode_f */
void CL_SetNormalJoystickMode_f(void)
{
    joypitchinvert->value = 0.0f;
}

/* 029F10: CL_SetInvertedJoystickMode_f */
void CL_SetInvertedJoystickMode_f(void)
{
    joypitchinvert->value = 1.0f;
}

/* 02B740: CL_FullServerinfo_f - "fullserverinfo <info string>": the server's info */
void CL_FullServerinfo_f(void)
{
    if (Cmd_ArgcInline() != 2) {
        Con_Printf("usage: fullserverinfo <complete info string>\n");
        return;
    }
    Q_strncpyInline(cl_serverinfo, Cmd_ArgvInline(1), sizeof(cl_serverinfo) - 1);
    cl_serverinfo[sizeof(cl_serverinfo) - 1] = 0;
}

/* 02B850: CL_GameDir_f - "gamedir <dir>": disconnects and changes the game directory */
void CL_GameDir_f(void)
{
    if (Cmd_ArgcInline() != 2) {
        Con_Printf("gamedir is %s\n", com_gamedir);
        return;
    }
    CL_Disconnect();
    if (sv_active)
        Host_ShutdownServer(0);
    Con_Printf("Setting gamedir to %s\n", Cmd_ArgvInline(1));
    CL_CheckGameDirectory(Cmd_ArgvInline(1));
}

/* 02B950: CL_Rate_f - "cl_rate <num>": the netchan's rate (1000..20000; 0 = 9999) */
void CL_Rate_f(void)
{
    static const char *const fmt = "cl_rate:  Maximum %f, Minimum %f\n";   /* (the original passes ints) */
    xreal v;

    if (Cmd_ArgcInline() != 2) {
        Con_Printf("Usage:  cl_rate <num>\nClient to server transmission rate (bytes/sec)\nCurrent:  %.5f\n", cls_netchan_rate);
        return;
    }
    v = Q_atof(Cmd_ArgvInline(1));
    if (v == 0.0f) {
        cls_netchan_rate = 9999.0f;
        return;
    }
    if (v < 1000.0f || v > 20000.0f) {
        Con_Printf(fmt, 20000, 1000);
        return;
    }
    cls_netchan_rate = (double)v;
}
