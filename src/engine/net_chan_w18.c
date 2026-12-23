/* net_chan_w18.c - net_chan.c and net_api.c functions of the client frame (agent w18) */
#include "cl_w18.h"

/* 067DA0: NetAPI_TimeoutRequest - tells a request's callback it timed out (error 1, no response) */
void NetAPI_TimeoutRequest(w18_net_request_t *p)
{
    w18_net_response_t r;
    if (!p->response)
        return;
    r.context = p->context;
    r.ping = (xreal)realtime - p->timesent;
    r.type = p->request;
    r.remote_address = p->remote_address;
    r.error = 1;
    r.response = 0;
    p->response(&r);
}

/* 067E60: NetAPI_CheckTimeouts - removes (and reports) the requests whose time ran out; the kept ones are
 * relinked in reverse order */
void NetAPI_CheckTimeouts(void)
{
    w18_net_request_t *p, *next, *kept = 0;
    for (p = g_netapi_requests; p; p = next) {
        next = p->next;
        if ((xreal)p->timeout + p->timesent < realtime) {
            NetAPI_TimeoutRequest(p);
            free(p);
        } else {
            p->next = kept;
            kept = p;
        }
    }
    g_netapi_requests = kept;
}

/* 06B190: Netchan_IncomingReady (ecx = chan) */
int Netchan_IncomingReady(void *chan)
{
    int i;
    for (i = 0; i < 2; i++)
        if (NETCHAN_INCOMINGREADY(chan)[i])
            return 1;
    return 0;
}

/* 06B1B0: Netchan_UpdateProgress (edi = chan) - scr_downloading = the best completion percentage of the
 * fragment streams (-1: none), gDownloadFile = the name of the file being received */
void Netchan_UpdateProgress(void *chan)
{
    w18_fragbuf_t *p;
    int c = 0, total, i, len, n;
    xreal bestpercent = 0.0f, percent;
    float pf;
    char sz[1024], *in, *out, *d;
    scr_downloading.value = -1.0f;
    gDownloadFile[0] = 0;
    if (net_drawslider.value != 1.0 && !NETCHAN_INCOMINGBUFS(chan)[FRAG_FILE_STREAM])
        return;
    for (i = 1; i >= 0; i--) {
        p = NETCHAN_INCOMINGBUFS(chan)[i];
        if (p) {
            total = p->bufferid & 0xFFFF;
            for (; p; p = p->next)
                c++;
            if (total) {
                percent = (xreal)c * 100.0 / total;
                pf = percent;
                if (percent > bestpercent)
                    bestpercent = pf;
            }
            if (i == FRAG_FILE_STREAM) {
                in = (char *)NETCHAN_INCOMINGBUFS(chan)[i]->frag_message_data;
                out = sz;
                len = 0;
                if (*in) {
                    do {
                        *out++ = *in++;
                        len++;
                    } while (len <= 128 && *in);
                }
                *out = 0;
                if (sz[0] && sz[0] != '!') {
                    /* Q_strncpy(gDownloadFile, sz, 255) */
                    d = gDownloadFile;
                    in = sz;
                    n = 255;
                    while (n-- != 0) {
                        *d++ = *in++;
                        if (!*in)
                            break;
                    }
                    if (n > 0)
                        *d = 0;
                    gDownloadFile[255] = 0;
                }
            }
        } else if (NETCHAN_FRAGBUFS(chan)[i] && NETCHAN_FRAGBUFCOUNT(chan)[i]) {
            percent = (xreal)NETCHAN_FRAGBUFS(chan)[i]->bufferid * 100.0 / NETCHAN_FRAGBUFCOUNT(chan)[i];
            pf = percent;
            if (percent > bestpercent)
                bestpercent = pf;
        }
    }
    scr_downloading.value = bestpercent;
}

/* 06B370: NetadrToSockadr (ecx = a, eax = s): broadcast and IP addresses as an AF_INET sockaddr */
void NetadrToSockadr(const netadr_t *a, w18_sockaddr_in *s)
{
    int *z = (int *)s;
    z[0] = z[1] = z[2] = z[3] = 0;
    if (a->type == NA_BROADCAST) {
        s->sin_family = 2;
        s->sin_port = a->port;
        s->sin_addr = 0xFFFFFFFF;
    } else if (a->type == NA_IP) {
        s->sin_family = 2;
        s->sin_addr = *(const unsigned int *)a->ip;
        s->sin_port = a->port;
    }
}

/* 06B3C0: NET_CompareAdr */
int NET_CompareAdr(netadr_t a, netadr_t b)
{
    if (a.type != b.type)
        return 0;
    if (a.type == NA_LOOPBACK)
        return 1;
    if (a.type == NA_IP && a.ip[0] == b.ip[0] && a.ip[1] == b.ip[1] && a.ip[2] == b.ip[2] && a.ip[3] == b.ip[3]
        && a.port == b.port)
        return 1;
    return 0;
}

/* 06B430: NET_CompareClassBAdr - the same /16 network */
int NET_CompareClassBAdr(netadr_t a, netadr_t b)
{
    if (a.type != b.type)
        return 0;
    if (a.type == NA_LOOPBACK)
        return 1;
    if (a.type == NA_IP && a.ip[0] == b.ip[0] && a.ip[1] == b.ip[1])
        return 1;
    return 0;
}

/* 06B470: NET_IsReservedAdr - loopback and the private networks (10/8, 127/8, 172.16/12; 192.168+ as the
 * original tests it: second byte >= 168) */
int NET_IsReservedAdr(netadr_t a)
{
    if (a.type == NA_LOOPBACK)
        return 1;
    if (a.type == NA_IP) {
        if (a.ip[0] == 10 || a.ip[0] == 127)
            return 1;
        if (a.ip[0] == 172)
            return a.ip[1] >= 16 && a.ip[1] <= 31;
        if (a.ip[0] == 192 && a.ip[1] >= 168)
            return 1;
    }
    return 0;
}

/* 06B4C0: NET_CompareBaseAdr - the same address, any port */
int NET_CompareBaseAdr(netadr_t a, netadr_t b)
{
    if (a.type != b.type)
        return 0;
    if (a.type == NA_LOOPBACK)
        return 1;
    if (a.type == NA_IP && a.ip[0] == b.ip[0] && a.ip[1] == b.ip[1] && a.ip[2] == b.ip[2] && a.ip[3] == b.ip[3])
        return 1;
    return 0;
}

/* 06A880: Netchan_FragSend (eax = chan) - a stream with no fragments in flight takes the next waiting set */
void Netchan_FragSend(void *chan)
{
    int i;
    w18_fragbufwaiting_t *wait;
    if (!chan)
        return;
    for (i = 0; i < 2; i++) {
        if (NETCHAN_FRAGBUFS(chan)[i])
            continue;
        wait = NETCHAN_WAITLIST(chan)[i];
        if (!wait)
            continue;
        NETCHAN_WAITLIST(chan)[i] = wait->next;
        wait->next = 0;
        NETCHAN_FRAGBUFS(chan)[i] = wait->fragbufs;
        NETCHAN_FRAGBUFCOUNT(chan)[i] = wait->fragbufcount;
        free(wait);
    }
}

/* 06A8D0: Netchan_AddBufferToList (ecx = pplist, edx = pbuf) - inserts by fragment number.  As in GoldSrc, an
 * insertion in the middle drops the buffer that follows (pbuf->next = pprev->next->next). */
void Netchan_AddBufferToList(w18_fragbuf_t **pplist, w18_fragbuf_t *pbuf)
{
    w18_fragbuf_t *pprev;
    unsigned id;
    pbuf->next = 0;
    if (!pplist)
        return;
    if (!*pplist) {
        pbuf->next = *pplist;
        *pplist = pbuf;
        return;
    }
    pprev = *pplist;
    id = FRAG_GETID(pbuf->bufferid);
    while (pprev->next) {
        if (FRAG_GETID(pprev->next->bufferid) > id) {
            pbuf->next = pprev->next->next;
            pprev->next = pbuf;
            return;
        }
        pprev = pprev->next;
    }
    pprev->next = pbuf;
}

/* 06A160: Netchan_FindBufferById (ebx = pplist, esi = id) - the buffer with this id, or (allocate) a new empty one
 * added to the list */
w18_fragbuf_t *Netchan_FindBufferById(w18_fragbuf_t **pplist, int id, int allocate)
{
    w18_fragbuf_t *p;
    int i;
    for (p = *pplist; p; p = p->next)
        if (p->bufferid == id)
            return p;
    if (!allocate)
        return 0;
    p = malloc(sizeof(w18_fragbuf_t));
    for (i = 0; i < (int)(sizeof(w18_fragbuf_t) / 4); i++)
        ((int *)p)[i] = 0;
    p->frag_message_cursize = 0;
    p->bufferid = id;
    p->frag_message_data = p->frag_message_buf;
    p->frag_message_maxsize = sizeof(p->frag_message_buf);
    p->frag_message_buffername = "Frag Buffer";
    p->frag_message_flags = 1;
    Netchan_AddBufferToList(pplist, p);
    return p;
}

/* 06AD10: Netchan_FlushIncoming (ebx = chan, edi = stream) */
void Netchan_FlushIncoming(void *chan, int stream)
{
    w18_fragbuf_t *p, *n;
    net_message.flags &= ~2;
    net_message.cursize = 0;
    msg_readcount = 0;
    for (p = NETCHAN_INCOMINGBUFS(chan)[stream]; p; p = n) {
        n = p->next;
        free(p);
    }
    NETCHAN_INCOMINGBUFS(chan)[stream] = 0;
    NETCHAN_INCOMINGREADY(chan)[stream] = 0;
}

/* 06AD60: Netchan_CopyNormalFragments - the completed normal-stream fragments, joined into net_message */
int Netchan_CopyNormalFragments(void *chan)
{
    w18_fragbuf_t *p, *n;
    if (!NETCHAN_INCOMINGREADY(chan)[0])
        return 0;
    p = NETCHAN_INCOMINGBUFS(chan)[0];
    if (!p) {
        Con_Printf("Netchan_CopyNormalFragments:  Called with no fragments readied\n");
        NETCHAN_INCOMINGREADY(chan)[0] = 0;
        return 0;
    }
    net_message.flags &= ~2;
    net_message.cursize = 0;
    msg_readcount = 0;
    msg_badread = 0;
    while (p) {
        n = p->next;
        Q_memcpyInline(SZ_GetSpace(&net_message, p->frag_message_cursize), p->frag_message_data, p->frag_message_cursize);
        free(p);
        p = n;
    }
    NETCHAN_INCOMINGBUFS(chan)[0] = 0;
    NETCHAN_INCOMINGREADY(chan)[0] = 0;
    return 1;
}

/* 069730: Netchan_CanPacket (ecx = chan) - the rate limit: a packet may go once cleartime has passed (loopback
 * always, unless net_chokeloop) */
int Netchan_CanPacket(void *chan)
{
    if (net_chokeloop.value == 0.0f && NETCHAN_REMOTE_TYPE(chan) == NA_LOOPBACK) {
        NETCHAN_CLEARTIME(chan) = realtime;
        return 1;
    }
    if (NETCHAN_CLEARTIME(chan) < realtime)
        return 1;
    return 0;
}

/* 06A1D0: Netchan_CheckForCompletion - a stream is ready when all intotalbuffers fragments are in; a gap in the
 * client's own stream makes it retry the connection */
void Netchan_CheckForCompletion(void *chan, int stream, int intotalbuffers)
{
    int c = 0;
    w18_fragbuf_t *p = NETCHAN_INCOMINGBUFS(chan)[stream];
    if (!p)
        return;
    do {
        c++;
        if (FRAG_GETID(p->bufferid) != c && chan == (void *)cls_netchan) {
            Con_Printf("Netchan_CheckForCompletion:  Lost/dropped fragment would cause stall, retrying connection\n");
            Cbuf_AddText("retry\n");
        }
        p = p->next;
    } while (p);
    if (c == intotalbuffers)
        NETCHAN_INCOMINGREADY(chan)[stream] = 1;
}

/* 06A240: Netchan_Validate (eax = fragid, edx = frag_offset, ecx = frag_length) - the fragment header of each
 * stream within limits (25000 fragments, 0x800 bytes, offset 0x4000) */
int Netchan_Validate(int *frag_message, unsigned *fragid, int *frag_offset, int *frag_length)
{
    int i;
    for (i = 0; i < 2; i++) {
        if (!frag_message[i])
            continue;
        if ((int)FRAG_GETID(fragid[i]) > 25000 || (int)(fragid[i] & 0xFFFF) > 25000)
            return 0;
        if (frag_length[i] < 0 || frag_length[i] > 0x800 || frag_offset[i] < 0 || frag_offset[i] > 0x4000)
            return 0;
    }
    return 1;
}
