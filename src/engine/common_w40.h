/* common_w40.h - agent w40: common.c / crc.c / md5.c leftovers, on w38's engine header chain. */
#ifndef COMMON_W40_H
#define COMMON_W40_H
#include "w38.h"
#include "w40_test_redirect.h"   /* last: w40's own redirects */

/* common.c: the packet munging (three tables of 16 bytes) */
GLOBAL(const byte, mungify_table[16]);                     /* 3720E8 */
GLOBAL(const byte, mungify_table2[16]);                    /* 3720F8 */
GLOBAL(const byte, mungify_table3[16]);                    /* 372108 */
void COM_Munge(byte *data, int len, int seq);              /* 040050 (eax = len) */
void COM_UnMunge(byte *data, int len, int seq);            /* 040140 (eax = len) */
void COM_Munge2(byte *data, int len, int seq);             /* 040240 (eax = len) */
void COM_UnMunge2(byte *data, int len, int seq);           /* 040330 (eax = len) */
void COM_Munge3(byte *data, int len, int seq);             /* 040430 (eax = len) */
void COM_UnMunge3(byte *data, int len, int seq);           /* 040520 (eax = len) */
#endif
