#ifndef D3D_TYPES_C2_H
#define D3D_TYPES_C2_H
/* d3d_types_c2.h - what the engine part of the Xbox version uses of Direct3D 8 (external: the Vita renderer replaces it) */
#if defined(DECOMP_TEST) && defined(__i386__)
#define STDCALL __attribute__((stdcall))
#else
#define STDCALL
#endif
typedef struct { unsigned Common, Data, Lock; } D3DResource;            /* reference count and type, address, last use by the GPU */
typedef struct { D3DResource resource; int Format, Size; } D3DTexture;
typedef struct { D3DTexture texture; D3DTexture *parent; } D3DSurface;
typedef struct D3DDevice_s D3DDevice;
GLOBAL(D3DDevice *, D3D__pDevice);              /* 316FE8 */
enum { D3DRS_PRESENTATIONINTERVAL = 127 };
GLOBAL(unsigned, D3D__RenderState[]);           /* 316FF8 */
#define D3DPRESENT_INTERVAL_IMMEDIATE_ONE 0x80000001
enum { D3DFMT_YUY2 = 0x24 };
GLOBAL(unsigned, g_iPresentationInterval);      /* 553650 */
void *XMemAlloc(unsigned size, unsigned attributes);
int XMemFree(void *memory, unsigned attributes);
int D3D_EncodeFormat(int width, int height, int depth, int levels, int format, int pitch, int isCube, int isVolume, int *formatWord, int *sizeWord);
void D3D_GetLevelInfo(void *resource, int face, int level, void **bits, int *a, int *b, int *formatWord, int *sizeWord);
D3DSurface *D3D_CreateLevelSurface(void *bits, D3DTexture *parent, int formatWord, int sizeWord);
int D3DResource_Release(void *resource);
void D3D_DestroyResource(void *resource);
void D3DDevice_EnableOverlay(int enable);
void D3DDevice_UpdateOverlay(D3DSurface *surface, const int *source, const int *destination, int enableColorKey, int colorKey);

/* IDirect3DResource8::Release, inlined: "Common" holds the count, the type (5: a surface, which also holds its texture) and the
 * references of the device */
static inline void D3DResource_ReleaseInline(D3DResource *resource)
{
    if ((resource->Common & 0xFFFF) == 1) {
        if ((resource->Common & 0x70000) == 0x50000 && ((D3DSurface *)resource)->parent) D3DResource_Release(((D3DSurface *)resource)->parent);
        if (!(resource->Common & 0x780000)) {
            D3D_DestroyResource(resource);
            return;
        }
    }
    resource->Common--;
}
/* IDirect3DResource8::Register, inlined: a resource from a file; its data begins at "base" (a push buffer keeps the virtual address) */
static inline void D3DResource_Register(D3DResource *resource, const void *base)
{
    unsigned data = resource->Data + (unsigned)base;
    if ((resource->Common & 0x70000) != 0x20000) data &= 0x0FFFFFFF;
    resource->Data = data;
    resource->Common++;
}
/* D3DDevice_SetTexture(stage, NULL), inlined */
GLOBAL(unsigned, D3D__DirtyFlags);              /* 316FF0 */
GLOBAL(unsigned, D3D__PushBufferSegmentSize);   /* 3181A4 */
unsigned *D3D_MakeRequestedSpace(unsigned requested, unsigned minimum);
static inline void D3DDevice_ClearTexture(int stage)
{
    unsigned *device = (unsigned *)D3D__pDevice, *put;
    D3DResource *old = *(D3DResource **)&device[0xF88 / 4 + stage];
    if (old) {
        old->Lock = device[0x2C / 4];           /* the GPU may still use it: until this fence */
        old->Common -= 0x80000;
        if (!(old->Common & 0x78FFFF)) D3D_DestroyResource(old);
    }
    device[0xF88 / 4 + stage] = 0;
    put = (unsigned *)device[0];
    if (put >= (unsigned *)device[1]) put = D3D_MakeRequestedSpace(D3D__PushBufferSegmentSize, D3D__PushBufferSegmentSize >> 1);
    put[0] = 0x41B0C + 0x40 * stage;            /* NV097_SET_TEXTURE_CONTROL0: off */
    put[1] = 0;
    device[0] = (unsigned)(put + 2);
    device[0xC / 4 + stage] = 0x80000000;
    D3D__DirtyFlags |= 0x4800;
}
static inline int D3DDevice_GetOverlayUpdateStatus(void)
{
    const int *device = (const int *)D3D__pDevice;
    return device[0x2410 / 4] != device[0x1DE8 / 4];
}
#endif
