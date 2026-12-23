/* startup_w13.h - the start-up path after w8 (agent w13): CS_main's remaining callees (language table, entity link
 * table, input, profiles, the launcher UI) and the launcher's engine loop (RunEngine, CEngine_Frame, Host_Frame). */
#ifndef STARTUP_W13_H
#define STARTUP_W13_H
#include "startup_w8.h"
#include "w13_test_redirect.h"   /* after startup_w8.h: undoes its redirects of the functions w13 defines */
#include "stl_w12.h"
#ifdef DECOMP_TEST   /* the XAPI calls again, under their redirected names (stdcall originals) */
HANDLE WINAPI CreateFileA(const char *name, DWORD access, DWORD share, void *sec, DWORD disposition, DWORD flags, HANDLE templ);
BOOL WINAPI ReadFile(HANDLE h, void *buf, DWORD n, DWORD *got, void *ovl);
BOOL WINAPI CloseHandle(HANDLE h);
DWORD WINAPI GetFileSize(HANDLE h, DWORD *hi);
DWORD WINAPI SetFilePointer(HANDLE h, int32_t dist, int32_t *dist_hi, DWORD method);
WCHAR *WINAPI lstrcpynW(WCHAR *dst, const WCHAR *src, int n);
DWORD WINAPI XCreateSaveGame(const char *root, const WCHAR *name, DWORD disposition, DWORD flags, char *path, unsigned pathsize);
HANDLE WINAPI XCalculateSignatureBegin(DWORD flags);
DWORD WINAPI XCalculateSignatureUpdate(HANDLE h, const void *data, DWORD size);
DWORD WINAPI XCalculateSignatureEnd(HANDLE h, XCALCSIG_SIGNATURE *sig);
void Cmd_AddCommand(const char *name, void (*fn)(void));
DWORD WINAPI GetFileAttributesA(const char *name);
void CInitTracker_Init(CInitTracker *t, const char *init, const char *shutdown, int listnum);
void CInitTracker_Shutdown(CInitTracker *t, const char *shutdown, int listnum);
void Cbuf_AddText(const char *text);
void FileSystem_Init(void);
void *GetLaunchData(void);
HANDLE WINAPI CreateEventA(void *sec, BOOL manual, BOOL initial, const char *name);
DWORD WINAPI XGetLanguage(void);
DWORD WINAPI XGetGameRegion(void);
DWORD WINAPI XQueryDriveD(void);
int WINAPI WideCharToMultiByte(unsigned cp, DWORD flags, const WCHAR *w, int nw, char *m, int nm, const char *def, BOOL *useddef);
#endif
void *memcpy(void *d, const void *s, w8_size_t n);

/* std::map<int, std::string> (node 0x30, mapis_node of stl_w12.h) and its operator[] */
typedef struct { void *alval; mapis_node *head; unsigned size; } mapis_map;
msvc_string *MapIS_Index(mapis_map *m, const int *key);       /* 0AE5E0 (edx = map, ecx = &key): operator[] (C: LanguageMap_Get, same order) */

/* language table (lang.cpp?): language id (XGetLanguage) -> name, and the loaded string table */
GLOBAL(mapis_map, g_LangNames);              /* 553850: map<int, string> */
GLOBAL(msvc_string, g_LangGame);             /* 384DC0: the game directory ("cstrike") */
GLOBAL(msvc_string, g_LangFileSuffix);       /* 384E30 */
void Lang_Init(void);                                         /* 0BA550 */
void Lang_Clear(void);                                        /* 0BAAA0 */
int Lang_SetGame(const char *game);                           /* 0BABF0 (edx = game) */
int Lang_LoadFile(msvc_string path);                          /* 0BAD30 (string by value, the callee destroys it) */

/* the export table: the game DLL's exported functions by name (the Xbox has one image, no GetProcAddress); a
 * multimap<const char *, void *> keyed by the name pointer, a function-local static */
typedef struct exptab_node_s { struct exptab_node_s *left, *parent, *right; const char *name; void *fn; char color, isnil; } exptab_node;
typedef struct { void *alval; exptab_node *head; unsigned size; } exptab_map;
typedef struct { const char *name; void *fn; } exptab_pair;
typedef struct { exptab_node *it; char inserted; } exptab_result;
exptab_map *ExportTable_Get(void);                                                    /* 0C25D0 */
exptab_result *ExportTable_Insert(exptab_map *m, const exptab_pair *val, exptab_result *res); /* 0C2980 (eax = map, ebx = val) */
void LinkEntityTable_Init(void);                                                      /* 0C2710 */
void HUD_GetStudioModelInterface(void);  /* 193BF0 (cl_dll) */
void Server_GetBlendingInterface(void);  /* 131B20 */
void light(void);                        /* 133D10 */
void ammo_9mm(void);                     /* 133310 */
void item_suit(void);                    /* 12AF50 */
void func_door(void);                    /* 134880 */
void cycler_sprite(void);                /* 130D40 */
void info_target(void);                  /* 16CE90 */
void env_lightning(void);                /* 12C4E0 (env_beam) */

/* the controllers: XBInput of the XDK samples (XBGAMEPAD with the game's additions), state at 384E70 */
typedef struct {
    XINPUT_GAMEPAD pad;                 /* 00: the current state */
    float fX1, fY1, fX2, fY2;           /* 14: thumb sticks, -1..1 */
    unsigned short wLastButtons;        /* 24 */
    int bLastAnalogButtons[8];          /* 28 */
    unsigned short wPressedButtons;     /* 48 */
    int bPressedAnalogButtons[8];       /* 4C */
    byte m_x6C[0xB8 - 0x6C];
    XINPUT_CAPABILITIES caps;           /* B8 */
    HANDLE hDevice;                     /* D4 */
    int bInserted, bRemoved;            /* D8 */
} XBGAMEPAD;
typedef struct {
    XINPUT_POLLING_PARAMETERS poll;     /* 000 */
    const XDEVICE_PREALLOC_TYPE *types; /* 004 */
    DWORD ntypes;                       /* 008 */
    byte m_x00C[0x108 - 0xC];
    XBGAMEPAD gamepads[4];              /* 108 (g_Gamepads, 384F78) */
    int activeGamepad;                  /* 488 (g_iActiveGamepad, 3852F8) */
    XINPUT_STATE states[4];             /* 48C */
} XBInput;
_Static_assert(sizeof(XBGAMEPAD) == 0xE0, "XBGAMEPAD");
_Static_assert(__builtin_offsetof(XBInput, states) == 0x48C, "XBInput");
void Input_Init(void *state);                                   /* 0BD7E0 (stdcall) */

/* the player profile (0x152 bytes: the name in 16 wide characters first); the current profile's name is kept in
 * T:\CurrentProfile.dat, its data in the save game "Profile: <name>" (data.bin: version 13, the profile, signature) */
#define PROFILE_SIZE 0x152
#define PROFILE_VERSION 13
GLOBAL(const byte, g_DefaultProfile[PROFILE_SIZE]);  /* 3288E8 */
int Profile_LoadCurrent(void);                       /* 019820: 0 = ok, 1 = no file, 2 = bad file */
int Profile_LoadData(byte *profile);                 /* 0191F0 (ebx = profile): 0 = ok, 1 = no save game, 2 = bad (defaults) */

/* the launcher UI (the Xbox front end's menu scripts call these commands) */
GLOBAL(byte, g_bXboxUILauncher);   /* 55230D */
void XboxUI_InitLauncher(void);    /* 0E4980 */
/* the commands (XUI_Nop is the empty function 1141E0 that several share) */
void XUI_StartScreenSimulate(void);                     /* 0E1A70 */
void XUI_MainMenuSimulate(void);                        /* 0E1BC0 */
void XUI_PrintProfileName(void);                        /* 0E1AC0 */
void XUI_PlayCredits(void);                             /* 0E1BF0 */
void XUI_LaunchTrainingMap(void);                       /* 0E18B0 */
void XUI_Nop(void);                                     /* 1141E0 */
void XUI_SinglePlayerMatchOptionsAccept(void);          /* 0E1C70 */
void XUI_SinglePlayerMatchOptionsReset(void);           /* 0E1CC0 */
void XUI_SinglePlayerMatchOptionsSimulate(void);        /* 0E1D10 */
void XUI_SinglePlayerMatchCustomOptionsReset(void);     /* 0E1D90 */
void XUI_SinglePlayerMatchCustomOptionsSimulate(void);  /* 0E1DE0 */
void XUI_SinglePlayerMatchBotOptionsRecord(void);       /* 0E1FB0 */
void XUI_SinglePlayerMatchBotOptionsRestore(void);      /* 0E2000 */
void XUI_SinglePlayerMatchBotOptionsReset(void);        /* 0E2050 */
void XUI_SetCurrentOnlineOptions(void);                 /* 0E6170 */
void XUI_ControllerSetupSimulate(void);                 /* 0E20A0 */
void XUI_ControllerOptionsSimulate(void);               /* 0E45E0 */
void XUI_SinglePlayerStartSession(void);                /* 0E2270 */
void XUI_LocalServerOptionsAccept(void);                /* 0E2620 */
void XUI_LocalServerOptionsReset(void);                 /* 0E2670 */
void XUI_LocalServerOptionsSimulate(void);              /* 0E26C0 */
void XUI_LocalServerCustomOptionsReset(void);           /* 0E2900 */
void XUI_LocalServerCustomOptionsSimulate(void);        /* 0E2950 */
void XUI_SystemLinkStartSession(void);                  /* 0E2D20 */
void XUI_SystemLinkEndSession(void);                    /* 0E6370 */
void XUI_LocalServerBrowseServersSimulate(void);        /* 0E3040 */
void XUI_LiveMainScreenSimulate(void);                  /* 0E3930 */
void XUI_LiveServerOptionsInit(void);                   /* 0E3960 */
void XUI_LiveServerOptionsAccept(void);                 /* 0E3A50 */
void XUI_LiveServerOptionsReset(void);                  /* 0E3AA0 */
void XUI_LiveServerOptionsSimulate(void);               /* 0E3B00 */
void XUI_LiveServerQOSSimulate(void);                   /* 0E3EA0 */
void XUI_LiveServerCustomOptionsReset(void);            /* 0E3EC0 */
void XUI_LiveServerCustomOptionsSimulate(void);         /* 0E3F10 */
void XUI_LiveOptiMatchOptionsInit(void);                /* 0E4340 */
void XUI_LiveOptiMatchOptionsAccept(void);              /* 0E41E0 */
void XUI_LiveOptiMatchOptionsReset(void);               /* 0E4350 */
void XUI_LiveOptiMatchOptionsSimulate(void);            /* 0E43F0 */
void XUI_LivePlayersListSimulate(void);                 /* 0E44D0 */
void XUI_LiveLeaderboardOptionsInit(void);              /* 0E4570 */
void XUI_LiveLeaderboardOptionsAccept(void);            /* 0E4580 */
void XUI_LiveLeaderboardDisplayInit(void);              /* 0E4650 */
void XUI_LiveLeaderboardDisplayTop(void);               /* 0E48B0 */
void XUI_LiveLeaderboardDisplayFindMe(void);            /* 0E48D0 */
void XUI_LiveLeaderboardDisplayDetails(void);           /* 0E48F0 */
void XUI_LiveLeaderboardDisplayStop(void);              /* 0E4910 */
void XUI_LiveLeaderboardDisplayPageUp(void);            /* 0E4930 */
void XUI_LiveLeaderboardDisplayPageDown(void);          /* 0E4950 */
void XUI_LiveLeaderboardDisplaySimulate(void);          /* 0E4970 */
void XUI_LiveBrowseServersSimulate(void);               /* 0E40E0 */

/* ---- the launcher's engine loop (sys_dll / the launcher's main): RunEngine and the objects it drives */
typedef struct w13_IEngine w13_IEngine;
typedef struct {
    void *slot0;
    byte (W8_THISCALL *Load)(w13_IEngine *e, int dedicated, const char *basedir, const char *cmdline);  /* +04 */
    void (W8_THISCALL *Unload)(w13_IEngine *e);                       /* +08 */
    void *slot3[4];
    void (W8_THISCALL *Frame)(w13_IEngine *e);                        /* +1C */
    void *slot8[7];
    int (W8_THISCALL *GetQuitting)(w13_IEngine *e);                   /* +3C */
    void (W8_THISCALL *SetQuitting)(w13_IEngine *e, int quit);        /* +40 */
} w13_IEngineVtbl;
struct w13_IEngine { const w13_IEngineVtbl *vtbl; };
typedef struct w13_IObj w13_IObj;   /* the game object and the video mode: Init(instance) / Shutdown() */
typedef struct {
    void *slot0;
    byte (W8_THISCALL *Init)(w13_IObj *o, void *instance);            /* +04 */
    void (W8_THISCALL *Shutdown)(w13_IObj *o);                        /* +08 */
} w13_IObjVtbl;
struct w13_IObj { const w13_IObjVtbl *vtbl; };
GLOBAL(w13_IEngine *, eng);                 /* 379FA4 (-> the CEngine at 5535B0) */
GLOBAL(w13_IObj *, videomode);              /* 551FE8 */
#define w13_game ((w13_IObj *)game)         /* 379FAC (-> the CGame at 5535E8) */
GLOBAL(int, g_FrameRate379FA8);             /* 379FA8: 30, 60 for a dedicated server */
GLOBAL(char, g_szOrigCmdLine[]);            /* 5D35C0 */
GLOBAL(const void, g_CFileSystemXbox_vtbl); /* 345A58: the vtable the launcher's file system object gets */
GLOBAL(byte, g_554E78);
GLOBAL(byte, g_bEngineLoaded552488);        /* 552488 */
GLOBAL(byte, g_552495);
GLOBAL(int, g_554214);                      /* in g_GameSession (554208 + 0C) */
GLOBAL(byte, g_GameSession[]);              /* 554208 (named by chat2) */
GLOBAL(byte, g_XOnline5616D0[]);            /* 5616D0: the online state (signed-in users at +244) */
GLOBAL(w8_cvar_t, cl_name);                 /* 371B90: "name" */
GLOBAL(byte, g_bCacheReady552D68);          /* 552D68 */
GLOBAL(int, g_bRebootToDash5522E8);         /* 5522E8 */
GLOBAL(const char *, g_pszLevelName);       /* 55209C (named by chat2) */
GLOBAL(int, g_bLevelSoundsLoaded5518A4);    /* 5518A4 */
GLOBAL(int, g_55194C);
GLOBAL(const char *, g_pszProgName);        /* 379F94 */
GLOBAL(char *, g_largv[100]);               /* 5EF4E0 */
GLOBAL(const void, g_CVideoMode_vtbl);      /* 339E68 */
int RunEngine(const char *basedir, const char *instance, const char *cmdline, const char *launchcmd); /* 0AD8A0 (ecx = basedir) */
void Sys_InitArgv(char *cmdline);                     /* 0AD250 (eax = cmdline) */
void COM_InitArgv(char **argv, int argc);             /* 03F1B0 (eax = argv) */
void Launcher_C2960(const char *name);                /* 0C2960 (empty) */
void VideoMode_Create(void);                          /* 0AF8B0 */
byte CGame_Init(void *self, void *instance);          /* 0AFAF0 (thiscall) */
char *Live_FindSignedInUser(byte *online);            /* 0ACFA0 (edx = online state): the first signed-in user's gamertag */
byte GameSession_F2CF0(void);                         /* 0F2CF0 */
void GameSession_F1770(int flag, void *session, int x);  /* 0F1770 (al = flag, esi = session, s0; callee pops) */
void GameSession_ReadCvars(void *session);            /* 0F07D0 (callee pops) */
void GameSession_F0640(void *session);                /* 0F0640 (callee pops) */
void GameSession_F04C0(void *session);                /* 0F04C0 (callee pops) */
void UI_CloseAll(void);                             /* 0CA0B0 */
void ClientUI_Command(const char *cmd);               /* 0CA6F0 (edx = cmd) */
byte *UI_FindDialog(const char *name);                /* 0D71E0 (edi = name) */
byte Cache_NeedsCopy(byte *ready);                    /* 0C6670 (callee pops) */
void Cache_StartCopy(byte *ready);                    /* 0C6490 (esi = ready) */
void Movie_PlayFromMemory(const char *file, int skippable, void (*idle)(void)); /* 0C6F70 (eax = file) */
void Movie_Idle(void);                                /* 0C5E70 */
void RunEngine_CacheIdle(void);                       /* 0AD870 (the idle callback while the cache copies) */
void Xbox_PlayMapAmbience(const char *map);           /* 0BEE90 */
void Sound_LevelStart_2F420(void);                    /* 02F420 */
void Xbox_Reboot(void);                               /* 108470 (does not return) */
void SoundMgr_LoadBank(void *mgr, const char *name, int x);      /* 105CA0 (stdcall; XACT range) */
void SoundMgr_LoadStreamBank(void *mgr, const char *name, int x);/* 1055D0 (stdcall; XACT range) */
void MStr_Destroy(msvc_string *s);                    /* 012BC0 (ecx = s) */
int _snprintf(char *b, w8_size_t n, const char *fmt, ...);

/* ---- the frame: CEngine::Frame (sys_engine.cpp) and Host_Frame (host.c) */
typedef struct w13_CEngine w13_CEngine;
typedef struct {
    void *slot0[3];
    void (W8_THISCALL *SetState)(w13_CEngine *e, int state);         /* +0C */
    void *slot4[12];
    void (W8_THISCALL *SetQuitting)(w13_CEngine *e, int quit);       /* +40 */
} w13_CEngineVtbl;
struct w13_CEngine {
    const w13_CEngineVtbl *vtbl;        /* 00 */
    int m_nQuitting;                    /* 04 */
    int m_nDLLState;                    /* 08: 0 inactive, 1 active, 2 paused, 3 restart, 5 quit */
    int _pad;
    double m_fCurTime, m_fFrameTime, m_fOldTime;   /* 10 18 20 */
};
typedef struct w13_IGameV w13_IGameV;
typedef struct {
    void *slot0[4];
    void (W8_THISCALL *SleepUntilInput)(w13_IGameV *g, int time);    /* +10 */
    void *slot5[5];
    byte (W8_THISCALL *IsActiveApp)(w13_IGameV *g);                  /* +28 */
} w13_IGameVVtbl;
struct w13_IGameV { const w13_IGameVVtbl *vtbl; };
GLOBAL(int, g_bEngineBusy);          /* 5EF7C4 (frame time forced to 0) */
int CEngine_Frame(w13_CEngine *e);                    /* 0AEDA0 (thiscall) */
int Host_Frame(float time, int iState, int *stateInfo);   /* 05D5D0 */
void Host_RunFrame(float time);                         /* 05D2E0 */
void GameSession_Frame(void *session);                /* 0E9C00 (thiscall) */
GLOBAL(w8_cvar_t, host_profile);            /* 377DAC */
GLOBAL(int, giStateInfo);                   /* 551F98 */
GLOBAL(double, host_profile_timetotal);     /* 43E0C8 */
GLOBAL(int, host_profile_timecount);        /* 43E104 */
GLOBAL(int, svs_maxclients);                /* 636CE8 */
GLOBAL(byte *, svs_clients);                /* 636CE4 (client_t: 0x5010 bytes, active first) */
/* host_abortserver: Host_Error / Host_EndGame longjmp here.  The test image uses the original's jmp_buf and
 * _setjmp3; the Vita a native jmp_buf (whoever decompiles the longjmp side must use HOST_ABORTSERVER too) */
#ifdef DECOMP_TEST
int _setjmp3(void *buf, int n) __attribute__((returns_twice));   /* 22EC0C */
GLOBAL(byte, host_abortserver[0x40]);       /* 6CE060 */
#define HOST_ABORTSERVER host_abortserver
#define HOST_SETJMP(b) _setjmp3((b), 0)
#else
#include <setjmp.h>
extern jmp_buf host_abortserver_native;
#define HOST_ABORTSERVER host_abortserver_native
#define HOST_SETJMP(b) setjmp(b)
#endif

/* Host_RunFrame (host.c); names in the order of GoldSrc's Host_RunFrame, address names where the role is unclear */
void Host_RunFrame(float time);                         /* 05D2E0 */
void X_C84D0(void);                                    /* 0C84D0 */
void Live_Frame(void *online);                         /* 0F3840 (ecx = online) */
void Scr_F4CD0(void);                                  /* 0F4CD0 */
void Session_F79F0(void *obj);                         /* 0F79F0 (ecx = obj) */
int Host_FilterTime(float time);                       /* 05CD00 */
void CL_SignonComplete(void);                          /* 0269A0 */
void ClientDLL_UpdateClientData(void);                 /* 01CC10 */
void CL_Move(void);                                    /* 02AC80 */
void SV_Frame(void);                                   /* 0A1D20 */
void Host_A1CC0(void);                                 /* 0A1CC0 */
void ClientDLL_Frame(double time);                     /* 01CBD0 */
void CL_ReadPackets(void);                             /* 028A40 */
void CL_PredictMove(int repredicting);                 /* 032EB0 */
void CL_CheckPredictionError(void);                    /* 0323B0 */
void Voice_Idle(float frametime);                      /* 101FD0 */
void CL_264E0(void);                                   /* 0264E0 */
void CL_CheckForResend(void);                          /* 0298F0 */
void CL_297D0(void);                                   /* 0297D0 */
int CL_2E230(void);                                    /* 02E230 */
void CL_UpdateFade(void);                              /* 0269E0 */
void Auth_ClientFrame(void);                                   /* 0B70D0 */
void Host_5D280(void);                                 /* 05D280 */
void S_Update_33B10(void);                             /* 033B10 */
void SCR_UpdateScreen(int x);                          /* 055E10 */
void CL_DecayLights_2A7F0(void);                       /* 02A7F0 */
void Host_5D1E0(void);                                 /* 05D1E0 */
void Host_Speeds(double *time);                        /* 05CFF0 (esi = time) */
void CL_30700(void);                                   /* 030700 */
void Host_UpdateStats(void);                           /* 05E410 */
void Host_Quit_f(void);                                /* 05E740 */
GLOBAL(byte, host_enddemo[0x40]);          /* 6CE000 (test image: the original's jmp_buf; see HOST_ABORTSERVER) */
GLOBAL(int, g_551F94);
GLOBAL(byte, g_XObj5590A8[]);               /* 5590A8 */
typedef void (*w13_voidfn)(void);
typedef void (*w13_dblfn)(double);
GLOBAL(w13_voidfn, g_pfn43EB50);
GLOBAL(w13_dblfn, g_pfn5EF130);
GLOBAL(w13_voidfn, g_pfnClientFrame7D6CE8);   /* 7D6CE8 */
GLOBAL(int, g_bClientDllCall);              /* 7D6D4C (named by chat2) */
GLOBAL(double, host_frametime);             /* 6CE0E0 */
GLOBAL(double, rolling_fps);                /* 551D88 */
GLOBAL(int, sv_active);                     /* 5EF7C0 */
GLOBAL(double, host_times[6]);              /* 43E0D0 */
GLOBAL(int, cls_netchan_sequences);         /* 781320 */
GLOBAL(int, g_oldIncomingSequence371FF0);   /* 371FF0 */
GLOBAL(int, g_379F90);
GLOBAL(int, g_551FC8);
GLOBAL(int, host_framecount);               /* 6CE048 */
GLOBAL(double, sv_time);                    /* 5EF7D0 */
GLOBAL(w8_cvar_t, sv_stats);                /* 377D44 */
GLOBAL(w8_cvar_t, host_killtime);           /* 377D30 */
#ifdef DECOMP_TEST
#define HOST_ENDDEMO host_enddemo
#else
extern jmp_buf host_enddemo_native;
#define HOST_ENDDEMO host_enddemo_native
#endif
#endif
