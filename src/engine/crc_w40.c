/* crc_w40.c - crc.c leftovers (agent w40) */
#include "common_w40.h"

#define W40_CRC(c, b) (crc32table[(byte)((c) ^ (b))] ^ ((c) >> 8))

/* 040F20: CRC32_ProcessBuffer - a byte at a time up to a 4-byte boundary, then 8 bytes per round */
void CRC32_ProcessBuffer(unsigned int *pulCRC, const void *pBuffer, int nBuffer)
{
    unsigned int ulCrc = *pulCRC;
    const byte *pb = (const byte *)pBuffer;
    unsigned int nFront;
    int nMain;

JustAfew:
    switch (nBuffer) {
    case 7: ulCrc = W40_CRC(ulCrc, *pb++); /* fall through */
    case 6: ulCrc = W40_CRC(ulCrc, *pb++); /* fall through */
    case 5: ulCrc = W40_CRC(ulCrc, *pb++); /* fall through */
    case 4: ulCrc = W40_CRC(ulCrc, *pb++); /* fall through */
    case 3: ulCrc = W40_CRC(ulCrc, *pb++); /* fall through */
    case 2: ulCrc = W40_CRC(ulCrc, *pb++); /* fall through */
    case 1: ulCrc = W40_CRC(ulCrc, *pb++); /* fall through */
    case 0:
        *pulCRC = ulCrc;
        return;
    }

    nFront = (unsigned int)(unsigned long)pb & 3;
    nBuffer -= nFront;
    switch (nFront) {
    case 3: ulCrc = W40_CRC(ulCrc, *pb++); /* fall through */
    case 2: ulCrc = W40_CRC(ulCrc, *pb++); /* fall through */
    case 1: ulCrc = W40_CRC(ulCrc, *pb++);
    }

    nMain = nBuffer >> 3;
    while (nMain--) {
        ulCrc ^= *(const unsigned int *)pb;   /* aligned here */
        ulCrc = crc32table[(byte)ulCrc] ^ (ulCrc >> 8);
        ulCrc = crc32table[(byte)ulCrc] ^ (ulCrc >> 8);
        ulCrc = crc32table[(byte)ulCrc] ^ (ulCrc >> 8);
        ulCrc = crc32table[(byte)ulCrc] ^ (ulCrc >> 8);
        ulCrc ^= *(const unsigned int *)(pb + 4);
        ulCrc = crc32table[(byte)ulCrc] ^ (ulCrc >> 8);
        ulCrc = crc32table[(byte)ulCrc] ^ (ulCrc >> 8);
        ulCrc = crc32table[(byte)ulCrc] ^ (ulCrc >> 8);
        ulCrc = crc32table[(byte)ulCrc] ^ (ulCrc >> 8);
        pb += 8;
    }
    nBuffer &= 7;
    goto JustAfew;
}

/* 041120: COM_BlockSequenceCRCByte (edx = length, ecx = sequence) - the CRC of up to 60 bytes plus 4 bytes of
 * crc32table picked by the sequence (the original leaves the whole CRC in eax; callers use the low byte) */
byte COM_BlockSequenceCRCByte(byte *base, int length, int sequence)
{
    unsigned int crc;
    const byte *p;
    byte chkb[60 + 4];
    int i;

    if (sequence < 0)
        Sys_Error("sequence < 0, in COM_BlockSequenceCRCByte\n");
    p = (const byte *)crc32table + (unsigned int)sequence % (sizeof(crc32table) - 4);
    if (length > 60)
        length = 60;
    for (i = 0; i < length; i++)
        chkb[i] = base[i];
    chkb[length] = p[0];
    chkb[length + 1] = p[1];
    chkb[length + 2] = p[2];
    chkb[length + 3] = p[3];
    length += 4;
    crc = 0xFFFFFFFF;   /* CRC32_Init */
    CRC32_ProcessBuffer(&crc, chkb, length);
    crc = ~crc;         /* CRC32_Final */
    return (byte)crc;
}
