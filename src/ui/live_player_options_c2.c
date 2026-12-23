/* live_player_options_c2.c - Xbox Live menus: what can be done with another player: mute, friend request, change team, kick, feedback
 * (decompiled from default.xbe).  The functions are the menu commands "playeroptions_X" and "feedback_X". */
#include "live_c2.h"
#include "client_players_c2.h"

static inline void LiveOptions_ShowFriendRequest(UIDialog *dialog, int sent)
{
    if (sent) {
        dialog->table->rows.begin[1].flags |= UIROW_DISABLED;
        dialog->table->rows.begin[2].flags &= ~UIROW_DISABLED;
    } else {
        dialog->table->rows.begin[1].flags &= ~UIROW_DISABLED;
        dialog->table->rows.begin[2].flags |= UIROW_DISABLED;
    }
}
static inline UIDialog *LiveOptions_FindDialog(void) { return UI_FindDialog(LiveUI_Name(g_bSessionHost ? LIVEUI_HOST_OPTIONS : LIVEUI_PLAYER_OPTIONS)); }

/* 1001C0: PlayerOptions_ToggleMute */
void PlayerOptions_ToggleMute(void) { GameSession_SetMuted(&g_GameSession, &g_LivePlayerId, !GameSession_IsMuted(&g_GameSession, &g_LivePlayerId)); }

/* 1001F0: PlayerOptions_FriendRequest */
void PlayerOptions_FriendRequest(void)
{
    UIDialog *dialog;
    int result;
    if (!g_pFriendsTask) return;
    result = XFriends_Request(g_pFriendsTask, g_LivePlayerId);
    if (result < 0) {
        if (result == (int)XONLINE_E_FRIENDS_LIST_FULL) ClientUI_Command(LiveUI_Name(LIVEUI_OPEN_FRIENDS_FULL));
        return;
    }
    g_LivePlayerFriendState |= FRIENDSTATE_SENTREQUEST;
    dialog = LiveOptions_FindDialog();
    if (dialog) LiveOptions_ShowFriendRequest(dialog, TRUE);
}

/* 1002D0: PlayerOptions_CancelRequest */
void PlayerOptions_CancelRequest(void)
{
    LiveFriend entry;
    UIDialog *dialog;
    if (!g_pFriendsTask) return;
    if (XFriends_Find(g_pFriendsTask, g_LivePlayerId, &entry) < 0 || XFriends_Remove(g_pFriendsTask, &entry) < 0) return;
    g_LivePlayerFriendState &= ~FRIENDSTATE_SENTREQUEST;
    dialog = LiveOptions_FindDialog();
    if (!dialog) return;
    LiveOptions_ShowFriendRequest(dialog, FALSE);
    dialog->table->selection = 1;
}

/* a command for the server about the picked player */
static inline void LiveOptions_PlayerCommand(const char *format)
{
    CNetPlayer *player;
    char command[64];
    if (!UI_FindDialog(LiveUI_Name(LIVEUI_HOST_OPTIONS))) return;
    for (player = g_NetPlayers.first; player != g_NetPlayers.last; player++) {
        if (player->m_xuid[0] == g_LivePlayerId.qwUserIDLow && player->m_xuid[1] == g_LivePlayerId.qwUserIDHigh) {
            wsprintfA(command, format, player->m_iUserId);
            ClientUI_Command(command);
            return;
        }
    }
}

/* 1003D0: PlayerOptions_SwitchTeam */
void PlayerOptions_SwitchTeam(void) { LiveOptions_PlayerCommand("!switch %d\n"); }

/* 100470: PlayerOptions_KickPlayer */
void PlayerOptions_KickPlayer(void) { LiveOptions_PlayerCommand("!kick # %d\n"); }

typedef struct { int m_x0; void *task; } LiveTask;

/* 100510: LiveTask_Close */
void LiveTask_Close(LiveTask *self)
{
    if (self->task) {
        XOnlineTaskClose(self->task);
        self->task = NULL;
    }
}

/* 100530: Feedback_Startup */
void Feedback_Startup(void)
{
    UIDialog *dialog = UI_FindDialog(LiveUI_Name(LIVEUI_FEEDBACK));
    if (!dialog) return;
    WString_Set(&dialog->title->text, UI_Localize(g_LivePlayerName));
    if (dialog->table) {
        dialog->table->rows.begin[0].flags |= UIROW_DISABLED | UIROW_HIDDEN;      /* the captions */
        dialog->table->rows.begin[3].flags |= UIROW_DISABLED;
        dialog->table->rows.begin[4].flags |= UIROW_DISABLED | UIROW_HIDDEN;
    }
}

/* 1009A0: Feedback_Pick - asks for confirmation */
void Feedback_Pick(int type, int confirmDialog)
{
    UIDialog *feedback, *confirm;
    int item;
    g_LiveFeedbackType = type;
    feedback = UI_FindDialog(LiveUI_Name(LIVEUI_FEEDBACK));
    if (!feedback || !feedback->table) return;
    confirm = UI_FindDialog(LiveUI_Name(confirmDialog));
    if (!confirm) return;
    WString_Set(&confirm->title->text, UI_Localize(g_LivePlayerName));
    switch (type) {
    case FEEDBACK_POS_SESSION: default: item = 1; break;
    case FEEDBACK_POS_ATTITUDE: item = 2; break;
    case FEEDBACK_NEG_NICKNAME: item = 5; break;
    case FEEDBACK_NEG_LEWDNESS: item = 6; break;
    case FEEDBACK_NEG_SCREAMING: item = 7; break;
    case FEEDBACK_NEG_GAMEPLAY: item = 8; break;
    case FEEDBACK_NEG_HARASSMENT: item = 9; break;
    }
    WString_Copy(&confirm->message->text, feedback->table->rows.begin[item].cells.begin->labels.begin);
}

/* 1005C0: Feedback_GreatSession */
void Feedback_GreatSession(void) { Feedback_Pick(FEEDBACK_POS_SESSION, LIVEUI_FEEDBACK_CONFIRM); }

/* 100680: Feedback_GoodAttitude */
void Feedback_GoodAttitude(void) { Feedback_Pick(FEEDBACK_POS_ATTITUDE, LIVEUI_FEEDBACK_CONFIRM); }

/* 100740: Feedback_BadName */
void Feedback_BadName(void) { Feedback_Pick(FEEDBACK_NEG_NICKNAME, LIVEUI_COMPLAINT_CONFIRM); }

/* 100750: Feedback_Cursing */
void Feedback_Cursing(void) { Feedback_Pick(FEEDBACK_NEG_LEWDNESS, LIVEUI_COMPLAINT_CONFIRM); }

/* 100810: Feedback_Screaming */
void Feedback_Screaming(void) { Feedback_Pick(FEEDBACK_NEG_SCREAMING, LIVEUI_COMPLAINT_CONFIRM); }

/* 1008D0: Feedback_Cheating */
void Feedback_Cheating(void) { Feedback_Pick(FEEDBACK_NEG_GAMEPLAY, LIVEUI_COMPLAINT_CONFIRM); }

/* 1008E0: Feedback_Threats */
void Feedback_Threats(void) { Feedback_Pick(FEEDBACK_NEG_HARASSMENT, LIVEUI_COMPLAINT_CONFIRM); }

/* 100AD0: Feedback_Send */
void Feedback_Send(void)
{
    wchar16 name[16];
    FeedbackParams params;
    byte user;
    int result;
    MultiByteToWideChar(0, 0, g_LivePlayerName, -1, name, sizeof(name));
    params.lpStringParam = name;
    for (user = 0; user < 4; user++)
        if (g_LiveUsers[user].signedIn && !g_LiveUsers[user].guest) break;
    if (user == 4) user = 0;
    result = XOnlineFeedbackSend(user, g_LivePlayerId, g_LiveFeedbackType, &params, NULL, &g_hFeedbackTask);
    if (result >= 0) ClientUI_Command(LiveUI_Name(LiveUI_IsComplaint(g_LiveFeedbackType) ? LIVEUI_COMPLAINT_SENDING : LIVEUI_FEEDBACK_SENDING));
    else ClientUI_Command(LiveUI_Name(LiveUI_IsComplaint(g_LiveFeedbackType) ? LIVEUI_COMPLAINT_ERROR : LIVEUI_FEEDBACK_ERROR));
}

/* 100C20: FeedbackTask_Think - waits for the end of the transmission */
void FeedbackTask_Think(LiveTask *self)
{
    int result;
    if (!self->task) return;
    result = XOnlineTaskContinue(self->task);
    if (result >= 0) {
        if (result != XONLINE_E_TASK_SUCCESS) return;
        LiveTask_Close(self);
        ClientUI_Command(LiveUI_Name(LiveUI_IsComplaint(g_LiveFeedbackType) ? LIVEUI_COMPLAINT_SENT : LIVEUI_FEEDBACK_SENT));
    } else {
        LiveTask_Close(self);
        ClientUI_Command(LiveUI_Name(LiveUI_IsComplaint(g_LiveFeedbackType) ? LIVEUI_COMPLAINT_ERROR : LIVEUI_FEEDBACK_ERROR));
    }
}
