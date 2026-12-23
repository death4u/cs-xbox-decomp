/* ev_w53.h - the server's event playback (sv_main.c EV_Playback, EV_PlayReliableEvent, EV_SV_Playback), agent w53.
 * client_t and edict_t are reached by offset here (client_t 0x5010 bytes, edict_t's entvars at +80). */
#ifndef EV_W53_H
#define EV_W53_H
#include "w53_test_redirect.h"
#include "engine_w4.h"

typedef struct {
    int flags;               /* +00 FEVENT_ORIGIN 1, FEVENT_ANGLES 2 */
    int entindex;            /* +04 */
    float origin[3];         /* +08 */
    float angles[3];         /* +14 */
    float velocity[3];       /* +20 */
    int ducking;             /* +2C */
    float fparam1, fparam2;  /* +30 */
    int iparam1, iparam2;    /* +38 */
    int bparam1, bparam2;    /* +40 */
} w53_event_args_t;          /* 0x48 */
typedef struct {
    unsigned short index;    /* +00 */
    short packet_index;      /* +02 */
    short entity_index;      /* +04 */
    float fire_time;         /* +08 */
    w53_event_args_t args;   /* +0C */
    int flags;               /* +54 */
} w53_event_info_t;          /* 0x58: client_t +359C, MAX_EVENT_QUEUE 64 */
typedef struct { const char *buffername; int flags; unsigned char *data; int maxsize; int cursize; } w53_sizebuf_t;
typedef struct { int nCurOutputBit; unsigned char *pOutByte; w53_sizebuf_t *pbuf; } w53_bfwrite_t;

#define FEV_NOTHOST 1
#define FEV_RELIABLE 2
#define FEV_GLOBAL 4
#define FEV_UPDATE 8
#define FEV_HOSTONLY 0x10
#define FEV_CLIENT 0x40
#define FL_DUCKING 0x4000
#define MAX_EVENT_QUEUE 64
#define MAX_EVENTS 256
#define CL_FAKECLIENT(cl) (*(int *)((cl) + 0x2548))
#define CL_EDICT(cl) (*(unsigned char **)((cl) + 0x4B9C))
#define CL_LW(cl) (*(int *)((cl) + 0x4EFC))
#define CL_EVENTS(cl) ((w53_event_info_t *)((cl) + 0x359C))
#define CL_NETCHAN(cl) ((cl) + 0x20)
#define CL_MESSAGE(cl) ((w53_sizebuf_t *)((cl) + 0x7C))
#define ED_ORIGIN(e) ((float *)((e) + 0x88))
#define ED_ANGLES(e) ((float *)((e) + 0xD0))
#define ED_FLAGS(e) (*(int *)((e) + 0x224))
#define ED_GROUPINFO(e) (*(int *)((e) + 0x2C0))

GLOBAL(w53_bfwrite_t, bfwrite);              /* 4319C0 */
GLOBAL(void *, g_peventdelta);               /* 551F1C */
GLOBAL(int, g_bClientDllCall);               /* 7D6D4C */
GLOBAL(float, vec3_origin[3]);               /* 551DFC */
GLOBAL(unsigned char *, svs_clients);        /* 636CE4 */
GLOBAL(int, svs_maxclients);                 /* 636CE8 */
GLOBAL(unsigned char *, host_client);        /* 6CDFEC */
GLOBAL(int, sv_groupop);                     /* 551ECC */
GLOBAL(unsigned char, sv_event_precache[MAX_EVENTS][16]);   /* 620B10: event_t {index, filename, filesize, pszScript} */

void *SZ_GetSpace(void *buf, int length);   /* 03ECE0 */
void MSG_WriteBits(unsigned int data, int numbits);   /* 03E220 (eax = data, ecx = numbits) */
void MSG_EndBitWriting(void *msg);          /* 03E1D0 */
void DELTA_WriteDelta(const void *from, const void *to, int force, void *pFields, void (*callback)(void));   /* 044840 (esi = pFields, eax = callback) */
void Netchan_CreateFragments_(void *chan, void *msg);   /* 06A910 */
void Q_memset(void *dest, int fill, int count);   /* 03DA50 (edx, eax, ecx) */
void Q_memcpy(void *dest, const void *src, int count);   /* 03DAA0 (eax, ecx, edx) */
int VectorCompare(const float *v1, const float *v2);   /* 0677D0 (eax, ecx) */
int NUM_FOR_EDICT(const void *e);           /* 07BA60 (ecx = e) */
int SV_PointLeafnum(const float *p);        /* 09D170 (esi = p) */
int SV_ValidClientMulticast(void *client, int soundLeaf, int to);   /* 096280 (eax = soundLeaf, edx = to) */
void CLIENT_PlaybackEvent(int flags, const void *pInvoker, unsigned short eventindex, float delay, float *origin,
                          float *angles, float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2);   /* 1A74B0 */
void Host_Error(const char *fmt, ...);      /* 05BD30 */

void EV_PlayReliableEvent(unsigned char *cl, int entindex, unsigned short eventindex, float delay, w53_event_args_t *pargs);
void EV_Playback(int flags, unsigned char *pInvoker, unsigned short eventindex, float delay, float *origin, float *angles,
                 float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2);
void EV_SV_Playback(int flags, int clientindex, unsigned short eventindex, float delay, float *origin, float *angles,
                    float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2);
#endif
