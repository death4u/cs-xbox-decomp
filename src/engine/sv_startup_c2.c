/* sv_startup_c2.c: start and end of the server: commands, cvars, delta tables, the user messages (sv_main.c, pr_cmds.c; decompiled from
 * default.xbe).  SV_SetMaxclients and the server frame are the main chat's. */
#include "sv_user_c2.h"
#include "sv_secure_c2.h"
void SV_BanId_f(void); void SV_RemoveId_f(void); void SV_ListId_f(void); void SV_WriteId_f(void);
void SV_AddIP_f(void); void SV_RemoveIP_f(void); void SV_ListIP_f(void); void SV_WriteIP_f(void);
void SV_ResetRcon_f(void); void SV_SetLogAddress_f(void); void SV_AddLogAddress_f(void); void SV_DelLogAddress_f(void); void SV_ServerLog_f(void);
void SV_Serverinfo_f(void); void SV_Localinfo_f(void); void SV_User_f(void); void SV_Users_f(void);
void SV_Spawn_f(void); void SV_New_f(void); void SV_SendRes_f(void);
void SV_ShowServerinfo_f(void); void SV_SendEnts_f(void); void SV_FullUpdate_f(void);
void HUD_NullCommand(void);                      /* does nothing */
void Cmd_AddCommand(const char *cmd_name, void (*function)(void));
void InstallCareerTaskManager(void);
void PM_Init(void *ppmove);
void ED_LoadFromFile(char *data);
void Q_strcpy(char *dest, const char *src);
int DELTA_Load(const char *name, delta_t **ppdesc, const char *pszFile);
void *DELTA_LookupEncoder(const char *name);
char *UI_CopyString(const char *text);              /* 0C91D0 */
typedef struct CCareerTaskManager CCareerTaskManager;
void CCareerTaskManager_dCCareerTaskManager(CCareerTaskManager *self);
GLOBAL(CCareerTaskManager *, TheCareerTasks);    /* 552A78 */
GLOBAL(int, giNextUserMsg);                      /* 3791F4 */
GLOBAL(int, sv_redirected);                      /* 6391A4 */
GLOBAL(int, g_bTestMode);                        /* 551EFC */
GLOBAL(int, g_bLauncherUI);                      /* 551854 */
GLOBAL(char, localmodels[MAX_PRECACHE][5]);      /* 637200: "*1", "*2" ... */
GLOBAL(sizebuf_t, cls_netchan_message);          /* 781344 */
GLOBAL(cvar_t, sv_failuretime);                    /* 37977C */
GLOBAL(cvar_t, sv_voicecodec);                     /* 379C9C */
GLOBAL(cvar_t, rcon_password);                     /* 379600 */
GLOBAL(cvar_t, sv_instancedbaseline);              /* 379614 */
GLOBAL(cvar_t, sv_contact);                        /* 379628 */
GLOBAL(cvar_t, sv_filterban);                      /* 379664 */
GLOBAL(cvar_t, sv_maxupdaterate);                  /* 37963C */
GLOBAL(cvar_t, sv_minupdaterate);                  /* 379650 */
GLOBAL(cvar_t, sv_logrelay);                       /* 3796A0 */
GLOBAL(cvar_t, sv_lan);                            /* 3797B8 */
GLOBAL(cvar_t, sv_lan_rate);                       /* 3797CC */
GLOBAL(cvar_t, sv_proxies);                        /* 3797E0 */
GLOBAL(cvar_t, sv_visiblemaxplayers);              /* 37995C */
GLOBAL(cvar_t, sv_password);                       /* 3797A4 */
GLOBAL(cvar_t, sv_aim);                            /* 37972C */
GLOBAL(cvar_t, violence_hblood);                   /* 3796C8 */
GLOBAL(cvar_t, violence_ablood);                   /* 3796DC */
GLOBAL(cvar_t, violence_hgibs);                    /* 3796F0 */
GLOBAL(cvar_t, violence_agibs);                    /* 379704 */
GLOBAL(cvar_t, sv_newunit);                        /* 379718 */
GLOBAL(cvar_t, sv_gravity);                        /* 3799F8 */
GLOBAL(cvar_t, sv_friction);                       /* 3799D0 */
GLOBAL(cvar_t, sv_edgefriction);                   /* 379BE8 */
GLOBAL(cvar_t, sv_stopspeed);                      /* 3799E4 */
GLOBAL(cvar_t, sv_footsteps);                      /* 379BD4 */
GLOBAL(cvar_t, sv_accelerate);                     /* 379C10 */
GLOBAL(cvar_t, sv_stepsize);                       /* 379A20 */
GLOBAL(cvar_t, sv_clipmode);                       /* 379A34 */
GLOBAL(cvar_t, sv_bounce);                         /* 379A48 */
GLOBAL(cvar_t, sv_airmove);                        /* 379A5C */
GLOBAL(cvar_t, sv_airaccelerate);                  /* 379A84 */
GLOBAL(cvar_t, sv_wateraccelerate);                /* 379A98 */
GLOBAL(cvar_t, sv_waterfriction);                  /* 379AAC */
GLOBAL(cvar_t, sv_skycolor_r);                     /* 3798E4 */
GLOBAL(cvar_t, sv_skycolor_g);                     /* 3798F8 */
GLOBAL(cvar_t, sv_skycolor_b);                     /* 37990C */
GLOBAL(cvar_t, sv_skyvec_x);                       /* 379920 */
GLOBAL(cvar_t, sv_skyvec_y);                       /* 379934 */
GLOBAL(cvar_t, sv_skyvec_z);                       /* 379948 */
GLOBAL(cvar_t, sv_timeout);                        /* 379768 */
GLOBAL(cvar_t, sv_clienttrace);                    /* 379754 */
GLOBAL(cvar_t, sv_zmax);                           /* 379AC0 */
GLOBAL(cvar_t, sv_wateramp);                       /* 379AD4 */
GLOBAL(cvar_t, sv_skyname);                        /* 379AE8 */
GLOBAL(cvar_t, sv_maxvelocity);                    /* 379A0C */
GLOBAL(cvar_t, eng_sv_cheats);                         /* 379790 */
GLOBAL(cvar_t, sv_spectatormaxspeed);              /* 379A70 */
GLOBAL(cvar_t, sv_allowdownload);                  /* 37986C */
GLOBAL(cvar_t, sv_allowupload);                    /* 3798BC */
GLOBAL(cvar_t, sv_send_logos);                     /* 379880 */
GLOBAL(cvar_t, sv_send_resources);                 /* 379894 */
GLOBAL(cvar_t, sv_logbans);                        /* 3798A8 */
GLOBAL(cvar_t, hpk_maxsize);                       /* 3798D0 */
GLOBAL(cvar_t, mapcyclefile);                      /* 3797F4 */
GLOBAL(cvar_t, motdfile);                          /* 379808 */
GLOBAL(cvar_t, servercfgfile);                     /* 37981C */
GLOBAL(cvar_t, lservercfgfile);                    /* 379830 */
GLOBAL(cvar_t, spservercfgfile);                   /* 379844 */
GLOBAL(cvar_t, logsdir);                           /* 379858 */
GLOBAL(cvar_t, sv_rcon_minfailures);               /* 37997C */
GLOBAL(cvar_t, sv_rcon_maxfailures);               /* 379990 */
GLOBAL(cvar_t, sv_rcon_minfailuretime);            /* 3799A4 */
GLOBAL(cvar_t, sv_rcon_banpenalty);                /* 3799B8 */
GLOBAL(cvar_t, sv_minrate);                        /* 379678 */
GLOBAL(cvar_t, sv_maxrate);                        /* 37968C */
GLOBAL(cvar_t, cv_exec_career_rc);                 /* 37BD88 */
GLOBAL(cvar_t, cv_career_gamename);                /* 37BD9C */

/* 0A0690: SV_LoadEntities */
void SV_LoadEntities(void) { ED_LoadFromFile(sv.worldmodel->entities); }

/* 0A06A0: SV_ClearEntities (frees the game DLL's objects) */
void SV_ClearEntities(void)
{
    for (int i = 0; i < sv.num_edicts; i++) {
        edict_t *e = &sv.edicts[i];
        if (e->free) continue;
        if (e->pvPrivateData) {
            if (gNewDLLFunctions) gNewDLLFunctions(e);
            free(e->pvPrivateData);
        }
        e->pvPrivateData = NULL;
    }
}

/* 0A0700: RegUserMsg (engine function of the game DLL; 0: no more, or a bad name or size) */
int RegUserMsg(const char *pszName, int iSize)
{
    UserMsg *msg;
    if (giNextUserMsg > 255 || !pszName || strlen_(pszName) > 11 || iSize > MAX_USER_MSG_DATA) return 0;
    for (msg = sv_gpUserMsgs; msg; msg = msg->next)
        if (!strcmp(msg->szName, pszName)) return msg->iMsg;
    msg = Mem_ZeroMalloc(32);
    msg->iMsg = giNextUserMsg++;
    msg->iSize = iSize;
    Q_strcpy(msg->szName, pszName);
    msg->next = sv_gpNewUserMsgs;
    sv_gpNewUserMsgs = msg;
    return msg->iMsg;
}

/* 0A18A0: SV_InactivateClients (level change: everybody has to spawn again) */
void SV_InactivateClients(void)
{
    client_t *cl = svs.clients;
    for (int i = 0; i < svs.maxclients; i++, cl++) {
        if (!CLIENT_IN_USE(cl)) continue;
        if (cl->fakeclient) {
            SV_DropClient(cl, FALSE, "Dropping fakeclient on level change");
            continue;
        }
        cl->active = FALSE;
        cl->connected = TRUE;
        cl->spawned = FALSE;
        cl->fully_connected = FALSE;
        SZ_Clear_inl(&cl->netchan.message);
        SZ_Clear_inl(&cl->datagram);
        COM_ClearCustomizationList(&cl->customdata, FALSE);
        memset(cl->physinfo, 0, sizeof(cl->physinfo));
    }
}

/* 0A1E40: SV_Drop_f */
void SV_Drop_f(void)
{
    if (cmd_source == src_command) {
        Cmd_ForwardToServerInternal(&cls_netchan_message);
        return;
    }
    SV_FlushRedirect();
    sv_redirected = 0;
    SV_BroadcastPrintf("%s dropped\n", host_client->name);
    SV_DropClient(host_client, FALSE, "Client sent 'drop'");
}

/* 0A1EA0: SV_Receipt_f (untested: crashes the game on purpose by writing to address 3) */
void SV_Receipt_f(void)
{
    *(int *volatile)3 = 7;                       /* sic */
    g_pfnCmdArgcHook();
}

/* ---- delta tables */
/* 0A1EB0: SV_RegisterDelta */
void SV_RegisterDelta(const char *name, const char *loadfile)
{
    delta_t *pdesc = NULL;
    delta_info_t *p;
    if (!DELTA_Load(name, &pdesc, loadfile)) {
        Sys_Error("Error parsing %s!!!\n", loadfile);
        return;
    }
    p = malloc(sizeof(delta_info_t));
    p->loadfile = UI_CopyString(loadfile);
    p->name = UI_CopyString(name);
    p->delta = pdesc;
    p->next = g_sv_delta;
    g_sv_delta = p;
}

/* 0A1F30: SV_InitDeltas */
void SV_InitDeltas(void)
{
    SV_RegisterDelta("clientdata_t", "delta.lst");
    SV_RegisterDelta("entity_state_t", "delta.lst");
    SV_RegisterDelta("entity_state_player_t", "delta.lst");
    SV_RegisterDelta("custom_entity_state_t", "delta.lst");
    SV_RegisterDelta("usercmd_t", "delta.lst");
    SV_RegisterDelta("weapon_data_t", "delta.lst");
    SV_RegisterDelta("event_t", "delta.lst");
    g_pplayerdelta = SV_LookupDelta("entity_state_player_t");
    if (!g_pplayerdelta) Sys_Error("No entity_state_player_t encoder on server!\n");
    g_pentitydelta = SV_LookupDelta("entity_state_t");
    if (!g_pentitydelta) Sys_Error("No entity_state_t encoder on server!\n");
    g_pcustomentitydelta = SV_LookupDelta("custom_entity_state_t");
    if (!g_pcustomentitydelta) Sys_Error("No custom_entity_state_t encoder on server!\n");
    g_pclientdelta = SV_LookupDelta("clientdata_t");
    if (!g_pclientdelta) Sys_Error("No clientdata_t encoder on server!\n");
    g_pweapondelta = SV_LookupDelta("weapon_data_t");
    if (!g_pweapondelta) Sys_Error("No weapon_data_t encoder on server!\n");
    g_peventdelta = SV_LookupDelta("event_t");
    if (!g_peventdelta) Sys_Error("No event_t encoder on server!\n");
}

/* 0A2050: SV_InitEncoders (the game DLL's functions that decide which fields to send) */
void SV_InitEncoders(void)
{
    for (delta_info_t *p = g_sv_delta; p; p = p->next)
        if (strlen_(p->delta->conditionalencodename) > 0)
            p->delta->conditionalencode = DELTA_LookupEncoder(p->delta->conditionalencodename);
}

static void DELTA_FreeDescription(delta_t **ppdesc)
{
    delta_t *p = *ppdesc;
    if (!p) return;
    if (p->dynamic) free(p->pdd);
    free(p);
    *ppdesc = NULL;
}

/* 0A2090: SV_Init */
void SV_Init(void)
{
    int i;
    Cmd_AddCommand("banid", SV_BanId_f);
    Cmd_AddCommand("removeid", SV_RemoveId_f);
    Cmd_AddCommand("listid", SV_ListId_f);
    Cmd_AddCommand("writeid", SV_WriteId_f);
    Cmd_AddCommand("resetrcon", SV_ResetRcon_f);
    Cmd_AddCommand("logaddress", SV_SetLogAddress_f);
    Cmd_AddCommand("logaddress_add", SV_AddLogAddress_f);
    Cmd_AddCommand("logaddress_del", SV_DelLogAddress_f);
    Cmd_AddCommand("log", SV_ServerLog_f);
    Cmd_AddCommand("serverinfo", SV_Serverinfo_f);
    Cmd_AddCommand("localinfo", SV_Localinfo_f);
    Cmd_AddCommand("showinfo", SV_ShowServerinfo_f);
    Cmd_AddCommand("user", SV_User_f);
    Cmd_AddCommand("users", SV_Users_f);
    Cmd_AddCommand("dlfile", HUD_NullCommand);
    Cmd_AddCommand("addip", SV_AddIP_f);
    Cmd_AddCommand("removeip", SV_RemoveIP_f);
    Cmd_AddCommand("listip", SV_ListIP_f);
    Cmd_AddCommand("writeip", SV_WriteIP_f);
    Cmd_AddCommand("dropclient", SV_Drop_f);
    Cmd_AddCommand("spawn", SV_Spawn_f);
    Cmd_AddCommand("new", SV_New_f);
    Cmd_AddCommand("sendres", SV_SendRes_f);
    Cmd_AddCommand("sendents", SV_SendEnts_f);
    Cmd_AddCommand("fullupdate", SV_FullUpdate_f);
    Cmd_AddCommand("receipt", SV_Receipt_f);
    InstallCareerTaskManager();
    Cvar_RegisterVariable(&sv_failuretime);
    Cvar_RegisterVariable(&sv_voicecodec);
    Cvar_RegisterVariable(&sv_voiceenable);
    Cvar_RegisterVariable(&rcon_password);
    Cvar_RegisterVariable(&mp_consistency);
    Cvar_RegisterVariable(&sv_instancedbaseline);
    Cvar_RegisterVariable(&sv_contact);
    Cvar_RegisterVariable(&sv_unlag);
    Cvar_RegisterVariable(&sv_maxunlag);
    Cvar_RegisterVariable(&sv_unlagpush);
    Cvar_RegisterVariable(&sv_unlagsamples);
    Cvar_RegisterVariable(&sv_filterban);
    Cvar_RegisterVariable(&sv_maxupdaterate);
    Cvar_RegisterVariable(&sv_minupdaterate);
    Cvar_RegisterVariable(&sv_logrelay);
    Cvar_RegisterVariable(&sv_lan);
    Cvar_RegisterVariable(&sv_lan_rate);
    Cvar_RegisterVariable(&sv_proxies);
    Cvar_RegisterVariable(&sv_visiblemaxplayers);
    Cvar_RegisterVariable(&sv_password);
    Cvar_RegisterVariable(&sv_aim);
    Cvar_RegisterVariable(&violence_hblood);
    Cvar_RegisterVariable(&violence_ablood);
    Cvar_RegisterVariable(&violence_hgibs);
    Cvar_RegisterVariable(&violence_agibs);
    Cvar_RegisterVariable(&sv_newunit);
    Cvar_RegisterVariable(&sv_gravity);
    Cvar_RegisterVariable(&sv_friction);
    Cvar_RegisterVariable(&sv_edgefriction);
    Cvar_RegisterVariable(&sv_stopspeed);
    Cvar_RegisterVariable(&sv_maxspeed);
    Cvar_RegisterVariable(&sv_footsteps);
    Cvar_RegisterVariable(&sv_accelerate);
    Cvar_RegisterVariable(&sv_stepsize);
    Cvar_RegisterVariable(&sv_clipmode);
    Cvar_RegisterVariable(&sv_bounce);
    Cvar_RegisterVariable(&sv_airmove);
    Cvar_RegisterVariable(&sv_airaccelerate);
    Cvar_RegisterVariable(&sv_wateraccelerate);
    Cvar_RegisterVariable(&sv_waterfriction);
    Cvar_RegisterVariable(&sv_skycolor_r);
    Cvar_RegisterVariable(&sv_skycolor_g);
    Cvar_RegisterVariable(&sv_skycolor_b);
    Cvar_RegisterVariable(&sv_skyvec_x);
    Cvar_RegisterVariable(&sv_skyvec_y);
    Cvar_RegisterVariable(&sv_skyvec_z);
    Cvar_RegisterVariable(&sv_timeout);
    if (g_bTestMode) sv_timeout.value = 300;
    Cvar_RegisterVariable(&sv_clienttrace);
    Cvar_RegisterVariable(&sv_zmax);
    Cvar_RegisterVariable(&sv_wateramp);
    Cvar_RegisterVariable(&sv_skyname);
    Cvar_RegisterVariable(&sv_maxvelocity);
    Cvar_RegisterVariable(&eng_sv_cheats);
    if (COM_CheckParm("-dev")) Cvar_SetValue("sv_cheats", 1);
    Cvar_RegisterVariable(&sv_spectatormaxspeed);
    Cvar_RegisterVariable(&sv_allowdownload);
    Cvar_RegisterVariable(&sv_allowupload);
    Cvar_RegisterVariable(&sv_send_logos);
    Cvar_RegisterVariable(&sv_send_resources);
    Cvar_RegisterVariable(&sv_logbans);
    Cvar_RegisterVariable(&hpk_maxsize);
    Cvar_RegisterVariable(&mapcyclefile);
    Cvar_RegisterVariable(&motdfile);
    Cvar_RegisterVariable(&servercfgfile);
    Cvar_RegisterVariable(&lservercfgfile);
    Cvar_RegisterVariable(&spservercfgfile);
    Cvar_RegisterVariable(&logsdir);
    Cvar_RegisterVariable(&sv_rcon_minfailures);
    Cvar_RegisterVariable(&sv_rcon_maxfailures);
    Cvar_RegisterVariable(&sv_rcon_minfailuretime);
    Cvar_RegisterVariable(&sv_rcon_banpenalty);
    Cvar_RegisterVariable(&sv_minrate);
    Cvar_RegisterVariable(&sv_maxrate);
    if (g_bLauncherUI) {
        Cvar_RegisterVariable(&cv_exec_career_rc);
        Cvar_RegisterVariable(&cv_career_gamename);
    }
    for (i = 0; i < MAX_PRECACHE; i++) _snprintf(localmodels[i], sizeof(localmodels[i]), "*%i", i);
    memset(&g_clientModule, 0, sizeof(g_clientModule));
    memset(&g_serverModule, 0, sizeof(g_serverModule));
    memset(&g_newClientModule, 0, sizeof(g_newClientModule));
    memset(&g_newServerModule, 0, sizeof(g_newServerModule));
    g_secureNextTime = 0;
    g_bSecureServer = FALSE;
    for (i = 0; i < svs.maxclientslimit; i++) {
        client_t *cl = &svs.clients[i];
        SV_ClearFrames(&cl->frames);
        memset(cl, 0, sizeof(client_t));
        cl->resourcesonhand.pPrev = &cl->resourcesonhand;
        cl->resourcesonhand.pNext = &cl->resourcesonhand;
        cl->resourcesneeded.pPrev = &cl->resourcesneeded;
        cl->resourcesneeded.pNext = &cl->resourcesneeded;
    }
    PM_Init(&g_svmove);
    SV_AllocClientFrames();
    SV_InitDeltas();
}

/* 0A2780: SV_Shutdown */
void SV_Shutdown(void)
{
    delta_info_t *p, *next;
    if (TheCareerTasks) {                        /* delete TheCareerTasks */
        CCareerTaskManager *tasks = TheCareerTasks;
        CCareerTaskManager_dCCareerTaskManager(tasks);
        free(tasks);
        TheCareerTasks = NULL;
    }
    for (p = g_sv_delta; p; p = next) {
        next = p->next;
        DELTA_FreeDescription(&p->delta);
        free(p->name);
        free(p->loadfile);
        free(p);
    }
    g_sv_delta = NULL;
    SV_FreeSecureModule_inl(&g_clientModule);
    SV_FreeSecureModule_inl(&g_newClientModule);
    SV_FreeSecureModule_inl(&g_serverModule);
    SV_FreeSecureModule_inl(&g_newServerModule);
}
