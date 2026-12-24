/* xlive_match_c2.c - XLiveMatch: the asynchronous work of matchmaking over Xbox Live (decompiled from default.xbe) */
#include "xlive_match_c2.h"
enum { PRESENCE_HOSTING = FRIENDSTATE_FLAG_ONLINE | FRIENDSTATE_FLAG_PLAYING | FRIENDSTATE_FLAG_JOINABLE, LIVE_USER_COUNT = 4 };

static void CloseTask(void **task)
{
    if (!*task) return;
    XOnlineTaskClose(*task);
    *task = NULL;
}
static void ReleaseQos(XNetQos **qos)
{
    if (!*qos) return;
    XNetQosRelease(*qos);
    *qos = NULL;
}
static void RebootQuery_Clear(RebootQuery *self)
{
    if (self->state < QUERY_RUNNING || self->state > QUERY_DONE) return;
    CloseTask(&self->task);
    self->count = 0;
    self->state = QUERY_IDLE;
    self->status = 1;
}

/* 0FC9D0: XLiveMatch_Construct */
XLiveMatch *XLiveMatch_Construct(XLiveMatch *self)
{
    MatchSession *session = &self->m_session;
    self->vtbl = &XLiveMatch_vtbl;
    session->oldIds = session->m_x1DC = NULL;
    session->qosDataSize = 0;
    session->qosData = NULL;
    session->task = NULL;
    session->state = session->m_x1F4 = session->m_x1F8 = 0;
    session->listening = FALSE;
    LiveSession_Construct(session);
    self->m_rebootQuery.count = 0;
    self->m_rebootQuery.state = QUERY_IDLE;
    self->m_rebootQuery.task = NULL;
    self->m_rebootQuery.status = 1;
    self->m_query.status = 1;
    self->m_query.count = 0;
    self->m_query.state = QUERY_IDLE;
    self->m_query.task = NULL;
    self->m_query.qos = NULL;
    self->m_hosting = HOSTING_NONE;
    self->m_qosData = NULL;
    self->m_qosDataSize = 0;
    g_5524A8 = 0;
    g_pSessionQos = NULL;
    g_BandwidthState = 0;
    g_pBandwidthQos = NULL;
    self->m_rebootState = self->m_searchState = SEARCH_NONE;
    self->m_friendTask = NULL;
    self->m_friendState = SEARCH_NONE;
    memset(&self->m_friendSession, 0, sizeof self->m_friendSession);
    return self;
}

/* 0FCAB0: XLiveMatch_Destruct (0F2AC0 is a jump to it) */
void XLiveMatch_Destruct(XLiveMatch *self)
{
    self->vtbl = &XLiveMatch_vtbl;
    ReleaseQos(&g_pSessionQos);
    g_5524A8 = 0;
    ReleaseQos(&g_pBandwidthQos);
    g_BandwidthState = 0;
    LiveSearch_Reset(&self->m_query);
    RebootQuery_Clear(&self->m_rebootQuery);
    LiveSession_Reset(&self->m_session);
}

/* 0FC960: XLiveMatch_SetUsersPresence */
void XLiveMatch_SetUsersPresence(XLiveMatch *self, int state)
{
    LiveEngine *engine = g_XOnline.engine;
    const LiveUserInfo *users;
    if (!engine) self->vtbl->Error(self, 0, u"XLiveMatch.SetLogonUsersPresence: liveEngine is NULL");
    users = XOnlineGetLogonUsers();
    for (int i = 0; i < LIVE_USER_COUNT; i++) {
        const XUID_ *xuid = &users[i].xuid;
        if ((!xuid->qwUserIDLow && !xuid->qwUserIDHigh) || (xuid->dwUserFlags & XONLINE_USER_GUEST_MASK)) continue;
        self->vtbl->Log(self, LiveEngine_SetPresence(engine, i, state, self->m_session.id, NULL, 0) >= 0, 0, 0);
    }
}

static void XLiveMatch_ProcessSearch(XLiveMatch *self)
{
    int result = LiveSearch_Process(&self->m_query);
    if (result < 0) self->vtbl->Error(self, result, u"XLiveMatch.Process: m_standardQuery failed");
    switch (self->m_searchState) {
    case SEARCH_RUNNING:
        if (self->m_query.state == QUERY_READY) {
            if (self->m_query.count > 0) {
                LiveSearch_Measure(&self->m_query);
                self->m_searchState = SEARCH_PROBING;
            } else self->m_searchState = SEARCH_FINISHED;
        } else if (self->m_query.state != QUERY_RUNNING && self->m_query.state != QUERY_DONE)
            self->vtbl->Error(self, 0, u"XLiveMatch.Process: standardQueryState should be running");
        break;
    case SEARCH_PROBING:
        if (self->m_query.state == QUERY_READY) self->m_searchState = SEARCH_FINISHED;
        else if (self->m_query.state != QUERY_PROBING) self->vtbl->Error(self, 0, u"XLiveMatch.Process: standardQueryState should be probing");
        break;
    }
}

static void XLiveMatch_ProcessReboot(XLiveMatch *self)
{
    int result = LiveLookup_Process(&self->m_rebootQuery);
    if (result < 0) self->vtbl->Error(self, result, u"XLiveMatch.Process: m_rebootQuery failed");
    switch (self->m_rebootState) {
    case SEARCH_NONE: case SEARCH_FINISHED: break;
    case SEARCH_RUNNING:
        if (self->m_rebootQuery.state == QUERY_DONE) self->m_rebootState = SEARCH_FINISHED;
        else if (self->m_rebootQuery.state != QUERY_RUNNING) self->vtbl->Error(self, 0, u"XLiveMatch.Process: rebootQueryState should be running");
        break;
    default: self->vtbl->Error(self, 0, NULL);
    }
}

static void XLiveMatch_ProcessFriend(XLiveMatch *self)
{
    void **results;
    unsigned count;
    int result;
    if (!self->m_friendTask) return;
    result = XOnlineTaskContinue(self->m_friendTask);
    if (result < 0) self->vtbl->Error(self, 0, NULL);
    if (result == 0) return;                         /* still running */
    self->m_friendState = SEARCH_FINISHED;
    if (result > 0) {
        result = XOnlineMatchSearchGetResults(self->m_friendTask, &results, &count);
        if (result < 0) self->vtbl->Error(self, result, NULL);
        memset(&self->m_friendSession, 0, sizeof self->m_friendSession);
        self->vtbl->Log(self, count < 2, 0, 0);
        if (count == 1) self->m_friendSession = *(const FoundSession *)results[0];
    }
    CloseTask(&self->m_friendTask);
}

static void Bandwidth_Process(void)
{
    const XNetQosInfo *info;
    if (g_BandwidthState != 1 || !g_pBandwidthQos || g_pBandwidthQos->pending) return;
    info = &g_pBandwidthQos->info[0];
    g_Bandwidth.ok = (info->flags & XNET_QOS_CONTACTED) && !(info->flags & XNET_QOS_DISABLED);
    g_Bandwidth.rttMin = g_Bandwidth.ok ? info->rttMin : 0;
    g_Bandwidth.rttMedian = g_Bandwidth.ok ? info->rttMedian : 0;
    g_Bandwidth.upBps = g_Bandwidth.ok ? info->upBps : 0;
    g_Bandwidth.downBps = g_Bandwidth.ok ? info->downBps : 0;
    ReleaseQos(&g_pBandwidthQos);
    g_BandwidthState = 2;
}

/* 0FCB40: XLiveMatch_Process - once in each frame.  created: this console's session has just been made */
int XLiveMatch_Process(int *created, XLiveMatch *self)
{
    int result;
    *created = FALSE;
    XLiveMatch_ProcessSearch(self);
    XLiveMatch_ProcessReboot(self);
    result = LiveSession_Process(&self->m_session);
    if (result < 0) self->vtbl->Error(self, result, u"XLiveMatch.Process: m_curSession failed");
    if (self->m_hosting == HOSTING_CREATING && result != 0) {
        if (result != XONLINE_E_TASK_SUCCESS) self->vtbl->Error(self, result, u"XLiveMatch.Process: session creation task failed");
        *created = TRUE;
        self->m_hosting = HOSTING_ACTIVE;
        self->vtbl->OnSessionCreated(self);
    } else if (self->m_hosting == HOSTING_ENDING && result != 0) self->m_hosting = HOSTING_NONE;
    XLiveMatch_ProcessFriend(self);
    Bandwidth_Process();
    return result;
}

/* 0FCE60: XLiveMatch_FindSession - the session that a friend is in */
void XLiveMatch_FindSession(XLiveMatch *self, XNetId session)
{
    CloseTask(&self->m_friendTask);
    self->m_friendState = SEARCH_NONE;
    if (XOnlineMatchSessionFindFromID(session, NULL, &self->m_friendTask) >= 0) self->m_friendState = SEARCH_RUNNING;
}

/* 0FCEB0: XLiveMatch_QueryRebootSession - the host started a new map: his new session is found through the old one */
int XLiveMatch_QueryRebootSession(XLiveMatch *self, XNetId session)
{
    int result;
    LiveSearch_Reset(&self->m_query);
    RebootQuery_Clear(&self->m_rebootQuery);
    result = LiveLookup_Start(&self->m_rebootQuery, session);
    if (result < 0) self->vtbl->Error(self, 0, u"XLiveMatch.QueryRebootSession: query failed");
    self->m_rebootState = SEARCH_RUNNING;
    return result;
}

/* 0FCF30: XLiveMatch_QueryRebootGetResult */
RebootResult *XLiveMatch_QueryRebootGetResult(XLiveMatch *self)
{
    if (self->m_rebootQuery.count > 1) self->vtbl->Error(self, 0, u"XLiveMatch.QueryRebootGetResult: too many results");
    return self->m_rebootQuery.count == 1 ? &self->m_rebootQuery.result : NULL;
}

/* 0FCF60: XLiveMatch_QueryStandard */
int XLiveMatch_QueryStandard(XLiveMatch *self, long long f0, long long f1, long long f2, long long f3, long long f4, long long f5, long long f6)
{
    int result;
    LiveSearch_Reset(&self->m_query);
    RebootQuery_Clear(&self->m_rebootQuery);
    result = LiveSearch_Start(&self->m_query, XLM_V(f0), XLM_V(f1), XLM_V(f2), XLM_V(f3), XLM_V(LIVE_ANY), XLM_V(f4), XLM_V(f5), XLM_V(f6));
    if (result < 0) self->vtbl->Error(self, 0, u"XLiveMatch.QueryStandard: query failed");
    self->m_searchState = SEARCH_RUNNING;
    return result;
}

/* 0FD030: XLiveMatch_GetProbe - what is known about the connection to a found session */
int XLiveMatch_GetProbe(unsigned *upBps, unsigned *downBps, unsigned short *dataSize, HostStats **data, const XLiveMatch *self, unsigned index)
{
    const XNetQosInfo *info;
    if (dataSize) *dataSize = 0;
    if (data) *data = NULL;
    if (index >= self->m_query.count) return PROBE_NO_SESSION;
    info = self->m_query.results[index].qos;
    if (!info) return PROBE_RUNNING;
    if (upBps) *upBps = info->upBps;
    if (downBps) *downBps = info->downBps;
    if (info->flags & XNET_QOS_HAS_DATA) {
        if (dataSize) *dataSize = info->dataSize;
        if (data) *data = info->data;
    }
    if (info->flags & XNET_QOS_DISABLED) return PROBE_REFUSED;
    if (info->flags & XNET_QOS_CONTACTED) return PROBE_CONTACTED;
    return info->flags & XNET_QOS_COMPLETE ? PROBE_DONE : PROBE_RUNNING;
}

/* 0FD0C0: XLiveMatch_OnSessionCreated */
void XLiveMatch_OnSessionCreated(XLiveMatch *self)
{
    XLiveMatch_SetUsersPresence(self, PRESENCE_HOSTING);
    if (self->m_qosData && self->m_qosDataSize > 0) LiveSession_SetQosData(&self->m_session, self->m_qosDataSize, self->m_qosData);
}

/* 0FD100: XLiveMatch_SessionCreate */
int XLiveMatch_SessionCreate(XLiveMatch *self, const void *qosData, int qosDataSize)
{
    MatchSession *session = &self->m_session;
    int result;
    if (qosData) {
        self->m_qosData = qosData;
        self->m_qosDataSize = qosDataSize;
    }
    result = XOnlineMatchSessionCreate(session->publicFilled, session->publicOpen, session->privateFilled, session->privateOpen, MATCH_ATTRIBUTES, session->attributes, NULL, &session->task);
    if (result == 0) session->state = 1;
    else self->vtbl->Error(self, result, u"XLiveMatch.SessionCreate: create failed");
    self->m_created = TRUE;
    self->m_hosting = HOSTING_CREATING;
    return 0;
}

/* 0FD170: Qos_Listen - lets others measure the connection to this console while it is in a game that somebody else hosts */
void Qos_Listen(int enable, XNetId session, int bitsPerSecond)
{
    if (enable && !g_bQosListening) {
        XNetQosListen(&session, NULL, 0, bitsPerSecond, XNET_QOS_LISTEN_ENABLE | XNET_QOS_LISTEN_SET_BITSPERSEC);
        g_bQosListening = TRUE;
        g_QosListenId = session;
    } else if (!enable && g_bQosListening) {
        g_bQosListening = FALSE;
        XNetQosListen(&g_QosListenId, NULL, 0, 0, XNET_QOS_LISTEN_RELEASE);
    }
}

/* 0FD1E0: Bandwidth_Start */
int Bandwidth_Start(void)
{
    ReleaseQos(&g_pBandwidthQos);
    g_BandwidthState = 0;
    if (XNetQosServiceLookup(0, NULL, &g_pBandwidthQos)) return LIVE_TASK_BAD;
    g_BandwidthState = 1;
    return 0;
}
