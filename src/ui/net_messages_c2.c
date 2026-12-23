/* net_messages_c2.c - GameSession: the messages that Xbox consoles send each other beside the game's own traffic (decompiled from default.xbe) */
#include "net_session_c2.h"
enum { MESSAGE_REPEATS = 5, MESSAGE_REPEAT_TIME = 100 };      /* before the console leaves */
int Map_IndexFromName(const char *name);                      /* 05F830 */
GLOBAL(int, g_nRoundsPlayed);                                 /* 552ACC */
GLOBAL(int, g_iRoundSecondsLeft);                             /* 37CA88 */
GLOBAL(int, g_bSkipVoiceBlock);                               /* 3A4028 */

/* 0E88B0: NetMessage_BaseSize - without voice packets.  (An unknown type gave a debug text "VOICE ERROR" that went nowhere.) */
int NetMessage_BaseSize(const NetMessage *self)
{
    switch (self->type) {
    case MSG_FIND_GAME: return sizeof self->type + sizeof self->find;
    case MSG_FOUND_GAME: return sizeof self->type + sizeof self->found;
    case MSG_JOIN: return sizeof self->type + sizeof self->join;
    case MSG_JOIN_APPROVED: return sizeof self->type + sizeof self->approved;
    case MSG_PLAYER_JOINED: return sizeof self->type + sizeof self->joined;
    case MSG_VOICE_STATE: case MSG_PLAYER_STATE: return sizeof self->type + sizeof self->state;
    case MSG_PLAYER_LEFT: return sizeof self->type + sizeof self->left;
    case MSG_RESERVE_ANSWER: return sizeof self->type + sizeof self->answer;
    case MSG_CHANGE_MAP: return sizeof self->type + sizeof self->change;
    case MSG_MAP_VOTE: return sizeof self->type + sizeof self->vote;
    case MSG_PLAYER_NAME: return sizeof self->type + sizeof self->name;
    case MSG_JOIN_DENIED: case MSG_VOICE: case MSG_HOST_QUIT: case MSG_LEAVING: case MSG_INTERMISSION: case MSG_ROUND_START: return sizeof self->type + 1;
    default: return 0;
    }
}

/* 0E8A20: NetMessage_VoiceSize */
int NetMessage_VoiceSize(const NetMessage *self) { return self->type == MSG_VOICE ? self->voice.count * NET_VOICE_PACKET : 0; }

/* 0E8AC0: NetReceiver_Construct */
NetReceiver *NetReceiver_Construct(NetReceiver *self)
{
    NetMessage_Init(&self->message, 0);
    self->received = 0;
    return self;
}

/* 0ED910: GameConnection_Construct */
GameConnection *GameConnection_Construct(GameConnection *self)
{
    NetReceiver_Construct(&self->receiver);
    return self;
}

static inline void SockAddr_Init(SockAddr *self, unsigned address, int port)
{
    self->zero[0] = self->zero[1] = 0;
    self->family = AF_INET_;
    self->address = address;
    self->port = htons_xb(port);
}

static int NetPlayer_SendTo(GameSession *self, const NetPlayer *player, const NetMessage *message)
{
    SockAddr to;
    SockAddr_Init(&to, player->address, PORT_DIRECT);
    return sendto_xb(self->m_directSocket, message, NetMessage_TotalSize(message), 0, &to, sizeof to);
}

/* 0ED270: GameSession_Send - to one console or (NULL) to all.  Reliable messages take the streams, which end at the host; the others go
 * straight to the consoles of the players, onlyAudible: to those who may hear this player.  Returns the number of bytes. */
int GameSession_Send(const SockAddr *to, const NetMessage *message, GameSession *self, int reliable, int onlyAudible)
{
    int total = 0;
    if (reliable) {
        if (!self->m_isHost) {
            if (self->m_streamSocket == SOCKET_NONE) return 0;
            return send_xb(self->m_streamSocket, message, NetMessage_TotalSize(message), 0);
        }
        if (to) {
            GameConnection *connection;
            ConnectionRange_FindAddress(&connection, self->m_connections.begin, self->m_connections.end, to->address);
            return send_xb(connection->socket, message, NetMessage_TotalSize(message), 0);
        }
        for (GameConnection *connection = self->m_connections.begin; connection < self->m_connections.end; connection++)
            if (connection->joined) total += send_xb(connection->socket, message, NetMessage_TotalSize(message), 0);
        return total;
    }
    if (to) return sendto_xb(self->m_directSocket, message, NetMessage_TotalSize(message), 0, to, sizeof *to);
    for (NetPlayer *player = self->m_players.begin; player != self->m_players.end; player++) {
        if (onlyAudible) {
            if (!player->audible) continue;
            if (!player->info.talker) player->info.talker = XHVEngine_RegisterRemoteTalker(self->m_voiceEngine, player->info.xuid) >= 0;
        }
        total += NetPlayer_SendTo(self, player, message);
    }
    return total;
}

/* the player's name: the gamertag, or the name of the profile when not on Live.  FALSE: nobody is signed in */
static int GameSession_GetPlayerName(const GameSession *self, char *name)
{
    if (self->m_live) {
        const char *gamertag = Live_FindSignedInUser(&g_XOnline);
        if (!gamertag) return FALSE;
        lstrcpyn_xb(name, gamertag, 16);
    } else WideCharToMultiByte_xb(0, 0, (const wchar16 *)g_ProfileState, -1, name, 16, NULL, NULL);
    return TRUE;
}
static inline int GameSession_HasOpenSlots(const GameSession *self) { return self->m_publicOpen > 0 || self->m_privateOpen > 0; }
static inline int GameSession_Broadcast(GameSession *self, const NetMessage *message)
{
    SockAddr to;
    SockAddr_Init(&to, INADDR_BROADCAST_, PORT_BROADCAST);
    return sendto_xb(self->m_broadcastSocket, message, NetMessage_TotalSize(message), 0, &to, sizeof to);
}

/* 0EBDF0: GameSession_SendFindGame */
void GameSession_SendFindGame(GameSession *self)
{
    NetMessage message;
    NetMessage_Init(&message, MSG_FIND_GAME);
    message.find.nonce = self->m_nonce;
    message.find.version = self->m_secure ? VERSION_SECURE : VERSION_INSECURE;
    GameSession_Broadcast(self, &message);
}

/* 0EBEE0: GameSession_SendFoundGame - the host answers a console that looks for games */
void GameSession_SendFoundGame(const XNetId *to, GameSession *self)
{
    NetMessage message;
    MsgFoundGame *found = &message.found;
    int reserved = FALSE;
    NetMessage_Init(&message, MSG_FOUND_GAME);
    found->to = *to;
    GameSession_WaitForAddress();
    found->nonce = self->m_nonce;
    found->sessionId = self->m_sessionId;
    found->sessionKey = self->m_sessionKey;
    found->address = self->m_address;
    for (Reservation *r = self->m_reservations.begin; r != self->m_reservations.end && !reserved; r++) reserved = XNetId_Equal(&r->nonce, to);
    found->players = GameSession_PlacesTaken(self);
    if (reserved) found->players--;                      /* do not count the place that is kept for the one who asks */
    if (mp_dedicated_server.value == 0) found->players++;
    found->maxPlayers = (int)maxhumanplayers.value;
    found->dedicated = mp_dedicated_server.value > 0;
    found->playerVoting = mp_player_voting.value > 0;
    found->bots = cv_bot_quota.value > 0 || cv_bot_quota_match.value > 0;
    found->settings = 0;
    if (g_LaunchSetting0) found->settings = 1;
    if (g_LaunchSetting1) found->settings |= 2;
    found->roundsLeft = cv_mp_maxrounds.value > 0 ? (int)cv_mp_maxrounds.value - g_nRoundsPlayed : 255;
    found->secondsLeft = g_iRoundSecondsLeft;
    found->optionPreset = (int)cv_mp_match_option_preset.value;
    found->friendlyFire = (int)cv_mp_friendlyfire.value;
    lstrcpynW_xb(found->mapTitle, self->m_mapTitle, 12);
    if (!GameSession_GetPlayerName(self, found->hostName)) return;
    GameSession_Broadcast(self, &message);
}

/* to the host: over the stream of the game, or over the second one that is opened for a game that a friend is in */
static void GameSession_SendToHost(GameSession *self, const SockAddr *to, const NetMessage *message)
{
    if (!self->m_joiningFromGame) GameSession_Send(to, message, self, TRUE, FALSE);
    else if (self->m_joinSocket != SOCKET_NONE) send_xb(self->m_joinSocket, message, NetMessage_TotalSize(message), 0);
}

/* 0EC270: GameSession_SendJoin */
void GameSession_SendJoin(GameSession *self, const SockAddr *to)
{
    NetMessage message;
    NetMessage_Init(&message, MSG_JOIN);
    message.join.slotType = g_SlotType;
    message.join.nonce = self->m_nonce;
    message.join.hasReservation = self->m_hasReservation;
    message.join.reserveOnly = FALSE;
    message.join.online = self->m_online;
    if (!GameSession_GetPlayerName(self, message.join.name)) return;
    message.join.pad = g_iActiveGamepad;
    message.join.xuid = self->m_xuid;
    GameSession_SendToHost(self, to, &message);
}

/* 0EC3A0: GameSession_SendReserve - asks the host to keep a place */
void GameSession_SendReserve(GameSession *self, const SockAddr *to)
{
    NetMessage message;
    if (g_bReserveAsked) return;
    NetMessage_Init(&message, MSG_JOIN);
    message.join.reserveOnly = TRUE;
    message.join.pad = g_iActiveGamepad;
    message.join.slotType = g_SlotType;
    if (!GameSession_GetPlayerName(self, message.join.name)) return;
    message.join.xuid = self->m_xuid;
    message.join.nonce = self->m_nonce;
    GameSession_SendToHost(self, to, &message);
    g_bReserveAsked = TRUE;
}

/* 0EC4D0: GameSession_SendJoinApproved - everything about the session for a new player */
void GameSession_SendJoinApproved(GameSession *self, const SockAddr *to, int playerId, int hostUserId)
{
    NetMessage message;
    MsgJoinApproved *approved = &message.approved;
    const char *gamertag;
    NetMessage_Init(&message, MSG_JOIN_APPROVED);
    if (!GameSession_GetPlayerName(self, approved->host.name)) return;
    memset(&approved->host.address, 0, sizeof approved->host.address);
    approved->host.xuid = self->m_xuid;
    approved->host.id = playerId;                        /* the number of the new player */
    approved->host.userId = hostUserId;
    approved->host.pad = g_iActiveGamepad;
    approved->host.team = self->m_team;
    approved->host.dead = self->m_dead;
    approved->playerCount = VECTOR_SIZE(&self->m_players);
    approved->maxPlayers = (int)maxhumanplayers.value;
    approved->teamPreference = (int)teampreference.value;
    approved->intermission = cl_intermission != 0;
    for (int i = 0; i < NET_MAPS; i++) approved->mapVotes[i] = g_pGameRules ? g_pGameRules->m_iMapVotes[i] : 0;
    lstrcpynW_xb(approved->mapTitle, self->m_mapTitle, 12);
    gamertag = Live_FindSignedInUser(&g_XOnline);
    if (gamertag) lstrcpyn_xb(approved->hostName, gamertag, 16);
    approved->openSlots = GameSession_HasOpenSlots(self);
    approved->playerVoting = g_bMatchRegistered && g_MatchAttributes[MATCH_PLAYER_VOTING].value != 0;
    approved->dedicated = g_bLiveHost && g_MatchAttributes[MATCH_DEDICATED].value != 0;
    approved->ranked = g_bMatchRegistered && g_MatchAttributes[MATCH_GAME_TYPE].value == 1;
    for (int i = 0; self->m_players.begin + i != self->m_players.end; i++) approved->player[i] = self->m_players.begin[i].info;
    GameSession_Send(to, &message, self, TRUE, FALSE);
}

/* 0EC770: GameSession_SendJoinDenied */
void GameSession_SendJoinDenied(GameSession *self, const SockAddr *to, int reason)
{
    NetMessage message;
    NetMessage_Init(&message, MSG_JOIN_DENIED);
    message.denied.reason = reason;
    GameSession_Send(to, &message, self, TRUE, FALSE);
}

/* 0EC7C0: GameSession_SendPlayerJoined */
void GameSession_SendPlayerJoined(GameSession *self, const NetPlayerInfo *player)
{
    NetMessage message;
    NetMessage_Init(&message, MSG_PLAYER_JOINED);
    message.joined.openSlots = GameSession_HasOpenSlots(self);
    message.joined.player = *player;
    GameSession_Send(NULL, &message, self, TRUE, FALSE);
}

/* 0E9FA0: NetGame_SendRoundStart */
void NetGame_SendRoundStart(GameSession *self)
{
    NetMessage message;
    NetMessage_Init(&message, MSG_ROUND_START);
    GameSession_Send(NULL, &message, self, TRUE, FALSE);
}

/* 0EC830: NetGame_SendRoundEnd - everybody is alive again */
void NetGame_SendRoundEnd(GameSession *self)
{
    NetMessage message;
    if (!self->m_voiceEngine) return;
    NetMessage_Init(&message, MSG_VOICE_STATE);
    message.state.id = self->m_playerId;
    message.state.flags = VOICE_ROUND_ENDED << 4;
    GameSession_Send(NULL, &message, self, TRUE, FALSE);
    self->m_dead = 0;
    for (NetPlayer *player = self->m_players.begin; player != self->m_players.end; player++) player->info.dead = 0;
    GameSession_UpdateVoices(self);
}

/* 0EC8B0: GameSession_SendOpenVoice - so many are dead that only the teams matter for who hears whom */
void GameSession_SendOpenVoice(GameSession *self)
{
    NetMessage message;
    if (!self->m_voiceEngine) return;
    NetMessage_Init(&message, MSG_VOICE_STATE);
    message.state.id = self->m_playerId;
    message.state.flags = VOICE_OPEN_TO_ALL << 4;
    GameSession_Send(NULL, &message, self, TRUE, FALSE);
    GameSession_UpdateVoices(self);
}

/* 0EC910: GameSession_PlayerSpawned - tells the number that a player got in the game */
void GameSession_PlayerSpawned(GameSession *self, int userId)
{
    NetMessage message;
    if (!self->m_voiceEngine) return;
    NetMessage_Init(&message, MSG_VOICE_STATE);
    message.state.flags = VOICE_USER_ID << 4;
    for (NetPlayer *player = self->m_players.begin; player != self->m_players.end; player++) {
        if (player->info.userId == userId) {
            message.state.id = player->info.id;
            message.state.userId = userId;
        }
    }
    GameSession_Send(NULL, &message, self, TRUE, FALSE);
}

/* 0EC980: GameSession_SendPlayerLeft */
void GameSession_SendPlayerLeft(GameSession *self, int id, int kicked)
{
    NetMessage message;
    NetMessage_Init(&message, MSG_PLAYER_LEFT);
    message.left.id = id;
    message.left.kicked = kicked != 0;
    message.left.openSlots = GameSession_HasOpenSlots(self);
    GameSession_Send(NULL, &message, self, TRUE, FALSE);
}

/* the results are written before the console restarts, unless this is a dedicated Live server */
static inline void Session_SaveStats(void)
{
    if (!g_bLiveHost || g_MatchAttributes[MATCH_DEDICATED].value == 0) Xbox_StatsFlush(TRUE);
}

/* 0ECA00: NetGame_ChangeMap - every map starts in a fresh program */
void NetGame_ChangeMap(GameSession *self, int isNewMap, const char *map)
{
    LaunchData launch;
    for (int i = 0; i < MESSAGE_REPEATS; i++) {
        NetMessage message;
        NetMessage_Init(&message, MSG_CHANGE_MAP);
        message.change.map = Map_IndexFromName(map);
        message.change.isNewMap = isNewMap;
        GameSession_Send(NULL, &message, self, TRUE, FALSE);
        Sleep_xb(MESSAGE_REPEAT_TIME);
    }
    Session_SaveStats();
    memset(&launch, 0, sizeof launch);
    if (Launch_HasData()) launch = g_LaunchInfo;
    launch.oldSessionId = self->m_sessionId;
    strcpy_(g_szNextMap, map);
    Sys_RelaunchGame(&launch);
}

/* 0ECB10: GameSession_SendHostQuit */
void GameSession_SendHostQuit(GameSession *self, int endSession)
{
    if (!g_GameSession.m_isHost) return;
    for (int i = 0; i < MESSAGE_REPEATS; i++) {
        NetMessage message;
        NetMessage_Init(&message, MSG_HOST_QUIT);
        message.raw[0] = 1;
        GameSession_Send(NULL, &message, self, TRUE, FALSE);
        Sleep_xb(MESSAGE_REPEAT_TIME);
    }
    Session_SaveStats();
    if ((byte)endSession) XUI_SystemLinkEndSession();
}

/* 0ECBA0: GameSession_SendLeaving */
void GameSession_SendLeaving(GameSession *self)
{
    for (int i = 0; i < MESSAGE_REPEATS; i++) {
        NetMessage message;
        SockAddr *to;
        NetMessage_Init(&message, MSG_LEAVING);
        message.leaving = self->m_playerId;
        to = malloc(sizeof *to);
        if (to) SockAddr_Init(to, self->m_joiningFromGame ? self->m_joinHostAddress : self->m_hostAddress, PORT_DIRECT);
        GameSession_Send(to, &message, self, TRUE, FALSE);
        if (to) free(to);
        Sleep_xb(MESSAGE_REPEAT_TIME);
    }
    XUI_SystemLinkEndSession();
}

/* 0ECCE0: NetGame_SendMapVote */
void NetGame_SendMapVote(GameSession *self, int iVote, int iOldVote)
{
    NetMessage message;
    NetMessage_Init(&message, MSG_MAP_VOTE);
    message.vote.vote = iVote;
    message.vote.oldVote = iOldVote;
    GameSession_Send(NULL, &message, self, TRUE, FALSE);
}

/* 0ECD40: GameSession_SendPlayerName */
void GameSession_SendPlayerName(GameSession *self, const char *name)
{
    NetMessage message;
    if (self->m_isHost) return;
    NetMessage_Init(&message, MSG_PLAYER_NAME);
    strcpy_(message.name, name);
    GameSession_Send(NULL, &message, self, TRUE, FALSE);
}

/* 0ECDA0: GameSession_SendPlayerState - team and health decide who hears whom */
void GameSession_SendPlayerState(GameSession *self, int userId, int team, int deadflag)
{
    NetMessage message;
    NetMessage_Init(&message, MSG_PLAYER_STATE);
    for (NetPlayer *player = self->m_players.begin; player != self->m_players.end; player++) {
        if (player->info.userId != userId) continue;
        message.state.id = player->info.id;
        message.state.userId = userId;
        message.state.flags = (team & 15) | deadflag << 4;
        player->info.team = team;
        player->info.dead = deadflag;
        GameSession_Send(NULL, &message, self, TRUE, FALSE);
        break;
    }
    if (self->m_isHost && LocalPlayer_UserId() == userId) {
        self->m_team = team;
        self->m_dead = deadflag;
        message.state.id = 0;
        message.state.userId = userId;
        message.state.flags = (team & 15) | deadflag << 4;
        GameSession_Send(NULL, &message, self, TRUE, FALSE);
    }
    GameSession_UpdateVoices(self);
}

/* 0ECF10: GameSession_SendVoiceState - about this player, to one player or (NULL) all; playerPad: the controller of the player who is muted */
void GameSession_SendVoiceState(GameSession *self, int kind, const NetPlayer *player, int pad, int playerPad)
{
    NetMessage message;
    SockAddr to;
    if (!self->m_voiceEngine) return;
    NetMessage_Init(&message, MSG_VOICE_STATE);
    message.state.flags = kind << 4 | (pad & 3);
    if (kind == VOICE_MUTED || kind == VOICE_UNMUTED) message.state.flags |= (playerPad & 3) << 2;
    message.state.id = self->m_playerId;
    if (player) {
        message.state.userId = player->info.id;
        SockAddr_Init(&to, player->address, PORT_DIRECT);
        GameSession_Send(&to, &message, self, TRUE, FALSE);
    } else {
        message.state.userId = -1;
        GameSession_Send(NULL, &message, self, TRUE, FALSE);
    }
}

/* 0ED0F0: GameSession_FlushVoice */
void GameSession_FlushVoice(GameSession *self)
{
    if (self->m_voiceMessage.voice.count > 0) GameSession_Send(NULL, &self->m_voiceMessage, self, FALSE, TRUE);
    self->m_voiceMessage.voice.count = 0;
    Stopwatch_Restart(&self->m_voiceTimer);
}

/* 0ED160: GameSession_LocalChatDataReady - IXHVEngineCallbacks: a block of this player's voice.  Only every second one is sent. */
int GameSession_LocalChatDataReady(GameSession *self, int port, int size, const void *data)
{
    MsgVoice *voice = &self->m_voiceMessage.voice;
    g_bSkipVoiceBlock = 1 - g_bSkipVoiceBlock;
    if (g_bSkipVoiceBlock) {
        memcpy(voice->packet[voice->count], data, size);
        voice->count++;
    }
    if (voice->count == NET_VOICE_PACKETS) GameSession_FlushVoice(self);
    return 0;
}

/* 0ED1C0: GameSession_CommunicatorStatusUpdate - IXHVEngineCallbacks: the headset was plugged in or out */
int GameSession_CommunicatorStatusUpdate(GameSession *self, int port, int status)
{
    if (self->m_state != SESSION_ACTIVE) return 0;
    if (status == XHV_COMMUNICATOR_INSERTED) {
        GameSession_SendVoiceState(self, VOICE_HEADSET_IN, NULL, port, 0);
        GameSession_SetVoiceOutput(self, !(self->m_voiceOutput == VOICE_OUTPUT_HEADSET || self->m_voiceOutput == VOICE_OUTPUT_AUTO));
        self->m_headset = TRUE;
    } else if (status == XHV_COMMUNICATOR_REMOVED) {
        GameSession_SendVoiceState(self, VOICE_HEADSET_OUT, NULL, port, 0);
        GameSession_SetVoiceOutput(self, self->m_voiceOutput == VOICE_OUTPUT_SPEAKERS || self->m_voiceOutput == VOICE_OUTPUT_AUTO);
        self->m_headset = FALSE;
    }
    return 0;
}

/* 0E8AE0: GameSession_VoiceMailDataReady - IXHVEngineCallbacks, not used */
int GameSession_VoiceMailDataReady(GameSession *self, int port, int duration, int size) { return 0x80004001; }

/* 0E88A0: GameSession_VoiceMailStopped - IXHVEngineCallbacks, not used */
int GameSession_VoiceMailStopped(GameSession *self, int port, int x, int y, int z) { return 0x80004001; }
