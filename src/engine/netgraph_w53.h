/* netgraph_w53.h - the net graph's frame data, text, lerp times and SCR_NetGraph (agent w53, continuing w49's
 * netgraph_w49.h); names as xash3d's cl_netgraph.c. */
#ifndef NETGRAPH_W53_H
#define NETGRAPH_W53_H
#include "w53_test_redirect.h"
#include "netgraph_w49.h"

typedef struct {
    unsigned short client, players, entities, tentities, sound, event, usr, msgbytes, voicebytes;
} netgraph_graph_t;          /* 18 bytes: netstat_graph[] (the frame_t keeps voicebytes before msgbytes) */
typedef struct {
    double receivedtime;     /* +00: -1 dropped, -3 skipped */
    double latency;          /* +08 */
    int invalid;             /* +10 */
    int choked;              /* +14 */
    unsigned char unknown18[0x1B48 - 0x18];
    unsigned short client, players, entities, tentities, sound, event, usr, voicebytes, msgbytes;  /* +1B48 */
} netgraph_frame_t;          /* cl.frames[] (74A2A0, 0x1B60 each) */
typedef struct { int down[2]; int state; } w53_kbutton_t;
typedef w53_kbutton_t *(*w53_findkey_t)(const char *name);

GLOBAL(unsigned char, cl_frames[]);                    /* 74A2A0 */
GLOBAL(unsigned char, netcolors[24][3]);               /* 440BB8: the lerp colours */
GLOBAL(unsigned char, netgraph_holdcolor[3]);          /* 378870 */
GLOBAL(unsigned char, netgraph_extrapcolor[3]);        /* 378874 */
GLOBAL(w49ng_cvar_t, net_graph);                       /* 3787D8 */
GLOBAL(w49ng_cvar_t, net_graphwidth);                  /* 3787EC */
GLOBAL(w49ng_cvar_t, cv_cl_cmdrate);                   /* 371B2C */
GLOBAL(w49ng_cvar_t, cl_updaterate);                   /* 371C30 */
GLOBAL(unsigned char, cls_netchan[]);                  /* 7812E8: flow[0] avgkbytespersec at +2304, flow[1] at +251C */
GLOBAL(int, sv_active);                                /* 5EF7C0 */
GLOBAL(w53_findkey_t, g_pfnClientFindKey);             /* 7D6CE4 */
GLOBAL(int, vid_width);                                /* 6CE2BC */
GLOBAL(int, vid_height);                               /* 6CE2C0 */
GLOBAL(int, g_bProgressiveOrWide);                     /* 551E70 (1 while the net graph draws) */
GLOBAL(float, ng_packet_loss);                         /* 448A70 */
GLOBAL(float, ng_packet_choke);                        /* 448AB8 */
GLOBAL(float, ng_framerate);                           /* 448AC0 */
GLOBAL(int, ng_lastout);                               /* 440BB0 */
GLOBAL(netgraph_cmdinfo_t, netstat_cmdinfo[1024]);     /* 448B40 */
GLOBAL(netgraph_graph_t, netstat_graph[1024]);         /* 44BB40 */
GLOBAL(netgraph_latency_t, netstat_packet_latency[1024]);  /* 450340 */
#define NG_INCOMING_SEQUENCE ((&cls_netchan_sequences)[0])
#define NG_FRAME(i) ((netgraph_frame_t *)(cl_frames + 0x1B60 * (i)))
#define NG_FLOW_OUT (*(float *)(cls_netchan + 0x2304))
#define NG_FLOW_IN (*(float *)(cls_netchan + 0x251C))

int Q_snprintf(char *buf, unsigned n, const char *fmt, ...);   /* 22CB64 */

void NetGraph_DrawTimes(netgraph_rect_t rect, int unused, const netgraph_cmdinfo_t *cmdinfo, int x, int w);
void NetGraph_GetFrameData(netgraph_latency_t *latency, netgraph_graph_t *graph, int *choke_count, int *loss_count,
                           int *maxmsgbytes, float *avg, int *count);
void NetGraph_DrawTextFields(float *framerate, int x, int graphtype, int y, const netgraph_graph_t *graph,
                             const netgraph_cmdinfo_t *cmdinfo, int count, float avg, int packet_loss, int packet_choke);
void SCR_NetGraph(void);
#endif
