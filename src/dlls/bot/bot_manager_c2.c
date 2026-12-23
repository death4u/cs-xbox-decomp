/* bot_manager_c2.c - what the bots know about grenades and the bomb (decompiled from default.xbe; ReGameDLL bot_manager.cpp) */
#include "bot_c2.h"
#include "nav_area_c2.h"
CBasePlayer *GetClassPtr_CBasePlayer(entvars_t *pev);

GLOBAL(char, g_szNavFilename[]);        /* 5BE5A0 */
void free(void *);
void *malloc(unsigned);
int sprintf(char *, const char *, ...);
void CBotManager_DestroyAllGrenades(CBotManager *self);
enum { WEAPON_SMOKEGRENADE_ = 9, SMOKE_FADE_TIME = 4 };
static const float smokeRadius = 135;   /* for smoke grenades */

/* 158DD0: Vector_NormalizeInPlace (returns the length; a zero vector becomes "up") */
float Vector_NormalizeInPlace(float *v)
{
    xreal length = sqrt((xreal)v[0] * v[0] + (xreal)v[1] * v[1] + (xreal)v[2] * v[2]);
    if (length > 0) {
        xreal scale = 1 / length;
        v[0] = scale * v[0];
        v[1] = scale * v[1];
        v[2] = scale * v[2];
    } else {
        v[0] = 0;
        v[1] = 0;
        v[2] = 1;
    }
    return length;
}

/* 158E30: CBotManager_RestartRound (the constructor's part, too) */
void CBotManager_RestartRound(CBotManager *self)
{
    self->m_x04 = 0;
    self->m_x08 = 0;
    self->m_x0C = 0;
    CBotManager_DestroyAllGrenades(self);
}

/* an entry whose grenade is gone and whose smoke has vanished is removed.  Returns the next entry then, else NULL */
static StdListNode *RemoveExpired(CBotManager *self, StdListNode *it)
{
    ActiveGrenade *ag = (ActiveGrenade *)it->value;
    if (ag->m_entity || !(gpGlobals->time > ag->m_dieTimestamp)) return NULL;
    free(ag);
    StdListNode *next = it->next;
    if (it != self->m_activeGrenadeList.head) {   /* erase */
        it->prev->next = it->next;
        it->next->prev = it->prev;
        free(it);
        self->m_activeGrenadeList.size--;
    }
    return next;
}

static void DrawBeam(const float *a, const float *b, int green) { UTIL_DrawBeamPoints(a[0], a[1], a[2], b[0], b[1], b[2], 1, 255, green, 0); }

/* a half circle of beams around the center, in the plane of one horizontal axis and the vertical one */
static void DrawSmoke(const float *center, int axis)
{
    float edge[3], lastEdge[3] = { center[0], center[1], center[2] };
    lastEdge[axis] = (xreal)center[axis] + smokeRadius;
    for (float angle = 0; angle <= 180; angle += 22.5f) {
        edge[0] = center[0];
        edge[1] = center[1];
        edge[axis] = BotCOS(angle) * (xreal)smokeRadius + center[axis];
        edge[2] = BotCOS(angle - 90) * (xreal)smokeRadius + center[2];
        DrawBeam(edge, lastEdge, 50);
        for (int i = 0; i < 3; i++) lastEdge[i] = edge[i];
    }
}

/* bot_debug 5 shows the grenades */
static void DrawGrenades(CBotManager *self)
{
    StdListNode *it = self->m_activeGrenadeList.head->next;
    while (it != self->m_activeGrenadeList.head) {
        StdListNode *next = RemoveExpired(self, it);
        if (next) {
            it = next;
            continue;
        }
        const float *pos = ((ActiveGrenade *)it->value)->m_detonationPosition;
        float edge[3] = { pos[0], pos[1], (xreal)pos[2] + 50 };
        it = it->next;
        DrawBeam(pos, edge, 100);
        DrawSmoke(pos, 0);
        DrawSmoke(pos, 1);
    }
}

/* 158E50: CBotManager_StartFrame */
void CBotManager_StartFrame(CBotManager *self)
{
    if (cv_bot_debug.value == 5) DrawGrenades(self);
    V_CBotManager_MaintainBotQuota(self);
}

/* 159240: CBotManager_GetNavMapFilename (the path of the developers' machine) */
const char *CBotManager_GetNavMapFilename(void)
{
    sprintf(g_szNavFilename, "D:\\cstrike\\maps\\%s.nav", STRING(gpGlobals->mapname));
    return g_szNavFilename;
}

/* 159270: CBotManager_OnEvent (tells all bots about an event) */
void CBotManager_OnEvent(CBotManager *self, int event, CBaseEntity *pEntity, CBaseEntity *pOther)
{
    edict_t *ed = NULL;
    for (;;) {
        ed = g_engfuncs.pfnFindEntityByString(ed, "classname", "player");
        if (!ed || !g_engfuncs.pfnEntOffsetOfPEntity(ed)) return;
        CBaseEntity *pPlayer = PRIVATE(ed);
        if (!pPlayer) return;
        ed = ENT(pPlayer->pev);
        if (!ed || !g_engfuncs.pfnEntOffsetOfPEntity(ed)) return;   /* FNullEnt */
        if (!V_CBaseEntity_IsPlayer(pPlayer) || pPlayer->pev->flags == (int)0x80000000) continue;   /* only FL_DORMANT: a free slot */
        CBasePlayer *pBot = GetClassPtr_CBasePlayer(pPlayer->pev);
        /* do not send self-generated event */
        if (pEntity != (CBaseEntity *)pBot && V_CBasePlayer_IsBot(pBot)) V_CBot_OnEvent(pBot, event, pEntity, pOther);
    }
}

/* 159380: CCSBotManager_SetLooseBomb */
void CCSBotManager_SetLooseBomb(CCSBotManager *self, CBaseEntity *bomb)
{
    if (bomb) {
        edict_t *ed = ENT(bomb->pev);
        self->m_looseBomb.m_pent = ed;
        if (ed) self->m_looseBomb.m_serialnumber = ed->serialnumber;
        self->m_looseBombArea = CNavAreaGrid_GetNearestNavArea(&TheNavAreaGrid, bomb->pev->origin, false);
    } else {
        self->m_looseBomb.m_pent = NULL;
        self->m_looseBomb.m_serialnumber = 0;
        self->m_looseBombArea = NULL;
    }
}

static CBaseEntity *LooseBomb(CCSBotManager *self)
{
    edict_t *ed = self->m_looseBomb.m_pent;
    return ed && ed->serialnumber == self->m_looseBomb.m_serialnumber ? PRIVATE(ed) : NULL;
}

/* 1593C0: CCSBotManager_GetLooseBomb (a bomb that fell into the deep of de_prodigy does not count) */
CBaseEntity *CCSBotManager_GetLooseBomb(CCSBotManager *self)
{
    edict_t *ed = self->m_looseBomb.m_pent;
    if (ed && ed->serialnumber == self->m_looseBomb.m_serialnumber && LooseBomb(self)->pev->origin[2] < -800 && !stricmp(STRING(gpGlobals->mapname), "de_prodigy")) return NULL;
    return LooseBomb(self);
}

/* 1598D0: StdList_BuyHead (std::list: the node before the first and after the last one) */
StdListNode *StdList_BuyHead(void)
{
    StdListNode *node = malloc(sizeof(StdListNode));
    if (node) {
        node->next = node;
        node->prev = node;
    }
    return node;
}

/* 1598F0: StdList_BuyNode */
StdListNode *StdList_BuyNode(StdListNode *next, StdListNode *prev, const int *value)
{
    StdListNode *node = malloc(sizeof(StdListNode));
    if (node) {
        node->next = next;
        node->prev = prev;
        node->value = *value;
    }
    return node;
}

/* 159920: StdList_IncreaseSize (throws "list<T> too long" at 0x3FFFFFFF entries) */
void StdList_IncreaseSize(StdList *self, int count) { self->size += count; }

/* 159430: CBotManager_AddGrenade (add an active grenade to the bot's awareness) */
void CBotManager_AddGrenade(CBotManager *self, int type, CBaseEntity *grenade)
{
    ActiveGrenade *ag = malloc(sizeof(ActiveGrenade));
    if (ag) {
        ag->m_id = type;
        ag->m_entity = grenade;
        for (int i = 0; i < 3; i++) ag->m_detonationPosition[i] = grenade->pev->origin[i];
        ag->m_dieTimestamp = 0;
    }
    StdListNode *head = self->m_activeGrenadeList.head;   /* push_back */
    int value = (int)ag;
    StdListNode *node = StdList_BuyNode(head, head->prev, &value);
    StdList_IncreaseSize(&self->m_activeGrenadeList, 1);
    head->prev = node;
    node->prev->next = node;
}

/* 1594B0: CBotManager_RemoveGrenade (the grenade entity in the world is going away; its smoke stays a while) */
void CBotManager_RemoveGrenade(CBotManager *self, CBaseEntity *grenade)
{
    StdListNode *head = self->m_activeGrenadeList.head;
    for (StdListNode *it = head->next; it != head; it = it->next) {
        ActiveGrenade *ag = (ActiveGrenade *)it->value;
        if (ag->m_entity != grenade) continue;
        if (ag->m_id == WEAPON_SMOKEGRENADE_) ag->m_dieTimestamp = (xreal)gpGlobals->time + SMOKE_FADE_TIME;
        ag->m_entity = NULL;
        return;
    }
}

/* 1594F0: CBotManager_DestroyAllGrenades */
void CBotManager_DestroyAllGrenades(CBotManager *self)
{
    StdListNode *head = self->m_activeGrenadeList.head;
    for (StdListNode *it = head->next; it != head; it = it->next)
        if (it->value) free((void *)it->value);
    StdListNode *it = head->next;   /* clear */
    head->next = head;
    head->prev = head;
    self->m_activeGrenadeList.size = 0;
    while (it != head) {
        StdListNode *next = it->next;
        free(it);
        it = next;
    }
}

static xreal LengthSq(xreal x, xreal y, xreal z) { return z * z + y * y + x * x; }
static xreal DistanceSq(const float *a, const float *b) { return LengthSq((xreal)a[0] - b[0], (xreal)a[1] - b[1], (xreal)a[2] - b[2]); }

/* 159550: CBotManager_IsLineBlockedBySmoke (return true if line intersects smoke volume: at least 70 % of the radius of a cloud) */
byte CBotManager_IsLineBlockedBySmoke(CBotManager *self, const float *from, const float *to)
{
    const float smokeRadiusSq = smokeRadius * smokeRadius;
    /* distance along line of sight covered by smoke */
    float totalSmokedLength = 0;
    /* compute unit vector and length of line of sight segment */
    float sightDir[3];
    for (int i = 0; i < 3; i++) sightDir[i] = (xreal)to[i] - from[i];
    float sightLength = Vector_NormalizeInPlace(sightDir);
    StdListNode *it = self->m_activeGrenadeList.head->next;
    while (it != self->m_activeGrenadeList.head) {
        const ActiveGrenade *ag = (const ActiveGrenade *)it->value;
        /* lazy validation */
        StdListNode *next = RemoveExpired(self, it);
        if (next) {
            it = next;
            continue;
        }
        it = it->next;
        if (ag->m_id != WEAPON_SMOKEGRENADE_) continue;
        const float *smokeOrigin = ag->m_detonationPosition;
        float toGrenade[3], close[3];
        for (int i = 0; i < 3; i++) toGrenade[i] = (xreal)smokeOrigin[i] - from[i];
        float alongDist = (xreal)toGrenade[2] * sightDir[2] + (xreal)toGrenade[1] * sightDir[1] + (xreal)toGrenade[0] * sightDir[0];
        /* compute closest point to grenade along line of sight ray, constrain closest point to line segment */
        if (alongDist < 0) for (int i = 0; i < 3; i++) close[i] = from[i];
        else if (alongDist >= sightLength) for (int i = 0; i < 3; i++) close[i] = to[i];
        else {
            float z = (xreal)sightDir[2] * alongDist;
            close[0] = (xreal)sightDir[0] * alongDist + from[0];
            close[1] = (xreal)sightDir[1] * alongDist + from[1];
            close[2] = (xreal)z + from[2];
        }
        /* if closest point is within smoke radius, the line overlaps the smoke cloud */
        float lengthSq = DistanceSq(close, smokeOrigin);
        if (!(lengthSq < smokeRadiusSq)) continue;
        /* some portion of the ray intersects the cloud */
        BOOL fromInside = LengthSq(toGrenade[0], toGrenade[1], toGrenade[2]) < smokeRadiusSq, toInside = DistanceSq(smokeOrigin, to) < smokeRadiusSq;
        if (fromInside && toInside) {   /* both 'from' and 'to' lie within the cloud: entire length is smoked */
            totalSmokedLength = sqrt(DistanceSq(to, from)) + totalSmokedLength;
            continue;
        }
        /* compute half of total smoked length as if ray crosses entire cloud chord */
        xreal halfSmokedLength = sqrt((xreal)smokeRadiusSq - lengthSq);
        if (fromInside) {   /* 'from' is inside the cloud, 'to' is outside */
            xreal d = sqrt(DistanceSq(close, from));
            if (alongDist > 0) totalSmokedLength = d + halfSmokedLength + totalSmokedLength;   /* ray goes thru 'close' */
            else totalSmokedLength = halfSmokedLength - d + totalSmokedLength;                 /* ray starts after 'close' */
        } else if (toInside) {   /* 'from' is outside the cloud, 'to' is inside */
            xreal x = (xreal)to[0] - smokeOrigin[0], y = (xreal)to[1] - smokeOrigin[1], z = (xreal)to[2] - smokeOrigin[2], d = sqrt(DistanceSq(close, to));
            if (z * sightDir[2] + y * sightDir[1] + x * sightDir[0] > 0) totalSmokedLength = d + halfSmokedLength + totalSmokedLength;   /* ray goes thru 'close' */
            else totalSmokedLength = halfSmokedLength - d + totalSmokedLength;                                                           /* ray ends before 'close' */
        } else   /* 'from' and 'to' lie outside of the cloud: the line of sight completely crosses it */
            totalSmokedLength = halfSmokedLength + halfSmokedLength + totalSmokedLength;
    }
    /* define how much smoke a bot can see thru */
    const float maxSmokedLength = 0.7f * smokeRadius;
    /* return true if the total length of smoke-covered line-of-sight is too much */
    return totalSmokedLength > maxSmokedLength;
}
