/* net_w23.h - net_chan.c / net_ws.c / delta.c continued (agent w23).  Builds on w18's cl_w18.h. */
#ifndef NET_W23_H
#define NET_W23_H
#include "cl_w18.h"
#include "w23_test_redirect.h"   /* last: undoes earlier redirects of the functions w23 defines */

/* netchan_t (0x2520 bytes; cls.netchan 7812E8, a server client's at client_t +20) */
#define MAX_STREAMS 2
#define MAX_LATENT 32
#define MAX_MSGLEN 3990
typedef struct { int size; int _pad; double time; } w23_flowstats_t;
typedef struct {
    w23_flowstats_t stats[MAX_LATENT];  /* +000 */
    int current;                        /* +200 */
    int _pad;
    double nextcompute;                 /* +208 */
    float kbytespersec;                 /* +210 */
    float avgkbytespersec;              /* +214 */
} w23_flow_t;
typedef struct {
    int sock;                           /* +00 */
    netadr_t remote_address;            /* +04 */
    int player_slot;                    /* +18 */
    float last_received;                /* +1C */
    float connect_time;                 /* +20 */
    int _pad24;
    double rate;                        /* +28 */
    double cleartime;                   /* +30 */
    int incoming_sequence;              /* +38 */
    int incoming_acknowledged;          /* +3C */
    int incoming_reliable_acknowledged; /* +40 */
    int incoming_reliable_sequence;     /* +44 */
    int outgoing_sequence;              /* +48 */
    int reliable_sequence;              /* +4C */
    int last_reliable_sequence;         /* +50 */
    void *connection_status;            /* +54 */
    int (*pfnNetchan_Blocksize)(void *);  /* +58 */
    sizebuf_t message;                  /* +5C */
    byte message_buf[MAX_MSGLEN];       /* +70 */
    int reliable_length;                /* +1008 */
    byte reliable_buf[MAX_MSGLEN];      /* +100C */
    w18_fragbufwaiting_t *waitlist[MAX_STREAMS];   /* +1FA4 */
    int reliable_fragment[MAX_STREAMS]; /* +1FAC */
    unsigned reliable_fragid[MAX_STREAMS];   /* +1FB4 */
    w18_fragbuf_t *fragbufs[MAX_STREAMS];    /* +1FBC */
    int fragbufcount[MAX_STREAMS];      /* +1FC4 */
    short frag_startpos[MAX_STREAMS];   /* +1FCC */
    short frag_length[MAX_STREAMS];     /* +1FD0 */
    w18_fragbuf_t *incomingbufs[MAX_STREAMS];   /* +1FD4 */
    int incomingready[MAX_STREAMS];     /* +1FDC */
    char incomingfilename[260];         /* +1FE4 */
    void *tempbuffer;                   /* +20E8 */
    int tempbuffersize;                 /* +20EC */
    w23_flow_t flow[2];                 /* +20F0 FLOW_OUTGOING, +2308 FLOW_INCOMING */
} w23_netchan_t;
_Static_assert(sizeof(w23_netchan_t) == 0x2520, "w23_netchan_t");
_Static_assert(__builtin_offsetof(w23_netchan_t, reliable_length) == 0x1008, "reliable_length");
_Static_assert(__builtin_offsetof(w23_netchan_t, incomingfilename) == 0x1FE4, "incomingfilename");
#define FLOW_OUTGOING 0
#define FLOW_INCOMING 1
#define FLOW_INTERVAL 0.1
#define FLOW_AVG (2.0 / 3.0)
#define FSB_OVERFLOWED 2
#define CLIENT_T_SIZE 0x5010
#define CLIENT_NETCHAN 0x20

GLOBAL(cvar_t, net_showpackets);            /* 378698 */
GLOBAL(cvar_t, net_showdrop);               /* 3786AC */
GLOBAL(int, cls_demoplayback);              /* 785458 */
GLOBAL(int, cls_td_unk[2]);                 /* 785788 */
GLOBAL(int, net_drop);                      /* 6CA720 */
GLOBAL(double, cl_time);                    /* 74A290 */
GLOBAL(double, sv_time);                    /* 5EF7D0 */
GLOBAL(byte *, svs_clients);                /* 636CE4 */
GLOBAL(int, svs_maxclients);                /* 636CE8 */
typedef int (*w23_processincomingnet_t)(void *chan, sizebuf_t *msg);
GLOBAL(w23_processincomingnet_t, g_modfuncs_m_pfnProcessIncomingNet);   /* 43EB44 */
/* redeclared after w23_test_redirect.h (the test build renames them to w23o_*) */
int sprintf(char *buf, const char *fmt, ...);
void Con_Printf(const char *fmt, ...);      /* 040790 */
void *malloc(unsigned int n);               /* 22D86A */
void free(void *p);                         /* 22C609 */
int NET_CompareAdr(netadr_t a, netadr_t b); /* 06B3C0 */
char *NET_AdrToString(netadr_t a);          /* 06B520 */
int MSG_ReadLong(void);                     /* 03E9F0 */
void *SZ_GetSpace(sizebuf_t *buf, int length);   /* 03ECE0 */
void Netchan_CheckForCompletion(void *chan, int stream, int intotalbuffers);   /* 06A1D0 */
int Netchan_Validate(int *frag_message, unsigned *fragid, int *frag_offset, int *frag_length);   /* 06A240 (stack, eax, edx, ecx) */
w18_fragbuf_t *Netchan_FindBufferById(w18_fragbuf_t **pplist, int id, int allocate);   /* 06A160 (ebx, esi, stack) */
void Cbuf_AddText(const char *text);        /* 03B970 (edi = text) */
int MSG_ReadShort(void);                    /* 03E960 */
void COM_UnMunge2(byte *data, int len, int seq);   /* 040330 (eax = len) */
void Q_memcpy(void *dest, const void *src, int count);   /* 03DAA0 (eax, ecx, edx) */
void Netchan_UpdateFlow(void *chan);        /* 069770 */
#endif
