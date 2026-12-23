/* md5_w38.c - md5.c (agent w38) */
#include "w38.h"

/* 0411F0: MD5Init (eax = ctx) */
void MD5Init(w34_md5ctx_t *ctx)
{
    ctx->buf[0] = 0x67452301;
    ctx->buf[1] = 0xEFCDAB89;
    ctx->buf[2] = 0x98BADCFE;
    ctx->buf[3] = 0x10325476;
    ctx->bits[0] = 0;
    ctx->bits[1] = 0;
}
