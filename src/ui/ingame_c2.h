#ifndef INGAME_C2_H
#define INGAME_C2_H
/* ingame_c2.h - what the menus over the game look at */
#include "launcher_c2.h"
/* the players of the network session (NetPlayer of net_session_c2.h) */
typedef struct { char name[16]; char m_x10[0x38]; byte pad : 2, team : 3, dead : 3; char m_x49[0x60 - 0x49]; } SessionPlayer;
typedef struct { int allocator; SessionPlayer *begin, *end, *capacity; } SessionPlayerVector;
_Static_assert(sizeof(SessionPlayer) == 0x60, "SessionPlayer");
GLOBAL(SessionPlayerVector, g_SessionPlayers);  /* 554240 */
GLOBAL(byte, g_bDedicatedSession);              /* 554344 */
GLOBAL(char, g_szHostName[16]);                 /* 5548E8 */
GLOBAL(wchar16, g_wszMapTitle[12]);             /* 5548D0 */
GLOBAL(byte, g_bMapTitleChanged);               /* 3A4026 */
GLOBAL(cvar_t, mp_dedicated_server);
/* pairs: this game, all games */
typedef union { struct { int values[18]; int m_x48[2]; unsigned shots[2], hits[2]; int m_x60[2]; }; int all[26]; } PlayerStats;
void UTIL_GetPlayerStats(PlayerStats *stats);
GLOBAL(UIStopwatch, g_IntermissionTime);        /* 5D34E8: static in XUI_ScoreboardSimulate */
GLOBAL(byte, g_bIntermissionTimeInit);          /* 5D3508 */
GLOBAL(byte, g_bIntermissionShown);             /* 5BD9B9 */
GLOBAL(byte, g_bIntermissionSecond);            /* 5BD9B8 */
GLOBAL(UIStopwatch, g_BuyMenuButtonTime);       /* 552E68 */
GLOBAL(UIDialog *, g_pClosedBuyMenu);           /* 552348 */
GLOBAL(void *, gViewPort);                      /* 552B7C */
GLOBAL(char, g_szChosenNextMap[]); GLOBAL(char, g_szNextTeam[]);          /* 526EC0, 526DC0 */
GLOBAL(int, g_LaunchSetting0); GLOBAL(int, g_LaunchSetting1);
void CStopwatch_Construct(UIStopwatch *self);
void CStopwatch_Start(UIStopwatch *self);
float CStopwatch_GetSeconds(UIStopwatch *self);
void ScorePanel_Simulate(void *panel);
float GetRoundTimeLeft(void);
void UI_PopScreen(void);
WString *WString_AppendText(WString *self, const wchar16 *text, unsigned length);
int swprintf(wchar16 *, const wchar16 *, ...);
void GameSession_SendHostQuit(void *session, byte quit);
void GameSession_SendLeaving(void *session);
void XUI_SystemLinkEndSession(void);
#endif
