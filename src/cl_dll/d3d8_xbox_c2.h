#ifndef D3D8_XBOX_C2_H
#define D3D8_XBOX_C2_H
/* d3d8_xbox_c2.h: the part of the Xbox Direct3D 8 library and of the game's OpenGL emulation that the vertex-buffer model
 * renderers use (studio_mesh_c2.c, brush_mesh_c2.c).  All of it is external: the Vita renderer replaces it. */
#include "cl_dll_c2.h"
typedef unsigned int DWORD;
/* header of a GPU resource: reference count and type, address of the data, time of the last use by the GPU */
typedef struct { DWORD Common, Data, Lock; } D3DResource;
typedef D3DResource D3DVertexBuffer, D3DIndexBuffer;
#define D3DCOMMON_VERTEXBUFFER 0x01000001    /* reference count 1, type, created by D3D */
#define D3DCOMMON_INDEXBUFFER 0x01010001
#define D3DCOMMON_INTREFCOUNT_MASK 0x780000  /* references held by the device (bound as a stream ...) */
typedef float D3DMATRIX[4][4];               /* row vectors: v * M */
enum { D3DTS_VIEW, D3DTS_PROJECTION, D3DTS_TEXTURE0, D3DTS_TEXTURE1, D3DTS_TEXTURE2, D3DTS_TEXTURE3, D3DTS_WORLD, D3DTS_COUNT = 10 };
#define D3DFLAG_PUREDEVICE 0x10              /* no shadow copies of the constants */
typedef struct {
    DWORD *m_pPut, *m_pThreshold;            /* 00: next free word of the push buffer, end of the reserved part */
    DWORD m_Flags;                           /* 08 */
    DWORD _xC[8];
    DWORD m_CpuTime;                         /* 2C: fence number of the commands written last */
    DWORD *m_pGpuTime;                       /* 30: the fence the GPU has passed */
    byte _x34[0xC2C];
    D3DMATRIX m_Transform[D3DTS_COUNT];      /* C60 */
} D3DDevice;
_Static_assert(__builtin_offsetof(D3DDevice, m_CpuTime) == 0x2C && __builtin_offsetof(D3DDevice, m_Transform) == 0xC60, "D3DDevice");
GLOBAL(D3DDevice, D3D__Device);              /* 314B40 */
GLOBAL(D3DDevice *, D3D__pDevice);           /* 316FE8: D3D__Device after CreateDevice */
GLOBAL(DWORD, D3D__PushBufferSegmentSize);   /* 3181A4 */
GLOBAL(float, D3D__VertexShaderConstants[192][4]);   /* 317298: shadow copies of the constant registers */
GLOBAL(byte *, D3D__IndexData);              /* 317E98: data of the bound index buffer */
/* render states (index into D3D__RenderState) */
enum { D3DRS_ALPHAFUNC = 58, D3DRS_ALPHABLENDENABLE, D3DRS_ALPHATESTENABLE, D3DRS_ALPHAREF, D3DRS_SRCBLEND, D3DRS_DESTBLEND, D3DRS_ZWRITEENABLE };
enum { D3DBLEND_SRCALPHA = 0x302, D3DBLEND_INVSRCALPHA = 0x303, D3DCMP_GREATER = 0x204, D3DPT_TRIANGLELIST = 5, D3DFVF_XYZ = 2 };
enum { D3DSCM_96CONSTANTS, D3DSCM_192CONSTANTS };
void *D3DXMatrixMultiply(D3DMATRIX out, const D3DMATRIX a, const D3DMATRIX b);
void *D3DXMatrixInverse(D3DMATRIX out, float *determinant, const D3DMATRIX m);
void D3DDevice_SetRenderState_ZBias(int value);
void D3DDevice_SetPixelShader(const void *shader);
void D3DDevice_SetTexture(int stage, void *texture);
void D3DDevice_SetIndices(D3DIndexBuffer *indexData, int baseVertexIndex);
void D3DDevice_SetStreamSource(int streamNumber, D3DVertexBuffer *streamData, int stride);
void D3DDevice_LoadVertexShaderProgram(const DWORD *function, int address);
void D3DDevice_SelectVertexShaderDirect(const void *vertexAttributeFormat, int address);
void D3DDevice_SetShaderConstantMode(int mode);
void D3DDevice_SetVertexShader(int handle);
void D3DDevice_SetVertexShaderConstant1(int hwRegister, const float *data);
void D3DDevice_SetVertexShaderConstantNotInline(int hwRegister, const void *data, int dwords);
void D3DDevice_DrawIndexedVertices(int primitiveType, int vertexCount, const void *indexData);
void D3D_BlockOnTime(DWORD time, int flags);
DWORD *D3D_MakeRequestedSpace(DWORD requested, DWORD minimum);
void *XMemAlloc(unsigned size, int attributes); void XMemFree(void *memory, int attributes);
/* memory shared with the GPU: the resource holds the physical address, the CPU uses the mapping at 80000000 */
#define PHYSICAL_ADDRESS(p) ((DWORD)(p) & 0x0FFFFFFF)
#define CPU_ADDRESS(a) ((void *)((a) | 0x80000000))
enum { XALLOC_D3D = 0x24800000, XALLOC_D3D_ZEROED = 0x64800000, XALLOC_D3D_CONTIGUOUS = (int)0xB2800000 };

/* the emulated OpenGL and the multitexture helpers of the engine (glquake's gl_draw.c, gl_rsurf.c) */
#define GL_ALPHA_TEST 0x0BC0
#define GL_TEXTURE_2D 0x0DE1
#define TEXTURE0_SGIS 0x835E
#define TEXTURE1_SGIS 0x835F
#ifdef DECOMP_TEST
#define APIENTRY __attribute__((stdcall))
#else
#define APIENTRY
#endif
typedef void (APIENTRY *qglcapfunc_t)(int cap);
GLOBAL(qglcapfunc_t, qglEnable); GLOBAL(qglcapfunc_t, qglDisable);   /* 6A89E8, 6A862C */
GLOBAL(int, gl_mtexable);                    /* 37778C */
GLOBAL(int, mtexenabled);                    /* 377630 */
GLOBAL(int, gl_texture0); GLOBAL(int, gl_texture1);   /* 377790, 377794: TEXTURE0_SGIS, TEXTURE1_SGIS */
GLOBAL(int, xgl_useTextureStages);           /* 378878: 0 while a pixel shader replaces the emulated texture environment */
GLOBAL(int, r_onlyClientDraws);              /* 551998 */
GLOBAL(int, c_polys);                        /* 6E7AD0: triangles drawn, for r_speeds */
void glEnable(int cap); void glDisable(int cap);
void GL_SelectTexture(int target);
void GL_Bind(int texnum);                    /* low half: texture, high half: palette + 1 */
void XGL_InvalidateState(void);              /* forget the cached render and texture states */
void XGL_SetRenderState(int state, int value);   /* cached D3DDevice_SetRenderState */
void XGL_ApplyTextureStages(void);           /* texture environment -> D3D texture stage states */
void XGL_GetTexCoordScale(int *width, int *height);  /* of the bound texture: 1, 1, or the size in texels of a linear texture */

/* constant registers as D3D numbers them: -96 .. 95 */
static inline void SetVertexShaderConstant(int reg, const void *data, int vectors)
{
    if (!(D3D__Device.m_Flags & D3DFLAG_PUREDEVICE))
        memcpy(D3D__VertexShaderConstants[reg + 96], data, vectors * sizeof(vec4_t));
    D3DDevice_SetVertexShaderConstantNotInline(reg + 96, data, vectors * 4);
}

static inline D3DVertexBuffer *CreateVertexBuffer(unsigned size)
{
    D3DVertexBuffer *vb = XMemAlloc(sizeof(D3DVertexBuffer), XALLOC_D3D_ZEROED);
    if (vb) {
        void *data = XMemAlloc(size, XALLOC_D3D_CONTIGUOUS);
        if (!data) {
            XMemFree(vb, XALLOC_D3D);
            return NULL;
        }
        vb->Common = D3DCOMMON_VERTEXBUFFER;
        vb->Data = PHYSICAL_ADDRESS(data);
    }
    return vb;
}

/* an index buffer is ordinary memory: the CPU copies the indices into the push buffer */
static inline D3DIndexBuffer *CreateIndexBuffer(unsigned size)
{
    D3DIndexBuffer *ib = XMemAlloc(size + sizeof(D3DIndexBuffer), XALLOC_D3D);
    if (ib) {
        ib->Lock = 0;
        ib->Common = D3DCOMMON_INDEXBUFFER;
        ib->Data = (DWORD)(ib + 1);
    }
    return ib;
}

/* IDirect3DVertexBuffer8::Lock: drop the GPU's vertex cache, wait until the GPU is done with the buffer */
static inline void *VertexBuffer_Lock(D3DVertexBuffer *vb)
{
    D3DDevice *device = D3D__pDevice;
    DWORD *put = device->m_pPut;
    if (put >= device->m_pThreshold)
        put = D3D_MakeRequestedSpace(D3D__PushBufferSegmentSize, D3D__PushBufferSegmentSize >> 1);
    put[0] = 0x41710;                        /* NV097_BREAK_VERTEX_BUFFER_CACHE, one argument */
    put[1] = 0;
    device->m_pPut = put + 2;
    if (D3D__pDevice) {
        if (vb->Common & D3DCOMMON_INTREFCOUNT_MASK)
            D3D_BlockOnTime(D3D__pDevice->m_CpuTime, 2);
        else if (vb->Lock)
            D3D_BlockOnTime(vb->Lock, 0x10);
    }
    return CPU_ADDRESS(vb->Data);
}

/* modelview-projection matrix of the emulated OpenGL, transposed: one constant register per output coordinate */
static inline void TransposedWorldViewProjection(D3DMATRIX out)
{
    D3DMATRIX viewProjection, transform;
    int i, j;
    D3DXMatrixMultiply(viewProjection, D3D__pDevice->m_Transform[D3DTS_VIEW], D3D__pDevice->m_Transform[D3DTS_PROJECTION]);
    D3DXMatrixMultiply(transform, D3D__pDevice->m_Transform[D3DTS_WORLD], viewProjection);
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            out[i][j] = transform[j][i];
}

static inline void GL_EnableMultitexture(void)
{
    if (gl_mtexable) {
        GL_SelectTexture(gl_texture1);
        qglEnable(GL_TEXTURE_2D);
        mtexenabled = TRUE;
    }
}

static inline void GL_DisableMultitexture(void)
{
    if (mtexenabled) {
        qglDisable(GL_TEXTURE_2D);
        GL_SelectTexture(gl_texture0);
        mtexenabled = FALSE;
    }
}
#endif
