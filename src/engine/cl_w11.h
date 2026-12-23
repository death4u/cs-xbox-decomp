/* cl_w11.h - client engine (cl_ents.c / cl_main.c of the Xbox engine, 0x023400-0x02BA10), agent w11.
 * Builds on w5's layouts (cl_ents_w5.h: entity_state_t is 0xFB bytes, packed; cl_entity_t offsets). */
#ifndef CL_W11_H
#define CL_W11_H
#include "w11_test_redirect.h"
#include "cl_ents_w5.h"

typedef int qboolean;
void *memcpy(void *dst, const void *src, size_t n);
typedef unsigned char byte;

/* the bit reader (bf_read_t of GoldSrc, 42FFF8) */
typedef struct {
    int nMsgReadCount;                    /* 42FFF8: msg_readcount */
    sizebuf_t *pbuf;                      /* 42FFFC */
    int nBitFieldReadStartByte;           /* 430000 */
    int nBytesRead;                       /* 430004 */
    int nCurInputBit;                     /* 430008 */
    byte *pInByte;                        /* 43000C */
} bf_read_t;
GLOBAL(bf_read_t, bfread);                /* 42FFF8 */
GLOBAL(int, msg_readcount);               /* 748404: byte reader position */
GLOBAL(int, msg_badread);                 /* 748524 */

/* con_nprint_t (hlsdk cdll_int.h) */
typedef struct { int index; float time_to_live; float color[3]; } con_nprint_t;

/* frame_t (Xbox: 0x1B60 bytes, cl.frames[] at 74A2A0; only what the code reaches is named) */
typedef struct {
    int num_entities;                     /* +00 */
    byte flags[32];                       /* +04 */
    byte *entities;                       /* +24: entity_state_t[num_entities] (0xFB each) */
} packet_entities_t;
#define FRAME_SIZE 0x1B60
#define FRAME_INVALID 0x10                /* int */
#define FRAME_PLAYERSTATE 0x18            /* entity_state_t[] */
#define FRAME_TIME 0x10C8                 /* double */
#define FRAME_CLIENTDATA 0x10D0           /* clientdata_t */
#define FRAME_PACKET_ENTITIES 0x1B20      /* packet_entities_t */
GLOBAL(byte, cl_frames[]);                /* 74A2A0 */
GLOBAL(int, cl_validsequence);            /* 74A05C */
GLOBAL(int, cl_parsecount);               /* 74A060 */
GLOBAL(int, cl_parsecountmod);            /* 74A064 */
GLOBAL(double, cl_mtime0);                /* 74A280: cl.mtime[0] */
GLOBAL(int, cl_maxclients);               /* 778A5C */
GLOBAL(int, cl_instanced_baseline_number);/* 77F7BC */
GLOBAL(int, cl_playernum);                /* 771224 */
GLOBAL(byte *, cl_entities);              /* 551890: cl_entity_t[] (0x74C each) */
#define CL_ENTITY_SIZE 0x74C
#define FRAME(i) (cl_frames + (i) * FRAME_SIZE)

/* the client dll's interface (cldll_func_t, 7D6CB0..) */
typedef void (*pfnTxferLocalOverrides_t)(void *state, const void *client);
typedef void (*pfnProcessPlayerState_t)(void *dst, const void *src);
GLOBAL(pfnTxferLocalOverrides_t, cl_funcs_pTxferLocalOverrides); /* 7D6D0C */
GLOBAL(pfnProcessPlayerState_t, cl_funcs_pProcessPlayerState);       /* 7D6D10 */
GLOBAL(int, g_inDemoStopCallback);        /* 7D6D4C: set while a client dll callback runs */

/* delta.c */
typedef struct delta_s delta_t;
delta_t **DELTA_LookupRegistration(const char *name);  /* 046070 (ecx = name) */
int DELTA_ParseDelta(byte *from, byte *to, delta_t *pFields); /* 0448F0 */
/* bit reading (common.c) */
void MSG_StartBitReading(sizebuf_t *buf); /* 03E480 (eax = buf) */
int MSG_ReadBits(int numbits);            /* 03E560 (eax = numbits) */
int MSG_PeekBits(int numbits);            /* 03E670 */
void Con_NXPrintf(con_nprint_t *info, const char *fmt, ...); /* 040CE0 */

/* copies the bits (the original moves vectors with integer moves) */
typedef struct { int v[3]; } vec3_bits_t;
#define VectorCopy(a, b) (*(vec3_bits_t *)(b) = *(const vec3_bits_t *)(a))
typedef struct { float animtime; vec3_t origin; vec3_t angles; } position_history_t;
#define ENT_LATCHED_PREVORIGIN 0x694       /* cl_entity_t.latched.prevorigin */
#define ENT_LATCHED_PREVANGLES 0x6A0
GLOBAL(int, cl_packetEntityStates);       /* 551884: entity states allocated for packets */
GLOBAL(cvar_t, ex_interp);                /* 371938 */
GLOBAL(cvar_t, ex_extrapmax);             /* 37194C */
GLOBAL(cvar_t, r_bmodelinterp);           /* 37726C */
GLOBAL(double, cl_time);                  /* 74A290 */
GLOBAL(int, g_interpSkipActive);          /* 74A264 */
GLOBAL(int, g_interpSkipEntity);          /* 74A260: entity index not interpolated while g_interpSkipActive */
GLOBAL(vec3_t, vec3_origin);              /* 551DFC */
void R_ResetLatchedFull(byte *ent, int full); /* 092430 (ebx = ent, eax = full); w5's R_ResetLatched (092350) copies prevstate */
#define ES_MESSAGENUM 0x1C                /* int */
#define ENT_ISPLAYER 0x004
void CL_ProcessEntityUpdate(void *ent);   /* 023260 (esi = ent), w5 */
void CL_CheckPredictionError(void);       /* 0323B0 */
void CL_ProcessPacket(byte *frame);
void CL_ClearPacket(packet_entities_t *pack);
int CL_FindInterpolationUpdates(byte *ent, float targettime, position_history_t **ph0, position_history_t **ph1, int *ph0index);
int CL_InterpolateModel(byte *ent);
void CL_ResetLatchedState(int pnum, packet_entities_t *pack, byte *ent);
void CL_ResetPositions(byte *ent);
int CL_ParseDeltaHeader(int *numbase, qboolean *remove, qboolean *custom, qboolean *newbl, int *newblindex, qboolean full, int *offset);
void CL_FlushEntityPacket(qboolean needbitreading);
#endif
