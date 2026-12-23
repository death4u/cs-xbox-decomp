/* dynamicgamma_c2.c - the "dynamic gamma" of the Xbox version (cl_dynamicgamma): a histogram of a small copy of the picture gives its darkest
 * and lightest parts, and the gamma ramp of the video output is stretched between them */
#include "posteffects_c2.h"
#include "gammaramp_c2.h"
#include "xmath_c2.h"
enum { D3DFMT_G8B8 = 0x28, D3DFMT_LIN_L8 = 0x13, D3DTEXF_POINT = 1, D3DFVF_XYZRHW_TEX1 = 0x104, D3DTADDRESS_CLAMP_ = 3, D3DPT_QUADLIST_ = 8, D3DRS_ZENABLE_ = 143 };
enum { D3DTSS_COLORKEYOP = 9, D3DTSS_COLORSIGN = 10, D3DTSS_ALPHAKILL = 11, D3DTSS_TEXTURETRANSFORMFLAGS = 21 };
enum { NV_ALPHATESTENABLE = 0x40300, NV_ALPHABLENDENABLE = 0x40304 };
enum { GAMMA_DRAW, GAMMA_WAIT, GAMMA_REST };
#define TABLE_SIZE 64
void D3DDevice_SetScreenSpaceOffset(float x, float y);
D3DSurface *D3D_CreateLevelSurface(void *bits, D3DTexture *parent, DWORD formatWord, DWORD sizeWord);
void D3DDevice_SetRenderTarget(D3DSurface *surface, D3DSurface *depthStencil);
void D3DDevice_SetTextureState_TexCoordIndex(int stage, int value);
int D3DResource_IsBusy(void *resource);
int XG_EncodeFormat(byte isCube, int height, int width, int depth, int levels, int format, int pitch, int isVolume, DWORD *formatWord, DWORD *sizeWord);
void XGSwizzleRect(const void *source, int pitch, const void *rect, void *dest, int width, int height, const void *point, int bytesPerPixel);
GLOBAL(const D3DPIXELSHADERDEF, g_GammaGrayShaderDef);       /* 37A3A8 */
GLOBAL(const D3DPIXELSHADERDEF, g_GammaTableShaderDef);      /* 37A200 */
GLOBAL(D3DPixelShaderObject *, g_pGammaShader);              /* 552050: the table for other users */
GLOBAL(D3DTexture *, g_pGammaTable);                         /* 552054 */
GLOBAL(byte, g_bGammaShader);                                /* 552058 */
GLOBAL(int, s_nGammaState);                                  /* 5BD990 */
GLOBAL(unsigned, s_nGammaScaleX);                            /* 5BD98C */
GLOBAL(unsigned, s_nGammaScaleY);                            /* 5BD988 */
GLOBAL(unsigned short, s_GammaTable[TABLE_SIZE][TABLE_SIZE]);    /* 5D14C8 */
GLOBAL(float, s_flLastGammaTime);                            /* 5D34C8 */
GLOBAL(int, s_bLastGammaTimeInit);                           /* 5D34CC, bit 0 */
GLOBAL(int, g_bLauncherUI);                                  /* 551854 */
GLOBAL(int, g_bUIScreenChange);                              /* 5523F0 */

/* 0BDE40: DynamicGamma_Init */
void DynamicGamma_Init(DynamicGamma *self)
{
    self->dark = 0;
    self->light = 1.0f;
    self->average = 0.5f;
    D3D_CreatePixelShader(&g_GammaGrayShaderDef, &self->grayShader);
    D3D_CreatePixelShader(&g_GammaTableShaderDef, &self->tableShader);
    self->smallTexture = NULL;
    self->smallPixels = NULL;
    memset(self->histogram, 0, sizeof(self->histogram));
    self->darkTarget = self->lightTarget = self->averageTarget = 0;
    self->enabled = TRUE;
    self->table = D3D_CreateTexture(TABLE_SIZE, TABLE_SIZE, D3DFMT_G8B8);
    self->frontBuffer = D3DResource_AddRefInline(DEVICE_FRONTBUFFER);
    g_pGammaShader = self->tableShader;
    g_pGammaTable = self->table;
}

/* 0BDFC0: DynamicGamma_Frame */
void DynamicGamma_Frame(DynamicGamma *self)
{
    float now = (xreal)GetTickCount() * 0.001f, frametime;
    if (!(s_bLastGammaTimeInit & 1)) {                               /* a static local variable */
        s_bLastGammaTimeInit |= 1;
        s_flLastGammaTime = now;
    }
    switch (s_nGammaState) {
    case GAMMA_DRAW: {
        D3DSurfaceDesc desc;
        D3DTexture source;                                           /* the front buffer once more, as a texture without type "surface" */
        D3DTexture_GetLevelDesc(self->frontBuffer, 0, &desc);
        memset(&source, 0, sizeof(source));
        XG_EncodeFormat(FALSE, desc.height, desc.width, 1, 1, desc.format, desc.width * 4, FALSE, &source.Format, &source.Size);
        source.resource.Common = 0x40001;
        source.resource.Data = self->frontBuffer->resource.Data;
        source.resource.Lock = 0;
        DynamicGamma_DrawSmall(self, &source, 16, 16);
        s_nGammaState = GAMMA_WAIT;
        break;
    }
    case GAMMA_WAIT:
        if (!self->smallTexture || !D3DResource_IsBusy(self->smallTexture)) s_nGammaState = GAMMA_REST;
        break;
    case GAMMA_REST:
        s_nGammaState = GAMMA_DRAW;
        break;
    }
    frametime = (xreal)now - s_flLastGammaTime;
    s_flLastGammaTime = now;
    DynamicGamma_Measure(self);
    DynamicGamma_Adapt(self, frametime);
    if (self->enabled == TRUE && !g_bLauncherUI && !g_bUIScreenChange)
        DynamicGamma_SetRamp(self);
    else {
        D3DGAMMARAMP ramp;
        setIdentityRamp(&ramp);
        setGammaRamp(&ramp);
    }
    g_bGammaShader = TRUE;
}

static inline int isLinearFormat(int format)         /* swizzled and compressed textures have coordinates of 0..1, the others texels */
{
    switch (format) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 0xB: case 0x19: case 0x1A: case 0x27: case 0x28: case 0x29: case 0x2A: case 0x2B:
    case 0x2C: case 0x2D: case 0x32: case 0x33: case 0x38: case 0x39: case 0x3A: case 0x3B: case 0x3C: return FALSE;
    }
    return TRUE;
}

/* 0BE1D0: DynamicGamma_DrawSmall - the picture "source" in gray into the small texture, whose size is 1 / scale of it */
void DynamicGamma_DrawSmall(DynamicGamma *self, D3DTexture *source, unsigned scaleX, unsigned scaleY)
{
    D3DSurface *oldTarget = DEVICE_RENDERTARGET, *oldDepth, *surface;
    D3DSurfaceDesc from, to;
    DWORD formatWord, sizeWord;
    void *bits;
    unsigned pitch;
    int slicePitch;
    float width, height, u, v;
    struct { float x, y, z, rhw, u, v; } quad[4];
    if (oldTarget) D3DResource_AddRefInline(oldTarget);
    oldDepth = DEVICE_DEPTHSTENCIL;
    if (oldDepth) D3DResource_AddRefInline(oldDepth);
    D3DDevice_SetScreenSpaceOffset(-0.5f, -0.5f);
    D3DTexture_GetLevelDesc(source, 0, &from);
    if (!self->smallTexture || s_nGammaScaleX != scaleX || s_nGammaScaleY != scaleY) {
        s_nGammaScaleX = scaleX;
        s_nGammaScaleY = scaleY;
        if (self->smallTexture) D3DResource_Release(self->smallTexture);
        self->smallTexture = D3D_CreateTexture(from.width / scaleX, from.height / scaleY, D3DFMT_LIN_L8);
        D3DTexture_GetLevelDesc(self->smallTexture, 0, &to);
        if (self->smallPixels) free(self->smallPixels);
        self->smallPixels = malloc(to.size);
    }
    D3D_GetLevelInfo(self->smallTexture, 0, 0, &bits, &pitch, &slicePitch, &formatWord, &sizeWord);
    surface = D3D_CreateLevelSurface(bits, self->smallTexture, formatWord, sizeWord);
    D3DDevice_SetRenderTarget(surface, NULL);
    D3DResource_Release(surface);
    D3DTexture_GetLevelDesc(self->smallTexture, 0, &to);

    D3D__DirtyFlags |= 0x1200;
    D3D__RenderState[D3DRS_LIGHTING] = FALSE;
    D3DDevice_SetRenderState_FillMode(D3DFILL_SOLID);
    D3DDevice_SetRenderState_Simple(NV_ALPHATESTENABLE, FALSE);
    D3D__RenderState[D3DRS_ALPHATESTENABLE] = FALSE;
    D3DDevice_SetRenderState_ZEnable(FALSE);
    D3DDevice_SetRenderState_StencilEnable(FALSE);
    D3D__DirtyFlags |= 0x2000;
    D3D__RenderState[D3DRS_FOGENABLE] = FALSE;
    D3DDevice_SetRenderState_Simple(NV_ALPHABLENDENABLE, FALSE);
    D3D__RenderState[D3DRS_ALPHABLENDENABLE] = FALSE;
    D3DDevice_SetTexture(0, source);
    D3D__DirtyFlags |= 0xC00;
    D3D__TextureState[0][D3DTSS_COLOROP] = D3DTOP_DISABLE;
    D3D__TextureState[0][D3DTSS_ALPHAOP] = D3DTOP_DISABLE;
    D3D__TextureState[0][D3DTSS_TEXTURETRANSFORMFLAGS] = 0;
    D3DDevice_SetTextureState_TexCoordIndex(0, 0);
    D3D__TextureState[0][D3DTSS_ADDRESSU] = D3DTADDRESS_CLAMP;
    D3D__TextureState[0][D3DTSS_ADDRESSV] = D3DTADDRESS_CLAMP;
    D3D__TextureState[0][D3DTSS_MAXMIPLEVEL] = 0;
    D3D__TextureState[0][D3DTSS_MIPFILTER] = 0;
    D3D__TextureState[0][D3DTSS_MINFILTER] = D3DTEXF_POINT;
    D3D__TextureState[0][D3DTSS_MAGFILTER] = D3DTEXF_POINT;
    D3D__TextureState[0][D3DTSS_COLORKEYOP] = 0;
    D3D__TextureState[0][D3DTSS_COLORSIGN] = 0;
    D3D__TextureState[0][D3DTSS_ALPHAKILL] = 0;
    D3D__DirtyFlags |= 1;
    D3DDevice_SetPixelShader(self->grayShader);
    D3DDevice_SetVertexShader(D3DFVF_XYZRHW_TEX1);

    width = to.width;
    height = to.height;
    u = from.width;
    v = from.height;
    if (!isLinearFormat(from.format)) u = v = 1.0f;
    quad[0].x = 0;     quad[0].y = 0;      quad[0].z = 1.0f; quad[0].rhw = 1.0f; quad[0].u = 0; quad[0].v = 0;
    quad[1].x = width; quad[1].y = 0;      quad[1].z = 1.0f; quad[1].rhw = 1.0f; quad[1].u = u; quad[1].v = 0;
    quad[2].x = width; quad[2].y = height; quad[2].z = 1.0f; quad[2].rhw = 1.0f; quad[2].u = u; quad[2].v = v;
    quad[3].x = 0;     quad[3].y = height; quad[3].z = 1.0f; quad[3].rhw = 1.0f; quad[3].u = 0; quad[3].v = v;
    D3DDevice_DrawVerticesUP(D3DPT_QUADLIST_, 4, quad, sizeof(quad[0]));
    D3DDevice_SetRenderTarget(oldTarget, oldDepth);
    if (oldTarget) D3DResource_Release(oldTarget);
    if (oldDepth) D3DResource_Release(oldDepth);
    D3DDevice_SetTexture(0, NULL);
    D3DDevice_SetScreenSpaceOffset(0, 0);
    D3DDevice_SetPixelShader(NULL);
}

/* 0BE760: DynamicGamma_Measure - the histogram of the small picture and what follows from it */
void DynamicGamma_Measure(DynamicGamma *self)
{
    D3DSurfaceDesc desc;
    void *bits;
    unsigned pitch, x, y;
    int slicePitch, i;
    DWORD formatWord, sizeWord;
    xreal sum;
    memset(self->histogram, 0, sizeof(self->histogram));
    self->darkTarget = self->lightTarget = self->averageTarget = 0;
    D3DTexture_GetLevelDesc(self->smallTexture, 0, &desc);
    D3D_GetLevelInfo(self->smallTexture, 0, 0, &bits, &pitch, &slicePitch, &formatWord, &sizeWord);
    memcpy(self->smallPixels, bits, desc.size);
    for (y = 0; y < desc.height; y++)
        for (x = 0; x < desc.width; x++) self->histogram[self->smallPixels[y * pitch + x]] += 1.0f;
    for (sum = 0, i = 0; i < 256; i++) sum += self->histogram[i];
    if (sum != 0) {
        xreal scale = 1.0f / sum;
        for (i = 0; i < 256; i++) self->histogram[i] = scale * self->histogram[i];
    }
    for (sum = 0, i = 0; i < 256; i++) {
        sum += self->histogram[i];
        if (sum >= cl_dynamicgamma_darkthreshold.value) {
            self->darkTarget = (xreal)i * (float)(1 / 255.0);
            break;
        }
    }
    for (sum = 0, i = 255; i >= 0; i--) {
        sum += self->histogram[i];
        if (sum >= cl_dynamicgamma_lightthreshold.value) {
            self->lightTarget = (xreal)i * (float)(1 / 255.0);
            break;
        }
    }
    self->averageTarget = 0;
    for (i = 0; i < 256; i++) self->averageTarget = (xreal)i * self->histogram[i] + self->averageTarget;
    self->averageTarget = (xreal)self->averageTarget * (float)(1 / 255.0);
}

static inline void approach(float *value, float target, float slower, float faster, float frametime)
{
    if ((xreal)*value - 0.01f > target) *value = *value - (xreal)slower * frametime;
    else if ((xreal)*value + 0.01f < target) *value = (xreal)faster * frametime + *value;
}
static inline void clampTo(float *value, float low, float high)
{
    if (*value < low) *value = low;
    else if (*value > high) *value = high;
}

/* 0BE960: DynamicGamma_Adapt - like the eye, slowly */
void DynamicGamma_Adapt(DynamicGamma *self, float frametime)
{
    approach(&self->dark, self->darkTarget, cl_dynamicgamma_darkadjustdt.value, cl_dynamicgamma_lightadjustdt.value, frametime);
    approach(&self->light, self->lightTarget, cl_dynamicgamma_darkadjustdt.value, cl_dynamicgamma_lightadjustdt.value, frametime);
    approach(&self->average, self->averageTarget, cl_dynamicgamma_contrastadjustdt.value, cl_dynamicgamma_contrastadjustdt.value, frametime);
    clampTo(&self->dark, 0, 1.0f);
    clampTo(&self->light, cl_dynamicgamma_darkclamp.value, 1.0f);    /* the names are the wrong way round: the lightest part is at least this */
    clampTo(&self->dark, 0, cl_dynamicgamma_lightclamp.value);
    if (self->dark > self->average) self->average = self->dark;
    else if (self->average > self->light) self->average = self->light;
}

static inline byte levelToByte(xreal level) { return (int)(level * 255.0f + 0.5f); }

/* 0BEB70: DynamicGamma_SetRamp - the ramp of the video output, and its inverse as a texture: with it the menus keep their colors.
 * Port: both only change when dark, light and average do; the original computes 512 powers and swizzles the table each frame. */
void DynamicGamma_SetRamp(DynamicGamma *self)
{
    D3DGAMMARAMP ramp;
    byte inverse[256];
    float exponent = (((xreal)self->average - self->dark) / ((xreal)self->light - self->dark)) * cl_dynamicgamma_bias.value + 1.0f, range;
    unsigned i, j, pitch;
    int slicePitch;
    DWORD formatWord, sizeWord;
    void *bits;
    for (i = 0; i < 256; i++) {
        xreal exact = (xreal)i * (float)(1 / 255.0), y;
        float x = exact;
        if (exact <= self->dark) y = 0;
        else if (x < self->light) {
            y = xpow(((xreal)x - self->dark) / ((xreal)self->light - self->dark), exponent);
            if (y < 0) y = 0;
            else if (y > 1) y = 1;
        } else y = 1;
        ramp.red[i] = ramp.green[i] = ramp.blue[i] = levelToByte(y);
    }
    setGammaRamp(&ramp);

    exponent = 1.0f / (xreal)exponent;
    range = (xreal)self->light - self->dark;
    for (i = 0; i < 256; i++) {
        xreal x = xpow((xreal)i * (float)(1 / 255.0), exponent) * range + self->dark;
        if (x < 0) x = 0;
        else if (x > 1) x = 1;
        inverse[i] = levelToByte(x);
    }
    for (i = 0; i < TABLE_SIZE; i++)
        for (j = 0; j < TABLE_SIZE; j++) s_GammaTable[i][j] = inverse[j * 4] << 8 | inverse[i * 4];
    D3D_GetLevelInfo(self->table, 0, 0, &bits, &pitch, &slicePitch, &formatWord, &sizeWord);
    XGSwizzleRect(s_GammaTable, 0, NULL, bits, TABLE_SIZE, TABLE_SIZE, NULL, sizeof(s_GammaTable[0][0]));
}

/* 0BEE10: DynamicGamma_BindTable - for one picture that is drawn through the table: red and green, green and blue */
void DynamicGamma_BindTable(DynamicGamma *self)
{
    int stage;
    for (stage = 1; stage <= 2; stage++) {
        D3D__TextureState[stage][D3DTSS_MIPFILTER] = 0;
        D3D__TextureState[stage][D3DTSS_ADDRESSU] = D3DTADDRESS_CLAMP;
        D3D__TextureState[stage][D3DTSS_ADDRESSV] = D3DTADDRESS_CLAMP;
        D3D__TextureState[stage][D3DTSS_MINFILTER] = D3DTEXF_LINEAR;
        D3D__TextureState[stage][D3DTSS_MAGFILTER] = D3DTEXF_LINEAR;
    }
    D3D__DirtyFlags |= 6;
    D3DDevice_SetTexture(1, self->table);
    D3DDevice_SetTexture(2, self->table);
    D3DDevice_SetPixelShader(self->tableShader);
}
