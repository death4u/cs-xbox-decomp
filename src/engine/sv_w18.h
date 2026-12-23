/* sv_w18.h - the server frame and connection handling of sv_main.c (agent w18).  Builds on w6's sv_game_w6.h
 * (edict_t, sizebuf_t, client_t ...).  w18_client_t is client_t with the fields w18's code reaches named; it
 * should replace w6's client_t in a shared header. */
#ifndef SV_W18_H
#define SV_W18_H
#include "sv_game_w6.h"
#include "w18_test_redirect.h"   /* last: undoes earlier redirects of the functions w18 defines */

typedef struct { int type; unsigned char ip[4]; unsigned char ipx[10]; unsigned short port; } w18_netadr_t;   /* 0x14 */
#define NA_LOOPBACK 1
#define NA_IP 3
/* NET_CompareAdr as the compiler inlines it (loopback, or IP by its 4 bytes and the port) */
static inline int NET_CompareAdrInline(const w18_netadr_t *a, const w18_netadr_t *b)
{
    if (a->type != b->type)
        return 0;
    if (a->type == NA_LOOPBACK)
        return 1;
    if (a->type == NA_IP && a->ip[0] == b->ip[0] && a->ip[1] == b->ip[1] && a->ip[2] == b->ip[2] && a->ip[3] == b->ip[3]
        && a->port == b->port)
        return 1;
    return 0;
}

typedef struct w18_client_s {
    qboolean active;                /* +000 */
    qboolean spawned;               /* +004 */
    qboolean fully_connected;       /* +008 */
    qboolean connected;             /* +00C */
    qboolean uploading;             /* +010 */
    qboolean hasusrmsgs;            /* +014 */
    PADTO(0x018, 0x020);
    int netchan_sock;               /* +020 netchan (netchan_t) */
    w18_netadr_t netchan_remote_address;   /* +024 */
    PADTO(0x038, 0x03C);
    float netchan_last_received;    /* +03C */
    PADTO(0x040, 0x05C);
    int netchan_incoming_sequence;  /* +05C */
    PADTO(0x060, 0x07C);
    sizebuf_t netchan_message;      /* +07C netchan.message */
    PADTO(0x090, 0x1FFC);
    int netchan_incomingready[2];   /* +1FFC */
    char netchan_incomingfilename[260];   /* +2004 */
    PADTO(0x2108, 0x2548);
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
    PADTO(0x25D4, 0x3590);
    qboolean send_message;          /* +3590 */
    PADTO(0x3594, 0x3598);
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
GLOBAL(w18_netadr_t, net_from);             /* 6BA5E0 */
GLOBAL(sizebuf_t, net_message);             /* 6BA580 */
GLOBAL(int, msg_readcount);                 /* 748404 */
GLOBAL(int, msg_badread);                   /* 748524 */
GLOBAL(float, gGlobalVariables_frametime);  /* 63B004 gGlobalVariables.frametime */
GLOBAL(double, host_frametime);             /* 6CE0E0 */
GLOBAL(w18_client_t *, host_client_w18);    /* 6CDFEC host_client */
#define NS_SERVER 1
int NET_GetPacket(int sock);                /* 06C7C0 */
int SV_FilterPacket(void);                  /* 09C4D0 */
void SV_SendBan(void);                      /* 09C590 */
GLOBAL(cvar_t, sv_timeout);                 /* 379768 */
int GameSession_HasPlayerName(const char *name);   /* 0EFD80 (the session's player list, 554244..554248, 0x60 each) */
void SV_BroadcastPrintf(const char *fmt, ...);     /* 05C460 */
void SV_DropClient(w18_client_t *cl, qboolean crash, const char *fmt, ...);   /* 05C600 */
void SV_CheckTimeouts(void);                /* 09C860 */
void SV_ConnectionlessPacket(void);         /* 09BE50 */
int Netchan_Process(void *chan);            /* 06A2C0 */
int Netchan_CopyNormalFragments(void *chan);   /* 06AD60 */
int Netchan_CopyFileFragments(void *chan);  /* 06AE40 */
void SV_ExecuteClientMessage(w18_client_t *cl);   /* 0ABEC0 (esi = cl) */
void SV_ProcessFile(w18_client_t *cl, char *filename);   /* 09C280 */
void SV_ReadPackets(void);                  /* 09C680 */
typedef struct { unsigned mask, compare; float banEndTime, banTime; } ipfilter_t;
GLOBAL(int, numipfilters);                  /* 6391A0 */
GLOBAL(ipfilter_t, ipfilters[]);            /* 6391C0 */
GLOBAL(cvar_t, sv_filterban);               /* 379664 */
int SV_FilterPacket(void);                  /* 09C4D0 */
int Q_snprintf(char *buf, int size, const char *fmt, ...);   /* 22CB64 */
void *SZ_GetSpace(sizebuf_t *buf, int length);               /* 03ECE0 */
void Q_memcpy(void *dest, const void *src, int count);       /* 03DAA0 (eax, ecx, edx) */
void NET_SendPacket(int sock, int length, void *data, w18_netadr_t to);   /* 06CC70 (ebx = sock, ecx = data) */
#define SZ_ClearInline(b) ((b)->flags &= ~FSB_OVERFLOWED, (b)->cursize = 0)
static inline void MSG_WriteLongInline(sizebuf_t *sb, int c)
{
    byte *buf = SZ_GetSpace(sb, 4);
    buf[0] = c; buf[1] = c >> 8; buf[2] = c >> 16; buf[3] = c >> 24;
}
static inline void MSG_WriteByteInline(sizebuf_t *sb, int c) { byte *buf = SZ_GetSpace(sb, 1); buf[0] = c; }
static inline void MSG_WriteStringInline(sizebuf_t *sb, const char *s)
{
    int n = 0;
    while (s[n]) n++;
    Q_memcpy(SZ_GetSpace(sb, n + 1), s, n + 1);
}
void SV_SendBan(void);                      /* 09C590 */
GLOBAL(cvar_t, sv_timeout);                 /* 379768 */
int GameSession_HasPlayerName(const char *name);   /* 0EFD80 (the session's player list, 554244..554248, 0x60 each) */
void SV_BroadcastPrintf(const char *fmt, ...);     /* 05C460 */
void SV_DropClient(w18_client_t *cl, qboolean crash, const char *fmt, ...);   /* 05C600 */
void SV_CheckTimeouts(void);                /* 09C860 */
#endif
