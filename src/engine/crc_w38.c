/* crc_w38.c - crc.c leftovers (agent w38) */
#include "w38.h"

/* 040EE0: CRC32_Init */
void CRC32_Init(unsigned int *pulCRC)
{
    *pulCRC = 0xFFFFFFFF;
}

/* 040EF0: CRC32_Final */
unsigned int CRC32_Final(unsigned int pulCRC)
{
    return ~pulCRC;
}

/* 040F00: CRC32_ProcessByte */
void CRC32_ProcessByte(unsigned int *pulCRC, unsigned char ch)
{
    unsigned int ulCrc = *pulCRC;
    ulCrc ^= ch;
    ulCrc = crc32table[(byte)ulCrc] ^ (ulCrc >> 8);
    *pulCRC = ulCrc;
}
