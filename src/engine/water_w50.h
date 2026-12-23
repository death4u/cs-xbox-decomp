/* water_w50.h - NewWater.cpp of the Xbox build (agent w50): water surfaces drawn with a vertex and pixel shader (bump
 * mapped reflection: stage 0 the water texture, 1 an animated normal map, 2 bump environment, 3 the environment), and
 * the XDK state-block code it uses to save and restore the device state around it (also used by D3DState_Push/Pop).
 * The D3D library code is external; the GXM layer replaces R_DrawSurfaceVerticesUP as a whole. */
#ifndef WATER_W50_H
#define WATER_W50_H
#include "detail_w50.h"
/* the parts of msurface_t / glpoly_t used here (model_w10.h, r_w28.h) */
#define VERTEXSIZE 7
typedef struct w50_glpoly_s {
    struct w50_glpoly_s *next, *chain;  /* 00, 04 */
    int numverts;                       /* 08 */
    int flags;                          /* 0C */
    float (*verts)[VERTEXSIZE];         /* 10: x y z s t ls lt */
} w50_glpoly_t;
typedef struct { char _x0[0x24]; w50_glpoly_t *polys; } w50_msurface_t;   /* polys at +24 */
GLOBAL(int, r_frameSeq17);                    /* 55182C (r_w25.h) */
GLOBAL(float, r_refdef_vieworg[3]);           /* 6E7A90 (r_w22.h) */
float VectorNormalize(float *v);              /* 1BA870 (ecx) */

#ifdef DECOMP_TEST
/* tools/gen_c2.py's entry points of library functions (no weak alias) */
#define D3DDevice_SetVertexShaderConstant1 c2o_D3DDevice_SetVertexShaderConstant1
#define D3DDevice_SetVertexShaderConstant4 c2o_D3DDevice_SetVertexShaderConstant4
#define D3D_DestroyResource c2o_D3D_DestroyResource
#endif
void D3DDevice_SetVertexShaderConstant1(int hwRegister, const void *data);   /* 307C40 (ecx, edx): one vector */
void D3DDevice_SetVertexShaderConstant4(int hwRegister, const void *data);   /* 307CA0 (ecx, edx): four vectors */
void D3DDevice_SetPixelShaderConstant(int reg, const void *data, int count);  /* 305180 (ecx = reg, eax = count, stack data) */
void D3D_DestroyResource(void *resource);                                     /* 307E80 (edi) */
#define D3DDEVICE_VERTEXSHADER(dev) (*(DWORD *)((char *)(dev) + 0x798))
#define D3DDEVICE_PIXELSHADER(dev) (*(DWORD *)((char *)(dev) + 0x784))
#define D3DPT_TRIANGLEFAN 7
#define D3DTSS_COLORSIGN 10
#define D3DTSS_ADDRESSW 2
#define D3DTSS_BUMPENVMAT00 0x16
#define D3DTSS_BUMPENVMAT01 0x17
#define D3DTSS_BUMPENVMAT11 0x18
#define D3DTSS_BUMPENVMAT10 0x19
#define D3DTADDRESS_CLAMP 3
#define NV097_SET_TEXTURE_BORDER_COLOR(stage) (0x41B24 + 0x40 * (stage))
#define NV097_SET_COLOR_KEY_COLOR(stage) (0x40AE0 + 4 * (stage))

/* XDK inline helpers shared by the state blocks (water_w50.c, d3dstate_w50.c) */
void D3D_ApplyRenderState(int state, DWORD value);
void D3D_ApplyTextureState(int stage, int type, DWORD value);
void *D3D_GetTextureNoRef(int stage);

/* the water's state block: render and texture states it changes, saved before and restored after */
GLOBAL(unsigned, water_numRenderStates);      /* 3711CC */
GLOBAL(int, water_renderStates[]);            /* 3711C0 */
GLOBAL(unsigned, water_numTextureStates);     /* 3711C8 */
GLOBAL(int, water_textureStates[]);           /* 3711A0 */
GLOBAL(DWORD, water_savedRenderStates[]);     /* 3A981C */
GLOBAL(DWORD, water_savedTextureStates[][4]); /* 3A9848: per listed state, its value on the four stages */
GLOBAL(void *, water_savedTextures[4]);       /* 551814 */
GLOBAL(DWORD, water_savedVertexShader);       /* 3791B8: -1 none saved */
GLOBAL(DWORD, water_savedPixelShader);        /* 3791BC */
/* the water's shaders, and whether they are set (1 / 2) or something else is (3 / 4) */
GLOBAL(DWORD, water_vertexShader);            /* 4DF170 */
GLOBAL(int, water_vertexShaderSet);           /* 4DF174 */
GLOBAL(DWORD, water_pixelShader);             /* 4DF180 */
GLOBAL(int, water_pixelShaderSet);            /* 4DF184 */
/* textures and shader constants */
GLOBAL(void *, water_baseTexture);            /* 3A9840 */
GLOBAL(void *, water_normalMaps[17]);         /* 3A97D8: animation frames */
GLOBAL(void *, water_bumpTexture);            /* 551828: stage 2 */
GLOBAL(void *, water_envTexture);             /* 551824: stage 3 */
GLOBAL(float, g_worldToClip[16]);             /* 553160 */
GLOBAL(float, water_const102[4]);             /* 3711D8 */
GLOBAL(float, water_texScale);                /* 371198 */
GLOBAL(unsigned, water_size1[2]);             /* 3A9838: width, height (constant 104 = 1 / size) */
GLOBAL(unsigned, water_size2[2]);             /* 3A98DC (constant 105) */
GLOBAL(float, water_const105[4]);             /* 371208: overwrites constant 105 */
GLOBAL(float, water_const106[4]);             /* 371218 */
GLOBAL(float, water_psConst0[4]);             /* 3711E8 */
GLOBAL(float, water_psConst1[4]);             /* 3711F8 */
GLOBAL(float, water_verts[][5]);              /* 3A98E8: x y z s t of one polygon */

/* loading */
typedef struct { DWORD Format, Type, Usage, Size, MultiSampleType, Width, Height; } w50_D3DSURFACE_DESC;
typedef struct { char _x0[8]; DWORD baseAddress; } w50_xprbundle;            /* CXBPackedResource: +8 the GPU data's address */
GLOBAL(unsigned char, water_initialized);     /* 5BD970 */
GLOBAL(long long, water_startTime);           /* 552D10 */
GLOBAL(int, water_time[2]);                   /* 552D18 */
GLOBAL(int, water_timeValid);                 /* 552D20 */
GLOBAL(w50_cvar_t, r_watertime);              /* 371178 */
GLOBAL(w50_cvar_t, r_waterscale);             /* 37118C */
GLOBAL(int, g_ExportPrecacheList[]);          /* 553E78: the CXBPackedResource of waterplain.xpr */
GLOBAL(const char *, water_envTextureName);   /* 3711D0 */
GLOBAL(const char *, water_bumpTextureName);  /* 3711D4 */
GLOBAL(w50_D3DSURFACE_DESC, water_envDesc);   /* 3A98C8 */
GLOBAL(w50_D3DSURFACE_DESC, water_bumpDesc);  /* 3A9824 */
int QueryPerformanceCounter(long long *count);                                    /* 200E2C (stdcall) */
void Cvar_RegisterVariable(w50_cvar_t *var);                                      /* 0422A0 */
int XBUtil_CreateNormalizationCubeMap(void **cubeMap, int size);                  /* 107EA0 (stack, ebx = size) */
w50_xprbundle *ExportPrecacheList_Load(void *self, const char *fileName, void *buffer, unsigned bufferSize);   /* 0C4E80 (stdcall): CXBPackedResource::Create */
DWORD *CXBPackedResource_GetData(const w50_xprbundle *self, const char *name);   /* 0C7510 (esi, stack) */
void Sys_Error(const char *fmt, ...);
int Water_LoadBumpMap(void);                                                      /* 015EC0 (not decompiled yet) */
DWORD *XPR_GetTexture(w50_xprbundle *bundle, const char *name);                  /* 015290 */
void Water_Init(void);                                                            /* 0152D0 */
void Water_SaveState(void);                                                       /* 015400 */
void Water_RestoreState(void);                                                    /* 015540 */
void Water_SetTextureStages(void);                                                /* 0159F0 */
void R_DrawSurfaceVerticesUP(w50_msurface_t *fa, int direction);                      /* 015BC0 */
#endif
