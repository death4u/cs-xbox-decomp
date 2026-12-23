/* posteffects_c2.c - shaders and textures of the effects on the finished picture; colors as DWORDs; gamma without change */
#include "posteffects_c2.h"
#include "gammaramp_c2.h"
#include <stdint.h>
void IntVector_PushBack(StateVector *self, const int *value);
void X_GpuMemTextureAlloc(void *texture, const char *file, int line);
#define THIS_FILE "\\Counter-Strike XBox\\GOLDSRC-XBOX\\xbox_cz\\xbox_highdynamicrange.cpp"
enum { D3DTSS_COLORSIGN = 10, D3DTSS_COUNT = 31, D3DTSS_BUMPENVMAT00 = 21 };

/* 0BFA40: PostEffects_Init */
int PostEffects_Init(PostEffects *self)
{
    /* render states without the pixel shader's own (0-56) and without those that are not kept by the library as they are */
    static const struct { int first, last; } renderStates[] = { { 57, 83 }, { 92, 127 }, { 136, 165 } };
    D3DPIXELSHADERDEF def;
    D3DSurface *target;
    D3DSurfaceDesc desc;
    unsigned width, height;
    int i, k;

    memset(&def, 0, sizeof(def));
    def.PSCombinerCount = 0x11103;                       /* three stages */
    def.PSTextureModes = 0x8421;                         /* four projected textures */
    def.PSRGBInputs[0] = 0xC1C8C2C9;                     /* the average of four texels */
    def.PSAlphaInputs[0] = 0xD1D8D2D9;
    def.PSRGBOutputs[0] = def.PSAlphaOutputs[0] = 0xC00;
    def.PSConstant0[0] = def.PSConstant1[0] = 0x40404040;
    def.PSRGBInputs[1] = 0xC1CAC2CB;
    def.PSAlphaInputs[1] = 0xD1DAD2DB;
    def.PSRGBOutputs[1] = def.PSAlphaOutputs[1] = 0xD00;
    def.PSConstant0[1] = def.PSConstant1[1] = 0x40404040;
    def.PSRGBInputs[2] = 0x0C200D20;
    def.PSAlphaInputs[2] = 0x1C301D30;
    def.PSRGBOutputs[2] = def.PSAlphaOutputs[2] = 0xC00;
    def.PSFinalCombinerInputsABCD = 0xC;
    def.PSFinalCombinerInputsEFG = 0x1C80;
    def.PSC0Mapping = 0xFFFFFF20;
    def.PSC1Mapping = 0xFFFFFF31;
    def.PSFinalCombinerConstants = 0x1FF;
    D3D_CreatePixelShader(&def, &self->blurShader);

    memset(&def, 0, sizeof(def));
    def.PSRGBOutputs[0] = def.PSAlphaOutputs[0] = 0xC0;
    def.PSCombinerCount = 0x11101;
    def.PSTextureModes = PS_PROJECT2D;
    def.PSRGBInputs[0] = 0x48200000;                     /* texture times diffuse color */
    def.PSAlphaInputs[0] = 0x58301010;
    def.PSFinalCombinerInputsABCD = 0xC;
    def.PSFinalCombinerInputsEFG = 0x1C80;
    def.PSC0Mapping = def.PSC1Mapping = 0xFFFFFFFF;
    def.PSFinalCombinerConstants = 0x1FF;
    D3D_CreatePixelShader(&def, &self->copyShader);

    target = DEVICE_RENDERTARGET;
    if (target) D3DResource_AddRefInline(target);
    D3DTexture_GetLevelDesc(target, 0, &desc);
    D3DResource_Release(target);
    width = desc.width / 2;
    height = desc.height / 4;
    self->half = D3D_CreateTexture(width, height, desc.format);
    self->quarter = D3D_CreateTexture(width, height / 2, desc.format);
    self->eighth = D3D_CreateTexture(width / 2, height / 2, desc.format);
    X_GpuMemTextureAlloc(self->half, THIS_FILE, 123);
    X_GpuMemTextureAlloc(self->quarter, THIS_FILE, 124);
    X_GpuMemTextureAlloc(self->eighth, THIS_FILE, 125);

    for (i = 0; i < D3DTSS_COUNT; i++)
        if (i != D3DTSS_BUMPENVMAT00) IntVector_PushBack(&g_PostEffects.textureStates, &i);
    for (k = 0; k < 3; k++)
        for (i = renderStates[k].first; i <= renderStates[k].last; i++) IntVector_PushBack(&g_PostEffects.renderStates, &i);
    DynamicGamma_Init(&g_PostEffects.gamma);
    return 0;
}

/* 0BF030: D3D_ResetGammaRamp - before another program starts */
void D3D_ResetGammaRamp(void)
{
    D3DGAMMARAMP ramp;
    setIdentityRamp(&ramp);
    setGammaRamp(&ramp);
}

static inline DWORD colorByte(float c) { return c >= 1.0f ? 255 : c <= 0.0f ? 0 : (DWORD)(int)((xreal)c * 255.0f + 0.5f); }
/* 0BF7B0: FloatColor_ToDword - red, green, blue, alpha of 0..1 to ARGB */
DWORD FloatColor_ToDword(const float *color)
{
    DWORD r = colorByte(color[0]), g = colorByte(color[1]), b = colorByte(color[2]);
    return colorByte(color[3]) << 24 | r << 16 | g << 8 | b;
}

static inline int roundToInt(float f)
{
#if defined(__i386__)
    int n;
    __asm__("cvtss2si %1, %0" : "=r"(n) : "m"(f));
    return n;
#else
    return __builtin_lrintf(f);
#endif
}
static inline float colorLevel(float c) { return c >= 1.0f ? 255.0f : c <= 0.0f ? 0.0f : (float)((xreal)c * 255.0f + 0.5f); }
/* 0BF8F0: FloatColor_ToDwordRounded - sic: it adds a half and then rounds: often one too much, 256 from 254.51 / 255 on */
DWORD FloatColor_ToDwordRounded(const float *color)
{
    return (DWORD)roundToInt(colorLevel(color[2])) | (DWORD)roundToInt(colorLevel(color[3])) << 24 | (DWORD)roundToInt(colorLevel(color[0])) << 16
        | (DWORD)roundToInt(colorLevel(color[1])) << 8;
}
