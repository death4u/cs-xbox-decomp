/* xlive_stats_c2.c - XLiveStats: reads, writes and lists the statistics on the servers of Xbox Live (decompiled from default.xbe) */
#include "xlive_stats_c2.h"
enum { STATS_E_BAD_REQUEST = 0x80159001, STATS_E_NO_USERS = 0x80159003, STATS_E_TOO_MANY_SPECS = 0x80159004, STATS_E_TOO_MANY_STATS = 0x80159005, STATS_E_DENIED = 0x80159200,
    STATS_S_UPLOAD_ATTACHMENT = 0x159203, E_FAIL_ = 0x80004005, RANK_PLACEHOLDER = 1983, ENUM_STAT_COUNT = 16 };
GLOBAL(const unsigned short, g_StatIds[ENUM_STAT_COUNT]);    /* 37B020 */

static void CloseTask(void **task)
{
    XOnlineTaskClose(*task);
    *task = NULL;
}
static void CloseTaskIfOpen(void **task) { if (*task) CloseTask(task); }

/* 0FD230: XLiveStats_Init */
void XLiveStats_Init(XLiveStats *self)
{
    self->m_readState = self->m_enumState = self->m_countState = STATS_NONE;
    self->m_readTask = self->m_enumTask = self->m_countTask = NULL;
    self->m_enumPageSize = 0;
    self->m_enumNotFound = FALSE;
    for (int i = 0; i < STATS_BOARDS; i++) {
        self->m_writeState[i] = self->m_resetState[i] = STATS_NONE;
        self->m_writeTask[i] = self->m_resetTask[i] = NULL;
    }
}

/* 0FD2B0: XLiveStats_CloseTasks */
void XLiveStats_CloseTasks(XLiveStats *self)
{
    CloseTaskIfOpen(&self->m_readTask);
    for (int i = 0; i < STATS_BOARDS; i++)
        if (!self->m_writeTask[i]) CloseTask(&self->m_writeTask[i]);     /* sic: the tasks that do run stay open */
    CloseTaskIfOpen(&self->m_enumTask);
    CloseTaskIfOpen(&self->m_countTask);
    for (int i = 0; i < STATS_BOARDS; i++) CloseTaskIfOpen(&self->m_resetTask[i]);
}

/* 0FD360: XLiveStats_Destruct */
void XLiveStats_Destruct(XLiveStats *self)
{
    self->vtbl = &XLiveStats_vtbl;
    XLiveStats_CloseTasks(self);
}

static void XLiveStats_ProcessRead(XLiveStats *self)
{
    int result;
    if (!self->m_readTask) return;
    result = XOnlineTaskContinue(self->m_readTask);
    if (result == 0) return;
    self->m_readState = STATS_FAILED;
    if (result == (int)STATS_E_BAD_REQUEST) self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_readTask-->bad request");
    else if (result != XONLINE_E_TASK_SUCCESS) self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_readTask");
    else {
        result = XOnlineStatReadGetResult(self->m_readTask, self->m_readCount, self->m_readSpecs, NULL, NULL);
        if (result < 0) self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_readTask get results");
        else self->m_readState = STATS_DONE;
    }
    CloseTask(&self->m_readTask);
}

static void XLiveStats_ProcessWrite(XLiveStats *self, int slot)
{
    int result;
    if (!self->m_writeTask[slot]) return;
    result = XOnlineTaskContinue(self->m_writeTask[slot]);
    if (result == 0) return;
    if (result < 0) {
        switch ((unsigned)result) {
        case STATS_E_BAD_REQUEST: self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_writeTask-->bad request"); break;
        case STATS_E_TOO_MANY_SPECS: self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_writeTask-->too many specs"); break;
        case STATS_E_TOO_MANY_STATS: self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_writeTask-->too many stats"); break;
        default: self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_writeTask-->unknown error");
        }
        self->m_writeState[slot] = STATS_FAILED;
    } else {
        if (result == STATS_S_UPLOAD_ATTACHMENT) self->vtbl->Error(self, result, u"XLiveStats.Process: m_writeTask-->can upload attachment?!");
        self->m_writeState[slot] = STATS_DONE;
    }
    CloseTask(&self->m_writeTask[slot]);
}

static void XLiveStats_ProcessEnumerate(XLiveStats *self)
{
    int result;
    if (!self->m_enumTask) return;
    result = XOnlineTaskContinue(self->m_enumTask);
    if (result == 0) return;
    self->m_enumState = STATS_FAILED;
    if (result == (int)STATS_E_NO_USERS) {
        self->m_enumNotFound = TRUE;
        self->m_enumState = STATS_DONE;
    } else if (result < 0) self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_writeTask-->unknown error");
    else if (result != XONLINE_E_TASK_SUCCESS) self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_enumerateTask-->unknown success hr");
    else {
        result = XOnlineStatLeaderEnumerateGetResults(self->m_enumTask, self->m_enumPageSize, self->m_enumUsers, self->m_enumPageSize * STATS_PER_USER, self->m_stats[0], &self->m_enumTotal,
            &self->m_enumReturned, NULL, NULL);
        if (result < 0) self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_enumerateTask get results");
        else self->m_enumState = STATS_DONE;
    }
    CloseTask(&self->m_enumTask);
}

static void XLiveStats_ProcessCount(XLiveStats *self)
{
    int result;
    if (!self->m_countTask) return;
    result = XOnlineTaskContinue(self->m_countTask);
    if (result == 0) return;
    self->m_countState = STATS_FAILED;
    if (result == (int)STATS_E_NO_USERS) self->m_countState = STATS_DONE;
    else if (result < 0) self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_enumerateCountTask-->unknown error");
    else if (result != XONLINE_E_TASK_SUCCESS) self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_enumerateCountTask-->unknown success hr");
    else {
        result = XOnlineStatLeaderEnumerateGetResults(self->m_countTask, 1, &self->m_countUser, 1, &self->m_countStat, &self->m_countTotal, &self->m_countReturned, NULL, NULL);
        if (result < 0) self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_enumerateCountTask get results");
        else self->m_countState = STATS_DONE;
    }
    CloseTask(&self->m_countTask);
}

static void XLiveStats_ProcessReset(XLiveStats *self, int slot)
{
    int result;
    if (!self->m_resetTask[slot]) return;
    result = XOnlineTaskContinue(self->m_resetTask[slot]);
    if (result == 0) return;
    if (result == XONLINE_E_TASK_SUCCESS) self->m_resetState[slot] = STATS_DONE;
    else {
        if (result == (int)STATS_E_BAD_REQUEST) self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_resetTask-->bad request");
        else if (result == (int)STATS_E_DENIED) self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_resetTask-->permission denied");
        else if (result < 0) self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_resetTask-->unknown error");
        else self->vtbl->Error(self, result, u"XLiveStats.Process: error with m_resetTask-->unknown success result");
        self->m_resetState[slot] = STATS_FAILED;
    }
    CloseTask(&self->m_resetTask[slot]);
}

/* 0FD370: XLiveStats_Process - once in each frame */
int XLiveStats_Process(XLiveStats *self)
{
    XLiveStats_ProcessRead(self);
    for (int i = 0; i < STATS_BOARDS; i++) XLiveStats_ProcessWrite(self, i);
    XLiveStats_ProcessEnumerate(self);
    XLiveStats_ProcessCount(self);
    for (int i = 0; i < STATS_BOARDS; i++) XLiveStats_ProcessReset(self, i);
    return 0;
}

/* 0FD760: XLiveStats_ReadStart - some players, each from a leaderboard */
int XLiveStats_ReadStart(int count, XLiveStats *self, const XUID_ *users, const int *boards)
{
    int result;
    self->vtbl->Log(self, self->m_enumTask == NULL, 0, 0);
    CloseTaskIfOpen(&self->m_readTask);
    if (count == 0) {
        self->m_readState = STATS_DONE;
        return 0;
    }
    self->m_readCount = count;
    for (unsigned i = 0; i < self->m_readCount; i++) {
        LiveStatSpec *spec = &self->m_readSpecs[i];
        LiveStat *stats = self->m_stats[i];
        spec->user = users[i];
        spec->board = boards[i];
        spec->statCount = STATS_PER_USER;
        spec->stats = stats;
        memset(stats, 0, STATS_PER_USER * sizeof *stats);
        for (int k = 0; k <= STAT_ID_LAST; k++) stats[k].id = k;
        stats[13].id = STAT_ID_COUNT;
        stats[14].id = STAT_ID_RATING;
        stats[15].id = STAT_ID_END;
    }
    result = XOnlineStatRead(self->m_readCount, self->m_readSpecs, NULL, &self->m_readTask);
    if (result >= 0) {
        self->m_readState = STATS_RUNNING;
        return result;
    }
    if (result == (int)STATS_E_BAD_REQUEST) self->vtbl->Error(self, result, u"XLiveStats.ReadStart: bad request");
    else self->vtbl->Error(self, result, u"XLiveStats.ReadStart: error");
    self->m_readTask = NULL;
    self->m_readState = STATS_FAILED;
    return result;
}

static void LiveRecord_Clear(LiveRecord *self)
{
    self->rank = 0;
    self->name[0] = 0;
    memset(self->stat, 0, sizeof self->stat);
    self->stat12 = self->count = 0;
    self->rating = 0;
    self->m_x68 = 0;
}
static void LiveRecord_TakeStats(LiveRecord *self, const LiveStat *stats)
{
    for (int i = 0; i < 9; i++) self->stat[i] = stats[STAT_ID_FIRST + i].value;
    self->stat11 = stats[11].value;
    self->stat12 = stats[12].value;
    self->count = stats[13].value;
    self->rating = stats[14].value64;
    self->m_x68 = stats[15].value;
}

/* 0FD920: XLiveStats_GetRecord */
int XLiveStats_GetRecord(XLiveStats *self, unsigned index, LiveRecord *record)
{
    const LiveStatSpec *spec;
    if (self->m_readState != STATS_DONE || !record || index >= self->m_readCount) return E_FAIL_;
    spec = &self->m_readSpecs[index];
    record->user = spec->user;
    LiveRecord_Clear(record);
    record->board = spec->board;
    record->rank = spec->stats[STAT_ID_RANK].value;
    LiveRecord_TakeStats(record, spec->stats);
    record->stat10 = spec->stats[10].value;
    return 0;
}

/* 0FDA60: LiveStatSpec_CompareSorted - the smallest first */
int LiveStatSpec_CompareSorted(const void *a, const void *b)
{
    return ((const LiveStatSpec *)a)->stats[g_SortedStat].value - ((const LiveStatSpec *)b)->stats[g_SortedStat].value;
}

static LiveStat *LiveStat_Set(LiveStat *stat, int id, int value)
{
    stat->id = id;
    stat->type = STAT_TYPE_INT;
    stat->value = value;
    return stat + 1;
}

/* 0FDA90: XLiveStats_WriteStart */
int XLiveStats_WriteStart(const LiveRecord *record, int slot, XLiveStats *self, int withRating)
{
    LiveStatSpec *spec = &self->m_writeSpecs[slot];
    LiveStat *stat = self->m_writeStats[slot];
    int result;
    if (self->m_writeTask[slot]) XOnlineTaskClose(self->m_writeTask[slot]);
    spec->user = record->user;
    spec->board = record->board;
    spec->stats = stat;
    spec->statCount = withRating ? 14 : 13;
    stat = LiveStat_Set(stat, STAT_ID_RANK, RANK_PLACEHOLDER);
    for (int i = 0; i < 9; i++) stat = LiveStat_Set(stat, STAT_ID_FIRST + i, record->stat[i]);
    stat->id = 10;
    stat->type = STAT_TYPE_INT64;
    stat->value64 = record->stat10;
    stat++;
    stat = LiveStat_Set(stat, 11, record->stat11);
    stat = LiveStat_Set(stat, 12, record->stat12);
    if (withRating) {
        stat->id = STAT_ID_RATING;
        stat->type = STAT_TYPE_INT64;
        stat->value64 = record->rating;
    }
    result = XOnlineStatWrite(1, spec, NULL, &self->m_writeTask[slot]);
    if (result >= 0) {
        self->m_writeState[slot] = STATS_RUNNING;
        return 0;
    }
    self->m_writeTask[slot] = NULL;
    self->m_writeState[slot] = STATS_FAILED;
    self->vtbl->Error(self, result, u"XLiveStats.WriteStart: error with m_writeTask StatWrite");
    return result;
}

/* 0FDC80: XLiveStats_LeaderBoardEnumerate - a page of a leaderboard, from a rank or around a player */
int XLiveStats_LeaderBoardEnumerate(XLiveStats *self, int pageSize, int board, int rank, const XUID_ *pivot)
{
    int result;
    self->vtbl->Log(self, self->m_readTask == NULL, 0, 0);
    if (self->m_enumTask) XOnlineTaskClose(self->m_enumTask);
    self->m_enumPageSize = pageSize;
    self->m_enumBoard = board;
    result = XOnlineStatLeaderEnumerate(pivot, rank, pageSize, board, ENUM_STAT_COUNT, g_StatIds, NULL, &self->m_enumTask);
    if (result < 0) {
        self->m_enumTask = NULL;
        self->m_enumState = STATS_FAILED;
        self->vtbl->Error(self, result, u"XLiveStats.LeaderBoardEnumerate: error with m_enumerateTask");
        return result;
    }
    self->m_enumNotFound = FALSE;
    self->m_enumState = STATS_RUNNING;
    return 0;
}

/* 0FDD30: XLiveStats_GetEnumeratedRecord */
int XLiveStats_GetEnumeratedRecord(XLiveStats *self, unsigned index, LiveRecord *record)
{
    const LiveStat *stats = self->m_stats[index];
    record->user = self->m_readSpecs[index].user;
    record->board = self->m_readSpecs[index].board;
    LiveRecord_Clear(record);
    record->stat10 = 0;
    record->stat11 = 0;
    record->rank = stats[STAT_ID_RANK].value;
    if (record->rank != RANK_PLACEHOLDER || index >= self->m_enumReturned) return 0;
    strcpy_(record->name, self->m_enumUsers[index].name);
    record->user = self->m_enumUsers[index].user;
    record->board = self->m_enumBoard;
    LiveRecord_TakeStats(record, stats);
    record->stat10 = stats[10].value64;
    return 0;
}

/* 0FDEB0: XLiveStats_LeaderCountEnumerate - how many players a leaderboard has */
int XLiveStats_LeaderCountEnumerate(XLiveStats *self, int board)
{
    unsigned short id = STAT_ID_COUNT;
    int result;
    if (self->m_countTask) XOnlineTaskClose(self->m_countTask);
    result = XOnlineStatLeaderEnumerate(NULL, 1, 1, board, 1, &id, NULL, &self->m_countTask);
    if (result < 0) {
        self->m_countTask = NULL;
        self->m_countState = STATS_FAILED;
        self->vtbl->Error(self, result, u"XLiveStats.LeaderCountEnumerate: error with m_enumerateCountTask");
        return result;
    }
    self->m_countState = STATS_RUNNING;
    return 0;
}

/* 0FDF30: XLiveStats_LeaderReset - of a player who is signed in here, or (no player) of everybody */
int XLiveStats_LeaderReset(const XUID_ *user, XLiveStats *self, int slot, int board)
{
    XUID_ who = { 0, 0 };
    int result;
    if (self->m_resetTask[slot]) XOnlineTaskClose(self->m_resetTask[slot]);
    if (user && (user->qwUserIDLow || user->qwUserIDHigh)) {
        const LiveUserInfo *users = XOnlineGetLogonUsers();
        int found = FALSE;
        for (int i = 0; i < LIVE_LOGON_USERS; i++)
            if (XUID_SameUser(&users[i].xuid, user)) found = TRUE;
        if (!found) return E_FAIL_;
        who = *user;
    }
    result = XOnlineStatReset(who, board, NULL, &self->m_resetTask[slot]);
    if (result < 0) {
        self->m_resetTask[slot] = NULL;
        self->m_resetState[slot] = STATS_FAILED;
        self->vtbl->Error(self, result, u"XLiveStats.LeaderReset: error with m_resetTask");
        return result;
    }
    self->m_resetState[slot] = STATS_RUNNING;
    return 0;
}
