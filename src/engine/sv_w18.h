/* sv_w18.h - the server frame and connection handling of sv_main.c (agent w18).  Builds on w6's sv_game_w6.h
 * (edict_t, sizebuf_t, client_t ...).  w18_client_t is client_t with the fields w18's code reaches named; it
 * should replace w6's client_t in a shared header. */
#ifndef SV_W18_H
#define SV_W18_H
#include "sv_game_w6.h"
#include "w18_test_redirect.h"   /* last: undoes earlier redirects of the functions w18 defines */

typedef struct w18_client_s {
    qboolean active;                /* +000 */
    qboolean spawned;               /* +004 */
    qboolean fully_connected;       /* +008 */
    qboolean connected;             /* +00C */
    qboolean uploading;             /* +010 */
    qboolean hasusrmsgs;            /* +014 */
    PADTO(0x018, 0x07C);
    sizebuf_t netchan_message;      /* +07C netchan.message */
    PADTO(0x090, 0x2548);
    qboolean fakeclient;            /* +2548 */
    PADTO(0x254C, 0x2550);
    usercmd_t lastcmd;              /* +2550 */
    PADTO(0x2584, 0x2588);
    double connecttime;             /* +2588 */
    double cmdtime;                 /* +2590 */
    double ignorecmdtime;           /* +2598 */
    float latency;                  /* +25A0 */
    float packet_loss;              /* +25A4 */
    PADTO(0x25A8, 0x25B8);
    double svtimebase;              /* +25B8 */
    sizebuf_t datagram;             /* +25C0 */
    PADTO(0x25D4, 0x3598);
    void *frames;                   /* +3598 */
    PADTO(0x359C, 0x4B9C);
    edict_t *edict;                 /* +4B9C */
    edict_t *pViewEntity;           /* +4BA0 */
    int userid;                     /* +4BA4 */
    PADTO(0x4BA8, 0x4BC8);
    char userinfo[256];             /* +4BC8 */
    qboolean sendinfo;              /* +4CC8 */
    float sendinfo_time;            /* +4CCC */
    PADTO(0x4CD0, 0x4D10);
    char name[32];                  /* +4D10 */
    PADTO(0x4D30, 0x5010);
} w18_client_t;
_Static_assert(sizeof(w18_client_t) == 0x5010, "w18_client_t");
#define SVS_CLIENT(i) ((w18_client_t *)svs_clients + (i))

GLOBAL(cvar_t, clockwindow);                /* 378788 */
GLOBAL(double, sv_lastcmdtimereset);        /* 551F68 (SV_CheckCmdTimes' static lastreset) */
GLOBAL(double, realtime);                   /* 6CE040 */
void SV_CheckCmdTimes(void);                /* 0A1BD0 */
#endif
