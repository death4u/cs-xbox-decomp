/* netgraph_w49.c - the net graph (net_graph 1..3) and SCR_DrawFPS (agent w49).  Structure and names as GoldSrc's
 * cl_netgraph (xash3d's cl_netgraph.c); rectangles go through the Xbox GL layer's Draw_FilledQuad, text through
 * Draw_String. */
#include "netgraph_w49.h"
#include "plat_svt.h"

/* 06D770: NetGraph_DrawRect (eax = rect, ecx = color) - an untextured rectangle x, y, width, height in the colour
 * (r g b) and alpha (Draw_FilledQuad with the D3DCOLOR) */
void NetGraph_DrawRect(const netgraph_rect_t *rect, const unsigned char *color, unsigned char alpha)
{
    unsigned int c = ((((unsigned int)alpha << 8 | color[0]) << 8) | color[1]) << 8 | color[2];
    Draw_FilledQuad(c, (float)rect->x, (float)rect->y, (float)(rect->x + rect->width), (float)(rect->y + rect->height));
}

/* 06D7E0: NetGraph_DrawString - printf into a 1 KB buffer, drawn by Draw_String at x, y with the font and colour
 * (draw_font, draw_color; Draw_String puts them back to the defaults) */
void NetGraph_DrawString(int x, int y, int font, float r, float g, float b, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(netgraph_textbuf, sizeof(netgraph_textbuf), fmt, ap);
    va_end(ap);
    draw_color[0] = r;
    draw_color[1] = g;
    draw_color[2] = b;
    draw_font = font;
    Draw_String(x, y, netgraph_textbuf);
}

/* 06D840: NetGraph_ColorForHeight (edi = packet, eax = color, esi = alpha, edx = ping) - the colour of a latency
 * sample: dropped (9999), invalid (9998), skipped (9997) with no ping, else choked or normal */
void NetGraph_ColorForHeight(const netgraph_latency_t *packet, unsigned char *color, unsigned char *alpha, int *ping)
{
    const unsigned char *c;
    *ping = 0;
    switch (packet->latency) {
    case 9997: c = netgraph_colors[2]; break;
    case 9998: c = netgraph_colors[1]; break;
    case 9999: c = netgraph_colors[0]; break;
    default:
        *ping = 1;
        c = netgraph_colors[packet->choked ? 3 : 4];
        break;
    }
    color[0] = c[0];
    color[1] = c[1];
    color[2] = c[2];
    *alpha = c[3];
}

/* 06DEE0: NetGraph_GetCmdInfo - lerp, size and sent flag of the last cl_update_backup user commands (cl.commands,
 * indexed by sequence % backup) into the 1024-entry ring */
void NetGraph_GetCmdInfo(netgraph_cmdinfo_t *cmdinfo)
{
    int i;
    for (i = NG_OUTGOING_SEQUENCE - cl_update_backup + 1; i <= NG_OUTGOING_SEQUENCE; i++) {
        netgraph_cmd_t *frame = &NG_CMDS[i % cl_update_backup];
        netgraph_cmdinfo_t *info = &cmdinfo[i & NET_TIMINGS_MASK];
        info->cmd_lerp = frame->frame_lerp;
        info->sent = frame->heldback == 0;
        info->size = frame->sendsize;
    }
}

/* 06DF50: NetGraph_GetServerFlow (esi = sumIn, edx = sumOut) - listen server: the two netchan flow rates (client_t
 * +0x253C / +0x2324) summed over the active real clients, and their averages (left at 0 with none); returns the
 * client count */
int NetGraph_GetServerFlow(float *sumIn, float *sumOut, float *avgIn, float *avgOut)
{
    PLAT_SVT_CLIENT_GATE();          /* screen: meets the server thread at a fixed point (docs/server_thread.md) */
    int i, count = 0;
    *sumIn = 0;
    *sumOut = 0;
    *avgIn = 0;
    *avgOut = 0;
    for (i = 0; i < svs_maxclients; i++) {
        unsigned char *cl = svs_clients + 0x5010 * i;
        if (*(int *)cl && *(int *)(cl + 0x24) != 1) {
            count++;
            *sumIn = *(float *)(cl + 0x253C) + *sumIn;
            *sumOut = *(float *)(cl + 0x2324) + *sumOut;
        }
    }
    if (count >= 1) {
        xreal f = 1.0f / (xreal)count;
        *avgIn = f * *sumIn;
        *avgOut = f * *sumOut;
    }
    return count;
}

/* 06E2D0: NetGraph_GetScreenPos (esi = rect {x, y, width, height}, ebx = x, edi = y) - the graph's corner by
 * net_graphpos: 1 right (55 from the edge, 79 above the bottom), 2 centred (y at (height + graphheight - 24) / 2),
 * else left (55 in, y = 50 + graphheight + 5) */
void NetGraph_GetScreenPos(const int *rect, int w, int *x, int *y)
{
    switch (Q_ftol(net_graphpos.value)) {
    case 1:
        *x = rect[2] - w + rect[0] - 55;
        *y = rect[3] + rect[1] - 79;
        break;
    case 2:
        *x = (rect[2] - w) / 2 + rect[0];
        *y = Q_ftol((((xreal)rect[3] + scr_graphheight.value) - 24.0f) * 0.5f + rect[1]);
        break;
    default:
        *x = rect[0] + 55;
        *y = Q_ftol((xreal)(rect[1] + 50) + scr_graphheight.value + 5.0f);
        break;
    }
}

/* 06E360: NetGraph_DrawHatches - the scale marks left of the data graph: a 3 x 1 mark every 10 / net_scale pixels
 * up from y, bright green every 50 bytes, dim (only when the step is over 5 pixels) between, up to maxbytes + 50 */
void NetGraph_DrawHatches(int x, int y, int maxbytes)
{
    static const unsigned char colorminor[3] = { 63, 63, 0 }, color[3] = { 0, 200, 0 };
    unsigned char cminor[3], cmajor[3];
    int ystep = Q_ftol(10.0 / net_scale.value);
    netgraph_rect_t hatch;
    float limit;

    if (ystep <= 1)
        ystep = 1;
    hatch.x = x;
    hatch.y = y;
    hatch.width = 3;
    hatch.height = 1;
    cmajor[0] = color[0]; cmajor[1] = color[1]; cmajor[2] = color[2];
    cminor[0] = colorminor[0]; cminor[1] = colorminor[1]; cminor[2] = colorminor[2];
    if (y <= 0)
        return;
    limit = (float)(maxbytes + 50);
    do {
        xreal f = (xreal)(y - hatch.y) * net_scale.value;
        if (f >= limit)
            return;
        if (Q_ftol(f) % 50 == 0)
            NetGraph_DrawRect(&hatch, cmajor, 255);
        else if (ystep > 5)
            NetGraph_DrawRect(&hatch, cminor, 200);
        hatch.y -= ystep;
    } while (hatch.y > 0);
}

/* 06E450: NetGraph_DrawDataSegment (esi = fill) - one segment of the data graph: bytes / net_scale pixels above
 * fill->y (fill->y moves up, height 1); nothing drawn (returns 0) once y is below 2 */
int NetGraph_DrawDataSegment(netgraph_rect_t *fill, int bytes, unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
    int h = Q_ftol((xreal)bytes / net_scale.value);
    unsigned char color[3];
    color[0] = r;
    color[1] = g;
    color[2] = b;
    fill->height = 1;
    fill->y -= h;
    if (fill->y < 2)
        return 0;
    NetGraph_DrawRect(fill, color, a);
    return 1;
}

/* 06EB60: SCR_DrawFPS - cl_showfps: "%i fps" (1 / host_frametime) at 42, 42 in white */
void SCR_DrawFPS(void)
{
    if (cv_cl_showfps.value != 0.0f && host_frametime > 0.0)
        NetGraph_DrawString(42, 42, 0, 1.0f, 1.0f, 1.0f, "%i fps", Q_ftol(1.0 / host_frametime));
#ifdef PLATFORM_VITA
    {
        void plat_fps_overlay(void);    /* src/platform/vita/plat_fps.c: the top-right counter (env.txt fps=0 hides it) */
        plat_fps_overlay();
    }
#endif
}
