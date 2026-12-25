/* cl_w11.h - client engine (cl_ents.c / cl_main.c of the Xbox engine, 0x023400-0x02BA10), agent w11.
 * Builds on w5's layouts (cl_ents_w5.h: entity_state_t is 0xFB bytes, packed; cl_entity_t offsets). */
#ifndef CL_W11_H
#define CL_W11_H
#include "w11_test_redirect.h"
#include "cl_ents_w5.h"
GLOBAL(sizebuf_t, net_message);           /* 6BA580 */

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
/* MSG_EndBitReading as the compiler inlines it (the function, 03E4D0, also checks for overruns) */
static inline void MSG_EndBitReadingInline(sizebuf_t *buf)
{
    if (bfread.nMsgReadCount > buf->cursize)
        msg_badread = 1;
    msg_readcount = bfread.nMsgReadCount;
    bfread.nBitFieldReadStartByte = 0;
    bfread.nCurInputBit = 0;
    bfread.nBytesRead = 0;
    bfread.pInByte = 0;
    bfread.pbuf = 0;
}
void Con_NXPrintf(con_nprint_t *info, const char *fmt, ...); /* 040CE0 */

/* copies the bits (the original moves vectors with integer moves) */
typedef struct __attribute__((packed)) { int v[3]; } vec3_bits_t;   /* (packed: the vectors may be 1-aligned, mathlib.h ufloat) */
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
/* cls.netchan sequence numbers (781320, named by w4) */
GLOBAL(int, cls_netchan_sequences[7]);
#define cls_incoming_sequence cls_netchan_sequences[0]
#define cls_incoming_acknowledged cls_netchan_sequences[1]
GLOBAL(int, cl_update_backup);            /* 371CF0: CL_UPDATE_BACKUP (a variable on the Xbox) */
GLOBAL(int, cl_update_mask);              /* 371CF4 */
GLOBAL(int, cls_spectator);               /* 78578C */
GLOBAL(char, cls_physinfo[256]);          /* 785650 */
GLOBAL(int, cl_last_incoming_sequence);   /* 3AE3CC (static of CL_ParseClientdata) */
GLOBAL(int, cl_last_command_ack);         /* 3AE3C8 (static of CL_ParseClientdata; -1 at first) */
GLOBAL(double, cl_parsecounttime);        /* 7492C0 */
GLOBAL(float, cl_latency);                /* 3719BC */
GLOBAL(float, cl_minlatency);             /* 785614: the lowest latency seen, creeping up 1 ms a packet */
GLOBAL(int, cl_stats_health);             /* 74A068 */
GLOBAL(int, cl_weapons);                  /* 74A0E8 */
GLOBAL(float, cl_maxspeed);               /* 74A270 */
GLOBAL(int, cl_pushmsec);                 /* 74A274 */
extern double realtime;                   /* 6CE040 */
/* usercmd history: cl.commands[] (0x4C each) */
#define CMD_SIZE 0x4C
GLOBAL(byte, cl_commands[]);              /* 765890 */
#define CMD_SENTTIME 0x44                 /* float */
#define CMD_RECEIVEDTIME 0x48             /* float */
/* the predicted frames (0xB4C each: playerstate (0xFC), clientdata (0x1D0), weapon_data_t[32]) */
GLOBAL(byte, cl_predicted_frames[]);      /* 765D60 */
#define PFRAME_SIZE 0xB4C
#define FRAME_WEAPONDATA 0x12A0           /* weapon_data_t[32] (0x44 each) */
#define CD_SIZE 0x1D0                     /* clientdata_t */
#define WD_SIZE 0x44
#define CD_HEALTH 0x40
#define CD_WEAPONS 0x48
#define CD_MAXSPEED 0x5C
#define CD_PUSHMSEC 0x84
#define CD_PHYSINFO 0x8C
/* the spectator's dummy prediction data */
GLOBAL(byte, cl_spec_playerstate[]);      /* 748740 */
GLOBAL(byte, cl_spec_clientdata[]);       /* 74883C */
GLOBAL(byte, cl_spec_weapondata[]);       /* 748A0C */
typedef void (*pfnTxferPredictionData_t)(void *ps, const void *pps, void *pcd, const void *ppcd, void *wd, const void *pwd);
GLOBAL(pfnTxferPredictionData_t, cl_funcs_pTxferPredictionData); /* 7D6D14 */
void CL_CheckLatencyTimeout(float latency); /* 0E9660 */
void CL_ParseClientdata(void);
GLOBAL(int, cls_signon);                  /* 784800 */
GLOBAL(sizebuf_t, cls_netchan_message);   /* 781344: cls.netchan.message */
GLOBAL(int, cls_demowaiting);             /* 785474 */
GLOBAL(int, cls_td_unk[2]);               /* 785788 (w5's name): [0] set: a full update does not flag its entities */
GLOBAL(int, cl_max_edicts);               /* 749D40 */
GLOBAL(int, cl_num_entities);             /* 778A70 */
GLOBAL(int, cl_packetEntityStatesMax);    /* 551888 */
GLOBAL(byte, cl_instanced_baseline[]);    /* 77B8FC: entity_state_t[] */
#define ES_ENTITYTYPE 0x04                /* byte: 1 normal, 2 custom (beam) */
#define MAX_PACKET_ENTITIES 256
#define clc_stringcmd 3
void CL_SignonReply(void);                /* 029F20 */
byte *CL_EntityNum(int num);              /* 02C270 (esi = num) */
void R_KillDeadBeams(int deadEntity);     /* 087970 */
void *SZ_GetSpace(sizebuf_t *buf, int length); /* 03ECE0 */
void MSG_WriteString(sizebuf_t *sb, const char *s); /* 03E030 (ecx = sb, esi = s) */
void Con_Printf(const char *fmt, ...);    /* 040790 */
void *malloc(size_t n);
void free(void *p);
/* MSG_ReadShort / MSG_ReadByte as the compiler inlines them */
static inline int MSG_ReadShortInline(void)
{
    int c;
    if (msg_readcount + 2 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    c = (short)(net_message.data[msg_readcount] + (net_message.data[msg_readcount + 1] << 8));
    msg_readcount += 2;
    return c;
}
static inline int MSG_ReadByteInline(void)
{
    int c;
    if (msg_readcount + 1 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    c = net_message.data[msg_readcount];
    msg_readcount++;
    return c;
}
void CL_ParsePacketEntities(qboolean delta, int *playerbits);
void CL_ClearPacket(packet_entities_t *pack);
int CL_FindInterpolationUpdates(byte *ent, float targettime, position_history_t **ph0, position_history_t **ph1, int *ph0index);
int CL_InterpolateModel(byte *ent);
void CL_ResetLatchedState(int pnum, packet_entities_t *pack, byte *ent);
void CL_ResetPositions(byte *ent);
void CL_ClampInterpolationFraction(float *frac);
void CL_GetInterpolatedPosition(byte *ent, float targettime, float *origin, float *angles);
void CL_ComputePlayerOrigin(byte *ent);
extern int cls_state;                     /* 7812E0 */
GLOBAL(cvar_t, fs_startup_timings);       /* 371CD0 */
double Sys_FloatTime(void);               /* 0AC240 */
GLOBAL(int, cl_fade_maxalpha);            /* 785630 */
GLOBAL(int, cl_fade_alpha);               /* 785634 */
GLOBAL(double, cl_fade_start);            /* 785638 */
GLOBAL(int, cl_fade_in);                  /* 785640 */
GLOBAL(int, cl_fade_hold);                /* 785644 */
GLOBAL(int, cl_fade_out);                 /* 785648 */
void CL_SignonComplete(void);
void CL_UpdateFade(void);
int CL_ParseDeltaHeader(int *numbase, qboolean *remove, qboolean *custom, qboolean *newbl, int *newblindex, qboolean full, int *offset);
void CL_FlushEntityPacket(qboolean needbitreading);
#endif
