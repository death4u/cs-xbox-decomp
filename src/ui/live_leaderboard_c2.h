#ifndef LIVE_LEADERBOARD_C2_H
#define LIVE_LEADERBOARD_C2_H
/* live_leaderboard_c2.h - the leaderboards of Counter-Strike: writing the statistics after each round, and the menu that shows them */
#include "xlive_stats_c2.h"
#include "live_browser_c2.h"
/* the boards: 5 groups of 3; the first group holds the ranked games over Live, the others the games against bots */
enum { BOARD_GROUPS = 5, BOARDS_PER_GROUP = 3, BOARDS = BOARD_GROUPS * BOARDS_PER_GROUP };
enum { RANKED_ROUNDS_MIN = 200 };                    /* rounds played before a player gets a place on the first board of a group */
enum { BOARD_PAGE = 8, BOARD_LOAD = 50 };            /* lines on the screen, lines asked for at once */
enum { TIMEOUT_STATS = 10000 };                      /* milliseconds */
enum { STAT_KILLS, STAT_TEAM_KILLS, STAT_SUICIDES, STAT_DEATHS, STAT_SHOTS, STAT_HITS, STAT_ROUNDS, STAT_ROUNDS_WON, STAT_BONUS };   /* LiveRecord.stat[] */
enum { ROUND_NONE, ROUND_STARTED, ROUND_ENDED };     /* LiveRecord.stat11: what was reported last; stat12 counts games that were left before the end */
enum { RECORD_COMPLETE = 1983 };                     /* LiveRecord.rank as XLiveStats_WriteStart sets it */
enum { BOARD_READ_NONE, BOARD_READING, BOARD_READ }; /* Leaderboard.m_recordState */
enum { WRITE_NONE, WRITE_WAITS_FOR_RESET, WRITE_STARTED };               /* Leaderboard.m_pendingWrites */
enum { BOARDSCREEN_OPTIONS = 1, BOARDSCREEN_LIST, BOARDSCREEN_DETAILS }; /* Leaderboard.m_screen */
/* Leaderboard.m_step */
enum { BOARD_LOADING_FRIENDS, BOARD_FRIENDS, BOARD_ERROR = 5, BOARD_LOADING_WORLD = 10, BOARD_WORLD };
enum { WINSTATUS_ONGOING = 9999, WINSTATUS_ROUND_END = 100, WINSTATUS_CTS = 1, WINSTATUS_TERRORISTS };    /* below ROUND_END: a team has won the round */
typedef struct { LiveRecord record; int m_x6C; } RoundRecord;
typedef struct {
    XLiveStats stats;
    int m_screen;                         /* 7D70 */
    int m_step;
    unsigned m_rowCount;                  /* 7D78 */
    UIRow *m_rows[STATS_USERS_MAX];
    RoundRecord m_records[BOARDS];        /* 7F10: of the player, one for each board */
    int m_recordState;                    /* 85A0 */
    int m_pendingWrites[BOARDS];          /* 85A4 */
    byte m_bRanked;                       /* 85E0: the round counts for the ranked games */
    byte m_bRoundStarted;                 /* 85E1: reported as soon as the records are read */
    byte m_bDetailsShown;                 /* 85E2 */
    byte m_bRoundReported;                /* 85E3 */
    int m_findMe;                         /* 85E4: go to the page with the player */
    byte m_bWasOnlineRanked;              /* 85E8 */
    byte m_bFriendsSorted;                /* 85E9 */
    byte m_bEmpty;                        /* 85EA */
    int m_firstLoaded;                    /* 85EC: the place of the first line that is loaded; -1: load again */
    int m_firstShown;                     /* 85F0 */
    int m_winStatus;                      /* 85F4: how the last round ended */
    XUID_ m_shownPlayer;                  /* 85F8: whose details are shown */
    void *m_friends;                      /* 8604 */
    Stopwatch m_readTimer;                /* 8608 */
} Leaderboard;
#define BOARD_AT(field, offset) _Static_assert(__builtin_offsetof(Leaderboard, field) == offset, #field)
BOARD_AT(m_screen, 0x7D70); BOARD_AT(m_records, 0x7F10); BOARD_AT(m_recordState, 0x85A0); BOARD_AT(m_bRanked, 0x85E0); BOARD_AT(m_firstLoaded, 0x85EC); BOARD_AT(m_friends, 0x8604); BOARD_AT(m_readTimer, 0x8608);
#define g_Leaderboard (*(Leaderboard *)g_XObj5590A8)
GLOBAL(byte, g_bRoundEnded);                 /* 5524A0 */
GLOBAL(byte, g_bRoundWon);                   /* 5524A1 */
GLOBAL(byte, g_bStatsStartWaits);            /* 5524A2: Xbox_StatsStart came while a round was ending */
GLOBAL(int, g_FriendRecordCount);            /* 37B018: -1: not known */
GLOBAL(int, g_MyFriendRecord);               /* 37B01C: this player in the list of friends */
GLOBAL(int, g_DetailsRow);                   /* 5270C0: the line of the list whose details are shown */
GLOBAL(int, g_FriendRecords[STATS_USERS_MAX]);   /* 5270C8 */
void Leaderboard_Init(Leaderboard *self);
void Leaderboard_ClearRows(UITable *table, Leaderboard *self);
int Leaderboard_FindRank(Leaderboard *self, int rank);
int Leaderboard_FindMe(Leaderboard *self);
void Leaderboard_ReadStart(Leaderboard *self, byte bRanked);
void Leaderboard_ReportRound(Leaderboard *self, byte bRanked, int event, byte bWon, int bonus, byte *pbLeft);
void Leaderboard_Request(int pageUp, int pageDown, int reload, int findMe);
void Xbox_StatsStart(void);
#endif
