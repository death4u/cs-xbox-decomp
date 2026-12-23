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
