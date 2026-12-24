/* netchan_c2.h - network addresses, channels and messages (GoldSrc net.h, netchan.c, common.c's sizebuf_t functions).  sizebuf_t is
 * sv_game_w6.h's: include server_c2.h or sv_game_w6.h first. */
#ifndef NETCHAN_C2_H
#define NETCHAN_C2_H
typedef double __attribute__((aligned(8))) double_a8;   /* MSVC aligns doubles to 8 (so does ARM), gcc -m32 to 4 */
enum { NA_UNUSED, NA_LOOPBACK, NA_BROADCAST, NA_IP };       /* netadrtype_t */
enum { NS_CLIENT, NS_SERVER, NS_MULTICAST };                /* netsrc_t */
#ifndef CL_W11_H
typedef struct netadr_s { int type; byte ip[4]; byte ipx[10]; unsigned short port; } netadr_t;
#endif
_Static_assert(sizeof(netadr_t) == 0x14, "netadr_t");

typedef struct { int size, _pad; double_a8 time; } flowstats_t;
typedef struct { flowstats_t stats[32]; int current; double_a8 nextcompute; float kbytespersec, avgkbytespersec; } flow_t;
_Static_assert(sizeof(flow_t) == 0x218, "flow_t");
typedef struct fragbuf_s fragbuf_t;
typedef struct fragbufwaiting_s fragbufwaiting_t;
enum { FRAG_NORMAL_STREAM, FRAG_FILE_STREAM, MAX_STREAMS };
typedef struct netchan_s {
    int sock;                       /* 0000: NS_ */
    netadr_t remote_address;        /* 0004 */
    int player_slot;
    float last_received;            /* 001C */
    float connect_time;             /* 0020 */
    double_a8 rate, cleartime;         /* 0028 */
    int incoming_sequence, incoming_acknowledged, incoming_reliable_acknowledged, incoming_reliable_sequence;  /* 0038 */
    int outgoing_sequence, reliable_sequence, last_reliable_sequence;   /* 0048 */
    void *connection_status;        /* 0054 */
    int (*pfnNetchan_Blocksize)(void *connection_status);
    sizebuf_t message;              /* 005C */
    byte message_buf[3990];
    int reliable_length;            /* 1008 */
    byte reliable_buf[3990];
    fragbufwaiting_t *waitlist[MAX_STREAMS];        /* 1FA4 */
    int reliable_fragment[MAX_STREAMS];
    unsigned int reliable_fragid[MAX_STREAMS];
    fragbuf_t *fragbufs[MAX_STREAMS];               /* 1FBC */
    int fragbufcount[MAX_STREAMS];
    short frag_startpos[MAX_STREAMS], frag_length[MAX_STREAMS];
    fragbuf_t *incomingbufs[MAX_STREAMS];           /* 1FD4 */
    qboolean incomingready[MAX_STREAMS];            /* 1FDC */
    char incomingfilename[260];                     /* 1FE4 */
    void *tempbuffer;                               /* 20E8 */
    int tempbuffersize;
    flow_t flow[2];                                 /* 20F0 */
} netchan_t;
CHECKOFF(netchan_t, rate, 0x28); CHECKOFF(netchan_t, message, 0x5C); CHECKOFF(netchan_t, fragbufs, 0x1FBC);
CHECKOFF(netchan_t, incomingready, 0x1FDC); CHECKOFF(netchan_t, tempbuffer, 0x20E8);
_Static_assert(sizeof(netchan_t) == 0x2520, "netchan_t");

GLOBAL(netadr_t, net_from);         /* 6BA5E0 */
GLOBAL(netadr_t, net_local_adr);    /* 6CA600 */
GLOBAL(sizebuf_t, net_message);     /* 6BA580 */
GLOBAL(int, msg_readcount);         /* 748404 */
GLOBAL(int, msg_badread);           /* 748524 */

/* bit writing (bf_write_t) */
typedef struct { int nCurOutputBit; byte *pOutByte; sizebuf_t *pbuf; } bf_write_t;
GLOBAL(bf_write_t, bfwrite);        /* 4319C0 */
void MSG_WriteBits(unsigned int data, int numbits);             /* 03E220 (eax, ecx) */
void MSG_WriteBitVec3Coord(const float *fa);                    /* 03E7F0 */
void MSG_EndBitWriting(void);                                   /* 03E1D0 */
#define MSG_WriteOneBit(bit) MSG_WriteBits(bit, 1)
static inline void MSG_StartBitWriting(sizebuf_t *buf) { bfwrite.nCurOutputBit = 0; bfwrite.pOutByte = buf->data + buf->cursize; bfwrite.pbuf = buf; }
static inline void MSG_EndBitWriting_inl(void)
{
    if (!(bfwrite.pbuf->flags & FSB_OVERFLOWED)) {
        *bfwrite.pOutByte &= 255 >> (8 - bfwrite.nCurOutputBit);
        SZ_GetSpace(bfwrite.pbuf, 1);
        bfwrite.nCurOutputBit = 0; bfwrite.pOutByte = 0; bfwrite.pbuf = 0;
    }
}

static inline void SZ_Clear_inl(sizebuf_t *buf) { buf->flags &= ~FSB_OVERFLOWED; buf->cursize = 0; }
static inline void MSG_WriteLong(sizebuf_t *sb, int c) { byte *buf = SZ_GetSpace(sb, 4); buf[0] = c; buf[1] = c >> 8; buf[2] = c >> 16; buf[3] = c >> 24; }
static inline void MSG_WriteFloat(sizebuf_t *sb, float f) { memcpy(SZ_GetSpace(sb, 4), &f, 4); }
static inline void MSG_WriteBuf(sizebuf_t *sb, const void *data, int n) { memcpy(SZ_GetSpace(sb, n), data, n); }   /* SZ_Write */

static inline void MSG_WriteHiresAngle(sizebuf_t *sb, float f) { MSG_WriteShort(sb, Q_ftol(f * (65536.0f / 360.0f)) & 0xFFFF); }
/* a string as bits, with its terminator */
static inline void MSG_WriteBitString(const char *s) { for (; *s; s++) MSG_WriteBits(*s, 8); MSG_WriteBits(0, 8); }
static inline void MSG_WriteBitData(const byte *src, int length) { for (; length > 0; length--) MSG_WriteBits(*src++, 8); }
int MSG_ReadByte(void);             /* 03E920 */
int MSG_ReadLong(void);             /* 03E9F0 */
char *MSG_ReadString(void);         /* 03EA90 */
char *MSG_ReadStringLine(void);     /* 03EB10 */

void Netchan_Clear(netchan_t *chan);                                        /* 069630 (esi) */
void Netchan_Setup(netchan_t *chan, int sock, netadr_t adr, int player_slot, void *connection_status, int (*pfnBlocksize)(void *));  /* 0696A0 (ebx = chan) */
void Netchan_Transmit(netchan_t *chan, int length, byte *data);             /* 0698D0 */
qboolean Netchan_Process(netchan_t *chan);                                  /* 06A2C0 */
void Netchan_FragSend(netchan_t *chan);                                     /* 06A880 (eax) */
void Netchan_CreateFragments_(netchan_t *chan, sizebuf_t *msg);             /* 06A910 */
qboolean Netchan_CopyNormalFragments(netchan_t *chan);                      /* 06AD60 */
qboolean Netchan_CopyFileFragments(netchan_t *chan);                        /* 06AE40 */
void Netchan_OutOfBandPrint(int sock, netadr_t adr, const char *fmt, ...);  /* 0694C0 */
qboolean NET_CompareAdr(netadr_t a, netadr_t b);                            /* 06B3C0 */
qboolean NET_CompareClassBAdr(netadr_t a, netadr_t b);                      /* 06B430 */
qboolean NET_IsReservedAdr(netadr_t a);                                     /* 06B470 */
qboolean NET_CompareBaseAdr(netadr_t a, netadr_t b);                        /* 06B4C0 */
char *NET_AdrToString(netadr_t a);                                          /* 06B520 */
char *NET_BaseAdrToString(netadr_t a);                                      /* 06B610 */
qboolean NET_GetPacket(int sock);                                           /* 06C7C0 */
void NET_SendPacket(int sock, int length, void *data, netadr_t to);         /* 06CC70 (ebx = sock, ecx = data) */
void NET_Config(qboolean multiplayer);                                      /* 06D380 (edi) */

/* Netchan_CreateFragments as the compiler inlines it: what waits in chan->message goes first */
static inline void Netchan_CreateFragments(netchan_t *chan, sizebuf_t *msg)
{
    if (chan->message.cursize > 0) {
        Netchan_CreateFragments_(chan, &chan->message);
        chan->message.cursize = 0;
    }
    Netchan_CreateFragments_(chan, msg);
}

/* NET_CompareBaseAdr / NET_CompareAdr as the compiler inlines them */
static inline qboolean NET_CompareBaseAdr_inl(const netadr_t *a, const netadr_t *b)
{
    if (a->type != b->type) return 0;
    if (a->type == NA_LOOPBACK) return 1;
    return a->type == NA_IP && a->ip[0] == b->ip[0] && a->ip[1] == b->ip[1] && a->ip[2] == b->ip[2] && a->ip[3] == b->ip[3];
}
static inline qboolean NET_CompareAdr_inl(const netadr_t *a, const netadr_t *b)
{
    if (a->type != b->type) return 0;
    if (a->type == NA_LOOPBACK) return 1;
    return a->type == NA_IP && a->ip[0] == b->ip[0] && a->ip[1] == b->ip[1] && a->ip[2] == b->ip[2] && a->ip[3] == b->ip[3] && a->port == b->port;
}
#endif
