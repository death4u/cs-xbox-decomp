/* netgraph_w53.c - the net graph's frame data, text fields, lerp times and SCR_NetGraph (agent w53, continuing w49's
 * netgraph_w49.c).  The structure is GoldSrc's cl_netgraph (xash3d's cl_netgraph.c); this build has no
 * net_graphsolid (every column is one pixel high) and draws its rectangles with Draw_FilledQuad. */
#include "netgraph_w53.h"

#define NETGRAPH_LERP_HEIGHT 24

/* 06DA10: NetGraph_DrawTimes - the cl_cmdrate text and, per column, the command lerp (one pixel coloured by height,
 * netcolors[]), the extrapolation base line at the edges and a mark for each held-back command */
void NetGraph_DrawTimes(netgraph_rect_t rect, int unused, const netgraph_cmdinfo_t *cmdinfo, int x, int w)
{
    int a, j, h, ptx, pty;
    netgraph_rect_t fill;

    ptx = x + w - 51;
    if (ptx <= 1)
        ptx = 1;
    pty = rect.y + rect.height - 27;
    if (pty <= 1)
        pty = 1;
    NetGraph_DrawString(ptx, pty, 1, 0.9f, 0.9f, 0.7f, "%i/s", Q_ftol(cv_cl_cmdrate.value));

    for (a = 0; a < w; a++) {
        int i = (NG_OUTGOING_SEQUENCE - a) & NET_TIMINGS_MASK;
        xreal lerp = (xreal)cmdinfo[i].cmd_lerp * (double)(1.0 / 3) * 24.0;
        h = Q_ftol(lerp < 24.0 ? lerp : 24.0);

        fill.x = x + w - a - 1;
        fill.width = fill.height = 1;
        fill.y = rect.y + rect.height - 4;
        if (h >= NETGRAPH_LERP_HEIGHT / 3) {
            h -= NETGRAPH_LERP_HEIGHT / 3;
            fill.y -= NETGRAPH_LERP_HEIGHT / 3;
            fill.y -= h - 1;
            for (j = h - 1; j < h; j++) {
                NetGraph_DrawRect(&fill, netcolors[j + NETGRAPH_LERP_HEIGHT / 3], 255);
                fill.y--;
            }
        } else {
            fill.y -= h;
            NetGraph_DrawRect(&fill, netcolors[h], 255);
        }

        fill.y = rect.y + rect.height - 4 - NETGRAPH_LERP_HEIGHT / 3;
        if (a < 4 || a >= w - 4)
            NetGraph_DrawRect(&fill, netgraph_extrapcolor, 255);

        fill.y = rect.y + rect.height - 3;
        if (!cmdinfo[i].sent)
            NetGraph_DrawRect(&fill, netgraph_holdcolor, 200);
    }
}

/* 06DD00: NetGraph_GetFrameData - the latency (9998 invalid, 9999 dropped, 9997 skipped, else scaled to the graph
 * height), choke flag and bandwidth of the last cl_update_backup frames, with the choke and loss counts, the
 * largest message (at most 1000) and the latency sum (ms) and count of the last 8 frames */
void NetGraph_GetFrameData(netgraph_latency_t *latency, netgraph_graph_t *graph, int *choke_count, int *loss_count,
                           int *maxmsgbytes, float *avg, int *count)
{
    int i;
    *choke_count = 0;
    *loss_count = 0;
    *maxmsgbytes = 0;
    *avg = 0;
    *count = 0;
    for (i = NG_INCOMING_SEQUENCE - cl_update_backup + 1; i <= NG_INCOMING_SEQUENCE; i++) {
        netgraph_frame_t *f = NG_FRAME(i % cl_update_backup);
        netgraph_latency_t *p = &latency[i & NET_TIMINGS_MASK];
        netgraph_graph_t *g = &graph[i & NET_TIMINGS_MASK];

        p->choked = f->choked;
        if (f->choked)
            (*choke_count)++;
        if (f->invalid)
            p->latency = 9998;
        else if (f->receivedtime == -1.0) {
            p->latency = 9999;
            (*loss_count)++;
        } else if (f->receivedtime == -3.0)
            p->latency = 9997;
        else {
            xreal l = 1.0 < f->latency ? 1.0 : f->latency;
            p->latency = Q_ftol((l + 0.1) * (double)(1.0 / 1.1) * ((xreal)scr_graphheight.value - 24.0f - 2.0f));
            if (i > NG_INCOMING_SEQUENCE - 8) {
                *avg = f->latency * 1000.0 + *avg;
                (*count)++;
            }
        }
        g->client = f->client;
        g->players = f->players;
        g->entities = f->entities;
        g->tentities = f->tentities;
        g->sound = f->sound;
        g->event = f->event;
        g->usr = f->usr;
        g->msgbytes = f->msgbytes;
        g->voicebytes = f->voicebytes;
        if (f->msgbytes > *maxmsgbytes)
            *maxmsgbytes = f->msgbytes;
    }
    if (*maxmsgbytes > 1000)
        *maxmsgbytes = 1000;
}

/* 06DFE0: NetGraph_DrawTextFields (ecx = framerate, ebx = x) - fps (rolling average), the ping above 1 ms (latency
 * average less half a frame and cl_updaterate), the listen server's flow (net_graph 1), in/out bytes and k/s and
 * (net_graph 3) loss and choke, from graphheight above y down in 15 pixel lines */
void NetGraph_DrawTextFields(float *framerate, int x, int graphtype, int y, const netgraph_graph_t *graph,
                             const netgraph_cmdinfo_t *cmdinfo, int count, float avg, int packet_loss, int packet_choke)
{
    char buf[256];
    int out;
    xreal fr;

    if (count > 0) {
        xreal f = avg / (xreal)count - host_frametime * 0.5 - cl_updaterate.value;
        if (f < 0.0)
            f = 0.0;
        avg = (float)f;
    } else
        avg = 0;

    fr = ((xreal)*framerate + host_frametime) * 0.5;
    *framerate = (float)fr;
    y = Q_ftol((xreal)y - scr_graphheight.value);
    if (!(fr > 0.0))
        return;

    Q_snprintf(buf, sizeof(buf), "%.1f fps", (double)(1.0 / fr));
    NetGraph_DrawString(x, y, 1, 0.9f, 0.9f, 0.7f, buf);
    if (avg > 1.0) {
        Q_snprintf(buf, sizeof(buf), "%i ms ", Q_ftol(avg));
        NetGraph_DrawString(x + 75, y, 1, 0.9f, 0.9f, 0.7f, buf);
    }
    if (sv_active && graphtype == 1) {
        float sumIn, sumOut, avgIn, avgOut;
        int n = NetGraph_GetServerFlow(&sumIn, &sumOut, &avgIn, &avgOut);
        Q_snprintf(buf, sizeof(buf), "sv(%d):  io %.2f  %.2f ks avg %.2f %.2f ks", n, (double)sumIn, (double)sumOut,
                   (double)avgIn, (double)avgOut);
        NetGraph_DrawString(x, y + 45, 1, 0.9f, 0.9f, 0.7f, buf);
    }
    y += 15;
    out = cmdinfo[(NG_OUTGOING_SEQUENCE - 1) & NET_TIMINGS_MASK].size;
    if (!out)
        out = ng_lastout;
    else
        ng_lastout = out;

    Q_snprintf(buf, sizeof(buf), "in :  %i %.2f k/s", graph[NG_INCOMING_SEQUENCE & NET_TIMINGS_MASK].msgbytes, (double)NG_FLOW_IN);
    NetGraph_DrawString(x, y, 1, 0.9f, 0.9f, 0.7f, buf);
    y += 15;
    Q_snprintf(buf, sizeof(buf), "out:  %i %.2f k/s", out, (double)NG_FLOW_OUT);
    NetGraph_DrawString(x, y, 1, 0.9f, 0.9f, 0.7f, buf);
    if (graphtype > 2) {
        y += 15;
        Q_snprintf(buf, sizeof(buf), "loss: %i choke:  %i", Q_ftol(packet_loss + 0.49), Q_ftol(packet_choke + 0.49));
        NetGraph_DrawString(x, y, 1, 0.9f, 0.9f, 0.7f, buf);
    }
}

/* 06E4B0: SCR_NetGraph - net_graph 1..3 (or 2 while +graph is held): a dark background, per column the latency
 * (ColorForHeight) and, from net_graph 2, the bandwidth segments, scale hatches and lerp times; then the text */
void SCR_NetGraph(void)
{
    int graphtype, w, x, y, a, h, ping, lastvalidh, left;
    int choke_count = 0, loss_count = 0, maxmsgbytes = 0, count = 0;
    float avg = 0, yf;
    netgraph_rect_t rect, fill;
    unsigned char color[3], alpha;
    w53_kbutton_t *in_graph;

    graphtype = Q_ftol(net_graph.value);
    in_graph = g_pfnClientFindKey ? g_pfnClientFindKey("in_graph") : 0;
    if (!graphtype) {
        if (!in_graph || !(in_graph->state & 1))
            return;
        graphtype = 2;
    }
    g_bProgressiveOrWide = 1;
    if (net_scale.value <= 0.0f)
        net_scale.value = 1.0f;

    rect.x = 0;
    rect.y = 0;
    rect.width = vid_width;
    rect.height = vid_height;
    w = Q_ftol(net_graphwidth.value);
    if (w > 1024)
        w = 1024;
    if (rect.width < w + 10)
        w = rect.width - 10;

    NetGraph_GetFrameData(netstat_packet_latency, netstat_graph, &choke_count, &loss_count, &maxmsgbytes, &avg, &count);
    ng_packet_loss = ((xreal)loss_count * 100.0 / (xreal)cl_update_backup + ng_packet_loss) * 0.5;
    ng_packet_choke = ((xreal)choke_count * 100.0 / (xreal)cl_update_backup + ng_packet_choke) * 0.5;
    NetGraph_GetCmdInfo(netstat_cmdinfo);
    NetGraph_GetScreenPos(&rect.x, w, &x, &y);

    yf = (float)y;
    fill.x = x - 5;
    fill.y = Q_ftol((xreal)y - scr_graphheight.value - 5.0f);
    fill.width = w + 10;
    fill.height = Q_ftol((xreal)scr_graphheight.value + 34.0f);
    color[0] = color[1] = color[2] = 0;
    NetGraph_DrawRect(&fill, color, 128);

    if (graphtype < 3) {
        lastvalidh = 0;
        left = x + w - 1;
        for (a = 0; a < w; a++, left--) {
            int i = (NG_INCOMING_SEQUENCE - a) & NET_TIMINGS_MASK;
            const netgraph_graph_t *g = &netstat_graph[i];
            xreal pingheight;

            h = netstat_packet_latency[i].latency;
            NetGraph_ColorForHeight(&netstat_packet_latency[i], color, &alpha, &ping);
            if (!ping)
                h = lastvalidh;
            else
                lastvalidh = h;
            pingheight = (xreal)scr_graphheight.value - 24.0f - 2.0f;
            if (!((xreal)h <= pingheight))
                h = Q_ftol(pingheight);

            fill.x = left;
            fill.y = y - h;
            fill.width = 1;
            if (ping) {
                fill.height = 1;
                NetGraph_DrawRect(&fill, color, alpha);
            } else {
                fill.height = h;
                if (h < 4)
                    NetGraph_DrawRect(&fill, color, alpha);
                else {
                    fill.height = 2;
                    NetGraph_DrawRect(&fill, color, alpha);
                    fill.y += h - 2;
                    NetGraph_DrawRect(&fill, color, alpha);
                }
            }

            fill.y = y;
            fill.height = 1;
            color[0] = 0;
            color[1] = 255;
            color[2] = 0;
            if (a < 4 || a >= w - 4)
                NetGraph_DrawRect(&fill, color, 160);
            if (graphtype < 2)
                continue;

            fill.y = Q_ftol((xreal)yf - scr_graphheight.value - 1.0f);
            fill.height = 1;
            color[0] = color[1] = color[2] = 255;
            if (a < 4 || a >= w - 4)
                NetGraph_DrawRect(&fill, color, 255);
            fill.y--;
            if (netstat_packet_latency[i].latency > 9995)
                continue;
            if (!NetGraph_DrawDataSegment(&fill, g->client, 255, 0, 0, 128))
                continue;
            if (!NetGraph_DrawDataSegment(&fill, g->players, 255, 255, 0, 128))
                continue;
            if (!NetGraph_DrawDataSegment(&fill, g->entities, 255, 0, 255, 128))
                continue;
            if (!NetGraph_DrawDataSegment(&fill, g->tentities, 0, 0, 255, 128))
                continue;
            if (!NetGraph_DrawDataSegment(&fill, g->sound, 0, 255, 0, 128))
                continue;
            if (!NetGraph_DrawDataSegment(&fill, g->event, 0, 255, 255, 128))
                continue;
            if (!NetGraph_DrawDataSegment(&fill, g->usr, 200, 200, 200, 128))
                continue;
            if (!NetGraph_DrawDataSegment(&fill, g->voicebytes, 255, 255, 255, 255))
                continue;
            /* the whole message from the top again */
            color[0] = color[1] = color[2] = 240;
            fill.height = 1;
            fill.y = Q_ftol(((xreal)yf - scr_graphheight.value - 1.0f) - Q_ftol((xreal)g->msgbytes / net_scale.value));
            if (fill.y < 2)
                continue;
            NetGraph_DrawRect(&fill, color, 128);
        }
        if (graphtype >= 2)
            NetGraph_DrawHatches(x, Q_ftol((xreal)yf - scr_graphheight.value - 1.0f), maxmsgbytes);
        {
            xreal ty = (xreal)yf - scr_graphheight.value;
            int ptx = fill.x + w - 50;
            netgraph_rect_t vrect;
            if (!(1.0f <= ty))
                ty = 1.0f;
            if (ptx < 1)
                ptx = 1;
            NetGraph_DrawString(ptx, Q_ftol(ty), 1, 0.9f, 0.9f, 0.7f, "%i/s", Q_ftol(cl_updaterate.value));
            vrect.x = rect.x;
            vrect.y = rect.y;
            vrect.width = rect.width;
            vrect.height = y + 27;
            NetGraph_DrawTimes(vrect, 0, netstat_cmdinfo, x, w);
        }
    }
    NetGraph_DrawTextFields(&ng_framerate, x, graphtype, y, netstat_graph, netstat_cmdinfo, count, avg,
                            Q_ftol(ng_packet_loss), Q_ftol(ng_packet_choke));
    g_bProgressiveOrWide = 0;
}
