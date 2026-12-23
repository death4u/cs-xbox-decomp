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
#endif
void *memcpy(void *d, const void *s, w8_size_t n);

/* std::map<int, std::string> (node 0x30, mapis_node of stl_w12.h) and its operator[] */
typedef struct { void *alval; mapis_node *head; unsigned size; } mapis_map;
msvc_string *MapIS_Index(const int *key, mapis_map *m);       /* 0AE5E0 (ecx = &key, edx = map): operator[] */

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
#endif
