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
#include "inline_d3d.h"
static inline void D3DDevice_Begin(int primitive) { D3DDevice_Begin_X(primitive); }
static inline void D3DDevice_SetVertex4f(float a, float b, float c, float d) { D3DDevice_SetVertexData4f_X(D3DVSDE_VERTEX, a, b, c, d); }
#endif
