/* common_w20.c - the bit reader of the engine's common.c (agent w20).  The reader state is GoldSrc's bf_read
 * (bfread at 42FFF8); the words are read unaligned and little-endian, as the x86 original does. */
#include "w20.h"

/* 03E480: MSG_StartBitReading (eax = msg) */
void MSG_StartBitReading(w8_sizebuf_t *msg)
{
    bfr.nMsgReadCount = msg_readcount;
    bfr.nBitFieldReadStartByte = msg_readcount;
    bfr.nCurInputBit = 0;
    bfr.nBytesRead = 0;
    bfr.pInByte = msg->data + msg_readcount;
    bfr.pbuf = msg;
    bfr.nMsgReadCount = msg_readcount + 1;
    if (bfr.nMsgReadCount > msg->cursize) msg_badread = 1;
}

/* 03E4D0: MSG_ReadOneBit */
int MSG_ReadOneBit(void)
{
    int nValue;
    if (msg_badread) return 1;
    if (bfr.nCurInputBit >= 8) {
        bfr.nMsgReadCount++;
        bfr.nCurInputBit = 0;
        bfr.nBytesRead++;
        bfr.pInByte++;
    }
    if (bfr.nMsgReadCount > bfr.pbuf->cursize) {
        msg_badread = 1;
        return 1;
    }
    nValue = (*bfr.pInByte & BITTABLE[bfr.nCurInputBit]) != 0;
    bfr.nCurInputBit++;
    return nValue;
}

static inline unsigned int rd32_w20(const byte *p)   /* unaligned little-endian load */
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned int)p[3] << 24);
}

/* 03E560: MSG_ReadBits (eax = numbits, up to 32) */
unsigned int MSG_ReadBits(int numbits)
{
    unsigned int result;
    int nbits;
    if (msg_badread) return 1;
    if (bfr.nCurInputBit >= 8) {
        bfr.nMsgReadCount++;
        bfr.nBytesRead++;
        bfr.pInByte++;
        bfr.nCurInputBit = 0;
    }
    nbits = bfr.nCurInputBit + numbits;
    if ((unsigned int)nbits > 32) {
        result = rd32_w20(bfr.pInByte) >> bfr.nCurInputBit;
        bfr.pInByte += 4;
        result |= (ROWBITTABLE[nbits & 7] & rd32_w20(bfr.pInByte)) << (32 - bfr.nCurInputBit);
        bfr.nCurInputBit = nbits & 7;
        bfr.nMsgReadCount += 4;
        bfr.nBytesRead += 4;
    } else {
        int n = (unsigned int)nbits >> 3;
        result = ROWBITTABLE[numbits] & (rd32_w20(bfr.pInByte) >> bfr.nCurInputBit);
        if (nbits & 7) bfr.nCurInputBit = nbits & 7;
        else {
            bfr.nCurInputBit = 8;
            n--;
        }
        bfr.pInByte += n;
        bfr.nMsgReadCount += n;
        bfr.nBytesRead += n;
    }
    if (bfr.nMsgReadCount > bfr.pbuf->cursize) {
        msg_badread = 1;
        result = 1;
    }
    return result;
}

/* 03E670: MSG_PeekBits (MSG_ReadBits, then the reader state back; msg_badread stays) */
unsigned int MSG_PeekBits(int numbits)
{
    w20_bfread_t save = bfr;
    unsigned int r = MSG_ReadBits(numbits);
    bfr = save;
    return r;
}
