/* net_api_w23.c - net_api.c continued (agent w23): the NetAPI request list and the client DLL's net_api_t entries */
#include "net_w23.h"

/* 067C40: NetAPI_CancelAllRequests - frees every outstanding request */
void NetAPI_CancelAllRequests(void)
{
    w18_net_request_t *p, *n;
    for (p = g_netapi_requests; p; p = n) {
        n = p->next;
        free(p);
    }
    g_netapi_requests = 0;
}

/* 067C70: NetAPI_ClearResponses - frees the list of received responses */
void NetAPI_ClearResponses(void)
{
    w18_net_request_t *p, *n;
    for (p = g_netapi_responses; p; p = n) {
        n = p->next;
        free(p);
    }
    g_netapi_responses = 0;
}

/* 067E20: NetAPI_RemoveRequest (ebx = req) - frees req; the others are relinked in reverse order */
void NetAPI_RemoveRequest(w18_net_request_t *req)
{
    w18_net_request_t *p, *n, *kept = 0;
    if (!req)
        return;
    for (p = g_netapi_requests; p; p = n) {
        n = p->next;
        if (p == req) {
            free(p);
        } else {
            p->next = kept;
            kept = p;
        }
    }
    g_netapi_requests = kept;
}

/* 069150: NetAPI_AdrToString */
char *NetAPI_AdrToString(netadr_t *a)
{
    return NET_AdrToString(*a);
}

/* 069180: NetAPI_StringToAdr */
int NetAPI_StringToAdr(char *s, netadr_t *a)
{
    return NET_StringToAdr(s, a);
}

/* 0691A0: NetAPI_InitNetworking - NET_Config(true) as the compiler inlines it */
void NetAPI_InitNetworking(void)
{
    if (net_old_config == 1)
        return;
    net_old_config = 1;
    if (!noip)
        NET_OpenIP();
    if (net_first_config) {
        net_first_config = 0;
        NET_GetLocalAddress();
    }
    net_configured = 1;
}

/* 0691F0: NetAPI_CompareAdr */
int NetAPI_CompareAdr(netadr_t *a, netadr_t *b)
{
    return NET_CompareAdr(*a, *b);
}

/* 069250: NetAPI_Status */
void NetAPI_Status(w23_net_status_t *status)
{
    int connected, loss;
    if (!status)
        return;
    connected = cls_state != 1;   /* ca_disconnected */
    status->connected = connected;
    status->local_address = net_local_adr;
    status->remote_address = *(netadr_t *)(cls_netchan + 4);
    loss = 0;
    if (connected && cls_state == 5) {   /* ca_active */
        loss = Q_ftol(cl_packet_loss);
        if (loss < 0)
            loss = 0;
        if (loss > 100)
            loss = 100;
    }
    status->packet_loss = loss;
    status->latency = connected ? cl_latency : 0.0;
    if (connected)
        status->connection_time = realtime - (xreal)((w23_netchan_t *)cls_netchan)->connect_time;
    else
        status->connection_time = 0.0;
    status->rate = rate_cvar.value;
}

/* 069350: NetAPI_CancelRequest - the request with this context */
void NetAPI_CancelRequest(int context)
{
    w18_net_request_t *p;
    for (p = g_netapi_requests; p; p = p->next) {
        if (p->context == context) {
            NetAPI_RemoveRequest(p);
            return;
        }
    }
}
