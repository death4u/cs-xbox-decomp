/* net_ws_w29.c - net_ws.c continued (agent w29): error strings, address strings, fake lag / loss, split packets,
 * the socket queue, the network thread, opening the sockets and NET_Config.  The sockets (Xbox WinSock / XNet) are
 * behind native ws_* names (src/platform/xapi/xapi.h); on the Vita they report "network down", so NET_Config opens
 * nothing and only the loopback queues carry packets (offline play with bots). */
#include "net_w29.h"

#define AF_INET 2
#define NS_CLIENT 0
#define NS_SERVER 1
#define NET_LOCK()   do { if (NET_LOCKED()) pRtlEnterCriticalSection(g_netCritSec); } while (0)
#define NET_UNLOCK() do { if (NET_LOCKED()) pRtlLeaveCriticalSection(g_netCritSec); } while (0)
#define WSAEMSGSIZE 10040
#define WSAEAFNOSUPPORT 10047
#define FIONBIO 0x8004667E
#define SOL_SOCKET 0xFFFF
#define SO_REUSEADDR 4
#define SO_BROADCAST 0x20

/* 06B8B0: NET_ErrorString (eax = code) */
const char *NET_ErrorString(int code)
{
    switch (code) {
    case 10004: return "WSAEINTR";
    case 10009: return "WSAEBADF";
    case 10013: return "WSAEACCES";
    case 10014: return "WSAEFAULT";
    case 10022: return "WSAEINVAL";
    case 10024: return "WSAEMFILE";
    case 10035: return "WSAEWOULDBLOCK";
    case 10036: return "WSAEINPROGRESS";
    case 10037: return "WSAEALREADY";
    case 10038: return "WSAENOTSOCK";
    case 10039: return "WSAEDESTADDRREQ";
    case 10040: return "WSAEMSGSIZE";
    case 10041: return "WSAEPROTOTYPE";
    case 10042: return "WSAENOPROTOOPT";
    case 10043: return "WSAEPROTONOSUPPORT";
    case 10044: return "WSAESOCKTNOSUPPORT";
    case 10045: return "WSAEOPNOTSUPP";
    case 10046: return "WSAEPFNOSUPPORT";
    case 10047: return "WSAEAFNOSUPPORT";
    case 10048: return "WSAEADDRINUSE";
    case 10049: return "WSAEADDRNOTAVAIL";
    case 10050: return "WSAENETDOWN";
    case 10051: return "WSAENETUNREACH";
    case 10052: return "WSAENETRESET";
    case 10053: return "WSWSAECONNABORTEDAEINTR";   /* sic */
    case 10054: return "WSAECONNRESET";
    case 10055: return "WSAENOBUFS";
    case 10056: return "WSAEISCONN";
    case 10057: return "WSAENOTCONN";
    case 10058: return "WSAESHUTDOWN";
    case 10059: return "WSAETOOMANYREFS";
    case 10060: return "WSAETIMEDOUT";
    case 10061: return "WSAECONNREFUSED";
    case 10062: return "WSAELOOP";
    case 10063: return "WSAENAMETOOLONG";
    case 10064: return "WSAEHOSTDOWN";
    case 10091: return "WSASYSNOTREADY";
    case 10092: return "WSAVERNOTSUPPORTED";
    case 10093: return "WSANOTINITIALISED";
    case 10101: return "WSAEDISCON";
    case 11001: return "WSAHOST_NOT_FOUND";
    case 11002: return "WSATRY_AGAIN";
    case 11003: return "WSANO_RECOVERY";
    case 11004: return "WSANO_DATA";
    default: return "NO ERROR";
    }
}

/* 06B520: NET_AdrToString */
char *NET_AdrToString(netadr_t a)
{
    memset(net_adrstring, 0, sizeof(net_adrstring));
    if (a.type == NA_LOOPBACK)
        Q_snprintf(net_adrstring, sizeof(net_adrstring), "loopback");
    else if (a.type == NA_IP)
        Q_snprintf(net_adrstring, sizeof(net_adrstring), "%i.%i.%i.%i:%i", a.ip[0], a.ip[1], a.ip[2], a.ip[3], ws_htons(a.port));
    return net_adrstring;
}

/* 06B610: NET_BaseAdrToString (the address without the port) */
char *NET_BaseAdrToString(netadr_t a)
{
    memset(net_baseadrstring, 0, sizeof(net_baseadrstring));
    if (a.type == NA_LOOPBACK)
        Q_snprintf(net_baseadrstring, sizeof(net_baseadrstring), "loopback");
    else if (a.type == NA_IP)
        Q_snprintf(net_baseadrstring, sizeof(net_baseadrstring), "%i.%i.%i.%i", a.ip[0], a.ip[1], a.ip[2], a.ip[3]);
    return net_baseadrstring;
}

/* 06B6F0: NET_StringToSockaddr (ecx = s, ebx = sadr) - "a.b.c.d[:port]" only: the Xbox has no name lookup */
int NET_StringToSockaddr(const char *s, w18_sockaddr_in *sadr)
{
    char copy[128], *dst = copy, *colon;
    int count = 127;
    memset(sadr, 0, sizeof(*sadr));
    sadr->sin_port = 0;
    sadr->sin_family = AF_INET;
    while (*s && count--)
        *dst++ = *s++;
    if (count > 0)
        *dst = 0;
    copy[127] = 0;
    for (colon = copy; *colon; colon++) {
        if (*colon == ':') {
            *colon = 0;
            sadr->sin_port = ws_htons((unsigned short)atoi(colon + 1));
        }
    }
    if (copy[0] >= '0' && copy[0] <= '9' && strstr(copy, ".")) {
        sadr->sin_addr = ws_inet_addr(copy);
        return 1;
    }
    return 0;
}

/* 06B7F0: NET_StringToAdr (ecx = s) */
int NET_StringToAdr(const char *s, netadr_t *a)
{
    w18_sockaddr_in sadr;
    if (!strcmp(s, "localhost")) {
        memset(a, 0, sizeof(*a));
        a->type = NA_LOOPBACK;
        return 1;
    }
    if (!NET_StringToSockaddr(s, &sadr))
        return 0;
    if (sadr.sin_family == AF_INET) {   /* SockadrToNetadr */
        a->type = NA_IP;
        *(unsigned int *)a->ip = sadr.sin_addr;
        a->port = sadr.sin_port;
    }
    return 1;
}

/* 06BC80: NET_AddToLagged (ecx = list, eax = packet, edi = from) - queues a copy of a packet for fake lag; fake
 * bandwidth (fakebw) delays each packet by its size after the previous one */
void NET_AddToLagged(int sock, w29_packetlag_t *pList, w29_packetlag_t *pPacket, netadr_t *net_from_,
                     sizebuf_t messagedata, float timestamp)
{
    double t;
    xreal x;
    byte *pStart;
    t = timestamp > gLastLagTime[sock] ? (double)timestamp : gLastLagTime[sock];
    if (pPacket->pPrev || pPacket->pNext) {
        Con_Printf("Packet already linked\n");
        return;
    }
    pPacket->pPrev = pList->pPrev;
    pList->pPrev->pNext = pPacket;
    pList->pPrev = pPacket;
    pPacket->pNext = pList;
    pStart = malloc(messagedata.cursize);
    pPacket->pPacketData = pStart;
    Q_memcpy(pStart, messagedata.data, messagedata.cursize);
    pPacket->nSize = messagedata.cursize;
    x = (xreal)messagedata.cursize / gFakeBW * 0.008 + t;
    pPacket->receivedTime = (float)x;
    gLastLagTime[sock] = (double)x;
    pPacket->net_from_ = *net_from_;
}

/* 06BD50: NET_AdjustLag - moves the fake lag and the fake bandwidth towards their cvars (cheats only) */
void NET_AdjustLag(void)
{
    xreal dt, diff;
    float converge, fdiff;
    dt = realtime - net_adjustlag_lasttime;
    if (dt < 0.0)
        dt = 0.0;
    else if (dt > 0.1)
        dt = 0.1;
    net_adjustlag_lasttime = realtime;
    if (gFakeLag != fakelag.value) {
        if (!allow_cheats && fakelag.value != 0.0f) {
            Con_Printf("Server must enable cheats to activate fakelag\n");
            Cvar_SetValue("fakelag", 0.0f);
            gFakeLag = 0.0;
            return;
        }
        diff = fakelag.value - gFakeLag;
        converge = (float)(dt * 200.0);
        if (converge > xfabs(diff))
            converge = (float)xfabs(diff);
        if (diff < 0.0)
            converge = -converge;
        gFakeLag += converge;
    }
    if (gFakeBW != fakebw.value) {
        if (!allow_cheats && fakebw.value != 0.0f) {
            Con_Printf("Server must enable cheats to activate fakebw\n");
            Cvar_SetValue("fakebw", 0.0f);
            gFakeBW = 0.0;
            return;
        }
        fdiff = (float)(fakebw.value - gFakeBW);
        converge = (float)(dt * 200.0);
        if (converge > xfabs(fdiff))
            converge = (float)xfabs(fdiff);
        else if (converge < (xreal)xfabs(fdiff) * 0.01)
            converge = (float)((xreal)xfabs(fdiff) * 0.01);
        if (fdiff < 0.0)
            converge = -converge;
        gFakeBW += converge;
    }
}

/* 06BF20: NET_LagPacket (ecx = sock, eax = data) - fake loss on new packets, then holds packets back until the fake
 * lag has passed; returns whether in_message / in_from hold a packet */
int NET_LagPacket(int newdata, int sock, netadr_t *from, sizebuf_t *data)
{
    float curtime;
    xreal t;
    w29_packetlag_t *pPacket, *pNew, *head;
    if (gFakeLag <= 0.0 && gFakeBW >= 100000.0) {
        NET_LOCK();
        NET_ClearLagData(&LAGDATA[0]);
        NET_ClearLagData(&LAGDATA[1]);
        NET_UNLOCK();
        return newdata;
    }
    curtime = (float)realtime;
    if (newdata) {
        if (fakeloss.value != 0.0f) {
            if (!allow_cheats) {
                Cvar_SetValue("fakeloss", 0.0f);
            } else {
                int n = ++gLossCount[sock];
                if (fakeloss.value > 0.0f) {
                    if (RandomLong(0, 100) <= Q_ftol(fakeloss.value))
                        return 0;
                } else {
                    int ninterval = Q_ftol(xfabs(fakeloss.value));
                    if (ninterval < 2)
                        ninterval = 2;
                    if (n % ninterval == 0)
                        return 0;
                }
            }
        }
        pNew = malloc(sizeof(w29_packetlag_t));
        memset(pNew, 0, sizeof(*pNew));
        NET_AddToLagged(sock, &LAGDATA[sock], pNew, from, *data, curtime);
    }
    head = &LAGDATA[sock];
    pPacket = head->pNext;
    if (pPacket == head)
        return 0;
    t = (xreal)curtime - gFakeLag * 0.001;
    while (!(pPacket->receivedTime <= t)) {
        pPacket = pPacket->pNext;
        if (pPacket == head)
            return 0;
    }
    pPacket->pPrev->pNext = pPacket->pNext;
    pPacket->pNext->pPrev = pPacket->pPrev;
    pPacket->pNext = 0;
    pPacket->pPrev = 0;
    Q_memcpy(in_message.data, pPacket->pPacketData, pPacket->nSize);
    in_message.cursize = pPacket->nSize;
    in_from = pPacket->net_from_;
    if (pPacket->pPacketData)
        free(pPacket->pPacketData);
    free(pPacket);
    return 1;
}

/* 06C1A0: NET_GetLong - collects the parts of a split packet; returns 1 with the whole packet in pData */
int NET_GetLong(byte *pData, int size, int *outSize)
{
    int sequenceNumber = *(int *)(pData + 4);
    int packetNumber = pData[8] >> 4;
    int packetCount = pData[8] & 0xF;
    int packetPayloadSize, i;
    if (gNetSplit.currentSequence == -1 || sequenceNumber != gNetSplit.currentSequence) {
        gNetSplit.currentSequence = sequenceNumber;
        gNetSplit.splitCount = packetCount;
        if (net_showpackets.value == 4.0f)
            Con_Printf("<-- Split packet restart %i count %i seq\n", packetCount, sequenceNumber);
    }
    packetPayloadSize = size - 9;
    if (gNetSplitFlags[packetNumber] == sequenceNumber) {
        Con_Printf("NET_GetLong:  Ignoring duplicated split packet %i of %i ( %i bytes )\n", packetNumber + 1, packetCount,
                   packetPayloadSize);
    } else {
        if (packetNumber == packetCount - 1)
            gNetSplit.totalSize = packetPayloadSize + SPLIT_SIZE * (packetCount - 1);
        gNetSplit.splitCount--;
        gNetSplitFlags[packetNumber] = sequenceNumber;
        if (net_showpackets.value == 4.0f)
            Con_Printf("<-- Split packet %i of %i, %i bytes %i seq\n", packetNumber + 1, packetCount, packetPayloadSize,
                       sequenceNumber);
        memcpy(&gNetSplit.buffer[SPLIT_SIZE * packetNumber], pData + 9, (unsigned)packetPayloadSize);
    }
    if (gNetSplit.splitCount > 0)
        return 0;
    for (i = 0; i < packetCount; i++) {
        if (gNetSplitFlags[i] != gNetSplit.currentSequence) {
            Con_Printf("Split packet without all %i parts, part %i had wrong sequence %i/%i\n", packetCount, i + 1,
                       gNetSplitFlags[i], gNetSplit.currentSequence);
            return 0;
        }
    }
    gNetSplit.currentSequence = -1;
    if (gNetSplit.totalSize <= MAX_UDP_PACKET) {
        memcpy(pData, gNetSplit.buffer, gNetSplit.totalSize);
        *outSize = gNetSplit.totalSize;
        return 1;
    }
    Con_Printf("Split packet too large! %d bytes\n", gNetSplit.totalSize);
    return 0;
}

/* 06C340: NET_QueuePacket - reads the socket (or a held-back lagged packet) into in_message / in_from */
int NET_QueuePacket(int sock)
{
    int protocol, net_socket = 0, ret, err, fromlen;
    w18_sockaddr_in from;
    byte buf[MAX_UDP_PACKET];
    for (protocol = 0; protocol < 2; protocol++) {
        if (protocol == 0)
            net_socket = ip_sockets[sock];
        if (!net_socket)
            continue;
        fromlen = sizeof(from);
        ret = ws_recvfrom(net_socket, (char *)buf, sizeof(buf), 0, &from, &fromlen);
        if (ret == -1) {
            err = WSAGetLastError();
            if (err == WSAEWOULDBLOCK || err == WSAECONNRESET || err == WSAECONNREFUSED || err == WSAEMSGSIZE)
                continue;
            if (cls_state)
                Sys_Error("NET_QueuePacket: %s", NET_ErrorString(err));
            else
                Con_Printf("NET_QueuePacket: %s\n", NET_ErrorString(err));
            continue;
        }
        if (from.sin_family == AF_INET) {   /* SockadrToNetadr */
            in_from.type = NA_IP;
            *(unsigned int *)in_from.ip = from.sin_addr;
            in_from.port = from.sin_port;
        }
        if (ret == MAX_UDP_PACKET) {
            Con_Printf("NET_QueuePacket:  Oversize packet from %s\n", NET_AdrToString(in_from));
            continue;
        }
        memcpy(in_message.data, buf, ret);
        in_message.cursize = ret;
        if (*(int *)in_message.data == NET_HEADER_FLAG_SPLITPACKET)
            return NET_GetLong(in_message.data, ret, &in_message.cursize);
        return NET_LagPacket(1, sock, &in_from, &in_message);
    }
    return NET_LagPacket(0, sock, 0, 0);
}

/* 06C530: NET_Sleep - waits (20 ms, or for ever with net_sleepforever) until a socket has data */
int NET_Sleep(void)
{
    struct { unsigned int fd_count; int fd_array[64]; } fdset;
    struct { long tv_sec, tv_usec; } tv;
    int i, j, sock, number = 0;
    fdset.fd_count = 0;
    for (i = 0; i < 3; i++) {
        sock = ip_sockets[i];
        if (!sock)
            continue;
        for (j = 0; j < (int)fdset.fd_count; j++)   /* FD_SET */
            if (fdset.fd_array[j] == sock)
                break;
        if (j == (int)fdset.fd_count && fdset.fd_count < 64)
            fdset.fd_array[fdset.fd_count++] = sock;
        if (sock > number)
            number = sock;
    }
    tv.tv_sec = 0;
    tv.tv_usec = 20000;
    return ws_select(number + 1, &fdset, 0, 0, net_sleepforever ? 0 : &tv);
}

/* 06C740: NET_AllocMsg (ebx = size) - a queue entry: a preallocated one for small packets, else a new one */
w23_net_messages_t *NET_AllocMsg(int size)
{
    w23_net_messages_t *pmsg;
    if (size <= 0x600 && normalqueue) {
        pmsg = normalqueue;
        normalqueue = pmsg->next;
        pmsg->buffersize = size;
        return pmsg;
    }
    pmsg = malloc(sizeof(w23_net_messages_t));
    memset(pmsg, 0, sizeof(*pmsg));
    pmsg->buffer = malloc(size);
    memset(pmsg->buffer, 0, size);
    pmsg->buffersize = size;
    pmsg->preallocated = 0;
    return pmsg;
}

/* 06C5D0: NET_ThreadMain (untested: never returns) - the network thread: queues every socket's packets */
DWORD WINAPI NET_ThreadMain(void *arg)
{
    int ret, sock, fallasleep;
    w23_net_messages_t *pmsg, *p;
    (void)arg;
    for (;;) {
        ret = NET_Sleep();
        while (ret) {
            fallasleep = 1;
            for (sock = 0; sock < 3; sock++) {
                NET_LOCK();
                if (NET_QueuePacket(sock)) {
                    fallasleep = 0;
                    pmsg = NET_AllocMsg(in_message.cursize);
                    Q_memcpy(pmsg->buffer, in_message.data, in_message.cursize);
                    pmsg->from = in_from;
                    p = net_messages[sock];
                    if (!p) {
                        pmsg->next = 0;
                        net_messages[sock] = pmsg;
                    } else {
                        while (p->next)
                            p = p->next;
                        p->next = pmsg;
                        pmsg->next = 0;
                    }
                }
                NET_UNLOCK();
            }
            if (fallasleep)
                break;
        }
        Sleep(1);
    }
}

/* 06CA20: NET_FlushQueues - stops the thread's queueing and frees every queued packet */
void NET_FlushQueues(void)
{
    int i;
    w23_net_messages_t *p, *n;
    if (NET_LOCKED())
        g_netThreaded[1] = 0;
    for (i = 0; i < 3; i++) {
        p = net_messages[i];
        while (p) {
            n = p->next;
            free(p->buffer);
            free(p);
            p = n;
        }
        net_messages[i] = 0;
    }
    p = normalqueue;
    while (p) {
        n = p->next;
        free(p->buffer);
        free(p);
        p = n;
    }
    normalqueue = 0;
}

/* 06CAB0: NET_SendLong (ecx = sock, edx = buf) - the server splits packets above 1304 bytes */
int NET_SendLong(int sock, int s, const void *buf, int len, int flags, const void *to, int tolen)
{
    byte packet[MAX_ROUTABLE_PACKET + 9 + 3];
    int totalSent, ret, size, packetCount, packetNumber;
    netadr_t adr;
    const w18_sockaddr_in *sto = to;
    if (sock == NS_SERVER && len > MAX_ROUTABLE_PACKET) {
        totalSent = 0;
        packetNumber = 0;
        if (++gSequenceNumber < 0)
            gSequenceNumber = 1;
        *(int *)(packet + 4) = gSequenceNumber;
        packetCount = (unsigned)(len + SPLIT_SIZE - 1) / SPLIT_SIZE;
        *(int *)packet = NET_HEADER_FLAG_SPLITPACKET;
        while (len > 0) {
            size = (unsigned)len > SPLIT_SIZE ? SPLIT_SIZE : len;
            packet[8] = (byte)((packetNumber << 4) + packetCount);
            memcpy(packet + 9, (const byte *)buf + packetNumber * SPLIT_SIZE, size);
            if (net_showpackets.value == 4.0f) {
                if (sto->sin_family == AF_INET) {   /* SockadrToNetadr */
                    adr.type = NA_IP;
                    *(unsigned int *)adr.ip = sto->sin_addr;
                    adr.port = sto->sin_port;
                }
                NET_AdrToString(adr);   /* its developer message is compiled out */
            }
            ret = ws_sendto(s, (const char *)packet, size + 9, flags, to, tolen);
            if (ret < 0)
                return ret;
            if (ret >= size)
                totalSent += size;
            len -= size;
            packetNumber++;
        }
        return totalSent;
    }
    return ws_sendto(s, buf, len, flags, to, tolen);
}

/* 06CDE0: NET_IPSocket - a non-blocking broadcast UDP socket bound to net_interface:port (port -1: any) */
int NET_IPSocket(const char *net_interface, int port, int multicast)
{
    int newsocket, err;
    w18_sockaddr_in address;
    DWORD _true = 1;
    int i = 1;
    newsocket = ws_socket(AF_INET, 2 /* SOCK_DGRAM */, 17 /* IPPROTO_UDP */);
    if (newsocket == -1) {
        err = WSAGetLastError();
        if (err != WSAEAFNOSUPPORT)
            Con_Printf("WARNING: UDP_OpenSocket: port: %d socket: %s", port, NET_ErrorString(err));
        return 0;
    }
    if (ws_ioctlsocket(newsocket, (long)FIONBIO, &_true) == -1) {
        Con_Printf("WARNING: UDP_OpenSocket: port: %d  ioctl FIONBIO: %s\n", port, NET_ErrorString(WSAGetLastError()));
        return 0;
    }
    if (ws_setsockopt(newsocket, SOL_SOCKET, SO_BROADCAST, (const char *)&i, sizeof(i)) == -1) {
        Con_Printf("WARNING: UDP_OpenSocket: port: %d  setsockopt SO_BROADCAST: %s\n", port, NET_ErrorString(WSAGetLastError()));
        return 0;
    }
    if (COM_CheckParm("-reuse") || multicast) {
        if (ws_setsockopt(newsocket, SOL_SOCKET, SO_REUSEADDR, (const char *)&i, sizeof(i)) == -1) {
            Con_Printf("WARNING: UDP_OpenSocket: port: %d  setsockopt SO_REUSEADDR: %s\n", port, NET_ErrorString(WSAGetLastError()));
            return 0;
        }
    }
    memset(&address, 0, sizeof(address));   /* (the original leaves sin_zero as it is) */
    if (net_interface && *net_interface && Q_strncasecmp("localhost", net_interface, 99999))
        NET_StringToSockaddr(net_interface, &address);
    else
        address.sin_addr = 0;   /* INADDR_ANY */
    if (port == -1)
        address.sin_port = 0;
    else
        address.sin_port = ws_htons((unsigned short)port);
    address.sin_family = AF_INET;
    if (ws_bind(newsocket, &address, sizeof(address)) == -1) {
        Con_Printf("WARNING: UDP_OpenSocket: port: %d  bind: %s\n", port, NET_ErrorString(WSAGetLastError()));
        ws_closesocket(newsocket);
        return 0;
    }
    return newsocket;
}

/* 06CFD0: NET_OpenIP - opens the server socket (ip_hostport / hostport / port) and on a client the client socket */
void NET_OpenIP(void)
{
    int dedicated = cls_state == 0;
    int sport = 0, cport = 0, port;
    NET_LOCK();
    if (!ip_sockets[NS_SERVER]) {
        port = Q_ftol(ip_hostport.value);
        if (!port) {
            port = Q_ftol(hostport.value);
            if (!port)
                port = Q_ftol(defport.value);
        }
        sport = port;
        ip_sockets[NS_SERVER] = NET_IPSocket(ipname.string, port, 0);
        if (!ip_sockets[NS_SERVER] && dedicated)
            Sys_Error("Couldn't allocate dedicated server IP port");
    }
    NET_UNLOCK();
    if (!cls_state)
        return;
    NET_LOCK();
    if (!ip_sockets[NS_CLIENT]) {
        port = Q_ftol(ip_clientport.value);
        if (!port) {
            port = Q_ftol(clientport.value);
            if (!port)
                port = -1;
        }
        cport = port;
        ip_sockets[NS_CLIENT] = NET_IPSocket(ipname.string, port, 0);
        if (!ip_sockets[NS_CLIENT])
            ip_sockets[NS_CLIENT] = NET_IPSocket(ipname.string, -1, 0);
    }
    NET_UNLOCK();
    if (net_first_openip) {
        net_first_openip = 0;
        Con_Printf("NET Ports:  server %i, client %i\n", sport, cport);
    }
}

/* 06D150: NET_GetLocalAddress - net_local_adr from XNet's title address and the server socket's port */
void NET_GetLocalAddress(void)
{
    char buff[512];
    w18_sockaddr_in address;
    int namelen;
    XNADDR xnaddr;
    DWORD ret;
    char *s;
    cvar_t *cv;
    memset(&net_local_adr, 0, sizeof(net_local_adr));
    if (noip) {
        Con_Printf("TCP/IP Disabled.\n");
        return;
    }
    if (strcmp(ipname.string, "localhost")) {
        const char *src = ipname.string;
        char *dst = buff;
        int count = 511;
        while (*src && count--)
            *dst++ = *src++;
        if (count > 0)
            *dst = 0;
    } else {
        buff[0] = 0;   /* the original passes the buffer uninitialised (gethostname is gone on the Xbox) */
    }
    buff[511] = 0;
    NET_StringToAdr(buff, &net_local_adr);
    do {
        ret = XNetGetTitleXnAddr(&xnaddr);
        Sleep(10);
    } while (!ret);
    address.sin_addr = xnaddr.ina;
    *(unsigned int *)net_local_adr.ip = xnaddr.ina;
    namelen = sizeof(address);
    if (ws_getsockname(ip_sockets[NS_SERVER], &address, &namelen)) {
        noip = 1;
        Con_Printf("Could not get TCP/IP address, TCP/IP disabled\nReason:  %s\n", NET_ErrorString(WSAGetLastError()));
        return;
    }
    net_local_adr.port = address.sin_port;
    net_local_adr.type = NA_IP;
    Con_Printf("Server IP address %s\n", NET_AdrToString(net_local_adr));
    s = va("%s", NET_AdrToString(net_local_adr));
    cv = Cvar_FindVar("net_address");
    if (cv)
        Cvar_DirectSet(cv, s);
}

/* 06D380: NET_Config (edi = multiplayer) - opens the sockets for a multiplayer game, closes them otherwise */
void NET_Config(int multiplayer)
{
    int i;
    if (net_old_config == multiplayer)
        return;
    net_old_config = multiplayer;
    if (!multiplayer) {
        NET_LOCK();
        for (i = 0; i < 3; i++) {
            if (ip_sockets[i]) {
                ws_closesocket(ip_sockets[i]);
                ip_sockets[i] = 0;
            }
        }
        NET_UNLOCK();
    } else {
        if (!noip)
            NET_OpenIP();
        if (net_first_config) {
            net_first_config = 0;
            NET_GetLocalAddress();
        }
    }
    net_configured = multiplayer ? 1 : 0;
}

/* 06D710: NET_Shutdown */
void NET_Shutdown(void)
{
    NET_LOCK();
    NET_ClearLagData(&LAGDATA[0]);
    NET_ClearLagData(&LAGDATA[1]);
    NET_UNLOCK();
    NET_Config(0);
    NET_FlushQueues();
}
