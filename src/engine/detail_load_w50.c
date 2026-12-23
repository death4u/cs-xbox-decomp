/* detail_load_w50.c - DetailTexture.cpp, loading (agent w50): the default detail texture, the map's detail list
 * (maps/<map>_detail.txt) and the detail textures of the world textures */
#include "xgl_w49.h"
#include "detail_w50.h"
#include "stl_w12.h"
GLOBAL(unsigned char, dt_defaultCreated);     /* 5BD960 */
#ifdef DECOMP_TEST
#define XGBytesPerPixelFromFormat c2o_XGBytesPerPixelFromFormat
#endif
int XGBytesPerPixelFromFormat(int format);          /* 2D0C85 (stdcall) */
void Sys_Error(const char *fmt, ...);
#define D3DFMT_A8R8G8B8 6
#define E_OUTOFMEMORY ((int)0x8007000E)

/* 0136A0: DetailTexture_CreateDefault - once: a 32 x 32 mid-grey detail texture (modulate 2x with grey = no change)
 * for the world textures whose detail texture is missing; D3DDevice_CreateTexture inline */
void DetailTexture_CreateDefault(void)
{
    DWORD format, size, bytes, pitch, a5, a6, a7;
    w49_D3DTexture *tex;
    unsigned char *data, *p;
    void *bits;
    int bpp, x, y;
    if (dt_defaultCreated) return;
    dt_defaultCreated = 1;
    bytes = D3D_EncodeTextureFormat(32, 32, 1, 1, D3DFMT_A8R8G8B8, 0, 0, 0, &format, &size);
    tex = XMemAlloc(sizeof(w49_D3DTexture), XALLOC_D3D_HEADER);
    if (tex) {
        bits = XMemAlloc(bytes, XALLOC_D3D_TEXTURE);
        if (!bits) {
            XMemFree(tex, XALLOC_D3D_HEADER_FREE);
            tex = 0;
        } else {
            tex->Data = (DWORD)bits & 0x0FFFFFFF;
            tex->Common = W49_D3DCOMMON_TEXTURE;
            tex->Format = format;
            tex->Size = size;
            tex->Lock = 0;
        }
    }
    g_defaultDetailTexture = tex;
    if ((tex ? 0 : E_OUTOFMEMORY) < 0) Sys_Error("Create texture failed\n");
    TexMem_TrackAll(g_defaultDetailTexture, "\\Counter-Strike XBox\\GOLDSRC-XBOX\\engine\\DetailTexture.cpp", 0xDD);
    tex = g_defaultDetailTexture;
    D3DResource_BlockUntilNotBusy(tex);
    D3DTexture_GetLevelData(tex, 0, 0, &bits, &pitch, &a5, &a6, &a7);
    bpp = XGBytesPerPixelFromFormat(D3DFMT_A8R8G8B8);
    data = bits;
    for (y = 32; y; y--) {
        p = data;
        for (x = 32; x; x--) {
            *(DWORD *)p = 0xFF808080;
            p += bpp;
        }
        data += pitch;
    }
}

/* the detail list: entries (detailtex_t *) in a vector */
typedef struct { void *alval; detailtex_t **first, **last, **end; } dtvec;
GLOBAL(dtvec, g_detailTextures);              /* 552F68 */
GLOBAL(const char, dt_whitespace[4]);         /* 371168: "\r\n\t " */
GLOBAL(const char, dt_tokenChars[8]);         /* 37116C: "_.-/{~!+" (besides letters and digits) */
void Con_Printf(const char *fmt, ...);
double atof(const char *s);
void PtrVector_InsertN(void *self, void *pos, int count, const void *value);   /* 1814C0 (stack, stack, ecx, eax) */
enum { DTTOK_START, DTTOK_SPACE, DTTOK_COMMENT, DTTOK_WORD, DTTOK_DONE = 5, DTTOK_EMPTY = 5 + 1, DTTOK_EOF };

/* 0137D0: DT_GetToken - the next word of the detail list into out (whitespace and // comments skipped; 0xFF ends the
 * file).  *status = 7 at the end, 6 for a character that cannot start a word (else left as it was); FALSE then. */
int DT_GetToken(const char **pp, int *status, msvc_string *out)
{
    const unsigned char *s = (const unsigned char *)*pp, *e = s;
    msvc_string tmp;
    int state = DTTOK_START, i;
    while (state != DTTOK_DONE) {
        switch (state) {
        case DTTOK_START:
            e = s = (const unsigned char *)*pp;
            state = DTTOK_SPACE;
            break;
        case DTTOK_SPACE:
            for (;;) {
                for (i = 0; i < 4; i++)
                    if (*s == (unsigned char)dt_whitespace[i]) break;
                if (i == 4) break;
                s++;
            }
            if (*s == 0xFF) {
                *status = DTTOK_EOF;
                state = DTTOK_DONE;
            } else
                state = DTTOK_COMMENT;
            e = s;
            break;
        case DTTOK_COMMENT:
            if (s[0] == '/' && s[1] == '/') {
                s += 2;
                while (*s != '\r' && *s != '\n' && *s != 0xFF) s++;
                state = DTTOK_SPACE;
            } else
                state = DTTOK_WORD;
            break;
        case DTTOK_WORD:
            for (;;) {
                unsigned char c = *e;
                if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) { e++; continue; }
                for (i = 0; i < 8; i++)
                    if (c == (unsigned char)dt_tokenChars[i]) break;
                if (i == 8) break;
                e++;
            }
            if (s == e)
                *status = DTTOK_EMPTY;
            else {
                MSTR_INIT(&tmp);
                MStr_AssignPtr(&tmp, (const char *)s, e - s);
                MStr_AssignSub(out, &tmp, 0, MSTR_NPOS);
                if (tmp.res >= 16 && tmp.bx.ptr) free(tmp.bx.ptr);
            }
            state = DTTOK_DONE;
            break;
        }
    }
    *pp = (const char *)e;
    return *status != DTTOK_EMPTY && *status != DTTOK_EOF;
}

/* 0139A0: DT_ParseDetailList - "texture detailtexture scaleS scaleT" lines into g_detailTextures */
void DT_ParseDetailList(const char *text)
{
    msvc_string texture, detail, number;
    const char *p = 0;
    int state;
    float scaleS = 0, scaleT = 0;
    detailtex_t *info;
    MSTR_INIT(&texture);
    MSTR_INIT(&detail);
    MSTR_INIT(&number);
    state = 0;
    for (;;) {
        int ok = 1;
        if (state == DTTOK_EOF) break;
        switch (state) {
        case 0: p = text; state = 1; continue;
        case 1: ok = DT_GetToken(&p, &state, &texture); if (ok) state = 2; break;
        case 2: ok = DT_GetToken(&p, &state, &detail); if (ok) state = 3; break;
        case 3:
            ok = DT_GetToken(&p, &state, &number);
            if (ok) { scaleS = (float)atof(MSTR(&number)); state = 4; }
            break;
        case 4:
            ok = DT_GetToken(&p, &state, &number);
            if (ok) { scaleT = (float)atof(MSTR(&number)); state = 5; }
            break;
        case 5:
            info = malloc(sizeof(detailtex_t));
            if (info) info = (detailtex_t *)StrPair4_Construct((strpair4 *)info, &texture, &detail, *(int *)&scaleS, *(int *)&scaleT, 0, 0);
            if (g_detailTextures.first && g_detailTextures.last < g_detailTextures.end)
                *g_detailTextures.last++ = info;
            else
                PtrVector_InsertN(&g_detailTextures, g_detailTextures.last, 1, &info);
            state = 1;
            continue;
        }
        if (!ok) {
            if (state == DTTOK_EMPTY) {
                Con_Printf("Error parsing detail texture file.\n");
                break;
            }
        }
    }
    if (number.res >= 16 && number.bx.ptr) free(number.bx.ptr);
    if (detail.res >= 16 && detail.bx.ptr) free(detail.bx.ptr);
    if (texture.res >= 16 && texture.bx.ptr) free(texture.bx.ptr);
}
