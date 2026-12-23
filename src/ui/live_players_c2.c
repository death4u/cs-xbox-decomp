/* live_players_c2.c - the list of players over Xbox Live and the file with those met in the last games (decompiled from default.xbe) */
#include "live_players_c2.h"
#define INVALID_HANDLE_VALUE_ ((void *)-1)
enum { FILE_OPEN_ALWAYS = 4, FILE_TRUNCATE_EXISTING = 5, ERROR_IO_PENDING_ = 997 };
#define FILE_READ_WRITE 0xC0000000
#define FILE_FLAGS 0x48000080                        /* FILE_FLAG_OVERLAPPED | FILE_FLAG_SEQUENTIAL_SCAN | FILE_ATTRIBUTE_NORMAL */
enum { TEAM_SPECTATORS = 5 };
void *CreateFileA(const char *name, int access, int share, void *security, int creation, int flags, void *templateFile);
int CloseHandle_xb(void *handle);
int GetFileSize(void *file, void *high);
int ReadFile(void *file, void *buffer, int size, int *read, void *overlapped);
int WriteFile_xb(void *file, const void *data, int size, int *written, void *overlapped);
int GetOverlappedResult(void *file, void *overlapped, int *bytes, int wait);
int GetLastError(void);
void *CreateEvent_xb(void *security, int manualReset, int initialState, const char *name);
void Cmd_AddCommand(const char *name, void (*function)(void));
const wchar16 *UI_LocalizeText(const char *text);
int XHVEngine_IsTalking(XHVEngine *engine, XUID_ player);
void FeedbackTask_Think(void *task);
void PlayerOptions_ToggleMute(void), PlayerOptions_FriendRequest(void), PlayerOptions_CancelRequest(void), PlayerOptions_SwitchTeam(void), PlayerOptions_KickPlayer(void), Feedback_Startup(void),
    Feedback_GreatSession(void), Feedback_GoodAttitude(void), Feedback_BadName(void), Feedback_Cursing(void), Feedback_Screaming(void), Feedback_Cheating(void), Feedback_Threats(void), Feedback_Send(void);
GLOBAL(float, g_flUITeamOverride);                   /* 371BB0 */
GLOBAL(int, g_bLiveAwareActive);                     /* 561A98 */

/* 0FE050: GameSession_IsMuted */
byte GameSession_IsMuted(GameSession *self, const XUID_ *player)
{
    for (unsigned i = 0; i < self->m_muteCount; i++) if (XUID_SameUser(&self->m_mutes[i].xuid, player)) return TRUE;
    return FALSE;
}

/* 0FE0A0: RecentQueue_PushFront - FALSE: it is in the list already */
byte RecentQueue_PushFront(RecentQueue *self, unsigned short index)
{
    RecentList *list = self->list;
    RecentLink *links = self->links;
    if (links[index].next != RECENT_NONE) return FALSE;
    if (list->first == RECENT_NONE) list->last = index;
    else links[list->first].prev = index;
    links[index].next = list->first;
    links[index].prev = RECENT_NONE;
    list->first = index;
    list->count++;
    return TRUE;
}

/* 0FE100: RecentQueue_PopFront */
unsigned short RecentQueue_PopFront(RecentQueue *self)
{
    RecentList *list = self->list;
    RecentLink *links = self->links;
    unsigned short index = list->first;
    if (index == RECENT_NONE) return RECENT_NONE;
    list->first = links[index].next;
    if (list->first != RECENT_NONE) links[list->first].prev = RECENT_NONE;
    else list->last = RECENT_NONE;
    links[index].next = RECENT_NONE;
    list->count--;
    return index;
}

/* 0FE150: RecentQueue_PopBack */
unsigned short RecentQueue_PopBack(RecentQueue *self)
{
    RecentList *list = self->list;
    RecentLink *links = self->links;
    unsigned short index = list->last;
    if (index == RECENT_NONE) return RECENT_NONE;
    list->last = links[index].prev;
    if (list->last != RECENT_NONE) links[list->last].next = RECENT_NONE;
    else list->first = RECENT_NONE;
    links[index].prev = RECENT_NONE;
    list->count--;
    return index;
}

/* 0FE1B0: RecentQueue_Remove */
byte RecentQueue_Remove(unsigned short index, RecentQueue *self)
{
    RecentLink *link;
    if (index == RECENT_NONE) return FALSE;
    if (self->list->first == index) return RecentQueue_PopFront(self) != RECENT_NONE;
    if (self->list->last == index) return RecentQueue_PopBack(self) != RECENT_NONE;
    link = &self->links[index];
    if (link->next == RECENT_NONE || link->prev == RECENT_NONE) return FALSE;
    self->links[link->next].prev = link->prev;
    self->links[link->prev].next = link->next;
    link->next = link->prev = RECENT_NONE;
    self->list->count--;
    return TRUE;
}
static unsigned short RecentQueue_Next(const RecentQueue *self, unsigned short index)
{
    return index == RECENT_NONE || self->list->last == index ? RECENT_NONE : self->links[index].next;
}

/* 0FE250: RecentPlayers_Construct */
RecentPlayers *RecentPlayers_Construct(RecentPlayers *self)
{
    for (int i = 0; i < RECENT_PLAYERS; i++) self->m_links[i].prev = self->m_links[i].next = RECENT_NONE;
    self->m_file = INVALID_HANDLE_VALUE_;
    self->m_bWriting = FALSE;
    self->m_queue.list = NULL;
    self->m_queue.links = NULL;
    self->m_capacity = 0;
    memset(&self->m_overlapped, 0, sizeof self->m_overlapped);
    self->m_overlapped.event = CreateEvent_xb(NULL, TRUE, FALSE, NULL);
    RecentPlayers_Reset(self);
    return self;
}

static void RecentPlayers_Close(RecentPlayers *self)
{
    if (self->m_file == INVALID_HANDLE_VALUE_) return;
    CloseHandle_xb(self->m_file);
    self->m_file = INVALID_HANDLE_VALUE_;
}

/* 0FE2D0: RecentPlayers_Destruct */
void RecentPlayers_Destruct(RecentPlayers *self)
{
    RecentPlayers_Close(self);
    CloseHandle_xb(self->m_overlapped.event);
}

/* 0FE300: RecentPlayers_Reset */
void RecentPlayers_Reset(RecentPlayers *self)
{
    memset(self, 0, RECENT_FILE_SIZE);
    self->m_version = RECENT_VERSION;
    self->m_queue.list = &self->m_list;
    self->m_queue.links = self->m_links;
    self->m_list.first = self->m_list.last = RECENT_NONE;
    self->m_list.count = 0;
    self->m_capacity = RECENT_PLAYERS;
    for (int i = 0; i < RECENT_PLAYERS; i++) self->m_links[i].prev = self->m_links[i].next = RECENT_NONE;
}

/* 0FE380: RecentPlayers_Open - the file of the player who has signed in */
void RecentPlayers_Open(void *recent, const char *gamertag, int empty)
{
    RecentPlayers *self = recent;
    char name[256];
    int read = 0;
    RecentPlayers_Close(self);
    RecentPlayers_Reset(self);
    if (!gamertag) return;
    wsprintfA(name, "z:\\recentplayers-%s", gamertag);
    self->m_file = CreateFileA(name, FILE_READ_WRITE, 0, NULL, (byte)empty ? FILE_TRUNCATE_EXISTING : FILE_OPEN_ALWAYS, FILE_FLAGS, NULL);
    if (self->m_file == INVALID_HANDLE_VALUE_) return;
    if (GetFileSize(self->m_file, NULL) == RECENT_FILE_SIZE) {
        self->m_overlapped.offset = self->m_overlapped.offsetHigh = 0;
        if (!ReadFile(self->m_file, self, RECENT_FILE_SIZE, &read, &self->m_overlapped)) {
            read = 0;
            if (GetLastError() == ERROR_IO_PENDING_) GetOverlappedResult(self->m_file, &self->m_overlapped, &read, TRUE);
        }
    }
    if (read != RECENT_FILE_SIZE || self->m_version != RECENT_VERSION || (unsigned)self->m_queue.list->count > RECENT_PLAYERS) RecentPlayers_Reset(self);
}

/* the player is in the list: he comes to the front */
static int RecentPlayers_MoveToFront(RecentPlayers *self, const XUID_ *user)
{
    int count = self->m_queue.list->count;
    unsigned short index, next;
    if (self->m_queue.list->first == RECENT_NONE) return FALSE;
    for (index = self->m_queue.list->first; index != RECENT_NONE; index = next) {
        if (index >= count) {                        /* the file is damaged */
            RecentPlayers_Reset(self);
            return FALSE;
        }
        next = RecentQueue_Next(&self->m_queue, index);
        if (!XUID_SameUser(&self->m_players[index].user, user)) continue;
        RecentQueue_Remove(index, &self->m_queue);
        RecentQueue_PushFront(&self->m_queue, index);
        return TRUE;
    }
    return FALSE;
}

/* 0FE4B0: RecentPlayers_Add */
void RecentPlayers_Add(void *recent, const NetPlayerInfo *player)
{
    RecentPlayers *self = recent;
    int bytes = 0;
    if (self->m_file == INVALID_HANDLE_VALUE_) return;
    if (self->m_bWriting) {
        GetOverlappedResult(self->m_file, &self->m_overlapped, &bytes, TRUE);
        self->m_bWriting = FALSE;
    }
    if (!RecentPlayers_MoveToFront(self, &player->xuid)) {
        unsigned short index = self->m_queue.list->count;
        RecentPlayer *entry;
        if (index >= self->m_capacity) index = RecentQueue_PopBack(&self->m_queue);
        entry = &self->m_players[index];
        memset(entry, 0, sizeof *entry);
        memcpy(entry->name, player->name, sizeof entry->name);
        entry->user = player->xuid;
        RecentQueue_PushFront(&self->m_queue, index);
    }
    LivePlayersList_Update(&g_LivePlayers);
    self->m_overlapped.offset = self->m_overlapped.offsetHigh = 0;
    bytes = 0;
    if (WriteFile_xb(self->m_file, self, RECENT_FILE_SIZE, &bytes, &self->m_overlapped)) self->m_bWriting = FALSE;
    else if (GetLastError() == ERROR_IO_PENDING_) self->m_bWriting = TRUE;
}

static void LivePlayersList_CloseFriends(LivePlayersList *self)
{
    if (!self->m_friends) return;
    XFriends_Close(self->m_friends);
    self->m_friends = NULL;
}

/* 0FE680: LivePlayersList_Destruct */
void LivePlayersList_Destruct(LivePlayersList *self)
{
    if (self->m_feedbackTask) {
        XOnlineTaskClose(self->m_feedbackTask);
        self->m_feedbackTask = NULL;
    }
    for (int i = TEAM_NAMES - 1; i >= 0; i--) WString_Destroy(&self->m_teamNames[i]);
}

static void LivePlayersList_ForgetPicked(LivePlayersList *self) { memset(self, 0, PICKED_PLAYER_SIZE); }

/* 0FFD10: PlayersList_Startup */
void PlayersList_Startup(void)
{
    LivePlayersList *self = &g_LivePlayers;
    LivePlayersList_CloseFriends(self);
    self->m_bOpen = FALSE;
    if (!self->m_bHasTeamNames && !g_bFrontEnd) {    /* the first lines of the file of the menu hold the names of the teams */
        UITable *table;
        self->m_bHasTeamNames = TRUE;
        table = UI_FindDialog(LiveUI_Name(LIVEUI_PLAYERS_LIST))->table;
        if (table && VECTOR_SIZE(&table->rows) >= TEAM_NAMES)        /* sic: it reads one more */
            for (int i = 0; i < TEAM_NAMES; i++) WString_Copy(&self->m_teamNames[i], table->rows.begin[i + 1].cells.begin[LivePlayers_Column(PLAYERCOLUMN_TEAM)].labels.begin);
    }
    self->m_bOpen = TRUE;
    if (!g_bLiveAwareActive) Live_StartLogon(&g_XOnline, 0, NULL);
    else if (g_XOnline.engine) LiveEngine_OpenFriends(g_XOnline.engine, Live_SignedInUserIndex(&g_XOnline), &self->m_friends);
    LivePlayersList_Update(self);
}

/* 0FFE20: PlayersList_Shutdown */
void PlayersList_Shutdown(void)
{
    LivePlayersList_CloseFriends(&g_LivePlayers);
    g_LivePlayers.m_bOpen = FALSE;
}

/* 0FFE50: PlayersList_Select */
void PlayersList_Select(void)
{
    if (!LivePlayersList_PickSelected(&g_LivePlayers)) return;
    if (g_bSessionHost) {
        enum { ITEM_KICK = 4, ITEM_SWITCH, ITEM_FEEDBACK };
        UIDialog *dialog = UI_FindDialog(LiveUI_Name(LIVEUI_HOST_OPTIONS));
        if (dialog && dialog->table) {
            UIRow *items = dialog->table->rows.begin;
            const NetPlayer *player;
            items[ITEM_KICK].flags |= UIROW_DISABLED;
            player = GameSession_FindPlayer(&g_GameSession, &g_LivePlayers.m_user);
            if (g_flUITeamOverride == 0 && player && (player->info.team == 1 || player->info.team == 2)) items[ITEM_SWITCH].flags &= ~UIROW_DISABLED;
            else items[ITEM_SWITCH].flags |= UIROW_DISABLED;
            if (player && player->info.team != TEAM_SPECTATORS) items[ITEM_FEEDBACK].flags &= ~UIROW_DISABLED;
            else items[ITEM_FEEDBACK].flags |= UIROW_DISABLED;
        }
        ClientUI_Command(LiveUI_Name(LIVEUI_OPEN_HOST_OPTIONS));
    } else ClientUI_Command(LiveUI_Name(LIVEUI_OPEN_PLAYER_OPTIONS));
}

/* 0FE6C0: LivePlayersList_Construct */
LivePlayersList *LivePlayersList_Construct(LivePlayersList *self)
{
    self->m_friends = NULL;
    self->m_bOpen = FALSE;
    self->m_bHasTeamNames = FALSE;
    for (int i = 0; i < TEAM_NAMES; i++) WString_Init(&self->m_teamNames[i]);
    self->m_feedbackType = FEEDBACK_POS_SESSION;
    self->m_feedbackTask = NULL;
    LivePlayersList_ForgetPicked(self);
    Cmd_AddCommand("playerslist_Startup", PlayersList_Startup);
    Cmd_AddCommand("playerslist_Select", PlayersList_Select);
    Cmd_AddCommand("playerslist_Shutdown", PlayersList_Shutdown);
    Cmd_AddCommand("playeroptions_ToggleMute", PlayerOptions_ToggleMute);
    Cmd_AddCommand("playeroptions_FriendRequest", PlayerOptions_FriendRequest);
    Cmd_AddCommand("playeroptions_CancelRequest", PlayerOptions_CancelRequest);
    Cmd_AddCommand("playeroptions_SwitchTeam", PlayerOptions_SwitchTeam);
    Cmd_AddCommand("playeroptions_KickPlayer", PlayerOptions_KickPlayer);
    Cmd_AddCommand("feedback_Startup", Feedback_Startup);
    Cmd_AddCommand("feedback_GreatSession", Feedback_GreatSession);
    Cmd_AddCommand("feedback_GoodAttitude", Feedback_GoodAttitude);
    Cmd_AddCommand("feedback_BadName", Feedback_BadName);
    Cmd_AddCommand("feedback_Cursing", Feedback_Cursing);
    Cmd_AddCommand("feedback_Screaming", Feedback_Screaming);
    Cmd_AddCommand("feedback_Cheating", Feedback_Cheating);
    Cmd_AddCommand("feedback_Threats", Feedback_Threats);
    Cmd_AddCommand("feedback_Send", Feedback_Send);
    return self;
}

/* 0FE860: LivePlayers_Column */
int LivePlayers_Column(int column) { return g_PlayerColumns[g_bFrontEnd != 0][column]; }

static WString *LivePlayers_Cell(const UIRow *row, int column) { return row->cells.begin[LivePlayers_Column(column)].labels.begin; }
static int WString_Equal(const WString *a, const WString *b)
{
    if (a->size != b->size) return FALSE;
    for (unsigned i = 0; i < a->size; i++) if (WString_Text(a)[i] != WString_Text(b)[i]) return FALSE;
    return TRUE;
}
static int CString_EqualsText(const CString *a, const char *text)
{
    for (unsigned i = 0; i < a->size; i++) if (text[i] != CString_Text(a)[i]) return FALSE;
    return text[a->size] == 0;
}
static NetPlayer *LivePlayers_FindInSession(const XUID_ *user)
{
    for (NetPlayer *p = g_GameSession.m_players.begin; p != g_GameSession.m_players.end; p++) if (XUID_SameUser(&p->info.xuid, user)) return p;
    return NULL;
}
static void WString_FromAscii(WString *self, const char *ascii)
{
    CString s;
    CString_Init(&s);
    StdString_Assign(&s, ascii, strlen_(ascii));
    UI_LocalizeString(self, &s);
    CString_Free(&s);
}

/* the signs of a line: team, voice, friend */
static void LivePlayersList_UpdateRow(LivePlayersList *self, UIRow *row, const RecentPlayer *player, byte force)
{
    const wchar16 *voice;
    LiveFriend friend_;
    if (!g_bFrontEnd) {
        const NetPlayer *here = LivePlayers_FindInSession(&player->user);
        WString_Copy(LivePlayers_Cell(row, PLAYERCOLUMN_TEAM), &self->m_teamNames[here ? here->info.team : TEAMNAME_GONE]);
    }
    if (GameSession_IsMuted(&g_GameSession, &player->user)) voice = u"/145/";
    else if (!(GameSession_GetVoiceFlags(&g_GameSession, &player->user) >> 4 & 1) && !(GameSession_GetVoiceFlags(&g_GameSession, &player->user) & 1)) voice = u" ";
    else voice = g_GameSession.m_voiceEngine && XHVEngine_IsTalking(g_GameSession.m_voiceEngine, player->user) ? u"/144/" : u"/143/";
    WString_Set(LivePlayers_Cell(row, PLAYERCOLUMN_VOICE), voice);
    if (!force || !self->m_friends || !XFriends_IsReady(self->m_friends) || XFriends_Find(self->m_friends, player->user, &friend_) < 0) return;
    WString_Set(LivePlayers_Cell(row, PLAYERCOLUMN_FRIEND), friend_.state & FRIENDSTATE_SENTREQUEST ? u"/142/" : friend_.state & FRIENDSTATE_RECEIVEDREQUEST ? u"/141/" : u" ");
    if (XUID_SameUser(&player->user, &self->m_user)) {
        self->m_bNoRequest = !(friend_.state & (FRIENDSTATE_SENTREQUEST | FRIENDSTATE_RECEIVEDREQUEST));
        self->m_friendState = friend_.state;
        PlayerOptions_Show();
    }
}

/* 0FE880: Live_UpdateFriends - the signs in the list; force: also those of the friends */
void Live_UpdateFriends(LivePlayersList *self, byte force)
{
    UITable *table;
    unsigned short index, next;
    if (self->m_bOpen && UI_FindDialog(LiveUI_Name(LIVEUI_PLAYERS_LIST)) && (table = UI_FindDialog(LiveUI_Name(LIVEUI_PLAYERS_LIST))->table)) {
        if (self->m_friends && XFriends_IsReady(self->m_friends) && XFriends_HasChanged(self->m_friends)) {
            XFriends_Refresh(self->m_friends);
            force = TRUE;
        }
        for (index = g_Recent.m_queue.list->first; index != RECENT_NONE; index = next) {
            const RecentPlayer *player = &g_Recent.m_players[index];
            WString name;
            next = RecentQueue_Next(&g_Recent.m_queue, index);
            WString_FromAscii(&name, player->name);
            for (UIRow *row = table->rows.begin; row != table->rows.end; row++) {
                if (!WString_Equal(LivePlayers_Cell(row, PLAYERCOLUMN_NAME), &name)) continue;
                LivePlayersList_UpdateRow(self, row, player, force);
                break;
            }
            WString_Destroy(&name);
        }
    }
    FeedbackTask_Think(&self->m_feedbackType);
}

static void LivePlayers_AddWide(UIRow *row, const wchar16 *text)
{
    WString s;
    WString_ConstructText(&s, text);
    UIRow_AddText(row, g_LivePlayerText, &s, g_LivePlayerBack);
    WString_Destroy(&s);
}
static void LivePlayers_AddLabel(UIRow *row, const wchar16 *text)
{
    WString s;
    WString_ConstructText(&s, text);
    UIRow_AddLabel(row, g_LivePlayerText, &s, g_LivePlayerBack);
    WString_Destroy(&s);
}
static void LivePlayers_AddPlayer(UITable *table, const char *name, const WString *team)
{
    UIRow row;
    CString s;
    WString wide;
    UIRow_Construct(&row);
    CString_Init(&s);
    StdString_Assign(&s, name, strlen_(name));
    UI_LocalizeString(&wide, &s);
    UIRow_AddText(&row, g_LivePlayerText, &wide, g_LivePlayerBack);
    WString_Destroy(&wide);
    CString_Free(&s);
    if (team) UIRow_AddLabel(&row, g_LivePlayerText, team, g_LivePlayerBack);
    LivePlayers_AddWide(&row, u" ");
    LivePlayers_AddWide(&row, u" ");
    UIRowVector_PushBack(&table->rows, &row);
    UICellVector_Destroy(&row.cells);
}

/* 0FEDB0: LivePlayersList_Update */
void LivePlayersList_Update(void *list)
{
    LivePlayersList *self = list;
    UITable *table;
    int count = 0;
    if (!self->m_bOpen) return;
    table = UI_FindDialog(LiveUI_Name(LIVEUI_PLAYERS_LIST))->table;
    if (!table) return;
    LivePlayersList_PickSelected(&g_LivePlayers);
    UITable_Clear(table);
    if (!g_bFrontEnd)
        for (const NetPlayer *p = g_GameSession.m_players.begin; p != g_GameSession.m_players.end; p++, count++) LivePlayers_AddPlayer(table, p->info.name, &self->m_teamNames[p->info.team]);
    for (unsigned short index = g_Recent.m_queue.list->first, next; index != RECENT_NONE; index = next) {
        const RecentPlayer *player = &g_Recent.m_players[index];
        next = RecentQueue_Next(&g_Recent.m_queue, index);
        if (!g_bFrontEnd && LivePlayers_FindInSession(&player->user)) continue;
        LivePlayers_AddPlayer(table, player->name, g_bFrontEnd ? NULL : &self->m_teamNames[TEAMNAME_GONE]);
        count++;
    }
    if (count) {
        int found = FALSE;
        if (self->m_name[0]) {
            WString name;
            WString_FromAscii(&name, self->m_name);
            for (unsigned i = 0; i < (unsigned)VECTOR_SIZE(&table->rows); i++) {
                if (!WString_Equal(LivePlayers_Cell(&table->rows.begin[i], PLAYERCOLUMN_NAME), &name)) continue;
                table->selection = i;
                found = TRUE;
                break;
            }
            WString_Destroy(&name);
        }
        Live_UpdateFriends(self, TRUE);
        if (found) return;
    } else {
        UIRow row;
        UIRow_Construct(&row);
        LivePlayers_AddLabel(&row, u"No Recent Players");
        if (!g_bFrontEnd) LivePlayers_AddLabel(&row, u" ");
        LivePlayers_AddWide(&row, u" ");
        LivePlayers_AddWide(&row, u" ");
        UIRowVector_PushBack(&table->rows, &row);
        UICellVector_Destroy(&row.cells);
    }
    LivePlayersList_ForgetPicked(&g_LivePlayers);
}

/* 0FFAD0: LivePlayersList_PickSelected - takes over who is selected in the list; only for a player of the last games */
byte LivePlayersList_PickSelected(LivePlayersList *self)
{
    UITable *table = UI_FindDialog(LiveUI_Name(LIVEUI_PLAYERS_LIST))->table;
    unsigned short index;
    CString name;
    LiveFriend friend_;
    if (!table || (unsigned)table->selection >= (unsigned)VECTOR_SIZE(&table->rows)) return FALSE;
    WString_ToString(&name, LivePlayers_Cell(&table->rows.begin[table->selection], PLAYERCOLUMN_NAME));
    if (!CString_Text(&name)[0] || !g_Recent.m_queue.list->count) {
        CString_Free(&name);
        return FALSE;
    }
    for (index = g_Recent.m_queue.list->first; index != RECENT_NONE; index = RecentQueue_Next(&g_Recent.m_queue, index)) {
        const RecentPlayer *player = &g_Recent.m_players[index];
        if (!CString_EqualsText(&name, player->name)) continue;
        LivePlayersList_ForgetPicked(self);
        memcpy(self->m_name, player->name, sizeof self->m_name);
        self->m_user = player->user;
        if (self->m_friends && XFriends_IsReady(self->m_friends) && XFriends_Find(self->m_friends, player->user, &friend_) >= 0) {
            self->m_bNoRequest = !(friend_.state & (FRIENDSTATE_SENTREQUEST | FRIENDSTATE_RECEIVEDREQUEST));
            self->m_friendState = friend_.state;
        }
        PlayerOptions_Show();
        CString_Free(&name);
        return TRUE;
    }
    CString_Free(&name);
    return FALSE;
}

static UIDialog *PlayerOptions_SetTitle(int dialogName)
{
    UIDialog *dialog = UI_FindDialog(LiveUI_Name(dialogName));
    if (dialog) WString_Set(&dialog->title->text, UI_Localize(g_LivePlayers.m_name));
    return dialog;
}

/* 0FFFD0: PlayerOptions_Show - fills the menus about the player that is picked */
void PlayerOptions_Show(void)
{
    UIDialog *dialog;
    const LivePlayersList *picked = &g_LivePlayers;
    if (g_bSessionHost) {
        PlayerOptions_SetTitle(LIVEUI_SWITCH_CONFIRM);
        PlayerOptions_SetTitle(LIVEUI_KICK_CONFIRM);
        dialog = PlayerOptions_SetTitle(LIVEUI_HOST_OPTIONS);
    } else dialog = PlayerOptions_SetTitle(LIVEUI_PLAYER_OPTIONS);
    if (!dialog) return;
    WString_Set(dialog->table->rows.begin[0].cells.begin->labels.begin, UI_LocalizeText(GameSession_IsMuted(&g_GameSession, &picked->m_user) ? "Unmute Player" : "Mute Player"));
    if (picked->m_bNoRequest) {
        dialog->table->rows.begin[1].flags |= UIROW_DISABLED;
        dialog->table->rows.begin[2].flags |= UIROW_DISABLED;
    } else LiveOptions_ShowFriendRequest(dialog, picked->m_friendState & FRIENDSTATE_SENTREQUEST);
}
