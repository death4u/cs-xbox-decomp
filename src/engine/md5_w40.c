/* md5_w40.c - md5.c (Colin Plumb's public domain MD5, as Valve ships it; agent w40) */
#include "common_w40.h"

/* 041220: MD5Update (eax = data) */
void MD5Update(w34_md5ctx_t *ctx, const byte *buf, unsigned int len)
{
    unsigned int t;

    /* update the bit count */
    t = ctx->bits[0];
    if ((ctx->bits[0] = t + (len << 3)) < t)
        ctx->bits[1]++;   /* carry from low to high */
    ctx->bits[1] += len >> 29;

    t = (t >> 3) & 0x3F;   /* bytes already in ctx->in */

    /* handle any leading odd-sized chunk */
    if (t) {
        byte *p = ctx->in + t;

        t = 64 - t;
        if (len < t) {
            Q_memcpy(p, buf, len);
            return;
        }
        Q_memcpy(p, buf, t);
        MD5Transform(ctx->buf, (const unsigned int *)ctx->in);
        buf += t;
        len -= t;
    }
    /* process data in 64-byte chunks */
    while (len >= 64) {
        int i;
        for (i = 0; i < 64; i++)   /* memcpy inlined */
            ctx->in[i] = buf[i];
        MD5Transform(ctx->buf, (const unsigned int *)ctx->in);
        buf += 64;
        len -= 64;
    }
    /* handle any remaining bytes of data */
    Q_memcpy(ctx->in, buf, len);
}

/* 041320: MD5Final (eax = digest, ebx = ctx) - pad to 56 mod 64, append the length, transform */
void MD5Final(byte digest[16], w34_md5ctx_t *ctx)
{
    unsigned int count;
    byte *p;
    int i;

    count = (ctx->bits[0] >> 3) & 0x3F;
    p = ctx->in + count;
    *p++ = 0x80;
    count = 64 - 1 - count;   /* bytes of padding with zeroes to make 64 bytes */

    if (count < 8) {
        /* two lots of padding: pad the first block to 64 bytes */
        Q_memset(p, 0, count);
        MD5Transform(ctx->buf, (const unsigned int *)ctx->in);
        for (i = 0; i < 56; i++)   /* memset inlined */
            ctx->in[i] = 0;
    } else {
        Q_memset(p, 0, count - 8);
    }
    /* append the length in bits and transform */
    ((unsigned int *)ctx->in)[14] = ctx->bits[0];
    ((unsigned int *)ctx->in)[15] = ctx->bits[1];
    MD5Transform(ctx->buf, (const unsigned int *)ctx->in);
    for (i = 0; i < 16; i++)
        digest[i] = ((const byte *)ctx->buf)[i];
    *(unsigned int *)ctx = 0;   /* sic: memset(ctx, 0, sizeof(ctx)) clears the size of a pointer */
}

/* the four core functions */
#define F1(x, y, z) (z ^ (x & (y ^ z)))
#define F2(x, y, z) F1(z, x, y)
#define F3(x, y, z) (x ^ y ^ z)
#define F4(x, y, z) (y ^ (x | ~z))
#define MD5STEP(f, w, x, y, z, data, s) (w += f(x, y, z) + (data), w = w << s | w >> (32 - s), w += x)

/* 041400: MD5Transform (eax = in) - the core of MD5: mixes 16 words of input into buf */
void MD5Transform(unsigned int buf[4], const unsigned int in[16])
{
    unsigned int a, b, c, d;

    a = buf[0];
    b = buf[1];
    c = buf[2];
    d = buf[3];

    MD5STEP(F1, a, b, c, d, in[0] + 0xd76aa478, 7);
    MD5STEP(F1, d, a, b, c, in[1] + 0xe8c7b756, 12);
    MD5STEP(F1, c, d, a, b, in[2] + 0x242070db, 17);
    MD5STEP(F1, b, c, d, a, in[3] + 0xc1bdceee, 22);
    MD5STEP(F1, a, b, c, d, in[4] + 0xf57c0faf, 7);
    MD5STEP(F1, d, a, b, c, in[5] + 0x4787c62a, 12);
    MD5STEP(F1, c, d, a, b, in[6] + 0xa8304613, 17);
    MD5STEP(F1, b, c, d, a, in[7] + 0xfd469501, 22);
    MD5STEP(F1, a, b, c, d, in[8] + 0x698098d8, 7);
    MD5STEP(F1, d, a, b, c, in[9] + 0x8b44f7af, 12);
    MD5STEP(F1, c, d, a, b, in[10] + 0xffff5bb1, 17);
    MD5STEP(F1, b, c, d, a, in[11] + 0x895cd7be, 22);
    MD5STEP(F1, a, b, c, d, in[12] + 0x6b901122, 7);
    MD5STEP(F1, d, a, b, c, in[13] + 0xfd987193, 12);
    MD5STEP(F1, c, d, a, b, in[14] + 0xa679438e, 17);
    MD5STEP(F1, b, c, d, a, in[15] + 0x49b40821, 22);

    MD5STEP(F2, a, b, c, d, in[1] + 0xf61e2562, 5);
    MD5STEP(F2, d, a, b, c, in[6] + 0xc040b340, 9);
    MD5STEP(F2, c, d, a, b, in[11] + 0x265e5a51, 14);
    MD5STEP(F2, b, c, d, a, in[0] + 0xe9b6c7aa, 20);
    MD5STEP(F2, a, b, c, d, in[5] + 0xd62f105d, 5);
    MD5STEP(F2, d, a, b, c, in[10] + 0x02441453, 9);
    MD5STEP(F2, c, d, a, b, in[15] + 0xd8a1e681, 14);
    MD5STEP(F2, b, c, d, a, in[4] + 0xe7d3fbc8, 20);
    MD5STEP(F2, a, b, c, d, in[9] + 0x21e1cde6, 5);
    MD5STEP(F2, d, a, b, c, in[14] + 0xc33707d6, 9);
    MD5STEP(F2, c, d, a, b, in[3] + 0xf4d50d87, 14);
    MD5STEP(F2, b, c, d, a, in[8] + 0x455a14ed, 20);
    MD5STEP(F2, a, b, c, d, in[13] + 0xa9e3e905, 5);
    MD5STEP(F2, d, a, b, c, in[2] + 0xfcefa3f8, 9);
    MD5STEP(F2, c, d, a, b, in[7] + 0x676f02d9, 14);
    MD5STEP(F2, b, c, d, a, in[12] + 0x8d2a4c8a, 20);

    MD5STEP(F3, a, b, c, d, in[5] + 0xfffa3942, 4);
    MD5STEP(F3, d, a, b, c, in[8] + 0x8771f681, 11);
    MD5STEP(F3, c, d, a, b, in[11] + 0x6d9d6122, 16);
    MD5STEP(F3, b, c, d, a, in[14] + 0xfde5380c, 23);
    MD5STEP(F3, a, b, c, d, in[1] + 0xa4beea44, 4);
    MD5STEP(F3, d, a, b, c, in[4] + 0x4bdecfa9, 11);
    MD5STEP(F3, c, d, a, b, in[7] + 0xf6bb4b60, 16);
    MD5STEP(F3, b, c, d, a, in[10] + 0xbebfbc70, 23);
    MD5STEP(F3, a, b, c, d, in[13] + 0x289b7ec6, 4);
    MD5STEP(F3, d, a, b, c, in[0] + 0xeaa127fa, 11);
    MD5STEP(F3, c, d, a, b, in[3] + 0xd4ef3085, 16);
    MD5STEP(F3, b, c, d, a, in[6] + 0x04881d05, 23);
    MD5STEP(F3, a, b, c, d, in[9] + 0xd9d4d039, 4);
    MD5STEP(F3, d, a, b, c, in[12] + 0xe6db99e5, 11);
    MD5STEP(F3, c, d, a, b, in[15] + 0x1fa27cf8, 16);
    MD5STEP(F3, b, c, d, a, in[2] + 0xc4ac5665, 23);

    MD5STEP(F4, a, b, c, d, in[0] + 0xf4292244, 6);
    MD5STEP(F4, d, a, b, c, in[7] + 0x432aff97, 10);
    MD5STEP(F4, c, d, a, b, in[14] + 0xab9423a7, 15);
    MD5STEP(F4, b, c, d, a, in[5] + 0xfc93a039, 21);
    MD5STEP(F4, a, b, c, d, in[12] + 0x655b59c3, 6);
    MD5STEP(F4, d, a, b, c, in[3] + 0x8f0ccc92, 10);
    MD5STEP(F4, c, d, a, b, in[10] + 0xffeff47d, 15);
    MD5STEP(F4, b, c, d, a, in[1] + 0x85845dd1, 21);
    MD5STEP(F4, a, b, c, d, in[8] + 0x6fa87e4f, 6);
    MD5STEP(F4, d, a, b, c, in[15] + 0xfe2ce6e0, 10);
    MD5STEP(F4, c, d, a, b, in[6] + 0xa3014314, 15);
    MD5STEP(F4, b, c, d, a, in[13] + 0x4e0811a1, 21);
    MD5STEP(F4, a, b, c, d, in[4] + 0xf7537e82, 6);
    MD5STEP(F4, d, a, b, c, in[11] + 0xbd3af235, 10);
    MD5STEP(F4, c, d, a, b, in[2] + 0x2ad7d2bb, 15);
    MD5STEP(F4, b, c, d, a, in[9] + 0xeb86d391, 21);

    buf[0] += a;
    buf[1] += b;
    buf[2] += c;
    buf[3] += d;
}

/* 041C70: MD5_Hash_File (edx = pszFileName) - the MD5 of a file (optionally seeded with 16 bytes), read in 1 KB
 * pieces through the file system; the Xbox build also tells the file cache (slot +24) it is done with the file */
int MD5_Hash_File(byte digest[16], const char *pszFileName, int bSeed, unsigned int seed[4])
{
    w20_FileHandle_t fp;
    byte chunk[1024];
    int nSize, nBytesRead, nBytesToRead;
    w34_md5ctx_t ctx;

    fp = FS34_Open(pszFileName, "rb");
    if (!fp)
        return 0;
    FS34_Seek(fp, 0, 2 /* FILESYSTEM_SEEK_TAIL */);
    nSize = FS34_Tell(fp);
    FS34_Seek(fp, 0, 0 /* FILESYSTEM_SEEK_HEAD */);
    if (nSize <= 0) {
        FS34_Close(fp);
        return 0;
    }
    Q_memset(&ctx, 0, sizeof(ctx));
    ctx.buf[0] = 0x67452301;   /* MD5Init, inlined */
    ctx.buf[1] = 0xEFCDAB89;
    ctx.buf[2] = 0x98BADCFE;
    ctx.buf[3] = 0x10325476;
    ctx.bits[0] = 0;
    ctx.bits[1] = 0;
    if (bSeed)
        MD5Update(&ctx, (const byte *)seed, 16);
    do {
        nBytesToRead = nSize > 1024 ? 1024 : nSize;
        nBytesRead = FS34_Read(chunk, nBytesToRead, fp);
        if (nBytesRead > 0) {
            nSize -= nBytesRead;
            MD5Update(&ctx, chunk, nBytesRead);
        }
        if (FS40_EndOfFile(fp)) {
            FS34_Close(fp);
            goto done;
        }
        if (!FS40_IsOk(fp)) {
            FS34_Close(fp);
            return 0;
        }
    } while (nSize > 0);
    FS40_CacheDone(fp);
    FS34_Close(fp);
done:
    MD5Final(digest, &ctx);
    return 1;
}
