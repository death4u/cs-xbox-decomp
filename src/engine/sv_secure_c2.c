/* sv_secure_c2.c: updates of the anti-cheat module (VAC) of a dedicated server; never active on the Xbox (decompiled from default.xbe).
 * The original puts the texts together at run time to hide them. */
#include "sv_user_c2.h"
#include "sv_secure_c2.h"
enum { SECURE_IDLE, SECURE_GET_SERVER, SECURE_GET_CLIENT, SECURE_FAILED, SECURE_READY };
GLOBAL(int, g_secureState);                      /* 551F84 */
GLOBAL(char, serverModuleName[260]);             /* 4E44B0 */
GLOBAL(char, clientModuleName[260]);             /* 4E45B8 */
GLOBAL(int, g_pSecurityModule);                  /* 43EBAC: the loaded module, never set */
GLOBAL(int, gmodinfo_secure);                    /* 5EF4B4: gmodinfo.secure, from liblist.gam */
#define UPDATE_INTERVAL 3600.0f
void Secure_PickMaster(void);
int Secure_IsDownloading(void);
void Secure_FinishDownload(void);
void Secure_SendRequest(void);
void Secure_BeginDownload(const char *filename, void *cached, void *result);
int Secure_DownloadModule(const char *filename, void *result);

/* 0A6A10: SV_GetServerModuleName */
char *SV_GetServerModuleName(void)
{
    char game[260];
    COM_FileBase(com_gamedir, game);
    _snprintf(serverModuleName, sizeof(serverModuleName) - 1, "%s/%s", game, "ModuleS.dll");
    serverModuleName[sizeof(serverModuleName) - 1] = 0;
    return serverModuleName;
}

/* 0A6AB0: SV_GetClientModuleName */
char *SV_GetClientModuleName(void)
{
    char game[260];
    COM_FileBase(com_gamedir, game);
    _snprintf(clientModuleName, sizeof(clientModuleName) - 1, "%s/%s", game, "ModuleC.dll");
    clientModuleName[sizeof(clientModuleName) - 1] = 0;
    return clientModuleName;
}

/* 0A6B50: SV_PrintSecurityDownloaded */
void SV_PrintSecurityDownloaded(void)
{
    Con_Printf("Completed downloading Security Module from Speakeasy.net\n");
    Con_Printf("Server is in Secure Mode.\n");
}

/* 0A6D20: SV_PrintSecurityError */
void SV_PrintSecurityError(void)
{
    Con_Printf("Error downloading Security Module from Speakeasy.net\n");
    Con_Printf("Server is not Secure.\n");
}

/* 0A6EC0: SV_PrintSecurityUpdated */
void SV_PrintSecurityUpdated(void)
{
    Con_Printf("Completed updating Security Module from Speakeasy.net\n");
}

/* 0A7580: SV_FreeSecureModule */
void SV_FreeSecureModule(secure_module_t *module) { SV_FreeSecureModule_inl(module); }

/* 0A6FF0: SV_CheckSecurityUpdate (every frame: looks for a new version once an hour) */
void SV_CheckSecurityUpdate(void)
{
    if (!g_bSecureServer) return;
    switch (g_secureState) {
    case SECURE_IDLE:
        if (g_secureNextTime > realtime) break;
        SV_FreeSecureModule(&g_newClientModule);
        SV_FreeSecureModule(&g_newServerModule);
        g_secureState = SECURE_GET_SERVER;
        Secure_PickMaster();
        Secure_BeginDownload(SV_GetServerModuleName(), &g_serverModule, &g_newServerModule);
        break;
    case SECURE_GET_SERVER:
        if (Secure_IsDownloading()) break;
        Secure_FinishDownload();
        if (g_newServerModule.size > 0) {
            g_secureState = SECURE_GET_CLIENT;
            Secure_BeginDownload(SV_GetClientModuleName(), &g_clientModule, &g_newClientModule);
        } else {
            g_secureState = SECURE_FAILED;
        }
        break;
    case SECURE_GET_CLIENT:
        if (Secure_IsDownloading()) break;
        Secure_FinishDownload();
        if (g_newClientModule.size > 0) {
            g_secureState = SECURE_READY;        /* installed with the next map */
            g_secureNextTime = realtime + UPDATE_INTERVAL;
        } else {
            g_secureState = SECURE_FAILED;
        }
        break;
    case SECURE_FAILED:
        SV_FreeSecureModule(&g_newClientModule);
        SV_FreeSecureModule(&g_newServerModule);
        g_secureState = SECURE_IDLE;
        g_secureNextTime = realtime + 120.0;
        break;
    case SECURE_READY:
        break;
    default:
        Host_Error("Invalid state %i.\n", g_secureState);
        break;
    }
    Secure_SendRequest();
}

/* 0A7160: SV_InitSecurityModules */
void SV_InitSecurityModules(void)
{
    memset(&g_clientModule, 0, sizeof(g_clientModule));
    memset(&g_serverModule, 0, sizeof(g_serverModule));
    memset(&g_newClientModule, 0, sizeof(g_newClientModule));
    memset(&g_newServerModule, 0, sizeof(g_newServerModule));
    g_secureNextTime = 0;
    g_bSecureServer = FALSE;
    if (COM_CheckParm("-insecure") || !isDedicated || !gmodinfo_secure) return;
    Secure_PickMaster();
    Secure_DownloadModule(SV_GetClientModuleName(), &g_newClientModule);
    if (g_newClientModule.data && g_newClientModule.size > 0) {
        Secure_DownloadModule(SV_GetServerModuleName(), &g_newServerModule);
        if (g_newServerModule.data && g_newServerModule.size > 0) {
            g_bSecureServer = TRUE;
            g_secureNextTime = realtime + UPDATE_INTERVAL;
            g_secureState = SECURE_READY;
            return;
        }
        SV_FreeSecureModule(&g_newServerModule);
    }
    SV_FreeSecureModule(&g_newClientModule);
}

static qboolean SameModule(const secure_module_t *a, const secure_module_t *b)
{
    for (int i = 0; i < 16; i++) if (a->md5[i] != b->md5[i]) return FALSE;
    return TRUE;
}

/* 0A73E0: SV_InstallSecurityModules (a new map starts: takes over what was downloaded) */
void SV_InstallSecurityModules(void)
{
    qboolean bUpdated = FALSE;
    if (!g_bSecureServer || g_secureState != SECURE_READY) return;
    if (!SameModule(&g_clientModule, &g_newClientModule) && g_newClientModule.data) {
        if (g_clientModule.size > 0) bUpdated = TRUE;
        if (g_clientModule.data) free(g_clientModule.data);
        g_clientModule = g_newClientModule;
        memset(&g_newClientModule, 0, sizeof(g_newClientModule));
    }
    if (!SameModule(&g_serverModule, &g_newServerModule) && g_newServerModule.data) {
        if (g_serverModule.size > 0) bUpdated = TRUE;
        SV_ReconnectClients();
        g_serverModule = g_newServerModule;      /* the PC server loads the DLL here */
        free(g_serverModule.data);
        g_serverModule.data = NULL;
        memset(&g_newServerModule, 0, sizeof(g_newServerModule));
    }
    if (!g_pSecurityModule) {
        SV_PrintSecurityError();
        g_bSecureServer = FALSE;
        return;
    }
    if (bUpdated) SV_PrintSecurityUpdated();
    g_secureState = SECURE_IDLE;
}
