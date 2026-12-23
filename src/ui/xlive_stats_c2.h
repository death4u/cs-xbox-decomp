#ifndef XLIVE_STATS_C2_H
#define XLIVE_STATS_C2_H
/* xlive_stats_c2.h - XLiveStats: the statistics ("leaderboards") on the servers of Xbox Live */
#include "net_session_c2.h"
enum { STATS_USERS_MAX = 101, STATS_PER_USER = 16, STATS_BOARDS = 3 };
typedef struct __attribute__((aligned(8))) { unsigned short id; int type; union { int value; long long value64; }; } LiveStat;     /* XONLINE_STAT */
enum { STAT_ID_FIRST = 1, STAT_ID_LAST = 12, STAT_ID_RANK = 0, STAT_ID_COUNT = 0xFFFC, STAT_ID_RATING = 0xFFFE, STAT_ID_END = 0xFFFF };
enum { STAT_TYPE_INT = 1, STAT_TYPE_INT64 = 2 };
typedef struct { XUID_ user; int board, statCount; LiveStat *stats; } LiveStatSpec;                    /* XONLINE_STAT_SPEC */
typedef struct { XUID_ user; char name[16]; } LiveStatUser;                                            /* XONLINE_STAT_USER */
_Static_assert(sizeof(LiveStat) == 16 && sizeof(LiveStatSpec) == 24 && sizeof(LiveStatUser) == 28, "XONLINE_STAT");
enum { STATS_NONE, STATS_RUNNING, STATS_DONE, STATS_FAILED };
typedef struct XLiveStats_s XLiveStats;
typedef struct {
    void (THISCALL *Error)(XLiveStats *, int result, const wchar16 *text);           /* empty in the game */
    void (THISCALL *Log)(XLiveStats *, int ok, int x, int y);
} XLiveStatsVtbl;
/* one line of a leaderboard */
typedef struct {
    int rank;                             /* 1983: ranked, the rank follows elsewhere */
    XUID_ user;
    char name[16];                        /* 10 */
    int board;                            /* 20 */
    int stat[9];                          /* 24: STAT_ID_FIRST ... */
    long long stat10;                     /* 48 */
    int stat11, stat12, count, m_x5C;     /* 50 */
    long long rating;                     /* 60 */
    int m_x68;
} LiveRecord;
_Static_assert(__builtin_offsetof(LiveRecord, stat10) == 0x48 && __builtin_offsetof(LiveRecord, rating) == 0x60, "LiveRecord");
struct XLiveStats_s {
    const XLiveStatsVtbl *vtbl;
    int m_x4;
    unsigned m_readCount;                 /* 0008 */
    LiveStatSpec m_readSpecs[STATS_USERS_MAX];
    LiveStat m_stats[STATS_USERS_MAX][STATS_PER_USER];     /* 0988: of reading and of enumerating */
    int m_readState;                      /* 6E88 */
    void *m_readTask;
    LiveStatSpec m_writeSpecs[STATS_BOARDS];
    LiveStat m_writeStats[STATS_BOARDS][STATS_PER_USER];   /* 6ED8 */
    int m_writeState[STATS_BOARDS];       /* 71D8 */
    void *m_writeTask[STATS_BOARDS];
    LiveStatUser m_enumUsers[STATS_USERS_MAX];             /* 71F0 */
    int m_enumState;                      /* 7CFC */
    void *m_enumTask;
    int m_enumPageSize, m_enumBoard;      /* 7D04 */
    unsigned m_enumTotal, m_enumReturned; /* 7D0C */
    int m_enumNotFound;                   /* 7D14 */
    LiveStat m_countStat;                 /* 7D18 */
    LiveStatUser m_countUser;             /* 7D28 */
    int m_countState;                     /* 7D44 */
    void *m_countTask;
    unsigned m_countTotal, m_countReturned;
    int m_resetState[STATS_BOARDS];       /* 7D54 */
    void *m_resetTask[STATS_BOARDS];
    char m_x7D6C[4];
};
#define STATS_AT(field, offset) _Static_assert(__builtin_offsetof(XLiveStats, field) == offset, #field)
STATS_AT(m_stats, 0x988); STATS_AT(m_readState, 0x6E88); STATS_AT(m_writeStats, 0x6ED8); STATS_AT(m_writeTask, 0x71E4); STATS_AT(m_enumState, 0x7CFC); STATS_AT(m_countStat, 0x7D18); STATS_AT(m_resetTask, 0x7D60);
GLOBAL(const XLiveStatsVtbl, XLiveStats_vtbl);   /* 341FDC */
GLOBAL(int, g_SortedStat);                       /* 5526AC: which statistic a list is sorted by */
int XOnlineStatRead(int specCount, const LiveStatSpec *specs, void *event, void **task);
int XOnlineStatReadGetResult(void *task, int specCount, LiveStatSpec *specs, unsigned *size, void **extra);
int XOnlineStatWrite(int specCount, const LiveStatSpec *specs, void *event, void **task);
int XOnlineStatLeaderEnumerate(const XUID_ *pivot, int rank, int pageSize, int board, int statCount, const unsigned short *ids, void *event, void **task);
int XOnlineStatLeaderEnumerateGetResults(void *task, int userCount, LiveStatUser *users, int statCount, LiveStat *stats, unsigned *total, unsigned *returned, unsigned *size, void **extra);
int XOnlineStatReset(XUID_ user, int board, void *event, void **task);
void XLiveStats_Init(XLiveStats *self);
void XLiveStats_CloseTasks(XLiveStats *self);
int XLiveStats_Process(XLiveStats *self);
int XLiveStats_ReadStart(int count, XLiveStats *self, const XUID_ *users, const int *boards);
int XLiveStats_GetRecord(XLiveStats *self, unsigned index, LiveRecord *record);
int XLiveStats_WriteStart(const LiveRecord *record, int slot, XLiveStats *self, int withRating);
int XLiveStats_LeaderBoardEnumerate(XLiveStats *self, int pageSize, int board, int rank, const XUID_ *pivot);
int XLiveStats_GetEnumeratedRecord(XLiveStats *self, unsigned index, LiveRecord *record);
int XLiveStats_LeaderCountEnumerate(XLiveStats *self, int board);
int XLiveStats_LeaderReset(const XUID_ *user, XLiveStats *self, int slot, int board);
int LiveStatSpec_CompareSorted(const void *a, const void *b);
const LiveUserInfo *XOnlineGetLogonUsers(void);
#endif
