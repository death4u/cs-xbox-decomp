/* common_w40.c - common.c leftovers: COM_Munge / COM_UnMunge (1, 2, 3) (agent w40) */
#include "common_w40.h"

/* the data is read and written as little-endian ints a byte at a time: the callers pass unaligned buffers */
static inline unsigned int w40_rdint(const byte *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned int)p[3] << 24); }
static inline void w40_wrint(byte *p, unsigned int c) { p[0] = (byte)c; p[1] = (byte)(c >> 8); p[2] = (byte)(c >> 16); p[3] = (byte)(c >> 24); }
static inline unsigned int w40_longswap(unsigned int c) { return (c >> 24) | ((c >> 8) & 0xFF00) | ((c << 8) & 0xFF0000) | (c << 24); }
/* each byte j of the word is xored with 0xA5 | (j << j) | j | table[(i + j) & 15] */
static inline unsigned int w40_mungeword(unsigned int c, int i, const byte *table)
{
    int j;
    unsigned int r = 0;

    for (j = 0; j < 4; j++)
        r |= (unsigned int)(byte)((c >> (8 * j)) ^ (0xA5 | (j << j) | j | table[(i + j) & 0x0F])) << (8 * j);
    return r;
}
static inline void w40_munge(byte *data, int len, int seq, const byte *table)
{
    int i, mungelen = (len & ~3) / 4;

    for (i = 0; i < mungelen; i++) {
        unsigned int c = w40_rdint(data + 4 * i);
        c ^= ~seq;
        c = w40_longswap(c);
        c = w40_mungeword(c, i, table);
        c ^= seq;
        w40_wrint(data + 4 * i, c);
    }
}
static inline void w40_unmunge(byte *data, int len, int seq, const byte *table)
{
    int i, mungelen = (len & ~3) / 4;

    for (i = 0; i < mungelen; i++) {
        unsigned int c = w40_rdint(data + 4 * i);
        c ^= seq;
        c = w40_mungeword(c, i, table);
        c = w40_longswap(c);
        c ^= ~seq;
        w40_wrint(data + 4 * i, c);
    }
}

/* 040050: COM_Munge (eax = len) */
void COM_Munge(byte *data, int len, int seq) { w40_munge(data, len, seq, mungify_table); }
/* 040140: COM_UnMunge (eax = len) */
void COM_UnMunge(byte *data, int len, int seq) { w40_unmunge(data, len, seq, mungify_table); }
/* 040240: COM_Munge2 (eax = len) */
void COM_Munge2(byte *data, int len, int seq) { w40_munge(data, len, seq, mungify_table2); }
/* 040330: COM_UnMunge2 (eax = len) */
void COM_UnMunge2(byte *data, int len, int seq) { w40_unmunge(data, len, seq, mungify_table2); }
/* 040430: COM_Munge3 (eax = len) */
void COM_Munge3(byte *data, int len, int seq) { w40_munge(data, len, seq, mungify_table3); }
/* 040520: COM_UnMunge3 (eax = len) */
void COM_UnMunge3(byte *data, int len, int seq) { w40_unmunge(data, len, seq, mungify_table3); }
