/* live_match_c2.c - Xbox Live matchmaking: see live_match_c2.h */
#include "live_match_c2.h"
unsigned GetTickCount(void);

static inline void Live_CloseTask(void **task)
{
    if (!*task) return;
    XOnlineTaskClose(*task);
    *task = NULL;
}

static inline void Live_ReleaseQos(LiveQos **qos)
{
    if (!*qos) return;
    XNetQosRelease(*qos);
    *qos = NULL;
}

static inline void LiveSession_CloseTask_(LiveSession *self)
{
    if (self->task) {
        XOnlineTaskClose(self->task);
        self->task = NULL;
        self->state = LIVESESSION_NONE;
    }
    self->updateWanted = FALSE;
}

/* --- the session that is offered to others */

/* 0E0E10: LiveSession_Construct (the part for the attributes) */
void LiveSession_Construct(LiveSession *self)
{
    int i;
    memset(self->attributes, 0, sizeof(self->attributes));
    for (i = 0; i < LIVE_ATTRIBUTES; i++) self->attributes[i].id = LIVE_ATTRIBUTE_FIRST + i;
    self->attributes[LIVE_ATTRIBUTE_NAME].id |= LIVE_ATTRIBUTE_IS_TEXT;
    self->attributes[LIVE_ATTRIBUTE_NAME].text = self->name;
    self->name[0] = 0;
}

/* 0E0C90: LiveSession_CloseTask */
void LiveSession_CloseTask(LiveSession *self) { LiveSession_CloseTask_(self); }

/* 0E0CC0: LiveSession_ForgetOldestId */
void LiveSession_ForgetOldestId(LiveSession *self)
{
    LiveOldId *old = self->oldIds.first;
    if (!old) return;
    XNetQosListen(&old->id, NULL, 0, 0, QOS_LISTEN_RELEASE);
    if (!self->keyRegistered || old->id.low != self->id.low || old->id.high != self->id.high) XNetUnregisterKey(&old->id);
    old = self->oldIds.first;
    if (!old) return;
    self->oldIds.first = old->next;
    free(old);
    if (!self->oldIds.first) self->oldIds.last = NULL;
}

/* 0E08F0: LiveSession_Reset */
void LiveSession_Reset(LiveSession *self)
{
    LiveSession_CloseTask_(self);
    if (self->listening) {
        self->listening = FALSE;
        XNetQosListen(&self->id, NULL, 0, 0, QOS_LISTEN_RELEASE);
    }
    while (self->oldIds.first) LiveSession_ForgetOldestId(self);
    if (self->keyRegistered) {
        XNetUnregisterKey(&self->id);
        self->keyRegistered = FALSE;
    }
}

/* 0E0960: LiveSession_Update (sends the slots and attributes; while a task runs that is done after it) */
int LiveSession_Update(LiveSession *self)
{
    int result;
    switch (self->state) {
    case LIVESESSION_CREATING: case LIVESESSION_UPDATING:
        self->updateWanted = TRUE;
        return 0;
    case LIVESESSION_ACTIVE:
        XOnlineTaskClose(self->task);
        self->task = NULL;
        result = XOnlineMatchSessionUpdate(self->id, self->publicFilled, self->publicOpen, self->privateFilled, self->privateOpen, LIVE_ATTRIBUTES, self->attributes, NULL, &self->task);
        self->updateWanted = FALSE;
        if (result < 0) LiveSession_CloseTask(self);
        else self->state = LIVESESSION_UPDATING;
        return result;
    default: return LIVE_E_UNEXPECTED;
    }
}

/* 0E0A10: LiveSession_FinishCreate */
int LiveSession_FinishCreate(LiveSession *self)
{
    int error, result = XOnlineTaskContinue(self->task);
    if (!result) return result;
    if (result < 0) {
        LiveSession_CloseTask_(self);
        return result;
    }
    XOnlineMatchSessionGetInfo(self->task, &self->id, &self->key);
    self->state = LIVESESSION_ACTIVE;
    error = XNetRegisterKey(&self->id, &self->key);
    if (error == WSAENOMORE_) {
        LiveSession_ForgetOldestId(self);
        error = XNetRegisterKey(&self->id, &self->key);
    }
    self->keyRegistered = error == 0;
    LiveOldIdList_Remove(&self->id, &self->oldIds);
    XNetQosListen(&self->id, self->qosData, self->qosSize, 0, QOS_LISTEN_ENABLE | QOS_LISTEN_SET_DATA | QOS_LISTEN_SET_BITRATE);
    self->listening = TRUE;
    return self->updateWanted ? LiveSession_Update(self) : result;
}

/* 0E0AF0: LiveSession_FinishUpdate */
int LiveSession_FinishUpdate(LiveSession *self)
{
    int result = XOnlineTaskContinue(self->task);
    if (!result) return result;
    if (result < 0) {
        LiveSession_CloseTask_(self);
        return result;
    }
    self->state = LIVESESSION_ACTIVE;
    return self->updateWanted ? LiveSession_Update(self) : result;
}

/* 0E0B60: LiveSession_FinishDelete */
int LiveSession_FinishDelete(LiveSession *self)
{
    int result = XOnlineTaskContinue(self->task);
    if (result) LiveSession_CloseTask_(self);
    return result;
}

/* 0E0BB0: LiveSession_WatchTask */
int LiveSession_WatchTask(LiveSession *self)
{
    int result = XOnlineTaskContinue(self->task);
    if (result < 0) LiveSession_CloseTask_(self);
    return result;
}

/* 0E0C00: LiveSession_Process (every frame) */
int LiveSession_Process(LiveSession *self)
{
    enum { OLD_ID_LIFETIME = 15000 };
    int result;
    while (self->oldIds.first && GetTickCount() - self->oldIds.first->time >= OLD_ID_LIFETIME) LiveSession_ForgetOldestId(self);
    switch (self->state) {
    case LIVESESSION_NONE: return LIVE_S_SUCCESS;
    case LIVESESSION_CREATING: result = LiveSession_FinishCreate(self); break;
    case LIVESESSION_UPDATING: result = LiveSession_FinishUpdate(self); break;
    case LIVESESSION_DELETING: result = LiveSession_FinishDelete(self); break;
    case LIVESESSION_ACTIVE: result = LiveSession_WatchTask(self); break;
    default: return LIVE_E_UNEXPECTED;
    }
    if (result < 0) LiveSession_Reset(self);
    return result;
}

/* 0E0D30: LiveSession_Listen */
void LiveSession_Listen(LiveSession *self, int enable, int bitsPerSecond)
{
    if (enable) {
        LiveOldIdList_Remove(&self->id, &self->oldIds);
        XNetQosListen(&self->id, self->qosData, self->qosSize, bitsPerSecond, QOS_LISTEN_ENABLE | QOS_LISTEN_SET_DATA | QOS_LISTEN_SET_BITRATE);
        self->listening = TRUE;
        return;
    }
    if (!self->listening) return;
    self->listening = FALSE;
    if (bitsPerSecond == 1) XNetQosListen(&self->id, NULL, 0, 0, QOS_LISTEN_RELEASE);
    else {                                                  /* others may still know this id: say no for a while */
        LiveOldIdList_Add(&self->oldIds, &self->id, GetTickCount());
        XNetQosListen(&self->id, NULL, 0, bitsPerSecond, QOS_LISTEN_DISABLE | QOS_LISTEN_SET_BITRATE);
    }
}

/* 0E0DD0: LiveSession_SetQosData */
void LiveSession_SetQosData(LiveSession *self, unsigned short size, const void *data)
{
    self->qosSize = size;
    self->qosData = data;
    if (self->listening) XNetQosListen(&self->id, data, self->qosSize, 0, QOS_LISTEN_SET_DATA);
}

/* 0E0F20: LiveOldIdList_Add */
void LiveOldIdList_Add(LiveOldIdList *self, const LiveId *id, unsigned time)
{
    LiveOldId *item = malloc(sizeof(LiveOldId));
    item->id = *id;
    item->time = time;
    item->next = NULL;
    if (self->last) self->last->next = item;
    self->last = item;
    if (!self->first) self->first = item;
}

/* 0E0F60: LiveOldIdList_Remove */
void LiveOldIdList_Remove(const LiveId *id, LiveOldIdList *self)
{
    LiveOldId *item, *previous = NULL;
    for (item = self->first; item; previous = item, item = item->next) {
        if (item->id.low != id->low || item->id.high != id->high) continue;
        if (previous) previous->next = item->next;
        else self->first = item->next;
        if (self->last == item) self->last = previous;
        free(item);
        return;
    }
}

/* --- the search */

/* 0E08B0: LiveSearch_RemoveResult */
void LiveSearch_RemoveResult(LiveSearch *self, unsigned index)
{
    if (index >= self->count) return;
    self->count--;
    memcpy(&self->results[index], &self->results[index + 1], (self->count - index) * sizeof(LiveSearchResult));
}

/* 0E0FC0: LiveSearch_Reset */
void LiveSearch_Reset(LiveSearch *self)
{
    if (self->state < LIVESEARCH_RUNNING || self->state > LIVESEARCH_DONE) return;
    Live_CloseTask(&self->task);
    Live_ReleaseQos(&self->qos);
    self->count = 0;
    self->state = LIVESEARCH_NONE;
    self->error = 1;
}

static inline void LiveSearch_SetValue(LiveAttribute *attribute, LiveValue value)
{
    if (value.low == 0xFFFFFFFF && value.high == 0x7FFFFFFF) attribute->id = LIVE_ATTRIBUTE_NULL;       /* any */
    attribute->low = value.low;
    attribute->high = value.high;
}

/* 0E1020: LiveSearch_Start */
int LiveSearch_Start(LiveSearch *self, LiveValue value0, LiveValue value1, LiveValue value2, LiveValue value3, LiveValue value4, LiveValue value5, LiveValue value6, LiveValue value7)
{
    LiveAttribute attributes[8];
    int result;
    if (self->state == LIVESEARCH_DONE) {
        Live_ReleaseQos(&self->qos);
        self->count = 0;
        self->state = LIVESEARCH_NONE;
    }
    if (self->state != LIVESEARCH_NONE) return LIVE_E_UNEXPECTED;
    memset(attributes, 0, sizeof(attributes));
    LiveSearch_SetValue(&attributes[0], value0);
    LiveSearch_SetValue(&attributes[1], value1);
    LiveSearch_SetValue(&attributes[2], value2);
    LiveSearch_SetValue(&attributes[3], value3);
    LiveSearch_SetValue(&attributes[4], value4);
    LiveSearch_SetValue(&attributes[5], value5);
    LiveSearch_SetValue(&attributes[6], value6);
    LiveSearch_SetValue(&attributes[7], value7);
    result = XOnlineMatchSearch(LIVE_MATCH_BY_VALUES, LIVE_RESULTS_MAX, 8, attributes, XOnlineMatchSearchResultsLen(LIVE_RESULTS_MAX, LIVE_RESULT_ATTRIBUTES, g_LiveResultLayout), NULL, &self->task);
    if (result >= 0) self->state = LIVESEARCH_RUNNING;
    return result;
}

/* 0E11E0: LiveSearch_Measure (probes the sessions that were found again, now for their bandwidth) */
int LiveSearch_Measure(LiveSearch *self)
{
    unsigned i;
    if (self->state != LIVESEARCH_DONE) return LIVE_E_UNEXPECTED;
    Live_ReleaseQos(&self->qos);
    if (!self->count) return 0;
    for (i = 0; i < self->count; i++) {
        LiveSearchResult *result = &self->results[i];
        self->ids[i] = &result->id;
        self->hosts[i] = &result->host;
        self->keys[i] = &result->key;
        result->qos = NULL;
    }
    if (XNetQosLookup(self->count, self->hosts, self->ids, self->keys, 0, NULL, NULL, LIVE_PROBES, LIVE_PROBE_BITRATE, 0, NULL, &self->qos)) return LIVE_E_FAIL;
    self->state = LIVESEARCH_MEASURING;
    return 0;
}

static inline int LiveSearch_ReadResults(LiveSearch *self, LiveMatchResult *const *found, unsigned count)
{
    unsigned i;
    int error = 0;
    self->count = count;
    for (i = 0; i < count; i++) {
        LiveSearchResult *result = &self->results[i];
        const LiveMatchResult *from = found[i];
        result->id = from->id;
        result->key = from->key;
        result->host = from->host;
        result->publicOpen = from->publicOpen;
        result->privateOpen = from->privateOpen;
        result->publicFilled = from->publicFilled;
        result->privateFilled = from->privateFilled;
        error = XOnlineMatchSearchParse(from, LIVE_RESULT_ATTRIBUTES, g_LiveResultLayout, result);
        self->hosts[i] = &result->host;
        self->ids[i] = &result->id;
        self->keys[i] = &result->key;
        result->qos = NULL;
    }
    return error;                                           /* of the last one */
}

/* 0E12A0: LiveSearch_Process (every frame) */
int LiveSearch_Process(LiveSearch *self)
{
    LiveMatchResult **found;
    unsigned i, kept, count;
    int result;
    switch (self->state) {
    case LIVESEARCH_NONE: return 0;
    case LIVESEARCH_DONE: return self->error;
    case LIVESEARCH_MEASURING:
        for (i = 0; i < self->count; i++)
            if (!self->results[i].qos && self->qos->info[i].flags & QOS_COMPLETE) self->results[i].qos = &self->qos->info[i];
        if (self->qos->pending) return 0;
        self->state = LIVESEARCH_DONE;
        return self->error;
    case LIVESEARCH_PROBING:
        if (self->qos->pending) return 0;
        for (i = kept = 0, count = self->count; i < count; i++) {       /* drops those that did not answer or refused */
            LiveQosInfo *info = &self->qos->info[i];
            if (info->flags & QOS_CONTACTED && !(info->flags & QOS_DISABLED)) self->results[kept++].qos = info;
            else LiveSearch_RemoveResult(self, kept);
        }
        self->state = LIVESEARCH_DONE;
        return self->error;
    }
    result = XOnlineTaskContinue(self->task);
    if (!result) return result;
    self->error = result;
    self->state = LIVESEARCH_DONE;
    if (result >= 0) {
        result = XOnlineMatchSearchGetResults(self->task, &found, &count);
        if (result >= 0) {
            if (count) result = LiveSearch_ReadResults(self, found, count);
            else self->count = 0;
            if (count && !XNetQosLookup(count, self->hosts, self->ids, self->keys, 0, NULL, NULL, 0, LIVE_PROBE_BITRATE, 0, NULL, &self->qos)) self->state = LIVESEARCH_PROBING;
        }
    }
    XOnlineTaskClose(self->task);
    self->task = NULL;
    return result;
}

/* --- the look-up of one session */

/* 0E1540: LiveLookup_Start */
int LiveLookup_Start(LiveLookup *self, LiveId session)
{
    LiveAttribute attribute;
    int result;
    if (self->state == LIVELOOKUP_DONE) {
        self->count = 0;
        self->state = LIVELOOKUP_NONE;
    }
    if (self->state != LIVELOOKUP_NONE) return LIVE_E_UNEXPECTED;
    attribute.id = 0;
    attribute.changed = 0;
    attribute.low = session.low;
    attribute.high = session.high;
    result = XOnlineMatchSearch(LIVE_MATCH_BY_ID, 1, 1, &attribute, XOnlineMatchSearchResultsLen(1, 0, NULL), NULL, &self->task);
    if (result >= 0) self->state = LIVELOOKUP_RUNNING;
    return result;
}

/* 0E15C0: LiveLookup_Process (every frame) */
int LiveLookup_Process(LiveLookup *self)
{
    LiveMatchResult **found;
    unsigned i, count;
    int result;
    if (self->state == LIVELOOKUP_NONE) return 0;
    if (self->state == LIVELOOKUP_DONE) return self->error;
    result = XOnlineTaskContinue(self->task);
    if (!result) return result;
    self->error = result;
    self->state = LIVELOOKUP_DONE;
    if (result >= 0) {
        result = XOnlineMatchSearchGetResults(self->task, &found, &count);
        if (result >= 0) {
            self->count = count;
            for (i = 0; i < count; i++) {
                self->results[i].id = found[i]->id;
                self->results[i].key = found[i]->key;
                self->results[i].host = found[i]->host;
                self->results[i].publicOpen = found[i]->publicOpen;
                self->results[i].privateOpen = found[i]->privateOpen;
                self->results[i].publicFilled = found[i]->publicFilled;
                self->results[i].privateFilled = found[i]->privateFilled;
            }
        }
    }
    XOnlineTaskClose(self->task);
    self->task = NULL;
    return result;
}
