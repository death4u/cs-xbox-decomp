/* cl_w18.h - the client frame (agent w18): CL_ReadPackets, CL_Move and their helpers.  Builds on w15's cl_w15.h. */
#ifndef CL_W18_H
#define CL_W18_H
#include "cl_w15.h"
#include "w18_test_redirect.h"   /* last: undoes earlier redirects of the functions w18 defines */

void Con_Printf(const char *fmt, ...);      /* 040790 */
GLOBAL(double, cl_oldtime);                 /* 74A298 */
GLOBAL(double, host_frametime);             /* 6CE0E0 */
GLOBAL(float, cls_netchan_last_received);   /* 781304 cls.netchan.last_received */
GLOBAL(char, cls_netchan_incomingfilename[260]);   /* 7832CC */
GLOBAL(cvar_t, cl_timeout);                 /* 371A3C */
GLOBAL(cvar_t, cl_shownet);                 /* 371A50 */
int CL_GetDemoMessage(void);                /* 022940 (w5) */
int NET_GetPacket(int sock);                /* 06C7C0 */
void CL_ConnectionlessPacket(void);         /* 027CE0 (w15) */
int NET_CompareAdr(netadr_t a, netadr_t b); /* 06B3C0 */
char *NET_AdrToString(netadr_t a);          /* 06B520 */
int Netchan_Process(void *chan);            /* 06A2C0 */
int Netchan_IncomingReady(void *chan);      /* 06B190 (ecx = chan) */
int Netchan_CopyNormalFragments(void *chan);   /* 06AD60 */
int Netchan_CopyFileFragments(void *chan);  /* 06AE40 */
void Netchan_UpdateProgress(void *chan);    /* 06B1B0 (edi = chan) */
void CL_ParseServerMessage(int normal_message);   /* 030260 */
void CL_ProcessFile(int successful_download, const char *filename);   /* 0285F0 */
void CL_25BF0(void);                        /* 025BF0 */

/* net_chan.c: netchan_t by offset (cls.netchan 7812E8; a server client's at client_t +20) */
typedef struct w18_fragbuf_s {
    struct w18_fragbuf_s *next;             /* +00 */
    int bufferid;                           /* +04 (low 16 bits: the count of the set, high 16: its number) */
    const char *frag_message_buffername;    /* +08 frag_message (sizebuf_t) */
    short frag_message_flags;               /* +0C */
    byte *frag_message_data;                /* +10 */
    int frag_message_maxsize;               /* +14 */
    int frag_message_cursize;               /* +18 */
    byte frag_message_buf[0x518];           /* +1C */
    byte _x534[0x648 - 0x534];              /* isfile, isbuffer, foffset, size, filename ... */
} w18_fragbuf_t;
_Static_assert(sizeof(w18_fragbuf_t) == 0x648, "w18_fragbuf_t");
typedef struct w18_fragbufwaiting_s {
    struct w18_fragbufwaiting_s *next;      /* +00 */
    int fragbufcount;                       /* +04 */
    w18_fragbuf_t *fragbufs;                /* +08 */
} w18_fragbufwaiting_t;
#define FRAG_GETID(id) ((unsigned short)((unsigned)(id) >> 16))
#define NETCHAN_WAITLIST(chan)      ((w18_fragbufwaiting_t **)((byte *)(chan) + 0x1FA4))   /* [2] */
#define NETCHAN_FRAGBUFS(chan)      ((w18_fragbuf_t **)((byte *)(chan) + 0x1FBC))   /* [2] */
#define NETCHAN_FRAGBUFCOUNT(chan)  ((int *)((byte *)(chan) + 0x1FC4))             /* [2] */
#define NETCHAN_INCOMINGBUFS(chan)  ((w18_fragbuf_t **)((byte *)(chan) + 0x1FD4))   /* [2] */
#define NETCHAN_INCOMINGREADY(chan) ((int *)((byte *)(chan) + 0x1FDC))             /* [2] */
#define FRAG_FILE_STREAM 1
void *malloc(unsigned int n);               /* 22D86A */
void *SZ_GetSpace(sizebuf_t *buf, int length);   /* 03ECE0 */
/* Q_memcpy (03DAA0) as the compiler inlines it: dwords when everything is 4-aligned, else bytes */
static inline void Q_memcpyInline(void *dest, const void *src, int count)
{
    int i;
    if ((((unsigned)dest | (unsigned)src | (unsigned)count) & 3) == 0) {
        for (i = 0; i < count >> 2; i++)
            ((int *)dest)[i] = ((const int *)src)[i];
    } else {
        for (i = 0; i < count; i++)
            ((byte *)dest)[i] = ((const byte *)src)[i];
    }
}
void Cbuf_AddText(const char *text);        /* 03B970 (edi = text) */
GLOBAL(cvar_t, net_chokeloop);              /* 3786D4 */
#define NETCHAN_REMOTE_TYPE(chan)   (*(int *)((byte *)(chan) + 4))
#define NETCHAN_CLEARTIME(chan)     (*(double *)((byte *)(chan) + 0x30))
int Netchan_CanPacket(void *chan);          /* 069730 (ecx = chan) */
void Netchan_CheckForCompletion(void *chan, int stream, int intotalbuffers);   /* 06A1D0 */
int Netchan_Validate(int *frag_message, unsigned *fragid, int *frag_offset, int *frag_length);   /* 06A240 (stack, eax, edx, ecx) */
void Netchan_FragSend(void *chan);          /* 06A880 (eax = chan) */
void Netchan_AddBufferToList(w18_fragbuf_t **pplist, w18_fragbuf_t *pbuf);   /* 06A8D0 (ecx, edx) */
void Netchan_FlushIncoming(void *chan, int stream);   /* 06AD10 (ebx = chan, edi = stream) */
w18_fragbuf_t *Netchan_FindBufferById(w18_fragbuf_t **pplist, int id, int allocate);   /* 06A160 (ebx, esi, stack) */
GLOBAL(cvar_t, scr_downloading);            /* 3776D0 */
GLOBAL(cvar_t, net_drawslider);             /* 3786C0 */
GLOBAL(char, gDownloadFile[256]);           /* 6CA620 */

/* net_api.c: the outstanding NetAPI requests */
typedef struct w18_net_response_s {
    int error, context, type;
    netadr_t remote_address;                /* +0C */
    double_a4 ping;                           /* +20 */
    void *response;                         /* +28 */
} w18_net_response_t;
typedef struct w18_net_request_s {
    struct w18_net_request_s *next;         /* +00 */
    int context, request;                   /* +04, +08 */
    int _x0C;
    double timesent;                        /* +10 */
    double timeout;                         /* +18 */
    netadr_t remote_address;                /* +20 */
    void (*response)(w18_net_response_t *r);  /* +34 */
} w18_net_request_t;
GLOBAL(w18_net_request_t *, g_netapi_requests);   /* 551E0C */
void NetAPI_TimeoutRequest(w18_net_request_t *p);  /* 067DA0 */
void NetAPI_CheckTimeouts(void);            /* 067E60 */
void free(void *p);                         /* 22C609 */

/* net_ws.c: address helpers */
typedef struct { short sin_family; unsigned short sin_port; unsigned int sin_addr; char sin_zero[8]; } w18_sockaddr_in;
#define NA_LOOPBACK 1
#define NA_BROADCAST 2
#define NA_IP 3
void NetadrToSockadr(const netadr_t *a, w18_sockaddr_in *s);   /* 06B370 (ecx = a, eax = s) */
int NET_CompareClassBAdr(netadr_t a, netadr_t b);  /* 06B430 */
int NET_IsReservedAdr(netadr_t a);          /* 06B470 */
int NET_CompareBaseAdr(netadr_t a, netadr_t b);    /* 06B4C0 */
void CL_Disconnect(void);                   /* 028F20 */
void CL_ReadPackets(void);                  /* 028A40 */
#endif
