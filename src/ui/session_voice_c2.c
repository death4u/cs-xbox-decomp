/* session_voice_c2.c - GameSession: who hears whom, muting, and the voice library's settings (decompiled from default.xbe) */
#include "net_session_c2.h"
enum { VOICE_DEAD_MAX = 8 };                       /* more dead players than this hear only their own team */
GLOBAL(const float, g_VoiceMaskOn[4]);             /* 32940C: XHV_VOICE_MASK: pitch, whisper, robot ... */
GLOBAL(const float, g_VoiceMaskOff[4]);            /* 3293F8 */

/* the list of muted people is read again from Live after a change */
static void GameSession_RefreshMuteList(GameSession *self)
{
    if (!self->m_muteListGetTask)
        XOnlineMutelistGet(Live_SignedInUserIndex(&g_XOnline), LIVE_MUTES_MAX, NULL, &self->m_muteListGetTask, self->m_receivedMutes, &self->m_receivedMuteCount);
}
static void GameSession_AddMute(GameSession *self, const XUID_ *player)
{
    if (self->m_muteCount < LIVE_MUTES_MAX) self->m_mutes[self->m_muteCount++].xuid = *player;
}
static void GameSession_ForgetMute(GameSession *self, const XUID_ *player)
{
    for (unsigned i = 0; i < self->m_muteCount; i++) {
        if (XUID_SameUser(&self->m_mutes[i].xuid, player)) {
            self->m_mutes[i].xuid.qwUserIDLow = self->m_mutes[i].xuid.qwUserIDHigh = 0;
            return;
        }
    }
}

/* 0E9F30: GameSession_ApplyMuteList */
void GameSession_ApplyMuteList(GameSession *self)
{
    if (self->m_muteListGetTask) return;
    for (unsigned i = 0; i < self->m_muteCount; i++)
        for (NetPlayer *player = self->m_players.begin; player != self->m_players.end; player++)
            if (XUID_SameUser(&player->info.xuid, &self->m_mutes[i].xuid) && !player->muted) GameSession_SetPlayerMuted(self, player, TRUE, TRUE);
}

/* 0E9FE0: GameSession_SetMuted - a player of this session, or somebody who is not here */
void GameSession_SetMuted(GameSession *self, const XUID_ *player, int muted)
{
    int result;
    muted = (byte)muted;
    for (NetPlayer *p = self->m_players.begin; p != self->m_players.end; p++) {
        if (XUID_SameUser(&p->info.xuid, player) && p->muted != muted) {
            GameSession_SetPlayerMuted(self, p, muted, FALSE);
            return;
        }
    }
    if (muted) result = XOnlineMutelistAdd(Live_SignedInUserIndex(&g_XOnline), *player);
    else result = XOnlineMutelistRemove(Live_SignedInUserIndex(&g_XOnline), *player);
    if (result < 0) return;
    if (muted) GameSession_AddMute(self, player);
    else GameSession_ForgetMute(self, player);
    GameSession_RefreshMuteList(self);
}

/* 0EA1C0: GameSession_SetPlayerMuted - fromList: Live knows already */
void GameSession_SetPlayerMuted(GameSession *self, NetPlayer *player, int muted, int fromList)
{
    int changed = FALSE;
    muted = (byte)muted;
    if (muted && player->muted != muted) {
        player->muted = TRUE;
        if (self->m_live && !(byte)fromList && XOnlineMutelistAdd(Live_SignedInUserIndex(&g_XOnline), player->info.xuid) >= 0) {
            GameSession_AddMute(self, &player->info.xuid);
            changed = TRUE;
        }
        GameSession_SendVoiceState(self, VOICE_MUTED, player, (byte)g_iActiveGamepad, player->info.pad);
    } else if (!muted && player->muted) {
        player->muted = FALSE;
        if (self->m_live && XOnlineMutelistRemove(Live_SignedInUserIndex(&g_XOnline), player->info.xuid) >= 0) {
            GameSession_ForgetMute(self, &player->info.xuid);
            changed = TRUE;
        }
        GameSession_SendVoiceState(self, VOICE_UNMUTED, player, (byte)g_iActiveGamepad, player->info.pad);
    }
    if (changed) GameSession_RefreshMuteList(self);
    GameSession_UpdateVoices(self);
}

/* 0ED020: Live_SetOnlineStatus - the player wants to be seen by friends or not */
void Live_SetOnlineStatus(int online)
{
    GameSession_SendVoiceState(&g_GameSession, (byte)online ? VOICE_ONLINE : VOICE_OFFLINE, NULL, (byte)g_iActiveGamepad, 0);
    g_bPresenceOnline = online;
    Live_SendPresence(&g_XOnline, Live_SignedInUserIndex(&g_XOnline));
}

/* 0EEB40: GameSession_RegisterTalker - a new player */
void GameSession_RegisterTalker(GameSession *self, NetPlayerInfo *player)
{
    player->talker = XHVEngine_RegisterRemoteTalker(self->m_voiceEngine, player->xuid) >= 0;
    XHVEngine_SetPlaybackPriority(self->m_voiceEngine, player->xuid, g_iActiveGamepad, XHV_VOICE_PRIORITY_MAX);
    if (Launch_HasData() && g_iGameMode == LAUNCH_MODE_LIVE) RecentPlayers_Add(g_RecentPlayers, player);
}

/* 0EF690: GameSession_GetVoiceFlags - the icons of the player lists */
int GameSession_GetVoiceFlags(GameSession *self, const XUID_ *xuid)
{
    const NetPlayer *player = GameSession_FindPlayer(self, xuid);
    int flags = 0;
    if (!player) return 0;
    if (!XUID_MayTalk(&player->info.xuid)) return VOICEFLAG_NOT_ALLOWED;
    if (player->headset) flags = VOICEFLAG_HEADSET;
    else if (self->m_voiceOnSpeakers) flags = VOICEFLAG_SPEAKERS;
    if (player->muted) flags |= VOICEFLAG_MUTED;
    if (player->info.online) flags |= VOICEFLAG_ONLINE;
    return flags;
}

/* 0EF720: GameSession_FindPlayer */
NetPlayer *GameSession_FindPlayer(GameSession *self, const XUID_ *xuid)
{
    for (NetPlayer *player = self->m_players.begin; player != self->m_players.end; player++)
        if (XUID_SameUser(&player->info.xuid, xuid)) return player;
    return NULL;
}

static int GameSession_IsAudible(const GameSession *self, const NetPlayer *player)
{
    int team = player->info.team;
    if (!XUID_MayTalk(&self->m_xuid) || !XUID_MayTalk(&player->info.xuid) || player->muted || player->mutedMe) return FALSE;
    switch (self->m_team) {
    case 0: case 3: case TEAM_ALL_CHAT:                /* not in the game */
        return team == 0 || team == 3 || team == TEAM_ALL_CHAT;
    case 1: case 2:
        if (!self->m_dead) return team == self->m_team && !player->info.dead;
        if (!player->info.dead) return FALSE;
        return self->m_deadTeamOnly ? team == self->m_team : team != 0 && team != 3 && team != TEAM_ALL_CHAT;
    default:
        return FALSE;
    }
}

/* 0EF750: GameSession_UpdateVoices */
void GameSession_UpdateVoices(GameSession *self)
{
    int dead = 0;
    if (self->m_isHost && self->m_team == 0 && mp_dedicated_server.value > 0) self->m_team = TEAM_ALL_CHAT;
    if (self->m_isHost && self->m_dead > 0) dead = 1;
    for (NetPlayer *player = self->m_players.begin; player != self->m_players.end; player++) {
        if (self->m_isHost && player->info.dead) dead++;
        player->audible = GameSession_IsAudible(self, player);
    }
    GameSession_SetVoicePriorities(self);
    LivePlayersList_Update(g_LivePlayerName);
    if (dead > VOICE_DEAD_MAX && self->m_isHost && !self->m_deadTeamOnly) {
        self->m_deadTeamOnly = TRUE;
        GameSession_SendDeadTeamOnly(self);
    }
}

/* 0EF980: GameSession_SetVoicePriorities - either the headset or the loudspeakers */
int GameSession_SetVoicePriorities(GameSession *self)
{
    for (NetPlayer *player = self->m_players.begin; player != self->m_players.end; player++) {
        XHVEngine_SetPlaybackPriority(self->m_voiceEngine, player->info.xuid, g_iActiveGamepad, self->m_voiceOnSpeakers ? XHV_VOICE_PRIORITY_NEVER : XHV_VOICE_PRIORITY_MAX);
        XHVEngine_SetPlaybackPriority(self->m_voiceEngine, player->info.xuid, XHV_TV_SPEAKERS, self->m_voiceOnSpeakers ? XHV_VOICE_PRIORITY_MAX : XHV_VOICE_PRIORITY_NEVER);
    }
    return 0;
}

/* 0EFA50: GameSession_SetVoiceOutput */
void GameSession_SetVoiceOutput(GameSession *self, int speakers)
{
    if (!self->m_voiceEngine || !XUID_MayTalk(&self->m_xuid)) return;
    self->m_voiceOnSpeakers = speakers;
    GameSession_SetVoicePriorities(self);
    GameSession_SetVoiceVolume(self, self->m_voiceVolume);
}

/* 0EFA90: GameSession_SetVoiceMask */
void GameSession_SetVoiceMask(GameSession *self, int mask)
{
    self->m_voiceMask = mask;
    if (!self->m_voiceEngine) return;
    XHVEngine_SetVoiceMask(self->m_voiceEngine, g_iActiveGamepad, mask ? g_VoiceMaskOn : g_VoiceMaskOff);
    self->m_voiceMasked = mask != 0;
}

/* 0EFAE0: GameSession_SetVoiceVolume - on the loudspeakers; 0 to 100 becomes -40 to 0 dB */
void GameSession_SetVoiceVolume(GameSession *self, int volume)
{
    MixBinVolume center;
    MixBins bins = { 1, &center };
    self->m_voiceVolume = volume;
    center.mixBin = MIXBIN_FRONT_CENTER;
    center.volume = (int)((xreal)(volume * 4000) * 0.01f - 4000);
    if (center.volume < DSBVOLUME_MIN_) center.volume = DSBVOLUME_MIN_;
    else if (center.volume > 0) center.volume = 0;
    if (!self->m_voiceEngine || !self->m_voiceOnSpeakers) return;
    for (NetPlayer *player = self->m_players.begin; player != self->m_players.end; player++) {
        XHVEngine_SetPlaybackStreamVolumes(self->m_voiceEngine, player->info.xuid, XHV_TV_SPEAKERS, &bins);
        XHVEngine_SetPlaybackMixBins(self->m_voiceEngine, player->info.xuid, &bins);
    }
}

/* a place is free again; Live has to know */
void GameSession_FreeSlot(GameSession *self, int isPrivate)
{
    if (isPrivate) {
        self->m_privateOpen++;
        self->m_privateFilled--;
    } else {
        self->m_publicOpen++;
        self->m_publicFilled--;
    }
    GameSession_UpdateSlots(self);
}

/* 0EFBD0: GameSession_RemovePlayer */
int GameSession_RemovePlayer(GameSession *self, int id)
{
    NetPlayer *player = self->m_players.begin, gone;
    while (player != self->m_players.end && player->info.id != id) player++;
    if (player == self->m_players.end) return FALSE;
    gone = *player;
    if (gone.address == self->m_hostAddress && self->m_streamSocket != SOCKET_NONE) {
        closesocket_xb(self->m_streamSocket);
        self->m_streamSocket = SOCKET_NONE;
    }
    if (self->m_isHost) {
        GameConnection *connection = self->m_connections.begin;
        while (connection != self->m_connections.end && connection->address.address != gone.address) connection++;
        closesocket_xb(connection->socket);
        ConnectionVector_Erase(&self->m_connections, &connection, connection);
        if (self->m_live) GameSession_FreeSlot(self, gone.privateSlot);
    }
    XHVEngine_UnregisterRemoteTalker(self->m_voiceEngine, gone.info.xuid);
    for (player++; player != self->m_players.end; player++) player[-1] = *player;
    self->m_players.end--;
    return TRUE;
}
