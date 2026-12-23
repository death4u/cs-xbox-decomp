/* xgl_w44.h - the Xbox GL layer (agent w44): the game's own OpenGL 1.1 subset over Direct3D 8, called through the qgl
 * table (073290 sets each qglX to its implementation; docs/qgl_w22.tsv).  This is what the Vita GXM layer replaces:
 * every function's header names the GL call it implements and the D3D calls it makes (docs/renderer_d3d_calls.md). */
#ifndef XGL_W44_H
#define XGL_W44_H
#include "mathlib.h"
#include "w44_test_redirect.h"

/* the GL entry points are stdcall (WINAPI) in the original */
#ifdef DECOMP_TEST
#define XGLAPI __attribute__((stdcall))
#else
#define XGLAPI
#endif
typedef unsigned int DWORD;

/* ---- Direct3D 8 (Xbox) library state the inlined D3DDevice_SetRenderState / SetTextureStageState touch */
GLOBAL(void *, D3D__pDevice);                      /* 316FE8 */
GLOBAL(DWORD, D3D__DirtyFlags);                    /* 316FF0 */
GLOBAL(DWORD, D3D__RenderState[0xA6]);             /* 316FF8 */
GLOBAL(DWORD, D3D__TextureState[4][32]);           /* 314930 */
GLOBAL(const DWORD, D3D__RenderStateEncodings[0x5C]);    /* 3283A8: push-buffer method of each simple render state */
GLOBAL(const DWORD, D3D__DirtyFlagsRenderState[0x2C]);   /* 3282F8: dirty flag of each deferred render state (0x5C..0x87) */
GLOBAL(const DWORD, D3D__DirtyFlagsTextureState[10]);    /* 3282D0: dirty flag of texture states 0x0C..0x15 */
#define D3DRS_SIMPLE_MAX 0x5C
#define D3DRS_DEFERRED_MAX 0x88
#define D3DRS_PSTEXTUREMODES 0x88
#define D3DTSS_DEFERRED_TEXTURE_STATE_MAX 0x0C
#define D3DTSS_DEFERRED_MAX 0x16
#define D3DTSS_TEXCOORDINDEX 0x1C
#define D3DTSS_BORDERCOLOR 0x1D
#define D3DTSS_COLORKEYCOLOR 0x1E
#define D3DDIRTYFLAG_COMBINERS 0x4000
#define D3DDEVICE_PSTEXTUREMODES(dev) (*(DWORD *)((char *)(dev) + 0x790))

/* D3D library functions (not decompiled: the GXM layer replaces them) */
void D3DDevice_SetRenderState_Simple(int method, int value);           /* 3042E0 (ecx, edx) */
void D3DDevice_SetRenderState_VertexBlend(int value);                  /* 304260 (stdcall) */
void D3DDevice_SetRenderState_FogColor(int value);                     /* 303980 (stdcall) */
void D3DDevice_SetRenderState_FillMode(int value);                     /* 304190 (stdcall) */
void D3DDevice_SetRenderState_BackFillMode(int value);                 /* 3041E0 (stdcall) */
void D3DDevice_SetRenderState_TwoSidedLighting(int value);             /* 304200 (stdcall) */
void D3DDevice_SetRenderState_NormalizeNormals(int value);             /* 303AB0 (stdcall) */
void D3DDevice_SetRenderState_ZEnable(int value);                      /* 303B00 (stdcall) */
void D3DDevice_SetRenderState_StencilEnable(int value);                /* 303BA0 (stdcall) */
void D3DDevice_SetRenderState_StencilFail(int value);                  /* 303C30 (stdcall) */
void D3DDevice_SetRenderState_FrontFace(int value);                    /* 303A60 (stdcall) */
void D3DDevice_SetRenderState_CullMode(int value);                     /* 3039E0 (stdcall) */
void D3DDevice_SetRenderState_TextureFactor(int value);                /* 303CB0 (stdcall) */
void D3DDevice_SetRenderState_ZBias(int value);                        /* 303FA0 (stdcall) */
void D3DDevice_SetRenderState_LogicOp(int value);                      /* 304130 (stdcall) */
void D3DDevice_SetRenderState_EdgeAntiAlias(int value);                /* 303900 (stdcall) */
void D3DDevice_SetRenderState_MultiSampleAntiAlias(int value);         /* 3040B0 (stdcall) */
void D3DDevice_SetRenderState_MultiSampleMask(int value);              /* 3040F0 (stdcall) */
void D3DDevice_SetRenderState_MultiSampleType(int value);              /* 304050 (stdcall; XDK: MultiSampleMode) */
void D3DDevice_SetRenderState_MultiSampleMode(int value);              /* 304080 (stdcall; XDK: MultiSampleRenderTargetMode) */
void D3DDevice_SetRenderState_ShadowFunc(int value);                   /* 303940 (stdcall) */
void D3DDevice_SetRenderState_LineWidth(int value);                    /* 303D20 (stdcall; a float's bits) */
void D3DDevice_SetRenderState_SampleAlpha(int value);                  /* 304110 (stdcall) */
void D3DDevice_SetRenderState_Dxt1NoiseEnable(int value);              /* 303D90 (stdcall) */
void D3DDevice_SetRenderState_YuvEnable(int value);                    /* 303E20 (stdcall) */
void D3DDevice_SetRenderState_OcclusionCullEnable(int value);          /* 303E60 (stdcall) */
void D3DDevice_SetRenderState_StencilCullEnable(int value);            /* 303ED0 (stdcall) */
void D3DDevice_SetRenderState_RopZCmpAlwaysRead(int value);            /* 303F40 (stdcall) */
void D3DDevice_SetRenderState_RopZRead(int value);                     /* 303F60 (stdcall) */
void D3DDevice_SetRenderState_DoNotCullUncompressed(int value);        /* 303F80 (stdcall) */
void D3DDevice_SetTextureState_TexCoordIndex(int stage, int value);    /* 304310 (esi = stage, stack value) */
void D3DDevice_SetTextureState_BorderColor(int stage, int value);      /* 304490 (eax = stage, ebx = value) */
void D3DDevice_SetTextureState_ColorKeyColor(int stage, int value);    /* 3044E0 (eax = stage, ebx = value) */
void D3DDevice_SetTextureState_BumpEnv(int stage, int type, int value);   /* 304420 (eax = stage, stack type, value) */
void D3DDevice_SetTexture(int stage, void *texture);                   /* 306460 (eax = stage, stack texture) */

/* the push buffer (D3DDevice's first two members) */
typedef struct { DWORD *m_pPut, *m_pThreshold; } w44_D3DPushDevice;
GLOBAL(DWORD, D3D__PushBufferSegmentSize);         /* 3181A4 */
DWORD *D3D_MakeRequestedSpace(DWORD requested, DWORD minimum);         /* 30A170 (eax = requested, stack minimum) */
void D3DDevice_SetVertexData4ub(int reg, int a, int b, int c, int d);  /* 308760 (stdcall) */
/* the XDK's inline push-buffer reservation: room for a few methods */
static inline DWORD *XGL_PushReserve(void)
{
    w44_D3DPushDevice *dev = (w44_D3DPushDevice *)D3D__pDevice;
    DWORD *put = dev->m_pPut;
    if (put >= dev->m_pThreshold)
        put = D3D_MakeRequestedSpace(D3D__PushBufferSegmentSize, D3D__PushBufferSegmentSize >> 1);
    return put;
}
#define XGL_PushDone(put) (((w44_D3DPushDevice *)D3D__pDevice)->m_pPut = (put))
/* NV2A (NV097) methods the layer writes directly */
#define NV097_SET_DIFFUSE_COLOR4F 0x101A30      /* SET_VERTEX_DATA4F_M(3), 4 floats: the current diffuse colour */
#define NV097_SET_DIFFUSE_COLOR4UB 0x4194C      /* SET_VERTEX_DATA4UB(3), 1 dword (A B G R from the top) */
#define D3DVSDE_DIFFUSE 3
/* fistp in the current rounding mode (round to nearest) */
#ifdef XREAL_X87
static inline int XGL_Rint(xreal x) { int n; __asm__("fistpl %0" : "=m"(n) : "t"(x) : "st"); return n; }
#else
long lrint(double x);
#define XGL_Rint(x) ((int)lrint(x))
#endif
#define XGL_INV255 ((float)(1.0f / 255))

/* transforms and the viewport: the layer keeps GL's matrices in the device's transforms (D3DTS_WORLD = modelview, D3DTS_PROJECTION) */
typedef struct { DWORD X, Y, Width, Height; float MinZ, MaxZ; } w44_D3DVIEWPORT8;
#define D3DDEVICE_VIEWPORT(dev) ((w44_D3DVIEWPORT8 *)((char *)(dev) + 0xEE0))
#define D3DDEVICE_TRANSFORM(dev, ts) ((float *)((char *)(dev) + 0xC60 + 0x40 * (ts)))
#define D3DTS_VIEW 0
#define D3DTS_WORLD 6
#define D3DTS_PROJECTION 1
#define GL_MODELVIEW_MATRIX 0x0BA6
#define GL_PROJECTION_MATRIX 0x0BA7
void D3DDevice_SetViewport(const w44_D3DVIEWPORT8 *viewport);         /* 306240 (stdcall) */
void D3DDevice_MultiplyTransform(int state, const float *matrix);     /* 3061F0 (ebx = state, eax = matrix): transform = matrix * transform */

#define NV097_SET_VERTEX_DATA2F_M(slot) (0x81880 + 8 * (slot))   /* 2 floats */
#define NV097_SET_TEXCOORD0_2F 0x818C8          /* SET_VERTEX_DATA2F_M(9) */
#define NV097_SET_NORMAL4F 0x101A20             /* SET_VERTEX_DATA4F_M(2) */
#define NV097_SET_VERTEX4F 0x101518             /* x y z w: emits a vertex */
#define NV097_SET_VERTEX_POS2F 0x81880          /* SET_VERTEX_DATA2F_M(0): x y, emits a vertex */
/* the FVF the immediate-mode vertices are built for (D3DFVF_ bits) */
#define XGL_FVF_2D 0x144                        /* XYZRHW | DIFFUSE | TEX1 */
#define XGL_FVF_3D 0x42                         /* XYZ | DIFFUSE */
#define XGL_FVF_3D_TEX 0x242                    /* XYZ | DIFFUSE | TEX2 */

/* ---- the layer's state */
GLOBAL(int, xgl_activeTexture);                    /* 45281C: glSelectTexture / glActiveTexture stage */
GLOBAL(int, xgl_texture2DEnabled);                 /* 4527E8: GL_TEXTURE_2D on stage 0 */
GLOBAL(int, xgl_vertexFVF);                        /* 49EDFC: FVF of the vertices being sent */
GLOBAL(int, xgl_matrixMode);                       /* 4527D4: the D3DTS_ transform glMatrixMode selected */
GLOBAL(float, xgl_frustumLeft);                    /* 49EE08: glFrustum's arguments, kept */
GLOBAL(float, xgl_frustumRight);                   /* 49EE04 */
GLOBAL(float, xgl_frustumBottom);                  /* 49EE14 */
GLOBAL(float, xgl_frustumTop);                     /* 45278C */
GLOBAL(float, xgl_frustumNear);                    /* 49EE10 */
GLOBAL(float, xgl_frustumFar);                     /* 49EE00 */
GLOBAL(float, xgl_color[4]);                       /* 452830: the current colour (glColor*) */
GLOBAL(DWORD, xgl_clearColor);                     /* 452840: glClearColor as a D3DCOLOR (A R G B from the top) */
#define XGL_MAX_RENDERSTATES 0xA6
GLOBAL(DWORD, xgl_renderStateCache[256]);          /* 45286C: last value set per D3D render state */
GLOBAL(DWORD, xgl_textureStateCache[4][24]);       /* 452C6C: per stage and texture stage state */
GLOBAL(void *, xgl_textureCache[4]);               /* 452DEC: D3D texture set per stage */
GLOBAL(DWORD, xgl_renderStateValid[8]);            /* 551E78: bit set: xgl_renderStateCache entry valid */
GLOBAL(DWORD, xgl_textureStateValid[4]);           /* 551E98: per stage, bit per texture stage state */
GLOBAL(DWORD, xgl_textureValid);                   /* 551EA8: bit per stage */

/* functions */
void XGL_InvalidateState(void);
void XGL_SetRenderState(int state, DWORD value);
void XGL_SetTextureStageState(int stage, int type, DWORD value);
void XGL_SetTexture(int stage, void *texture);

#endif
