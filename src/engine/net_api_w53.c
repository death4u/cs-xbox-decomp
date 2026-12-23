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

/* net_message readers as the compiler inlines them here */
static inline void w53_BeginReading(void)
{
    msg_readcount = 0;
    msg_badread = 0;
}
static inline int w53_ReadByte(void)
{
    if (msg_readcount + 1 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    return net_message.data[msg_readcount++];
}
static inline int w53_ReadChar(void)
{
    if (msg_readcount + 1 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    return (signed char)net_message.data[msg_readcount++];
}
static inline int w53_ReadShort(void)
{
    int c;
    if (msg_readcount + 2 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    c = (short)(net_message.data[msg_readcount] + (net_message.data[msg_readcount + 1] << 8));
    msg_readcount += 2;
    return c;
}
static inline int w53_ReadLong(void)
{
    int c;
    if (msg_readcount + 4 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    c = net_message.data[msg_readcount] + (net_message.data[msg_readcount + 1] << 8)
        + (net_message.data[msg_readcount + 2] << 16) + (net_message.data[msg_readcount + 3] << 24);
    msg_readcount += 4;
    return c;
}
static inline float w53_ReadFloat(void)       /* no bounds check (Quake's MSG_ReadFloat) */
{
    union { unsigned char b[4]; float f; } dat;
    dat.b[0] = net_message.data[msg_readcount];
    dat.b[1] = net_message.data[msg_readcount + 1];
    dat.b[2] = net_message.data[msg_readcount + 2];
    dat.b[3] = net_message.data[msg_readcount + 3];
    msg_readcount += 4;
    return dat.f;
}
static inline void w53_strncpy(char *dest, const char *src, int count)   /* Q_strncpy as inlined */
{
    while (*src && count--)
        *dest++ = *src++;
    if (count > 0)
        *dest = 0;
}

/* 0680F0: NetAPI_ParsePlayers - a players reply (-1 'D' count, then slot, name, frags, time) into the info
 * string: players, p<slot>name, p<slot>frags, p<slot>time */
void NetAPI_ParsePlayers(char *info)
{
    char buf[256];
    int count, i, slot;
    const char *s;

    *info = 0;
    w53_BeginReading();
    MSG_ReadLong();
    w53_ReadByte();
    count = w53_ReadByte();
    Info_SetValueForStarKey(info, "players", va("%i", count), NETAPI_INFO_SIZE);
    for (i = 0; i < count; i++) {
        slot = w53_ReadByte();
        s = MSG_ReadString();
        if (!s)
            return;
        Q_snprintf(buf, sizeof(buf), "%s", s);
        Info_SetValueForKey(info, va("p%iname", slot), buf, NETAPI_INFO_SIZE);
        Q_snprintf(buf, sizeof(buf), "%i", w53_ReadLong());
        Info_SetValueForKey(info, va("p%ifrags", slot), buf, NETAPI_INFO_SIZE);
        Q_snprintf(buf, sizeof(buf), "%.2f", (double)w53_ReadFloat());
        Info_SetValueForKey(info, va("p%itime", slot), buf, NETAPI_INFO_SIZE);
    }
}

/* 068380: NetAPI_ParseRules - a rules reply (-1 'E' count, then key/value pairs) into the info string */
void NetAPI_ParseRules(char *info)
{
    char key[64], value[1024];
    int count, i;
    const char *s;

    *info = 0;
    w53_BeginReading();
    MSG_ReadLong();
    w53_ReadByte();
    count = w53_ReadShort();
    Info_SetValueForStarKey(info, "rules", va("%i", count), NETAPI_INFO_SIZE);
    for (i = 0; i < count; i++) {
        s = MSG_ReadString();
        if (!s || !*s)
            return;
        w53_strncpy(key, s, sizeof(key) - 1);
        key[sizeof(key) - 1] = 0;
        s = MSG_ReadString();
        if (!s)
            return;
        w53_strncpy(value, s, sizeof(value) - 1);
        value[sizeof(value) - 1] = 0;
        Info_SetValueForKey(info, key, value, NETAPI_INFO_SIZE);
    }
}

/* 068510: NetAPI_ParseDetails (esi = info) - a details reply (-1 'm', address, hostname, map, gamedir, game
 * description, current and max players, protocol, server type, os, password, secure, and the mod's url,
 * download url, version, size, server-only and client dll flags) into the info string */
void NetAPI_ParseDetails(char *info)
{
    int mod;

    *info = 0;
    w53_BeginReading();
    MSG_ReadLong();
    w53_ReadByte();
    MSG_ReadString();
    Info_SetValueForKey(info, "hostname", MSG_ReadString(), NETAPI_INFO_SIZE);
    Info_SetValueForStarKey(info, "map", MSG_ReadString(), NETAPI_INFO_SIZE);
    Info_SetValueForStarKey(info, "gamedir", MSG_ReadString(), NETAPI_INFO_SIZE);
    Info_SetValueForStarKey(info, "gamedesc", MSG_ReadString(), NETAPI_INFO_SIZE);
    Info_SetValueForStarKey(info, "current", va("%i", MSG_ReadLong()), NETAPI_INFO_SIZE);
    Info_SetValueForStarKey(info, "max", va("%i", MSG_ReadLong()), NETAPI_INFO_SIZE);
    Info_SetValueForStarKey(info, "protocol", va("%i", w53_ReadByte()), NETAPI_INFO_SIZE);
    Info_SetValueForStarKey(info, "type", va("%c", w53_ReadChar()), NETAPI_INFO_SIZE);
    Info_SetValueForStarKey(info, "os", va("%c", w53_ReadChar()), NETAPI_INFO_SIZE);
    Info_SetValueForStarKey(info, "pw", w53_ReadByte() ? "Y" : "N", NETAPI_INFO_SIZE);
    Info_SetValueForStarKey(info, "secure", w53_ReadByte() ? "1" : "0", NETAPI_INFO_SIZE);
    mod = w53_ReadByte() != 0;
    Info_SetValueForStarKey(info, "mod", mod ? "Y" : "N", NETAPI_INFO_SIZE);
    if (!mod)
        return;
    Info_SetValueForStarKey(info, "mod_url", MSG_ReadString(), NETAPI_INFO_SIZE);
    Info_SetValueForStarKey(info, "mod_dl", MSG_ReadString(), NETAPI_INFO_SIZE);
    MSG_ReadString();
    Info_SetValueForStarKey(info, "mod_ver", va("%i", MSG_ReadLong()), NETAPI_INFO_SIZE);
    Info_SetValueForStarKey(info, "mod_size", va("%i", MSG_ReadLong()), NETAPI_INFO_SIZE);
    Info_SetValueForStarKey(info, "svonly", w53_ReadByte() ? "Y" : "N", NETAPI_INFO_SIZE);
    Info_SetValueForStarKey(info, "cldll", w53_ReadByte() ? "Y" : "N", NETAPI_INFO_SIZE);
}

/* 068930: NetAPI_ParseServerList - a master server's list (-1 'f' '\n', the next batch's id, then 6 bytes per
 * server: ip and big endian port) onto the response list; with more to come, asks for the next batch and returns 0 */
int NetAPI_ParseServerList(void)
{
    char address[128];
    unsigned char data[1024];
    netadr_t adr;
    sizebuf_t msg;
    int next, n, ip0, ip1, ip2, ip3, port;
    w53_server_t *p;

    memset(address, 0, sizeof(address));
    w53_BeginReading();
    MSG_ReadLong();
    w53_ReadByte();
    w53_ReadByte();
    next = MSG_ReadLong();
    for (n = (net_message.cursize - msg_readcount) / 6; n > 0; n--) {
        memset(address, 0, sizeof(address));
        ip0 = w53_ReadByte();
        ip1 = w53_ReadByte();
        ip2 = w53_ReadByte();
        ip3 = w53_ReadByte();
        port = w53_ReadShort();
        Q_snprintf(address, sizeof(address), "%i.%i.%i.%i:%i", ip0 & 0xFF, ip1 & 0xFF, ip2 & 0xFF, ip3 & 0xFF,
                   (unsigned short)(((port & 0xFF) << 8) + ((port >> 8) & 0xFF)));
        if (NET_StringToAdr(address, &adr)) {
            p = malloc(sizeof(*p));
            memset(p, 0, sizeof(*p));
            p->adr = adr;
            p->next = (w53_server_t *)g_netapi_responses;
            g_netapi_responses = (w18_net_request_t *)p;
        }
    }
    if (!next)
        return 1;

    memset(&msg, 0, sizeof(msg));
    msg.buffername = "NET_ParseServerList";
    msg.data = data;
    msg.maxsize = sizeof(data);
    msg.cursize = 0;
    NetAPI_WriteGetServersBatch(next, &msg);
    if (msg.cursize)
        NET_SendPacket(0, msg.cursize, msg.data, net_from);
    return 0;
}

/* w53_Respond (helper, inlined in the original): the answer to req, passed to its response callback */
static void w53_Respond(w18_net_request_t *req, void *response, int with_address)
{
    w18_net_response_t r;
    if (with_address)
        r.remote_address = net_from;
    r.error = 0;
    r.context = req->context;
    r.type = req->request;
    r.ping = realtime - req->timesent;
    r.response = response;
    req->response(&r);
}

/* 068D60: Net_APIProcess - a connectionless reply to a NetAPI request ('f' server list, 'j' ping, 'D' players,
 * 'E' rules, 'm' details): the matching request's callback gets it (with the round trip time); requests without
 * flag 1 are then removed.  Returns 1 when a request took it */
int Net_APIProcess(void)
{
    char info[2052];
    w18_net_request_t *req;
    w18_net_response_t r;
    int c, ret = 0;

    info[0] = 0;
    w53_BeginReading();
    MSG_ReadLong();
    c = w53_ReadChar();
    switch (c) {
    case 'f':
        if (!NetAPI_ParseServerList())
            return 0;
        req = NetAPI_FindRequest(NETAPI_REQUEST_SERVERLIST, &net_from);
        if (req) {
            if (req->response) {
                Q_memset(&r, 0, sizeof(r));
                r.context = req->context;
                r.type = req->request;
                r.error = 0;
                r.response = g_netapi_responses;
                r.ping = realtime - req->timesent;
                req->response(&r);
            }
            if (!(req->_x0C & 1))
                NetAPI_RemoveRequest(req);
            ret = 1;
        }
        NetAPI_ClearResponses();
        return ret;
    case 'm':
        req = NetAPI_FindRequest(NETAPI_REQUEST_DETAILS, &net_from);
        if (!req)
            return 0;
        if (req->response) {
            NetAPI_ParseDetails(info);
            w53_Respond(req, info, 1);
        }
        break;
    case 'j':
        req = NetAPI_FindRequest(NETAPI_REQUEST_PING, &net_from);
        if (!req)
            return 0;
        if (req->response)
            w53_Respond(req, info, 1);
        break;
    case 'D':
        req = NetAPI_FindRequest(NETAPI_REQUEST_PLAYERS, &net_from);
        if (!req)
            return 0;
        if (req->response) {
            NetAPI_ParsePlayers(info);
            w53_Respond(req, info, 1);
        }
        break;
    case 'E':
        req = NetAPI_FindRequest(NETAPI_REQUEST_RULES, &net_from);
        if (!req)
            return 0;
        if (req->response) {
            NetAPI_ParseRules(info);
            w53_Respond(req, info, 1);
        }
        break;
    default:
        Con_Printf("Net_APIProcess: Unknown message type %i\n", c);
        return 0;
    }
    if (!(req->_x0C & 1))
        NetAPI_RemoveRequest(req);
    return 1;
}
