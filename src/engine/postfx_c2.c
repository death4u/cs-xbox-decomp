/* postfx_c2.c - "bloom": the finished picture is made smaller, blurred in both directions and added to itself (decompiled from default.xbe).
 * External on the Vita: needs the graphics chip of the Xbox. */
#include "postfx_c2.h"
enum { GL_FOG = 0xB60, GL_DEPTH_TEST = 0xB71, GL_STENCIL_TEST = 0xB90 };
enum { D3DPT_TRIANGLESTRIP = 6, D3DPT_QUADSTRIP = 9, D3DFVF_XYZRHW = 4, D3DFVF_TEX1 = 0x100, D3DFVF_TEX4 = 0x400, D3DBLENDOP_ADD = 0x8006 };
enum { D3DTOP_SELECTARG1 = 2, D3DTOP_MODULATE2X = 5, D3DTEXF_GAUSSIANCUBIC = 5, D3DTA_TFACTOR = 3 };
enum {      /* render states that the library sets with functions of their own */
    D3DRS_PSTEXTUREMODES = 136, D3DRS_VERTEXBLEND, D3DRS_FOGCOLOR, D3DRS_FILLMODE, D3DRS_BACKFILLMODE, D3DRS_TWOSIDEDLIGHTING, D3DRS_NORMALIZENORMALS,
    D3DRS_ZENABLE, D3DRS_STENCILENABLE, D3DRS_STENCILFAIL, D3DRS_FRONTFACE, D3DRS_CULLMODE, D3DRS_TEXTUREFACTOR, D3DRS_ZBIAS, D3DRS_LOGICOP,
    D3DRS_EDGEANTIALIAS, D3DRS_MULTISAMPLEANTIALIAS, D3DRS_MULTISAMPLEMASK, D3DRS_MULTISAMPLEMODE, D3DRS_MULTISAMPLERENDERTARGETMODE,
    D3DRS_SHADOWFUNC, D3DRS_LINEWIDTH, D3DRS_SAMPLEALPHA, D3DRS_DXT1NOISEENABLE, D3DRS_YUVENABLE, D3DRS_OCCLUSIONCULLENABLE,
    D3DRS_STENCILCULLENABLE, D3DRS_ROPZCMPALWAYSREAD, D3DRS_ROPZREAD, D3DRS_DONOTCULLUNCOMPRESSED, SIMPLE_COUNT = 92,
    D3DRS_PSALPHAINPUTS0 = 0, D3DRS_PSALPHAINPUTS1, D3DRS_PSCONSTANT0_0 = 10, D3DRS_PSCONSTANT0_1, D3DRS_PSCONSTANT1_0 = 18, D3DRS_PSCONSTANT1_1,
    D3DRS_PSRGBINPUTS0 = 34, D3DRS_PSRGBINPUTS1, D3DRS_BLENDOP = 74
};
enum { D3DTSS_COLORKEYOP = 9, D3DTSS_COLORSIGN, D3DTSS_ALPHAKILL, D3DTSS_TEXTURETRANSFORMFLAGS = 21, D3DTSS_LASTBUMP = 27, D3DTSS_TEXCOORDINDEX, D3DTSS_BORDERCOLOR, D3DTSS_COLORKEYCOLOR };
GLOBAL(const DWORD, D3D__SimpleStateMethods[SIMPLE_COUNT]);     /* 3283A8: registers of the graphics chip */
GLOBAL(const DWORD, D3D__StateDirtyFlags[]);    /* 328188 + 4 * state, for the states from 92 */
GLOBAL(const DWORD, D3D__StageDirtyFlags[]);    /* 3282A0 + 4 * state, for the stage states from 12 */
GLOBAL(int, xgl_stateFlags[13]);                /* 551E78 */
GLOBAL(int, xgl_fillMode);                      /* 452A98 */
#define DEVICE_WORD(offset) (*(DWORD *)((byte *)D3D__pDevice + (offset)))
#define DEVICE_TEXTURE(stage) DEVICE_WORD(0xF88 + 4 * (stage))
#define DEVICE_RENDERTARGET DEVICE_WORD(0x1A04)
#define DEVICE_DEPTHSTENCIL DEVICE_WORD(0x1A08)
void D3DDevice_SetRenderState_VertexBlend(int value); void D3DDevice_SetRenderState_FogColor(int value); void D3DDevice_SetRenderState_BackFillMode(int value);
void D3DDevice_SetRenderState_TwoSidedLighting(int value); void D3DDevice_SetRenderState_NormalizeNormals(int value);
void D3DDevice_SetRenderState_StencilFail(int value); void D3DDevice_SetRenderState_FrontFace(int value); void D3DDevice_SetRenderState_EdgeAntiAlias(int value);
void D3DDevice_SetRenderState_MultiSampleAntiAlias(int value); void D3DDevice_SetRenderState_MultiSampleMask(int value);
void D3DDevice_SetRenderState_MultiSampleMode(int value); void D3DDevice_SetRenderState_MultiSampleMode0(int value);
void D3DDevice_SetRenderState_SampleAlpha(int value); void D3DDevice_SetRenderState_Dxt1NoiseEnable(int value);
void D3DDevice_SetRenderState_OcclusionCullEnable(int value); void D3DDevice_SetRenderState_StencilCullEnable(int value);
void D3DDevice_SetRenderState_RopZCmpAlwaysRead(int value); void D3DDevice_SetRenderState_RopZRead(int value);
void D3DDevice_SetRenderState_DoNotCullUncompressed(int value);
void D3DDevice_SetTextureState_BumpEnv(int stage, int state, int value); void D3DDevice_SetTextureState_TexCoordIndex(int stage, int value);
void D3DDevice_SetRenderTarget(void *surface, void *depthStencil);
void D3DDevice_SetScissors(int count, int exclusive, const int *rects);
void D3DDevice_SetScreenSpaceOffset(float x, float y);
void D3D_GetLevelInfo(void *resource, int face, int level, void **bits, int *a, int *b, int *formatWord, int *sizeWord);
void *D3D_CreateLevelSurface(void *bits, D3DTexture *parent, int formatWord, int sizeWord);
void D3DTexture_GetLevelDesc(void *texture, int level, D3DLevelDesc *desc);
int D3DResource_AddRef(void *resource);
void D3D_DestroyResource(void *resource);
int XG_EncodeFormat(byte isCube, int height, int width, int depth, int levels, int format, int pitch, int isVolume, DWORD *formatWord, DWORD *sizeWord);
int XGIsSwizzledFormat(int format);             /* 2D0C41: texture coordinates from 0 to 1, not in texels */
int FloatColor_ToDword(const float *rgba);            /* 0BF7B0 */
int FloatColor_ToDwordRounded(const float *rgba);        /* 0BF8F0 */
void DynamicGamma_Frame(void *gamma);             /* 0BDFC0: automatic brightness */
void DynamicGamma_BindTable(void *gamma);            /* 0BEE10 */

/* the library, inlined */
static void *D3DDevice_GetRenderTarget(void)
{
    void *surface = (void *)DEVICE_RENDERTARGET;
    if (surface) D3DResource_AddRef(surface);
    return surface;
}
static void *D3DDevice_GetDepthStencil(void)
{
    void *surface = (void *)DEVICE_DEPTHSTENCIL;
    if (surface) D3DResource_AddRef(surface);
    return surface;
}
static DWORD *PushBuffer_Reserve(void)
{
    DWORD *put = D3D__pDevice->m_pPut;
    if (put >= D3D__pDevice->m_pThreshold) put = D3D_MakeRequestedSpace(D3D__PushBufferSegmentSize, D3D__PushBufferSegmentSize >> 1);
    return put;
}
static void PushCommand(DWORD method, DWORD value)
{
    DWORD *put = PushBuffer_Reserve();
    put[0] = method;
    put[1] = value;
    D3D__pDevice->m_pPut = put + 2;
}
static void D3DDevice_ClearTexture(int stage)   /* SetTexture(stage, NULL) */
{
    D3DTexture *old = (D3DTexture *)DEVICE_TEXTURE(stage);
    if (old) {
        old->Lock = D3D__pDevice->m_CpuTime;    /* the chip may still use it: until this fence */
        old->Common -= 0x80000;
        if (!(old->Common & 0x78FFFF)) D3D_DestroyResource(old);
    }
    DEVICE_TEXTURE(stage) = 0;
    PushCommand(0x41B0C + 0x40 * stage, 0);
    DEVICE_WORD(0xC + 4 * stage) = 0x80000000;
    D3D__DirtyFlags |= 0x4800;
}
static void SetSimpleState(int state, DWORD method, DWORD value)
{
    D3DDevice_SetRenderState_Simple(method, value);
    D3D__RenderState[state] = value;
}
#define SetBlendEnable(value) SetSimpleState(D3DRS_ALPHABLENDENABLE, 0x40304, value)
#define SetAlphaTestEnable(value) SetSimpleState(D3DRS_ALPHATESTENABLE, 0x40300, value)
static void SetBlendAdd(void)                   /* source + destination */
{
    SetSimpleState(D3DRS_BLENDOP, 0x40350, D3DBLENDOP_ADD);
    SetSimpleState(D3DRS_SRCBLEND, 0x40344, D3DBLEND_ONE);
    SetSimpleState(D3DRS_DESTBLEND, 0x40348, D3DBLEND_ONE);
}

/* 0C06D0: PostEffect_SaveStates */
int PostEffect_SaveStates(PostEffect *self)
{
    static const StageValues none;
    PostEffect *all = &g_PostEffect;
    unsigned count = all->renderStates.begin ? all->renderStates.end - all->renderStates.begin : 0, i, stage;
    IntVector_Resize(&all->renderValues, count, 0);
    for (i = 0; i < count; i++) all->renderValues.begin[i] = D3D__RenderState[all->renderStates.begin[i]];
    count = all->stageStates.begin ? all->stageStates.end - all->stageStates.begin : 0;
    StageValuesVector_Resize(&g_SavedStageValues, count, none);
    for (i = 0; i < count; i++)
        for (stage = 0; stage < 4; stage++) g_SavedStageValues.begin[i].value[stage] = D3D__TextureState[stage][all->stageStates.begin[i]];
    for (i = 0; i < 4; i++) {
        void *texture = (void *)DEVICE_TEXTURE(i);
        if (texture) D3DResource_AddRef(texture);
        g_SavedTextures[i] = texture;
        if (texture) D3DResource_Release(texture);      /* sic: the reference is not kept */
    }
    self->saved = TRUE;
    return 0;
}

static void D3DDevice_SetRenderState(int state, DWORD value)
{
    union { DWORD word; float number; } bits = { value };
    if (state < SIMPLE_COUNT) {
        SetSimpleState(state, D3D__SimpleStateMethods[state], value);
        return;
    }
    if (state < D3DRS_PSTEXTUREMODES) {
        D3D__DirtyFlags |= D3D__StateDirtyFlags[state];
        D3D__RenderState[state] = value;
        return;
    }
    switch (state) {
    case D3DRS_PSTEXTUREMODES:
        D3D__DirtyFlags |= 0x4000;
        DEVICE_WORD(0x790) = value;
        D3D__RenderState[state] = value;
        break;
    case D3DRS_VERTEXBLEND: D3DDevice_SetRenderState_VertexBlend(value); break;
    case D3DRS_FOGCOLOR: D3DDevice_SetRenderState_FogColor(value); break;
    case D3DRS_FILLMODE: D3DDevice_SetRenderState_FillMode(value); break;
    case D3DRS_BACKFILLMODE: D3DDevice_SetRenderState_BackFillMode(value); break;
    case D3DRS_TWOSIDEDLIGHTING: D3DDevice_SetRenderState_TwoSidedLighting(value); break;
    case D3DRS_NORMALIZENORMALS: D3DDevice_SetRenderState_NormalizeNormals(value); break;
    case D3DRS_ZENABLE: D3DDevice_SetRenderState_ZEnable(value); break;
    case D3DRS_STENCILENABLE: D3DDevice_SetRenderState_StencilEnable(value); break;
    case D3DRS_STENCILFAIL: D3DDevice_SetRenderState_StencilFail(value); break;
    case D3DRS_FRONTFACE: D3DDevice_SetRenderState_FrontFace(value); break;
    case D3DRS_CULLMODE: D3DDevice_SetRenderState_CullMode(value); break;
    case D3DRS_TEXTUREFACTOR: D3DDevice_SetRenderState_TextureFactor(value); break;
    case D3DRS_ZBIAS: D3DDevice_SetRenderState_ZBias(value); break;
    case D3DRS_LOGICOP: D3DDevice_SetRenderState_LogicOp(value); break;
    case D3DRS_EDGEANTIALIAS: D3DDevice_SetRenderState_EdgeAntiAlias(value); break;
    case D3DRS_MULTISAMPLEANTIALIAS: D3DDevice_SetRenderState_MultiSampleAntiAlias(value); break;
    case D3DRS_MULTISAMPLEMASK: D3DDevice_SetRenderState_MultiSampleMask(value); break;
    case D3DRS_MULTISAMPLEMODE: D3DDevice_SetRenderState_MultiSampleMode0(value); break;
    case D3DRS_MULTISAMPLERENDERTARGETMODE: D3DDevice_SetRenderState_MultiSampleMode(value); break;
    case D3DRS_SHADOWFUNC: D3DDevice_SetRenderState_ShadowFunc(value); break;
    case D3DRS_LINEWIDTH: D3DDevice_SetRenderState_LineWidth(bits.number); break;
    case D3DRS_SAMPLEALPHA: D3DDevice_SetRenderState_SampleAlpha(value); break;
    case D3DRS_DXT1NOISEENABLE: D3DDevice_SetRenderState_Dxt1NoiseEnable(value); break;
    case D3DRS_YUVENABLE: D3DDevice_SetRenderState_YuvEnable(value); break;
    case D3DRS_OCCLUSIONCULLENABLE: D3DDevice_SetRenderState_OcclusionCullEnable(value); break;
    case D3DRS_STENCILCULLENABLE: D3DDevice_SetRenderState_StencilCullEnable(value); break;
    case D3DRS_ROPZCMPALWAYSREAD: D3DDevice_SetRenderState_RopZCmpAlwaysRead(value); break;
    case D3DRS_ROPZREAD: D3DDevice_SetRenderState_RopZRead(value); break;
    case D3DRS_DONOTCULLUNCOMPRESSED: D3DDevice_SetRenderState_DoNotCullUncompressed(value); break;
    }
}

static void D3DDevice_SetTextureStageState(int stage, int state, DWORD value)
{
    if (state < D3DTSS_COLOROP) {
        D3D__DirtyFlags |= 1 << stage;
        D3D__TextureState[stage][state] = value;
    } else if (state < D3DTSS_TEXTURETRANSFORMFLAGS + 1) {
        D3D__DirtyFlags |= D3D__StageDirtyFlags[state];
        D3D__TextureState[stage][state] = value;
    } else if (state == D3DTSS_TEXCOORDINDEX) {
        D3DDevice_SetTextureState_TexCoordIndex(stage, value);
    } else if (state == D3DTSS_BORDERCOLOR) {
        PushCommand(0x41B24 + 0x40 * stage, value);
        D3D__TextureState[stage][state] = value;
    } else if (state == D3DTSS_COLORKEYCOLOR) {
        PushCommand(0x40AE0 + 4 * stage, value);
        D3D__TextureState[stage][state] = value;
    } else if (state <= D3DTSS_LASTBUMP) {
        D3DDevice_SetTextureState_BumpEnv(stage, state, value);
    }
}

/* 0C0870: PostEffect_RestoreStates */
int PostEffect_RestoreStates(PostEffect *self)
{
    PostEffect *all = &g_PostEffect;
    unsigned count, i, stage;
    if (!self->saved) return 0;
    count = all->renderStates.begin ? all->renderStates.end - all->renderStates.begin : 0;
    for (i = 0; i < count; i++)
        if (all->renderValues.begin[i] != -1) D3DDevice_SetRenderState(all->renderStates.begin[i], all->renderValues.begin[i]);
    count = all->stageStates.begin ? all->stageStates.end - all->stageStates.begin : 0;
    for (i = 0; i < count; i++)
        for (stage = 0; stage < 4; stage++) {
            int value = g_SavedStageValues.begin[i].value[stage];
            if (value != -1) D3DDevice_SetTextureStageState(stage, all->stageStates.begin[i], value);
        }
    for (i = 0; i < 4; i++) D3DDevice_SetTexture(i, g_SavedTextures[i]);
    D3DDevice_SetPixelShader(0);
    return 0;
}

/* 0C0D00: PostEffect_AddToPicture - 1: there is nothing to add */
int PostEffect_AddToPicture(PostEffect *self, int blend)
{
    struct { float x, y, z, rhw, u, v; } vertices[4];
    D3DTexture *texture = self->result;
    D3DLevelDesc screen, desc;
    float color[4], right, bottom, u, v;
    void *surface;
    int shift, i;
    if (!texture) return 1;
    surface = D3DDevice_GetRenderTarget();
    D3DTexture_GetLevelDesc(surface, 0, &screen);
    D3DResource_Release(surface);
    shift = (int)cl_hdrblur.value;
    D3DTexture_GetLevelDesc(texture, 0, &desc);
    right = (xreal)(screen.Width << shift) - 0.5;
    bottom = (xreal)(screen.Height << shift) - 0.5;
    u = (xreal)desc.Width - 1;
    v = (xreal)desc.Height - 1;
    for (i = 0; i < 4; i++) {
        vertices[i].x = i & 1 ? right : -0.5f;
        vertices[i].y = i & 2 ? bottom : -0.5f;
        vertices[i].z = vertices[i].rhw = 1;
        vertices[i].u = i & 1 ? u : 0.5f;
        vertices[i].v = i & 2 ? v : 0.5f;
    }
    D3DDevice_SetPixelShader(0);
    D3DDevice_SetTexture(0, texture);
    D3D__TextureState[0][D3DTSS_COLOROP] = D3DTOP_MODULATE2X;
    D3D__TextureState[0][D3DTSS_COLORARG1] = D3DTA_TEXTURE;
    D3D__TextureState[0][D3DTSS_COLORARG2] = D3DTA_TFACTOR;
    D3D__TextureState[0][D3DTSS_ALPHAOP] = D3DTOP_DISABLE;
    D3D__TextureState[0][D3DTSS_ADDRESSU] = D3D__TextureState[0][D3DTSS_ADDRESSV] = D3DTADDRESS_CLAMP;
    D3D__TextureState[0][D3DTSS_MAGFILTER] = D3D__TextureState[0][D3DTSS_MINFILTER] = D3DTEXF_LINEAR;
    D3D__TextureState[0][D3DTSS_MIPFILTER] = D3D__TextureState[0][D3DTSS_MAXMIPLEVEL] = 0;
    D3D__DirtyFlags |= 0x801;
    D3DDevice_SetRenderState_ZEnable(FALSE);
    SetAlphaTestEnable(FALSE);
    color[0] = color[1] = color[2] = color[3] = cl_hdrbloom.value;
    D3DDevice_SetRenderState_TextureFactor(FloatColor_ToDwordRounded(color));
    SetBlendEnable(blend);
    SetBlendAdd();
    D3DDevice_SetVertexShader(D3DFVF_XYZRHW | D3DFVF_TEX1);
    D3DDevice_DrawVerticesUP(D3DPT_QUADSTRIP, 4, vertices, sizeof vertices[0]);
    return 0;
}

/* draw into this texture; the caller has the old target */
static void SetTargetTexture(D3DTexture *target)
{
    void *bits, *surface;
    int a, b, formatWord, sizeWord;
    D3D_GetLevelInfo(target, 0, 0, &bits, &a, &b, &formatWord, &sizeWord);
    surface = D3D_CreateLevelSurface(bits, target, formatWord, sizeWord);
    D3DDevice_SetRenderTarget(surface, NULL);
    D3DResource_Release(surface);
}

static void RestoreTarget(void *surface, void *depthStencil)
{
    D3DDevice_SetRenderTarget(surface, depthStencil);
    if (surface) D3DResource_Release(surface);
    if (depthStencil) D3DResource_Release(depthStencil);
    D3DDevice_SetScreenSpaceOffset(0, 0);
}

/* 0C10F0: PostEffect_Blur - the sum of "count" copies of the source; samples: weight, then how far the copy is shifted.  Up to four at once */
int PostEffect_Blur(PostEffect *self, D3DTexture *target, D3DTexture *source, unsigned count, const vec3_t *samples, unsigned shrinkX, unsigned shrinkY,
    const int *to, const int *from)
{
    struct { float x, y, z, rhw, uv[4][2]; } vertices[4];
    D3DLevelDesc sourceDesc, targetDesc;
    int whole[4], part[4];
    DWORD weights[4], mapping[4], inputs;
    float u0, v0, u1, v1;
    void *oldTarget, *oldDepth;
    unsigned i, n, k;
    D3DDevice_SetScreenSpaceOffset(0, 0);
    oldTarget = D3DDevice_GetRenderTarget();
    oldDepth = D3DDevice_GetDepthStencil();
    SetTargetTexture(target);
    D3DTexture_GetLevelDesc(source, 0, &sourceDesc);
    D3DTexture_GetLevelDesc(target, 0, &targetDesc);
    whole[0] = whole[1] = 0;
    whole[2] = sourceDesc.Width;
    whole[3] = sourceDesc.Height;
    if (!from) from = whole;
    if (!to) {
        part[0] = part[1] = 0;
        part[2] = (unsigned)(from[2] - from[0]) / shrinkX;
        part[3] = (unsigned)(from[3] - from[1]) / shrinkY;
        to = part;
    }
    D3D__DirtyFlags |= 0x1200;
    D3D__RenderState[D3DRS_LIGHTING] = FALSE;
    D3DDevice_SetRenderState_FillMode(D3DFILL_SOLID);
    SetAlphaTestEnable(FALSE);
    D3DDevice_SetRenderState_ZEnable(FALSE);
    D3DDevice_SetRenderState_StencilEnable(FALSE);
    D3D__DirtyFlags |= 0x2000;
    D3D__RenderState[D3DRS_FOGENABLE] = FALSE;
    SetBlendEnable(FALSE);
    SetBlendAdd();
    for (i = 0; i < 4; i++) {
        DWORD *state = D3D__TextureState[i];
        D3DDevice_SetTexture(i, source);
        state[D3DTSS_COLOROP] = state[D3DTSS_ALPHAOP] = D3DTOP_DISABLE;
        state[D3DTSS_TEXTURETRANSFORMFLAGS] = 0;
        D3D__DirtyFlags |= 0xC00;
        D3DDevice_SetTextureState_TexCoordIndex(i, i);
        state[D3DTSS_ADDRESSU] = state[D3DTSS_ADDRESSV] = D3DTADDRESS_CLAMP;
        state[D3DTSS_MAGFILTER] = state[D3DTSS_MINFILTER] = D3DTEXF_LINEAR;
        state[D3DTSS_MIPFILTER] = state[D3DTSS_MAXMIPLEVEL] = 0;
        state[D3DTSS_COLORKEYOP] = state[D3DTSS_COLORSIGN] = state[D3DTSS_ALPHAKILL] = 0;
        D3D__DirtyFlags |= 1 << i;
    }
    D3DDevice_SetPixelShader((const void *)self->blurShader);
    D3DDevice_SetVertexShader(D3DFVF_XYZRHW | D3DFVF_TEX4);
    memset(vertices, 0, sizeof vertices);
    for (i = 0; i < 4; i++) {
        vertices[i].x = to[i & 1 ? 2 : 0];
        vertices[i].y = to[i & 2 ? 3 : 1];
        vertices[i].z = vertices[i].rhw = 1;
    }
    D3DDevice_SetScissors(1, FALSE, to);
    u0 = from[0];
    v0 = from[1];
    u1 = from[2];
    v1 = from[3];
    if (XGIsSwizzledFormat(sourceDesc.Format)) {
        xreal scaleU = 1 / (xreal)sourceDesc.Width, scaleV = 1 / (xreal)sourceDesc.Height;
        u0 = scaleU * u0;
        v0 = scaleV * v0;
        u1 = scaleU * u1;
        v1 = scaleV * v1;
    }
    for (i = n = 0; i < count; i++) {
        float weight = samples[i][0], u = samples[i][1], v = samples[i][2], color[4];
        color[0] = color[1] = color[2] = color[3] = weight < 0 ? -weight : weight;
        weights[n] = FloatColor_ToDword(color);
        mapping[n] = (weight < 0 ? 0xE0 : 0xC0) | ((n & 1) + 1);       /* the combiner input: the constant, or its negative */
        vertices[0].uv[n][0] = vertices[2].uv[n][0] = u + u0;
        vertices[0].uv[n][1] = vertices[1].uv[n][1] = v + v0;
        vertices[1].uv[n][0] = vertices[3].uv[n][0] = u + u1;
        vertices[2].uv[n][1] = vertices[3].uv[n][1] = v + v1;
        n++;
        if (n < 4 && i != count - 1) continue;
        for (k = n; k < 4; k++) {
            mapping[k] = weights[k] = 0;
            D3DDevice_ClearTexture(k);
        }
        SetSimpleState(D3DRS_PSCONSTANT0_0, 0x40A60, weights[0]);
        SetSimpleState(D3DRS_PSCONSTANT1_0, 0x40A80, weights[1]);
        SetSimpleState(D3DRS_PSCONSTANT0_1, 0x40A64, weights[2]);
        SetSimpleState(D3DRS_PSCONSTANT1_1, 0x40A84, weights[3]);
        inputs = mapping[0] << 24 | mapping[1] << 8;
        SetSimpleState(D3DRS_PSRGBINPUTS0, 0x40AC0, inputs | 0x00C800C9);
        SetSimpleState(D3DRS_PSALPHAINPUTS0, 0x40260, inputs | 0x10D810D9);
        inputs = mapping[2] << 24 | mapping[3] << 8;
        SetSimpleState(D3DRS_PSRGBINPUTS1, 0x40AC4, inputs | 0x00CA00CB);
        SetSimpleState(D3DRS_PSALPHAINPUTS1, 0x40264, inputs | 0x10DA10DB);
        D3DDevice_DrawVerticesUP(D3DPT_TRIANGLESTRIP, 4, vertices, sizeof vertices[0]);
        SetBlendEnable(TRUE);                   /* the next ones are added */
        n = 0;
    }
    for (i = 0; i < 4; i++) {
        D3DDevice_SetTexture(i, NULL);
        D3D__TextureState[i][D3DTSS_COLOROP] = D3D__TextureState[i][D3DTSS_ALPHAOP] = D3DTOP_DISABLE;
        D3D__TextureState[i][D3DTSS_MIPMAPLODBIAS] = 0;
        D3D__DirtyFlags |= 1 << i | 0x800;
    }
    RestoreTarget(oldTarget, oldDepth);
    return 0;
}

/* 0C1A90: PostEffect_Shrink */
int PostEffect_Shrink(PostEffect *self, D3DTexture *target, D3DTexture *source, unsigned shrinkX, unsigned shrinkY, const int *to, const int *from)
{
    struct { float x, y, z, rhw, u, v; } vertices[4];
    D3DLevelDesc sourceDesc, targetDesc;
    int whole[4], part[4], i;
    void *oldTarget, *oldDepth;
    float u0, v0, u1, v1;
    DWORD *state = D3D__TextureState[0];
    D3DDevice_SetPixelShader(0);
    D3DDevice_SetScreenSpaceOffset(0, 0);
    oldTarget = D3DDevice_GetRenderTarget();
    oldDepth = D3DDevice_GetDepthStencil();
    SetTargetTexture(target);
    D3DTexture_GetLevelDesc(source, 0, &sourceDesc);
    D3DTexture_GetLevelDesc(target, 0, &targetDesc);
    whole[0] = whole[1] = 0;
    whole[2] = sourceDesc.Width;
    whole[3] = sourceDesc.Height;
    if (!from) from = whole;
    if (!to) {
        part[0] = part[1] = 0;
        part[2] = (unsigned)(from[2] - from[0]) / shrinkX;
        part[3] = (unsigned)(from[3] - from[1]) / shrinkY;
        to = part;
    }
    D3D__DirtyFlags |= 0x1200;
    D3D__RenderState[D3DRS_LIGHTING] = FALSE;
    if (xgl_fillMode != D3DFILL_SOLID || !(xgl_stateFlags[4] & 0x800)) {
        xgl_fillMode = D3DFILL_SOLID;
        D3DDevice_SetRenderState_FillMode(D3DFILL_SOLID);
        xgl_stateFlags[4] |= 0x800;
    }
    if (!r_onlyClientDraws) XGL_SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_FOG);
    if (!r_onlyClientDraws) XGL_SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    SetBlendAdd();
    D3DDevice_SetTexture(0, source);
    state[D3DTSS_COLOROP] = state[D3DTSS_ALPHAOP] = D3DTOP_DISABLE;
    D3D__DirtyFlags |= 0xC00;
    xgl_textureStagesValid = FALSE;
    state[D3DTSS_TEXTURETRANSFORMFLAGS] = 0;
    D3DDevice_SetTextureState_TexCoordIndex(0, 0);
    state[D3DTSS_ADDRESSU] = state[D3DTSS_ADDRESSV] = D3DTADDRESS_CLAMP;
    state[D3DTSS_MAGFILTER] = state[D3DTSS_MINFILTER] = D3DTEXF_GAUSSIANCUBIC;
    state[D3DTSS_MIPFILTER] = state[D3DTSS_MAXMIPLEVEL] = 0;
    state[D3DTSS_COLORKEYOP] = state[D3DTSS_COLORSIGN] = state[D3DTSS_ALPHAKILL] = 0;
    D3D__DirtyFlags |= 1;
    D3DDevice_SetPixelShader((const void *)self->shrinkShader);
    D3DDevice_SetVertexShader(D3DFVF_XYZRHW | D3DFVF_TEX1);
    D3DDevice_SetScissors(1, FALSE, to);
    u0 = from[0];
    v0 = from[1];
    u1 = from[2];
    v1 = from[3];
    if (XGIsSwizzledFormat(sourceDesc.Format)) {
        xreal scaleU = 1 / (xreal)sourceDesc.Width, scaleV = 1 / (xreal)sourceDesc.Height;
        u0 = scaleU * from[0];
        v0 = scaleV * from[1];
        u1 = scaleU * from[2];
        v1 = scaleV * v1;
    }
    for (i = 0; i < 4; i++) {
        vertices[i].x = to[i & 1 ? 2 : 0];
        vertices[i].y = to[i & 2 ? 3 : 1];
        vertices[i].z = vertices[i].rhw = 1;
        vertices[i].u = i & 1 ? u1 : u0;
        vertices[i].v = i & 2 ? v1 : v0;
    }
    D3DDevice_DrawVerticesUP(D3DPT_TRIANGLESTRIP, 4, vertices, sizeof vertices[0]);
    D3DDevice_SetTexture(0, NULL);
    RestoreTarget(oldTarget, oldDepth);
    return 0;
}

/* 0C1FA0: PostEffect_MakeBloom - (sic: only the first two of the four samples are used, so the result is darker and shifted) */
int PostEffect_MakeBloom(PostEffect *self)
{
    const vec3_t alongY[4] = { { 1 / 3.0f, 0, 1 }, { 1 / 6.0f, 0, 3 }, { 1 / 3.0f, 0, -1 }, { 1 / 6.0f, 0, -3 } };
    const vec3_t alongX[4] = { { 1 / 3.0f, 1, 0 }, { 1 / 6.0f, 3, 0 }, { 1 / 3.0f, -1, 0 }, { 1 / 6.0f, -3, 0 } };
    D3DTexture picture;                         /* the memory of the screen as a texture */
    D3DTexture *screen = D3DDevice_GetRenderTarget();
    D3DLevelDesc desc;
    int shift;
    D3DTexture_GetLevelDesc(screen, 0, &desc);
    picture.Lock = picture.Format = picture.Size = 0;
    XG_EncodeFormat(FALSE, desc.Height, desc.Width, 1, 1, desc.Format, desc.Width * 4, FALSE, &picture.Format, &picture.Size);
    picture.Common = 0x40001;
    picture.Data = screen->Data;
    D3DResource_Release(screen);
    shift = (int)cl_hdrblur.value;
    PostEffect_Shrink(self, self->small, &picture, 2 << shift, 4 << shift, NULL, NULL);
    PostEffect_Blur(self, self->blurredY, self->small, 2, alongY, 1, 2, NULL, NULL);
    PostEffect_Blur(self, self->blurredXY, self->blurredY, 2, alongX, 2, 2, NULL, NULL);
    self->result = self->blurredXY;
    return 0;
}

/* 0C2160: PostEffect_Draw */
void PostEffect_Draw(void)
{
    if (cl_hdrbloom.value != 0) {
        PostEffect_SaveStates(&g_PostEffect);
        PostEffect_MakeBloom(&g_PostEffect);
        PostEffect_AddToPicture(&g_PostEffect, TRUE);
        PostEffect_RestoreStates(&g_PostEffect);
    }
    if (cl_dynamicgamma.value != 0) {
        DynamicGamma_Frame(g_PostEffect.gamma);
        PostEffect_RestoreStates(&g_PostEffect);
    }
}

/* 0C21D0: PostEffect_Begin */
void PostEffect_Begin(void)
{
    g_PostEffect.rendering = TRUE;
    if (g_PostEffect.saved && cl_dynamicgamma.value != 0) {
        PostEffect_SaveStates(&g_PostEffect);
        DynamicGamma_BindTable(g_PostEffect.gamma);
    }
}

/* 0C2210: PostEffect_End */
void PostEffect_End(void)
{
    g_PostEffect.rendering = FALSE;
    PostEffect_RestoreStates(&g_PostEffect);
}
