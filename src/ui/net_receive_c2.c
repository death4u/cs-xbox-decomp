/* net_receive_c2.c - GameSession: receives the messages of net_messages_c2.c and does what they ask for (decompiled from default.xbe) */
#include "net_session_c2.h"
enum { HOSTS_MAX = 50, NAME_NOTICE = 2 };
enum { CLIENTS_MAX = 17 };
GameConnection *GameConnection_Construct(GameConnection *self);
void VoiceManager_Update(void *self);
GLOBAL(byte, g_553ED8[]);                          /* 553ED8: the voice manager of the menus */
const char *Xbox_GetMapPath(char *buffer, int size);
void Xbox_PlayMapAmbience(const char *map);
edict_t *PF_GetPlayerEdictByUserID(int userId);
CBasePlayer *GetClassPtr_CBasePlayer(entvars_t *pev);
int CL_PlayerIndexFromUserID(int userId);          /* 01C150 */
void SV_KickUserID(int userId);                    /* 05C5C0: "Quit" */
void Map_NameFromIndex(char *name, int index);     /* 05FA20 */
typedef struct { char m_x0[0x48]; int talking; } TalkerInfo;         /* the end of extra_player_info_t */
GLOBAL(float, g_flTalkTime[]);                     /* 576C28 */
GLOBAL(TalkerInfo, g_PlayerExtraInfo[]);           /* 57E978 */
typedef float (*GetClientTimeFn)(void);
GLOBAL(GetClientTimeFn, g_pfnGetClientTime);       /* 5431C0: cl_enginefunc_t */
GLOBAL(int, g_fClientSide);                        /* 7D6D4C */
#include "plat_clientside.h"   /* Vita: the server thread has its own copy */
GLOBAL(int, gmsgTextMsg);                          /* 5529EC */

static inline void SockAddr_InitRaw(SockAddr *self, unsigned address, unsigned short port)
{
    self->family = AF_INET_;
    self->port = port;
    self->address = address;
    self->zero[0] = self->zero[1] = 0;
}
static void NetPlayer_Init(NetPlayer *self, const NetPlayerInfo *info)
{
    self->info = *info;
    self->m_x50 = 0;
    self->player = NULL;
    self->headset = self->muted = self->mutedMe = FALSE;
    self->audible = TRUE;
    self->privateSlot = FALSE;
}
static GameConnection *GameSession_FindConnection(GameSession *self, const SockAddr *from)
{
    GameConnection *connection = self->m_connections.begin;
    while (connection != self->m_connections.end && connection->address.address != from->address) connection++;
    return connection;
}
static Reservation *GameSession_FindReservation(GameSession *self, const XNetId *nonce)
{
    for (Reservation *r = self->m_reservations.begin; r != self->m_reservations.end; r++)
        if (XNetId_Equal(&r->nonce, nonce)) return r;
    return NULL;
}
/* the same console is back: forget the old entry */
static void GameSession_ForgetAddress(GameSession *self, const XNetAddr *address)
{
    NetPlayer *player = self->m_players.begin;
    while (player < self->m_players.end && !XNetAddr_Equal(&player->info.address, address)) player++;
    if (player == self->m_players.end) return;
    for (player++; player != self->m_players.end; player++) player[-1] = *player;
    self->m_players.end--;
}
static int GameSession_HasRoom(const GameSession *self)
{
    int taken = GameSession_PlacesTaken(self);
    if (mp_dedicated_server.value == 0) taken++;       /* the player on the host */
    return taken < maxhumanplayers.value;
}

/* 0ED510: GameSession_ReceiveBroadcast */
int GameSession_ReceiveBroadcast(GameSession *self)
{
    NetMessage message;
    int size;
    if (self->m_broadcastSocket == SOCKET_NONE) return FALSE;
    NetMessage_Init(&message, 0);
    size = recv_xb(self->m_broadcastSocket, &message, sizeof message, 0);
    if (size <= 0) return FALSE;
    if (size == NetMessage_TotalSize(&message)) GameSession_HandleBroadcast(self, &message);
    return TRUE;
}

/* 0ED5B0: GameSession_ReceiveDirect */
int GameSession_ReceiveDirect(GameSession *self)
{
    NetMessage message;
    if (self->m_directSocket == SOCKET_NONE) return 0;
    NetMessage_Init(&message, 0);
    for (;;) {
        SockAddr from, sender;
        int fromSize = sizeof from;
        if (recvfrom_xb(self->m_directSocket, &message, sizeof message, 0, &from, &fromSize) <= 0) return 0;
        SockAddr_InitRaw(&sender, from.address, from.port);
        GameSession_HandleMessage(&message, &sender, self);
    }
}

static void NetReceiver_Read(NetReceiver *self, int socket, int wanted)
{
    int size = recv_xb(socket, (char *)&self->message + self->received, wanted - self->received, 0);
    if (size != -1) self->received += size;
    else WSAGetLastError_xb();
}

/* 0ED690: NetReceiver_Receive - collects a message from a stream.  TRUE: it is complete */
int NetReceiver_Receive(NetReceiver *self, int socket)
{
    enum { HEADER = sizeof self->message.size + sizeof self->message.type };
    if (self->received < HEADER) NetReceiver_Read(self, socket, HEADER);
    if (self->received >= HEADER && self->received < NetMessage_TotalSize(&self->message))
        NetReceiver_Read(self, socket, NetMessage_TotalSize(&self->message));
    return self->received >= HEADER && self->received == NetMessage_TotalSize(&self->message);
}

/* 0ED770: GameSession_ReceiveStreams */
int GameSession_ReceiveStreams(GameSession *self)
{
    SockAddr from;
    if (self->m_streamSocket == SOCKET_NONE) return 0;
    if (!self->m_isHost) {
        if (NetReceiver_Receive(&self->m_receiver, self->m_streamSocket)) {
            SockAddr_InitRaw(&from, self->m_hostAddress, htons_xb(PORT_STREAM));
            GameSession_HandleMessage(&self->m_receiver.message, &from, self);
            self->m_receiver.received = 0;
        }
        return 0;
    }
    for (;;) {
        GameConnection connection;
        int size = sizeof connection.address;
        GameConnection_Construct(&connection);
        connection.socket = accept_xb(self->m_streamSocket, &connection.address, &size);
        if (connection.socket == SOCKET_NONE) break;
        connection.nonce.low = connection.nonce.high = 0;
        connection.joined = connection.m_x18 = 0;
        ConnectionVector_PushBack(&self->m_connections, &connection);
    }
    for (GameConnection *connection = self->m_connections.begin; connection < self->m_connections.end; connection++) {
        if (!NetReceiver_Receive(&connection->receiver, connection->socket)) continue;
        SockAddr_InitRaw(&from, connection->address.address, connection->address.port);
        GameSession_HandleMessage(&connection->receiver.message, &from, self);
        connection->receiver.received = 0;
    }
    return 0;
}

/* 0ED920: GameSession_ReceiveJoinStream - while a second session is being asked */
int GameSession_ReceiveJoinStream(GameSession *self)
{
    SockAddr from;
    if (self->m_joiningFromGame && self->m_joinSocket != SOCKET_NONE && NetReceiver_Receive(&self->m_receiver, self->m_joinSocket)) {
        SockAddr_InitRaw(&from, self->m_joinHostAddress, htons_xb(PORT_STREAM));
        GameSession_HandleMessage(&self->m_receiver.message, &from, self);
        self->m_receiver.received = 0;
    }
    return 0;
}

/* 0ED9A0: GameSession_HandleBroadcast */
void GameSession_HandleBroadcast(GameSession *self, const NetMessage *message)
{
    switch (message->type) {
    case MSG_FIND_GAME: GameSession_OnFindGame(self, &message->find); break;
    case MSG_FOUND_GAME: GameSession_OnFoundGame(self, &message->found); break;
    }
}

/* 0ED9D0: GameSession_HandleMessage */
void GameSession_HandleMessage(const NetMessage *message, const SockAddr *from, GameSession *self)
{
    char map[260];
    switch (message->type) {
    case MSG_JOIN: GameSession_OnJoin(self, &message->join, from); break;
    case MSG_JOIN_APPROVED: GameSession_OnJoinApproved(self, &message->approved, from); break;
    case MSG_JOIN_DENIED: GameSession_OnJoinDenied(self); break;
    case MSG_PLAYER_JOINED: GameSession_OnPlayerJoined(self, &message->joined); break;
    case MSG_VOICE_STATE: GameSession_OnVoiceState(self, &message->state, from); break;
    case MSG_VOICE: GameSession_OnVoice(self, &message->voice, from); break;
    case MSG_PLAYER_STATE: GameSession_OnPlayerState(self, &message->state); break;
    case MSG_PLAYER_LEFT: GameSession_OnPlayerLeft(self, &message->left); break;
    case MSG_RESERVE_ANSWER: GameSession_OnReserveAnswer(self, &message->answer); break;
    case MSG_CHANGE_MAP: GameSession_OnChangeMap(&message->change, self); break;
    case MSG_HOST_QUIT: GameSession_OnHostQuit(); break;
    case MSG_LEAVING: GameSession_OnLeaving(self, &message->leaving); break;
    case MSG_MAP_VOTE: GameSession_OnMapVote((MsgMapVote *)&message->vote); break;
    case MSG_PLAYER_NAME: GameSession_OnPlayerName(message->name); break;
    case MSG_INTERMISSION: g_bIntermission = TRUE; break;
    case MSG_ROUND_START:
        VoiceManager_Update(g_553ED8);
        Xbox_PlayMapAmbience(Xbox_GetMapPath(map, sizeof map));
        break;
    }
}

/* the player is on a screen that waits for the answer: leave it */
static void ReserveRefused(void)
{
    g_ReserveResult = 2;
    if ((g_LiveMatchState == 2 && g_LiveMatchSubState == 6) || (g_LiveMatchState == 5 && g_LiveMatchSubState == 1)) ClientUI_Command("back");
}

/* 0EDC70: GameSession_OnReserveAnswer */
void GameSession_OnReserveAnswer(GameSession *self, const MsgReserveAnswer *answer)
{
    if (g_bReserveAnswered) return;
    CStopwatch_Stop(&self->m_connectTimer);
    if (answer->accepted) {
        g_LaunchSetting0 = answer->settings[0];
        g_LaunchSetting1 = answer->settings[1];
        g_bReserveAnswered = TRUE;
        if (self->m_joiningFromGame) {
            g_ReserveResult = 1;
            GameSession_CancelJoin(self);
        } else if (self->m_acceptOnly) g_ReserveResult = 1;
        else GameSession_ConnectSelected(self);
    } else if (self->m_joiningFromGame) {
        ReserveRefused();
        GameSession_CancelJoin(self);
        self->m_joinState = SESSION_FULL;
    } else {
        if (self->m_acceptOnly) ReserveRefused();
        GameSession_CancelConnect(self);
        self->m_state = SESSION_FULL;
        self->m_sessionId.low = self->m_sessionId.high = 0;
    }
}

/* 0EDD80: GameSession_OnFindGame - a full host keeps quiet */
void GameSession_OnFindGame(GameSession *self, const MsgFindGame *find)
{
    int taken;
    if (!self->m_isHost) return;
    taken = GameSession_PlacesTaken(self);
    if (GameSession_FindReservation(self, &find->nonce)) taken--;
    if (mp_dedicated_server.value == 0) taken++;
    if (taken != maxhumanplayers.value && find->version == (self->m_secure ? VERSION_SECURE : VERSION_INSECURE)) GameSession_SendFoundGame(&find->nonce, self);
}

/* 0EDE70: GameSession_OnFoundGame */
void GameSession_OnFoundGame(GameSession *self, const MsgFoundGame *found)
{
    HostInfo host;
    if (self->m_isHost || VECTOR_SIZE(&self->m_foundHosts) >= HOSTS_MAX || !XNetId_Equal(&found->to, &self->m_nonce)) return;
    host.nonce = found->nonce;
    host.sessionId = found->sessionId;
    host.sessionKey = found->sessionKey;
    host.address = found->address;
    lstrcpynW(host.mapTitle, found->mapTitle, 12);
    lstrcpyn_xb(host.hostName, found->hostName, 16);
    host.players = found->players;
    host.maxPlayers = found->maxPlayers;
    host.settings = found->settings;
    host.dedicated = found->dedicated;
    host.playerVoting = found->playerVoting;
    host.bots = found->bots;
    host.roundsLeft = found->roundsLeft;
    host.secondsLeft = found->secondsLeft;
    host.optionPreset = found->optionPreset;
    host.friendlyFire = found->friendlyFire;
    HostVector_PushBack(&self->m_foundHosts, &host);
}

/* 0EE2C0: GameSession_TakeSlot - Live counts places for everybody and places for friends */
byte GameSession_TakeSlot(GameSession *self, byte *isPrivate, int slotType)
{
    int ok;
    *isPrivate = FALSE;
    if (!self->m_live) return FALSE;
    ok = GameSession_HasRoom(self);
    if (slotType == SLOT_PUBLIC) ok = self->m_publicOpen > 0;
    else if (slotType == SLOT_PRIVATE || slotType == SLOT_FRIEND) *isPrivate = self->m_privateOpen > 0;
    if (!ok) return FALSE;
    if (*isPrivate) {
        self->m_privateOpen--;
        self->m_privateFilled++;
    } else {
        self->m_publicOpen--;
        self->m_publicFilled++;
    }
    return TRUE;
}

/* 0EDFC0: GameSession_OnReserve - a console asks for a place before it leaves the game that it is in */
void GameSession_OnReserve(GameSession *self, const MsgJoin *join, const SockAddr *from)
{
    NetMessage message;
    GameConnection *connection = GameSession_FindConnection(self, from);
    Reservation *old, *next;
    byte isPrivate = FALSE;
    int accepted;
    NetMessage_Init(&message, MSG_RESERVE_ANSWER);
    old = GameSession_FindReservation(self, &join->nonce);
    if (old) {
        if (self->m_live) GameSession_FreeSlot(self, old->privateSlot);
        ReservationVector_Erase(&self->m_reservations, &next, old);
    }
    accepted = GameSession_HasRoom(self);
    if (self->m_live && accepted) accepted = GameSession_TakeSlot(self, &isPrivate, join->slotType);
    message.answer.accepted = accepted;
    if (accepted) {
        Reservation place;
        message.answer.settings[0] = g_LaunchSetting0;
        message.answer.settings[1] = g_LaunchSetting1;
        place.nonce = join->nonce;
        place.time = GetTickCount();
        place.privateSlot = isPrivate;
        ReservationVector_PushBack(&self->m_reservations, &place);
    }
    GameSession_Send(from, &message, self, TRUE, FALSE);
    if (connection != self->m_connections.end) {
        closesocket_xb(connection->socket);
        connection->joined = FALSE;
        ConnectionVector_Erase(&self->m_connections, &connection, connection);
    }
}

/* 0EE3A0: GameSession_OnJoin */
void GameSession_OnJoin(GameSession *self, const MsgJoin *join, const SockAddr *from)
{
    GameConnection *connection;
    Reservation *reservation, *next;
    byte isPrivate = FALSE, status[4];
    int accepted;
    XNetAddr address;
    NetPlayerInfo info;
    NetPlayer player;
    if (join->reserveOnly) {
        GameSession_OnReserve(self, join, from);
        return;
    }
    connection = GameSession_FindConnection(self, from);
    reservation = GameSession_FindReservation(self, &join->nonce);
    if (reservation) {
        isPrivate = reservation->privateSlot;
        ReservationVector_Erase(&self->m_reservations, &next, reservation);
    }
    if (join->hasReservation && !reservation) {
        GameSession_SendJoinDenied(self, from, DENIED_NO_RESERVATION);
        return;
    }
    accepted = GameSession_HasRoom(self);
    if (self->m_live && accepted && !join->hasReservation) accepted = GameSession_TakeSlot(self, &isPrivate, join->slotType);
    if (!accepted) {
        GameSession_SendJoinDenied(self, from, DENIED_FULL);
        closesocket_xb(connection->socket);
        ConnectionVector_Erase(&self->m_connections, &connection, connection);
        return;
    }
    if (XNetInAddrToXnAddr(from->address, &address, &self->m_sessionId) == -1) {
        GameSession_LogError(self, "XNetInAddrToXnAddr", -1);
        return;
    }
    info.userId = -1;
    info.address = address;
    lstrcpyn_xb(info.name, join->name, 16);
    GameSession_ForgetAddress(self, &address);
    info.id = g_nextPlayerId++;
    if (info.id == 0) info.id = g_nextPlayerId++;            /* 0 is the host */
    info.pad = join->pad;
    info.team = 0;
    info.dead = 2;
    info.online = join->online;
    info.talker = 0;
    if (self->m_live) info.xuid = join->xuid;
    else {
        info.xuid.qwUserIDLow = info.id;
        info.xuid.qwUserIDHigh = info.xuid.dwUserFlags = 0;
    }
    GameSession_SendPlayerJoined(self, &info);
    GameSession_SendJoinApproved(self, from, info.id, LocalPlayer_UserId());
    connection->joined = TRUE;
    NetPlayer_Init(&player, &info);
    player.address = from->address;
    player.privateSlot = isPrivate;
    if (self->m_headset) GameSession_SendVoiceState(self, VOICE_HEADSET_IN, &player, (byte)g_iActiveGamepad, info.pad);
    NetPlayerVector_PushBack(&self->m_players, &player);
    GameSession_RegisterTalker(self, &player.info);
    GameSession_UpdateSlots(self);
    XHVEngine_GetLocalTalkerStatus(self->m_voiceEngine, g_iActiveGamepad, status);
    if (self->m_live) GameSession_ApplyMuteList(self);
}

/* 0EE820: GameSession_OnJoinApproved */
void GameSession_OnJoinApproved(GameSession *self, const MsgJoinApproved *approved, const SockAddr *from)
{
    NetPlayer player;
    if (self->m_isHost) return;
    self->m_hasReservation = FALSE;
    if (!self->m_talkerRegistered) {
        XHVEngine_RegisterLocalTalker(self->m_voiceEngine, (unsigned short)g_iActiveGamepad);
        XHVEngine_SetProcessingMode(self->m_voiceEngine, (unsigned short)g_iActiveGamepad, XHV_INACTIVE_MODE);
        self->m_voiceChatMode = FALSE;
        self->m_talkerRegistered = TRUE;
    }
    NetPlayer_Init(&player, &approved->host);
    player.address = from->address;
    player.info.id = 0;
    g_HostTeamPreference = approved->teamPreference;
    g_bIntermission = approved->intermission != 0;
    g_bJoinApproved = TRUE;
    memcpy(g_MapVotes, approved->mapVotes, NET_MAPS);
    self->m_playerId = approved->host.id;
    self->m_x0C84 = -1;
    if (!self->m_live) {
        self->m_xuid.qwUserIDLow = self->m_playerId;
        self->m_xuid.qwUserIDHigh = self->m_xuid.dwUserFlags = 0;
    }
    NetPlayerVector_PushBack(&self->m_players, &player);
    if (self->m_live) {
        lstrcpynW(self->m_mapTitle, approved->mapTitle, 12);
        lstrcpyn_xb(self->m_hostName, approved->hostName, 16);
        self->m_dedicated = approved->dedicated != 0;
        self->m_playerVoting = approved->playerVoting != 0;
        self->m_ranked = approved->ranked != 0;
    }
    GameSession_RegisterTalker(self, &player.info);
    for (int i = 0; i < approved->playerCount; i++) {
        NetPlayer_Init(&player, &approved->player[i]);
        if (XNetXnAddrToInAddr(&player.info.address, &self->m_sessionId, &player.address) == -1) {
            GameSession_LogError(self, "XNetXnAddrToInAddr", -1);
            continue;
        }
        player.headset = TRUE;
        NetPlayerVector_PushBack(&self->m_players, &player);
        GameSession_RegisterTalker(self, &player.info);
    }
    self->m_state = SESSION_ACTIVE;
    GameSession_StartVoice(self);
    if (self->m_live) GameSession_ApplyMuteList(self);
    if (self->m_live) {
        byte yes = TRUE, joinable = approved->openSlots != 0;
        Live_SetPresence(&joinable, &yes, &yes, NULL, &g_XOnline, Live_SignedInUserIndex(&g_XOnline), &self->m_sessionId);
    }
    GameSession_UpdateVoices(self);
}

/* 0EEC30: GameSession_OnJoinDenied */
void GameSession_OnJoinDenied(GameSession *self)
{
    if (self->m_isHost) return;
    self->m_state = SESSION_FULL;
    g_bReserveAnswered = FALSE;
}

/* 0EEC50: GameSession_OnPlayerJoined */
void GameSession_OnPlayerJoined(GameSession *self, const MsgPlayerJoined *joined)
{
    NetPlayer player;
    byte status[4];
    NetPlayer_Init(&player, &joined->player);
    if (XNetXnAddrToInAddr(&player.info.address, &self->m_sessionId, &player.address) == -1) {
        GameSession_LogError(self, "XNetXnAddrToInAddr", -1);
        return;
    }
    GameSession_ForgetAddress(self, &player.info.address);
    player.headset = TRUE;
    NetPlayerVector_PushBack(&self->m_players, &player);
    GameSession_RegisterTalker(self, &player.info);
    XHVEngine_GetLocalTalkerStatus(self->m_voiceEngine, g_iActiveGamepad, status);
    if (self->m_live) GameSession_ApplyMuteList(self);
    if (self->m_live) {
        g_bPresenceJoinable = joined->openSlots;
        Live_SendPresence(&g_XOnline, Live_SignedInUserIndex(&g_XOnline));
    }
    GameSession_UpdateVoices(self);
}

/* 0EEE40: GameSession_OnVoiceState - the host passes it on */
void GameSession_OnVoiceState(GameSession *self, const MsgPlayerState *state, const SockAddr *from)
{
    NetMessage message;
    SockAddr to;
    NetPlayer *player;
    int kind = state->flags >> 4;
    if (!self->m_voiceEngine) return;
    if (kind == VOICE_ROUND_ENDED) {
        self->m_dead = 0;
        for (player = self->m_players.begin; player < self->m_players.end; player++) player->info.dead = 0;
        self->m_deadTeamOnly = FALSE;
        GameSession_UpdateVoices(self);
        return;
    }
    if (kind == VOICE_DEAD_TEAM_ONLY) {
        self->m_deadTeamOnly = TRUE;
        GameSession_UpdateVoices(self);
        return;
    }
    for (player = self->m_players.begin; player < self->m_players.end; player++)
        if (player->info.id == state->id) break;
    if (player >= self->m_players.end) return;
    if (kind == VOICE_USER_ID) {
        player->info.userId = state->userId;
        return;
    }
    if (state->userId == -1 || state->userId == self->m_playerId) {
        switch (kind) {
        case VOICE_HEADSET_IN: player->headset = TRUE; break;
        case VOICE_HEADSET_OUT: player->headset = FALSE; break;
        case VOICE_MUTED: player->mutedMe = TRUE; break;
        case VOICE_UNMUTED: player->mutedMe = FALSE; break;
        case VOICE_ONLINE: player->info.online = TRUE; break;
        case VOICE_OFFLINE: player->info.online = FALSE; break;
        }
        GameSession_UpdateVoices(self);
    }
    if (!self->m_isHost) return;
    NetMessage_Init(&message, MSG_VOICE_STATE);
    message.state = *state;
    if (state->userId == -1) {
        for (GameConnection *connection = self->m_connections.begin; connection < self->m_connections.end; connection++) {
            if (connection->address.address == from->address) continue;
            SockAddr_InitRaw(&to, connection->address.address, connection->address.port);
            GameSession_Send(&to, &message, self, TRUE, FALSE);
        }
    } else if (state->userId != self->m_playerId) {
        for (player = self->m_players.begin; player < self->m_players.end; player++)
            if (player->info.id == state->userId) GameSession_Send(SockAddr_Set(&to, &player->address, PORT_STREAM), &message, self, TRUE, FALSE);
    }
}

/* 0EF130: GameSession_OnVoice - and the sign over the head of the player who talks */
void GameSession_OnVoice(GameSession *self, const MsgVoice *voice, const SockAddr *from)
{
    NetPlayer *player;
    int index = 0;
    if (!self->m_voiceEngine) return;
    for (player = self->m_players.begin; player != self->m_players.end; player++)
        if (player->address == from->address) break;
    if (self->m_isHost) {
        edict_t *ed = PF_GetPlayerEdictByUserID(player->info.userId);
        CBasePlayer *pPlayer = ed ? GetClassPtr_CBasePlayer(&ed->v) : NULL;
        if (pPlayer) index = g_engfuncs.pfnIndexOfEdict(ENT(pPlayer->pev));
    } else index = CL_PlayerIndexFromUserID(player->info.userId);
    if (index > 0 && index <= CLIENTS_MAX) {
        g_flTalkTime[index] = g_pfnGetClientTime();
        g_PlayerExtraInfo[index].talking = TRUE;
    }
    for (int i = 0; i < voice->count; i++) XHVEngine_SubmitIncomingVoice(self->m_voiceEngine, player->info.xuid, voice->packet[i], NET_VOICE_PACKET);
}

/* 0EF220: GameSession_OnPlayerLeft */
void GameSession_OnPlayerLeft(GameSession *self, const MsgPlayerLeft *left)
{
    if (!self->m_voiceEngine) return;
    GameSession_RemovePlayer(self, left->id);
    if (self->m_live) {
        g_bPresenceJoinable = left->openSlots;
        Live_SendPresence(&g_XOnline, Live_SignedInUserIndex(&g_XOnline));
    }
    if (left->kicked == 1 && left->id == self->m_playerId) SessionScreen_HostKicked();
    GameSession_UpdateVoices(self);
}

/* 0EF2E0: GameSession_OnChangeMap */
void GameSession_OnChangeMap(const MsgChangeMap *change, GameSession *self)
{
    LaunchData launch;
    SessionScreen_HostChangeMap(change->isNewMap != 0);
    Xbox_StatsFlush(TRUE);
    Sleep_xb(change->isNewMap ? 4000 : 2000);
    if (self->m_live) {
        Live_LeaveForNextMap();
        return;
    }
    memset(&launch, 0, sizeof launch);
    if (Launch_HasData()) launch = g_LaunchInfo;
    Map_NameFromIndex(g_szLaunchMap, change->map);
    Sys_RelaunchGame(&launch);
}

/* 0EF3C0: GameSession_OnHostQuit */
void GameSession_OnHostQuit(void)
{
    SessionScreen_HostQuitting();
    Xbox_StatsFlush(TRUE);
    Sleep_xb(2000);
    XUI_SystemLinkEndSession();
}

/* 0EF3E0: GameSession_OnLeaving */
void GameSession_OnLeaving(GameSession *self, const byte *id)
{
    for (NetPlayer *player = self->m_players.begin; player != self->m_players.end; player++) {
        if (player->info.id == *id) {
            SV_KickUserID(player->info.userId);
            return;
        }
    }
}

/* the maps 10 and 14 are missing in the lists of consoles without the downloaded contents 1 and 0; the votes count from 1 */
static void MapVote_SkipMap(byte *vote, int map) { if (*vote >= map) --*vote; }

/* 0EF410: GameSession_OnMapVote */
void GameSession_OnMapVote(MsgMapVote *vote)
{
    UITable *table = UI_FindDialog("PlayerMapVoting")->table;
    int all = g_LaunchSetting0 && g_LaunchSetting1;
    if (!all && UITable_RowCount(table) != NET_MAPS) {
        if (!g_LaunchSetting0) {
            MapVote_SkipMap(&vote->vote, 14);
            MapVote_SkipMap(&vote->oldVote, 14);
        }
        if (!g_LaunchSetting1) {
            MapVote_SkipMap(&vote->vote, 10);
            MapVote_SkipMap(&vote->oldVote, 10);
        }
    }
    if (vote->vote > 0) {                              /* the second cell of a row shows its number of votes */
        UICell *votes = &table->rows.begin[vote->vote - 1].cells.begin[1];
        if (votes->choice < NET_PLAYERS) votes->choice++;
    }
    if (vote->oldVote > 0) {
        UICell *votes = &table->rows.begin[vote->oldVote - 1].cells.begin[1];
        if (votes->choice > 0) votes->choice--;
    }
}

/* 0EF500: GameSession_OnPlayerName */
void GameSession_OnPlayerName(const char *name)
{
    if (g_fClientSide) return;
    MESSAGE_BEGIN(2, gmsgTextMsg, NULL, NULL);
    WRITE_BYTE(NAME_NOTICE);
    WRITE_STRING("#Game_someone_new_is_here");
    if (name) WRITE_STRING(name);
    MESSAGE_END();
}

/* 0EF550: GameSession_OnPlayerState */
void GameSession_OnPlayerState(GameSession *self, const MsgPlayerState *state)
{
    int team = state->flags & 15, dead = state->flags >> 4;
    NetPlayer *player = self->m_players.begin;
    while (player != self->m_players.end && player->info.id != state->id) player++;
    if (player != self->m_players.end) {
        player->info.team = team;
        player->info.dead = dead;
        player->info.userId = state->userId;
    } else if (state->id == self->m_playerId) {
        self->m_team = team;
        self->m_dead = dead;
    }
    GameSession_UpdateVoices(self);
}
