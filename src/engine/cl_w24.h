/* cl_w24.h - client engine continued (cl_parse.c 0x02CFA0.., cl_main.c, cl_ents.c, events), agent w24.
 * Builds on cl_w21.h (and through it cl_w19/w15/w11, cl_ents_w5). */
#ifndef CL_W24_H
#define CL_W24_H
#include "cl_w21.h"
#include "w24_test_redirect.h"   /* after the others: its #undefs win */
/* redeclared after the redirect (the test build renames them) */
void *SZ_GetSpace(sizebuf_t *buf, int length); /* 03ECE0 */
void Host_Error(const char *fmt, ...);    /* 05BD30 */
int Q_snprintf(char *buf, int size, const char *fmt, ...); /* 22CB64 */

/* bit writing state (hlsdk bf_write, 4319C0; w14.h names the bytes bfwrite) */
typedef struct {
    int nCurOutputBit;                    /* 00 */
    byte *pOutByte;                       /* 04 */
    sizebuf_t *pbuf;                      /* 08 */
} bfwrite_t;
GLOBAL(bfwrite_t, w24_bfwrite);           /* 4319C0 (= w14's bfwrite) */
void MSG_WriteBits(unsigned int data, int numbits); /* 03E220 (eax = data, ecx = numbits) */
static inline void MSG_StartBitWritingInline(sizebuf_t *buf)
{
    w24_bfwrite.nCurOutputBit = 0;
    w24_bfwrite.pOutByte = buf->data + buf->cursize;
    w24_bfwrite.pbuf = buf;
}
#define FSB_OVERFLOWED 2
static inline void MSG_EndBitWritingInline(void)
{
    if (!(w24_bfwrite.pbuf->flags & FSB_OVERFLOWED)) {
        *w24_bfwrite.pOutByte &= 0xFF >> (8 - w24_bfwrite.nCurOutputBit);
        SZ_GetSpace(w24_bfwrite.pbuf, 1);
        w24_bfwrite.nCurOutputBit = 0;
        w24_bfwrite.pOutByte = 0;
        w24_bfwrite.pbuf = 0;
    }
}
/* file consistency (hlsdk consistency_t, Xbox 0x2C), cl.consistency_list[] at 77322C */
typedef struct {
    char *filename;                       /* 00 */
    int issound;                          /* 04 */
    int orig_index;                       /* 08 */
    int value;                            /* 0C */
    int check_type;                       /* 10: force_exactfile, force_model_samebounds, .._specifybounds, .._if_avail */
    vec3_t mins, maxs;                    /* 14 */
} consistency_t;
GLOBAL(int, cl_need_force_consistency_response); /* 749E54 */
GLOBAL(int, cl_num_consistency);          /* 778A2C */
GLOBAL(consistency_t, cl_consistency_list[512]); /* 77322C */
#define clc_fileconsistency 7
int MD5_Hash_File(byte digest[16], const char *filename, int usefopen, int seed); /* 041C70 (edx = filename) */
int R_GetStudioBounds(const char *filename, float *mins, float *maxs); /* 092880 (ecx = filename) */
void COM_Munge2(byte *data, int len, int seq); /* 040050 (eax = len) */
void CL_SendConsistencyInfo(sizebuf_t *msg);
#endif
