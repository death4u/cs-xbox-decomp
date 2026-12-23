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
#endif
