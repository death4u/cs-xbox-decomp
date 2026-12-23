/* game_session_c2.c - GameSession: the network session between Xbox consoles: finding, joining and hosting a game (decompiled from
 * default.xbe).  Debug texts that the original formatted and threw away are left out. */
#include "net_session_c2.h"
#define BROWSE_STATUS_TIME 1.0f                       /* seconds */
#define BROWSE_TIME 2.0f
#define CONNECT_TIMEOUT 20.0f
#define VOICE_SEND_TIME 0.1f
#define ADDRESS_POLL_TIME 0.25
enum { RESERVATION_TIME = 30000, INTERMISSION_NOTE_TIME = 500, TALKER_STATUS_FRAMES = 30, SEARCH_TRIES = 8, HOSTS_LISTED = 50, MAP_RANDOM = 20 };
enum { SOCKET_FAILED = 2, WINSOCK_VERSION = 0x202, FROM_SYSTEM_LINK = 6, FROM_LIVE = 5 };
enum { LAUNCHER_ROW_SYSTEM_LINK = 3 };
typedef void *HANDLE_;
#define INVALID_HANDLE ((HANDLE_)-1)
char *strstr(const char *, const char *);
void *CreateFileA(const char *name, int access, int share, void *security, int creation, int flags, void *templateFile);
int WriteFile_xb(void *file, const void *data, int size, int *written, void *overlapped);
int FlushFileBuffers_xb(void *file);
int lstrlenA_xb(const char *text);
int wsprintfA(char *, const char *, ...);
int swprintf_xb(wchar16 *, const wchar16 *, ...);
int MultiByteToWideChar(int codePage, int flags, const char *text, int length, wchar16 *wide, int size);
char *Xbox_GetConfigString(char *buffer, const char *key);
void Cmd_AddCommand(const char *name, void (*function)(void));
void Cmd_SystemLinkRefreshServerList(void);
void Cmd_SystemLinkStopBrowseRequest(void);
void Cmd_SystemLinkSendBrowseRequest(void);
void Cmd_SystemLinkConnect(void);
void Cmd_SystemLinkSetup(void);
void Cmd_HostRestart(void);
void Live_ProcessHost(XOnline *online);              /* 0F4400 */
int MapTitle_IndexFromName(const char *name);        /* 0F7130 */
int unlink_xb(const char *name);
typedef struct w_file FILE;
FILE *fopen(const char *, const char *);
unsigned fwrite(const void *, unsigned, unsigned, FILE *);
int fclose(FILE *);
double atof(const char *);
int atoi(const char *);
void srand(unsigned);
GLOBAL(void *, g_DspEffectImage);                    /* 553F04 */
GLOBAL(byte, g_bSessionInitialized);                 /* 5BD9C4 */
GLOBAL(int, g_TalkerStatusFrame);                    /* 5BD9C0 */
GLOBAL(int, g_SearchTries);                          /* 5BD9BC */
GLOBAL(int, g_LastDead);                             /* 5D352C */
GLOBAL(int, g_bLastDeadSet);                         /* 5D3530 */
GLOBAL(byte, g_bWasOnlineRanked);                    /* 561690 */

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
void Live_HostMatch(const MatchSetup *setup);        /* 0F5BB0 */

static inline void ClearId(XNetId *id) { id->low = id->high = 0; }
static void Socket_Close(int *s)
{
    if (*s == SOCKET_NONE) return;
    closesocket_xb(*s);
    *s = SOCKET_NONE;
}
static void Socket_Bind(int s, int port)
{
    SockAddr address = { AF_INET_ };
    int yes = 1;
    address.port = htons_xb(port);
    bind_xb(s, &address, sizeof address);
    ioctlsocket_xb(s, FIONBIO_, &yes);
}
static int SessionState_HasFailed(int state) { return state == SESSION_LOST || state == SESSION_FULL || state == SESSION_LIVE_LOST; }

/* 0E96C0: GameSession_Construct */
GameSession *GameSession_Construct(GameSession *self)
{
    self->vtbl = &GameSession_vtbl;
    self->m_hErrorLog = INVALID_HANDLE;
    self->m_state = SESSION_IDLE;
    self->m_x10 = 0;
    self->m_joinState = SESSION_IDLE;
    self->m_foundHosts.begin = self->m_foundHosts.end = self->m_foundHosts.capacity = NULL;
    self->m_hosts.begin = self->m_hosts.end = self->m_hosts.capacity = NULL;
    self->m_players.begin = self->m_players.end = self->m_players.capacity = NULL;
    CStopwatch_Construct(&self->m_browseTimer);
    CStopwatch_Construct(&self->m_connectTimer);
    CStopwatch_Construct(&self->m_addressTimer);
    CStopwatch_Construct(&self->m_voiceTimer);
    self->m_cableConnected = self->m_cableNeeded = self->m_netStarted = self->m_isHost = self->m_keyRegistered = self->m_haveAddress = FALSE;
    ClearId(&self->m_sessionId);
    memset(&self->m_sessionKey, 0, sizeof self->m_sessionKey);
    memset(&self->m_address, 0, sizeof self->m_address);
    self->m_hostAddress = self->m_joinHostAddress = 0;
    self->m_joiningFromGame = FALSE;
    self->m_broadcastSocket = self->m_directSocket = self->m_streamSocket = self->m_joinSocket = SOCKET_NONE;
    NetReceiver_Construct(&self->m_receiver);
    self->m_connections.begin = self->m_connections.end = self->m_connections.capacity = NULL;
    self->m_reservations.begin = self->m_reservations.end = self->m_reservations.capacity = NULL;
    ClearId(&self->m_nonce);
    ClearId(&self->m_hostNonce);
    self->m_voiceMasked = self->m_x704 = 0;
    NetMessage_Init(&self->m_voiceMessage, MSG_VOICE);
    self->m_voiceEngine = NULL;
    self->m_talkerRegistered = self->m_voiceChatMode = self->m_initialized = FALSE;
    self->m_secure = TRUE;
    self->m_connectToHost = FALSE;
    self->m_team = 0;
    self->m_localPlayer = NULL;
    self->m_intermissionTime = 0;
    self->m_x0C84 = self->m_playerId = -1;
    self->m_dead = 0;
    self->m_voiceOnSpeakers = self->m_voiceMask = self->m_voiceVolume = self->m_x0C9C = 0;
    self->m_live = self->m_deadTeamOnly = FALSE;
    self->m_muteListTask = self->m_muteListGetTask = NULL;
    self->m_receivedMuteCount = self->m_muteCount = 0;
    self->m_publicOpen = self->m_publicFilled = self->m_privateOpen = self->m_privateFilled = 0;
    self->m_headset = self->m_waitForAddress = FALSE;
    QueryPerformanceCounter(&self->m_voiceTimer.start);
    self->m_voiceTimer.running = TRUE;
    g_bReserveAnswered = FALSE;
    Cmd_AddCommand("SystemLinkSendBrowseRequest", Cmd_SystemLinkSendBrowseRequest);
    Cmd_AddCommand("SystemLinkStopBrowseRequest", Cmd_SystemLinkStopBrowseRequest);
    Cmd_AddCommand("SystemLinkConnect", Cmd_SystemLinkConnect);
    Cmd_AddCommand("SystemLinkRefreshServerList", Cmd_SystemLinkRefreshServerList);
    Cmd_AddCommand("SystemLinkSetup", Cmd_SystemLinkSetup);
    Cmd_AddCommand("HostRestart", Cmd_HostRestart);
    return self;
}

#define VECTOR_FREE(v) ((v)->begin ? free((v)->begin) : (void)0, (v)->begin = (v)->end = (v)->capacity = NULL)

/* 0E8CB0: GameSession_Destruct */
void GameSession_Destruct(GameSession *self)
{
    VECTOR_FREE(&self->m_reservations);
    VECTOR_FREE(&self->m_connections);
    Socket_Close(&self->m_joinSocket);
    Socket_Close(&self->m_streamSocket);
    Socket_Close(&self->m_directSocket);
    Socket_Close(&self->m_broadcastSocket);
    VECTOR_FREE(&self->m_players);
    VECTOR_FREE(&self->m_hosts);
    VECTOR_FREE(&self->m_foundHosts);
}

/* 0E9A50: GameSession_Init */
int GameSession_Init(GameSession *self)
{
    if (g_bSessionInitialized) return 0;
    g_bSessionInitialized = TRUE;
    g_nextPlayerId = 1;
    self->m_initialized = TRUE;
    self->m_cableConnected = FALSE;
    if (XNetGetEthernetLinkStatus() & XNET_ETHERNET_LINK_ACTIVE) self->m_cableConnected = self->m_cableNeeded = TRUE;
    else if (Launch_HasData()) {
        if (g_LaunchInfo.mode == LAUNCH_MODE_SYSTEM_LINK_CLIENT || g_LaunchInfo.mode == LAUNCH_MODE_LIVE) XUI_SystemLinkEndSession();
        else if (g_LaunchInfo.previousMode == FROM_SYSTEM_LINK || g_LaunchInfo.previousMode == FROM_LIVE) {
            ClientUI_Command(g_LaunchInfo.previousMode == FROM_LIVE ? "back SuperLauncher_Live" : "back SuperLauncher_SystemLink");
            self->m_cableNeeded = TRUE;
            return 0;
        }
    }
    GameSession_Close(self);
    XNetRandom(&self->m_nonce, sizeof self->m_nonce);
    if (!self->m_secure || (Launch_HasData() && (g_LaunchInfo.mode == LAUNCH_MODE_SYSTEM_LINK_CLIENT || g_LaunchInfo.mode == LAUNCH_MODE_LIVE))) {
        XHVParams params = { .maxRemoteTalkers = NET_PLAYERS, .maxLocalTalkers = 1, .maxCompressedBuffers = 8, .effectImage = g_DspEffectImage, .effectsStart = 2, .outOfSyncThreshold = 10 };
        XHVEngineCreate(&params, &self->m_voiceEngine);
        XHVEngine_EnableProcessingMode(self->m_voiceEngine, XHV_LOOPBACK_MODE);
        XHVEngine_EnableProcessingMode(self->m_voiceEngine, XHV_VOICECHAT_MODE);
        XHVEngine_SetCallbackInterface(self->m_voiceEngine, self);
        self->m_cableNeeded = TRUE;
    }
    return 0;
}

static void Reservations_RemoveOld(GameSession *self, unsigned now)
{
    Reservation *place = self->m_reservations.begin, *next;
    while (place != self->m_reservations.end) {
        if (now - place->time <= RESERVATION_TIME) {
            place++;
            continue;
        }
        if (self->m_live) GameSession_FreeSlot(self, place->privateSlot);
        ReservationVector_Erase(&self->m_reservations, &next, place);
        place = self->m_reservations.begin;
    }
}

/* 0E9C00: GameSession_Frame */
int GameSession_Frame(GameSession *self)
{
    unsigned now;
    if (g_bXboxUILauncher && !self->m_voiceChatMode && self->m_talkerRegistered) {
        XHVEngine_SetProcessingMode(self->m_voiceEngine, (unsigned short)g_iActiveGamepad, XHV_VOICECHAT_MODE);
        self->m_voiceChatMode = TRUE;
    }
    if (self->m_muteListTask) XOnlineTaskContinue(self->m_muteListTask);
    if (self->m_muteListGetTask && XOnlineTaskContinue(self->m_muteListGetTask) == XONLINE_E_TASK_SUCCESS) {
        XOnlineTaskClose(self->m_muteListGetTask);
        self->m_muteCount = self->m_receivedMuteCount;
        self->m_muteListGetTask = NULL;
        memcpy(self->m_mutes, self->m_receivedMutes, sizeof self->m_mutes);
        if (self->m_live && self->m_voiceEngine) {
            GameSession_ApplyMuteList(self);
            GameSession_UpdateVoices(self);
        }
    }
    now = GetTickCount();
    if (self->m_isHost && cl_intermission) {
        unsigned elapsed = now - self->m_intermissionTime;
        if (now < self->m_intermissionTime) elapsed--;
        if (elapsed > INTERMISSION_NOTE_TIME) {
            NetMessage message;
            self->m_intermissionTime = now;
            NetMessage_Init(&message, MSG_INTERMISSION);
            message.raw[0] = 1;
            GameSession_Send(NULL, &message, self, FALSE, FALSE);
        }
    }
    NetCable_Check(now);
    if (self->m_voiceEngine) XHVEngine_DoWork(self->m_voiceEngine);
    if (g_pActiveScreen && FStrEq(g_pActiveScreen->name, "SuperLauncher_MainScreen")) {
        UIRow *row = &g_pActiveScreen->table->rows.begin[LAUNCHER_ROW_SYSTEM_LINK];
        if (self->m_cableConnected) row->flags &= ~UIROW_DISABLED;
        else row->flags |= UIROW_DISABLED;
    }
    Reservations_RemoveOld(self, GetTickCount());
    switch (self->m_state) {
    case SESSION_IDLE: break;
    case SESSION_ACTIVE: GameSession_RunGame(self); break;
    case SESSION_BROWSING: GameSession_RunBrowse(self); break;
    case SESSION_LOST: if (g_bEngineLoaded552488) CL_OnDisconnect(); break;
    case SESSION_FULL: if (g_bEngineLoaded552488) SessionScreen_HostFull(); break;
    case SESSION_LIVE_LOST: if (g_bEngineLoaded552488) SessionScreen_LiveConnectionLost(); break;
    default: if ((unsigned)self->m_state < SESSION_LOST) GameSession_RunConnect(self);
    }
    if (self->m_joinState >= SESSION_SECURING && self->m_joinState <= SESSION_CONNECTING_ASK) GameSession_RunConnect(self);
    return 0;
}

/* 0F04C0: GameSession_F04C0 - shows why the session has ended */
void GameSession_F04C0(GameSession *self)
{
    if (!g_bEngineLoaded552488) return;
    switch (self->m_state) {
    case SESSION_LOST: CL_OnDisconnect(); break;
    case SESSION_FULL: SessionScreen_HostFull(); break;
    case SESSION_LIVE_LOST: SessionScreen_LiveConnectionLost(); break;
    }
}

/* 0EA380: GameSession_SendChangedPlayers - compares the players with what was sent about them */
void GameSession_SendChangedPlayers(GameSession *self)
{
    for (NetPlayer *player = self->m_players.begin; player != self->m_players.end; player++) {
        int team, userId, dead, changed = FALSE;
        if (!player->player) continue;
        team = player->player->m_iTeam;
        if (team == -1) continue;
        userId = player->info.userId;
        if (g_engfuncs.pfnGetPlayerUserId(ENT(player->player->pev)) != userId) {
            userId = player->player ? g_engfuncs.pfnGetPlayerUserId(ENT(player->player->pev)) : -1;
            player->info.userId = userId;
            GameSession_PlayerSpawned(self, userId);
            changed = TRUE;
        }
        if (team != player->info.team) {
            player->info.team = team;
            changed = TRUE;
        }
        dead = player->player ? player->player->pev->deadflag : -1;
        if (dead != player->info.dead) player->info.dead = dead;
        else if (!changed) continue;
        GameSession_SendPlayerState(self, player->info.userId, player->info.team, player->info.dead);
    }
    if (self->m_localPlayer && self->m_localPlayer->m_iTeam != self->m_team && self->m_team != TEAM_ALL_CHAT) {
        self->m_team = self->m_localPlayer->m_iTeam;
        GameSession_SendPlayerState(self, LocalPlayer_UserId(), self->m_team, self->m_dead);
    }
}

/* 0EA610: GameSession_SendDeadPlayers */
void GameSession_SendDeadPlayers(GameSession *self)
{
    for (NetPlayer *player = self->m_players.begin; player != self->m_players.end; player++) {
        int dead;
        if (!player->player) continue;
        dead = player->player->pev->deadflag;
        if (dead == player->info.dead) continue;
        player->info.dead = dead;
        GameSession_SendPlayerState(self, player->info.userId, player->info.team, player->info.dead);
    }
}

/* 0EA4E0: GameSession_RunGame */
void GameSession_RunGame(GameSession *self)
{
    byte status[8];
    if (self->m_isHost) GameSession_SendChangedPlayers(self);
    if (!self->m_cableConnected) return;
    if (GameSession_ReceiveBroadcast(self) || GameSession_ReceiveDirect(self) || GameSession_ReceiveStreams(self) || GameSession_ReceiveJoinStream(self)) return;
    if (!(CStopwatch_GetSeconds(&self->m_voiceTimer) > VOICE_SEND_TIME)) return;
    if (self->m_isHost) {
        if (!(g_bLastDeadSet & 1)) {
            g_bLastDeadSet |= 1;
            g_LastDead = self->m_dead;
        }
        GameSession_SendDeadPlayers(self);
        if (self->m_dead != g_LastDead) {
            GameSession_SendPlayerState(self, LocalPlayer_UserId(), self->m_team, self->m_dead);
            g_LastDead = self->m_dead;
        }
    }
    if (g_TalkerStatusFrame % TALKER_STATUS_FRAMES == 0) {
        g_TalkerStatusFrame = 0;
        if (self->m_voiceEngine) XHVEngine_GetLocalTalkerStatus(self->m_voiceEngine, g_iActiveGamepad, status);
    }
    g_TalkerStatusFrame++;
    GameSession_FlushVoice(self);
}

static void ServerBrowser_AddTextCell(UIRow *row, const char *text)
{
    CString s;
    WString wide;
    CString_Init(&s);
    StdString_Assign(&s, text, strlen_(text));
    WString_FromLocalized(&wide, &s);
    CString_Free(&s);
    UIRow_AddCellNoGlow(row, g_ColorTableText, &wide, g_ColorTableBack);
    WString_Destroy(&wide);
}
/* a server in the list: name, players, map.  Returns the number of its row */
static int ServerBrowser_ShowHost(GameSession *self, UITable *table, const HostInfo *host)
{
    UIRow *row = NULL;
    WString title;
    char players[16];
    int count = UITable_RowCount(table), i, isNew = FALSE;
    for (i = 0; i < count; i++) {
        if (g_bBrowseListEmpty) {
            HostVector_PushBack(&self->m_hosts, host);
            g_bBrowseListEmpty = FALSE;
            break;
        }
        if (XNetId_Equal(&self->m_hosts.begin[i].nonce, &host->nonce)) {
            self->m_hosts.begin[i] = *host;
            break;
        }
    }
    if (i < count) row = &table->rows.begin[i];
    else {
        row = malloc(sizeof *row);
        if (row) UIRow_Construct(row);
        HostVector_PushBack(&self->m_hosts, host);
        isNew = TRUE;
    }
    if (row->command) {
        free(row->command);
        row->command = NULL;
    }
    row->flags = 0;
    UICellVector_Destroy(&row->cells);
    ServerBrowser_AddTextCell(row, host->hostName);
    sprintf(players, "%d/%d", host->players, host->maxPlayers);
    ServerBrowser_AddTextCell(row, players);
    WString_Construct(&title, host->mapTitle);
    UIRow_AddCellNoGlow(row, g_ColorTableText, &title, g_ColorTableBack);
    WString_Destroy(&title);
    if (isNew) UIRowVector_PushBack(&table->rows, row);
    return i;
}
static void ServerBrowser_Update(GameSession *self)
{
    byte answered[HOSTS_LISTED] = { 0 };
    UITable *table;
    int count;
    if (HostVector_IsEmpty(&self->m_foundHosts)) {
        ServerBrowser_Reset();
        return;
    }
    table = ServerBrowser_Table();
    count = VECTOR_SIZE(&self->m_foundHosts);
    for (int i = 0; i < count && i < HOSTS_LISTED; i++) {
        HostInfo host = self->m_foundHosts.begin[i];
        answered[ServerBrowser_ShowHost(self, table, &host)] = TRUE;
    }
    count = UITable_RowCount(table);
    for (int i = 0; i < count; i++) {
        if (answered[i]) table->rows.begin[i].flags &= ~UIROW_DISABLED;
        else table->rows.begin[i].flags |= UIROW_DISABLED;
    }
}

static void GameSession_ConnectToFound(GameSession *self, const HostInfo *host)
{
    HostVector_PushBack(&self->m_hosts, host);
    GameSession_ConnectTo(self, NULL, 0);
}
/* "+connect 1.2.3.4" on the command line; only without the security of XNet */
static const HostInfo *GameSession_FindHostOfCommandLine(const GameSession *self)
{
    for (int i = 0; i < VECTOR_SIZE(&self->m_foundHosts); i++) {
        const HostInfo *host = &self->m_foundHosts.begin[i];
        const byte *ip = (const byte *)&host->address;
        char text[256];
        sprintf(text, "%d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
        if (strstr(g_pszLaunchCmd, text)) return host;
    }
    return NULL;
}
static const HostInfo *GameSession_FindHostNonce(const GameSession *self)
{
    for (int i = 0; i < VECTOR_SIZE(&self->m_foundHosts); i++)
        if (XNetId_Equal(&self->m_foundHosts.begin[i].nonce, &self->m_hostNonce)) return &self->m_foundHosts.begin[i];
    return NULL;
}

/* 0EA690: GameSession_RunBrowse */
void GameSession_RunBrowse(GameSession *self)
{
    const HostInfo *host;
    if (GameSession_ReceiveBroadcast(self)) return;
    if (CStopwatch_GetSeconds(&self->m_browseTimer) > BROWSE_STATUS_TIME && g_bBrowseStatusShown && g_bLauncherUI) {
        ServerBrowser_ShowStatus(ServerBrowser_Table(), u" ");
        g_bBrowseStatusShown = FALSE;
        g_bBrowseListEmpty = TRUE;
    }
    if (!(CStopwatch_GetSeconds(&self->m_browseTimer) > BROWSE_TIME)) return;
    CStopwatch_Stop(&self->m_browseTimer);
    if (g_bLauncherUI) {
        ServerBrowser_Update(self);
        GameSession_SendFindGame(self);
        Stopwatch_Restart(&self->m_browseTimer);
    } else if (!self->m_secure) {
        host = GameSession_FindHostOfCommandLine(self);
        if (host) GameSession_ConnectToFound(self, host);
        else {
            GameSession_SendFindGame(self);
            Stopwatch_Restart(&self->m_browseTimer);
        }
    } else if (self->m_connectToHost) {
        host = GameSession_FindHostNonce(self);
        if (host) GameSession_ConnectToFound(self, host);
        else {
            GameSession_SendFindGame(self);
            CStopwatch_Start(&self->m_browseTimer);
            if (++g_SearchTries == SEARCH_TRIES) self->m_state = SESSION_LOST;
        }
    }
    VECTOR_FREE(&self->m_foundHosts);
}

/* the stream to the host is opened as soon as the consoles have exchanged keys */
static void GameSession_OpenStream(GameSession *self)
{
    int *s = self->m_joiningFromGame ? &self->m_joinSocket : &self->m_streamSocket;
    SockAddr to;
    Socket_Close(s);
    *s = socket_xb(AF_INET_, SOCK_STREAM_, IPPROTO_TCP_);
    Socket_Bind(*s, self->m_joiningFromGame ? PORT_JOIN_STREAM : PORT_STREAM);
    SockAddr_Set(&to, self->m_joiningFromGame ? &self->m_joinHostAddress : &self->m_hostAddress, PORT_STREAM);
    connect_xb(*s, &to, sizeof to);
    Stopwatch_Restart(&self->m_connectTimer);
    if (self->m_joiningFromGame) self->m_joinState = SESSION_CONNECTING_ASK;
    else self->m_state = self->m_state == SESSION_SECURING_ASK ? SESSION_CONNECTING_ASK : SESSION_CONNECTING;
}
static void GameSession_RunSecuring(GameSession *self)
{
    int error;
    switch (XNetGetConnectStatus(self->m_joiningFromGame ? self->m_joinHostAddress : self->m_hostAddress)) {
    case XNET_CONNECT_STATUS_CONNECTED:
        GameSession_OpenStream(self);
        break;
    case XNET_CONNECT_STATUS_LOST:                    /* try again */
        error = XNetXnAddrToInAddr(&g_JoinHost.address, &g_JoinHost.sessionId, self->m_joiningFromGame ? &self->m_joinHostAddress : &self->m_hostAddress);
        if (error) {
            self->m_state = SESSION_LOST;
            GameSession_LogError(self, "XNetXnAddrToInAddr", error);
            if (self->m_joiningFromGame) GameSession_CancelJoin(self);
            else GameSession_CancelConnect(self);
            return;
        }
        if (!self->m_joiningFromGame) XNetInAddrToString(self->m_hostAddress, self->m_hostAddressText, sizeof self->m_hostAddressText);
        XNetConnect(self->m_joiningFromGame ? self->m_joinHostAddress : self->m_hostAddress);
        break;
    }
}
static void GameSession_RunConnecting(GameSession *self, int *state)
{
    SockAddr to;
    int writable, failed;
    unsigned *host = self->m_joiningFromGame ? &self->m_joinHostAddress : &self->m_hostAddress;
    Socket_Select(NULL, self->m_joiningFromGame ? &self->m_joinSocket : &self->m_streamSocket, &writable, &failed);
    if (failed || !writable) return;
    if (*state == SESSION_CONNECTING_ASK) {
        GameSession_SendReserve(self, SockAddr_Set(&to, host, PORT_DIRECT));
        *state = SESSION_ASKING;
    } else {
        GameSession_SendJoin(self, SockAddr_Set(&to, host, PORT_DIRECT));
        *state = SESSION_JOINING;
    }
}

/* 0EAF40: GameSession_RunConnect */
void GameSession_RunConnect(GameSession *self)
{
    int *state = self->m_joiningFromGame ? &self->m_joinState : &self->m_state;
    if (CStopwatch_GetSeconds(&self->m_connectTimer) > CONNECT_TIMEOUT) {
        CStopwatch_Stop(&self->m_connectTimer);
        *state = SESSION_LOST;
        g_ReserveResult = 0;
        if ((g_LiveMatchState == 2 && g_LiveMatchSubState == 6) || (g_LiveMatchState == 5 && g_LiveMatchSubState == 1)) ClientUI_Command("back");
        GameSession_CancelConnect(self);
        GameSession_CancelJoin(self);
    }
    switch (*state) {
    case SESSION_SECURING: case SESSION_SECURING_ASK:
        GameSession_RunSecuring(self);
        break;
    case SESSION_CONNECTING: case SESSION_CONNECTING_ASK:
        GameSession_RunConnecting(self, state);
        break;
    default:
        GameSession_ReceiveStreams(self);
        GameSession_ReceiveJoinStream(self);
    }
}

static void GameSession_SetHost(GameSession *self, const HostInfo *host)
{
    self->m_sessionId = host->sessionId;
    self->m_keyRegistered = TRUE;
    lstrcpynW_xb(self->m_mapTitle, host->mapTitle, 12);
    lstrcpyn_xb(self->m_hostName, host->hostName, 16);
    self->m_dedicated = host->dedicated != 0;
    self->m_playerVoting = host->playerVoting != 0;
    self->m_ranked = host->bots != 0;
}

/* 0EB490: GameSession_ConnectTo - a given host or one of the list */
void GameSession_ConnectTo(GameSession *self, const HostInfo *from, int index)
{
    HostInfo host = from ? *from : self->m_hosts.begin[index];
    int error;
    g_JoinHost = host;
    error = XNetRegisterKey(&host.sessionId, &host.sessionKey);
    if (error) {
        self->m_state = SESSION_LOST;
        GameSession_LogError(self, "XNetRegisterKey", error);
    } else {
        GameSession_SetHost(self, &host);
        XNetXnAddrToInAddr(&host.address, &self->m_sessionId, &self->m_hostAddress);
        XNetInAddrToString(self->m_hostAddress, self->m_hostAddressText, sizeof self->m_hostAddressText);
        XNetConnect(self->m_hostAddress);
        Stopwatch_Restart(&self->m_connectTimer);
        self->m_state = SESSION_SECURING;
    }
    GameSession_FreeHosts(self);
}

/* 0F0070: GameSession_JoinHost - asks for a place in a game; fromGame: while another game goes on */
void GameSession_JoinHost(int acceptOnly, GameSession *self, HostInfo host, int fromGame)
{
    int error;
    self->m_joiningFromGame = fromGame;
    self->m_acceptOnly = acceptOnly;
    g_bReserveAnswered = g_bReserveAsked = FALSE;
    error = XNetRegisterKey(&host.sessionId, &host.sessionKey);
    if (!error) {
        self->m_joinSessionId = host.sessionId;
        if (!self->m_joiningFromGame) GameSession_SetHost(self, &host);
        error = XNetXnAddrToInAddr(&host.address, &host.sessionId, self->m_joiningFromGame ? &self->m_joinHostAddress : &self->m_hostAddress);
    }
    if (error) {
        self->m_state = SESSION_LOST;
        GameSession_LogError(self, "XNetRegisterKey", error);
        GameSession_CancelConnect(self);              /* each does its own part */
        GameSession_CancelJoin(self);
        return;
    }
    if (!self->m_joiningFromGame) XNetInAddrToString(self->m_hostAddress, self->m_hostAddressText, sizeof self->m_hostAddressText);
    XNetConnect(self->m_joiningFromGame ? self->m_joinHostAddress : self->m_hostAddress);
    Stopwatch_Restart(&self->m_connectTimer);
    if (self->m_joiningFromGame) self->m_joinState = SESSION_SECURING_ASK;
    else self->m_state = SESSION_SECURING_ASK;
    g_JoinHost = host;
    if (self->m_joiningFromGame || self->m_live) return;
    while (self->m_state != SESSION_ACTIVE && !SessionState_HasFailed(self->m_state)) self->vtbl->Frame(self);
}

/* 0F0340: GameSession_CancelConnect */
void GameSession_CancelConnect(GameSession *self)
{
    if (self->m_joiningFromGame) return;
    Stopwatch_Reset(&self->m_browseTimer);
    Stopwatch_Reset(&self->m_connectTimer);
    XNetUnregisterKey(&self->m_joinSessionId);
    ClearId(&self->m_joinSessionId);
    Socket_Close(&self->m_streamSocket);
    self->m_streamSocket = socket_xb(AF_INET_, SOCK_STREAM_, IPPROTO_TCP_);
    self->m_keyRegistered = FALSE;
}

/* 0F0410: GameSession_CancelJoin */
void GameSession_CancelJoin(GameSession *self)
{
    if (!self->m_joiningFromGame) return;
    self->m_joinState = SESSION_IDLE;
    Stopwatch_Reset(&self->m_browseTimer);
    Stopwatch_Reset(&self->m_connectTimer);
    XNetUnregisterKey(&self->m_joinSessionId);
    ClearId(&self->m_joinSessionId);
    Socket_Close(&self->m_joinSocket);
    self->m_joiningFromGame = FALSE;
}

/* 0EB610: GameSession_StartMuteList */
void GameSession_StartMuteList(GameSession *self)
{
    if (self->m_muteListTask || !Live_SignedInXuid(&g_XOnline)) return;
    self->m_muteListGetTask = NULL;
    memset(self->m_mutes, 0, sizeof self->m_mutes);
    XOnlineMutelistStartup(NULL, &self->m_muteListTask);
    XOnlineMutelistGet(Live_SignedInUserIndex(&g_XOnline), LIVE_MUTES_MAX, NULL, &self->m_muteListGetTask, self->m_receivedMutes, &self->m_receivedMuteCount);
}

/* 0EB690: GameSession_StartVoice */
void GameSession_StartVoice(GameSession *self)
{
    byte status[256];
    if (!self->m_voiceEngine) return;
    self->m_voiceMessage.voice.count = 0;
    Stopwatch_Restart(&self->m_voiceTimer);
    if (!self->m_talkerRegistered) {
        XHVEngine_RegisterLocalTalker(self->m_voiceEngine, (unsigned short)g_iActiveGamepad);
        XHVEngine_SetProcessingMode(self->m_voiceEngine, (unsigned short)g_iActiveGamepad, XHV_INACTIVE_MODE);
        self->m_voiceChatMode = FALSE;
        self->m_talkerRegistered = TRUE;
    }
    if (self->m_live) {
        GameSession_StartMuteList(self);
        if (self->m_isHost) self->m_playerId = 0;
    } else {
        self->m_xuid.qwUserIDHigh = self->m_xuid.dwUserFlags = 0;
        if (self->m_isHost) self->m_playerId = 0;
        self->m_xuid.qwUserIDLow = self->m_playerId;
    }
    self->m_voiceMask = (signed char)g_ProfileState[PROFILE_VOICE_MASK];
    self->m_voiceOutput = (signed char)g_ProfileState[PROFILE_VOICE_OUTPUT];
    self->m_voiceVolume = (signed char)g_ProfileState[PROFILE_VOICE_VOLUME];
    self->m_online = g_ProfileState[PROFILE_ONLINE];
    GameSession_SetVoiceOutput(self, self->m_voiceOutput != VOICE_OUTPUT_HEADSET);
    XHVEngine_GetLocalTalkerStatus(self->m_voiceEngine, g_iActiveGamepad, status);
    GameSession_SetVoiceMask(self, self->m_voiceMask);
}

/* 0EB820: GameSession_Close */
void GameSession_Close(GameSession *self)
{
    if (self->m_voiceEngine) {
        XUID_ talkers[NET_PLAYERS];
        unsigned count;
        XHVEngine_GetRemoteTalkers(self->m_voiceEngine, &count, talkers);
        for (unsigned i = 0; i < count; i++) XHVEngine_UnregisterRemoteTalker(self->m_voiceEngine, talkers[i]);
        if (self->m_talkerRegistered) {
            XHVEngine_UnregisterLocalTalker(self->m_voiceEngine, (byte)g_iActiveGamepad);
            self->m_talkerRegistered = FALSE;
        }
    }
    self->m_x704 = 0;
    self->m_state = SESSION_IDLE;
    self->m_x10 = 0;
    GameSession_FreeHosts(self);
    GameSession_FreePlayers(self);
    CStopwatch_Stop(&self->m_browseTimer);
    CStopwatch_Stop(&self->m_connectTimer);
    self->m_isHost = FALSE;
    if (self->m_keyRegistered) XNetUnregisterKey(&self->m_sessionId);
    self->m_keyRegistered = FALSE;
    ClearId(&self->m_sessionId);
    memset(&self->m_sessionKey, 0, sizeof self->m_sessionKey);
    self->m_hostAddress = 0;
    Socket_Close(&self->m_broadcastSocket);
    Socket_Close(&self->m_directSocket);
    Socket_Close(&self->m_streamSocket);
    for (GameConnection *connection = self->m_connections.begin; connection < self->m_connections.end; connection++) closesocket_xb(connection->socket);
    VECTOR_FREE(&self->m_connections);
    self->m_mapTitle[0] = 0;
    self->m_hostName[0] = 0;
    ClearId(&self->m_nonce);
    ClearId(&self->m_hostNonce);
}

/* a new socket; FALSE: an error, which goes into the log */
static int GameSession_OpenSocket(GameSession *self, int *s, int protocol, const char *what)
{
    Socket_Close(s);
    *s = socket_xb(AF_INET_, SOCK_DGRAM_, protocol);
    if (*s != SOCKET_NONE) return TRUE;
    GameSession_LogError(self, what, WSAGetLastError_xb());
    return FALSE;
}
static void GameSession_OpenStreamSocket(int *s, int port)
{
    Socket_Close(s);
    *s = socket_xb(AF_INET_, SOCK_STREAM_, IPPROTO_TCP_);
    Socket_Bind(*s, port);
}

/* 0EBA50: GameSession_OpenSockets */
int GameSession_OpenSockets(GameSession *self)
{
    unsigned seed;
    if (!self->m_cableConnected) return 1;
    if (!self->m_netStarted) {
        XNetStartupParams params = { .cfgSizeOfStruct = sizeof params, .cfgPrivatePoolSizeInPages = 24, .cfgEnetReceiveQueueLength = 16, .cfgIpFragMaxSimultaneous = 8,
            .cfgSockMaxSockets = 128, .cfgSockDefaultRecvBufsizeInK = 32, .cfgSockDefaultSendBufsizeInK = 32 };
        byte data[400];
        if (!self->m_secure) params.cfgFlags = XNET_STARTUP_BYPASS_SECURITY;
        XNetStartup(&params);
        WSAStartup_xb(WINSOCK_VERSION, data);
        self->m_netStarted = TRUE;
    }
    if (!Launch_HasData() || (g_LaunchInfo.mode != LAUNCH_MODE_SINGLE_PLAYER && g_LaunchInfo.mode != LAUNCH_MODE_TRAINING && g_LaunchInfo.mode != LAUNCH_MODE_LIVE)) {
        int yes = 1;
        if (!GameSession_OpenSocket(self, &self->m_broadcastSocket, IPPROTO_UDP_, "Broadcast socket open")) return SOCKET_FAILED;
        Socket_Bind(self->m_broadcastSocket, PORT_BROADCAST);
        setsockopt_xb(self->m_broadcastSocket, SOL_SOCKET_, SO_BROADCAST_, &yes, sizeof yes);
    }
    if (!GameSession_OpenSocket(self, &self->m_directSocket, IPPROTO_VDP_, "Direct socket open")) return SOCKET_FAILED;
    Socket_Bind(self->m_directSocket, PORT_DIRECT);
    GameSession_OpenStreamSocket(&self->m_streamSocket, PORT_STREAM);
    GameSession_OpenStreamSocket(&self->m_joinSocket, PORT_JOIN_STREAM);
    XNetRandom(&seed, sizeof seed);
    srand(seed);
    return 0;
}

/* 0EF8D0: GameSession_SetUserIdByAddress - the game tells the number of the player at an address */
byte GameSession_SetUserIdByAddress(int userId, int a, int b, int c, int d)
{
    union { byte part[4]; unsigned address; } ip = { { a, b, c, d } };
    byte found = FALSE;
    for (NetPlayer *player = g_GameSession.m_players.begin; player != g_GameSession.m_players.end; player++) {
        if (player->address == ip.address) {
            player->info.userId = userId;
            found = TRUE;
        }
    }
    return found;
}

/* 0EF930: GameSession_DropPlayer - the player has left the game or was kicked */
void GameSession_DropPlayer(int userId, int kicked)
{
    int id = -1;
    for (NetPlayer *player = g_GameSession.m_players.begin; player != g_GameSession.m_players.end; player++) {
        if (player->info.userId == userId) {
            id = player->info.id;
            break;
        }
    }
    GameSession_SendPlayerLeft(&g_GameSession, id, kicked);
    GameSession_RemovePlayer(&g_GameSession, id);
    GameSession_UpdateVoices(&g_GameSession);
}

/* 0EF610: GameSession_SetPlayer - the host links the player of the game with that of the session */
void GameSession_SetPlayer(GameSession *self, int userId, CBasePlayer *pPlayer)
{
    for (NetPlayer *player = self->m_players.begin; player != self->m_players.end; player++)
        if (player->info.userId == userId) player->player = pPlayer;
    if (userId == LocalPlayer_UserId()) self->m_localPlayer = pPlayer;
}

/* 0EFD80: IsIdleKickExempt - the player on the host */
int IsIdleKickExempt(const char *playerName)
{
    if (!playerName) return FALSE;
    for (NetPlayer *player = g_GameSession.m_players.begin; player != g_GameSession.m_players.end; player++)
        if (player && FStrEq(player->info.name, playerName) && player->info.id == 0) return TRUE;
    return g_GameSession.m_isHost && FStrEq(g_GameSession.m_hostName, playerName);
}

static void HostVector_Wipe(HostVector *self)
{
    if (VECTOR_SIZE(self) == 0) return;
    memset(self->begin, 0, VECTOR_SIZE(self) * sizeof *self->begin);
    VECTOR_FREE(self);
}

/* 0EFE40: GameSession_FreeHosts */
void GameSession_FreeHosts(GameSession *self)
{
    HostVector_Wipe(&self->m_foundHosts);
    HostVector_Wipe(&self->m_hosts);
}

/* 0EFF40: GameSession_FreePlayers */
void GameSession_FreePlayers(GameSession *self)
{
    if (VECTOR_SIZE(&self->m_players) == 0) return;
    memset(self->m_players.begin, 0, VECTOR_SIZE(&self->m_players) * sizeof(NetPlayer));
    VECTOR_FREE(&self->m_players);
}

/* 0EFFD0: GameSession_LogError */
void GameSession_LogError(GameSession *self, const char *what, int error)
{
    char text[256];
    int written;
    if (self->m_hErrorLog == INVALID_HANDLE) {
        self->m_hErrorLog = CreateFileA("U:\\XNetError.log", 0x40000000, 0, NULL, 2, 0, NULL);
        if (self->m_hErrorLog == INVALID_HANDLE) return;
    }
    wsprintfA(text, "%s error: %d\r\n", what, error);
    WriteFile_xb(self->m_hErrorLog, text, lstrlenA_xb(text), &written, NULL);
    FlushFileBuffers_xb(self->m_hErrorLog);
}

static int IsArgumentEnd(char c) { return c == 0 || c == ' ' || c == '\n' || c == '+'; }

/* 0F0500: Xbox_GetConfigString - the value behind "+key" on the launch command line, NULL: not there */
char *Xbox_GetConfigString(char *buffer, const char *key)
{
    char *to = buffer;
    const char *from = strstr(g_pszLaunchCmd, key);
    if (!from) return NULL;
    for (from += strlen_(key) + 1; !IsArgumentEnd(*from); from++) *to++ = *from;
    *to = 0;
    return buffer;
}

/* 0F0560: Config_GetInt */
byte Config_GetInt(int *value, const char *key, int x)
{
    char text[1024];
    *value = 0;
    if (!Xbox_GetConfigString(text, key)) return FALSE;
    *value = atoi(text);
    return TRUE;
}

/* 0F05D0: Config_GetFloat */
byte Config_GetFloat(float *value, const char *key, int x)
{
    char text[1024];
    *value = 0;
    if (!Xbox_GetConfigString(text, key)) return FALSE;
    *value = atof(text);
    return TRUE;
}

static void GameSession_WaitUntilActive(GameSession *self)
{
    while (self->m_state != SESSION_ACTIVE && !SessionState_HasFailed(self->m_state)) {
        BusyLoop_Tick();
        self->vtbl->Frame(self);
    }
}

/* 0F0640: GameSession_F0640 - a client connects to the host that the launcher has chosen, and waits */
void GameSession_F0640(GameSession *self)
{
    g_bReserveAnswered = TRUE;
    if (!self->m_connectToHost) return;
    if (self->m_live) {
        HostInfo host;
        if (Launch_HasData()) {
            host.sessionId = g_LaunchInfo.sessionId;
            host.sessionKey = g_LaunchInfo.sessionKey;
            host.address = g_LaunchInfo.address;
            g_SlotType = g_LaunchInfo.slotType;
        }
        host.hostName[0] = 0;
        host.mapTitle[0] = 0;
        GameSession_ConnectTo(self, &host, 0);
    } else {
        GameSession_SendFindGame(self);
        Stopwatch_Restart(&self->m_browseTimer);
        self->m_state = SESSION_BROWSING;
    }
    GameSession_WaitUntilActive(self);
}

static void Config_GetSetting(long long *setting, const char *key)
{
    int value;
    if (Config_GetInt(&value, key, 1)) *setting = value;
}
static void GameSession_ReadSetup(MatchSetup *setup)
{
    char map[56];
    float buyTime;
    Config_GetFloat(&buyTime, "mp_buytime", 1);
    setup->buyTime = (long long)buyTime;
    Config_GetSetting(&setup->dedicated, "mp_dedicated_server");
    Config_GetSetting(&setup->freezeTime, "mp_freezetime");
    Config_GetSetting(&setup->friendlyFire, "mp_friendlyfire");
    Config_GetSetting(&setup->gameType, "mp_gametype");
    Xbox_GetConfigString(map, "map");
    setup->map = strstr(map, "random") ? MAP_RANDOM : MapTitle_IndexFromName(map);
    Config_GetSetting(&setup->maxPlayers, "maxhumanplayers");
    setup->players = setup->dedicated ? 0 : 1;
    Config_GetSetting(&setup->playerVoting, "mp_player_voting");
    Config_GetSetting(&setup->maxRounds, "mp_maxrounds");
    setup->roundsLeft = setup->maxRounds;
    Config_GetSetting(&setup->winLimit, "mp_winlimit");
    Config_GetSetting(&setup->roundTime, "mp_roundtime");
    setup->secondsLeft = setup->roundTime * 60;
    swprintf_xb(setup->hostName, u"%S", Live_FindSignedInUser(&g_XOnline));
    Config_GetSetting(&setup->startMoney, "mp_startmoney");
    Config_GetSetting(&setup->timeLimit, "mp_timelimit");
    setup->timeLeft = setup->timeLimit;
    setup->trackStats = 0;
    Config_GetSetting(&setup->trackStats, "mp_track_stats");
    g_bWasOnlineRanked = FALSE;
    setup->bombMap = map[0] == 'd';
    Config_GetSetting(&setup->friendSlots, "friendSlots");
    setup->botQuota = 0;
    Config_GetSetting(&setup->botQuota, "bot_quota");
    setup->botDifficulty = 0;
    Config_GetSetting(&setup->botDifficulty, "bot_difficulty");
    Config_GetSetting(&setup->difficulty, "mp_difficulty");
}
static void Session_LiveHostFrame(void)
{
    Live_Frame(&g_XOnline);
    Scr_F4CD0();
    Session_F79F0(g_XObj5590A8);
    Live_ProcessHost(&g_XOnline);
}
static void GameSession_HostLiveMatch(GameSession *self)
{
    MatchSetup setup;
    const char *gamertag;
    byte yes = TRUE;
    GameSession_ReadSetup(&setup);
    self->m_publicOpen = (byte)setup.maxPlayers - (byte)setup.friendSlots - (setup.dedicated ? 0 : 1);
    self->m_publicFilled = setup.dedicated ? 0 : 1;
    self->m_privateOpen = setup.friendSlots;
    self->m_privateFilled = 0;
    Live_HostMatch(&setup);
    Session_LiveHostFrame();
    while (!g_bMatchRegistered) {
        Sleep_xb(33);
        BusyLoop_Tick();
        Session_LiveHostFrame();
    }
    self->m_sessionId = g_MatchId;
    self->m_sessionKey = g_MatchKey;
    Live_SetPresence(&yes, &yes, &yes, NULL, &g_XOnline, Live_SignedInUserIndex(&g_XOnline), &self->m_sessionId);
    gamertag = Live_FindSignedInUser(&g_XOnline);
    if (gamertag) lstrcpyn_xb(self->m_hostName, gamertag, sizeof self->m_hostName);
}

static const char *Map_Title(const char *map)
{
    static const char *const titles[][2] = {
        { "de_airstrip", "Airstrip" }, { "de_aztec", "Aztec" }, { "de_chateau", "Chateau" }, { "de_cbble", "Cobble" }, { "de_corruption", "Corruption" }, { "de_dust", "Dust" },
        { "de_dust2", "Dust 2" }, { "de_fastline", "Fastline" }, { "cs_havana", "Havana" }, { "de_inferno", "Inferno" }, { "cs_italy", "Italy" }, { "cs_miami", "Miami" },
        { "cs_militia", "Militia" }, { "cs_office", "Office" }, { "de_piranesi", "Piranesi" }, { "de_prodigy", "Prodigy" }, { "de_stadium", "Stadium" }, { "de_tides", "Tides" },
        { "de_truth", "Truth" }, { "de_vostok", "Vostok" }, { "random", "Random" },
    };
    for (unsigned i = 0; i < sizeof titles / sizeof *titles; i++)
        if (FStrEq(map, titles[i][0])) return titles[i][1];
    return map;
}

/* 0F07D0: GameSession_ReadCvars - this console becomes a host; the settings come from the launch command line */
void GameSession_ReadCvars(GameSession *self)
{
    const char *from;
    if (self->m_keyRegistered) return;
    if (self->m_live) GameSession_HostLiveMatch(self);
    else {
        int keyError = XNetCreateKey(&self->m_sessionId, &self->m_sessionKey);
        int registerError = XNetRegisterKey(&self->m_sessionId, &self->m_sessionKey);
        if (keyError || registerError) {
            self->m_state = SESSION_LOST;
            if (keyError) GameSession_LogError(self, "XNetCreateKey", keyError);
            if (registerError) GameSession_LogError(self, "XNetRegisterKey", registerError);
            return;
        }
        WideCharToMultiByte_xb(0, 0, (const wchar16 *)g_ProfileState, -1, self->m_hostName, sizeof self->m_hostName, NULL, NULL);
    }
    lstrcpyW_xb(self->m_mapTitle, u"Random");
    self->m_keyRegistered = self->m_isHost = TRUE;
    from = strstr(g_pszLaunchCmd, "map");
    if (from) {
        char map[256], *to = map;
        const char *title;
        for (from += 4; *from && *from != ' ' && *from != '\n'; from++) *to++ = *from;
        *to = 0;
        title = Map_Title(map);
        MultiByteToWideChar(0, 0, title, strlen_(title), self->m_mapTitle, 12);
    }
    Stopwatch_Restart(&self->m_addressTimer);
    self->m_waitForAddress = TRUE;
}

/* 0F1270: GameSession_PollAddress - the host starts when the console has got its address */
void GameSession_PollAddress(GameSession *self)
{
    int status;
    if (self->m_haveAddress || !self->m_waitForAddress || CStopwatch_GetSeconds(&self->m_addressTimer) < ADDRESS_POLL_TIME) return;
    status = XNetGetTitleXnAddr(&self->m_address);
    CStopwatch_Start(&self->m_addressTimer);
    if (!status) return;
    self->m_haveAddress = TRUE;
    self->m_state = SESSION_ACTIVE;
    GameSession_StartVoice(self);
    if (self->m_streamSocket != SOCKET_NONE) listen_xb(self->m_streamSocket, 0x7FFFFFFF);
}

/* 0F1540: GameSession_ConnectSelected - asks the server for a place; when it was granted, restarts as a client */
void GameSession_ConnectSelected(GameSession *self)
{
    LaunchData launch;
    HostInfo host;
    CString map;
    UITable *table;
    char command[256];
    FILE *file;
    if (VECTOR_SIZE(&self->m_hosts) == 0) return;
    table = ServerBrowser_Table();
    host = self->m_hosts.begin[table->selection];
    if (!g_bReserveAnswered) {
        GameSession_JoinHost(FALSE, self, host, FALSE);
        return;
    }
    CString_FromWide(&map, table->rows.begin[table->selection].cells.begin[2].labels.begin);
    strcpy_(g_szNextMap, CString_Text(&map));
    unlink_xb("T:\\releasemap.txt");
    file = fopen("Z:\\releasemap.txt", "wb");
    sprintf(command, "+connect 0.0.0.0\n");
    fwrite(command, strlen_(command) + 1, 1, file);
    fclose(file);
    memset(&launch, 0, sizeof launch);
    launch.mode = LAUNCH_MODE_SYSTEM_LINK_CLIENT;
    launch.hasHost = TRUE;
    launch.hostNonce = host.nonce;
    launch.setting0 = host.settings & 1;
    launch.setting1 = host.settings & 2;
    launch.nonce = self->m_nonce;
    Sys_RelaunchGame(&launch);
    CString_Free(&map);
}

/* 0F1770: GameSession_F1770 - prepares the session of this program start */
void GameSession_F1770(int live, GameSession *self, int secure)
{
    if (self->m_keyRegistered) return;
    self->m_secure = (byte)secure;
    self->m_live = live;
    if (self->m_live) {
        const XUID_ *xuid = Live_SignedInXuid(&g_XOnline);
        if (xuid) self->m_xuid = *xuid;
    }
    self->vtbl->Init(self);
    self->m_hasReservation = TRUE;
    if (Launch_HasData()) {
        self->m_nonce = g_LaunchInfo.nonce;
        if ((g_LaunchInfo.mode == LAUNCH_MODE_SYSTEM_LINK_CLIENT || g_LaunchInfo.mode == LAUNCH_MODE_LIVE) && g_LaunchInfo.hasHost) {
            self->m_hostNonce = g_LaunchInfo.hostNonce;
            self->m_connectToHost = TRUE;
            self->m_hasReservation = g_LaunchInfo.hasReservation != 0;
        }
    }
    if (g_pszLaunchCmd && strstr(g_pszLaunchCmd, "+connect") && !strstr(g_pszLaunchCmd, "0.0.0.0")) {
        self->m_connectToHost = TRUE;
        self->m_hasReservation = FALSE;
    }
    GameSession_OpenSockets(&g_GameSession);
}
