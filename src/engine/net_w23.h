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
#define FSB_ALLOWOVERFLOW 1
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
void Netchan_UnlinkFragment(w18_fragbuf_t *buf, w18_fragbuf_t **list);   /* 069390 (edx, ecx) */
void NET_SendPacket(int sock, int length, void *data, netadr_t to);   /* 06CC70 (ebx = sock, ecx = data) */
void Netchan_OutOfBand(int sock, netadr_t adr, int length, byte *data);   /* 0693F0 (ebx = sock, esi = length) */
void Netchan_OutOfBandPrint(int sock, netadr_t adr, const char *format, ...);   /* 0694C0 */
int vsnprintf(char *buf, unsigned int n, const char *fmt, __builtin_va_list ap);   /* 22CDC6 */
GLOBAL(char, sz_netchan_message[17]);       /* 332DCC "netchan->message" (the original's string: tests compare the pointer) */
GLOBAL(char, oob_string[8192]);             /* 43EBB0 Netchan_OutOfBandPrint's buffer */
void Netchan_ClearFragments(void *chan);    /* 069540 (ecx = chan) */
void Netchan_Clear(void *chan);             /* 069630 (esi = chan) */
void Netchan_Setup(void *chan, int socketnumber, netadr_t adr, int player_slot, void *connection_status,
                   int (*pfnNetchan_Blocksize)(void *));   /* 0696A0 (ebx = chan) */

/* net_api.c */
typedef struct {
    int connected;                          /* +00 */
    netadr_t local_address;                 /* +04 */
    netadr_t remote_address;                /* +18 */
    int packet_loss;                        /* +2C */
    double latency;                         /* +30 */
    double connection_time;                 /* +38 */
    double rate;                            /* +40 */
} w23_net_status_t;
GLOBAL(w18_net_request_t *, g_netapi_responses);   /* 551E10 */
GLOBAL(int, net_old_config);                /* 448ABC NET_Config's old_config */
GLOBAL(int, net_first_config);              /* 378854 NET_Config's bFirst */
GLOBAL(int, net_configured);                /* 551E6C */
GLOBAL(int, noip);                          /* 551E1C */
GLOBAL(netadr_t, net_local_adr);            /* 6CA600 */
GLOBAL(float, cl_packet_loss);              /* 785618 */
GLOBAL(float, cl_latency);                  /* 3719BC (the value of the cl_latency cvar) */
GLOBAL(cvar_t, rate_cvar);                  /* 371C1C "rate" */
extern int cls_state;                       /* 7812E0 */
int NET_StringToAdr(const char *s, netadr_t *a);   /* 06B7F0 (ecx = s) */
void NET_OpenIP(void);                      /* 06CFD0 */
void NET_GetLocalAddress(void);             /* 06D150 */
void NetAPI_RemoveRequest(w18_net_request_t *req);   /* 067E20 (ebx = req) */
void NetAPI_Status(w23_net_status_t *status);

/* Netchan_Transmit */
#define MAX_RELIABLE_PAYLOAD 1200
#define MAX_ROUTEABLE_PACKET 1304
/* fragbuf_t beyond frag_message (w18_fragbuf_t keeps them in _x534) */
#define FRAGBUF_ISFILE(p)   (*(int *)((byte *)(p) + 0x534))
#define FRAGBUF_ISBUFFER(p) (*(int *)((byte *)(p) + 0x538))
#define FRAGBUF_FILENAME(p) ((char *)(p) + 0x53C)
#define FRAGBUF_FOFFSET(p)  (*(int *)((byte *)(p) + 0x640))
#define FRAGBUF_SIZE(p)     (*(int *)((byte *)(p) + 0x644))
typedef void (*w23_processoutgoingnet_t)(void *chan, sizebuf_t *msg);
GLOBAL(w23_processoutgoingnet_t, g_modfuncs_m_pfnProcessOutgoingNet);   /* 43EB40 */
GLOBAL(int, netchan_forcesend);             /* 3799CC: set while the server sends an empty datagram */
GLOBAL(int, sv_active);                     /* 5EF7C0 */
GLOBAL(cvar_t, sv_lan);                     /* 3797B8 */
GLOBAL(cvar_t, sv_lan_rate);                /* 3797CC */
void COM_Munge2(byte *data, int len, int seq);   /* 040240 (eax = len) */
void Netchan_FragSend(void *chan);          /* 06A880 (eax = chan) */
void Netchan_CreateFragments_(void *chan, sizebuf_t *msg);   /* 06A910 */
void Netchan_Transmit(void *chan, int length, byte *data);   /* 0698D0 */
GLOBAL(char, sz_frag_buffer_allocd[20]);   /* 332C10 "Frag Buffer Alloc'd" */
void Netchan_CreateFragments(int server, void *chan, sizebuf_t *msg);   /* 06AA90 (esi = chan) */
void Netchan_CreateFileFragmentsFromBuffer(void *chan, const char *filename, byte *pbuf, int size);   /* 06AAC0 (eax = size) */
char *MSG_ReadString(void);                 /* 03EA90 */
char *strstr(const char *s, const char *find);   /* 22BE70 */
void COM_CreatePath(const char *path);      /* 03F450 (edi = path) */
void COM_WriteFile(const char *filename, void *data, int len);   /* 03F340 */
void *Mem_ZeroMalloc(int size);             /* 0C9170 (eax = size) */
void Netchan_FlushIncoming(void *chan, int stream);   /* 06AD10 (ebx = chan, edi = stream) */
int Netchan_CopyFileFragments(void *chan);  /* 06AE40 */

/* net_ws.c */
#define MAX_LOOPBACK 4
typedef struct { byte data[0xFC8]; int datalen; } w23_loopmsg_t;          /* 0xFCC */
typedef struct { w23_loopmsg_t msgs[MAX_LOOPBACK]; int get, send; } w23_loopback_t;   /* 0x3F38 */
_Static_assert(sizeof(w23_loopback_t) == 0x3F38, "w23_loopback_t");
typedef struct w23_net_messages_s {
    struct w23_net_messages_s *next;        /* +00 */
    int preallocated;                       /* +04 */
    byte *buffer;                           /* +08 */
    netadr_t from;                          /* +0C */
    int buffersize;                         /* +20 */
} w23_net_messages_t;
GLOBAL(w23_loopback_t, loopbacks[2]);       /* 440C00 */
GLOBAL(netadr_t, in_from);                  /* 6BA5A0 */
GLOBAL(sizebuf_t, in_message);              /* 6A95A0 */
GLOBAL(w23_net_messages_t *, net_messages[3]);   /* 551E58 */
GLOBAL(w23_net_messages_t *, normalqueue);   /* 551E64 (w14: normalqueue) */
GLOBAL(int, ip_sockets[3]);                 /* 551E20 */
#define WSAEWOULDBLOCK 10035
#define WSAEADDRNOTAVAIL 10049
#define WSAENOBUFS 10055
#define WSAECONNRESET 10054
#define WSAECONNREFUSED 10061
void NET_AdjustLag(void);                   /* 06BD50 */
int NET_LagPacket(int newdata, int sock, netadr_t *from, sizebuf_t *data);   /* 06BF20 (ecx = sock, eax = data) */
int NET_QueuePacket(int sock);              /* 06C340 */
int NET_SendLong(int sock, int s, const void *buf, int len, int flags, const void *to, int tolen);   /* 06CAB0 (ecx = sock, edx = buf) */
const char *NET_ErrorString(int code);      /* 06B8B0 (eax = code) */
void Sys_Error(const char *fmt, ...);       /* 0AC090 */
int NET_GetLoopPacket(int sock, netadr_t *from, sizebuf_t *msg);   /* 06BAF0 (ecx, ebx, edi) */
void NET_SendLoopPacket(int sock, int length, void *data, netadr_t to);   /* 06BBA0 (eax = sock, edi = length) */
#include "../platform/xapi/xapi.h"
void NetadrToSockadr(const netadr_t *a, w18_sockaddr_in *s);   /* 06B370 (ecx = a, eax = s) */
#endif
