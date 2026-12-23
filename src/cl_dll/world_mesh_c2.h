#ifndef WORLD_MESH_C2_H
#define WORLD_MESH_C2_H
/* world_mesh_c2.h: drawing the whole world as one mesh (cvar jcab_render_bsp).  WorldMesh_AddSurface has sorted the polygons by
 * texture and lightmap; here they become one static vertex and one index buffer, and the draw calls a recorded push buffer.
 * In addition to d3d8_xbox_c2.h: render and texture stage states, push buffers, pixel shaders. */
#include "mesh_containers_c2.h"
/* one draw call.  Has the size of a studiobatch_t and is kept in the same kind of vector */
typedef struct { int texture, lightmap, firstVertex, numVertices, firstIndex, numIndices; } worldbatch_t;
_Static_assert(sizeof(worldbatch_t) == sizeof(studiobatch_t), "worldbatch_t");
GLOBAL(StudioBatchVector, g_worldBatches);   /* 5693B4: of worldbatch_t */
GLOBAL(D3DVertexBuffer *, g_worldVertexBuffer); GLOBAL(D3DIndexBuffer *, g_worldIndexBuffer);   /* 5437C4, 5437CC */

/* a push buffer: recorded GPU commands */
typedef struct { DWORD Common, Data, Lock; DWORD Size, AllocationSize, _x14; } D3DPushBuffer;   /* Size: bytes recorded, 0C */
GLOBAL(D3DPushBuffer *, g_worldPushBuffer);  /* 552C04 */
/* result of the XGraphics shader assembler */
typedef struct { int refCount; void *data; int size; } XGBuffer;
GLOBAL(XGBuffer *, g_worldShaderBuffer);     /* 552C08 */
GLOBAL(const DWORD *, g_worldShader);        /* 552C0C: vertex shader program of the world */
GLOBAL(const DWORD, g_BSPShader[]);          /* 35D280: the compiled D:\BSPShader.vsh */
GLOBAL(bool_t, g_loadWorldShader);           /* 5BDA6C: set by hand in the debugger: assemble D:\BSPShader.vsh again */
/* D3D VERTEXATTRIBUTEFORMATs, 4 words per shader input: a brushvertex_t (v0 SHORT3, v1 and v2 SHORT2); v0 FLOAT3 alone */
GLOBAL(const DWORD, g_worldVertexFormat[64]); GLOBAL(const DWORD, g_positionFormat[64]);   /* 3A4DB0, 3A4CB0 */
GLOBAL(const vec3_t, g_zeroTriangle[3]);     /* 35D37C */

/* D3DPIXELSHADERDEF: the register combiner setup of the GPU */
typedef struct {
    DWORD PSAlphaInputs[8], PSFinalCombinerInputsABCD, PSFinalCombinerInputsEFG;
    DWORD PSConstant0[8], PSConstant1[8], PSAlphaOutputs[8];
    DWORD PSRGBInputs[8], PSCompareMode, PSFinalCombinerConstant0, PSFinalCombinerConstant1;
    DWORD PSRGBOutputs[8], PSCombinerCount, PSTextureModes, PSDotMapping, PSInputTexture, PSC0Mapping, PSC1Mapping, PSFinalCombinerConstants;
} D3DPIXELSHADERDEF;
_Static_assert(sizeof(D3DPIXELSHADERDEF) == 0xF0, "D3DPIXELSHADERDEF");
/* a register as combiner input; an output register */
enum { PS_ZERO = 0, PS_R0 = 0xC, PS_T0 = 8, PS_T1 = 9, PS_T2 = 0xA, PS_ALPHA = 0x10, PS_ONE = 0x20 };
#define PS_COMBINERINPUTS(a, b, c, d) ((a) << 24 | (b) << 16 | (c) << 8 | (d))
#define PS_COMBINEROUTPUTS(ab, flags) ((ab) << 4 | (flags) << 12)       /* ab: where a * b goes */
#define PS_SHIFTLEFT1 0x10                   /* output times two */
#define PS_PROJECT2D 1                       /* texture mode, 5 bits per stage */
/* the shader object that belongs to the device: SetPixelShaderProgram uses it */
typedef struct { DWORD refCount, _x4; const D3DPIXELSHADERDEF *def; } D3DPixelShader;
#define DEVICE_PIXELSHADER(device) ((D3DPixelShader *)((byte *)(device) + 0x924))

/* render states, continued */
enum {
    D3DRS_DITHERENABLE = 65, D3DRS_SHADEMODE, D3DRS_COLORWRITEENABLE, D3DRS_STENCILZFAIL, D3DRS_STENCILPASS, D3DRS_STENCILFUNC, D3DRS_STENCILREF,
    D3DRS_STENCILMASK, D3DRS_STENCILWRITEMASK, D3DRS_STIPPLEENABLE = 83,
    D3DRS_FOGENABLE = 92, D3DRS_WRAP0 = 98, D3DRS_LIGHTING = 102, D3DRS_SPECULARENABLE, D3DRS_LOCALVIEWER, D3DRS_COLORVERTEX, D3DRS_COUNT = 166
};
enum { D3DBLEND_ZERO, D3DBLEND_ONE, D3DCMP_NEVER = 0x200, D3DCMP_ALWAYS = 0x207, D3DCULL_CCW = 0x901, D3DFILL_SOLID = 0x1B02, D3DSHADE_GOURAUD = 0x1D01, D3DSTENCILOP_KEEP = 0x1E00 };
enum { D3DFVF_TEX2 = 0x200 };
GLOBAL(DWORD, D3D__RenderState[D3DRS_COUNT]);   /* 316FF8 */
/* what the library has to send to the GPU before the next draw call; names from the states that set them */
GLOBAL(DWORD, D3D__DirtyFlags);              /* 316FF0 */
enum { DIRTY_TEXTURE_STAGES = 0xF, DIRTY_FIXED_FUNCTION = 0x320F, DIRTY_COMBINERS = 0x800 };
/* texture stage states */
enum {
    D3DTSS_ADDRESSU, D3DTSS_ADDRESSV, D3DTSS_ADDRESSW, D3DTSS_MAGFILTER, D3DTSS_MINFILTER, D3DTSS_MIPFILTER, D3DTSS_MIPMAPLODBIAS, D3DTSS_MAXMIPLEVEL,
    D3DTSS_MAXANISOTROPY, D3DTSS_COLOROP = 12, D3DTSS_COLORARG0, D3DTSS_COLORARG1, D3DTSS_COLORARG2, D3DTSS_ALPHAOP, D3DTSS_ALPHAARG0, D3DTSS_ALPHAARG1, D3DTSS_ALPHAARG2
};
enum { D3DTADDRESS_WRAP = 1, D3DTADDRESS_CLAMP = 3, D3DTEXF_LINEAR = 2, D3DTEXF_ANISOTROPIC = 3, D3DTOP_DISABLE = 1, D3DTA_CURRENT = 1, D3DTA_TEXTURE = 2 };
GLOBAL(DWORD, D3D__TextureState[4][32]);     /* 314930 */

void D3DDevice_SetRenderState_Simple(int method, int value);     /* method: register of the GPU */
void D3DDevice_SetRenderState_FillMode(int value); void D3DDevice_SetRenderState_ZEnable(int value); void D3DDevice_SetRenderState_StencilEnable(int value);
void D3DDevice_SetRenderState_CullMode(int value); void D3DDevice_SetRenderState_TextureFactor(int value); void D3DDevice_SetRenderState_LogicOp(int value);
void D3DDevice_SetRenderState_ShadowFunc(int value); void D3DDevice_SetRenderState_LineWidth(float value); void D3DDevice_SetRenderState_YuvEnable(int value);
void D3DDevice_SetVertexShaderConstant4(int hwRegister, const float *data);
void D3DDevice_DrawVerticesUP(int primitiveType, int vertexCount, const void *data, int stride);
D3DPushBuffer *D3DDevice_CreatePushBuffer(int size, int runUsingCpuCopy);
void D3DDevice_BeginPushBuffer(D3DPushBuffer *pushBuffer); int D3DDevice_EndPushBuffer(void); void D3DDevice_RunPushBuffer(D3DPushBuffer *pushBuffer, void *fixup);
void D3DDevice_KickOff(D3DDevice *device);
int D3DResource_Release(void *resource);
/* XGraphics: the vertex and pixel shader assembler */
typedef struct { int _x0; const char *name; const void *source; int length; } XGAssembler;
int XGAssembler_Assemble(XGAssembler *self, const char *name, const void *source, int length, XGBuffer **constants, XGBuffer **shader, XGBuffer **errors,
    XGBuffer **listing, void *resolver, void *resolverData, DWORD *shaderType, int flags);
int XGBuffer_Release(int *self);

/* the emulated OpenGL and the engine's detail textures */
#define GL_MODULATE 0x2100
GLOBAL(int, xgl_activeTexture);              /* 45281C */
GLOBAL(int, xgl_texEnvMode[4]);              /* 452820 */
GLOBAL(int, xgl_textureStagesValid);         /* 4527E4: XGL_ApplyTextureStages has nothing to do */
GLOBAL(cvar_t, r_detailtextures);            /* 377410 */
GLOBAL(bool_t, g_detailTextureBound);        /* 551810 */
GLOBAL(int, g_detailTextureLast);            /* 371174: texture the detail texture was looked up for, -1 none */
void *DetailTexture_Find(int texture, float *scaleS, float *scaleT);     /* NULL: that texture has none */
void *fopen(const char *name, const char *mode); int fseek(void *file, int offset, int origin); int ftell(void *file);
unsigned fread(void *buffer, unsigned size, unsigned count, void *file); int fclose(void *file); char *strstr(const char *string, const char *find);

void VertexShader_AssembleFile(const char *filename, XGBuffer **shader);
void WorldMesh_Build(void); void WorldMesh_DrawBatches(void); void WorldMesh_Draw(void);
#endif
