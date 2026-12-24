/* xgl_w49.h - the Xbox GL layer, part 3 (agent w49): texture upload (glTexImage2D), the context creation and the
 * qgl setup.  Builds on xgl_w44.h / xgl_w46.h. */
#ifndef XGL_W49_H
#define XGL_W49_H
#include "w49_test_redirect.h"
#include "xgl_w46.h"

#define GL_COLOR_INDEX8_EXT 0x80E5
/* Xbox D3DFORMATs */
#define D3DFMT_P8 0x0B
#define D3DFMT_DXT1 0x0C
#define D3DFMT_LIN_A8B8G8R8 0x3F
/* XMemAlloc attributes of D3D resources */
#define XALLOC_D3D_HEADER 0x64800000          /* a resource header (D3D's allocator id, zeroed) */
#define XALLOC_D3D_TEXTURE 0xB7800000         /* physical, contiguous, write-combined texture memory */
#define XALLOC_D3D_HEADER_FREE 0x24800000

/* an IDirect3DTexture8 as the Xbox lays it out (resource header) */
typedef struct { DWORD Common, Data, Lock, Format, Size; } w49_D3DTexture;
#define W49_D3DCOMMON_TEXTURE 0x1040001       /* refcount 1, D3DCOMMON_TYPE_TEXTURE, D3DCOMMON_D3DCREATED */

typedef struct { const char *name; char *string; int flags; float value; void *next; } w49_cvar_t;
GLOBAL(w49_cvar_t, cv_cl_exportprecaches);     /* 37A5C8: cl_exportprecaches: write every uploaded texture to disk */
GLOBAL(char, gl_lasttexturename[64]);          /* 526BE8: name of the texture GL_LoadTexture is uploading */
GLOBAL(int, xgl_limitTextureSize);             /* 4527EC: glTexImage2D scales textures down to 256 (context: 0) */
GLOBAL(int, xgl_squareTextures);               /* 452800: glTexImage2D makes textures square (context: 0) */
GLOBAL(int, xgl_mipmapsEnabled);               /* 4527F8: glTexImage2D takes levels > 0 (context: 1) */

/* the XGraphics library and D3D internals (not decompiled: the GXM layer replaces them) */
/* XMemAlloc 202E9A, XMemFree 202F3A (stdcall; the Vita's are in src/platform/vita/xapi_sys.c) */
void *XGLAPI XMemAlloc(DWORD size, DWORD attrs);
void XGLAPI XMemFree(void *p, DWORD attrs);
void XGLAPI XGSwizzleRect(const void *source, int pitch, const void *rect, void *dest, int width, int height,
                          const void *point, int bytesPerPixel);    /* 2D0D01 (stdcall) */
int XGCompressRect(void *dest, int destFormat, int destPitch, int width, int height, const void *source, int sourceFormat,
                   int sourcePitch, float alphaRef, int flags);     /* 2D198E (stdcall; LTCG: flags in eax) */
DWORD D3D_EncodeTextureFormat(int width, int height, int depth, int levels, int format, int a5, int a6, int a7,
                              DWORD *formatOut, DWORD *sizeOut);    /* 30D310 (eax = width, edx = height; returns the size) */
void D3DResource_BlockUntilNotBusy(void *resource);                 /* 30A3E0 (eax = resource) */
void XGLAPI D3DTexture_GetLevelData(void *texture, int face, int level, void **data, DWORD *pitch, DWORD *a5, DWORD *a6,
                             DWORD *a7);                            /* 30D040 (stdcall): the CPU address and pitch of a level */
void TexMem_Track(void *texture, int level, const char *file, int line);   /* 0B1850 (eax = texture, ecx = level) */
void TexMem_TrackAll(void *texture, const char *file, int line);    /* 0B17C0 (eax = texture): every level */
/* cl_exportprecaches: the texture written to disk by gl_lasttexturename (second chat's range) */
void XGLAPI ExportPrecache_WriteLightmap(const void *pixels, int width, int height);   /* 0C3650 (stdcall) */
void XGLAPI ExportPrecache_WriteSprite(const void *pixels, int width, int height);     /* 0C34F0 (stdcall) */
void XGLAPI ExportPrecache_WriteModel(const void *pixels, int width, int height);      /* 0C35A0 (stdcall) */
char *strstr(const char *s, const char *f);
int strncmp(const char *a, const char *b, unsigned n);

/* ---- the context (XGL_CreateContext) */
GLOBAL(int, xgl_dc);                           /* 4527AC: the device context the engine passed */
GLOBAL(int, xgl_context3A[2]);                 /* 4527B0, 4527B4: 0x3A (never read) */
GLOBAL(int, xgl_context32);                    /* 4527B8: 0x32 (never read) */
GLOBAL(int, xgl_context3A_2);                  /* 4527BC: 0x3A (never read) */
GLOBAL(void *, xgl_device);                    /* 4527C0: g_pd3dDevice when the context was made (never read) */
GLOBAL(void *, xgl_savedViewport);             /* 4527C4: malloc'd copy of the device's viewport at context creation */
GLOBAL(int, xgl_width);                        /* 4527A0: 640 */
GLOBAL(int, xgl_height);                       /* 4527A4: 480 */
GLOBAL(int, xgl_context1);                     /* 452804: 1 (never read) */
GLOBAL(int, xgl_multitexture);                 /* 4527F4: two texture stages (1) */
GLOBAL(int, xgl_flag4527FC);                   /* 4527FC: 0 (read by 0C2AC0 / 0C2BC0) */
GLOBAL(int, xgl_context0[3]);                  /* 452790..452798: 0 (never read) */
GLOBAL(int, gl_alphatexture_uploaded);         /* 452808 */
GLOBAL(void *, g_pd3dDevice);                  /* 553618 */
#define XGL_MAX_TEXTURES 4096                  /* xgl_textures 452DFC .. 47EDFC */
#define D3DRS_DITHERENABLE 0x41
#define D3DRS_0x66 0x66                        /* deferred render states (dirty 0x1200 / 0x3000) */
#define D3DRS_0x67 0x67
#define XGL_DEVICE_VIEW(dev) ((float *)((char *)(dev) + 0xC60))
#define XGL_DEVICE_WORLD(dev) ((float *)((char *)(dev) + 0xDE0))
#define XGL_DEVICE_VIEWPORT(dev) ((char *)(dev) + 0xEE0)
int XGL_CreateContext(int dc);

/* ---- the qgl setup (XGL_InitQGL) */
#include "qgl_w22.h"
#include "qgl_dll_w49.h"
GLOBAL(unsigned char, xgl_qglInitDone);        /* 5BD971: XGL_InitQGL ran */
/* D3DPIXELSHADERDEF (Xbox: the register combiner program) */
typedef struct {
    DWORD PSAlphaInputs[8], PSFinalCombinerInputsABCD, PSFinalCombinerInputsEFG, PSConstant0[8], PSConstant1[8], PSAlphaOutputs[8],
          PSRGBInputs[8], PSCompareMode, PSFinalCombinerConstant0, PSFinalCombinerConstant1, PSRGBOutputs[8], PSCombinerCount,
          PSTextureModes, PSDotMapping, PSInputTexture, PSC0Mapping, PSC1Mapping, PSFinalCombinerConstants;
} w49_D3DPIXELSHADERDEF;
/* a pixel shader object as D3DDevice_CreatePixelShader makes it */
typedef struct { DWORD refCount, flags; w49_D3DPIXELSHADERDEF *def; w49_D3DPIXELSHADERDEF defCopy; } w49_D3DPixelShader;
int XGLAPI PostEffects_Init(void *state);    /* 0BFA40 (stdcall; second chat's range): cl_dynamicgamma's target and shader (src/engine/posteffects_c2.c).
                                                  It was declared as DynamicGamma_Init, which is 0BDE40: the Vita build called that one on the whole object */
int XGL_InitQGL(void);
void XGLAPI XGL_Unsupported7(int a, int b, int c, int d, int e, int f, int g);
unsigned char XGLAPI XGL_ReturnFalse(int a);
void XGLAPI XGL_Unsupported14(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k, int l, int m, int n);
void XGLAPI XGL_Unsupported10(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j);
void XGLAPI XGL_Nop0(void);
void XGLAPI XGL_Nop1(int a);
void XGLAPI XGL_Nop2(int a, int b);
void XGLAPI XGL_Nop3(int a, int b, int c);
void XGLAPI XGL_Nop6(int a, int b, int c, int d, int e, int f);
int XGL_Nop0Ret0(void);

void XGLAPI glTexImage2D(int target, int level, int internalformat, int width, int height, int border, int format, int type,
                         const void *pixels);

#endif
