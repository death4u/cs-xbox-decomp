/* gl_upload_w16.c - texture uploads of the Xbox engine (gl_draw.c: GL_Upload16), agent w16. */
#define W16_DEFINES_GL_Upload16
#include "model_w10.h"
#include "w16_test_redirect.h"
#define TEX_TYPE_NONE 0
#define TEX_TYPE_ALPHA 1
#define TEX_TYPE_RGBA_RAW 2
#define TEX_TYPE_LUM 3
#define TEX_TYPE_RGBA 4
void Sys_Error(const char *fmt, ...);                      /* 0AC090 */
void GL_Upload32(byte *data, int width, int height, int mipmap, int iType, int filter);   /* 0480F0 */
void GL_Upload16(byte *data, int width, int height, int mipmap, int iType, int filter, byte *pPal);

GLOBAL(byte, texgammatable[256]);       /* 5E6340 */
void Q_memcpy(void *dest, const void *src, int count);     /* 03DAA0 (eax, ecx, edx) */
void Con_Printf(const char *fmt, ...);                     /* 040790 */

/* 048420: GL_Upload16 (esi = pPal): an 8-bit texture to 32-bit colours with its palette, which is gamma corrected in
 * place first (it returns without uploading, and leaks the buffer, when there is no palette) */
void GL_Upload16(byte *data, int width, int height, int mipmap, int iType, int filter, byte *pPal)
{
    int i, s = width * height, noalpha, n;
    unsigned *trans = malloc(s * 4);
    byte *p, *d;
    unsigned *o;

    if (iType != TEX_TYPE_RGBA_RAW) {
        if (!pPal) return;
        for (i = 0, p = pPal; i < 128; i++, p += 6) {
            p[0] = texgammatable[p[0]];
            p[1] = texgammatable[p[1]];
            p[2] = texgammatable[p[2]];
            p[3] = texgammatable[p[3]];
            p[4] = texgammatable[p[4]];
            p[5] = texgammatable[p[5]];
        }
    }
    if (iType == TEX_TYPE_ALPHA || iType == TEX_TYPE_LUM || iType == TEX_TYPE_RGBA) {
        noalpha = 1;
        for (i = 0; i < s; i++) {
            unsigned c = data[i];
            if (iType == TEX_TYPE_LUM) {
                trans[i] = (*(unsigned *)(pPal + 765) & 0xFFFFFF) | c << 24;
                noalpha = 0;
            } else if (iType == TEX_TYPE_RGBA) {
                trans[i] = (*(unsigned *)(pPal + c * 3) & 0xFFFFFF) | c << 24;
                noalpha = 0;
            } else if (c == 255) {
                trans[i] = 0;
                noalpha = 0;
            } else
                trans[i] = *(unsigned *)(pPal + c * 3) | 0xFF000000;
        }
        if (noalpha) iType = TEX_TYPE_NONE;
    } else if (iType == TEX_TYPE_NONE) {
        if (s & 3) Sys_Error("GL_Upload16: s&3");
        if (s > 0)
            for (n = ((unsigned)(s - 1) >> 2) + 1, d = data, o = trans; n; n--, d += 4, o += 4) {
                o[0] = *(unsigned *)(pPal + d[0] * 3) | 0xFF000000;
                o[1] = *(unsigned *)(pPal + d[1] * 3) | 0xFF000000;
                o[2] = *(unsigned *)(pPal + d[2] * 3) | 0xFF000000;
                o[3] = *(unsigned *)(pPal + d[3] * 3) | 0xFF000000;
            }
    } else if (iType == TEX_TYPE_RGBA_RAW)
        Q_memcpy(trans, data, s);
    else
        Con_Printf("Upload16:Bogus texture type!/n");
    GL_Upload32((byte *)trans, width, height, mipmap, iType, filter);
    free(trans);
}

