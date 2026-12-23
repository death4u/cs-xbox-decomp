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

/* 03E8C0: MSG_ReadCoord (st0: a short in 1/8 units) */
xreal MSG_ReadCoord(void)
{
    int i;
    if (msg_readcount + 2 > net_message.cursize) {
        i = -1;
        msg_badread = 1;
        return i * (xreal)0.125;
    }
    i = (short)(net_message.data[msg_readcount] + net_message.data[msg_readcount + 1] * 256);
    msg_readcount += 2;
    return i * (xreal)0.125;
}

/* 03E920: MSG_ReadByte */
int MSG_ReadByte(void)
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

/* 03E960: MSG_ReadShort */
int MSG_ReadShort(void)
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

/* 03E9B0: MSG_ReadWord */
int MSG_ReadWord(void)
{
    int c;
    if (msg_readcount + 2 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    c = (unsigned short)(net_message.data[msg_readcount] + (net_message.data[msg_readcount + 1] << 8));
    msg_readcount += 2;
    return c;
}

/* 03E9F0: MSG_ReadLong */
int MSG_ReadLong(void)
{
    int c;
    if (msg_readcount + 4 > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    c = net_message.data[msg_readcount] + (net_message.data[msg_readcount + 1] << 8)
        + (net_message.data[msg_readcount + 2] << 16) + (net_message.data[msg_readcount + 3] << 24);
    msg_readcount += 4;
    return c;
}

/* 03EA50: MSG_ReadBuf (edx = iSize) */
int MSG_ReadBuf(int iSize, void *pbuf)
{
    if (msg_readcount + iSize > net_message.cursize) {
        msg_badread = 1;
        return -1;
    }
    Q_memcpy(pbuf, net_message.data + msg_readcount, iSize);
    msg_readcount += iSize;
    return 1;
}

/* 03EA90: MSG_ReadString (up to 8191 characters, into a static buffer) */
char *MSG_ReadString(void)
{
    unsigned int l = 0;
    int c;
    for (;;) {
        if (msg_readcount + 1 > net_message.cursize) {
            msg_badread = 1;
            break;
        }
        c = (signed char)net_message.data[msg_readcount];
        msg_readcount++;
        if (c == -1 || c == 0) break;
        msg_string[l++] = c;
        if (l >= 0x1FFF) break;
    }
    msg_string[l] = 0;
    return msg_string;
}

/* 03EB10: MSG_ReadStringLine (up to a newline; 2047 characters) */
char *MSG_ReadStringLine(void)
{
    unsigned int l = 0;
    int c;
    for (;;) {
        if (msg_readcount + 1 > net_message.cursize) {
            msg_badread = 1;
            break;
        }
        c = (signed char)net_message.data[msg_readcount];
        msg_readcount++;
        if (c == -1 || c == 0 || c == '\n') break;
        msg_stringline[l++] = c;
        if (l >= 0x7FF) break;
    }
    msg_stringline[l] = 0;
    return msg_stringline;
}

/* 03EB80: MSG_ReadAngle (st0: a signed byte, 360/256 degrees) */
xreal MSG_ReadAngle(void)
{
    int c;
    if (msg_readcount + 1 > net_message.cursize) {
        c = -1;
        msg_badread = 1;
        return c * (xreal)1.40625;
    }
    c = (signed char)net_message.data[msg_readcount];
    msg_readcount++;
    return c * (xreal)1.40625;
}

/* 03EBD0: MSG_ReadHiresAngle (st0: a short, 360/65536 degrees) */
xreal MSG_ReadHiresAngle(void)
{
    int i;
    if (msg_readcount + 2 > net_message.cursize) {
        i = -1;
        msg_badread = 1;
        return i * (xreal)0.0054931640625;
    }
    i = (short)(net_message.data[msg_readcount] + net_message.data[msg_readcount + 1] * 256);
    msg_readcount += 2;
    return i * (xreal)0.0054931640625;
}
