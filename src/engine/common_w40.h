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

/* crc.c */
void CRC32_ProcessBuffer(unsigned int *pulCRC, const void *pBuffer, int nBuffer);   /* 040F20 */
byte COM_BlockSequenceCRCByte(byte *base, int length, int sequence);   /* 041120 (edx = length, ecx = sequence; eax = the whole CRC) */
void Sys_Error(const char *fmt, ...);                      /* 0AC090 */

/* md5.c (Colin Plumb's MD5; the Xbox is little-endian: no byte reversing) */
void MD5Transform(unsigned int buf[4], const unsigned int in[16]);   /* 041400 (eax = in) */
void Q_memcpy(void *dest, const void *src, int count);     /* 03DAA0 (eax, ecx, edx) */
#define FS40_IsOk(f) W34_FST(0x48, byte, w20_FileHandle_t)(g_pFileSystem, (f))
#define FS40_EndOfFile(f) W34_FST(0x50, byte, w20_FileHandle_t)(g_pFileSystem, (f))
/* the Xbox file cache (g_pFileSystemXbox, 438C2C) slot +24: done with a file */
#define FS40_CacheDone(f) (((void (W8_THISCALL *)(void *, w20_FileHandle_t))((void **)*(void **)g_pFileSystemXbox)[0x24 / 4])(g_pFileSystemXbox, (f)))
int MD5_Hash_File(byte digest[16], const char *pszFileName, int bSeed, unsigned int seed[4]);   /* 041C70 (edx = pszFileName) */
#endif
