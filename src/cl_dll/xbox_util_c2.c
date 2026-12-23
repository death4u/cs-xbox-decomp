/* xbox_util_c2.c - helpers of the Xbox version around Direct3D and files (decompiled from default.xbe; partly from the samples of the XDK).
 * The D3D_, XG and X functions are external: the Vita port replaces them. */
#include "cbase_c2.h"
typedef struct { int Common, Data, Lock, Format, Size; } D3DTexture;
typedef struct { D3DTexture texture; void *Parent; } D3DSurface;
typedef struct { int Format, Type, Usage, Size, MultiSampleType, Width, Height; } D3DSURFACE_DESC;
typedef struct { int Pitch; void *pBits; } D3DLOCKED_RECT;
typedef struct { int Internal, InternalHigh, Offset, OffsetHigh; void *hEvent; } OVERLAPPED;
enum { E_FAIL_ = 0x80004005, E_OUTOFMEMORY_ = 0x8007000E, ERROR_IO_PENDING = 997 };
#define INVALID_HANDLE ((void *)-1)
int XGBytesPerPixelFromFormat(int format);
void XGSwizzleRect(const void *pSource, int pitch, const void *pRect, void *pDest, int width, int height, const void *pPoint, int bytesPerPixel);
void *XMemAlloc(unsigned size, unsigned attributes);
int XMemFree(void *memory, unsigned attributes);
void XFreeSection(const char *name);
void *CreateFileA(const char *name, unsigned access, int share, void *security, int creation, unsigned flags, void *templateFile);
int GetFileSize(void *file, int *high);
int ReadFile(void *file, void *buffer, int size, int *read, OVERLAPPED *overlapped);
int GetOverlappedResult(void *file, OVERLAPPED *overlapped, int *bytes, int wait);
int GetLastError(void);
int CloseHandle_xb(void *handle);
int GetLanguage_xb(void);
int D3D_EncodeFormat(int width, int height, int depth, int levels, int format, int pitch, int isCube, int isVolume, int *formatWord, int *sizeWord);
void D3D_GetLevelInfo(void *resource, int face, int level, void **bits, int *a, int *b, int *formatWord, int *sizeWord);
D3DSurface *D3D_CreateLevelSurface(void *bits, D3DTexture *parent, int formatWord, int sizeWord);
void D3D_BlockOnResource(void *resource);
int D3DResource_Release(void *resource);
void D3D_DestroyResource(void *resource);

/* 107E30: SwizzleLevel - rearranges a level that was filled row by row into the order of the graphics chip */
void SwizzleLevel(const D3DSURFACE_DESC *desc, const D3DLOCKED_RECT *locked)
{
    int bytesPerPixel = XGBytesPerPixelFromFormat(desc->Format), size = desc->Height * bytesPerPixel * desc->Width;
    void *copy = malloc(size);
    memcpy(copy, locked->pBits, size);
    XGSwizzleRect(copy, 0, NULL, locked->pBits, desc->Width, desc->Height, NULL, bytesPerPixel);
    if (copy) free(copy);
}

/* IDirect3DDevice8::CreateCubeTexture, inlined: X8R8G8B8, one level */
static inline int CreateCubeTexture(int edge, D3DTexture **result)
{
    int formatWord, sizeWord, size = D3D_EncodeFormat(edge, edge, 1, 1, 7, 0, TRUE, FALSE, &formatWord, &sizeWord);
    D3DTexture *texture = XMemAlloc(sizeof(D3DTexture), 0x64800000);
    if (texture) {
        void *memory = XMemAlloc(size, 0xB7800000);
        if (!memory) {
            XMemFree(texture, 0x24800000);
            texture = NULL;
        } else {
            texture->Data = (int)memory & 0x0FFFFFFF;
            texture->Common = 0x1040001;
            texture->Format = formatWord;
            texture->Size = sizeWord;
            texture->Lock = 0;
        }
    }
    *result = texture;
    return texture != NULL;
}

/* IDirect3DSurface8::Release, inlined */
static inline void ReleaseSurface(D3DSurface *surface)
{
    if ((surface->texture.Common & 0xFFFF) == 1) {
        if ((surface->texture.Common & 0x70000) == 0x50000 && surface->Parent) D3DResource_Release(surface->Parent);
        if (!(surface->texture.Common & 0x780000)) {
            D3D_DestroyResource(surface);
            return;
        }
    }
    surface->texture.Common--;
}

/* 107EA0: XBUtil_CreateNormalizationCubeMap - a cube map whose texels are the unit vectors to them, as colors */
int XBUtil_CreateNormalizationCubeMap(D3DTexture **ppCubeMap, unsigned size)
{
    unsigned *pixels, face, x, y;
    if (!CreateCubeTexture(size, ppCubeMap)) return E_FAIL_;
    pixels = malloc(size * size * 4);
    for (face = 0; face < 6; face++) {
        D3DTexture *texture = *ppCubeMap;
        D3DSurface *surface;
        void *bits;
        int a, b, formatWord, sizeWord;
        unsigned *pixel = pixels;
        D3D_GetLevelInfo(texture, face, 0, &bits, &a, &b, &formatWord, &sizeWord);
        surface = D3D_CreateLevelSurface(bits, texture, formatWord, sizeWord);
        for (y = 0; y < size; y++) {
            float h = (xreal)y / (xreal)(size - 1) * 2 - 1.0f;
            for (x = 0; x < size; x++) {
                float w = (xreal)x / (xreal)(size - 1) * 2 - 1.0f;
                xreal nx = 0, ny = 0, nz = 0, scale;
                unsigned color;
                switch (face) {
                case 0: nx = 1; ny = -h; nz = -w; break;
                case 1: nx = -1; ny = -h; nz = w; break;
                case 2: nx = w; ny = 1; nz = h; break;
                case 3: nx = w; ny = -1; nz = -h; break;
                case 4: nx = w; ny = -h; nz = 1; break;
                case 5: nx = -w; ny = -h; nz = -1; break;
                }
                scale = 1.0f / (nz * nz + ny * ny + nx * nx);      /* sic: no square root, so not quite unit vectors */
                nx *= scale;
                ny *= scale;
                nz *= scale;
                color = 0xFF00 - (int)((nx + 1.0f) * -127.5f);
                color = (color << 8) - (int)((ny + 1.0f) * -127.5f);
                color = (color << 8) - (int)((nz + 1.0f) * -127.5f);
                *pixel++ = color;
            }
        }
        D3D_BlockOnResource(surface);
        {
            D3DLOCKED_RECT locked;
            D3D_GetLevelInfo(surface, 0, 0, &locked.pBits, &a, &b, &formatWord, &sizeWord);
            XGSwizzleRect(pixels, 0, NULL, locked.pBits, size, size, NULL, 4);
        }
        ReleaseSurface(surface);
    }
    if (pixels) free(pixels);
    return 0;
}

/* 108230: LoadFileToMemory - the size is rounded up to whole sectors: the file is read without a cache */
int LoadFileToMemory(const char *name, void **ppData, int *pSize)
{
    void *file, *buffer;
    int size, bytes;
    OVERLAPPED overlapped;
    *ppData = NULL;
    *pSize = 0;
    file = CreateFileA(name, 0x80000000, 1, NULL, 3, 0x60000000, NULL);      /* GENERIC_READ, OPEN_EXISTING, OVERLAPPED | NO_BUFFERING */
    if (file == INVALID_HANDLE) return E_FAIL_;
    size = GetFileSize(file, NULL);
    if (size == -1) {
        CloseHandle_xb(file);
        return E_FAIL_;
    }
    size = (unsigned)(size + 2047) / 2048 * 2048;
    buffer = malloc(size);
    if (!buffer) {
        CloseHandle_xb(file);
        return E_OUTOFMEMORY_;
    }
    overlapped.Internal = overlapped.InternalHigh = overlapped.Offset = overlapped.OffsetHigh = 0;
    overlapped.hEvent = NULL;
    if ((!ReadFile(file, buffer, size, NULL, &overlapped) && GetLastError() != ERROR_IO_PENDING) || !GetOverlappedResult(file, &overlapped, &bytes, TRUE)) {
        free(buffer);
        CloseHandle_xb(file);
        return E_FAIL_;
    }
    *ppData = buffer;
    *pSize = bytes;
    CloseHandle_xb(file);
    return 0;
}

typedef struct { char magic[4]; int totalSize, headerSize; D3DTexture textures[9]; } XPRHeader;      /* packed textures */
GLOBAL(XPRHeader, g_DirtyDiscPictures);      /* 7DF580: section DSKERDAT of the executable */
GLOBAL(D3DTexture, g_DirtyDiscTexture);      /* 52747C */
GLOBAL(byte, g_bDirtyDiscTextureLoaded);     /* 55272C */
enum { XC_LANGUAGE_ENGLISH = 1, XC_LANGUAGE_GERMAN = 3, XC_LANGUAGE_FRENCH = 4, XC_LANGUAGE_SPANISH = 5, XC_LANGUAGE_ITALIAN = 6, XC_LANGUAGE_KOREAN = 7 };

/* 108340: DirtyDisc_LoadTexture - "the disc may be dirty or damaged" in the language of the console */
void DirtyDisc_LoadTexture(void)
{
    const D3DTexture *entry;
    int language, picture, dataSize, start, end;
    char *memory;
    if (g_bDirtyDiscTextureLoaded) return;
    dataSize = g_DirtyDiscPictures.totalSize - g_DirtyDiscPictures.headerSize;
    language = GetLanguage_xb();
    if (language == XC_LANGUAGE_ENGLISH) picture = 0;
    else if (language == XC_LANGUAGE_FRENCH) picture = 4;
    else if (language == XC_LANGUAGE_ITALIAN) picture = 2;
    else if (language == XC_LANGUAGE_SPANISH) picture = 1;
    else picture = language == XC_LANGUAGE_KOREAN ? 6 : 0;
    entry = &g_DirtyDiscPictures.textures[picture];
    start = entry->Data;
    end = picture + 1 == 9 ? dataSize : entry[1].Data;
    g_DirtyDiscTexture = *entry;
    g_DirtyDiscTexture.Data = 0;
    memory = XMemAlloc(end - start, 0xBC800000);
    memcpy(memory, (const char *)&g_DirtyDiscPictures + g_DirtyDiscPictures.headerSize + start, end - start);
    /* IDirect3DResource8::Register */
    g_DirtyDiscTexture.Data += (int)memory;
    if ((g_DirtyDiscTexture.Common & 0x70000) != 0x20000) g_DirtyDiscTexture.Data &= 0x0FFFFFFF;
    XFreeSection("DSKERDAT");
    g_bDirtyDiscTextureLoaded = TRUE;
}

/* --- the graphics chip: the parts of the XDK's Direct3D 8 the screen below needs */
typedef struct {
    int BackBufferWidth, BackBufferHeight, BackBufferFormat, BackBufferCount, MultiSampleType, SwapEffect;
    void *hDeviceWindow;
    int Windowed, EnableAutoDepthStencil, AutoDepthStencilFormat, Flags, FullScreen_RefreshRateInHz, FullScreen_PresentationInterval;
    void *BufferSurfaces[3], *DepthStencilSurface;
} D3DPRESENT_PARAMETERS;
typedef struct { float x, y, z, rhw; unsigned diffuse, specular; float u, v; } DirtyDiscVertex;
enum {
    /* the render states the device only keeps until the next drawing call, and those that are one word to the chip */
    D3DRS_ALPHABLENDENABLE = 59, D3DRS_ALPHATESTENABLE = 60, D3DRS_SRCBLEND = 62, D3DRS_DESTBLEND, D3DRS_ZWRITEENABLE, D3DRS_DITHERENABLE, D3DRS_SHADEMODE, D3DRS_COLORWRITEENABLE,
    D3DRS_STENCILZFAIL, D3DRS_STENCILPASS, D3DRS_STENCILFUNC, D3DRS_STENCILREF, D3DRS_STENCILMASK, D3DRS_STENCILWRITEMASK, D3DRS_STIPPLEENABLE = 83,
    D3DRS_FOGENABLE = 92, D3DRS_WRAP0 = 98, D3DRS_LIGHTING = 102, D3DRS_SPECULARENABLE, D3DRS_LOCALVIEWER, D3DRS_COLORVERTEX, D3DRS_MAX = 164,
    NV097_SET_ALPHA_TEST_ENABLE = 0x40300, NV097_SET_BLEND_ENABLE = 0x40304, NV097_SET_DITHER_ENABLE = 0x40310, NV097_SET_BLEND_FUNC_SFACTOR = 0x40344, NV097_SET_BLEND_FUNC_DFACTOR = 0x40348,
    NV097_SET_COLOR_MASK = 0x40358, NV097_SET_DEPTH_MASK = 0x4035C, NV097_SET_STENCIL_MASK = 0x40360, NV097_SET_STENCIL_FUNC = 0x40364, NV097_SET_STENCIL_FUNC_REF = 0x40368, NV097_SET_STENCIL_FUNC_MASK = 0x4036C,
    NV097_SET_STENCIL_OP_ZFAIL = 0x40374, NV097_SET_STENCIL_OP_ZPASS = 0x40378, NV097_SET_SHADE_MODE = 0x4037C, NV097_SET_STIPPLE_CONTROL = 0x4147C,
    D3DTSS_ADDRESSU = 0, D3DTSS_ADDRESSV, D3DTSS_ADDRESSW, D3DTSS_MAGFILTER, D3DTSS_MINFILTER, D3DTSS_MIPFILTER, D3DTSS_MIPMAPLODBIAS, D3DTSS_MAXMIPLEVEL, D3DTSS_MAXANISOTROPY, D3DTSS_COLORKEYOP,
    D3DTSS_COLORSIGN, D3DTSS_ALPHAKILL, D3DTSS_COLOROP, D3DTSS_COLORARG0, D3DTSS_COLORARG1, D3DTSS_COLORARG2, D3DTSS_ALPHAOP, D3DTSS_ALPHAARG0, D3DTSS_ALPHAARG1, D3DTSS_ALPHAARG2,
    D3DTSS_RESULTARG, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTSS_MAX = 32,
    D3DBLEND_ZERO = 0, D3DBLEND_ONE = 1, D3DSHADE_SMOOTH = 0x1D01, D3DSTENCILOP_KEEP = 0x1E00, D3DCMP_NEVER = 0x200, D3DCMP_ALWAYS = 0x207, D3DFILL_SOLID = 0x1B02, D3DCOLORWRITEENABLE_ALL = 0x1010101,
    D3DTADDRESS_CLAMP = 3, D3DTEXF_LINEAR = 2, D3DTOP_DISABLE = 1, D3DTOP_SELECTARG2 = 3, D3DTOP_MODULATE = 4, D3DTA_CURRENT = 1, D3DTA_TEXTURE = 2, D3DTA_TFACTOR = 4,
    D3DDIRTY_RENDERSTATE = 0x320F, D3DDIRTY_ALLSTAGES = 0x800, D3DDIRTY_STAGE0 = 0xC01,
    D3DFMT_X8R8G8B8 = 6, D3DFMT_D24S8 = 0x2C, D3DMULTISAMPLE_NONE = 0x11, D3DSWAPEFFECT_DISCARD = 1, D3DCREATE_HARDWARE_VERTEXPROCESSING = 0x40, D3DCLEAR_TARGET = 0xF0, D3DPT_QUADLIST = 8,
    D3DFVF_DIRTYDISC = 0x1C4,                /* D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX1 */
    THREAD_PRIORITY_TIME_CRITICAL = 15
};
#define CURRENT_THREAD ((void *)-2)
GLOBAL(void *, D3D__pDevice);                /* 316FE8 */
GLOBAL(unsigned, D3D__DirtyFlags);           /* 316FF0 */
GLOBAL(int, D3D__RenderState[D3DRS_MAX]);    /* 316FF8 */
GLOBAL(int, D3D__TextureState[4][D3DTSS_MAX]);    /* 314930 */
int SetThreadPriority_xb(void *thread, int priority);
void Sleep_xb(int milliseconds);
int D3D_CreateDevice(int behaviorFlags, D3DPRESENT_PARAMETERS *params, void **ppDevice);
int D3DDevice_Reset(D3DPRESENT_PARAMETERS *params);
void D3DDevice_Clear(int count, const void *rects, int flags, unsigned color, float z, int stencil);
void D3DDevice_SetRenderState_Simple(int method, int value);
void D3DDevice_SetRenderState_FillMode(int value); void D3DDevice_SetRenderState_ZEnable(int value); void D3DDevice_SetRenderState_StencilEnable(int value); void D3DDevice_SetRenderState_CullMode(int value);
void D3DDevice_SetRenderState_TextureFactor(int value); void D3DDevice_SetRenderState_ZBias(int value); void D3DDevice_SetRenderState_LogicOp(int value); void D3DDevice_SetRenderState_EdgeAntiAlias(int value);
void D3DDevice_SetRenderState_MultiSampleAntiAlias(int value); void D3DDevice_SetRenderState_ShadowFunc(int value); void D3DDevice_SetRenderState_LineWidth(int value); void D3DDevice_SetRenderState_Dxt1NoiseEnable(int value);
void D3DDevice_SetRenderState_YuvEnable(int value);
void D3DDevice_SetVertexShader(int handle); void D3DDevice_SetPixelShader(int handle); void D3DDevice_SetTexture(int stage, void *texture); void D3DDevice_SetTextureState_TexCoordIndex(int stage, int value);
void D3DDevice_DrawVerticesUP(int primitiveType, int vertexCount, const void *vertices, int stride); void D3DDevice_Swap(int flags);

static inline void SetSimpleState(int state, int method, int value)
{
    D3DDevice_SetRenderState_Simple(method, value);
    D3D__RenderState[state] = value;
}

/* 108470: DirtyDisc_ShowScreen - reading from the disc failed: shows the message for ever; works in every state of the game
 * (Ghidra shows the second half as 1086C0) */
void DirtyDisc_ShowScreen(void)
{
    void *device;
    D3DPRESENT_PARAMETERS params;
    DirtyDisc_LoadTexture();
    SetThreadPriority_xb(CURRENT_THREAD, THREAD_PRIORITY_TIME_CRITICAL);

    memset(&params, 0, sizeof(params));
    params.BackBufferWidth = 640;
    params.BackBufferHeight = 480;
    params.BackBufferFormat = D3DFMT_X8R8G8B8;
    params.BackBufferCount = 1;
    params.MultiSampleType = D3DMULTISAMPLE_NONE;
    params.SwapEffect = D3DSWAPEFFECT_DISCARD;
    params.EnableAutoDepthStencil = TRUE;
    params.AutoDepthStencilFormat = D3DFMT_D24S8;
    params.FullScreen_PresentationInterval = 1;
    if (!D3D__pDevice)
        D3D_CreateDevice(D3DCREATE_HARDWARE_VERTEXPROCESSING, &params, &device);
    else
        D3DDevice_Reset(&params);
    D3DDevice_Clear(0, NULL, D3DCLEAR_TARGET, 0xFF00FF00, 1.0f, 0);

    SetSimpleState(D3DRS_ALPHABLENDENABLE, NV097_SET_BLEND_ENABLE, FALSE);
    SetSimpleState(D3DRS_ALPHATESTENABLE, NV097_SET_ALPHA_TEST_ENABLE, FALSE);
    SetSimpleState(D3DRS_SRCBLEND, NV097_SET_BLEND_FUNC_SFACTOR, D3DBLEND_ONE);
    SetSimpleState(D3DRS_DESTBLEND, NV097_SET_BLEND_FUNC_DFACTOR, D3DBLEND_ZERO);
    SetSimpleState(D3DRS_ZWRITEENABLE, NV097_SET_DEPTH_MASK, FALSE);
    SetSimpleState(D3DRS_DITHERENABLE, NV097_SET_DITHER_ENABLE, FALSE);
    SetSimpleState(D3DRS_SHADEMODE, NV097_SET_SHADE_MODE, D3DSHADE_SMOOTH);
    SetSimpleState(D3DRS_COLORWRITEENABLE, NV097_SET_COLOR_MASK, D3DCOLORWRITEENABLE_ALL);
    SetSimpleState(D3DRS_STENCILZFAIL, NV097_SET_STENCIL_OP_ZFAIL, D3DSTENCILOP_KEEP);
    SetSimpleState(D3DRS_STENCILPASS, NV097_SET_STENCIL_OP_ZPASS, D3DSTENCILOP_KEEP);
    SetSimpleState(D3DRS_STENCILFUNC, NV097_SET_STENCIL_FUNC, D3DCMP_ALWAYS);
    SetSimpleState(D3DRS_STENCILREF, NV097_SET_STENCIL_FUNC_REF, 0);
    SetSimpleState(D3DRS_STENCILMASK, NV097_SET_STENCIL_FUNC_MASK, -1);
    SetSimpleState(D3DRS_STENCILWRITEMASK, NV097_SET_STENCIL_MASK, -1);
    SetSimpleState(D3DRS_STIPPLEENABLE, NV097_SET_STIPPLE_CONTROL, FALSE);
    D3D__RenderState[D3DRS_FOGENABLE] = FALSE;
    D3D__RenderState[D3DRS_WRAP0] = 0;
    D3D__RenderState[D3DRS_LIGHTING] = FALSE;
    D3D__RenderState[D3DRS_SPECULARENABLE] = TRUE;
    D3D__RenderState[D3DRS_LOCALVIEWER] = TRUE;
    D3D__RenderState[D3DRS_COLORVERTEX] = TRUE;
    D3D__DirtyFlags |= D3DDIRTY_RENDERSTATE;
    D3DDevice_SetRenderState_FillMode(D3DFILL_SOLID);
    D3DDevice_SetRenderState_ZEnable(FALSE);
    D3DDevice_SetRenderState_StencilEnable(FALSE);
    D3DDevice_SetRenderState_CullMode(0);
    D3DDevice_SetRenderState_TextureFactor(0);
    D3DDevice_SetRenderState_ZBias(0);
    D3DDevice_SetRenderState_LogicOp(0);
    D3DDevice_SetRenderState_EdgeAntiAlias(FALSE);
    D3DDevice_SetRenderState_MultiSampleAntiAlias(FALSE);
    D3DDevice_SetRenderState_ShadowFunc(D3DCMP_NEVER);
    D3DDevice_SetRenderState_LineWidth(0);
    D3DDevice_SetRenderState_Dxt1NoiseEnable(FALSE);
    D3DDevice_SetRenderState_YuvEnable(FALSE);
    D3DDevice_SetVertexShader(D3DFVF_DIRTYDISC);
    D3DDevice_SetPixelShader(0);
    for (int stage = 0; stage < 4; stage++)
        D3DDevice_SetTexture(stage, NULL);
    for (int stage = 0; stage < 4; stage++) {
        D3D__TextureState[stage][D3DTSS_COLOROP] = D3DTOP_DISABLE;
        D3D__TextureState[stage][D3DTSS_ALPHAOP] = D3DTOP_DISABLE;
    }
    D3D__DirtyFlags |= D3DDIRTY_ALLSTAGES;

    if (g_bDirtyDiscTextureLoaded) {
        /* the middle of the picture (its size is stored as powers of 2 in the format word) on 544 x 384 of the screen */
        unsigned width = 1 << (g_DirtyDiscTexture.Format >> 20 & 15), height = 1 << (g_DirtyDiscTexture.Format >> 24 & 15);
        float left = (544.0f - (xreal)width) * -0.5f / width, top = (384.0f - (xreal)height) * -0.5f / height;
        float right = 1.0f - left, bottom = 1.0f - top;
        int *state = D3D__TextureState[0];
        D3DDevice_SetTexture(0, &g_DirtyDiscTexture);
        state[D3DTSS_ADDRESSU] = state[D3DTSS_ADDRESSV] = state[D3DTSS_ADDRESSW] = D3DTADDRESS_CLAMP;
        state[D3DTSS_MAGFILTER] = state[D3DTSS_MINFILTER] = state[D3DTSS_MIPFILTER] = D3DTEXF_LINEAR;
        state[D3DTSS_MIPMAPLODBIAS] = 0;
        state[D3DTSS_MAXMIPLEVEL] = 0;
        state[D3DTSS_MAXANISOTROPY] = 1;
        state[D3DTSS_COLORKEYOP] = 0;
        state[D3DTSS_COLORSIGN] = 0;
        state[D3DTSS_ALPHAKILL] = 0;
        state[D3DTSS_COLOROP] = D3DTOP_MODULATE;
        state[D3DTSS_COLORARG0] = D3DTA_TFACTOR;
        state[D3DTSS_COLORARG1] = D3DTA_TEXTURE;
        state[D3DTSS_COLORARG2] = D3DTA_CURRENT;
        state[D3DTSS_ALPHAOP] = D3DTOP_SELECTARG2;
        state[D3DTSS_ALPHAARG0] = D3DTA_TFACTOR;
        state[D3DTSS_ALPHAARG1] = D3DTA_TEXTURE;
        state[D3DTSS_ALPHAARG2] = D3DTA_CURRENT;
        state[D3DTSS_RESULTARG] = D3DTA_CURRENT;
        state[D3DTSS_TEXTURETRANSFORMFLAGS] = 0;
        D3D__DirtyFlags |= D3DDIRTY_STAGE0;
        D3DDevice_SetTextureState_TexCoordIndex(0, 0);
        DirtyDiscVertex quad[4] = {
            { 48, 48, 0, 1, 0xFF00FF00, 0, left, top }, { 592, 48, 0, 1, 0xFF00FF00, 0, right, top },
            { 592, 432, 0, 1, 0xFF00FF00, 0, right, bottom }, { 48, 432, 0, 1, 0xFF00FF00, 0, left, bottom },
        };
        D3DDevice_DrawVerticesUP(D3DPT_QUADLIST, 4, quad, sizeof(quad[0]));
    }
    D3DDevice_Swap(0);
    for (;;)
        Sleep_xb(1000);
}
