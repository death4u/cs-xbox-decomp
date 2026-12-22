/* cl_demo_w5.c - demo playback, continued (GoldSrc cl_demo.c; decompiled from default.xbe) */
#include "cl_demo_w5.h"

/* a byte ring buffer: data follows the 16-byte header */
typedef struct {
    int count;                            /* bytes held (at most size) */
    int readpos;                          /* oldest byte once the buffer has wrapped */
    int writepos;
    int size;
    unsigned char data[1];
} ringbuf_t;

/* 01DD60: RingBuffer_Write (ecx = src) - appends len bytes, overwriting the oldest when full */
void RingBuffer_Write(const unsigned char *src, ringbuf_t *rb, int len)
{
    int left = len;
    while (left) {
        int w = rb->writepos;
        int end = left + w;
        if (end >= rb->size) end = rb->size;
        int n = end - w;
        for (int i = 0; i < n; i++) rb->data[w + i] = src[i];
        src += n;
        rb->writepos = end % rb->size;
        left += w - end;
    }
    if (len > rb->size - rb->count) {
        rb->count = rb->size;
        rb->readpos = rb->writepos;
    } else
        rb->count += len;
}

GLOBAL(float, g_demoSpeed);               /* 3718EC: playback speed (1.0), set by playdemo */
GLOBAL(double, realtime);                 /* 6CE040 */

/* 01DE10: CL_DemoTime - realtime scaled by the playback speed (returns in st0) */
xreal CL_DemoTime(void)
{
    return (xreal)g_demoSpeed * realtime;
}

GLOBAL(demo_info_t, g_demoInfoHistory[32]); /* 3AAD48: newest first */
GLOBAL(int, cls_timedemo);                /* 78545C */
GLOBAL(float, cls_demostarttime);         /* 785460 */
void CL_DemoInfoFixPointers(demo_info_t *info); /* 01DE20 (eax = info) */

/* 067800: VectorMA (edx = start, ecx = dir, eax = dest) */
static void VectorMA_(const float *start, float scale, const float *dir, float *dest)
{
    dest[0] = (xreal)scale * dir[0] + start[0];
    dest[1] = (xreal)scale * dir[1] + start[1];
    dest[2] = (xreal)scale * dir[2] + start[2];
}

/* 01DEB0: CL_DemoInterpolateView - the view of a playing demo at the current time: the newest recorded frame's
 * ref_params (keeping the caller's viewport, cmd and movevars), with origin, angles, velocity, simorg, view height
 * and the client's view interpolated between the two recorded frames around (time - 0.02).  A timedemo takes the
 * newest frame as it is. */
void CL_DemoInterpolateView(ref_params_t *rp, float *view, int *viewmodel)
{
    demo_info_t *cur = 0, *prev;
    int viewport[4];
    for (int i = 0; i < 4; i++) viewport[i] = rp->viewport[i];
    void *movevars = rp->movevars, *cmd = rp->cmd;
    *rp = g_demoInfoHistory[0].rp;
    for (int i = 0; i < 4; i++) rp->viewport[i] = viewport[i];
    rp->cmd = cmd;
    rp->movevars = movevars;

    if (cls_timedemo) {
        view[0] = g_demoInfoHistory[0].view[0];
        view[1] = g_demoInfoHistory[0].view[1];
        view[2] = g_demoInfoHistory[0].view[2];
        *viewmodel = g_demoInfoHistory[0].viewmodel;
        return;
    }
    float t = F32(CL_DemoTime() - cls_demostarttime - 0.02);
    prev = &g_demoInfoHistory[0];
    for (int i = 1; i < 31; i++) {
        cur = &g_demoInfoHistory[i];
        CL_DemoInfoFixPointers(cur);
        if (cur->time == 0.0f || cur->time < t) break;
        prev = cur;
    }
    if (!cur || cur->time == 0.0f || cur->time == prev->time) return;

    xreal f = (t - cur->time) / (prev->time - cur->time);
    float frac = F32(f);
    if (f > 1.0) frac = 1.0f;
    else if (frac < 0.0) frac = 0.0f;

    float delta[3];
    for (int i = 0; i < 3; i++) delta[i] = F32((xreal)prev->rp.vieworg[i] - cur->rp.vieworg[i]);
    VectorMA_(cur->rp.vieworg, frac, delta, rp->vieworg);
    for (int i = 0; i < 3; i++) {
        float d = F32((xreal)prev->rp.viewangles[i] - cur->rp.viewangles[i]);
        if (d > 180.0f) d = F32(d - 360.0f);
        else if (d < -180.0f) d = F32(d + 360.0f);
        rp->viewangles[i] = (xreal)d * frac + cur->rp.viewangles[i];
    }
    NormalizeAngles(rp->viewangles);
    for (int i = 0; i < 3; i++) delta[i] = F32((xreal)prev->rp.simvel[i] - cur->rp.simvel[i]);
    VectorMA_(cur->rp.simvel, frac, delta, rp->simvel);
    for (int i = 0; i < 3; i++) delta[i] = F32((xreal)prev->rp.simorg[i] - cur->rp.simorg[i]);
    VectorMA_(cur->rp.simorg, frac, delta, rp->simorg);
    for (int i = 0; i < 3; i++)
        rp->viewheight[i] = ((xreal)prev->rp.viewheight[i] - cur->rp.viewheight[i]) * frac + cur->rp.viewheight[i];
    for (int i = 0; i < 3; i++) delta[i] = F32((xreal)prev->view[i] - cur->view[i]);
    VectorMA_(cur->view, frac, delta, view);
    *viewmodel = prev->viewmodel;
}
