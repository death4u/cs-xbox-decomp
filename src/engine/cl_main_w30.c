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
