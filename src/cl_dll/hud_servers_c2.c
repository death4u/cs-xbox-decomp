/* hud_servers_c2.c - asks servers for their details (hlsdk cl_dll/hud_servers.cpp; nothing on the Xbox starts a query) */
#include "hud_c2.h"
typedef struct { int type; byte ip[4], ipx[10]; unsigned short port; } netadr_t;
#define NETAPI_REQUEST_DETAILS 4
typedef struct {
    int error, context, type;
    netadr_t remote_address;                 /* 0C */
    double_a4 ping;                             /* 20: in seconds */
    void *response;
} net_response_t;
typedef struct {
    void (*InitNetworking)(void);
    void (*Status)(void *status);
    void (*SendRequest)(int context, int request, int flags, double timeout, netadr_t *remote_address, void (*response)(net_response_t *response));
    void (*CancelRequest)(int context);
    void (*CancelAllRequests)(void);
    char *(*AdrToString)(netadr_t *a);       /* 14 */
    int (*CompareAdr)(netadr_t *a, netadr_t *b);
    int (*StringToAdr)(char *s, netadr_t *a);
    const char *(*ValueForKey)(const char *s, const char *key);     /* 20 */
    void (*RemoveKey)(char *s, const char *key);
    void (*SetValueForKey)(char *s, const char *key, const char *value, int maxsize);
} net_api_t;
char *strcpy(char *, const char *);
#define NET_API ((net_api_t *)gEngfuncs.pNetAPI)
struct request_s { request_t *next; netadr_t remote_address; int context; };
struct server_s { server_t *next; netadr_t remote_address; char *info; int ping; };
_Static_assert(sizeof(netadr_t) == 0x14 && sizeof(net_response_t) == 0x2C && sizeof(request_t) == 0x1C && sizeof(server_t) == 0x20 && sizeof(CHudServers) == 0x440, "hud_servers.h");
#define MAX_QUERIES 20
GLOBAL(CHudServers *, g_pServers);           /* 552CA8 */
GLOBAL(int, context_id);                     /* 548E58 */
void CHudServers_AddServer(CHudServers *self, server_t **ppList, server_t *p);
void CHudServers_QueryThink(CHudServers *self); void CHudServers_ServerResponse(CHudServers *self, net_response_t *response);
void CHudServers_Destruct(CHudServers *self);

/* 1BA910: ServerResponse_f - callback from the engine */
void ServerResponse_f(net_response_t *response)
{
    if (g_pServers) CHudServers_ServerResponse(g_pServers, response);
}

/* 1BA930: CHudServers_ServerResponse */
void CHudServers_ServerResponse(CHudServers *self, net_response_t *response)
{
    request_t *p, *n, *newlist;
    server_t *browser;
    const char *szresponse;
    char sz[32];
    int len;
    /* remove it from the active list */
    for (p = self->m_pActiveList; p; p = p->next) {
        if (response->context != p->context) continue;
        newlist = NULL;
        for (n = self->m_pActiveList; n; ) {
            request_t *next = n->next;
            if (n != p) {
                n->next = newlist;
                newlist = n;
            }
            n = next;
        }
        self->m_pActiveList = newlist;
        self->m_nActiveQueries--;
        break;
    }
    if (response->error != 0 || response->type != NETAPI_REQUEST_DETAILS || !response->response) return;
    szresponse = response->response;
    len = strlen_(szresponse) + 100 + 1;
    sprintf(sz, "%i", (int)((xreal)response->ping * 1000.0));
    browser = malloc(sizeof(server_t));
    browser->remote_address = response->remote_address;
    browser->info = malloc(len);
    browser->ping = (int)((xreal)response->ping * 1000.0);
    strcpy(browser->info, szresponse);
    NET_API->SetValueForKey(browser->info, "address", NET_API->AdrToString(&response->remote_address), len);
    NET_API->SetValueForKey(browser->info, "ping", sz, len);
    CHudServers_AddServer(self, &self->m_pServers, browser);
}

/* 1BAAB0: CompareServers - 1 if p1 comes before p2: by ping, then by name */
int CompareServers(const server_t *p1, const server_t *p2)
{
    const char *n1, *n2;
    if (p1->ping < p2->ping) return 1;
    if (p1->ping == p2->ping && p1->info && p2->info) {
        n1 = NET_API->ValueForKey(p1->info, "hostname");
        n2 = NET_API->ValueForKey(p2->info, "hostname");
        if (n1 && n2 && stricmp(n1, n2) < 0) return 1;
    }
    return 0;
}

/* 1BAB20: CHudServers_AddServer - insert it into the sorted list */
void CHudServers_AddServer(CHudServers *self, server_t **ppList, server_t *p)
{
    server_t *list;
    if (!ppList || !p) return;
    self->m_nServerCount++;
    list = *ppList;
    if (!list) {                             /* what sort key? */
        p->next = NULL;
        *ppList = p;
        return;
    }
    if (CompareServers(p, list)) {           /* put at the head */
        p->next = *ppList;
        *ppList = p;
        return;
    }
    while (list->next) {
        if (CompareServers(p, list->next)) {
            p->next = list->next->next;      /* as in the original: the server that was here is lost */
            list->next = p;
            return;
        }
        list = list->next;
    }
    p->next = NULL;                          /* just add at the end */
    list->next = p;
}

/* 1BABA0: CHudServers_Think */
void CHudServers_Think(CHudServers *self, double time)
{
    request_t *p;
    int c = 0;
    self->m_fElapsed += (xreal)time;
    if (!self->m_nRequesting || !self->m_nQuerying) return;
    CHudServers_QueryThink(self);
    for (p = self->m_pServerList; p; p = p->next) c++;
    for (p = self->m_pActiveList; p; p = p->next) c++;
    if (c > 0) return;                       /* still waiting for some of them */
    self->m_dStarted = 0;
    self->m_nRequesting = 0;
    self->m_nDone = 0;
    self->m_nQuerying = 0;
    self->m_nActiveQueries = 0;
}

/* 1BAC30: CHudServers_QueryThink - feed in the next servers, at most 21 at the same time */
void CHudServers_QueryThink(CHudServers *self)
{
    request_t *p;
    if (!self->m_nRequesting || self->m_nDone || !self->m_nQuerying) return;
    if (self->m_nActiveQueries > MAX_QUERIES) return;
    while ((p = self->m_pServerList)) {
        self->m_pServerList = p->next;       /* no longer waiting */
        p->context = context_id;
        NET_API->SendRequest(context_id++, NETAPI_REQUEST_DETAILS, 0, 2.0, &p->remote_address, ServerResponse_f);
        self->m_nActiveQueries++;
        p->next = self->m_pActiveList;       /* add to the active list */
        self->m_pActiveList = p;
        if (self->m_nActiveQueries > MAX_QUERIES) break;
    }
}

/* 1BACF0: CHudServers_ClearServerList */
void CHudServers_ClearServerList(server_t **ppList)
{
    server_t *p, *n;
    if (!ppList) return;
    for (p = *ppList; p; p = n) {
        n = p->next;
        if (p->info) free(p->info);
        free(p);
    }
    *ppList = NULL;
}

static inline void ClearRequestList(request_t **ppList)
{
    request_t *p, *n;
    for (p = *ppList; p; p = n) {
        n = p->next;
        free(p);
    }
    *ppList = NULL;
}

/* 1BAD30: CHudServers_Construct */
CHudServers *CHudServers_Construct(CHudServers *self)
{
    self->m_nRequesting = 0;
    self->m_dStarted = 0;
    self->m_nDone = 0;
    self->m_pServerList = NULL;
    self->m_pServers = NULL;
    self->m_pActiveList = NULL;
    self->m_nQuerying = 0;
    self->m_nActiveQueries = 0;
    self->m_fElapsed = 0;
    self->m_pPingRequest = self->m_pRulesRequest = self->m_pPlayersRequest = NULL;
    return self;
}

/* 1BAD90: CHudServers_Destruct */
void CHudServers_Destruct(CHudServers *self)
{
    ClearRequestList(&self->m_pActiveList);
    ClearRequestList(&self->m_pServerList);
    CHudServers_ClearServerList(&self->m_pServers);
    self->m_nServerCount = 0;
    if (self->m_pPingRequest) { free(self->m_pPingRequest); self->m_pPingRequest = NULL; }
    if (self->m_pRulesRequest) { free(self->m_pRulesRequest); self->m_pRulesRequest = NULL; }
    if (self->m_pPlayersRequest) { free(self->m_pPlayersRequest); self->m_pPlayersRequest = NULL; }
}

/* 1BAE40: ServersInit */
void ServersInit(void)
{
    CHudServers *servers = g_pServers;
    if (servers) {
        CHudServers_Destruct(servers);
        free(servers);
        g_pServers = NULL;
    }
    servers = malloc(sizeof(CHudServers));
    g_pServers = servers ? CHudServers_Construct(servers) : NULL;
}
