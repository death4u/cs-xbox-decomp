#ifndef LIVE_BROWSER_C2_H
#define LIVE_BROWSER_C2_H
/* live_browser_c2.h - finding and hosting games over Xbox Live */
#include "xlive_match_c2.h"
enum { LIVEMATCH_NONE, LIVEMATCH_QUICK, LIVEMATCH_BROWSE, LIVEMATCH_FRIEND = 4, LIVEMATCH_REJOIN, LIVEMATCH_INVITED };   /* g_LiveMatchState */
enum { RESERVE_FAILED, RESERVE_ACCEPTED, RESERVE_REFUSED, RESERVE_NO_ANSWER = 255 };                                    /* g_ReserveResult */
enum { MATCH_MAP = MATCH_HOST_NAME + 1, MATCH_BOMB_MAP, MATCH_BOT_QUOTA, MATCH_BOT_DIFFICULTY, MATCH_X22, MATCH_DIFFICULTY, MATCH_OLD_SESSION };
/* choices in the menus that the profile keeps */
enum { PROFILE_OPTIMATCH = 0x31, PROFILE_SERVER_OPTIONS = 0x38, PROFILE_SERVER_OPTIONS_COUNT = 10, PROFILE_CUSTOM_OPTIONS = 0x42, PROFILE_CUSTOM_OPTIONS_COUNT = 9, PROFILE_SERVER_MAP = 0x4B };
typedef struct { char m_x0[0x28]; XNetId session; } LiveFriendInfo;         /* the start of XONLINE_FRIEND */
typedef struct { int m_x0[4]; float scaleX, scaleY; } FontScale;            /* CXBFont */
GLOBAL(unsigned, g_LiveBrowseRowCount);              /* 552498 */
GLOBAL(UIRow *, g_LiveBrowseRows[]);                 /* 559040 */
GLOBAL(float, g_LiveBrowseText[4]);                  /* 385574 */
GLOBAL(float, g_LiveBrowseBack[4]);                  /* 552E98 */
GLOBAL(byte, g_bLiveBrowserOpen);                    /* 552493 */
GLOBAL(int, g_SelectedSession);                      /* 558F98 */
GLOBAL(long long, g_LiveFilters[LIVE_FILTERS]);      /* 558FA0 */
GLOBAL(int, g_LiveHostState);                        /* 558FE0: 1: being registered, 2: done */
GLOBAL(Stopwatch, g_LiveSearchTimer);                /* 558FE8 */
GLOBAL(int, g_FriendSlotType);                       /* 55900C */
GLOBAL(HostStats, g_HostStats);                      /* 559010 */
GLOBAL(int, g_bListenAsGuest);                       /* 559034 */
GLOBAL(XNetId, g_GuestListenId);                     /* 559038 */
GLOBAL(byte, g_SessionTried[SEARCH_RESULTS_MAX]);    /* 5D3578 */
GLOBAL(byte, g_SessionIsFriend[SEARCH_RESULTS_MAX]); /* 5D355C: 255: not known yet */
GLOBAL(void *, g_pBrowseFriends);                    /* 5BD9E8 */
GLOBAL(const XNetId, g_XbeFileTime);                 /* 552070 */
GLOBAL(const XNetId, g_HostVersion);                 /* 37AF90 */
GLOBAL(const char *const, g_MapNames[]);             /* 37AF98: in the order of their numbers, NULL at the end */
GLOBAL(void *, g_pUIFont);                           /* 5523E8 */
GLOBAL(int, g_iRoundSecondsLeft);                    /* 37CA88 */
GLOBAL(int, g_nRoundsPlayed);                        /* 552ACC */
wchar16 *wcscpy_xb(wchar16 *to, const wchar16 *from);
char *Map_TitleFromIndex(int index, char *title);
int MapTitle_IndexFromName(const char *name);
void LiveBrowse_Connect(int fromList, int rejoin);
void LiveBrowse_Join(int fromList);
void LiveFriend_Connect(void);
void Live_JoinFriend(const LiveFriendInfo *friend_, int slotType);
void Live_ShowAcceptedInvite(void);
void Live_HostMatch(const MatchSetup *setup);
void LiveHost_Start(void);
#endif
