#ifndef NET_SESSION_C2_H
#define NET_SESSION_C2_H
/* net_session_c2.h - GameSession: finds, joins and hosts games between Xbox consoles (System Link and Live), carries voice chat and what
 * the front end has to tell the other consoles.  The game itself uses the engine's own network code on another port. */
#include "xonline_c2.h"
#include "ui_c2.h"
#include "cvar_c2.h"
typedef struct __attribute__((aligned(8))) { float secondsPerTick; int m_x4; long long start, elapsed; int running; } Stopwatch;   /* CStopwatch */
void CStopwatch_Construct(Stopwatch *self);
void CStopwatch_Start(Stopwatch *self);
void CStopwatch_Stop(Stopwatch *self);
xreal CStopwatch_GetSeconds(Stopwatch *self);
int QueryPerformanceCounter(long long *count);
int GetTickCount(void);
void Sleep_xb(int milliseconds);

/* ports of the console-to-console traffic */
enum { PORT_BROADCAST = 1101, PORT_DIRECT, PORT_STREAM, PORT_JOIN_STREAM };
/* a game that was found */
typedef struct {
    XNetId nonce;                         /* 00: the console */
    XNetId sessionId;                     /* 08 */
    XNetKey sessionKey;                   /* 10 */
    XNetAddr address;                     /* 20 */
    wchar16 mapTitle[12];                 /* 44 */
    char hostName[16];                    /* 5C */
    byte players, maxPlayers;             /* 6C */
    byte settings;                        /* 6E: bit 0, 1: g_LaunchSetting0, 1 */
    byte dedicated, playerVoting, bots;   /* 6F */
    byte roundsLeft;                      /* 72: 255: no limit */
    int secondsLeft;                      /* 74: of the round */
    byte optionPreset, friendlyFire;      /* 78 */
} HostInfo;
_Static_assert(sizeof(HostInfo) == 0x7C && __builtin_offsetof(HostInfo, secondsLeft) == 0x74, "HostInfo");

/* the messages; "size" is what the security library encrypts */
enum {
    MSG_FIND_GAME, MSG_FOUND_GAME, MSG_JOIN, MSG_JOIN_APPROVED, MSG_JOIN_DENIED, MSG_PLAYER_JOINED, MSG_VOICE_STATE, MSG_VOICE, MSG_PLAYER_STATE,
    MSG_PLAYER_LEFT, MSG_RESERVE_ANSWER, MSG_CHANGE_MAP, MSG_HOST_QUIT, MSG_LEAVING, MSG_MAP_VOTE, MSG_PLAYER_NAME, MSG_INTERMISSION, MSG_ROUND_START
};
enum { NET_PLAYERS = 16, NET_MAPS = 21, NET_VOICE_PACKET = 10, NET_VOICE_PACKETS = 5 };
/* what MSG_VOICE_STATE reports (the upper half of flags) */
enum { VOICE_HEADSET_IN, VOICE_HEADSET_OUT, VOICE_MUTED, VOICE_UNMUTED, VOICE_ROUND_ENDED, VOICE_DEAD_TEAM_ONLY, VOICE_USER_ID, VOICE_ONLINE, VOICE_OFFLINE };
enum { VERSION_SECURE = 0x54, VERSION_INSECURE = 0x43C };       /* consoles only see others with the same number */
enum { SLOT_PUBLIC = 1, SLOT_PRIVATE = 2, SLOT_FRIEND = 3 };
enum { DENIED_FULL, DENIED_NO_RESERVATION };
enum { TEAM_ALL_CHAT = 4 };                                    /* a dedicated host listens to everybody */
#pragma pack(push, 1)
/* the first 0x4C bytes of CNetPlayer */
typedef struct {
    char name[16];
    XNetAddr address;                     /* 10 */
    XUID_ xuid;                           /* 34 */
    int id;                               /* 40: number in this session */
    int userId;                           /* 44: number in the game */
    byte pad : 2, team : 3, dead : 3;     /* 48: pad: the controller */
    byte online : 4, talker : 4;          /* 49 */
    byte m_x4A[2];
} NetPlayerInfo;
typedef struct { XNetId nonce; int version; } MsgFindGame;
typedef struct {
    XNetId to, nonce;
    XNetId sessionId;                     /* 10 */
    XNetKey sessionKey;
    XNetAddr address;                     /* 28 */
    wchar16 mapTitle[12];
    char hostName[16];                    /* 64 */
    byte players, maxPlayers, settings, dedicated, playerVoting, bots, roundsLeft;   /* 74 */
    int secondsLeft;
    byte optionPreset, friendlyFire;      /* 7F */
} MsgFoundGame;
typedef struct {
    char name[16];
    XUID_ xuid;
    byte pad, slotType;                   /* 1C */
    byte reserveOnly, hasReservation;     /* 1E */
    byte online;                          /* 20 */
    XNetId nonce;
} MsgJoin;
typedef struct {
    NetPlayerInfo host;
    NetPlayerInfo player[NET_PLAYERS];    /* 4C */
    byte playerCount, maxPlayers;         /* 50C */
    byte teamPreference;                  /* 50E */
    wchar16 mapTitle[12];
    char hostName[16];                    /* 527 */
    byte playerVoting, dedicated, ranked; /* 537 */
    byte openSlots;                       /* 53A */
    byte intermission;
    byte mapVotes[NET_MAPS];              /* 53C */
} MsgJoinApproved;
typedef struct { byte reason; } MsgJoinDenied;
typedef struct { NetPlayerInfo player; byte m_x4C, openSlots; } MsgPlayerJoined;
typedef struct { int id, userId; byte flags; } MsgPlayerState;      /* MSG_VOICE_STATE: value, kind << 4; MSG_PLAYER_STATE: team, dead << 4 */
typedef struct { byte count; byte packet[NET_VOICE_PACKETS][NET_VOICE_PACKET]; } MsgVoice;
typedef struct { int id, kicked; byte m_x8, openSlots; } MsgPlayerLeft;
typedef struct { byte accepted, settings[2]; } MsgReserveAnswer;
typedef struct { byte map, isNewMap; } MsgChangeMap;            /* not new: the host starts the same map again */
typedef struct { byte vote, oldVote; } MsgMapVote;
typedef struct {
    unsigned short size;
    byte type;
    union {
        MsgFindGame find; MsgFoundGame found; MsgJoin join; MsgJoinApproved approved; MsgJoinDenied denied; MsgPlayerJoined joined; MsgPlayerState state;
        MsgVoice voice; MsgPlayerLeft left; MsgReserveAnswer answer; MsgChangeMap change; MsgMapVote vote; byte leaving; char name[16]; byte raw[0x551];
    };
} NetMessage;
#pragma pack(pop)
_Static_assert(sizeof(NetPlayerInfo) == 0x4C && sizeof(MsgFoundGame) == 0x81 && sizeof(MsgJoin) == 0x29 && sizeof(MsgJoinApproved) == 0x551 && sizeof(NetMessage) == 0x554, "messages");
typedef struct { NetMessage message; int received; } NetReceiver;

/* a player of the session (CNetPlayer of the class list) */
typedef struct {
    NetPlayerInfo info;
    unsigned address;                     /* 4C */
    int m_x50;
    CBasePlayer *player;                  /* 54: only on the host */
    byte headset, muted, mutedMe, audible;/* 58 */
    byte privateSlot;
} NetPlayer;
/* a console that has a stream to the host */
typedef struct { int socket; SockAddr address; int joined, m_x18; NetReceiver receiver; XNetId nonce; } GameConnection;
/* a place that is kept for somebody who was asked to join */
typedef struct { XNetId nonce; unsigned time; byte privateSlot; } Reservation;
_Static_assert(sizeof(NetPlayer) == 0x60 && sizeof(GameConnection) == 0x57C && sizeof(Reservation) == 0x10, "session structures");
typedef struct { int allocator; HostInfo *begin, *end, *capacity; } HostVector;
typedef struct { int allocator; NetPlayer *begin, *end, *capacity; } NetPlayerVector;
typedef struct { int allocator; GameConnection *begin, *end, *capacity; } ConnectionVector;
typedef struct { int allocator; Reservation *begin, *end, *capacity; } ReservationVector;

enum {
    SESSION_IDLE, SESSION_ACTIVE, SESSION_BROWSING, SESSION_SECURING, SESSION_CONNECTING, SESSION_JOINING, SESSION_ASKING,   /* ask: may I come?  before leaving the present game */
    SESSION_SECURING_ASK, SESSION_CONNECTING_ASK, SESSION_LOST, SESSION_FULL, SESSION_LIVE_LOST
};
typedef struct GameSession_s GameSession;
typedef struct {                          /* the first four: IXHVEngineCallbacks */
    int (THISCALL *Slot0[4])(void);
    int (THISCALL *Init)(GameSession *);
    int (THISCALL *Frame)(GameSession *);
} GameSessionVtbl;
struct GameSession_s {
    const GameSessionVtbl *vtbl;
    void *m_hErrorLog;
    int m_x8;
    int m_state;                          /* 000C */
    int m_x10;
    int m_joinState;                      /* 0014: the same for a second session, joined out of a game */
    HostVector m_foundHosts;              /* 0018: answers since the last question */
    HostVector m_hosts;                   /* 0028: the list on the screen */
    NetPlayerVector m_players;            /* 0038 */
    Stopwatch m_browseTimer;              /* 0048 */
    Stopwatch m_connectTimer;             /* 0068 */
    Stopwatch m_addressTimer;             /* 0088 */
    Stopwatch m_voiceTimer;               /* 00A8 */
    int m_cableConnected, m_cableNeeded;  /* 00C8 */
    int m_netStarted;                     /* 00D0 */
    int m_isHost, m_keyRegistered;        /* 00D4 */
    int m_haveAddress;                    /* 00DC */
    XNetId m_joinSessionId, m_sessionId;  /* 00E0 */
    XNetKey m_sessionKey;                 /* 00F0 */
    XNetAddr m_address;                   /* 0100 */
    unsigned m_hostAddress, m_joinHostAddress;   /* 0124 */
    char m_hostAddressText[16];           /* 012C */
    byte m_dedicated, m_playerVoting, m_ranked;  /* 013C */
    byte m_joiningFromGame;               /* 013F */
    int m_broadcastSocket, m_directSocket, m_streamSocket, m_joinSocket;   /* 0140 */
    NetReceiver m_receiver;               /* 0150 */
    ConnectionVector m_connections;       /* 06A8 */
    ReservationVector m_reservations;     /* 06B8 */
    wchar16 m_mapTitle[12];               /* 06C8 */
    char m_hostName[16];                  /* 06E0 */
    XNetId m_nonce, m_hostNonce;          /* 06F0: this console, the console to join */
    int m_voiceMasked, m_x704;            /* 0700 */
    NetMessage m_voiceMessage;            /* 0708 */
    XHVEngine *m_voiceEngine;             /* 0C5C */
    int m_talkerRegistered;               /* 0C60 */
    byte m_voiceChatMode;                 /* 0C64 */
    int m_initialized;                    /* 0C68 */
    int m_secure;                         /* 0C6C */
    byte m_connectToHost, m_hasReservation, m_acceptOnly;   /* 0C70: acceptOnly: joining a friend, the answer is shown first */
    int m_x0C74;
    int m_team;                           /* 0C78: of the player on this console */
    CBasePlayer *m_localPlayer;           /* 0C7C */
    unsigned m_intermissionTime;          /* 0C80 */
    int m_x0C84, m_playerId;              /* 0C84 */
    int m_dead;                           /* 0C8C */
    int m_voiceOnSpeakers, m_voiceMask, m_voiceVolume, m_x0C9C;   /* 0C90 */
    byte m_live, m_deadTeamOnly;             /* 0CA0 */
    int m_voiceOutput;                    /* 0CA4: VOICE_OUTPUT_... */
    void *m_muteListTask, *m_muteListGetTask;   /* 0CA8 */
    unsigned m_receivedMuteCount;         /* 0CB0 */
    LiveMute m_receivedMutes[LIVE_MUTES_MAX];
    unsigned m_muteCount;                 /* 1C54 */
    LiveMute m_mutes[LIVE_MUTES_MAX];
    XUID_ m_xuid;                         /* 2BF8 */
    byte m_publicOpen, m_publicFilled, m_privateOpen, m_privateFilled;   /* 2C04 */
    byte m_headset, m_online, m_waitForAddress;   /* 2C08 */
};
#define SESSION_AT(field, offset) _Static_assert(__builtin_offsetof(GameSession, field) == offset, #field)
SESSION_AT(m_browseTimer, 0x48); SESSION_AT(m_cableConnected, 0xC8); SESSION_AT(m_sessionId, 0xE8); SESSION_AT(m_joiningFromGame, 0x13F); SESSION_AT(m_receiver, 0x150);
SESSION_AT(m_reservations, 0x6B8); SESSION_AT(m_nonce, 0x6F0); SESSION_AT(m_voiceEngine, 0xC5C); SESSION_AT(m_team, 0xC78); SESSION_AT(m_live, 0xCA0);
SESSION_AT(m_muteCount, 0x1C54); SESSION_AT(m_xuid, 0x2BF8); SESSION_AT(m_waitForAddress, 0x2C0A);
GLOBAL(GameSession, g_GameSession);              /* 554208 */
GLOBAL(const GameSessionVtbl, GameSession_vtbl); /* 340654 */
GLOBAL(HostInfo, g_JoinHost);                    /* 526FD8 */

/* what the launcher and the game hand to each other over a restart (0xC00 bytes at 5259E0, then the name of the map) */
enum { LAUNCH_MODE_TRAINING = 2, LAUNCH_MODE_SINGLE_PLAYER, LAUNCH_MODE_SYSTEM_LINK_CLIENT, LAUNCH_MODE_LIVE };
#pragma pack(push, 1)
typedef struct {
    int mode, previousMode, pad;
    byte logonState[0x1F4];               /* 00C */
    int signedOn;                         /* 200 */
    int hasHost;                          /* 204 */
    byte slotType;                        /* 208 */
    char m_x209[0x2E9 - 0x209];
    XNetId nonce;                         /* 2E9 */
    XNetId sessionId;                     /* 2F1 */
    XNetKey sessionKey;
    XNetAddr address;                     /* 309 */
    XNetId hostNonce;                     /* 32D */
    XNetId oldSessionId;                  /* 335 */
    byte hasReservation;                  /* 33D */
    byte setting0, setting1;
    char m_x340[0xC00 - 0x340];
} LaunchData;
#pragma pack(pop)
_Static_assert(sizeof(LaunchData) == 0xC00 && __builtin_offsetof(LaunchData, oldSessionId) == 0x335, "LaunchData");
#define g_LaunchInfo (*(LaunchData *)&g_iGameMode)
GLOBAL(int, g_iGameMode);                        /* 5259E0 */
GLOBAL(char, g_szLaunchMap[]);                     /* 5265E0 */
GLOBAL(int, g_fOnlineGame);                      /* 552084 */
GLOBAL(int, g_fLinkGame);                        /* 552080 */
static inline int Launch_HasData(void) { return !g_fOnlineGame && !g_fLinkGame; }
GLOBAL(int, g_LaunchSetting0);                   /* 5523B8 */
GLOBAL(int, g_LaunchSetting1);                   /* 5523BC */
GLOBAL(const char *, g_pszLaunchCmd);            /* 552068 */
GLOBAL(int, g_bLauncherUI);                      /* 551854 */
GLOBAL(byte, g_bXboxUILauncher);                 /* 55230D */
GLOBAL(byte, g_bEngineLoaded552488);             /* 552488 */
GLOBAL(int, g_bUIPausesGame);                    /* 551CBC */
GLOBAL(int, loadscreen_off);                     /* 5520B4 */
GLOBAL(byte, g_bInputBlocked);                   /* 5619E4 */
GLOBAL(byte, g_bIntermission);                   /* 5523F9: told by the host */
GLOBAL(int, cl_intermission);                    /* 74A27C */
GLOBAL(int, cl_playernum);                       /* 771224 */
GLOBAL(int, g_iActiveGamepad);                   /* 3852F8 */
GLOBAL(int, g_SlotType);                         /* 55249C: SLOT_... that this console asks for */
GLOBAL(int, g_HostTeamPreference);               /* 55248C */
GLOBAL(byte, g_bReserveAnswered);                /* 552490 */
GLOBAL(byte, g_bReserveAsked);                   /* 552491 */
GLOBAL(byte, g_bJoinApproved);                   /* 552492 */
GLOBAL(byte, g_ReserveResult);                   /* 559030: 1 accepted, 2 refused */
GLOBAL(int, g_LiveMatchState);                   /* 558F90 */
GLOBAL(int, g_LiveMatchSubState);                /* 558F94 */
GLOBAL(byte, g_MapVotes[NET_MAPS]);              /* 526FC0 */
GLOBAL(int, g_nextPlayerId);                     /* 37AF78 */
GLOBAL(byte, g_bBrowseStatusShown);              /* 37AF7C: "Please wait" is still in the list */
GLOBAL(byte, g_bBrowseListEmpty);                /* 37AF7D */
/* the profile of the player, 552F78 */
GLOBAL(byte, g_ProfileState[]);                  /* 552F78: the name, wide */
enum { PROFILE_VOICE_MASK = 0x27, PROFILE_VOICE_OUTPUT, PROFILE_ONLINE, PROFILE_VOICE_VOLUME };
enum { VOICE_OUTPUT_HEADSET, VOICE_OUTPUT_SPEAKERS, VOICE_OUTPUT_AUTO };
GLOBAL(cvar_t, mp_dedicated_server);             /* 377720 */
GLOBAL(cvar_t, mp_player_voting);                /* 377734 */
GLOBAL(cvar_t, maxhumanplayers);                 /* 3786E8 */
GLOBAL(cvar_t, teampreference);                  /* 371BA4 */
GLOBAL(cvar_t, cv_bot_quota);                    /* 37BF90 */
GLOBAL(cvar_t, cv_bot_quota_match);              /* 37BFA4 */
GLOBAL(cvar_t, cv_mp_maxrounds);                 /* 37D6DC */
GLOBAL(cvar_t, cv_mp_match_option_preset);       /* 37D768 */
GLOBAL(cvar_t, cv_mp_friendlyfire);              /* 37D498 */

/* the game that this console has registered with Live (XLiveMatch, liveproc_c2.c); each attribute is 64 bits wide */
typedef struct { int m_x0, set; int64_a4 value; } MatchAttribute;
enum {
    MATCH_FRIENDLY_FIRE, MATCH_DEDICATED, MATCH_TRACK_STATS, MATCH_MAX_PLAYERS, MATCH_PLAYERS, MATCH_GAME_TYPE, MATCH_TIME_LIMIT, MATCH_MAX_ROUNDS, MATCH_WIN_LIMIT,
    MATCH_ROUND_TIME, MATCH_FREEZE_TIME, MATCH_START_MONEY, MATCH_TIME_LEFT, MATCH_ROUNDS_LEFT, MATCH_SECONDS_LEFT, MATCH_BUY_TIME, MATCH_PLAYER_VOTING, MATCH_HOST_NAME
};
GLOBAL(MatchAttribute, g_MatchAttributes[]);     /* 556E50 */
GLOBAL(XNetKey, g_MatchKey);                     /* 556E38 */
GLOBAL(XNetId, g_MatchId);                       /* 556E48 */
GLOBAL(int, g_bMatchRegistered);                 /* 559008 */
GLOBAL(int, g_bLiveSignedOn);                    /* 561A98: g_XOnline.signedOn */

/* what a host tells Live about the game; each value is 64 bits wide */
typedef struct {
    long long friendlyFire, dedicated, trackStats, maxPlayers;   /* 00 */
    long long players;                    /* 20: 1: somebody plays on the host */
    long long friendSlots;                /* 28 */
    long long gameType, timeLimit, maxRounds, winLimit, roundTime, freezeTime, startMoney;   /* 30 */
    long long timeLeft, roundsLeft, secondsLeft;   /* 68 */
    long long buyTime, playerVoting;      /* 80 */
    wchar16 hostName[16];                 /* 90 */
    long long map, bombMap;               /* B0 */
    long long botQuota, botDifficulty;    /* C0 */
    long long m_xD0, difficulty;          /* D0 */
} MatchSetup;
_Static_assert(sizeof(MatchSetup) == 0xE0 && __builtin_offsetof(MatchSetup, hostName) == 0x90, "MatchSetup");
/* net_messages_c2.c */
int NetMessage_BaseSize(const NetMessage *self);
int NetMessage_VoiceSize(const NetMessage *self);
static inline void NetMessage_Init(NetMessage *self, int type) { self->type = type; self->size = NetMessage_BaseSize(self); }
static inline int NetMessage_TotalSize(const NetMessage *self) { int voice = NetMessage_VoiceSize(self); return voice + NetMessage_BaseSize(self) + 2; }
NetReceiver *NetReceiver_Construct(NetReceiver *self);
int NetReceiver_Receive(NetReceiver *self, int socket);
int GameSession_Send(const SockAddr *to, const NetMessage *message, GameSession *self, int reliable, int onlyAudible);
void GameSession_SendFindGame(GameSession *self);
void GameSession_SendFoundGame(const XNetId *to, GameSession *self);
void GameSession_SendJoin(GameSession *self, const SockAddr *to);
void GameSession_SendReserve(GameSession *self, const SockAddr *to);
void GameSession_SendJoinApproved(GameSession *self, const SockAddr *to, int playerId, int hostUserId);
void GameSession_SendJoinDenied(GameSession *self, const SockAddr *to, int reason);
void GameSession_SendPlayerJoined(GameSession *self, const NetPlayerInfo *player);
void NetGame_SendRoundStart(GameSession *self);
void NetGame_SendRoundEnd(GameSession *self);
void GameSession_SendDeadTeamOnly(GameSession *self);
void GameSession_PlayerSpawned(GameSession *self, int userId);
void GameSession_SendPlayerLeft(GameSession *self, int id, int kicked);
void NetGame_ChangeMap(GameSession *self, int isNewMap, const char *map);
void GameSession_SendHostQuit(GameSession *self, int endSession);
void GameSession_SendLeaving(GameSession *self);
void NetGame_SendMapVote(GameSession *self, int iVote, int iOldVote);
void GameSession_SendPlayerName(GameSession *self, const char *name);
void GameSession_SendPlayerState(GameSession *self, int userId, int team, int deadflag);
void GameSession_SendVoiceState(GameSession *self, int kind, const NetPlayer *player, int pad, int team);
void GameSession_FlushVoice(GameSession *self);
/* net_receive_c2.c */
int GameSession_ReceiveBroadcast(GameSession *self);
int GameSession_ReceiveDirect(GameSession *self);
int GameSession_ReceiveStreams(GameSession *self);
int GameSession_ReceiveJoinStream(GameSession *self);
void GameSession_HandleBroadcast(GameSession *self, const NetMessage *message);
void GameSession_HandleMessage(const NetMessage *message, const SockAddr *from, GameSession *self);
void GameSession_OnReserveAnswer(GameSession *self, const MsgReserveAnswer *answer);
void GameSession_OnFindGame(GameSession *self, const MsgFindGame *find);
void GameSession_OnFoundGame(GameSession *self, const MsgFoundGame *found);
void GameSession_OnReserve(GameSession *self, const MsgJoin *join, const SockAddr *from);
void GameSession_OnJoin(GameSession *self, const MsgJoin *join, const SockAddr *from);
void GameSession_OnJoinApproved(GameSession *self, const MsgJoinApproved *approved, const SockAddr *from);
void GameSession_OnJoinDenied(GameSession *self);
void GameSession_OnPlayerJoined(GameSession *self, const MsgPlayerJoined *joined);
void GameSession_OnVoiceState(GameSession *self, const MsgPlayerState *state, const SockAddr *from);
void GameSession_OnVoice(GameSession *self, const MsgVoice *voice, const SockAddr *from);
void GameSession_OnPlayerLeft(GameSession *self, const MsgPlayerLeft *left);
void GameSession_OnChangeMap(const MsgChangeMap *change, GameSession *self);
void GameSession_OnHostQuit(void);
void GameSession_OnLeaving(GameSession *self, const byte *id);
void GameSession_OnMapVote(MsgMapVote *vote);
void GameSession_OnPlayerName(const char *name);
void GameSession_OnPlayerState(GameSession *self, const MsgPlayerState *state);
byte GameSession_TakeSlot(GameSession *self, byte *isPrivate, int slotType);
/* game_session_c2.c */
void GameSession_StartMuteList(GameSession *self);
void GameSession_StartVoice(GameSession *self);
void GameSession_Close(GameSession *self);
int GameSession_OpenSockets(GameSession *self);
void GameSession_ConnectTo(GameSession *self, const HostInfo *host, int index);
void GameSession_LogError(GameSession *self, const char *what, int error);
void GameSession_JoinHost(int acceptOnly, GameSession *self, HostInfo host, int fromGame);
void GameSession_CancelConnect(GameSession *self);
void GameSession_CancelJoin(GameSession *self);
void GameSession_FreeHosts(GameSession *self);
void GameSession_FreePlayers(GameSession *self);
void GameSession_PollAddress(GameSession *self);
void GameSession_StartBrowse(GameSession *self);
void GameSession_ConnectSelected(GameSession *self);
const XNetAddr *GameSession_WaitForAddress(void);
void GameSession_RunGame(GameSession *self);
void GameSession_RunBrowse(GameSession *self);
void GameSession_RunConnect(GameSession *self);
/* the names that the other parts of the program use (startup_w13.h) */
void GameSession_F1770(int live, GameSession *self, int secure);
void GameSession_F0640(GameSession *self);
void GameSession_F04C0(GameSession *self);
void GameSession_ReadCvars(GameSession *self);
int GameSession_Frame(GameSession *self);
/* session_voice_c2.c */
enum { VOICEFLAG_SPEAKERS = 1, VOICEFLAG_HEADSET = 0x10, VOICEFLAG_NOT_ALLOWED = 0x100, VOICEFLAG_MUTED = 0x1000, VOICEFLAG_ONLINE = 0x10000 };
void GameSession_FreeSlot(GameSession *self, int isPrivate);
void GameSession_ApplyMuteList(GameSession *self);
void GameSession_SetMuted(GameSession *self, const XUID_ *player, int muted);
void GameSession_SetPlayerMuted(GameSession *self, NetPlayer *player, int muted, int fromList);
void GameSession_RegisterTalker(GameSession *self, NetPlayerInfo *player);
int GameSession_GetVoiceFlags(GameSession *self, const XUID_ *xuid);
NetPlayer *GameSession_FindPlayer(GameSession *self, const XUID_ *xuid);
void GameSession_UpdateVoices(GameSession *self);
int GameSession_SetVoicePriorities(GameSession *self);
void GameSession_SetVoiceOutput(GameSession *self, int speakers);
void GameSession_SetVoiceMask(GameSession *self, int mask);
void GameSession_SetVoiceVolume(GameSession *self, int volume);
int GameSession_RemovePlayer(GameSession *self, int id);
/* session_containers_c2.c */
byte HostVector_IsEmpty(const HostVector *self);
void HostVector_PushBack(HostVector *self, const HostInfo *value);
void NetPlayerVector_PushBack(NetPlayerVector *self, const NetPlayer *value);
int NetPlayerVector_Count(const NetPlayerVector *self);
int ConnectionVector_Count(const ConnectionVector *self);
#define VECTOR_SIZE(v) ((v)->begin ? (int)((v)->end - (v)->begin) : 0)
void ConnectionVector_PushBack(ConnectionVector *self, const GameConnection *value);
GameConnection **ConnectionVector_Erase(ConnectionVector *self, GameConnection **result, GameConnection *where);
Reservation **ReservationVector_Erase(ReservationVector *self, Reservation **result, Reservation *where);
void ReservationVector_PushBack(ReservationVector *self, const Reservation *value);
void ReservationVector_InsertN(ReservationVector *self, Reservation *pos, unsigned count, const Reservation *value);
GameConnection **ConnectionRange_FindAddress(GameConnection **result, GameConnection *first, GameConnection *last, unsigned address);
/* session_screens_c2.c */
void BusyLoop_Tick(void);
void NetCable_UpdateDialog(void);
void NetCable_Check(unsigned time);
void SessionScreen_HostQuitting(void);
void CL_OnDisconnect(void);
void SessionScreen_HostFull(void);
void SessionScreen_NetworkNotFound(void);
void SessionScreen_LiveConnectionLost(void);
void SessionScreen_LiveConnectionLostSurvivable(void);
void SessionScreen_HostKicked(void);
void SessionScreen_HostChangeMap(int changeMap);
void SessionScreen_HighLatency(void);
void ServerBrowser_Reset(void);
void ServerBrowser_ShowStatus(UITable *table, const wchar16 *lastCell);
GLOBAL(float, g_ColorTableText[4]);              /* 385554 */
GLOBAL(float, g_ColorTableBack[4]);              /* 552E88 */
static inline UITable *ServerBrowser_Table(void) { return UI_FindDialog("SuperLauncher_BrowseForLocalServers")->table; }
UIRow *UIRow_Construct(UIRow *self);
UICell *UIRow_AddLabel(UIRow *self, const float *foreground, const WString *text, const float *background);
UICell *UIRow_AddText(UIRow *self, const float *foreground, const WString *text, const float *background);
void UIRowVector_PushBack(UIRowVector *self, const UIRow *row);
void UICellVector_Destroy(UICellVector *self);
void UITable_Clear(UITable *self);
WString *WString_ConstructText(WString *self, const wchar16 *text);
void WString_Destroy(WString *self);
WString *UI_LocalizeString(WString *self, const CString *text);
CString *WString_ToString(CString *self, const WString *text);
CString *StdString_Assign(CString *self, const char *text, int length);
/* elsewhere */
void Live_UpdateSlots(int privateFilled, int publicFilled, int publicOpen, int privateOpen);
void Live_LeaveForNextMap(void);
void Xbox_StatsFlush(int wait);
void RecentPlayers_Add(void *self, const NetPlayerInfo *player);
void LivePlayersList_Update(void *list);
GLOBAL(byte, g_RecentPlayers[]);                 /* 561B88 */
GLOBAL(char, g_LivePlayerName[16]);              /* 561AA8 */
GLOBAL(byte, g_XObj5590A8[]);                    /* 5590A8 */
int UI_IsDialogOpen(const char *name);
void XUI_SystemLinkEndSession(void);
void SCR_UpdateScreen(int x);
void Cbuf_AddText(const char *text);
void Cbuf_Execute(void);
void Controller_Update(void);
void IN_Commands(byte bActive);
void Sys_RelaunchGame(void *launchData);
int lstrcpynW(wchar16 *to, const wchar16 *from, int count);
int lstrcpyW_xb(wchar16 *to, const wchar16 *from);
char *lstrcpyn_xb(char *to, const char *from, int count);
int WideCharToMultiByte(int codePage, int flags, const wchar16 *wide, int length, char *text, int size, const char *unknown, int *used);
int UTIL_GetPlayerUserId(int playerIndex);
static inline int LocalPlayer_UserId(void) { return UTIL_GetPlayerUserId(cl_playernum + 1); }
static inline void Stopwatch_Restart(Stopwatch *watch)
{
    long long now;
    watch->elapsed = 0;
    QueryPerformanceCounter(&now);
    watch->start = now;
    watch->running = 1;
}
static inline void GameSession_UpdateSlots(const GameSession *self) { Live_UpdateSlots(self->m_privateFilled, self->m_publicFilled, self->m_publicOpen, self->m_privateOpen); }
static inline void Stopwatch_Reset(Stopwatch *watch)
{
    CStopwatch_Stop(watch);
    watch->elapsed = 0;
}
/* the sum of players and reserved places */
static inline int GameSession_PlacesTaken(const GameSession *self) { return VECTOR_SIZE(&self->m_players) + VECTOR_SIZE(&self->m_reservations); }
#endif
