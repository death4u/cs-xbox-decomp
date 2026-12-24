#ifndef XLIVE_MATCH_C2_H
#define XLIVE_MATCH_C2_H
/* xlive_match_c2.h - XLiveMatch: matchmaking over Xbox Live: the session that this console hosts, and the searches for others */
#include "net_session_c2.h"
#define LIVE_TASK_BAD 0x80004005
/* XNet's measurement of a connection */
typedef struct { byte flags, reserved; unsigned short probesSent, probesReceived, dataSize; void *data; unsigned short rttMin, rttMedian; unsigned upBps, downBps; } XNetQosInfo;
typedef struct { int count, pending; XNetQosInfo info[1]; } XNetQos;
enum { XNET_QOS_COMPLETE = 1, XNET_QOS_CONTACTED = 2, XNET_QOS_DISABLED = 4, XNET_QOS_HAS_DATA = 8 };
enum { XNET_QOS_LISTEN_ENABLE = 1, XNET_QOS_LISTEN_SET_DATA = 4, XNET_QOS_LISTEN_SET_BITSPERSEC = 8, XNET_QOS_LISTEN_RELEASE = 16 };
_Static_assert(sizeof(XNetQosInfo) == 0x18, "XNQOSINFO");
int XNetQosListen(const XNetId *session, const void *data, unsigned size, int bitsPerSecond, int flags);
int XNetQosRelease(XNetQos *qos);
int XNetQosServiceLookup(int flags, void *event, XNetQos **qos);
int XOnlineMatchSessionCreate(int publicFilled, int publicOpen, int privateFilled, int privateOpen, int attributeCount, MatchAttribute *attributes, void *event, void **task);
int XOnlineMatchSessionFindFromID(XNetId session, void *event, void **task);
int XOnlineMatchSearchGetResults(void *task, void ***results, unsigned *count);
const LiveUserInfo *XOnlineGetLogonUsers(void);
enum { MATCH_ATTRIBUTES = 25, SEARCH_RESULTS_MAX = 25, HOST_STATS_SIZE = 32 };

/* what the host lets others read with their measurement: the state of the game (g_HostStats) */
typedef struct { XNetId version; int secondsLeft, roundsLeft; XUID_ host; int m_x1C; } HostStats;
_Static_assert(sizeof(HostStats) == HOST_STATS_SIZE, "HostStats");
typedef struct {                          /* a session on the server of Live */
    int publicFilled, publicOpen, privateFilled, privateOpen;   /* 00 */
    XNetKey key;                          /* 10 */
    XNetId id;                            /* 20 */
    MatchAttribute attributes[MATCH_ATTRIBUTES];   /* 28; the first word: the number of the attribute */
    wchar16 hostName[16];                 /* 1B8 */
    void *oldIds, *m_x1DC;
    int listening;                        /* 1E0 */
    unsigned short qosDataSize;           /* 1E4 */
    const void *qosData;
    void *task;                           /* 1EC */
    int state, m_x1F4, m_x1F8;            /* 1F0 */
} MatchSession;
typedef struct {                          /* the answer of a search */
    int64_a4 friendlyFire, dedicated, trackStats;       /* 00 */
    int64_a4 maxPlayers, players;        /* 18 */
    int64_a4 gameType, timeLimit, maxRounds, winLimit, roundTime, freezeTime, startMoney;   /* 28 */
    int64_a4 timeLeft, roundsLeft, secondsLeft;         /* 60 */
    int64_a4 buyTime, playerVoting;      /* 78 */
    wchar16 hostName[16];                 /* 88 */
    int64_a4 map, bombMap;               /* A8 */
    int64_a4 botQuota, botDifficulty, m_xC8, difficulty;
    XNetId id;                            /* D8 */
    XNetKey key;
    XNetAddr address;                     /* F0 */
    int publicFilled, m_x118[3];          /* 114 */
    XNetQosInfo *qos;                     /* 124 */
} SearchResult;
typedef struct { int size; XNetId id; XNetAddr address; XNetKey key; int m_x40[5]; } FoundSession;   /* XONLINE_MATCH_SEARCHRESULT */
typedef struct { XNetId id; XNetKey key; XNetAddr address; int m_x3C[4]; } RebootResult;
typedef struct { RebootResult result; unsigned count; int state, status; void *task; } RebootQuery;            /* by the number of a session */
typedef struct {
    SearchResult results[SEARCH_RESULTS_MAX];
    unsigned count;                       /* 1CE8 */
    char m_x1CEC[0x1E18 - 0x1CEC];
    XNetQos *qos;                         /* 1E18 */
    int state, status;                    /* 1E1C */
    void *task;                           /* 1E24 */
} StandardQuery;
enum { QUERY_IDLE, QUERY_RUNNING, QUERY_DONE, QUERY_PROBING, QUERY_READY };             /* of the queries themselves */
enum { SEARCH_NONE, SEARCH_RUNNING, SEARCH_PROBING, SEARCH_FINISHED };                  /* of XLiveMatch */
enum { HOSTING_NONE, HOSTING_CREATING, HOSTING_ACTIVE, HOSTING_ENDING = 6 };
/* a search: the seven settings of the OptiMatch menu */
#define LIVE_ANY 0x7FFFFFFFFFFFFFFFLL                /* X_MATCH_NULL_INTEGER: the setting does not matter */
#define LIVE_FILTERS 7
typedef struct XLiveMatch_s XLiveMatch;
typedef struct {
    void (THISCALL *Error)(XLiveMatch *, int result, const wchar16 *text);              /* empty in the game */
    void (THISCALL *Log)(XLiveMatch *, int ok, int x, int y);
    void (THISCALL *OnSessionCreated)(XLiveMatch *);
} XLiveMatchVtbl;
struct XLiveMatch_s {
    const XLiveMatchVtbl *vtbl;
    int m_x4, m_created, m_xC;
    MatchSession m_session;               /* 0010 */
    int m_x20C;
    int m_hosting;                        /* 0210 */
    char m_x214[0x288 - 0x214];
    unsigned short m_qosDataSize;         /* 0288 */
    const void *m_qosData;
    int m_rebootState, m_searchState;     /* 0290 */
    RebootQuery m_rebootQuery;            /* 0298 */
    StandardQuery m_query;                /* 02F4 */
    void *m_friendTask;                   /* 211C */
    int m_friendState;                    /* 2120: SEARCH_... */
    FoundSession m_friendSession;         /* 2124 */
};
_Static_assert(sizeof(MatchSession) == 0x1FC && sizeof(RebootQuery) == 0x5C && sizeof(StandardQuery) == 0x1E28 && sizeof(SearchResult) == 0x128, "queries");
_Static_assert(__builtin_offsetof(XLiveMatch, m_query) == 0x2F4 && __builtin_offsetof(XLiveMatch, m_friendTask) == 0x211C && sizeof(XLiveMatch) == 0x2178, "XLiveMatch");
GLOBAL(const XLiveMatchVtbl, XLiveMatch_vtbl);       /* 341A90 */
GLOBAL(XLiveMatch, g_LiveMatch);                     /* 556E18 */
GLOBAL(int, g_5524A8);                               /* 5524A8 */
GLOBAL(XNetQos *, g_pSessionQos);                    /* 552584 */
GLOBAL(byte, g_BandwidthState);                      /* 552694: 0 not measured, 1 running, 2 done */
GLOBAL(XNetQos *, g_pBandwidthQos);                  /* 552698 */
typedef struct { int ok; unsigned short rttMin, rttMedian; unsigned upBps, downBps; } Bandwidth;
GLOBAL(Bandwidth, g_Bandwidth);                      /* 55269C */
GLOBAL(int, g_bQosListening);                        /* 552688 */
GLOBAL(XNetId, g_QosListenId);                       /* 55268C */
/* the class */
XLiveMatch *XLiveMatch_Construct(XLiveMatch *self);
void XLiveMatch_Destruct(XLiveMatch *self);
int XLiveMatch_Process(int *created, XLiveMatch *self);
void XLiveMatch_SetUsersPresence(XLiveMatch *self, int state);
void XLiveMatch_FindSession(XLiveMatch *self, XNetId session);
int XLiveMatch_QueryRebootSession(XLiveMatch *self, XNetId session);
RebootResult *XLiveMatch_QueryRebootGetResult(XLiveMatch *self);
int XLiveMatch_QueryStandard(XLiveMatch *self, long long f0, long long f1, long long f2, long long f3, long long f4, long long f5, long long f6);
enum { PROBE_RUNNING, PROBE_NO_SESSION, PROBE_REFUSED, PROBE_CONTACTED, PROBE_DONE };
int XLiveMatch_GetProbe(unsigned *upBps, unsigned *downBps, unsigned short *dataSize, HostStats **data, const XLiveMatch *self, unsigned index);
int XLiveMatch_SessionCreate(XLiveMatch *self, const void *qosData, int qosDataSize);
void Qos_Listen(int enable, XNetId session, int bitsPerSecond);
int Bandwidth_Start(void);
/* the queries and the session (0E0960-0E1640) */
void LiveSession_Construct(MatchSession *self);
int LiveSession_Update(MatchSession *self);
int LiveSession_Process(MatchSession *self);
void LiveSession_Reset(MatchSession *self);
void LiveSession_SetQosData(MatchSession *self, int size, const void *data);
void LiveSession_Listen(MatchSession *self, int enable, int bitsPerSecond);
void LiveOldIdList_Remove(const XNetId *id, void **oldIds);
void LiveSearch_Reset(StandardQuery *self);
typedef struct { unsigned low, high; } XLM_Value;   /* LiveValue (live_match_c2.h): 8 bytes by value, 4-aligned: not a long long on ARM */
static inline XLM_Value XLM_V(long long v) { XLM_Value r; r.low = (unsigned)v; r.high = (unsigned)((unsigned long long)v >> 32); return r; }
int LiveSearch_Start(StandardQuery *self, XLM_Value f0, XLM_Value f1, XLM_Value f2, XLM_Value f3, XLM_Value f4, XLM_Value f5, XLM_Value f6, XLM_Value f7);
int LiveSearch_Measure(StandardQuery *self);
int LiveSearch_Process(StandardQuery *self);
int LiveLookup_Process(RebootQuery *self);
int LiveLookup_Start(RebootQuery *self, XNetId session);
#endif
