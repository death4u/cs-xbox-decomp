/* net_ws_w23.c - net_ws.c (agent w23): the loopback queues and the packet entry points.  The sockets themselves
 * (Xbox WinSock / XNet) are behind native names in src/platform/xapi/xapi.h. */
#include "net_w23.h"

#define NET_LOCK()   do { if (g_netThreaded[0] && g_netThreaded[1]) pRtlEnterCriticalSection(g_netCritSec); } while (0)
#define NET_UNLOCK() do { if (g_netThreaded[0] && g_netThreaded[1]) pRtlLeaveCriticalSection(g_netCritSec); } while (0)

/* 06BAF0: NET_GetLoopPacket (ecx = sock, ebx = from, edi = msg) - the next packet the other side looped back */
int NET_GetLoopPacket(int sock, netadr_t *from, sizebuf_t *msg)
{
    w23_loopback_t *loop = &loopbacks[sock];
    int i, *z;
    if (loop->send - loop->get > MAX_LOOPBACK)
        loop->get = loop->send - MAX_LOOPBACK;
    if (loop->get >= loop->send)
        return 0;
    i = loop->get & (MAX_LOOPBACK - 1);
    loop->get++;
    Q_memcpy(msg->data, loop->msgs[i].data, loop->msgs[i].datalen);
    msg->cursize = loop->msgs[i].datalen;
    z = (int *)from;
    z[0] = z[1] = z[2] = z[3] = z[4] = 0;
    from->type = NA_LOOPBACK;
    return 1;
}

/* 06BBA0: NET_SendLoopPacket (eax = sock, edi = length) - queues a packet for the other side */
void NET_SendLoopPacket(int sock, int length, void *data, netadr_t to)
{
    w23_loopback_t *loop;
    int i;
    (void)to;
    NET_LOCK();
    loop = &loopbacks[sock ^ 1];
    i = loop->send & (MAX_LOOPBACK - 1);
    loop->send++;
    Q_memcpy(loop->msgs[i].data, data, length);
    loop->msgs[i].datalen = length;
    NET_UNLOCK();
}

/* 06C7C0: NET_GetPacket - the next packet for this socket into net_message / net_from: loopback, then the
 * (lag-simulated) socket, then the split-packet queue */
int NET_GetPacket(int sock)
{
    int ret;
    w23_net_messages_t *p;
    NET_AdjustLag();
    NET_LOCK();
    if (NET_GetLoopPacket(sock, &in_from, &in_message)) {
        ret = NET_LagPacket(1, sock, &in_from, &in_message);
    } else {
        ret = 0;
        if (!g_netThreaded[0])
            ret = NET_QueuePacket(sock);
        if (!ret)
            ret = NET_LagPacket(0, sock, 0, 0);
    }
    if (ret) {
        Q_memcpy(net_message.data, in_message.data, in_message.cursize);
        net_message.cursize = in_message.cursize;
        net_from = in_from;
    } else {
        p = net_messages[sock];
        if (p) {
            net_messages[sock] = p->next;
            net_message.cursize = p->buffersize;
            Q_memcpy(net_message.data, p->buffer, p->buffersize);
            net_from = p->from;
            msg_readcount = 0;
            if (p->preallocated) {
                p->next = normalqueue;
                normalqueue = p;
            } else {
                free(p->buffer);
                free(p);
            }
            ret = 1;
        }
    }
    NET_UNLOCK();
    return ret;
}

/* 06CC70: NET_SendPacket (ebx = sock, ecx = data) */
void NET_SendPacket(int sock, int length, void *data, netadr_t to)
{
    int net_socket, ret, err;
    w18_sockaddr_in addr;
    if (to.type == NA_LOOPBACK) {
        NET_SendLoopPacket(sock, length, data, to);
        return;
    }
    if (to.type == NA_BROADCAST || to.type == NA_IP) {
        net_socket = ip_sockets[sock];
        if (!net_socket)
            return;
    } else {
        Sys_Error("NET_SendPacket: bad address type");
        net_socket = *(int *)to.ip;
    }
    NetadrToSockadr(&to, &addr);
    ret = NET_SendLong(sock, net_socket, data, length, 0, &addr, sizeof(addr));
    if (ret != -1)
        return;
    err = WSAGetLastError();
    /* wouldblock is silent; so are connection refused / reset, and a broadcast without a network */
    if (err == WSAEWOULDBLOCK || err == WSAECONNREFUSED || err == WSAECONNRESET)
        return;
    if (err == WSAEADDRNOTAVAIL && to.type == NA_BROADCAST)
        return;
    if (!cls_state) {   /* dedicated */
        Con_Printf("NET_SendPacket ERROR: %s\n", NET_ErrorString(err));
        return;
    }
    if (err == WSAEADDRNOTAVAIL || err == WSAENOBUFS)
        NET_AdrToString(to);   /* the developer message that printed it is compiled out */
}
