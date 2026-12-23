#ifndef D3D_BEGIN_C2_H
#define D3D_BEGIN_C2_H
/* d3d_begin_c2.h - D3DDevice_Begin and SetVertexData4f(D3DVSDE_VERTEX), inlined by the compiler: words for the graphics chip.  Include
 * world_mesh_c2.h first (live_skin_c2.c has its own copies). */
enum { D3DPT_QUADLIST = 8, D3DVSDE_DIFFUSE = 3, D3DDEVICE_IN_BEGIN = 0x800 };
#define NV_SET_BEGIN_END 0x417FC             /* with the number of words that follow */
#define NV_SET_VERTEX4F 0x101518
void D3D_LazySetState(void);
void D3DDevice_SetVertexDataColor(int vertexRegister, unsigned color);
void D3DDevice_End(void);
static inline DWORD *D3D_ReservePushBuffer(void)
{
    DWORD *put = D3D__pDevice->m_pPut;
    if (put >= D3D__pDevice->m_pThreshold) put = D3D_MakeRequestedSpace(D3D__PushBufferSegmentSize, D3D__PushBufferSegmentSize >> 1);
    return put;
}
static inline void D3DDevice_Begin(int primitive)
{
    DWORD *put;
    D3D_LazySetState();
    put = D3D_ReservePushBuffer();
    put[0] = NV_SET_BEGIN_END;
    put[1] = primitive;
    D3D__pDevice->m_pPut = put + 2;
    D3D__pDevice->m_Flags |= D3DDEVICE_IN_BEGIN;
}
static inline void D3DDevice_SetVertex4f(float a, float b, float c, float d)
{
    DWORD *put = D3D_ReservePushBuffer();
    put[0] = NV_SET_VERTEX4F;
    ((float *)put)[1] = a;
    ((float *)put)[2] = b;
    ((float *)put)[3] = c;
    ((float *)put)[4] = d;
    D3D__pDevice->m_pPut = put + 5;
}
#endif
