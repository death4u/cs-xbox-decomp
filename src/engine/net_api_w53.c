/* net_api_w53.c - net_api.c continued (agent w53): sending NetAPI requests (the client DLL's server browser) and
 * parsing the servers' responses */
#include "net_api_w53.h"

/* 067CA0: NetAPI_FindRequest - the outstanding request of this type that a packet from `from` answers: a broadcast
 * request takes any answer of its kind, else the addresses must match (loopback, or IP address and port) */
w18_net_request_t *NetAPI_FindRequest(int request, const netadr_t *from)
{
    w18_net_request_t *p;
    for (p = g_netapi_requests; p; p = p->next) {
        const netadr_t *a = &p->remote_address;
        if (p->request != request)
            continue;
        if (a->type == W53_NA_BROADCAST && (from->type == W53_NA_BROADCAST || from->type == W53_NA_IP))
            return p;
        if (a->type == W53_NA_BROADCAST_IPX && (from->type == W53_NA_BROADCAST_IPX || from->type == W53_NA_IPX))
            return p;
        if (from->type != a->type)
            continue;
        if (from->type == W53_NA_LOOPBACK)
            return p;
        if (from->type == W53_NA_IP && from->ip[0] == a->ip[0] && from->ip[1] == a->ip[1] && from->ip[2] == a->ip[2]
            && from->ip[3] == a->ip[3] && from->port == a->port)
            return p;
    }
    return 0;
}

/* 067EB0: NetAPI_WriteGetServersBatch (eax = start, esi = msg) - the master server query A2M_GET_SERVERS_BATCH:
 * 'e' and the first server's id (little endian) */
void NetAPI_WriteGetServersBatch(int start, sizebuf_t *msg)
{
    unsigned char *p;
    *(unsigned char *)SZ_GetSpace(msg, 1) = 'e';
    p = SZ_GetSpace(msg, 4);
    p[0] = start;
    p[3] = start >> 24;
    p[1] = start >> 8;
    p[2] = start >> 16;
}

/* 067EF0: NetAPI_SendRequest - queues the request (sent now, times out after `timeout`) and sends its query
 * out of band: the master's server list, or "ping", "rules", "players", "details" */
void NetAPI_SendRequest(int context, int request, int flags, double timeout, netadr_t *remote_address,
                        void (*response)(w18_net_response_t *r))
{
    unsigned char data[1024];
    sizebuf_t msg;
    w18_net_request_t *p;

    memset(&msg, 0, sizeof(msg));
    msg.buffername = "Net_SendRequest";
    msg.data = data;
    msg.maxsize = sizeof(data);
    msg.cursize = 0;

    p = malloc(sizeof(*p));
    memset(p, 0, sizeof(*p));
    p->timesent = realtime;
    p->timeout = timeout;
    p->context = context;
    p->_x0C = flags;
    p->request = request;
    p->remote_address = *remote_address;
    p->response = response;
    p->next = g_netapi_requests;
    g_netapi_requests = p;

    switch (request) {
    case NETAPI_REQUEST_SERVERLIST:
        NetAPI_ClearResponses();
        NetAPI_WriteGetServersBatch(0, &msg);
        break;
    case NETAPI_REQUEST_PING:
        MSG_WriteLong(&msg, -1);
        MSG_WriteString(&msg, "ping\n");
        break;
    case NETAPI_REQUEST_RULES:
        MSG_WriteLong(&msg, -1);
        MSG_WriteString(&msg, "rules\n");
        break;
    case NETAPI_REQUEST_PLAYERS:
        MSG_WriteLong(&msg, -1);
        MSG_WriteString(&msg, "players\n");
        break;
    case NETAPI_REQUEST_DETAILS:
        MSG_WriteLong(&msg, -1);
        MSG_WriteString(&msg, "details\n");
        break;
    default:
        Con_Printf("Unknown request type:  %i\n", request);
        break;
    }
    if (msg.cursize > 0)
        NET_SendPacket(0, msg.cursize, msg.data, p->remote_address);
}

/* 069380: NetAPI_CancelAllRequests_api - the client DLL's net_api_t CancelAllRequests (jumps to 067C40) */
void NetAPI_CancelAllRequests_api(void)
{
    NetAPI_CancelAllRequests();
}
