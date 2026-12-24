/* w32.h - host.c / host_cmd.c continued (agent w32): Host_Error / Host_EndGame, the server shutdown, the remaining
 * console commands, the save game code and the hash paks.  Builds on w26's header (w8 / w14 / w20 / w26 types) and
 * w13's (the host_abortserver / host_enddemo jump buffers). */
#ifndef W32_H
#define W32_H
#include "w26.h"
#include "startup_w13.h"
#include "w32_test_redirect.h"   /* last: undoes earlier redirects of the functions w32 defines */

/* longjmp to the setjmp targets of Host_Frame (host_abortserver) and _Host_RunFrame's demo loop (host_enddemo) */
#ifdef DECOMP_TEST
void w32o_longjmp(void *buf, int v) __attribute__((noreturn));   /* 22D498 (the CRT's longjmp) */
#define HOST_LONGJMP(b) w32o_longjmp((b), 1)
#elif defined(PLATFORM_VITA)
void plat_svt_longjmp(void *buf, int v) __attribute__((noreturn));   /* server thread: ends SV_Frame there (plat_svt.c) */
#define HOST_LONGJMP(b) plat_svt_longjmp((b), 1)
#else
#define HOST_LONGJMP(b) longjmp((b), 1)
#endif

/* the network thread's lock (test image: through the import slots, which the tests stub) */
#ifdef DECOMP_TEST
typedef void (__attribute__((stdcall)) *w32_critsecfn_t)(void *cs);
GLOBAL(w32_critsecfn_t, pRtlEnterCriticalSection);         /* 3210C0 (import) */
GLOBAL(w32_critsecfn_t, pRtlLeaveCriticalSection);         /* 3210C4 (import) */
#define W32_ENTER_CS(cs) pRtlEnterCriticalSection(cs)
#define W32_LEAVE_CS(cs) pRtlLeaveCriticalSection(cs)
#else
#define W32_ENTER_CS(cs) EnterCriticalSection(cs)
#define W32_LEAVE_CS(cs) LeaveCriticalSection(cs)
#endif

/* client_t (0x5010 bytes): w26_client_t with the fields w32's code uses */
typedef struct { int type; unsigned char ip[4]; unsigned char ipx[10]; unsigned short port; } w32_netadr_t;   /* 0x14 */
typedef struct w32_client_s {
    qboolean active;                /* +000 */
    qboolean spawned;               /* +004 */
    qboolean fully_connected;       /* +008 */
    qboolean connected;             /* +00C */
    qboolean uploading;             /* +010 */
    qboolean hasusrmsgs;            /* +014 */
    W26_PADTO(0x018, 0x020);
    struct {                        /* +020 netchan (w23_netchan_t, 0x2520 bytes; offsets in it relative) */
        int sock;                   /* +00 */
        w32_netadr_t remote_address;/* +04 */
        int player_slot;            /* +18 */
        float last_received;        /* +1C */
        float connect_time;         /* +20 */
        W26_PADTO(0x24, 0x5C);
        w8_sizebuf_t message;       /* +5C (client +7C) */
        W26_PADTO(0x70, 0x2520);
    } netchan;
    W26_PADTO(0x2540, 0x2548);
    qboolean fakeclient;            /* +2548 */
    qboolean proxy;                 /* +254C */
    W26_PADTO(0x2550, 0x3578);
    double connection_started;      /* +3578 */
    W26_PADTO(0x3580, 0x3598);
    byte *frames;                   /* +3598 client_frame_t[SV_UPDATE_BACKUP] (0x828 each) */
    W26_PADTO(0x359C, 0x4B9C);
    w26_edict_t *edict;             /* +4B9C */
    w26_edict_t *pViewEntity;       /* +4BA0 */
    int userid;                     /* +4BA4 */
    W26_PADTO(0x4BA8, 0x4BC8);
    char userinfo[256];             /* +4BC8 */
    W26_PADTO(0x4CC8, 0x4D10);
    char name[32];                  /* +4D10 */
    W26_PADTO(0x4D30, 0x4D3C);
    byte resourcesonhand[0x88];     /* +4D3C resource_t list head */
    byte resourcesneeded[0x90];     /* +4DC4 resource_t list head */
    byte customdata[0x5C];          /* +4E54 customization_t list head */
    W26_PADTO(0x4EB0, 0x4F04);
    char physinfo[256];             /* +4F04 */
    W26_PADTO(0x5004, 0x5010);
} w32_client_t;
_Static_assert(sizeof(w32_client_t) == 0x5010 && __builtin_offsetof(w32_client_t, customdata) == 0x4E54
               && __builtin_offsetof(w32_client_t, frames) == 0x3598 && __builtin_offsetof(w32_client_t, physinfo) == 0x4F04, "w32 client");
#define W32_CL(i) ((w32_client_t *)svs_clients + (i))
#define W32_HOST_CLIENT (*(w32_client_t **)&host_client)
#define CLIENT_FRAME_SIZE 0x828

/* host.c state */
GLOBAL(int, host_inerror);                                 /* 551D84 */
GLOBAL(int, host_6CE240);                                  /* 6CE240 */
GLOBAL(int, host_6CE288);                                  /* 6CE288 */
GLOBAL(w8_sizebuf_t, cls_datagram);                        /* 783808 */
GLOBAL(int, svs_maxclientslimit);                          /* 636CEC */
GLOBAL(int, svs_dll_initialized);                          /* 636CE0 */
GLOBAL(int, svs_num_sessions);                             /* 636D4C svs.stats.num_sessions */
GLOBAL(float, svs_cumulative_sessiontime);                 /* 636D50 svs.stats.cumulative_sessiontime */
GLOBAL(w20_FileHandle_t, svs_log_file);                    /* 636D14 svs.log.file */
GLOBAL(int, SV_UPDATE_BACKUP);                             /* 379970 */
typedef struct { unsigned short index; const char *filename; int filesize; const char *pszScript; } w32_event_t;
GLOBAL(w32_event_t, sv_event_precache[256]);               /* 620B10 */
#define SV_SIZEOF_SERVER 0x46418                           /* server_t sv (5EF7C0) */
#define gEntityInterface_ClientDisconnect ((void (*)(w26_edict_t *))gEntityInterface.pfnClientDisconnect)
#define gEntityInterface_ServerDeactivate (*(void (**)(void))((byte *)&gEntityInterface + 0x58))

/* host.c: the stats (Host_UpdateStats / Host_Stats_f) */
GLOBAL(int, host_stats_starttime);                         /* 43E108 (Sys_FloatTime at the first update) */
GLOBAL(double, host_cpu_percent);                          /* 551DA8 */
GLOBAL(float, host_stats_lasttime);                        /* 551DB0 */
GLOBAL(float, host_stats_lastupdate);                      /* 551DB4 */
GLOBAL(long long, host_stats_lastbusy);                    /* 551DB8 */
GLOBAL(long long, host_stats_lastsystime);                 /* 551DC0 */
GLOBAL(int, g_userid);                                     /* 3791E8 */
void Host_UpdateStats(void);                               /* 05E410 */
void Host_Stats_f(void);                                   /* 05E530 */

/* host_cmd.c: status */
GLOBAL(char, sv_name[64]);                                 /* 5EF7F0 sv.name */
GLOBAL(int, svs_isSecure);                                 /* 636DC8 */
GLOBAL(int, noip);                                         /* 551E1C */
GLOBAL(w32_netadr_t, net_local_adr);                       /* 6CA600 */
GLOBAL(vec3_t, r_origin);                                  /* 6E7FD0 */
GLOBAL(w8_sizebuf_t, cls_netchan_message);                 /* 781344 */
void Host_Status_Printf(qboolean conprint, qboolean log, const char *fmt, ...);   /* 05E7C0 */

/* the Xbox map list (map cycle / random map) */
#define W32_NUMMAPS 20
int Map_IndexForName(const char *name);                    /* 05F830 (esi = name): -1 if not in the list */
void Map_NameForIndex(char *out, int index);               /* 05FA20 (eax = out, ecx = index) */
void Map_PickRandom(const char *current, char *out);       /* 05FCE0 (eax = current) */
int rand(void);
GLOBAL(int, g_5EF4B4);                                     /* 5EF4B4 (with -steam / secure server setup) */
GLOBAL(int, pm_initialized552C30);                         /* 552C30 */
GLOBAL(void *, pmove);                                     /* 552C34 */
GLOBAL(byte, g_svmove[1]);                                 /* 6524E0 (playermove_t) */
GLOBAL(int, g_iextdllMac);                                 /* 551FD0 */
GLOBAL(void *, g_pSvBlendingAPI);                          /* 378CAC */
GLOBAL(byte, svBlending_engine[8]);                             /* 378CA4 */
GLOBAL(byte, server_studio_api[16]);                       /* 378C94 */
GLOBAL(float, rotationmatrix[3][4]);                       /* 6A61A0 */
GLOBAL(float, bonetransform[128][3][4]);                   /* 6A61E0 */
void Host_InitializeGameDLL(void);                         /* 05E0A0 */
void SV_CheckBlendingInterface(void);                      /* 0650D0 */
void *GetDispatch(const char *pname);                      /* 0C2690 */
void LoadEntityDLLs(const char *szBaseDir);                /* 0AC820 */
void Steam_094DE0(void);                                   /* 094DE0 */
void PM_CreateStuckTable(void);                            /* 1A5850 */
void PM_InitTextureTypes(void);                            /* 1A1140 */
void SV_InitEncoders(void);                                /* 0A2050 */
void SV_0A7160(void);                                      /* 0A7160 */
void Steam_SecureServer_0A6B50(void);                      /* 0A6B50 */
void Steam_InsecureServer_0A6D20(void);                    /* 0A6D20 */
GLOBAL(vec3_t, vpn);                                       /* 6E8890 */
GLOBAL(vec3_t, vup);                                       /* 6E7FE0 */
GLOBAL(vec3_t, s_listener_origin552030);                   /* 552030 */
GLOBAL(vec3_t, vec3_origin);                               /* 551DFC */
GLOBAL(w8_cvar_t, scr_connectmsg);                         /* 3776E4 */
GLOBAL(int, giSubState5EF188);                             /* 5EF188 (bit 2: connecting) */
GLOBAL(int, host_connectfailframes);                       /* 377E4C (5) */
GLOBAL(vec3_t, player_mins[4]);                            /* 378890 */
GLOBAL(vec3_t, player_maxs[4]);                            /* 3788C0 */
xreal VectorNormalize(float *v);                           /* 1BA870 (ecx = v) */
void S_SetListener(const float *forward, const float *origin, const float *up);   /* 0C59A0 (ecx = forward, edx = origin, eax = up): the order of its C in xbox_sound_cues_c2.c */
void S_ExtraUpdate(void *soundmgr);                        /* 1045B0 (stdcall) */
void Host_UpdateSounds(void);                              /* 05D1E0 */
void Host_CheckConnectionFailure(void);                    /* 05D280 */
int Host_IsSinglePlayerGame(void);                         /* 05D790 */
void SV_InitPlayerHulls(void);                             /* 05E060 */
GLOBAL(byte *, gPAS);                                      /* 5518E8 */
GLOBAL(byte *, gPVS);                                      /* 5518EC */
GLOBAL(int, host_hunklevel);                               /* 6CE0D8 */
GLOBAL(byte, g_HunkList552324[8]);                         /* 552324: the hunk's block list */
GLOBAL(int, g_authFailed);                                 /* 551FCC */
GLOBAL(double, rolling_fps);                               /* 551D88 */
void Host_ClearClientFrames(void);                         /* 05CC10 */
void Host_ClearMemory(void);                               /* 05CC60 */
int Host_IsLanGame(void);                                  /* 05CF10 */
void Host_GetHostInfo(float *fps, int *nActive, int *unused, int *nMaxPlayers, char *pszMap);
                                         /* 05CF50 (ecx = fps, edi = unused, ebx = nMaxPlayers, esi = pszMap) */
void Mod_ClearAll(void);                                   /* 048E10 */
void Hunk_FreeToLowMark(void *list, int mark);             /* 0C8B10 (eax = list, ecx = mark) */
GLOBAL(int, info_writevars_index);                         /* 43E100 (Info_WriteVars' value buffer index) */
typedef struct { int down[2]; int state; } w32_kbutton_t;
typedef w32_kbutton_t *(*w32_findkey_t)(const char *name);
GLOBAL(w32_findkey_t, g_pfnClientFindKey);                 /* 7D6CE4 (the client DLL's KB_Find) */
void Info_WriteVars(w20_FileHandle_t fp);                  /* 05BF00 (edi = fp) */
void Host_WriteConfiguration(void);                        /* 05BFF0 */
void Host_WriteCustomConfig(void);                         /* 05C1D0 */
int Key_CountBindings(void);                               /* 0661A0 */
void Key_WriteBindings(w20_FileHandle_t f);                /* 0661F0 (edi = f) */
void Cvar_WriteVariables(void *f);                         /* 0426C0 (edi = f) */
void FS_FPrintf(void *f, const char *fmt, ...);            /* 0468A0 */
int _chmod(const char *path, int mode);                    /* 22D3F3 */
void Host_BGetMod_f(void);                                 /* 064A50 */
GLOBAL(int, net_old_config);                               /* 448ABC */
GLOBAL(int, net_first_config);                             /* 378854 */
GLOBAL(int, net_configured);                               /* 551E6C */
GLOBAL(int, gfNoMasterServer);                             /* 377D6C */
typedef struct w32_master_s { byte pad[0x18]; w32_netadr_t adr; struct w32_master_s *next; } w32_master_t;   /* +18 adr, +2C next */
GLOBAL(w32_master_t *, g_masterServers);                   /* 551D80 */
void NET_OpenIP(void);                                     /* 06CFD0 */
void NET_GetLocalAddress(void);                            /* 06D150 */
void NET_SendPacket(int sock, int length, void *data, w32_netadr_t to);   /* 06CC70 (ebx = sock, ecx = data) */
void Host_Kick_f(void);                                    /* 063D10 */
void Host_BotKick_f(void);                                 /* 063F70 */
void PrintHostKicked(const char *playerName);              /* 11D8E0 (esi = playerName; game DLL) */
char *eng_COM_Parse(char *data);                           /* 03EF80 (eax = data) */
void Host_SayEngine(qboolean teamonly);                        /* 063800 */
void Host_Say_f(void);                                     /* 063990 (jmp Host_SayEngine) */
int Q_strlen(const char *str);                             /* 03DB70 (ecx = str) */
void Q_strcat(char *dest, const char *src);                /* 03DB90 (ecx = dest, edx = src) */
void Host_FullInfo_f(void);                                /* 063530 */
void Host_SetInfo_f(void);                                 /* 063700 */
void Info_SetValueForStarKey(char *s, const char *key, const char *value, int maxsize);   /* 065760 */
void Info_Print(const char *s);                            /* 0659E0 (ecx = s) */
GLOBAL(char, cls_userinfo[0x100]);                         /* 785148 */
/* Q_strncpy (03DB40) as the compiler inlines it: at most count chars; terminated only when there is room left */
static inline void Q_strncpy_w32(char *dest, const char *src, int count)
{
    if (*src) {
        do {
            if (count-- == 0)
                return;
            *dest++ = *src++;
        } while (*src);
        if (count <= 0)
            return;
    }
    *dest = 0;
}
void Host_Changelevel2_f(void);                            /* 063290 */
void *SaveGamestate(void);                                 /* 061680 */
void SaveExit(void *pSaveData);                            /* 060CE0 (esi = pSaveData) */
void SV_LoadEntities(void);                                /* 0A0690 */
void LoadAdjacentEntities(const char *pOldLevel, const char *pLandmarkName);   /* 062C30 */
void Host_Maps_f(void);                                    /* 060200 */
void Host_Changelevel_f(void);                             /* 060270 */
void Host_Restart_f(void);                                 /* 0604E0 */
void Host_Reload_f(void);                                  /* 0605D0 */
void Host_Reconnect_f(void);                               /* 060680 */
void COM_ListMaps(const char *pszSubString);               /* 03FA70 */
void SV_ServerShutdown(void);                              /* 09FEC0 */
char *Host_FindRecentSave(char *pNameBuf);                 /* 060290 */
int Host_Load(const char *pName);                          /* 061450 (ecx = pName) */
void MSG_WriteString(w8_sizebuf_t *sb, const char *s);     /* 03E030 (ecx = sb, esi = s) */
GLOBAL(int, cls_td_unk[2]);                                /* 785788 ([0]: cls.passive, listening to a multicast stream) */
GLOBAL(w32_netadr_t, cls_multicast_adr);                   /* 785774 */
GLOBAL(int, cls_signon);                                   /* 784800 */
GLOBAL(float, g_377D00);                                   /* 377D00: 1 after a disconnect */
GLOBAL(byte, cls_netchan[1]);                              /* 7812E8 */
static inline char *strcat_w32(char *d, const char *s) { strcpy(d + strlen(d), s); return d; }   /* strcat, inlined by the compiler */
void Host_Map_f(void);                                     /* 05FD50 */
int COM_CheckParm(const char *parm);                       /* 03F160 (edi = parm) */
void Auth_Init(void);                                      /* 03FF60 */
void Host_InitializeGameDLL(void);                         /* 05E0A0 */
void SXWad_Load(const char *wadname);                      /* 110280 (ebx = wadname): the map's D:\<map>.sxwad */
void SCR_UpdateScreen(int x);                              /* 055E10 */
void Cvar_DirectSet(w8_cvar_t *var, const char *value);    /* 041F90 */
GLOBAL(int, g_551DA0);                                     /* 551DA0 (set while a -steam dedicated server changes map) */
GLOBAL(w8_cvar_t, sv_lan);                                 /* 3797B8 */
/* the file system's slot +98 (thiscall): called with "Map_Common" and the map name when a map starts loading */
#define FS_LogLevelLoadStarted(name) \
    ((void (W8_THISCALL *)(w26_IFileSystem *, const char *))((void **)W26_FS->vtbl)[0x98 / 4])(W26_FS, name)
GLOBAL(char, cls_mapstring[64]);                           /* 784908 */
GLOBAL(char, cls_spawnparms[2048]);                        /* 784948 */
GLOBAL(int, svs_serverflags);                              /* 636CF4 */
GLOBAL(w26_model_t *, sv_worldmodel);                      /* 5EF8F0 (model_t: entities at +180) */
GLOBAL(int, sv_loadgame);                                  /* 5EF7C8 */
typedef struct w32_usermsg_s { int iMsg, iSize; char szName[16]; struct w32_usermsg_s *next; } w32_usermsg_t;
GLOBAL(w32_usermsg_t *, sv_gpNewUserMsgs);                 /* 551F28 */
GLOBAL(w32_usermsg_t *, sv_gpUserMsgs);                    /* 551F2C */
void Host_Map(qboolean bIsDemo, const char *mapstring, const char *mapName, qboolean loadGame);   /* 05F520 (eax = mapstring) */
void LoadScreen_SetText(const char *mapname, int line);    /* 0C3D00 (ebx = mapname, edi = line) */
void LoadScreen_Init(void);                                /* 0C2AC0 */
void Unk_0C3E90(const char *mapname);                      /* 0C3E90 (eax = mapname): map loading screen setup */
void S_StopAllSounds(void *p);                             /* 106380 (ebx = 553ED8) */
GLOBAL(byte, g_553ED8[1]);                                 /* 553ED8: the sound manager */
int SV_SpawnServer(const char *mapName, const char *startspot);   /* 09FEF0 */
int LoadGamestate(const char *level, int createPlayers);   /* 0625A0 (ecx = level) */
void ED_LoadFromFile(const char *data);                    /* 07B930 (eax = data) */
void SV_ActivateServer(int runPhysics);                    /* 09FC00 */
void SV_InactivateClients(void);                           /* 0A18A0 */
void Cmd_ExecuteString(int src, char *text);               /* 03CA10 (eax = src) */
void Host_WriteReleaseMap(const char *mapname);            /* 05F750 (ecx = mapname) */
int PF_IsMapValid_I(const char *filename);                 /* 0790D0 */
void Sys_RelaunchGame(void *launchData);                   /* 0BF0E0 */
w8_size_t fwrite(const void *p, w8_size_t size, w8_size_t n, w8_FILE *f);
int stricmp(const char *a, const char *b);

/* callees, declared again after the test redirect (which renames them) */
#ifndef NULL
#define NULL ((void *)0)
#endif
void Sys_Error(const char *fmt, ...);                      /* 0AC090 */
double Sys_FloatTime(void);                                /* 0AC240 */
void COM_Log(const char *pszFile, const char *fmt, ...);   /* 03FCA0 (ecx = pszFile) */
w8_cvar_t *Cvar_FindVar(const char *name);                 /* 041F20 */
char *va(const char *fmt, ...);                            /* 03F300 */
char *NET_AdrToString(w32_netadr_t a);                     /* 06B520 */
const char *SV_GetClientIDString(w32_client_t *cl);       /* 0A2B90 (ebx = cl) */
void SV_CountPlayers(int *clients);                        /* 095B10 (edx = clients) */
int SV_CalcPing(w26_client_t *cl);                         /* 09C900 */
const char *Info_ValueForKey(const char *s, const char *key);   /* 065290 */
int Q_atoi(const char *str);                               /* 03DC80 (edx = str) */
int Q_strncasecmp(const char *s1, const char *s2, int n);  /* 03DC30 (ecx, edx, eax = n) */
qboolean Cmd_ForwardToServerInternal(w8_sizebuf_t *pBuf);  /* 03CB30 (ebx = pBuf) */
void SV_ClientPrintf(const char *fmt, ...);                /* 05C3E0 */
int remove(const char *path);
void Con_Printf(const char *fmt, ...);                     /* 040790 */
void CL_Disconnect(void);                                  /* 028F20 */
void Host_NextDemo(void);                                  /* 0644E0 */
void Cbuf_AddText(const char *text);                       /* 03B970 (edi = text) */
void Cbuf_Execute(void);                                   /* 03BB50 */
void *SZ_GetSpace(w8_sizebuf_t *buf, int length);          /* 03ECE0 */
void Q_memcpy(void *dest, const void *src, int count);     /* 03DAA0 (eax = dest, ecx = src, edx = count) */
void Host_ShutdownServer(int crash);                       /* 05C9D0 */
void SV_DropClient(w26_client_t *cl, qboolean crash, const char *fmt, ...);   /* 05C600 */
void CL_AddVoiceToDatagram(int bFinal);                    /* 05D120 */
void Con_SafePrintf(const char *fmt, ...);                 /* 0AC190 (Log_Printf of GoldSrc: the debug log) */
void Log_Printf(const char *fmt, ...);                     /* 094090 */
void CL_WriteMessageHistory(int starting_count, int cmd);  /* 0301B0 */
void Netchan_Clear(void *chan);                            /* 069630 (esi = chan) */
void Netchan_Transmit(void *chan, int length, byte *data); /* 0698D0 */
void Netchan_Setup(void *chan, int socketnumber, w32_netadr_t adr, int player_slot, void *connection_status,
                   int (*pfnNetchan_Blocksize)(void *));   /* 0696A0 (ebx = chan) */
int SV_GetFragmentSize(void *state);                       /* 098B20 */
void COM_ClearCustomizationList(void *pHead, int bCleanDecals);   /* 03D500 */
void SV_FullClientUpdate(w32_client_t *cl, w8_sizebuf_t *sb);     /* 09CAC0 (edi = sb) */
void GameSession_DropPlayer(int userId, int kicked);       /* 0EF930 (edx = userId) */
void SV_ClearFrames(void *frames);                         /* 0956E0 (&cl->frames) */
void SV_ClearPacketEntities(void *frame);                  /* 095250 (ebx = frame) */
void SV_AllocClientFrames(void);                           /* 0951E0 */
void SV_ClearResourceList(void *pList);                    /* 0A7B80 (edi = pList) */
void NET_ClearLagData(void *list);                         /* 06BC20 (ebx = list) */
void SV_ClearEntities(void);                               /* 0A06A0 */
void FreeAllEntPrivateData(void);                          /* 07BC60 */
void CL_ClearClientState(void);                            /* 028D50 */
void HPAK_FlushHostQueue(void);                            /* 0596E0 */
int Voice_GetCompressedData(char *pchDest, int nCount, int bFinal);   /* 102440 */

/* host.c */
void Host_EndGame(const char *message, ...);               /* 05BC40 */
void Host_Error(const char *error, ...);                   /* 05BD30 */
void SV_ClearClientStates(void);                           /* 05CBB0 */
void Host_ClearClients(qboolean bFramesOnly);              /* 05C7C0 */
#endif
