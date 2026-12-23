#ifndef POSTEFFECTS_C2_H
#define POSTEFFECTS_C2_H
/* posteffects_c2.h - what happens to the finished 3D picture on the Xbox: the bloom (r_posteffects, 0C06D0-0C2160) and the "dynamic
 * gamma", an adaptation of contrast to the brightness of the picture */
#include "world_mesh_c2.h"
typedef struct { D3DResource resource; DWORD Format, Size; } D3DTexture;
typedef struct { D3DTexture texture; D3DTexture *Parent; } D3DSurface;
typedef struct { int format, type, usage, size, multiSample; unsigned width, height; } D3DSurfaceDesc;
#define D3DCOMMON_TEXTURE 0x01040001         /* reference count 1, type, created by D3D */
enum { XALLOC_D3D_TEXTURE = (int)0xB7800000 };
/* a shader object of its own: the header, then the definition */
typedef struct { D3DPixelShader shader; D3DPIXELSHADERDEF def; } D3DPixelShaderObject;
_Static_assert(sizeof(D3DPixelShaderObject) == 0xFC, "D3DPixelShaderObject");

/* 553A0C.  Each frame the picture is drawn into a small gray texture; in the next frames the CPU reads it back */
typedef struct {
    D3DPixelShaderObject *grayShader;        /* 000: colors to brightness */
    float histogram[256];                    /* 004: share of the pixels with each brightness */
    float darkTarget, lightTarget, averageTarget;    /* 404: of this picture; 0..1 */
    D3DTexture *smallTexture;                /* 410 */
    byte *smallPixels;                       /* 414: a copy in ordinary memory */
    D3DPixelShaderObject *tableShader;       /* 418: the look-up in the table, for pictures that the ramp does not reach */
    D3DTexture *table;                       /* 41C: 64 x 64, two brightness values per texel */
    D3DTexture *frontBuffer;                 /* 420 */
    float dark, light, average;              /* 424: they follow the targets slowly */
    int enabled;                             /* 430 */
} DynamicGamma;
_Static_assert(__builtin_offsetof(DynamicGamma, smallTexture) == 0x410 && sizeof(DynamicGamma) == 0x434, "DynamicGamma");
typedef struct { int allocator, *begin, *end, *capacity; } StateVector;
/* 5539F8 */
typedef struct {
    byte wantTable, ready;
    D3DTexture *half, *quarter, *eighth;     /* 004: width / height: 1/2 1/4, 1/2 1/8, 1/4 1/8 */
    int _x10;
    DynamicGamma gamma;                      /* 014 */
    D3DPixelShaderObject *blurShader, *copyShader;       /* 448 */
    StateVector textureStates, renderStates;   /* 450: the states that the effects must put back */
} PostEffects;
_Static_assert(__builtin_offsetof(PostEffects, blurShader) == 0x448 && sizeof(PostEffects) == 0x470, "PostEffects");
GLOBAL(PostEffects, g_PostEffects);          /* 5539F8 */
GLOBAL(cvar_t, cl_dynamicgamma);             /* 37A2F0 */
GLOBAL(cvar_t, cl_dynamicgamma_bias);
GLOBAL(cvar_t, cl_dynamicgamma_darkclamp);
GLOBAL(cvar_t, cl_dynamicgamma_lightclamp);
GLOBAL(cvar_t, cl_dynamicgamma_darkadjustdt);
GLOBAL(cvar_t, cl_dynamicgamma_lightadjustdt);
GLOBAL(cvar_t, cl_dynamicgamma_contrastadjustdt);
GLOBAL(cvar_t, cl_dynamicgamma_darkthreshold);
GLOBAL(cvar_t, cl_dynamicgamma_lightthreshold);

int PostEffects_Init(PostEffects *self);
void DynamicGamma_Init(DynamicGamma *self);
void DynamicGamma_Frame(DynamicGamma *self);
void DynamicGamma_DrawSmall(DynamicGamma *self, D3DTexture *source, unsigned scaleX, unsigned scaleY);
void DynamicGamma_Measure(DynamicGamma *self);
void DynamicGamma_Adapt(DynamicGamma *self, float frametime);
void DynamicGamma_SetRamp(DynamicGamma *self);
void DynamicGamma_BindTable(DynamicGamma *self);
void D3D_ResetGammaRamp(void);
DWORD FloatColor_ToDword(const float *color);
DWORD FloatColor_ToDwordRounded(const float *color);

int D3D_EncodeFormat(int width, int height, int depth, int levels, int format, int pitch, int isCube, int isVolume, DWORD *formatWord, DWORD *sizeWord);
void D3D_GetLevelInfo(void *resource, int face, int level, void **bits, unsigned *rowPitch, int *slicePitch, DWORD *formatWord, DWORD *sizeWord);
void D3DTexture_GetLevelDesc(void *texture, int level, D3DSurfaceDesc *desc);
unsigned D3DResource_AddRef(void *resource);
unsigned GetTickCount(void);

/* inlined by the compiler from the XDK's d3d8.h */
static inline void *D3DResource_AddRefInline(void *resource)
{
    D3DResource *r = resource;
    if (!(r->Common & 0xFFFF) && (r->Common & 0x70000) == 0x50000 && ((D3DSurface *)r)->Parent) D3DResource_AddRef(((D3DSurface *)r)->Parent);
    r->Common++;
    return r;
}
static inline D3DTexture *D3D_CreateTexture(int width, int height, int format)
{
    DWORD formatWord, sizeWord;
    int size = D3D_EncodeFormat(width, height, 1, 1, format, 0, FALSE, FALSE, &formatWord, &sizeWord);
    D3DTexture *texture = XMemAlloc(sizeof(D3DTexture), XALLOC_D3D_ZEROED);
    if (texture) {
        void *data = XMemAlloc(size, XALLOC_D3D_TEXTURE);
        if (!data) {
            XMemFree(texture, XALLOC_D3D);
            return NULL;
        }
        texture->resource.Common = D3DCOMMON_TEXTURE;
        texture->resource.Data = PHYSICAL_ADDRESS(data);
        texture->resource.Lock = 0;
        texture->Format = formatWord;
        texture->Size = sizeWord;
    }
    return texture;
}
/* NULL and "slot" unchanged if there is no memory */
static inline void D3D_CreatePixelShader(const D3DPIXELSHADERDEF *def, D3DPixelShaderObject **slot)
{
    D3DPixelShaderObject *object = XMemAlloc(sizeof(D3DPixelShaderObject), XALLOC_D3D);
    if (object) {
        object->shader.refCount = 1;
        object->shader._x4 = 1;
        object->shader.def = &object->def;
        object->def = *def;
        *slot = object;
    }
}
#define DEVICE_AT(offset, type) (*(type *)((byte *)D3D__pDevice + (offset)))
#define DEVICE_RENDERTARGET DEVICE_AT(0x1A04, D3DSurface *)
#define DEVICE_DEPTHSTENCIL DEVICE_AT(0x1A08, D3DSurface *)
#define DEVICE_FRONTBUFFER DEVICE_AT(0x1A14, D3DTexture *)
#endif
