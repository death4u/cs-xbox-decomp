/* inline_d3d.h - the Direct3D 8 (Xbox) that the LTCG build inlined into game functions, as named functions.
 *
 * The original game reads D3D__pDevice and writes NV2A push-buffer methods or fields of the device straight from game
 * code.  Every such place in src/ calls one of these instead (docs/inline_d3d.md lists them).
 *   test build (DECOMP_TEST): static inline, exactly the original's effect on memory (push-buffer words, device fields),
 *                             so the difftests compare the same bytes;
 *   Vita build:               extern, implemented natively in src/platform/vita/gxm/inline_d3d.c.
 * The XDK's own state arrays (D3D__RenderState, D3D__TextureState, D3D__DirtyFlags, D3D__VertexShaderConstants,
 * D3D__IndexData) are not hardware: game code keeps writing them as the XDK's inline SetRenderState /
 * SetTextureStageState do, and the Vita backend owns them and applies them lazily (docs/inline_d3d.md "State arrays").
 * Include this after the module's own headers (their test redirects of D3D_MakeRequestedSpace etc. apply here too). */
#ifndef INLINE_D3D_H
#define INLINE_D3D_H

/* vertex data registers (D3DVSDE_) */
#define D3DVSDE_VERTEX (-1)              /* SetVertexData4f only: x y z w, emits a vertex */
#define D3DVSDE_POSITION 0               /* SetVertexData2f: x y, emits a vertex */
#define D3DVSDE_NORMAL_X 2
#define D3DVSDE_DIFFUSE_X 3
#define D3DVSDE_TEXCOORD0 9
#define D3DVSDE_TEXCOORD1 10
#define D3DVSDE_TEXCOORD2 11
#define D3DVSDE_TEXCOORD3 12
/* device fields the game reads or writes (offsets into the XDK's D3DDevice) */
#define ID3D_PUT 0x00
#define ID3D_THRESHOLD 0x04
#define ID3D_FLAGS 0x08                  /* 0x10 pure device, 0x800 inside Begin/End */
#define ID3D_TEXTUREDIRTY 0x0C           /* + 4 * stage */
#define ID3D_CPUTIME 0x2C
#define ID3D_GPUTIME 0x30                /* DWORD *: the fence the GPU has passed */
#define ID3D_PIXELSHADER 0x784
#define ID3D_PSTEXTUREMODES 0x790
#define ID3D_VERTEXSHADER 0x798
#define ID3D_PSOBJECT 0x924              /* the device's own pixel shader object: {refCount, flags, definition} */
#define ID3D_TRANSFORMS 0xC60            /* D3DMATRIX[10]: VIEW, PROJECTION, TEXTURE0..3, WORLD .. */
#define ID3D_VIEWPORT 0xEE0              /* D3DVIEWPORT8 */
#define ID3D_TEXTURES 0xF88              /* + 4 * stage */
#define ID3D_RENDERTARGET 0x1A04
#define ID3D_DEPTHSTENCIL 0x1A08
#define ID3D_FRAMEBUFFER 0x1A14
#define ID3D_PRESENTFLAGS 0x1DDC
#define ID3D_OVERLAYSHOWN 0x1DE8
#define ID3D_ODDFIELD 0x1DF8
#define ID3D_OVERLAYUPDATED 0x2410

#if defined(DECOMP_TEST) || defined(INLINE_D3D_IMPL)
/* ---------------- the original's inline code: static inline in the test build; compiled once, out of line, by
 * src/platform/vita/gxm/inline_d3d.c on the Vita, where the backend (p1, gxm_d3d.c / gxm_push.c) keeps the XDK's device
 * layout and interprets the NV2A methods it receives (the backend may replace any of these with a direct path) */
#ifdef DECOMP_TEST
#define ID3D_FN static inline
#else
#define ID3D_FN
#endif
extern unsigned char *ID3D__pDevice __asm__("D3D__pDevice");
extern unsigned int ID3D__PushBufferSegmentSize __asm__("D3D__PushBufferSegmentSize");
extern unsigned int ID3D__DirtyFlags __asm__("D3D__DirtyFlags");
extern unsigned int ID3D__RenderState[] __asm__("D3D__RenderState");
extern unsigned int ID3D__TextureState[4][32] __asm__("D3D__TextureState");
/* unprototyped: compatible with each module's own prototype of these library functions */
unsigned int *D3D_MakeRequestedSpace();
void D3D_LazySetState();
void D3D_DestroyResource();
void D3D_BlockOnTime();
void D3DDevice_SetPixelShader();
#define ID3D_FIELD(type, offset) (*(type *)(ID3D__pDevice + (offset)))
static inline unsigned int *ID3D_Reserve(void)
{
    unsigned int *put = ID3D_FIELD(unsigned int *, ID3D_PUT);
    if (put >= ID3D_FIELD(unsigned int *, ID3D_THRESHOLD))
        put = D3D_MakeRequestedSpace(ID3D__PushBufferSegmentSize, ID3D__PushBufferSegmentSize >> 1);
    return put;
}
static inline unsigned int ID3D_Bits(float f) { union { float f; unsigned int d; } u; u.f = f; return u.d; }

#ifndef INLINE_D3D_FAST_IMM   /* the Vita build's inline_d3d.c has a direct path for these (no NV097 encoding) */
/* D3DDevice_SetVertexData2f inline: NV097 SET_VERTEX_DATA2F_M(reg) */
ID3D_FN void D3DDevice_SetVertexData2f_X(int reg, float a, float b)
{
    unsigned int *put = ID3D_Reserve();
    put[0] = 0x81880 + 8 * reg;
    put[1] = ID3D_Bits(a);
    put[2] = ID3D_Bits(b);
    ID3D_FIELD(unsigned int *, ID3D_PUT) = put + 3;
}
/* D3DDevice_SetVertexData4f inline: NV097 SET_VERTEX4F (D3DVSDE_VERTEX) or SET_VERTEX_DATA4F_M(reg) */
ID3D_FN void D3DDevice_SetVertexData4f_X(int reg, float a, float b, float c, float d)
{
    unsigned int *put = ID3D_Reserve();
    put[0] = reg == D3DVSDE_VERTEX ? 0x101518 : 0x101A00 + 16 * reg;
    put[1] = ID3D_Bits(a);
    put[2] = ID3D_Bits(b);
    put[3] = ID3D_Bits(c);
    put[4] = ID3D_Bits(d);
    ID3D_FIELD(unsigned int *, ID3D_PUT) = put + 5;
}
/* D3DDevice_SetVertexData4ub inline: NV097 SET_VERTEX_DATA4UB(reg); packed = a | b << 8 | c << 16 | d << 24 */
ID3D_FN void D3DDevice_SetVertexData4ub_X(int reg, unsigned int packed)
{
    unsigned int *put = ID3D_Reserve();
    put[0] = 0x41940 + 4 * reg;
    put[1] = packed;
    ID3D_FIELD(unsigned int *, ID3D_PUT) = put + 2;
}
/* D3DDevice_SetVertexDataColor inline: a D3DCOLOR (A R G B from the top) as SET_VERTEX_DATA4UB (A B G R) */
ID3D_FN void D3DDevice_SetVertexDataColor_X(int reg, unsigned int color)
{
    unsigned int *put = ID3D_Reserve();
    put[0] = 0x41940 + 4 * reg;
    put[1] = (color >> 16 & 0xFF) | (color & 0xFF) << 16 | (color & 0xFF00FF00);
    ID3D_FIELD(unsigned int *, ID3D_PUT) = put + 2;
}
/* D3DDevice_Begin inline: the deferred states, NV097 SET_BEGIN_END = primitive, the device is inside Begin */
ID3D_FN void D3DDevice_Begin_X(int primitive)
{
    unsigned int *put;
    D3D_LazySetState();
    put = ID3D_Reserve();
    put[0] = 0x417FC;
    put[1] = primitive;
    ID3D_FIELD(unsigned int *, ID3D_PUT) = put + 2;
    ID3D_FIELD(unsigned int, ID3D_FLAGS) |= 0x800;
}
/* D3DDevice_DrawVerticesUP inline, as R_StudioDrawMesh writes it: SET_BEGIN_END, then an inline array of count vertices of
 * dwords words each written by the caller at the returned pointer; D3DDevice_EndInlineArray_X(end) closes it.
 * The caller has called D3D_SetStateVB first. */
ID3D_FN unsigned int *D3DDevice_BeginInlineArray_X(int primitive, int count, int dwords)
{
    unsigned int *put = ID3D_FIELD(unsigned int *, ID3D_PUT), size = count * dwords + 6;
    if (put + size >= ID3D_FIELD(unsigned int *, ID3D_THRESHOLD) + 0x80) {
        unsigned int bytes = size * 4 + 0x204, segment = ID3D__PushBufferSegmentSize;
        put = D3D_MakeRequestedSpace(bytes > segment ? bytes : segment, bytes > segment >> 1 ? bytes : segment >> 1);
    }
    put[0] = 1 << 18 | 0x17FC;
    put[1] = primitive;
    put[2] = 0x40001818 + (count * dwords << 18);
    return put + 3;
}
ID3D_FN void D3DDevice_EndInlineArray_X(unsigned int *put)
{
    put[0] = 1 << 18 | 0x17FC;
    put[1] = 0;
    ID3D_FIELD(unsigned int *, ID3D_PUT) = put + 2;
}
#endif
/* D3DDevice_SetTextureStageState(stage, D3DTSS_BORDERCOLOR / D3DTSS_COLORKEYCOLOR) inline */
ID3D_FN void D3DDevice_SetTextureState_BorderColor_X(int stage, unsigned int value)
{
    unsigned int *put = ID3D_Reserve();
    put[0] = 0x41B24 + 0x40 * stage;
    put[1] = value;
    ID3D_FIELD(unsigned int *, ID3D_PUT) = put + 2;
    ID3D__TextureState[stage][0x1D] = value;
}
ID3D_FN void D3DDevice_SetTextureState_ColorKeyColor_X(int stage, unsigned int value)
{
    unsigned int *put = ID3D_Reserve();
    put[0] = 0x40AE0 + 4 * stage;
    put[1] = value;
    ID3D_FIELD(unsigned int *, ID3D_PUT) = put + 2;
    ID3D__TextureState[stage][0x1E] = value;
}
/* D3DDevice_SetRenderState(D3DRS_PSTEXTUREMODES) inline */
ID3D_FN void D3DDevice_SetRenderState_PSTextureModes_X(unsigned int value)
{
    ID3D__DirtyFlags |= 0x4000;
    ID3D_FIELD(unsigned int, ID3D_PSTEXTUREMODES) = value;
    ID3D__RenderState[0x88] = value;
}
/* D3DDevice_SetTexture(stage, NULL) inline: the old texture is released once the GPU is past it, the stage is off */
ID3D_FN void D3DDevice_SetTextureNull_X(int stage)
{
    unsigned int *old = ID3D_FIELD(unsigned int *, ID3D_TEXTURES + 4 * stage), *put;
    if (old) {
        old[2] = ID3D_FIELD(unsigned int, ID3D_CPUTIME);
        old[0] -= 0x80000;
        if (!(old[0] & 0x78FFFF)) D3D_DestroyResource(old);
    }
    ID3D_FIELD(unsigned int, ID3D_TEXTURES + 4 * stage) = 0;
    put = ID3D_Reserve();
    put[0] = 0x41B0C + 0x40 * stage;
    put[1] = 0;
    ID3D_FIELD(unsigned int *, ID3D_PUT) = put + 2;
    ID3D_FIELD(unsigned int, ID3D_TEXTUREDIRTY + 4 * stage) = 0x80000000;
    ID3D__DirtyFlags |= 0x4800;
}
/* IDirect3DVertexBuffer8::Lock inline: NV097 BREAK_VERTEX_BUFFER_CACHE, then wait until the GPU is done with it */
ID3D_FN void *D3DVertexBuffer_Lock_X(unsigned int *vb)
{
    unsigned int *put = ID3D_Reserve();
    put[0] = 0x41710;
    put[1] = 0;
    ID3D_FIELD(unsigned int *, ID3D_PUT) = put + 2;
    if (ID3D__pDevice) {
        if (vb[0] & 0x780000)
            D3D_BlockOnTime(ID3D_FIELD(unsigned int, ID3D_CPUTIME), 2);
        else if (vb[2])
            D3D_BlockOnTime(vb[2], 0x10);
    }
#ifdef PLATFORM_VITA
    { extern unsigned g_xphys_window; return (void *)(vb[1] >= 0x10000000u ? vb[1] : vb[1] | g_xphys_window); }   /* the Vita's physical window (gxm_backend.h) */
#else
    return (void *)(vb[1] | 0x80000000);
#endif
}
/* D3DDevice_SetPixelShaderProgram inline: the device's own shader object gets the definition */
ID3D_FN void D3DDevice_SetPixelShaderProgram_X(const void *def)
{
    ID3D_FIELD(unsigned int, ID3D_PSOBJECT + 4) = 0;
    ID3D_FIELD(unsigned int, ID3D_PSOBJECT) = 1;
    ID3D_FIELD(const void *, ID3D_PSOBJECT + 8) = def;
    D3DDevice_SetPixelShader(ID3D__pDevice + ID3D_PSOBJECT);
}
/* reads of the device (the XDK's inline Get* without the reference counting, which stays in the game code) */
ID3D_FN float *D3DDevice_TransformPtr_X(int state) { return (float *)(ID3D__pDevice + ID3D_TRANSFORMS + 0x40 * state); }
ID3D_FN void *D3DDevice_ViewportPtr_X(void) { return ID3D__pDevice + ID3D_VIEWPORT; }
ID3D_FN void *D3DDevice_PeekTexture_X(int stage) { return ID3D_FIELD(void *, ID3D_TEXTURES + 4 * stage); }
ID3D_FN unsigned int D3DDevice_GetVertexShader_X(void) { return ID3D_FIELD(unsigned int, ID3D_VERTEXSHADER); }
ID3D_FN unsigned int D3DDevice_GetPixelShader_X(void) { return ID3D_FIELD(unsigned int, ID3D_PIXELSHADER); }
ID3D_FN unsigned int D3DDevice_GetFlags_X(void) { return ID3D_FIELD(unsigned int, ID3D_FLAGS); }
/* the same field of the static device D3D__Device (314B40) that the library reads directly (0x10: pure device) */
extern unsigned int ID3D__DeviceFlags __asm__("D3D__DeviceFlags");
ID3D_FN unsigned int D3D_GetDeviceFlags_X(void) { return ID3D__DeviceFlags; }
ID3D_FN void *D3DDevice_PeekRenderTarget_X(void) { return ID3D_FIELD(void *, ID3D_RENDERTARGET); }
ID3D_FN void *D3DDevice_PeekDepthStencil_X(void) { return ID3D_FIELD(void *, ID3D_DEPTHSTENCIL); }
ID3D_FN void *D3DDevice_PeekFrameBuffer_X(void) { return ID3D_FIELD(void *, ID3D_FRAMEBUFFER); }
ID3D_FN unsigned int D3DDevice_GetPresentFlags_X(void) { return ID3D_FIELD(unsigned int, ID3D_PRESENTFLAGS); }
ID3D_FN int D3DDevice_GetOddField_X(void) { return ID3D_FIELD(int, ID3D_ODDFIELD); }
ID3D_FN unsigned int D3DDevice_GetCpuTime_X(void) { return ID3D_FIELD(unsigned int, ID3D_CPUTIME); }
ID3D_FN int D3DDevice_GetOverlayUpdateStatus_X(void) { return ID3D_FIELD(int, ID3D_OVERLAYUPDATED) != ID3D_FIELD(int, ID3D_OVERLAYSHOWN); }
/* D3DDevice_SetGammaRamp inline (as the game uses it): the ramp goes into the buffer of the next flip, only when it
 * differs from the current one (device: two 768-byte ramps at 1E04, their dirty flags at 2404, current 240C, swaps 2478) */
int memcmp();
ID3D_FN void D3DDevice_SetGammaRamp_X(const void *ramp)
{
    unsigned int next = ID3D_FIELD(unsigned int, 0x2478) & 1, i;
    if (!memcmp(ID3D__pDevice + 0x1E04 + 0x300 * ID3D_FIELD(int, 0x240C), ramp, 0x300)) return;
    for (i = 0; i < 0x300; i++) (ID3D__pDevice + 0x1E04 + 0x300 * next)[i] = ((const unsigned char *)ramp)[i];
    ID3D_FIELD(int, 0x240C) = next;
    ID3D_FIELD(int, 0x2404 + 4 * next) = 1;
}
ID3D_FN int D3DDevice_IsFencePending_X(unsigned int fence)
{
    unsigned int gpuTime = *ID3D_FIELD(unsigned int *, ID3D_GPUTIME), cpuTime = ID3D_FIELD(unsigned int, ID3D_CPUTIME);
    return cpuTime - fence < cpuTime - gpuTime;
}

#else
/* ---------------- Vita build: defined in src/platform/vita/gxm/inline_d3d.c */
void D3DDevice_SetVertexData2f_X(int reg, float a, float b);
void D3DDevice_SetVertexData4f_X(int reg, float a, float b, float c, float d);
void D3DDevice_SetVertexData4ub_X(int reg, unsigned int packed);
void D3DDevice_SetVertexDataColor_X(int reg, unsigned int color);
void D3DDevice_Begin_X(int primitive);
unsigned int *D3DDevice_BeginInlineArray_X(int primitive, int count, int dwords);
void D3DDevice_EndInlineArray_X(unsigned int *end);
void D3DDevice_SetTextureState_BorderColor_X(int stage, unsigned int value);
void D3DDevice_SetTextureState_ColorKeyColor_X(int stage, unsigned int value);
void D3DDevice_SetRenderState_PSTextureModes_X(unsigned int value);
void D3DDevice_SetTextureNull_X(int stage);
void *D3DVertexBuffer_Lock_X(unsigned int *vb);
void D3DDevice_SetPixelShaderProgram_X(const void *def);
float *D3DDevice_TransformPtr_X(int state);
void *D3DDevice_ViewportPtr_X(void);
void *D3DDevice_PeekTexture_X(int stage);
unsigned int D3DDevice_GetVertexShader_X(void);
unsigned int D3DDevice_GetPixelShader_X(void);
unsigned int D3DDevice_GetFlags_X(void);
unsigned int D3D_GetDeviceFlags_X(void);
void *D3DDevice_PeekRenderTarget_X(void);
void *D3DDevice_PeekDepthStencil_X(void);
void *D3DDevice_PeekFrameBuffer_X(void);
unsigned int D3DDevice_GetPresentFlags_X(void);
int D3DDevice_GetOddField_X(void);
unsigned int D3DDevice_GetCpuTime_X(void);
int D3DDevice_GetOverlayUpdateStatus_X(void);
int D3DDevice_IsFencePending_X(unsigned int fence);
void D3DDevice_SetGammaRamp_X(const void *ramp);
#endif
#endif
