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
