/* live_leaderboard_c2.c - the leaderboards of Counter-Strike on Xbox Live: the statistics of a round are added to those on the server, the
 * menu shows the places of the friends or of all players (decompiled from default.xbe) */
#include "live_leaderboard_c2.h"
#include "live_rows_c2.h"
#define READ_RETRY_TIME 2.0                          /* seconds */
#define RATING_SCALE 100000.0
#define COUNT_SCALE 0.75f
#define COUNT_WIDTH 300.0f
enum { OPTIONS_COLUMN = 1, DETAILS_COLUMN = 1 };
/* texts of the display: the names of the lists (two choices x 5 groups x 3 boards), then "loading", the number of players and what stands before it */
enum { BOARDTEXT_LOADING = 30, BOARDTEXT_COUNT, BOARDTEXT_COUNT_PLACE, BOARDTEXTS_SWITCHED = 30 };
typedef struct { XUID_ user; char name[0x4C]; } LiveFriendEntry;       /* XONLINE_FRIEND */
/* the statistics of this console (hud_c2.h); [0] the round, [1] the match */
typedef struct {
    int favouriteWeapon[2], bestWeapon[2], kills[2], teamKills[2], suicides[2], deaths[2], headshots[2];
    double accuracy[2] __attribute__((aligned(4)));
    int damage[2], shots[2], hits[2], survived;
} __attribute__((packed, aligned(4))) PlayerStatsSummary;
/* the choices of the menu, kept in the profile */
GLOBAL(signed char, g_LeaderboardOptions[3]);        /* 552FC4: friends or all players, group, board */
#define g_bBoardOfWorld g_LeaderboardOptions[0]
GLOBAL(byte, g_bIncompleteRecordSeen);               /* 5BD9E4: read by nothing */
GLOBAL(byte, g_bRoundTimerStarted);                  /* 5BD9DC */
GLOBAL(int, g_LastRoundEvent);                       /* 5BD9E0 */
GLOBAL(Stopwatch, g_RoundTimer);                     /* 5D3598: static in Leaderboard_ReportRound */
GLOBAL(int, g_RoundTimerGuard);                      /* 5D35B8 */
GLOBAL(PlayerStatsSummary, g_PlayerStats);           /* 527058 */
GLOBAL(float, g_flRoundEndFadeTime);                 /* 5BD9D8 */
GLOBAL(Stopwatch, g_RoundEndFadeTimer);              /* 5C9640: static in Xbox_StartRoundEndFade */
GLOBAL(int, g_RoundEndFadeTimerGuard);               /* 5C9660 */
char *strcpy(char *, const char *);
void UIRow_Destroy(UIRow *self);
GLOBAL(cvar_t, cv_bot_difficulty);                   /* 37BF54 */
GLOBAL(int, g_bLiveAwareActive);                     /* 561A98 */
void UTIL_GetPlayerStats(PlayerStatsSummary *s);
void GetSystemTimeAsFileTime(long long *time);
void qsort(void *base, unsigned count, unsigned size, int (*compare)(const void *, const void *));
int XFriends_Find(void *friends, XUID_ player, void *result);
unsigned XFriends_GetCount(void *friends);
int XFriends_Get(void *friends, unsigned index, void *result);
byte UITable_MoveSelection(int delta);
const wchar16 *UI_LocalizeText(const char *text);
int MultiByteToWideChar(int codePage, int flags, const char *text, int length, wchar16 *wide, int size);
void UI_DrawText(const WString *text, void *font, float x, float y, float red, float green, float blue, float alpha, float scaleX, float scaleY, int flags, float maxWidth);

static int IsSignedInUser(const XUID_ *user)
{
    const XUID_ *me = Live_SignedInXuid(&g_XOnline);
    return XUID_SameUser(me, user) && !((Live_SignedInXuid(&g_XOnline)->dwUserFlags ^ user->dwUserFlags) & XONLINE_USER_GUEST_MASK);
}
static void Live_ProcessFrame(void)
{
    Live_Frame(&g_XOnline);
    Scr_F4CD0();
    Session_F79F0(&g_Leaderboard);
}
static void Live_RunFrame(void)
{
    Live_ProcessFrame();
    Live_Render(&g_XOnline);
}
/* a transfer of one slot, or of any slot with slot = -1 */
static int StatsSlots_AreBusy(const int state[STATS_BOARDS], int slot)
{
    if (slot != -1) return state[slot] == STATS_RUNNING;
    return state[0] == STATS_RUNNING || state[1] == STATS_RUNNING || state[2] == STATS_RUNNING;
}

/* 0F7720: Leaderboard_Init */
void Leaderboard_Init(Leaderboard *self)
{
    XLiveStats_Init(&self->stats);
    self->m_screen = 0;
    self->m_step = BOARD_LOADING_FRIENDS;
    self->m_rowCount = 0;
    memset(self->m_records, 0, 0x15C);               /* sic: 3 records and 3 fields of the next */
    self->m_bDetailsShown = FALSE;
    self->m_recordState = BOARD_READ_NONE;
    self->m_bRoundReported = FALSE;
    self->m_bWasOnlineRanked = FALSE;
    self->m_friends = NULL;
    self->m_winStatus = WINSTATUS_ONGOING;
    self->m_bEmpty = TRUE;
}

/* 0F7780: Leaderboard_Construct */
Leaderboard *Leaderboard_Construct(Leaderboard *self)
{
    self->stats.vtbl = &XLiveStats_vtbl;
    XLiveStats_Init(&self->stats);
    CStopwatch_Construct(&self->m_readTimer);
    Leaderboard_Init(self);
    return self;
}

/* 0F7810: Leaderboard_Destruct */
void Leaderboard_Destruct(Leaderboard *self)
{
    Leaderboard_ClearRows(UI_FindDialog("SuperLauncher_LiveLeaderboardDisplay")->table, &g_Leaderboard);
    self->stats.vtbl = &XLiveStats_vtbl;
    XLiveStats_CloseTasks(&self->stats);
}

/* 0F7840: Leaderboard_ClearRows */
void Leaderboard_ClearRows(UITable *table, Leaderboard *self)
{
    if (table) UITable_Clear(table);
    for (unsigned i = 0; i < self->m_rowCount; i++) {
        if (self->m_rows[i]) {
            UIRow_Destroy(self->m_rows[i]);
            free(self->m_rows[i]);
        }
        self->m_rows[i] = NULL;
    }
    self->m_rowCount = 0;
}

/* 0F78B0: Leaderboard_FindRank - the index of the line with this place among those that are loaded, or -1 */
int Leaderboard_FindRank(Leaderboard *self, int rank)
{
    LiveRecord record;
    for (unsigned i = 0; i < self->stats.m_enumReturned; i++) {
        XLiveStats_GetEnumeratedRecord(&self->stats, i, &record);
        if (record.m_x68 == rank) return i;
    }
    return -1;
}

/* 0F7910: Leaderboard_FindMe - the index of the line with the player, or -1 */
int Leaderboard_FindMe(Leaderboard *self)
{
    LiveRecord record;
    for (unsigned i = 0; i < self->stats.m_enumReturned; i++) {
        XLiveStats_GetEnumeratedRecord(&self->stats, i, &record);
        if (IsSignedInUser(&record.user)) return i;
    }
    return -1;
}

/* the records of the player on all boards */
static void Leaderboard_RequestRecords(Leaderboard *self)
{
    XUID_ users[BOARDS];
    int boards[BOARDS];
    for (int i = 0; i < BOARDS; i++) {
        users[i] = *Live_SignedInXuid(&g_XOnline);
        boards[i] = i + 1;
    }
    XLiveStats_ReadStart(BOARDS, &self->stats, users, boards);
    Stopwatch_Restart(&self->m_readTimer);
}

/* 0FB1F0: Leaderboard_ReadStart */
void Leaderboard_ReadStart(Leaderboard *self, byte bRanked)
{
    if (self->m_recordState == BOARD_READING) return;
    self->m_bRanked = bRanked;
    if (self->m_recordState == BOARD_READ) return;
    Leaderboard_RequestRecords(self);
    self->m_recordState = BOARD_READING;
    self->m_bRanked = bRanked;
    self->m_bRoundStarted = FALSE;
}

static void Leaderboard_TakeRecords(Leaderboard *self)
{
    self->m_recordState = BOARD_READ;
    for (int i = 0; i < BOARDS; i++) XLiveStats_GetRecord(&self->stats, i, &self->m_records[i].record);
}
static void Leaderboard_ReportStart(Leaderboard *self)
{
    byte bLeft = FALSE;
    Leaderboard_ReportRound(self, self->m_bRanked, ROUND_STARTED, FALSE, 0, &bLeft);
}

/* the menu */
static void Leaderboard_AddRow(Leaderboard *self, UITable *table, UIRow *row)
{
    self->m_rows[self->m_rowCount++] = row;
    UIRowVector_PushBack(&table->rows, row);
}
static UITable *Leaderboard_ShowTitle(void)
{
    UIDialog *dialog = UI_FindDialog("SuperLauncher_LiveLeaderboardDisplay");
    for (int i = 0; i < BOARDTEXTS_SWITCHED; i++) dialog->backgroundText[i]->color[3] = 0;
    dialog->backgroundText[(g_LeaderboardOptions[0] * BOARD_GROUPS + g_LeaderboardOptions[1]) * BOARDS_PER_GROUP + g_LeaderboardOptions[2]]->color[3] = 1;
    dialog->backgroundText[BOARDTEXT_LOADING]->color[3] = 1;
    dialog->backgroundText[BOARDTEXT_COUNT]->color[3] = 0;
    dialog->backgroundText[BOARDTEXT_COUNT_PLACE]->color[3] = 0;
    return dialog->table;
}
/* one line instead of the list */
static void Leaderboard_ShowStatus(Leaderboard *self, UITable *table, const wchar16 *left, const wchar16 *middle, const wchar16 *right, int glow)
{
    int selection = table->selection;
    UIRow *row;
    Leaderboard_ClearRows(table, self);
    row = UIRow_New();
    LiveBrowse_AddLabel(row, left);
    LiveBrowse_AddLabel(row, middle);
    LiveBrowse_AddLabel(row, right);
    if (glow) for (int i = 0; i < 3; i++) row->cells.begin[i].glow = TRUE;
    Leaderboard_AddRow(self, table, row);
    UITable_MoveSelection(selection);
}
static void Leaderboard_ShowError(Leaderboard *self, UITable *table)
{
    Leaderboard_ShowStatus(self, table, u"Error", u"Retrieving", u"Data", FALSE);
    self->m_step = BOARD_ERROR;
}
static void Leaderboard_ShowWaiting(Leaderboard *self, UITable *table) { Leaderboard_ShowStatus(self, table, u" ", u"Retrieving data...", u" ", TRUE); }
/* a line with nothing but a word in the middle; an empty list is shown as several of them */
static void Leaderboard_AddWord(Leaderboard *self, UITable *table, WString *cell, const char *word)
{
    char text[128];
    UIRow *row = UIRow_New();
    sprintf(text, " ");
    LiveBrowse_AddAscii(row, cell, text);
    sprintf(text, word);
    LiveBrowse_AddAscii(row, cell, text);
    sprintf(text, " ");
    LiveBrowse_AddAscii(row, cell, text);
    Leaderboard_AddRow(self, table, row);
}
static void Leaderboard_AddRecord(Leaderboard *self, UITable *table, const LiveRecord *record, const char *name)
{
    char text[256];
    WString cell;
    UIRow *row = UIRow_New();
    WString_Init(&cell);
    sprintf(text, "%d", record->m_x68);
    LiveBrowse_AddAscii(row, &cell, text);
    sprintf(text, "%s", name);
    LiveBrowse_AddAscii(row, &cell, text);
    sprintf(text, "%d", (int)record->rating);
    LiveBrowse_AddAscii(row, &cell, text);
    Leaderboard_AddRow(self, table, row);
    WString_Destroy(&cell);
}

/* the friends that have a place on the board, best first */
static void Leaderboard_SortFriends(Leaderboard *self)
{
    LiveRecord record;
    int count = 0;
    if (self->stats.m_readState == STATS_DONE && self->stats.m_readCount) {
        g_SortedStat = STATS_PER_USER - 1;
        qsort(self->stats.m_readSpecs, self->stats.m_readCount, sizeof(LiveStatSpec), LiveStatSpec_CompareSorted);
    }
    g_MyFriendRecord = -1;
    for (unsigned i = 0; i < self->stats.m_readCount; i++) {
        XLiveStats_GetRecord(&self->stats, i, &record);
        if (record.rank != RECORD_COMPLETE) g_bIncompleteRecordSeen = TRUE;
        if (record.m_x68 <= 0) continue;
        if (IsSignedInUser(&record.user)) g_MyFriendRecord = count;
        g_FriendRecords[count++] = i;
    }
    g_FriendRecordCount = count;
    self->m_bFriendsSorted = TRUE;
}
/* FALSE: the player is on no page of the list */
static int Leaderboard_ShowFriends(Leaderboard *self)
{
    UITable *table;
    int selection, first = -1, last, count, findMe;
    if (!self->m_bFriendsSorted) Leaderboard_SortFriends(self);
    table = UI_FindDialog("SuperLauncher_LiveLeaderboardDisplay")->table;
    selection = table->selection;
    Leaderboard_ClearRows(table, self);
    count = g_FriendRecordCount;
    if (self->m_findMe) {
        first = g_MyFriendRecord;
        if (first != -1) {
            self->m_firstShown = first + 1;
            selection = 0;
        }
    } else if (self->m_firstShown > 0 && self->m_firstShown <= count) first = self->m_firstShown - 1;
    last = first + BOARD_PAGE - 1;
    if (last >= count) last = count - 1;
    if (first != -1) for (int i = first; i <= last; i++) {
        LiveRecord record;
        LiveFriendEntry friend_;
        XLiveStats_GetRecord(&self->stats, g_FriendRecords[i], &record);
        if (IsSignedInUser(&record.user)) strcpy(friend_.name, Live_FindSignedInUser(&g_XOnline));
        else if (XFriends_Find(self->m_friends, record.user, &friend_) != 0) continue;
        Leaderboard_AddRecord(self, table, &record, friend_.name);
    }
    findMe = self->m_findMe;
    self->m_findMe = FALSE;
    if (findMe && first == -1) return FALSE;
    self->m_bEmpty = g_FriendRecordCount == 0;
    if (self->m_bEmpty) {
        WString cell;
        WString_Init(&cell);
        Leaderboard_AddWord(self, table, &cell, " ");
        Leaderboard_AddWord(self, table, &cell, "NO");
        Leaderboard_AddWord(self, table, &cell, "FRIENDS");
        Leaderboard_AddWord(self, table, &cell, "RANKED");
        WString_Destroy(&cell);
    }
    UITable_MoveSelection(selection);
    return TRUE;
}
/* FALSE: the player is on no page of the list */
static int Leaderboard_ShowWorld(Leaderboard *self)
{
    UITable *table = UI_FindDialog("SuperLauncher_LiveLeaderboardDisplay")->table;
    int selection = table->selection, first, last, findMe;
    LiveRecord record;
    Leaderboard_ClearRows(table, self);
    if (self->m_findMe) {
        first = Leaderboard_FindMe(self);
        if (first != -1) {
            XLiveStats_GetEnumeratedRecord(&self->stats, first, &record);
            self->m_firstShown = record.m_x68;
            selection = 0;
        }
    } else first = Leaderboard_FindRank(self, self->m_firstShown);
    last = Leaderboard_FindRank(self, self->m_firstShown + BOARD_PAGE - 1);
    if (last == -1) last = Leaderboard_FindRank(self, self->stats.m_enumTotal);
    if (first != -1) for (int i = first; i <= last; i++) {
        XLiveStats_GetEnumeratedRecord(&self->stats, i, &record);
        Leaderboard_AddRecord(self, table, &record, record.name);
    }
    self->m_bEmpty = first == -1;
    findMe = self->m_findMe;
    self->m_findMe = FALSE;
    if (findMe && first == -1) return FALSE;
    if (self->m_bEmpty && self->stats.m_enumTotal > 0) {     /* behind the end: a page back */
        UIRow *row = UIRow_New();
        for (int i = 0; i < 3; i++) LiveBrowse_AddLabel(row, u" ");
        Leaderboard_AddRow(self, table, row);
        UITable_MoveSelection(selection);
        Leaderboard_Request(TRUE, FALSE, FALSE, FALSE);
        return TRUE;
    }
    if (self->m_bEmpty) {
        WString cell;
        WString_Init(&cell);
        Leaderboard_AddWord(self, table, &cell, " ");
        Leaderboard_AddWord(self, table, &cell, "LEADERBOARD");
        Leaderboard_AddWord(self, table, &cell, "IS");
        Leaderboard_AddWord(self, table, &cell, "EMPTY");
        WString_Destroy(&cell);
    }
    UITable_MoveSelection(selection);
    return TRUE;
}

/* 0F79F0: Session_F79F0 - Leaderboard_Frame: what the game does with the leaderboards in each frame */
void Session_F79F0(void *leaderboard)
{
    Leaderboard *self = leaderboard;
    XLiveStats_Process(&self->stats);
    for (int i = 0; i < BOARDS; i++) {
        if (self->m_pendingWrites[i] != WRITE_WAITS_FOR_RESET || StatsSlots_AreBusy(self->stats.m_resetState, i)) continue;      /* sic: there are 3 slots */
        XLiveStats_WriteStart(&self->m_records[i].record, i % STATS_BOARDS, &self->stats, FALSE);
        self->m_pendingWrites[i] = WRITE_STARTED;
    }
    if (self->m_recordState == BOARD_READING) {
        if (self->stats.m_readState == STATS_FAILED) {
            if (CStopwatch_GetSeconds(&self->m_readTimer) > READ_RETRY_TIME) Leaderboard_RequestRecords(self);
        } else if (self->stats.m_readState == STATS_DONE) {
            Leaderboard_TakeRecords(self);
            if (self->m_bRoundStarted) {
                Leaderboard_ReportStart(self);
                self->m_bRoundStarted = FALSE;
            }
        }
    }
    if (self->m_screen != BOARDSCREEN_LIST) return;
    if (self->m_step == BOARD_LOADING_FRIENDS) {
        UITable *table = Leaderboard_ShowTitle();
        g_FriendRecordCount = -1;
        if (self->stats.m_readState == STATS_FAILED || self->stats.m_countState == STATS_FAILED) Leaderboard_ShowError(self, table);
        else if (self->stats.m_readState == STATS_DONE) {
            self->m_step = BOARD_FRIENDS;
            self->m_bFriendsSorted = FALSE;
        } else Leaderboard_ShowWaiting(self, table);
    }
    if (self->m_step == BOARD_FRIENDS && !Leaderboard_ShowFriends(self)) {
        ClientUI_Command("open SuperLauncher_LiveLeaderboardUserMissing");
        return;
    }
    if (self->m_step == BOARD_LOADING_WORLD) {
        UITable *table = Leaderboard_ShowTitle();
        if (self->stats.m_enumState == STATS_FAILED) Leaderboard_ShowError(self, table);
        else if (self->stats.m_enumState == STATS_DONE) {
            self->m_firstLoaded = -1;
            if (self->stats.m_enumReturned) {
                LiveRecord record;
                XLiveStats_GetEnumeratedRecord(&self->stats, 0, &record);
                self->m_firstLoaded = record.m_x68;
            }
            self->m_step = BOARD_WORLD;
        } else Leaderboard_ShowWaiting(self, table);
    }
    if (self->m_step == BOARD_WORLD && !Leaderboard_ShowWorld(self)) ClientUI_Command("open SuperLauncher_LiveLeaderboardUserMissing");
}

/* 0FB000: Leaderboard_Think - the number of players on the board */
void Leaderboard_Think(void)
{
    UIDialog *dialog = UI_FindDialog("SuperLauncher_LiveLeaderboardDisplay");
    char number[128];
    wchar16 wide[256];
    WString text;
    const UIRect *place;
    int count;
    if (g_Leaderboard.m_step == BOARD_FRIENDS) {
        count = g_FriendRecordCount;
        if (count == -1) return;
    } else if (g_Leaderboard.m_step == BOARD_WORLD) count = g_Leaderboard.stats.m_enumTotal;
    else return;
    dialog->backgroundText[BOARDTEXT_LOADING]->color[3] = 0;
    dialog->backgroundText[BOARDTEXT_COUNT]->color[3] = 1;
    place = &dialog->backgroundText[BOARDTEXT_COUNT_PLACE]->rect;
    sprintf(number, "%d", count);
    MultiByteToWideChar(0, 0, number, strlen_(number), wide, 255);
    WString_ConstructText(&text, wide);
    UI_DrawText(&text, g_pUIFont, place->left, place->top, 54 / 255.0f, 83 / 255.0f, 107 / 255.0f, 1, COUNT_SCALE, COUNT_SCALE, 0, COUNT_WIDTH);
    WString_Destroy(&text);
}

static int CurrentDifficulty(void)
{
    float difficulty = cv_bot_difficulty.value;
    return difficulty < 0.9f ? 0 : difficulty < 1.9f ? 1 : difficulty < 2.9f ? 2 : 3;
}
/* FALSE: Live did not answer in time */
static int Leaderboard_WaitForRecords(Leaderboard *self)
{
    unsigned end;
    byte bStarted;
    Live_RunFrame();
    end = GetTickCount() + TIMEOUT_STATS;
    while (self->stats.m_readState != STATS_DONE) {
        Sleep_xb(2);
        Live_RunFrame();
        if (GetTickCount() > end) return FALSE;
    }
    Leaderboard_TakeRecords(self);
    bStarted = self->m_bRoundStarted;
    if (!bStarted) return TRUE;
    Leaderboard_ReportStart(self);
    Live_RunFrame();
    end = GetTickCount() + TIMEOUT_STATS;
    while (StatsSlots_AreBusy(self->stats.m_writeState, -1)) {
        Sleep_xb(3);
        Live_RunFrame();
        if (GetTickCount() > end) return FALSE;
    }
    self->m_bRoundStarted = FALSE;
    return TRUE;
}
static int Leaderboard_WaitForReset(Leaderboard *self, int slot)
{
    unsigned end = GetTickCount() + TIMEOUT_STATS;
    while (StatsSlots_AreBusy(self->stats.m_resetState, slot)) {
        Sleep_xb(4);
        Live_RunFrame();
        if (GetTickCount() > end) return FALSE;
    }
    return TRUE;
}
static void LiveRecord_AddRound(LiveRecord *record, byte bWon, int bonus)
{
    const PlayerStatsSummary *round = &g_PlayerStats;        /* [0]: the round */
    record->stat[STAT_KILLS] += round->kills[0];
    record->stat[STAT_TEAM_KILLS] += round->teamKills[0] - round->suicides[0];
    record->stat[STAT_SUICIDES] += round->suicides[0];
    record->stat[STAT_DEATHS] += round->deaths[0];
    record->stat[STAT_SHOTS] += round->shots[0];
    record->stat[STAT_HITS] += round->hits[0];
    if (g_GameSession.m_team == 1 || g_GameSession.m_team == 2) {
        record->stat[STAT_ROUNDS]++;
        if (bWon) record->stat[STAT_ROUNDS_WON]++;
    }
    record->stat[STAT_BONUS] += bonus;
}
static long long LiveRecord_Rating(const LiveRecord *record)
{
    int rounds = record->stat[STAT_ROUNDS];
    if (rounds <= 0) return 0;
    return (long long)(((xreal)record->stat[STAT_KILLS] - 2 * (xreal)record->stat[STAT_TEAM_KILLS] - record->stat[STAT_SUICIDES] + record->stat[STAT_BONUS]) / rounds * RATING_SCALE);
}

/* 0FB300: Leaderboard_ReportRound - adds a round to the 3 boards it counts for.  *pbLeft: the round before was never finished */
void Leaderboard_ReportRound(Leaderboard *self, byte bRanked, int event, byte bWon, int bonus, byte *pbLeft)
{
    RoundRecord records[BOARDS_PER_GROUP], *kept;
    int difficulty;
    if (!(g_RoundTimerGuard & 1)) {
        g_RoundTimerGuard |= 1;
        CStopwatch_Construct(&g_RoundTimer);
    }
    if (!g_bRoundTimerStarted) {
        g_bRoundTimerStarted = TRUE;
        Stopwatch_Restart(&g_RoundTimer);
    }
    CStopwatch_GetSeconds(&g_RoundTimer);            /* shown by a debug version only */
    g_LastRoundEvent = event;
    Stopwatch_Restart(&g_RoundTimer);
    difficulty = CurrentDifficulty();
    if (self->m_recordState == BOARD_READING && !Leaderboard_WaitForRecords(self)) return;
    if (event == ROUND_ENDED) UTIL_GetPlayerStats(&g_PlayerStats);
    kept = bRanked ? self->m_records : &self->m_records[BOARDS_PER_GROUP * (difficulty + 1)];
    memcpy(records, kept, sizeof records);
    for (int i = 0; i < BOARDS_PER_GROUP; i++) {
        LiveRecord *record = &records[i].record;
        int board = bRanked ? i + 1 : BOARDS_PER_GROUP * (difficulty + 1) + i + 1;
        const LiveRecord *old = &self->m_records[board - 1].record;
        int withRating = FALSE;
        record->user = *Live_SignedInXuid(&g_XOnline);
        record->board = board;
        if (event == ROUND_ENDED && !g_PlayerStats.survived) LiveRecord_AddRound(record, bWon, bonus);    /* sic */
        GetSystemTimeAsFileTime(&record->stat10);
        record->stat11 = event;
        *pbLeft = FALSE;
        if (event == ROUND_STARTED && old->stat11 == ROUND_STARTED) {
            record->stat12++;
            *pbLeft = TRUE;
        }
        record->rating = LiveRecord_Rating(record);
        if (record->rating > 0) withRating = (board - 1) % BOARDS_PER_GROUP != 0 || records[0].record.stat[STAT_ROUNDS] > RANKED_ROUNDS_MIN;
        else if (old->rating > 0) {                  /* no longer on the board */
            XLiveStats_LeaderReset(&record->user, &self->stats, i, board);
            if (!Leaderboard_WaitForReset(self, i)) return;
        }
        XLiveStats_WriteStart(record, i, &self->stats, withRating);
    }
    memcpy(kept, records, sizeof records);
    if (event == ROUND_ENDED) self->m_bRoundReported = TRUE;
}

/* 0FBB30: Leaderboard_LoadOptions */
void Leaderboard_LoadOptions(void)
{
    UITable *table = UI_FindDialog("SuperLauncher_LiveLeaderboardOptions")->table;
    for (int i = 0; i < 3; i++) table->rows.begin[i].cells.begin[OPTIONS_COLUMN].choice = g_LeaderboardOptions[i];
    g_Leaderboard.m_screen = BOARDSCREEN_OPTIONS;
    if (!g_Leaderboard.m_friends) LiveEngine_OpenFriends(g_XOnline.engine, Live_SignedInUserIndex(&g_XOnline), &g_Leaderboard.m_friends);
}

/* 0FBBC0: Leaderboard_Request - the menu wants another page, or another board (reload) */
void Leaderboard_Request(int pageUp, int pageDown, int reload, int findMe)
{
    Leaderboard *self = &g_Leaderboard;
    int board = g_LeaderboardOptions[1] * BOARDS_PER_GROUP + g_LeaderboardOptions[2] + 1;
    self->m_findMe = findMe;
    self->m_screen = BOARDSCREEN_LIST;
    if (!g_bBoardOfWorld) {
        XUID_ users[STATS_USERS_MAX];
        int boards[STATS_USERS_MAX];
        LiveFriendEntry friend_;
        if (pageUp) self->m_firstShown -= BOARD_PAGE;
        else if (!pageDown) self->m_firstShown = 1;
        else if (self->m_firstShown + BOARD_PAGE <= g_FriendRecordCount) self->m_firstShown += BOARD_PAGE;
        if (self->m_firstShown < 1) self->m_firstShown = 1;
        if (reload) self->m_firstLoaded = self->m_firstShown = -1;
        while (!XFriends_IsReady(self->m_friends)) {
            Live_RunFrame();
            Sleep_xb(2);
        }
        if (self->m_firstLoaded != -1) return;
        users[0] = *Live_SignedInXuid(&g_XOnline);
        boards[0] = board;
        for (unsigned i = 0; i < XFriends_GetCount(self->m_friends); i++) {
            XFriends_Get(self->m_friends, i, &friend_);
            users[i + 1] = friend_.user;
            boards[i + 1] = board;
        }
        XLiveStats_ReadStart(XFriends_GetCount(self->m_friends) + 1, &self->stats, users, boards);
        XLiveStats_LeaderCountEnumerate(&self->stats, board);
        self->m_step = BOARD_LOADING_FRIENDS;
        self->m_firstLoaded = self->m_firstShown = 1;
        return;
    }
    if (pageUp) self->m_firstShown -= BOARD_PAGE;
    else if (pageDown) self->m_firstShown += BOARD_PAGE;
    else self->m_firstShown = 1;
    if (self->m_firstShown < 1) self->m_firstShown = 1;
    if (findMe) {
        int me = Leaderboard_FindMe(self);
        if (me == -1) reload = TRUE;
        else {
            LiveRecord record;
            XLiveStats_GetEnumeratedRecord(&self->stats, me, &record);
            self->m_firstShown = record.m_x68;
        }
    }
    if (reload) {
        self->m_firstLoaded = -1;
        self->m_firstShown = 1;
    }
    {
        int first = self->m_firstLoaded, end = first + self->stats.m_enumReturned, last = self->m_firstShown + BOARD_PAGE - 1;
        if (first != -1 && self->m_firstShown >= first && (last <= end || end - 1 >= (int)self->stats.m_enumTotal)) return;    /* loaded already */
    }
    self->m_firstLoaded = self->m_firstShown - BOARD_LOAD / 2;
    if (self->m_firstLoaded < 1) self->m_firstLoaded = 1;
    {
        XUID_ me = *Live_SignedInXuid(&g_XOnline);
        XLiveStats_LeaderBoardEnumerate(&self->stats, BOARD_LOAD, board, self->m_firstLoaded, self->m_findMe ? &me : NULL);
    }
    self->m_step = BOARD_LOADING_WORLD;
}

static void Details_SetText(UITable *table, int row, const WString *text) { WString_Copy(&table->rows.begin[row].cells.begin[DETAILS_COLUMN].labels.begin[0], text); }
static void Details_ConvertText(WString *text, const char *ascii)
{
    CString s;
    WString wide;
    CString_Init(&s);
    StdString_Assign(&s, ascii, strlen_(ascii));
    UI_LocalizeString(&wide, &s);
    WString_Copy(text, &wide);
    WString_Destroy(&wide);
    CString_Free(&s);
}

/* 0FBF40: Leaderboard_ShowDetails - of the line that is picked in the list */
void Leaderboard_ShowDetails(void)
{
    enum { DETAIL_NAME, DETAIL_RANK, DETAIL_KILLS, DETAIL_DEATHS, DETAIL_ROUNDS_WON, DETAIL_ROUNDS, DETAIL_ACCURACY };
    Leaderboard *self = &g_Leaderboard;
    LiveRecord record;
    UITable *table;
    char ascii[256];
    WString text;
    if (self->m_bEmpty) return;
    ClientUI_Command("open SuperLauncher_LiveLeaderboardDisplayDetails");
    self->m_bDetailsShown = TRUE;
    g_DetailsRow = UI_FindDialog("SuperLauncher_LiveLeaderboardDisplay")->table->selection;
    if (self->m_step == BOARD_FRIENDS) {
        LiveFriendEntry friend_;
        XLiveStats_GetRecord(&self->stats, g_FriendRecords[g_DetailsRow + self->m_firstShown - 1], &record);
        if (IsSignedInUser(&record.user)) strcpy(friend_.name, Live_FindSignedInUser(&g_XOnline));
        else if (XFriends_Find(self->m_friends, record.user, &friend_) != 0) return;
        strcpy(record.name, friend_.name);
    } else XLiveStats_GetEnumeratedRecord(&self->stats, g_DetailsRow - self->m_firstLoaded + self->m_firstShown, &record);
    self->m_shownPlayer = record.user;
    table = UI_FindDialog("SuperLauncher_LiveLeaderboardDisplayDetails")->table;
    {
        const struct { int row, value; } numbers[] = { { DETAIL_RANK, record.m_x68 }, { DETAIL_KILLS, record.stat[STAT_KILLS] }, { DETAIL_DEATHS, record.stat[STAT_DEATHS] },
            { DETAIL_ROUNDS_WON, record.stat[STAT_ROUNDS_WON] }, { DETAIL_ROUNDS, record.stat[STAT_ROUNDS] } };
        CString name;
        sprintf(ascii, "%s", record.name);
        CString_Init(&name);
        StdString_Assign(&name, ascii, strlen_(ascii));
        UI_LocalizeString(&text, &name);
        CString_Free(&name);
        Details_SetText(table, DETAIL_NAME, &text);
        for (int i = 0; i < 5; i++) {
            sprintf(ascii, "%d", numbers[i].value);
            Details_ConvertText(&text, ascii);
            Details_SetText(table, numbers[i].row, &text);
        }
    }
    if (record.stat[STAT_SHOTS] > 0) {
        sprintf(ascii, "%.2f%%", (double)((xreal)record.stat[STAT_HITS] * 100 / record.stat[STAT_SHOTS]));
        Details_ConvertText(&text, ascii);
    } else WString_Set(&text, UI_LocalizeText("No shots fired."));
    Details_SetText(table, DETAIL_ACCURACY, &text);
    self->m_screen = BOARDSCREEN_DETAILS;
    self->m_step = BOARD_LOADING_FRIENDS;
    WString_Destroy(&text);
}

/* 0FBAC0: Xbox_StatsAvailable - a game over Live counts with 6 players or more in the two teams */
byte Xbox_StatsAvailable(void)
{
    int players;
    if (!g_bMatchRegistered || !g_LiveMatch.m_session.attributes[MATCH_TRACK_STATS].value) return FALSE;
    players = g_GameSession.m_team == 1 || g_GameSession.m_team == 2;
    for (const NetPlayer *p = g_GameSession.m_players.begin; p != g_GameSession.m_players.end; p++) if (p->info.team == 1 || p->info.team == 2) players++;
    return players >= 6;
}

/* which boards a game counts for.  FALSE: none */
static int Stats_GetGameType(byte *pbRanked)
{
    *pbRanked = FALSE;
    if (!Launch_HasData()) return FALSE;
    if (g_iGameMode == 3) {
        g_Leaderboard.m_bWasOnlineRanked = TRUE;
        return TRUE;
    }
    if (g_iGameMode != 5) return FALSE;
    *pbRanked = TRUE;
    return g_Leaderboard.m_bWasOnlineRanked;
}

/* 0FC690: Xbox_StatsStart - a round begins */
void Xbox_StatsStart(void)
{
    byte bRanked;
    if (!g_bLiveAwareActive) return;
    if (g_Leaderboard.m_winStatus < WINSTATUS_ROUND_END && !g_bRoundEnded) {
        g_bStatsStartWaits = TRUE;
        return;
    }
    if (!Stats_GetGameType(&bRanked)) return;
    Leaderboard_ReadStart(&g_Leaderboard, bRanked);
    g_Leaderboard.m_bRoundReported = FALSE;
}

/* 0FC710: Xbox_StatsFlush - a round is over.  wait: until everything is written */
void Xbox_StatsFlush(int wait)
{
    byte bRanked, bWon = FALSE, bLeft = FALSE;
    int status;
    if (!g_bLiveAwareActive || !Stats_GetGameType(&bRanked)) return;
    status = g_Leaderboard.m_winStatus;
    if (!(byte)wait && status == WINSTATUS_ONGOING) return;
    if (g_GameSession.m_team == 1) bWon = status == WINSTATUS_TERRORISTS;
    else if (g_GameSession.m_team == 2) bWon = status == WINSTATUS_CTS;
    Leaderboard_ReportRound(&g_Leaderboard, bRanked, ROUND_ENDED, bWon, bWon, &bLeft);
    if (g_Leaderboard.m_winStatus < WINSTATUS_ROUND_END && g_bRoundEnded && g_bStatsStartWaits) {
        Xbox_StatsStart();
        g_bStatsStartWaits = FALSE;
    }
    g_bRoundEnded = g_bRoundWon = FALSE;
    if (!(byte)wait) return;
    for (;;) {
        Live_RunFrame();
        if (!StatsSlots_AreBusy(g_Leaderboard.stats.m_writeState, -1)) break;
        Sleep_xb(2);
    }
}

/* 0FC870: Xbox_StartRoundEndFade */
void Xbox_StartRoundEndFade(int iWinStatus, float flTime)
{
    if (!(g_RoundEndFadeTimerGuard & 1)) {
        g_RoundEndFadeTimerGuard |= 1;
        CStopwatch_Construct(&g_RoundEndFadeTimer);
    }
    if (iWinStatus != WINSTATUS_ONGOING && g_flRoundEndFadeTime > 1.0 && CStopwatch_GetSeconds(&g_RoundEndFadeTimer) < g_flRoundEndFadeTime) return;    /* one is running */
    g_flRoundEndFadeTime = flTime;
    if (flTime > 1.0) Stopwatch_Restart(&g_RoundEndFadeTimer);
    g_Leaderboard.m_winStatus = iWinStatus;
}
