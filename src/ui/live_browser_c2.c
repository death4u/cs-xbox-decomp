/* live_browser_c2.c - the menus of Xbox Live that find a game: Quick Match, OptiMatch with its list of sessions, joining a friend; hosting
 * a game; the frame of all of it (decompiled from default.xbe) */
#include "xlive_match_c2.h"
#include "live_browser_c2.h"
enum { MAP_CBBLE = 3, MAP_RANDOM = 20 };
enum { PRESET_CUSTOM = 4, OPTIONS_ROW_PRESET = 6 };
enum { DATA_RATE_LOW = 96000, DATA_RATE_MEDIUM = 128000, DATA_RATE_HIGH = 256000 };       /* bits per second: the signs for a connection */
#define REJOIN_TIMEOUT 120.0                         /* seconds */
#define DETAIL_SCALE 0.75f
#define DETAIL_WIDTH 300.0f
char *strstr(const char *, const char *);
int toupper(int);
int unlink_xb(const char *name);
typedef struct w_file FILE;
FILE *fopen(const char *, const char *);
unsigned fwrite(const void *, unsigned, unsigned, FILE *);
int fclose(FILE *);
int MultiByteToWideChar(int codePage, int flags, const char *text, int length, wchar16 *wide, int size);
void Cmd_AddCommand(const char *name, void (*function)(void));
LaunchData *GetLaunchData(void);
int XFriends_Find(void *friends, XUID_ player, void *result);
int Profile_Save(void *profile);
void MapCycle_PickRandom(const char *notThis, char *name);
void UI_AddMaxPlayers(char *command);
byte UITable_MoveSelection(int delta);
const char *UITable_CollectValues(UITable *table, int column, byte all);
UICell *UICell_CopyConstruct(UICell *self, const UICell *from);
void UICell_Destroy(UICell *self);
void UIRow_Destroy(UIRow *self);
void UI_DrawText(const WString *text, void *font, float x, float y, float red, float green, float blue, float alpha, float scaleX, float scaleY, int flags, float maxWidth);
int Font_GetTextExtent(void *font, const wchar16 *text, float *width, float *height, int firstLineOnly);
static const XNetId g_ThisVersion = { VERSION_SECURE, 0 };

static UITable *LiveBrowse_Table(void) { return UI_FindDialog("SuperLauncher_LiveBrowseSessions")->table; }
static SearchResult *LiveBrowse_Result(unsigned index) { return index < g_LiveMatch.m_query.count ? &g_LiveMatch.m_query.results[index] : NULL; }
static int HostStats_IsThisVersion(const HostStats *stats) { return XNetId_Equal(&stats->version, &g_ThisVersion); }
static int LiveMatch_SearchHasResults(void) { return g_LiveMatch.m_searchState == SEARCH_PROBING || g_LiveMatch.m_searchState == SEARCH_FINISHED; }
static void Live_OpenDialog(const char *frontEnd, const char *inGame) { ClientUI_Command(g_XOnline.fromLauncher ? frontEnd : inGame); }

/* 0F4840: LiveBrowse_ClearRows */
void LiveBrowse_ClearRows(UITable *table)
{
    if (table) UITable_Clear(table);
    for (unsigned i = 0; i < g_LiveBrowseRowCount; i++) {
        if (g_LiveBrowseRows[i]) {
            UIRow_Destroy(g_LiveBrowseRows[i]);
            free(g_LiveBrowseRows[i]);
        }
        g_LiveBrowseRows[i] = NULL;
    }
    g_LiveBrowseRowCount = 0;
}

/* 0F48C0: LiveBrowse_AddRow */
void LiveBrowse_AddRow(UITable *table, UIRow *row)
{
    g_LiveBrowseRows[g_LiveBrowseRowCount++] = row;
    UIRowVector_PushBack(&table->rows, row);
}

static UIRow *UIRow_New(void)
{
    UIRow *row = malloc(sizeof *row);
    if (row) UIRow_Construct(row);
    return row;
}
static void LiveBrowse_AddLabel(UIRow *row, const wchar16 *text)
{
    WString s;
    WString_ConstructText(&s, text);
    UIRow_AddLabel(row, g_LiveBrowseText, &s, g_LiveBrowseBack);
    WString_Destroy(&s);
}
/* the next cell; the text goes into the same string object as that of the cell before */
static void LiveBrowse_AddAscii(UIRow *row, WString *cell, const char *text)
{
    CString s;
    WString wide;
    CString_Init(&s);
    StdString_Assign(&s, text, strlen_(text));
    UI_LocalizeString(&wide, &s);
    WString_Copy(cell, &wide);
    WString_Destroy(&wide);
    CString_Free(&s);
    UIRow_AddLabel(row, g_LiveBrowseText, cell, g_LiveBrowseBack);
}

/* 0F47F0: LiveQuickMatch_Start */
void LiveQuickMatch_Start(void)
{
    g_LiveMatchSubState = 0;
    g_SelectedSession = 0;
    XLiveMatch_QueryStandard(&g_LiveMatch, LIVE_ANY, LIVE_ANY, LIVE_ANY, LIVE_ANY, LIVE_ANY, LIVE_ANY, LIVE_ANY);
}

/* 0F48E0: LiveBrowse_Start */
void LiveBrowse_Start(void)
{
    static const wchar16 *const status[] = { u"Please wait...", u"....", u"Searching", u" " };
    const long long *f = g_LiveFilters;
    UITable *table;
    UIRow *row;
    g_bLiveBrowserOpen = TRUE;
    g_LiveMatchState = LIVEMATCH_BROWSE;
    g_LiveMatchSubState = 0;
    g_SelectedSession = 0;
    XLiveMatch_QueryStandard(&g_LiveMatch, f[0], f[1], f[2], f[3], f[4], f[5], f[6]);
    Stopwatch_Restart(&g_LiveSearchTimer);
    table = LiveBrowse_Table();
    LiveBrowse_ClearRows(table);
    row = UIRow_New();
    for (int i = 0; i < 4; i++) LiveBrowse_AddLabel(row, status[i]);
    for (int i = 0; i < 4; i++) row->cells.begin[i].glow = TRUE;
    LiveBrowse_AddRow(table, row);
}

static long long LiveFilter(int value) { return value == -1 ? LIVE_ANY : (long long)(unsigned)value; }

/* 0F4BD0: LiveBrowse_Search - -1: the setting does not matter */
void LiveBrowse_Search(int f0, int f1, int f2, int f3, int f4, int f5, int f6)
{
    g_LiveFilters[0] = LiveFilter(f0);
    g_LiveFilters[1] = LiveFilter(f1);
    g_LiveFilters[2] = LiveFilter(f2);
    g_LiveFilters[3] = LiveFilter(f3);
    g_LiveFilters[4] = LiveFilter(f4);
    g_LiveFilters[5] = LiveFilter(f5);
    g_LiveFilters[6] = LiveFilter(f6);
    LiveBrowse_Start();
}

/* the list of friends is open as long as the list of sessions is */
static void LiveBrowse_UpdateFriends(void)
{
    if (!g_bLiveBrowserOpen) {
        if (!g_pBrowseFriends || !XFriends_IsReady(g_pBrowseFriends)) return;
        XFriends_Close(g_pBrowseFriends);
        g_pBrowseFriends = NULL;
    } else if (!g_pBrowseFriends) {
        if (g_XOnline.engine) LiveEngine_OpenFriends(g_XOnline.engine, Live_SignedInUserIndex(&g_XOnline), &g_pBrowseFriends);
    } else if (XFriends_IsReady(g_pBrowseFriends) && XFriends_HasChanged(g_pBrowseFriends)) XFriends_Refresh(g_pBrowseFriends);
}

static void LiveHost_UpdateStats(void)
{
    const XUID_ *xuid = Live_SignedInXuid(&g_XOnline);
    if (!xuid) return;
    g_HostStats.version = g_ThisVersion;
    g_HostStats.secondsLeft = g_iRoundSecondsLeft;
    g_HostStats.roundsLeft = (int)g_LiveMatch.m_session.attributes[MATCH_MAX_ROUNDS].value - g_nRoundsPlayed;
    g_HostStats.host = *xuid;
    g_LiveMatch.m_qosData = &g_HostStats;
    g_LiveMatch.m_qosDataSize = sizeof g_HostStats;
    MatchSession_SetQosData(&g_LiveMatch.m_session, sizeof g_HostStats, &g_HostStats);
}

/* Quick Match: the first session that answers.  TRUE: one was picked, or there is none */
static int LiveQuickMatch_Pick(void)
{
    int allTried = TRUE;
    unsigned i;
    for (i = 0; i < g_LiveMatch.m_query.count; i++) {
        unsigned upBps, downBps;
        unsigned short size;
        HostStats *stats = NULL;
        const XNetId *wanted;
        int probe;
        if (g_SessionTried[i]) continue;
        allTried = FALSE;
        probe = XLiveMatch_GetProbe(&upBps, &downBps, &size, &stats, &g_LiveMatch, i);
        if (probe == PROBE_REFUSED) g_SessionTried[i] = TRUE;
        if ((probe != PROBE_CONTACTED && probe != PROBE_DONE) || !stats) continue;
        wanted = probe == PROBE_DONE ? &g_XbeFileTime : &g_ThisVersion;      /* sic: two notions of the same version */
        if (XNetId_Equal(&stats->version, wanted)) break;
        g_SessionTried[i] = TRUE;
    }
    if (i == g_LiveMatch.m_query.count) {
        if (!allTried) return FALSE;
        ClientUI_Command("swap SuperLauncher_LiveQuickMatchNone");
        g_LiveMatchSubState = 3;
        return TRUE;
    }
    g_SelectedSession = i;
    g_ReserveResult = RESERVE_NO_ANSWER;
    LiveBrowse_Connect(FALSE, FALSE);
    ClientUI_Command("swap SuperLauncher_LiveQuickMatchJoining");
    g_LiveMatchSubState = 2;
    return TRUE;
}
static void LiveQuickMatch_Frame(void)
{
    if (!LiveMatch_SearchHasResults()) return;
    if (g_LiveMatchSubState == 0) {
        g_LiveMatchSubState = 1;
        g_SelectedSession = 0;
        if (g_LiveMatch.m_query.count > 0) memset(g_SessionTried, 0, SEARCH_RESULTS_MAX);
    }
    if (g_LiveMatchSubState == 1) LiveQuickMatch_Pick();
    if (g_LiveMatchSubState != 2) return;
    switch (g_ReserveResult) {
    case RESERVE_FAILED: case RESERVE_REFUSED:       /* the next one */
        g_SessionTried[g_SelectedSession] = TRUE;
        g_LiveMatchSubState = 1;
        break;
    case RESERVE_ACCEPTED: LiveBrowse_Connect(FALSE, FALSE); break;
    }
}

static void LiveBrowse_AddSession(UITable *table, unsigned index)
{
    const SearchResult *result = LiveBrowse_Result(index);
    unsigned upBps, downBps = 0;
    unsigned short size;
    HostStats *stats = NULL;
    char text[200], title[64];
    CString players;
    WString cell;
    int probe = XLiveMatch_GetProbe(&upBps, &downBps, &size, &stats, &g_LiveMatch, index);
    UIRow *row;
    if (stats && g_SessionIsFriend[index] == 0xFF && g_pBrowseFriends && XFriends_IsReady(g_pBrowseFriends)) {
        char friend_[0x58];
        g_SessionIsFriend[index] = XFriends_Find(g_pBrowseFriends, stats->host, friend_) == 0;
    }
    row = UIRow_New();
    LiveBrowse_AddLabel(row, result->hostName);
    sprintf(text, "%d/%d(%d)", (int)result->players, (int)result->maxPlayers, result->publicFilled);
    CString_Init(&players);
    StdString_Assign(&players, text, strlen_(text));
    UI_LocalizeString(&cell, &players);
    CString_Free(&players);
    UIRow_AddLabel(row, g_LiveBrowseText, &cell, g_LiveBrowseBack);
    LiveBrowse_AddAscii(row, &cell, Map_TitleFromIndex((int)result->map, title));
    if (!stats) LiveBrowse_AddAscii(row, &cell, "???");
    else if (!HostStats_IsThisVersion(stats)) LiveBrowse_AddAscii(row, &cell, "VERSION");
    else if (probe == PROBE_DONE || probe == PROBE_CONTACTED)
        LiveBrowse_AddLabel(row, downBps < DATA_RATE_LOW ? u"/152/" : downBps < DATA_RATE_MEDIUM ? u"/153/" : downBps < DATA_RATE_HIGH ? u"/154/" : u"/155/");
    LiveBrowse_AddRow(table, row);
    WString_Destroy(&cell);
}
static void LiveBrowse_ShowSessions(void)
{
    UITable *table = LiveBrowse_Table();
    int selection = table->selection;
    unsigned count;
    LiveBrowse_ClearRows(table);
    count = g_LiveMatch.m_query.count;
    for (unsigned i = 0; i < count; i++) LiveBrowse_AddSession(table, i);
    UITable_MoveSelection(selection);
}
static void LiveBrowse_Frame(void)
{
    if (!LiveMatch_SearchHasResults()) return;
    switch (g_LiveMatchSubState) {
    case 0:
        g_SelectedSession = 0;
        if (g_LiveMatch.m_query.count == 0) {
            ClientUI_Command("swap SuperLauncher_LiveNoSessionFound");
            g_LiveMatchSubState = 2;
            break;
        }
        memset(g_SessionIsFriend, 0xFF, SEARCH_RESULTS_MAX);
        g_LiveMatchSubState = 1;
        LiveBrowse_ShowSessions();
        break;
    case 1: LiveBrowse_ShowSessions(); break;
    case 3:
        LiveBrowse_Connect(FALSE, FALSE);
        g_LiveMatchSubState = 6;
        break;
    case 6:
        if (g_ReserveResult == RESERVE_FAILED || g_ReserveResult == RESERVE_REFUSED) g_LiveMatchSubState = 4;
        else if (g_ReserveResult == RESERVE_ACCEPTED) {
            ClientUI_Command("swap SuperLauncher_LiveOptiMatchMatchJoining");
            LiveBrowse_Connect(FALSE, FALSE);
        }
        break;
    }
}

static void LiveFriend_Frame(void)
{
    if (g_LiveMatch.m_friendState != 2 && g_LiveMatch.m_friendState != SEARCH_FINISHED) return;
    if (g_LiveMatchSubState == 0) {
        if (g_LiveMatch.m_friendState != SEARCH_FINISHED) {
            Live_OpenDialog("swap SuperLauncher_LiveJoinFriendMissing", "swap InGame_LiveJoinFriendMissing");
            g_LiveMatchSubState = 5;
            return;
        }
        g_LiveMatchSubState = 1;
    }
    if (g_LiveMatchSubState == 1) {
        Live_OpenDialog("swap SuperLauncher_LiveJoinFriendJoining", "swap InGame_LiveJoinFriendJoining");
        g_LiveMatchSubState = 2;
    }
    if (g_LiveMatchSubState == 2) {
        LiveFriend_Connect();
        g_LiveMatchSubState = 3;
    }
    if (g_LiveMatchSubState != 3) return;
    switch (g_ReserveResult) {
    case RESERVE_FAILED:
        Live_OpenDialog("swap SuperLauncher_LiveJoinFriendMissing", "swap InGame_LiveJoinFriendMissing");
        g_LiveMatchSubState = 4;
        break;
    case RESERVE_ACCEPTED: LiveFriend_Connect(); break;
    case RESERVE_REFUSED:
        Live_OpenDialog("swap SuperLauncher_LiveJoinFriendFull", "swap InGame_LiveJoinFriendFull");
        g_LiveMatchSubState = 4;
        break;
    }
}

/* the host has started a new map: find his new session */
static void LiveRejoin_Frame(void)
{
    if (g_LiveMatch.m_rebootState != 2 && g_LiveMatch.m_rebootState != SEARCH_FINISHED) return;
    if (g_LiveMatchSubState == 0) {
        if (!XLiveMatch_QueryRebootGetResult(&g_LiveMatch)) {
            if (CStopwatch_GetSeconds(&g_LiveSearchTimer) > REJOIN_TIMEOUT) {
                g_LiveMatchSubState = 10;
                ClientUI_Command("open InGame_LiveRejoinFailed");
            } else XLiveMatch_QueryRebootSession(&g_LiveMatch, GetLaunchData()->sessionId);
            return;
        }
        g_ReserveResult = RESERVE_ACCEPTED;
        LiveBrowse_Connect(FALSE, TRUE);
        g_LiveMatchSubState = 1;
    }
    if (g_LiveMatchSubState != 1) return;
    switch (g_ReserveResult) {
    case RESERVE_FAILED: case RESERVE_REFUSED: g_LiveMatchSubState = 11; break;
    case RESERVE_ACCEPTED:
        LiveBrowse_Connect(FALSE, TRUE);
        g_LiveMatchSubState = 12;
        break;
    }
}

/* 0F4CD0: Scr_F4CD0 - the frame of everything that finds or hosts a game over Live */
void Scr_F4CD0(void)
{
    int created = FALSE;
    XLiveMatch_Process(&created, &g_LiveMatch);
    LiveBrowse_UpdateFriends();
    if (g_XOnline.signedOn) {
        if (!g_BandwidthState) Bandwidth_Start();
        if (g_XOnline.hasInvite && g_LiveMatchState != LIVEMATCH_INVITED) Live_ShowAcceptedInvite();
    }
    if (g_LiveHostState == 1) {
        if (created) {
            g_bMatchRegistered = TRUE;
            g_LiveHostState = 2;
        }
        return;
    }
    if (g_bMatchRegistered) LiveHost_UpdateStats();
    else Qos_Listen(g_bListenAsGuest, g_GuestListenId, 0);
    switch (g_LiveMatchState) {
    case LIVEMATCH_QUICK: LiveQuickMatch_Frame(); break;
    case LIVEMATCH_BROWSE: LiveBrowse_Frame(); break;
    case LIVEMATCH_FRIEND: LiveFriend_Frame(); break;
    case LIVEMATCH_REJOIN: LiveRejoin_Frame(); break;
    }
}

static void ReleaseMap_Write(const char *command)
{
    FILE *file;
    unlink_xb("T:\\releasemap.txt");
    file = fopen("Z:\\releasemap.txt", "wb");
    fwrite(command, strlen_(command) + 1, 1, file);
    fclose(file);
}

/* 0F5890: LiveHost_Start - restarts the console as a host, with the settings of the menus */
void LiveHost_Start(void)
{
    static const char *const presets[] = {
        "+mp_match_option_preset 1 +mp_timelimit 0 +mp_maxrounds 7 +mp_winlimit 4 +mp_roundtime 5 +mp_freezetime 12 +mp_buytime 9999 +mp_startmoney 6000 +mp_friendlyfire 0 +mp_c4timer 45",
        "+mp_match_option_preset 2 +mp_timelimit 0 +mp_maxrounds 7 +mp_winlimit 4 +mp_roundtime 5 +mp_freezetime 6 +mp_buytime 1.5 +mp_startmoney 800 +mp_friendlyfire 0 +mp_c4timer 45",
        "+mp_match_option_preset 3 +mp_timelimit 0 +mp_maxrounds 12 +mp_winlimit 7 +mp_roundtime 3 +mp_freezetime 10 +mp_buytime 0.25 +mp_startmoney 800 +mp_friendlyfire 1 +mp_c4timer 35",
        "+mp_match_option_preset 4 +mp_timelimit 0 +mp_maxrounds 12 +mp_winlimit 7 +mp_roundtime 3 +mp_freezetime 6 +mp_buytime 0.25 +mp_startmoney 800 +mp_friendlyfire 0 +mp_c4timer 35",
    };
    char options[4096], all[4096], command[4096], line[4096], map[100], random[128];
    const char *details = "";
    UITable *table = UI_FindDialog("SuperLauncher_LiveServerOptions")->table;
    unsigned preset;
    UICell name;
    LaunchData launch;
    sprintf(options, "%s", UITable_CollectValues(table, 1, FALSE));
    preset = table->rows.begin[OPTIONS_ROW_PRESET].cells.begin[1].choice;
    if (preset == PRESET_CUSTOM) details = UITable_CollectValues(UI_FindDialog("SuperLauncher_LiveServerCustomOptions")->table, 1, TRUE);
    else if (preset < PRESET_CUSTOM) details = presets[preset];
    sprintf(all, "%s %s", options, details);
    table = UI_FindDialog("SuperLauncher_LiveServerMapList")->table;
    UICell_CopyConstruct(&name, table->rows.begin[table->selection].cells.begin);
    strcpy_(map, CString_Text(name.values.begin));
    strcpy_(g_szNextMap, map);
    if (strstr(map, "random")) {
        MapCycle_PickRandom("", random);
        strcpy_(map, "random_");
        strcpy_(map + strlen_(map), random);
        strcpy_(g_szNextMap, random);
    }
    sprintf(command, "+map %s %s", map, all);
    UI_AddMaxPlayers(command);
    sprintf(line, "%s\r\n", command);
    ReleaseMap_Write(line);
    memset(&launch, 0, sizeof launch);
    launch.mode = LAUNCH_MODE_LIVE;
    launch.hasHost = FALSE;
    Sys_RelaunchGame(&launch);
    UICell_Destroy(&name);
}

static void MatchAttribute_Set(int index, long long value)
{
    g_LiveMatch.m_session.attributes[index].value = value;
    g_LiveMatch.m_session.attributes[index].set = TRUE;
}

/* 0F5BB0: Live_HostMatch - registers this console's game with Live */
void Live_HostMatch(const MatchSetup *setup)
{
    MatchSession *session = &g_LiveMatch.m_session;
    int playsHere = setup->dedicated == 0;
    session->publicFilled = playsHere;
    session->publicOpen = (int)setup->maxPlayers - (int)setup->friendSlots - playsHere;
    session->privateFilled = 0;
    session->privateOpen = (int)setup->friendSlots;
    MatchAttribute_Set(MATCH_FRIENDLY_FIRE, setup->friendlyFire);
    MatchAttribute_Set(MATCH_DEDICATED, setup->dedicated);
    MatchAttribute_Set(MATCH_TRACK_STATS, setup->trackStats);
    MatchAttribute_Set(MATCH_MAX_PLAYERS, setup->maxPlayers);
    MatchAttribute_Set(MATCH_PLAYERS, setup->players);
    MatchAttribute_Set(MATCH_GAME_TYPE, setup->gameType);
    MatchAttribute_Set(MATCH_TIME_LIMIT, setup->timeLimit);
    MatchAttribute_Set(MATCH_MAX_ROUNDS, setup->maxRounds);
    MatchAttribute_Set(MATCH_WIN_LIMIT, setup->winLimit);
    MatchAttribute_Set(MATCH_ROUND_TIME, setup->roundTime);
    MatchAttribute_Set(MATCH_FREEZE_TIME, setup->freezeTime);
    MatchAttribute_Set(MATCH_START_MONEY, setup->startMoney);
    MatchAttribute_Set(MATCH_TIME_LEFT, setup->timeLeft);
    MatchAttribute_Set(MATCH_ROUNDS_LEFT, setup->roundsLeft);
    MatchAttribute_Set(MATCH_SECONDS_LEFT, setup->secondsLeft);
    MatchAttribute_Set(MATCH_BUY_TIME, setup->buyTime);
    MatchAttribute_Set(MATCH_PLAYER_VOTING, setup->playerVoting);
    wcscpy_xb(session->hostName, setup->hostName);
    session->attributes[MATCH_HOST_NAME].set = TRUE;
    MatchAttribute_Set(MATCH_MAP, setup->map);
    MatchAttribute_Set(MATCH_BOMB_MAP, setup->bombMap);
    MatchAttribute_Set(MATCH_BOT_QUOTA, setup->botQuota);
    MatchAttribute_Set(MATCH_BOT_DIFFICULTY, setup->botDifficulty);
    MatchAttribute_Set(MATCH_X22, setup->m_xD0);
    MatchAttribute_Set(MATCH_DIFFICULTY, setup->difficulty);
    MatchAttribute_Set(MATCH_OLD_SESSION, Launch_HasData() ? (long long)g_LaunchInfo.oldSessionId.high << 32 | g_LaunchInfo.oldSessionId.low : 0);
    XLiveMatch_SessionCreate(&g_LiveMatch, &g_HostVersion, sizeof g_HostVersion);
    GameSession_OpenSockets(&g_GameSession);
    g_LiveHostState = 1;
}

/* the texts of the screen that describe the picked session; the scripts define them all, only those that apply are made visible */
enum { TEXT_BOMB_MAP = 1, TEXT_HOSTAGE_MAP, TEXT_RANDOM_MAP, TEXT_SPEED_UNKNOWN, TEXT_SPEED_LOW, TEXT_SPEED_MEDIUM, TEXT_SPEED_HIGH, TEXT_SPEED_BEST, TEXT_TIME, TEXT_NO_TIME, TEXT_ROUNDS,
    TEXT_NO_ROUNDS, TEXT_NOT_DEDICATED, TEXT_DEDICATED, TEXT_NO_STATS, TEXT_STATS, TEXT_DIFFICULTY_3, TEXT_DIFFICULTY_0, TEXT_DIFFICULTY_1, TEXT_DIFFICULTY_4, TEXT_DIFFICULTY_2, TEXT_FRIENDLY_FIRE,
    TEXT_NO_FRIENDLY_FIRE };

/* a value behind its text */
static void LiveBrowse_DrawValue(const UIText *label, const char *value)
{
    static const float color[4] = { 0.2117647f, 0.3254902f, 0.4196079f, 1 };
    FontScale *font = g_pUIFont;
    float width = 0, height = 0;
    int x, y;
    wchar16 wide[256] = { 0 };
    WString text;
    font->scaleX = font->scaleY = DETAIL_SCALE;
    Font_GetTextExtent(font, WString_Text(&label->text), &width, &height, TRUE);
    font->scaleX = font->scaleY = 1;
    x = (int)((xreal)width + label->rect.left + 3);
    y = (int)label->rect.top;
    MultiByteToWideChar(0, 0, value, strlen_(value), wide, 255);
    WString_Init(&text);
    WString_Set(&text, wide);
    UI_DrawText(&text, font, x, y, color[0], color[1], color[2], color[3], DETAIL_SCALE, DETAIL_SCALE, 0, DETAIL_WIDTH);
    WString_Destroy(&text);
}
static int Clamp(int value, int most) { return value < 0 ? 0 : value > most ? most : value; }

/* 0F5EC0: LiveBrowse_ShowDetails */
void LiveBrowse_ShowDetails(void)
{
    static const byte difficulty[] = { TEXT_DIFFICULTY_0, TEXT_DIFFICULTY_1, TEXT_DIFFICULTY_2, TEXT_DIFFICULTY_3, TEXT_DIFFICULTY_4 };
    UIDialog *dialog = UI_FindDialog("SuperLauncher_LiveBrowseSessions");
    UIText **text = dialog->backgroundText;
    const SearchResult *result;
    unsigned upBps, downBps = 0;
    unsigned short size;
    HostStats *stats = NULL;
    char value[128];
    int count, index = dialog->table->selection;
#define SHOW_TEXT(i) (text[i]->color[3] = 1)
    for (int i = TEXT_BOMB_MAP; i <= TEXT_NO_FRIENDLY_FIRE; i++) text[i]->color[3] = 0;
    count = g_LiveMatch.m_query.count;
    if (g_LiveMatchSubState != 1 || count == 0 || index >= count) return;
    result = LiveBrowse_Result(index);
    if (result->map == MAP_RANDOM || result->bombMap == 2) SHOW_TEXT(TEXT_RANDOM_MAP);
    else if (result->bombMap == 0) SHOW_TEXT(TEXT_HOSTAGE_MAP);
    else if (result->bombMap == 1) SHOW_TEXT(TEXT_BOMB_MAP);
    XLiveMatch_GetProbe(&upBps, &downBps, &size, &stats, &g_LiveMatch, index);
    if (!stats) SHOW_TEXT(TEXT_SPEED_UNKNOWN);
    else SHOW_TEXT(downBps < DATA_RATE_LOW ? TEXT_SPEED_LOW : downBps < DATA_RATE_MEDIUM ? TEXT_SPEED_MEDIUM : downBps < DATA_RATE_HIGH ? TEXT_SPEED_HIGH : TEXT_SPEED_BEST);
    if (result->roundTime) {
        SHOW_TEXT(TEXT_TIME);
        if (stats) {
            int minutes = result->secondsLeft / 60, seconds = result->secondsLeft % 60;
            if (HostStats_IsThisVersion(stats)) {
                minutes = stats->secondsLeft / 60;
                seconds = stats->secondsLeft % 60;
            }
            sprintf(value, "%d:%02d", Clamp(minutes, 9), Clamp(seconds, 59));
        } else sprintf(value, "???");
        LiveBrowse_DrawValue(text[TEXT_TIME], value);
    } else SHOW_TEXT(TEXT_NO_TIME);
    if (result->maxRounds) {
        SHOW_TEXT(TEXT_ROUNDS);
        if (stats) sprintf(value, "%d/%d", Clamp(HostStats_IsThisVersion(stats) ? stats->roundsLeft : (int)result->roundsLeft, 99), (int)result->maxRounds);
        else sprintf(value, "?/%d", (int)result->maxRounds);
        LiveBrowse_DrawValue(text[TEXT_ROUNDS], value);
    } else SHOW_TEXT(TEXT_NO_ROUNDS);
    SHOW_TEXT(result->dedicated ? TEXT_DEDICATED : TEXT_NOT_DEDICATED);
    SHOW_TEXT(result->trackStats ? TEXT_STATS : TEXT_NO_STATS);
    SHOW_TEXT(difficulty[(int)result->difficulty]);
    SHOW_TEXT(result->friendlyFire ? TEXT_FRIENDLY_FIRE : TEXT_NO_FRIENDLY_FIRE);
}

/* the session that is marked in the list.  FALSE: none */
static int LiveBrowse_TakeSelection(void)
{
    UITable *table = LiveBrowse_Table();
    int count = g_LiveMatch.m_query.count;
    g_SelectedSession = -1;
    if (count == 0 || table->selection >= count) return FALSE;
    g_SelectedSession = table->selection;
    return g_SelectedSession != -1;
}
static int LiveBrowse_IsOtherVersion(void)
{
    unsigned upBps, downBps;
    unsigned short size;
    HostStats *stats;
    XLiveMatch_GetProbe(&upBps, &downBps, &size, &stats, &g_LiveMatch, g_SelectedSession);
    if (!stats || HostStats_IsThisVersion(stats)) return FALSE;
    ClientUI_Command("swap SuperLauncher_LiveOptiMatchVersion");
    g_LiveMatchSubState = 4;
    return TRUE;
}
/* everything new, but the console keeps its number */
static void GameSession_StartOver(void)
{
    XNetId nonce = g_GameSession.m_nonce;
    GameSession_Close(&g_GameSession);
    GameSession_CancelJoin(&g_GameSession);
    GameSession_OpenSockets(&g_GameSession);
    g_GameSession.m_nonce = nonce;
}

/* 0F6550: LiveBrowse_Join */
void LiveBrowse_Join(int fromList)
{
    if (g_LiveMatchState == LIVEMATCH_BROWSE && g_LiveMatchSubState != 1) return;
    if ((byte)fromList && !LiveBrowse_TakeSelection()) return;
    GameSession_StartOver();
    if (LiveBrowse_IsOtherVersion()) return;
    ClientUI_Command("swap SuperLauncher_LiveOptiMatchJoining");
    g_LiveMatchSubState = 3;
}

/* restarts the console as a client of a host who has kept a place */
static void Live_RelaunchAsClient(LaunchData *launch, const HostInfo *host, int slotType)
{
    ReleaseMap_Write("+connect 0.0.0.0\n");
    launch->mode = LAUNCH_MODE_LIVE;
    launch->hasHost = TRUE;
    launch->slotType = slotType;
    launch->setting0 = g_LaunchSetting0;
    launch->setting1 = g_LaunchSetting1;
    launch->nonce = g_GameSession.m_nonce;
    launch->sessionId = host->sessionId;
    launch->sessionKey = host->sessionKey;
    launch->address = host->address;
    Sys_RelaunchGame(launch);
}

/* 0F6690: LiveBrowse_Connect - first asks the host for a place, then goes there.  rejoin: after a new map */
void LiveBrowse_Connect(int fromList, int rejoin)
{
    HostInfo host;
    LaunchData launch;
    host.mapTitle[0] = 0;
    host.hostName[0] = 0;
    if ((byte)fromList && !LiveBrowse_TakeSelection()) return;
    if ((byte)rejoin) {
        const RebootResult *result = XLiveMatch_QueryRebootGetResult(&g_LiveMatch);
        host.sessionId = result->id;
        host.sessionKey = result->key;
        host.address = result->address;
    } else {
        const SearchResult *result;
        if (LiveBrowse_IsOtherVersion()) return;
        result = LiveBrowse_Result(g_SelectedSession);
        host.sessionId = result->id;
        host.sessionKey = result->key;
        host.address = result->address;
    }
    if (g_ReserveResult == RESERVE_NO_ANSWER) {
        GameSession_StartOver();
        g_SlotType = (byte)rejoin ? g_LaunchInfo.slotType : SLOT_PUBLIC;
        GameSession_JoinHost(TRUE, &g_GameSession, host, FALSE);
        return;
    }
    memset(&launch, 0, sizeof launch);
    launch.hasReservation = g_GameSession.m_hasReservation = !(byte)rejoin;
    if ((byte)rejoin) launch.oldSessionId = g_GameSession.m_sessionId;
    Live_RelaunchAsClient(&launch, &host, (byte)rejoin ? g_LaunchInfo.slotType : SLOT_PUBLIC);
}

/* 0F6A70: LiveFriend_Connect - the same for the game that a friend is in */
void LiveFriend_Connect(void)
{
    const FoundSession *session = &g_LiveMatch.m_friendSession;
    HostInfo host;
    LaunchData launch;
    host.mapTitle[0] = 0;
    host.hostName[0] = 0;
    host.sessionId = session->id;
    host.sessionKey = session->key;
    host.address = session->address;
    if (g_ReserveResult == RESERVE_NO_ANSWER) {
        if (g_XOnline.fromLauncher) GameSession_StartOver();
        g_SlotType = g_FriendSlotType;
        GameSession_JoinHost(TRUE, &g_GameSession, host, TRUE);
        return;
    }
    memset(&launch, 0, sizeof launch);
    launch.hasReservation = g_GameSession.m_hasReservation = TRUE;
    Live_RelaunchAsClient(&launch, &host, g_FriendSlotType);
}

/* 0F6CC0: Live_JoinFriend */
void Live_JoinFriend(const LiveFriendInfo *friend_, int slotType)
{
    if (XNetId_Equal(&friend_->session, &g_GameSession.m_sessionId)) return;      /* they are in the same game */
    g_FriendSlotType = slotType;
    g_LiveMatchState = LIVEMATCH_FRIEND;
    g_LiveMatchSubState = 0;
    g_ReserveResult = RESERVE_NO_ANSWER;
    XLiveMatch_FindSession(&g_LiveMatch, friend_->session);
    if (g_XOnline.fromLauncher) {
        ClientUI_Command("open SuperLauncher_LiveJoinFriendTesting");
        return;
    }
    ClientUI_Command(g_bMatchRegistered ? "open InGame_LiveJoinFriendVerifyHost" : "open InGame_LiveJoinFriendVerify");
    g_LiveMatchSubState = 20;                        /* waits for LiveJoinFriendVerify */
}

/* 0F6D50: Live_LeaveForNextMap */
void Live_LeaveForNextMap(void)
{
    g_LiveMatchState = LIVEMATCH_REJOIN;
    g_LiveMatchSubState = 0;
    Stopwatch_Restart(&g_LiveSearchTimer);
    XLiveMatch_QueryRebootSession(&g_LiveMatch, g_LaunchInfo.sessionId);
}

/* 0F6DE0: Live_ShowAcceptedInvite - the console was started to follow an invitation */
void Live_ShowAcceptedInvite(void)
{
    const XUID_ *xuid = Live_SignedInXuid(&g_XOnline), *acceptedBy = &g_XOnline.invite.acceptedBy;
    UIDialog *dialog;
    const wchar16 *text;
    if (XUID_SameUser(xuid, acceptedBy) && !((xuid->dwUserFlags ^ acceptedBy->dwUserFlags) & XONLINE_USER_GUEST_MASK)) {
        g_LiveMatchState = LIVEMATCH_INVITED;
        g_LiveMatchSubState = 0;
        ClientUI_Command("open SuperLauncher_LiveAcceptedGameInvite");
        return;
    }
    if (g_XOnline.inviteShown) return;               /* somebody else has to sign in */
    dialog = UI_FindDialog("SuperLauncher_LiveAcceptedGameInvitePrompt");
    text = UI_Localize(g_XOnline.invitedName);
    WString_Set(&dialog->message->text, text);
    ClientUI_Command("open SuperLauncher_LiveAcceptedGameInvitePrompt");
    g_XOnline.inviteShown = TRUE;
}

/* 0F6E90: Cmd_LiveAcceptedGameInviteJoin */
void Cmd_LiveAcceptedGameInviteJoin(void)
{
    ClientUI_Command("back");
    g_XOnline.hasInvite = FALSE;
    Live_JoinFriend((const LiveFriendInfo *)&g_XOnline.invite, SLOT_PRIVATE);
}

/* 0F6EB0: Cmd_LiveAcceptedGameInviteDecline */
void Cmd_LiveAcceptedGameInviteDecline(void)
{
    g_XOnline.hasInvite = FALSE;
    g_LiveMatchState = LIVEMATCH_NONE;
}

/* 0F6EC0: Live_UpdateSlots - a full host does not let itself be measured */
void Live_UpdateSlots(int privateFilled, int publicFilled, int publicOpen, int privateOpen)
{
    MatchSession *session = &g_LiveMatch.m_session;
    int result, bitsPerSecond = 0x4000;
    if (!g_bMatchRegistered) return;
    session->publicFilled = publicFilled;
    session->publicOpen = publicOpen;
    session->privateFilled = privateFilled;
    session->privateOpen = privateOpen;
    MatchAttribute_Set(MATCH_PLAYERS, (unsigned)(publicFilled + privateFilled));
    result = MatchSession_Update(session);
    if (result < 0) g_LiveMatch.vtbl->Error(&g_LiveMatch, result, u"XLiveMatch.SessionUpdate: update failed");
    g_bPresenceJoinable = publicOpen || privateOpen;
    Live_SendPresence(&g_XOnline, Live_SignedInUserIndex(&g_XOnline));
    if (g_BandwidthState == 2) {
        unsigned rate = g_Bandwidth.upBps;
        bitsPerSecond = rate < 128000 ? 0x1000 : rate < 256000 ? 0x2000 : rate < 512000 ? 0x4000 : rate < 1024000 ? 0x8000 : 0x10000;
    }
    if (!publicOpen && !privateOpen) {
        if (session->listening) MatchSession_Listen(session, FALSE, bitsPerSecond);
    } else if (!session->listening) MatchSession_Listen(session, TRUE, bitsPerSecond);
}

/* 0F7070: Map_TitleFromIndex - "Aztec" for de_aztec */
char *Map_TitleFromIndex(int index, char *title)
{
    if (index < 0 || index > MAP_RANDOM) strcpy_(title, "UNKNOWN");
    else if (index == MAP_CBBLE) strcpy_(title, "Cobble");
    else if (index == MAP_RANDOM) strcpy_(title, "Random");
    else strcpy_(title, g_MapNames[index] + 3);
    title[0] = toupper(title[0]);
    return title;
}

/* 0F7130: MapTitle_IndexFromName */
int MapTitle_IndexFromName(const char *name)
{
    int index = 0;
    while (g_MapNames[index] && !FStrEq(g_MapNames[index], name)) index++;
    return strstr(name, "random") ? MAP_RANDOM : index;
}

/* --- the commands of the menus */
/* 0F4B90: Cmd_LiveQuickMatch */
void Cmd_LiveQuickMatch(void)
{
    g_LiveMatchState = LIVEMATCH_QUICK;
    LiveQuickMatch_Start();
}

/* 0F4BA0: Cmd_LiveQuickMatchCancel */
void Cmd_LiveQuickMatchCancel(void)
{
    g_LiveMatchState = LIVEMATCH_NONE;
    g_LiveMatchSubState = 0;
    g_SelectedSession = 0;
    StandardQuery_Clear(&g_LiveMatch.m_query);
    g_LiveMatch.m_searchState = SEARCH_NONE;
}

/* 0F71A0: Cmd_LiveOptiMatch */
void Cmd_LiveOptiMatch(void) { LiveBrowse_Start(); }

/* 0F71B0: Cmd_LiveOptiMatchHostSession - keeps the settings in the profile */
void Cmd_LiveOptiMatchHostSession(void)
{
    UITable *table = UI_FindDialog("SuperLauncher_LiveServerOptions")->table;
    for (int i = 0; i < PROFILE_SERVER_OPTIONS_COUNT; i++) g_ProfileState[PROFILE_SERVER_OPTIONS + i] = table->rows.begin[i].cells.begin[1].choice;
    table = UI_FindDialog("SuperLauncher_LiveServerCustomOptions")->table;
    for (int i = 0; i < PROFILE_CUSTOM_OPTIONS_COUNT; i++) g_ProfileState[PROFILE_CUSTOM_OPTIONS + i] = table->rows.begin[i].cells.begin[1].choice;
    g_ProfileState[PROFILE_SERVER_MAP] = UI_FindDialog("SuperLauncher_LiveServerMapList")->table->selection;
    Profile_Save(g_ProfileState);
    LiveHost_Start();
}

/* 0F73A0: Cmd_LiveOptiMatchPingSession */
void Cmd_LiveOptiMatchPingSession(void)
{
    g_ReserveResult = RESERVE_NO_ANSWER;
    LiveBrowse_Join(TRUE);
}

/* 0F73B0: Cmd_LiveOptiMatchJoinSession */
void Cmd_LiveOptiMatchJoinSession(void)
{
    g_ReserveResult = RESERVE_NO_ANSWER;
    LiveBrowse_Connect(TRUE, FALSE);
}

/* 0F73D0: Cmd_LiveOptiMatchBrowseStop */
void Cmd_LiveOptiMatchBrowseStop(void)
{
    StandardQuery_Clear(&g_LiveMatch.m_query);
    g_LiveMatch.m_searchState = SEARCH_NONE;
}

/* 0F73F0: Cmd_LiveOptiMatchJoinCancel */
void Cmd_LiveOptiMatchJoinCancel(void)
{
    g_GameSession.m_state = SESSION_IDLE;
    if (g_pSessionQos) {
        XNetQosRelease(g_pSessionQos);
        g_pSessionQos = NULL;
    }
    g_5524A8 = 0;
    g_LiveMatchSubState = 1;
    ClientUI_Command("swap SuperLauncher_LiveBrowseSessions");
}

/* 0F7440: Cmd_LiveOptiMatchJoinFailed */
void Cmd_LiveOptiMatchJoinFailed(void) { g_LiveMatchSubState = 1; }

/* 0F7450: Cmd_LiveJoinFriendVerify - yes, leave the present game */
void Cmd_LiveJoinFriendVerify(void)
{
    GameSession_SendHostQuit(&g_GameSession, FALSE);
    g_LiveMatchSubState = 0;
    Live_OpenDialog("open SuperLauncher_LiveJoinFriendTesting", "open InGame_LiveJoinFriendTesting");
}

/* 0F7480: Cmd_LiveJoinFriendCancel */
void Cmd_LiveJoinFriendCancel(void)
{
    if (g_LiveMatch.m_friendTask) {
        XOnlineTaskClose(g_LiveMatch.m_friendTask);
        g_LiveMatch.m_friendTask = NULL;
    }
    g_LiveMatch.m_friendState = SEARCH_NONE;
    g_LiveMatchState = LIVEMATCH_NONE;
}

/* 0F74B0: LiveOptiMatch_LoadOptions - from the profile into the menu */
void LiveOptiMatch_LoadOptions(void)
{
    UITable *table;
    g_bLiveBrowserOpen = FALSE;
    table = UI_FindDialog("SuperLauncher_LiveOptiMatchOptions")->table;
    for (int i = 0; i < LIVE_FILTERS; i++) table->rows.begin[i].cells.begin[1].choice = (signed char)g_ProfileState[PROFILE_OPTIMATCH + i];
}

/* 0F7570: LiveMatch_ResetAll */
void LiveMatch_ResetAll(void)
{
    g_LiveMatch.m_hosting = HOSTING_NONE;
    g_LiveMatch.m_qosData = NULL;
    g_LiveMatch.m_qosDataSize = 0;
    g_LiveMatch.m_rebootState = g_LiveMatch.m_searchState = SEARCH_NONE;
    g_LiveMatch.m_friendTask = NULL;
    g_LiveMatch.m_friendState = SEARCH_NONE;
    memset(&g_LiveMatch.m_friendSession, 0, sizeof g_LiveMatch.m_friendSession);
    g_5524A8 = 0;
    g_pSessionQos = NULL;
    g_BandwidthState = 0;
    g_pBandwidthQos = NULL;
    g_LiveMatchState = LIVEMATCH_NONE;
    g_LiveMatchSubState = 0;
    g_SelectedSession = 0;
    for (int i = 0; i < 5; i++) g_LiveFilters[i] = 0;                     /* the last two stay */
    g_LiveHostState = 0;
    g_bMatchRegistered = FALSE;
    g_bListenAsGuest = FALSE;
    g_ReserveResult = RESERVE_NO_ANSWER;
    LiveBrowse_ClearRows(NULL);
}

/* 0F7640: LiveMatch_RegisterCommands */
void LiveMatch_RegisterCommands(void)
{
    Cmd_AddCommand("LiveQuickMatch", Cmd_LiveQuickMatch);
    Cmd_AddCommand("LiveQuickMatchCancel", Cmd_LiveQuickMatchCancel);
    Cmd_AddCommand("LiveOptiMatch", Cmd_LiveOptiMatch);
    Cmd_AddCommand("LiveOptiMatchHostSession", Cmd_LiveOptiMatchHostSession);
    Cmd_AddCommand("LiveOptiMatchPingSession", Cmd_LiveOptiMatchPingSession);
    Cmd_AddCommand("LiveOptiMatchJoinSession", Cmd_LiveOptiMatchJoinSession);
    Cmd_AddCommand("LiveOptiMatchJoinCancel", Cmd_LiveOptiMatchJoinCancel);
    Cmd_AddCommand("LiveOptiMatchJoinFailed", Cmd_LiveOptiMatchJoinFailed);
    Cmd_AddCommand("LiveOptiMatchBrowseRefresh", Cmd_LiveOptiMatch);
    Cmd_AddCommand("LiveOptiMatchBrowseStop", Cmd_LiveOptiMatchBrowseStop);
    Cmd_AddCommand("LiveJoinFriendVerify", Cmd_LiveJoinFriendVerify);
    Cmd_AddCommand("LiveJoinFriendCancel", Cmd_LiveJoinFriendCancel);
    Cmd_AddCommand("LiveAcceptedGameInviteJoin", Cmd_LiveAcceptedGameInviteJoin);
    Cmd_AddCommand("LiveAcceptedGameInviteDecline", Cmd_LiveAcceptedGameInviteDecline);
}
