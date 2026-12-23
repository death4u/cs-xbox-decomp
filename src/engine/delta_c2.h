/* delta_c2.h - delta compression tables (GoldSrc delta.h, delta.c at 043F00-0461F0) */
#ifndef DELTA_C2_H
#define DELTA_C2_H
typedef struct delta_description_s {
    unsigned int fieldType;
    char fieldName[32];
    int fieldOffset;                /* 24 */
    short fieldSize;
    int significant_bits;           /* 2C */
    float premultiply, postmultiply;
    short flags;                    /* 38 */
    int sendcount, receivedcount;   /* 3C */
} delta_description_t;
_Static_assert(sizeof(delta_description_t) == 0x44, "delta_description_t"); CHECKOFF(delta_description_t, flags, 0x38);
#define FDT_MARK 1
typedef struct delta_s {
    int dynamic;
    int fieldCount;                 /* 04 */
    char conditionalencodename[32];
    void *conditionalencode;        /* 28 */
    delta_description_t *pdd;       /* 2C */
} delta_t;
CHECKOFF(delta_t, pdd, 0x2C);
/* the registered tables (delta.lst) */
typedef struct delta_info_s { struct delta_info_s *next; char *name, *loadfile; delta_t *delta; } delta_info_t;
GLOBAL(delta_info_t *, g_sv_delta);         /* 551F04 */
GLOBAL(delta_t *, g_pplayerdelta);          /* 551F08 */
GLOBAL(delta_t *, g_pentitydelta);          /* 551F0C */
GLOBAL(delta_t *, g_pcustomentitydelta);    /* 551F10 */
GLOBAL(delta_t *, g_pclientdelta);          /* 551F14 */
GLOBAL(delta_t *, g_pweapondelta);          /* 551F18 */
GLOBAL(delta_t *, g_peventdelta);           /* 551F1C */
GLOBAL(delta_t, g_MetaDelta);               /* 37244C: the table that describes delta_description_t itself */

int DELTA_TestDelta(const void *from, const void *to, delta_t *delta);          /* 043F80: size in bits */
void DELTA_MarkSendFields(const void *from, const void *to, delta_t *delta);    /* 044230 */
void DELTA_SetSendFlagBits(delta_t *delta, int *bits, int *bytecount);          /* 0444B0 (ebx = bits) */
void DELTA_WriteMarkedFields(const void *to, delta_t *delta);                    /* 044530 */
int DELTA_CheckDelta(const void *from, const void *to, delta_t *delta);         /* 044800 (esi = delta) */
void DELTA_WriteDelta(const void *from, const void *to, qboolean force, delta_t *delta, void (*callback)(void));  /* 044840 (esi = delta, eax = callback) */
static inline void DELTA_ClearFlags_inl(delta_t *delta) { int i; for (i = 0; i < delta->fieldCount; i++) delta->pdd[i].flags = 0; }
static inline int DELTA_CountSendFields_inl(delta_t *delta)
{
    int i, c = 0;
    for (i = 0; i < delta->fieldCount; i++) if (delta->pdd[i].flags & FDT_MARK) { delta->pdd[i].sendcount++; c++; }
    return c;
}
/* DELTA_WriteDelta as the compiler inlines it */
static inline void DELTA_WriteDelta_inl(const void *from, const void *to, qboolean force, delta_t *delta, void (*callback)(void))
{
    int bits[2], bytecount, sendfields;
    DELTA_ClearFlags_inl(delta);
    DELTA_MarkSendFields(from, to, delta);
    sendfields = DELTA_CountSendFields_inl(delta);
    if (!sendfields && !force) return;
    DELTA_SetSendFlagBits(delta, bits, &bytecount);
    if (callback) callback();
    MSG_WriteBits(bytecount, 3);
    MSG_WriteBitData((const byte *)bits, bytecount);
    DELTA_WriteMarkedFields(to, delta);
}
#endif
