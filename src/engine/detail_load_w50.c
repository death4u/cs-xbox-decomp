/* detail_load_w50.c - DetailTexture.cpp, loading (agent w50): the default detail texture, the map's detail list
 * (maps/<map>_detail.txt) and the detail textures of the world textures */
#include "xgl_w49.h"
#include "detail_w50.h"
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
