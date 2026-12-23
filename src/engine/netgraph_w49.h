/* netgraph_w49.h - the net graph (net_graph) and SCR_DrawFPS (agent w49); GoldSrc's cl_netgraph (xash3d's
 * cl_netgraph.c names), drawn with the Xbox GL layer's Draw_FilledQuad and Draw_String. */
#ifndef NETGRAPH_W49_H
#define NETGRAPH_W49_H
#include "w49_test_redirect.h"
#include "engine_w4.h"

typedef struct { const char *name; char *string; int flags; float value; void *next; } w49ng_cvar_t;
typedef struct { int x, y, width, height; } netgraph_rect_t;       /* (the binary's order; xash's wrect_t differs) */
typedef struct { float cmd_lerp; int size; int sent; } netgraph_cmdinfo_t;          /* 12 bytes */
typedef struct { int latency; int choked; } netgraph_latency_t;
typedef struct {
    unsigned char unknown00[0x3C];
    float frame_lerp;        /* +3C */
    int unknown40;
    int heldback;            /* +44 */
    int sendsize;            /* +48 */
} netgraph_cmd_t;            /* 0x4C: cl.commands[] (7658A0) */

GLOBAL(unsigned char, cl_commands[]);          /* 765890 (cl.commands at +0x10) */
GLOBAL(int, cls_netchan_sequences);            /* 781320: incoming_sequence ..; outgoing_sequence at +0x10 */
GLOBAL(int, cl_update_backup);                 /* 371CF0 */
GLOBAL(unsigned char *, svs_clients);          /* 636CE4: svs.clients */
GLOBAL(int, svs_maxclients);                   /* 636CE8 */
GLOBAL(unsigned char, netgraph_colors[5][4]);        /* 378858: dropped, invalid, skipped, choked, normal (r g b a) */
GLOBAL(w49ng_cvar_t, net_graphpos);            /* 378814 */
GLOBAL(w49ng_cvar_t, net_scale);               /* 378800 */
GLOBAL(w49ng_cvar_t, scr_graphheight);         /* 3776BC: graphheight */
GLOBAL(w49ng_cvar_t, cv_cl_showfps);           /* 3719C4 */
GLOBAL(double, host_frametime);                /* 6CE0E0 */
GLOBAL(int, draw_font);                        /* 551960 */
GLOBAL(float, draw_color[3]);                  /* 372A08 */
GLOBAL(char, netgraph_textbuf[0x400]);         /* 452340 */
#define NG_CMDS ((netgraph_cmd_t *)(cl_commands + 0x10))
#define NG_OUTGOING_SEQUENCE ((&cls_netchan_sequences)[4])
#define NET_TIMINGS_MASK 0x3FF

void Draw_FilledQuad(unsigned int color, float x0, float y0, float x1, float y1);   /* 06F550 (edx = color) */
int Draw_String(int x, int y, const char *str);                             /* 047060 */
#include <stdarg.h>
int vsnprintf(char *buf, unsigned n, const char *fmt, va_list ap);

void NetGraph_DrawRect(const netgraph_rect_t *rect, const unsigned char *color, unsigned char alpha);
void NetGraph_DrawString(int x, int y, int font, float r, float g, float b, const char *fmt, ...);
void NetGraph_ColorForHeight(const netgraph_latency_t *packet, unsigned char *color, unsigned char *alpha, int *ping);
void NetGraph_GetCmdInfo(netgraph_cmdinfo_t *cmdinfo);
void NetGraph_GetServerFlow(float *sumIn, float *sumOut, float *avgIn, float *avgOut);
void NetGraph_GetScreenPos(const int *rect, int w, int *x, int *y);
void NetGraph_DrawHatches(int x, int y, int maxbytes);
int NetGraph_DrawDataSegment(netgraph_rect_t *fill, int bytes, unsigned char r, unsigned char g, unsigned char b, unsigned char a);
void SCR_DrawFPS(void);
#endif
