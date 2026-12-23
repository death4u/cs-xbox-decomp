/* delta_w29.h - delta.c (agent w29): writing, checking and parsing deltas */
#ifndef DELTA_W29_H
#define DELTA_W29_H
#include "net_w29.h"

#define DT_BYTE           0x00000001
#define DT_SHORT          0x00000002
#define DT_FLOAT          0x00000004
#define DT_INTEGER        0x00000008
#define DT_ANGLE          0x00000010
#define DT_TIMEWINDOW_8   0x00000020
#define DT_TIMEWINDOW_BIG 0x00000040
#define DT_STRING         0x00000080
#define DT_SIGNED         0x80000000
#define FDT_MARK          1

typedef struct { int sendcount; int receivedcount; } delta_stats_t;
typedef struct delta_description_s {
    int fieldType;                          /* +00 */
    char fieldName[32];                     /* +04 */
    int fieldOffset;                        /* +24 */
    short fieldSize;                        /* +28 */
    int significant_bits;                   /* +2C */
    float premultiply;                      /* +30 */
    float postmultiply;                     /* +34 */
    short flags;                            /* +38 */
    delta_stats_t stats;                    /* +3C */
} delta_description_t;
_Static_assert(sizeof(delta_description_t) == 0x44, "delta_description_t");
typedef void (*encoder_t)(struct delta_s *, const byte *, const byte *);
struct delta_s {
    int dynamic;                            /* +00 */
    int fieldCount;                         /* +04 */
    char conditionalencodename[32];         /* +08 */
    encoder_t conditionalencode;            /* +28 */
    delta_description_t *pdd;               /* +2C */
};
typedef struct delta_registry_s {
    struct delta_registry_s *next;          /* +00 */
    char *name;                             /* +04 */
    delta_t *pdesc;                         /* +08 */
} delta_registry_t;
GLOBAL(delta_registry_t *, g_deltaregistry);   /* 551944 */
GLOBAL(bf_read_t, bfread);                  /* 42FFF8 */
GLOBAL(double, cl_mtime0);                  /* 74A280 */
GLOBAL(double, sv_time);                    /* 5EF7D0 */

/* float -> int as _ftol2 (eax of its 64-bit result: values past 2^31 wrap, as the delta code relies on) */
#ifdef XREAL_X87
#define DELTA_FTOL(x) Q_ftol(x)
#else
#define DELTA_FTOL(x) ((int)(long long)(x))
#endif

void MSG_WriteBits(unsigned int data, int numbits);   /* 03E220 (eax = data, ecx = numbits) */
void MSG_WriteSBits(int data, int numbits);            /* 03E350 (eax = data, edi = numbits) */
void MSG_WriteBitAngle(float fAngle, int numbits);     /* 03E420 (edi = numbits) */
int MSG_ReadOneBit(void);                              /* 03E4D0 */
int MSG_ReadBits(int numbits);                         /* 03E560 (eax = numbits) */
int tolower(int c);                                    /* 22CD95 */
int DELTA_CountSendFields(delta_t *pFields);           /* 044200 (edx = pFields) */
void DELTA_MarkSendFields(byte *from, byte *to, delta_t *pFields);   /* 044230 */
void DELTA_SetSendFlagBits(delta_t *pFields, int *bits, int *bytecount);   /* 0444B0 (ebx = bits) */
void DELTA_WriteMarkedFields(byte *to, delta_t *pFields);   /* 044530 */
int DELTA_CheckDelta(byte *from, byte *to, delta_t *pFields);   /* 044800 (esi = pFields) */
int DELTA_WriteDelta(byte *from, byte *to, int force, delta_t *pFields, void (*callback)(void));   /* 044840 (esi = pFields, eax = callback) */
int DELTA_ParseDelta(byte *from, byte *to, delta_t *pFields);   /* 0448F0 */
delta_t **DELTA_LookupRegistration(const char *name);  /* 046070 (ecx = name) */
#endif
