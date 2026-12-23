#ifndef XBOXUI_CLIENT_C2_H
#define XBOXUI_CLIENT_C2_H
/* xboxui_client_c2.h - the menu client: open screens, console command "xbui", player profile */
#include "basedll_c22.h"
#include "xboxui_parse_c2.h"
#include "xboxui_draw_c2.h"

/* cmd.c of the engine: Cmd_Argc and Cmd_Argv, inlined into every command */
GLOBAL(unsigned, cmd_argc);                     /* 4253E8 */
GLOBAL(const char *, cmd_argv[80]);             /* 4251A8 */
GLOBAL(const char *, cmd_null_string);          /* 3720A8 */
typedef void (*CmdArgcHook)(void);
typedef void (*CmdArgvHook)(int *index);
GLOBAL(CmdArgcHook, g_pfnCmdArgcHook);          /* 378558 */
GLOBAL(CmdArgvHook, g_pfnCmdArgvHook);          /* 37855C */
static inline int Cmd_Argc(void) { g_pfnCmdArgcHook(); return cmd_argc; }
static inline const char *Cmd_Argv(int index) { g_pfnCmdArgvHook(&index); return (unsigned)index < cmd_argc ? cmd_argv[index] : cmd_null_string; }
void Cmd_AddCommand(const char *name, void (*function)(void));
void Cbuf_AddText(const char *text);
void Cvar_RegisterVariable(cvar_t *variable);

/* the player profile, a save game of its own (startup_w13.c reads and writes it) */
enum { UIPROFILE_NAME = 16, UIPROFILE_CHOICES = 128, UIPROFILE_MAX = 50 };
typedef struct {
    wchar16 name[UIPROFILE_NAME];
    byte soundtrackMenu, soundtrackGame;        /* rows 5 and 6 of the sound screen */
    byte effectsVolume, musicVolume, voiceVolume, soundRow4, ambientVolume;
    byte online[4];                             /* rows 1, 2, 0, 3 of the online options */
    byte controller[5];                         /* inverted look, sensitivity, fast look, ... */
    byte showHints;
    byte optiMatch[7];                          /* 31: rows of the search for a game on Xbox Live */
    byte m_x38;
    byte livePlayers;                           /* 39: for a game of one's own */
    char m_x3A[0x4C - 0x3A];
    byte leaderboard[3];
    byte stickLayout, buttonLayout;
    byte menuChoices[UIPROFILE_CHOICES];        /* the choices of all other menus: their number, then the choices in the order of the screens */
    byte gameMenuChoices[UIPROFILE_CHOICES];
    char m_x151;
} UIProfile;
_Static_assert(sizeof(UIProfile) == 0x152 && __builtin_offsetof(UIProfile, controller) == 0x2B && __builtin_offsetof(UIProfile, menuChoices) == 0x51, "profile");
GLOBAL(wchar16, g_wszProfileName[]);            /* 552398: the profile that was picked for renaming or deletion */
GLOBAL(UIProfile, g_ProfileState);              /* 552F78: the profile that is in use */
GLOBAL(const UIProfile, g_DefaultProfile);      /* 3288E8 */
GLOBAL(byte, g_552344);                         /* a profile is loaded */
#define g_bProfileLoaded g_552344
GLOBAL(byte, g_bUIProfileListChanged);          /* 552374: read the list again and select ... */
GLOBAL(wchar16, g_wszUIProfileToSelect[UIPROFILE_NAME]);   /* 552378 */
GLOBAL(byte, g_bUIAllProfilesCorrupt);          /* 552375 */
GLOBAL(byte, g_bUIHasPlayerData);               /* 5523FB: the menus show the settings of the profile */
int Profile_LoadCurrent(void);                  /* 0 = ok, 1 = no file, 2 = bad file */
int Profile_LoadData(UIProfile *profile);
int Profile_Save(UIProfile *profile);
void Profile_MakeCurrent(void);
int Profile_Delete(UIProfile *profile);
int Profile_ListNames(wchar16 (*names)[16], int max);
byte UIProfileList_LoadSelected(UIProfileList *self, UIProfile *profile);
byte UIProfileList_DeleteSelected(UIProfileList *self);

/* xbox: XAPI */
typedef struct { unsigned dwFileAttributes, times[6], nFileSizeHigh, nFileSizeLow; } WIN32_FILE_ATTRIBUTE_DATA;
typedef struct { char wfd[0x140]; char szSaveGameDirectory[0x104]; wchar16 szSaveGameName[128]; } XGAME_FIND_DATA;
typedef struct { char wfd[0x140]; char szContentDirectory[0x104]; unsigned dwTitleID, qwOfferingID[2]; wchar16 szDisplayName[128]; } XCONTENT_FIND_DATA;
typedef struct { unsigned dwReason, dwContext, dwParameter1, dwParameter2; byte Reserved[3072 - 16]; } LD_LAUNCH_DASHBOARD;
#define XLD_LAUNCH_DASHBOARD_MEMORY 2
#define INVALID_HANDLE_VALUE_ ((void *)-1)
#define OPEN_EXISTING_ 3
int GetFileAttributesExA(const char *name, int level, void *data);
int GetDiskFreeSpaceExA(const char *root, unsigned long long *available, unsigned long long *total, unsigned long long *free);
void *XFindFirstSaveGame(const char *root, XGAME_FIND_DATA *data);
void *XFindFirstContent(const char *root, int type, XCONTENT_FIND_DATA *data);
int XFindNextContent(void *find, XCONTENT_FIND_DATA *data);
int XFindClose(void *find);
int XCreateSaveGame(const char *root, const wchar16 *name, int disposition, int flags, char *path, int pathSize);
int XLaunchNewImageA(const char *image, void *launchData);
int XNetGetEthernetLinkStatus(void);
unsigned GetTickCount(void);
wchar16 *lstrcpynW(wchar16 *to, const wchar16 *from, int size);
int lstrcmpW(const wchar16 *a, const wchar16 *b);
int lstrcmpiA(const char *a, const char *b);
int wcscmp(const wchar16 *a, const wchar16 *b);
wchar16 *wcsstr(const wchar16 *text, const wchar16 *find);
char *_itoa(int value, char *text, int radix);
char *strstr(const char *, const char *);

/* screens */
GLOBAL(float, g_flUITeamOverride);              /* 371BB0: the team to join without asking (0: ask) */
GLOBAL(int, g_iUITeamOverride);                 /* 55248C: the same, from Xbox Live */
GLOBAL(int, g_iUISelectedTexture);              /* 385420 */
GLOBAL(byte, g_bUIOpenSound);                   /* 37A818 */
GLOBAL(byte, g_bXboxUILauncher);                /* 55230D */
GLOBAL(int, g_iUIFontHeight);                   /* 37A81C */
UIDialog *UI_FindDialog(const char *name);
UIDialog *UI_FindOpenDialog(const char *name);
void UI_OpenScreen(const char *name, byte swap);
void UI_PushScreen(UIDialog *screen);
void UI_SwapScreen(UIDialog *screen);
void UI_ScreenOpened(void);
void UI_CloseAll(void);
void *UI_LoadScreenResources(const char *name);
void UI_FreeScreenResources(const char *name);
int UI_PauseGame(byte pause);
void UI_StorePlayerData(void);                  /* console command stuffUItoPlayerData */
void UI_FetchPlayerData(void);                  /* stuffPlayerDataToUI */
void UI_FatalError(const char *format, ...);
void ClientUI_Command(const char *command);
byte UITable_MoveSelection(int delta);
void UI_JoinTeam(int team);
void UI_SendShowHints(void);
void UIDialog_LoadImages(UIDialog *self);
UIFont *CXBFont_Construct(UIFont *self);        /* xbfont.cpp of the Xbox SDK samples */
int CXBFont_Create(UIFont *self, const char *path, int unused);
#endif
