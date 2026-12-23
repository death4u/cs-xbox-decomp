#ifndef LAUNCHER_C2_H
#define LAUNCHER_C2_H
/* launcher_c2.h - the menus in front of the game and the other programs of the disc they start */
#include "xboxui_client_c2.h"
#include "../cl_dll/gamepad_c2.h"
#include "ui_c2.h"
typedef struct _iobuf FILE;
/* what the next program finds at its start (Sys_RelaunchGame); the options of the match are in Z:\releasemap.txt */
enum { LAUNCH_MENU = 1, LAUNCH_TRAINING, LAUNCH_SINGLEPLAYER, LAUNCH_SYSTEMLINK };
typedef struct { int mode, returnScreen, controller; char m_xC[0x1F8]; int isClient; char m_x208[0xC00 - 0x208]; } LaunchData;
_Static_assert(sizeof(LaunchData) == 0xC00, "launch data");
/* a game in the local network (HostInfo of net_session_c2.h) */
typedef struct {
    char m_x0[0x44];
    wchar16 mapTitle[12];
    char hostName[16];
    byte players, maxPlayers, settings, dedicated, playerVoting, bots;
    byte roundsLeft;                            /* 255: no limit */
    int secondsLeft;                            /* -1: no limit */
    byte optionPreset, friendlyFire;            /* preset 0: custom */
} LanGame;
typedef struct { int allocator; LanGame *begin, *end, *capacity; } LanGameVector;
_Static_assert(sizeof(LanGame) == 0x7C && __builtin_offsetof(LanGame, secondsLeft) == 0x74, "LanGame");
GLOBAL(LanGameVector, g_LanGames);              /* 554230: m_hosts of the session */
GLOBAL(byte, g_bNoLanGames);                    /* 37AF7D */
/* XNQOSINFO of the test with the Live server */
enum { LIVEQOS_COMPLETE = 2 };
typedef struct { byte flags; char m_x1[15]; unsigned upBitsPerSecond; } LiveQos;
GLOBAL(LiveQos, g_LiveQos);                     /* 552694 */
GLOBAL(byte, g_bLiveBadQos); GLOBAL(byte, g_bLiveBadQosShown);      /* 552401, 552402 */
GLOBAL(int, g_iLiveMaxPlayers);                 /* 37AF60 */
GLOBAL(int, s_iLanPlayers); GLOBAL(int, s_iLanBots);                /* 5BD9B0, 5BD9AC */
GLOBAL(int, s_iLivePlayers); GLOBAL(int, s_iLiveBots);              /* 5BD9A8, 5BD9A4 */
GLOBAL(char, g_szLaunchMap[]);                  /* 5265E0 */
GLOBAL(char *, g_pszLaunchCmd);                 /* 552068: the text of releasemap.txt */
GLOBAL(int, g_iBotOptions[]);                   /* 526D70 */
GLOBAL(int, g_iAttractTime);                    /* 5BD9B4: milliseconds without input */
GLOBAL(int, g_iUIAnyInput);                     /* 384F74 */
GLOBAL(byte, g_bAttractMovieEnded);             /* 552400 */
GLOBAL(byte, g_552309);                         /* a controller was chosen */
GLOBAL(int, g_iUITime); GLOBAL(int, g_iUILastTime);                 /* 55236C, 552370 */
GLOBAL(float, g_flUISecondsPerTick);            /* 55235C */
GLOBAL(byte, g_GameSession[]); GLOBAL(byte, g_XOnline5616D0[]);
GLOBAL(byte, g_bLiveSession);                   /* 554EA8 */
GLOBAL(int, g_iVoiceOutput); GLOBAL(int, g_iVoiceOption);           /* 554EAC, 554EA0 */
GLOBAL(byte, g_bHeadsetConnected);              /* 556E10 */
GLOBAL(int, g_74A27C);                          /* the game is paused */
GLOBAL(int, g_iLaunchReturnScreen);             /* 5259E4 */
GLOBAL(int, g_fOnlineGame); GLOBAL(int, g_fLinkGame); GLOBAL(int, g_iGameMode);
GLOBAL(const char *, g_pszLevelName);
GLOBAL(char, g_szDelayedMenu[]);                /* 552408 */
typedef struct __attribute__((aligned(8))) { float secondsPerTick; int m_x4; long long start, elapsed; int running; } UIStopwatch;
GLOBAL(UIStopwatch, g_DelayedMenuTime);         /* 552E48 */
typedef struct { char m_x0[0x18]; byte player[0x28]; int enabled, paused; } ForceFeedback;
GLOBAL(ForceFeedback *, g_pForceFeedback);      /* 552C70 */
GLOBAL(byte, s_bVibrationOn); GLOBAL(byte, s_bInGameVibrationOn);   /* 3A4024, 3A4025 */
GLOBAL(cvar_t *, joypitchinvert);
GLOBAL(cvar_t *, r_righthand);                  /* 551ED8 */
typedef struct SoundSystem_s SoundSystem;
GLOBAL(byte, g_553ED8[]);
#define g_SoundSystem ((SoundSystem *)g_553ED8)
GLOBAL(float, g_LeaderboardColor[4]); GLOBAL(float, g_LeaderboardBackground[4]);        /* 385514, 552E28 */
GLOBAL(byte, g_bLeaderboardFirstPage);          /* 56168A */
GLOBAL(int, g_iLeaderboardState);               /* 560E18 */
GLOBAL(int, g_iLeaderboardRows);                /* 560E1C */
GLOBAL(int, g_iLeaderboardSelection);           /* 5270C0 */
GLOBAL(void *, g_hLeaderboardTask);             /* 5616AC */

void SoundSystem_SetVolume(SoundSystem *self, int category, byte volume);
void UI_ResetClock(void);
byte Movie_Play(const char *name, byte stopOnButton, byte choosePad);
void IN_Commands(byte active);
void Cmd_ExecuteString(const char *text, int source);
int unlink_xb(const char *name);
FILE *fopen(const char *, const char *); int fclose(FILE *); unsigned fwrite(const void *, unsigned, unsigned, FILE *);
void Sys_RelaunchGame(const void *launchData);
void MapCycle_PickRandom(const char *notThis, char *name);
int QueryPerformanceCounter(long long *count);
int MultiByteToWideChar(int codePage, int flags, const char *text, int length, wchar16 *wide, int size);
int WideCharToMultiByte(int codePage, int flags, const wchar16 *wide, int length, char *text, int size, const char *fallback, int *used);
void ForceFeedbackSystem_StartEffect(ForceFeedback *self, int effect, float strength, byte sample);
void IN_SetSensitivityLevel(byte level);
void JoystickConfig_Load(int stickLayout, byte buttonLayout);
int XOnlineTaskClose_2(void *task);              /* a second copy of XOnlineTaskClose in the library section of the statistics */
const char *Live_FindSignedInUser(void *online);
/* the network session and Xbox Live, 0E8000-0FFFFF */
void Live_GetStatusText(WString *title, WString *message);
void NetGame_ChangeMap(void *session, int isNewMap, const char *map);
void GameSession_SendPlayerName(void *session, const char *name);
void GameSession_SetVoiceMask(void *session, int mask);
void GameSession_SetVoiceOutput(void *session, int speakers);
void Live_SetOnlineStatus(byte online);
void LiveBrowse_ShowDetails(void);
void LiveBrowse_Search(int maxPlayers, int minPlayers, int choice2, int choice3, int preset, int choice5, int choice6);
void LiveOptiMatch_LoadOptions(void);
void Leaderboard_LoadOptions(void);
void Leaderboard_Request(int pageUp, int pageDown, int first, int findMe);
void Leaderboard_ShowDetails(void);
void Leaderboard_Think(void);
#endif
