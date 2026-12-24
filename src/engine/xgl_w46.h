/* xgl_w46.h - the Xbox GL layer, part 2 (agent w46): glBegin / glEnd, glEnable / glDisable, the texture objects and
 * the emulated texture environment, texture upload, the 2D quad helpers and the qgl setup.  Builds on xgl_w44.h. */
#ifndef XGL_W46_H
#define XGL_W46_H
#include "w46_test_redirect.h"
#include "xgl_w44.h"
#include "engine_w4.h"
#include <stddef.h>
void *memset(void *d, int c, unsigned n);

/* c2 (src/cl_dll) calls glEnable / glDisable directly as cdecl C functions (weak thunks to the originals in the test
 * image); the stdcall implementations here take other names in the test build only */
#ifdef DECOMP_TEST
#define glEnable w46_glEnable
#define glDisable w46_glDisable
#endif

/* ---- GL constants */
#define GL_POINTS 0
#define GL_QUADS 7
#define GL_CULL_FACE 0x0B44
#define GL_FOG 0x0B60
#define GL_DEPTH_TEST 0x0B71
#define GL_STENCIL_TEST 0x0B90
#define GL_ALPHA_TEST 0x0BC0
#define GL_BLEND 0x0BE2
#define GL_TEXTURE_2D 0x0DE1
#define GL_POLYGON_OFFSET_FILL 0x8037
#define GL_BACK 0x0405
#define GL_POINT 0x1B00
#define GL_LINE 0x1B01
#define GL_FILL 0x1B02
#define GL_FLAT 0x1D00
#define GL_SMOOTH 0x1D01
#define GL_REPLACE 0x1E01
#define GL_MODULATE 0x2100
#define GL_DECAL 0x2101
#define GL_NEAREST 0x2600
#define GL_LINEAR 0x2601
#define GL_NEAREST_MIPMAP_NEAREST 0x2700
#define GL_LINEAR_MIPMAP_NEAREST 0x2701
#define GL_NEAREST_MIPMAP_LINEAR 0x2702
#define GL_LINEAR_MIPMAP_LINEAR 0x2703
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_CLAMP 0x2900

/* ---- Direct3D (Xbox) numbers */
/* render states */
#define D3DRS_ALPHAFUNC 0x3A
#define D3DRS_ALPHABLENDENABLE 0x3B
#define D3DRS_ALPHATESTENABLE 0x3C
#define D3DRS_ALPHAREF 0x3D
#define D3DRS_SRCBLEND 0x3E
#define D3DRS_DESTBLEND 0x3F
#define D3DRS_SHADEMODE 0x42
#define D3DRS_FOGENABLE 0x5C
#define D3DRS_RANGEFOGENABLE 0x61
#define D3DRS_FILLMODE 0x8B
#define D3DRS_ZENABLE 0x8F
#define D3DRS_STENCILENABLE 0x90
#define D3DRS_CULLMODE 0x93
#define D3DCULL_NONE 0
#define D3DCULL_CW 0x900
#define D3DCULL_CCW 0x901
#define D3DCMP_GREATEREQUAL 0x206
#define D3DBLEND_SRCALPHA 0x302
#define D3DBLEND_INVSRCALPHA 0x303
/* texture stage states */
#define D3DTSS_ADDRESSU 0
#define D3DTSS_ADDRESSV 1
#define D3DTSS_MAGFILTER 3
#define D3DTSS_MINFILTER 4
#define D3DTSS_MIPFILTER 5
#define D3DTSS_MAXANISOTROPY 8
#define D3DTSS_COLOROP 12
#define D3DTSS_COLORARG1 14
#define D3DTSS_COLORARG2 15
#define D3DTSS_ALPHAOP 16
#define D3DTSS_ALPHAARG1 18
#define D3DTSS_ALPHAARG2 19
#define D3DTOP_DISABLE 1
#define D3DTOP_SELECTARG1 2
#define D3DTOP_SELECTARG2 3
#define D3DTOP_MODULATE 4
#define D3DTOP_BLENDTEXTUREALPHA 14
#define D3DTA_DIFFUSE 0
#define D3DTA_CURRENT 1
#define D3DTA_TEXTURE 2
#define D3DTA_COMPLEMENT 0x10
#define D3DTEXF_NONE 0
#define D3DTEXF_POINT 1
#define D3DTEXF_LINEAR 2
#define D3DTEXF_ANISOTROPIC 3
#define D3DTADDRESS_WRAP 1
#define D3DTADDRESS_CLAMP 3
/* primitives, FVFs */
#define D3DPT_QUADLIST 8
#define XGL_FVF_2D_COLOR 0x44                   /* XYZRHW | DIFFUSE */
/* NV2A */
#define NV097_SET_BEGIN_END 0x417FC             /* 1 dword: D3DPRIMITIVETYPE, 0 = end */
#define D3DDEVICE_STATEFLAGS(dev) (*(DWORD *)((char *)(dev) + 8))
#define D3DSTATE_BEGIN 0x800                    /* inside Begin / End */

/* D3D library functions (not decompiled: the GXM layer replaces them) */
void D3DDevice_SetPixelShader(DWORD handle);                         /* 304F70 (eax = handle) */
void D3DDevice_SetVertexShader(DWORD handle);                        /* 307AD0 (stdcall): a handle or an FVF */
void D3DDevice_DrawVerticesUP(int primitiveType, int vertexCount, const void *vertices, int stride);   /* 308200 (stdcall) */
void D3DDevice_SetStreamSource(int stream, void *vertexBuffer, int stride);   /* 3070C0 (eax, ebx, stack) */
void D3D_LazySetState(void);                                         /* 310470: flush the dirty state before Begin / Draw */
void D3DDevice_End(void);                                            /* 308820 */
void DynamicGamma_BeginFrame(void);                                  /* 0C21D0 (second chat) */

/* ---- the layer's state */
/* a texture object (glBindTexture name -> slot) */
typedef struct {
    int components;          /* +00: internal format of glTexImage2D: 1, 3 (RGB) or 4 (RGBA); 0 = never loaded (3) */
    int width, height;       /* +04: of the D3D texture's top level (GL_LoadXboxTexture) */
    int unknown0C[2];
    int mipFilter;           /* +14: D3DTEXF_ (GL_TEXTURE_MIN_FILTER's mipmap part) */
    int minFilter;           /* +18 */
    int magFilter;           /* +1C */
    int addressU;            /* +20: D3DTADDRESS_ (GL_TEXTURE_WRAP_S) */
    int addressV;            /* +24 */
    void *d3dTexture;        /* +28: IDirect3DTexture8 */
} xgl_texture_t;
GLOBAL(xgl_texture_t, xgl_textures[]);           /* 452DFC (stride 0x2C; the D3D textures at 452E24) */
GLOBAL(int, xgl_boundTexture[2]);                /* 45280C: glBindTexture name per stage */
GLOBAL(int, xgl_texEnvMode[4]);                  /* 452820: glTexEnvf GL_TEXTURE_ENV_MODE per stage */
GLOBAL(int, xgl_textureStagesValid);             /* 4527E4: XGL_ApplyTextureStages has nothing to do */
GLOBAL(int, xgl_useTextureStages);               /* 378878: 0 while a pixel shader replaces the emulated texture environment */
GLOBAL(int, r_onlyClientDraws);                  /* 551998: blend / alpha test enables ignored while set */
GLOBAL(int, xgl_texture2DEnabled1);              /* 4527F0: GL_TEXTURE_2D on stage 1 */
GLOBAL(unsigned char, xgl_setFVFOnBegin);        /* 378877: glBegin sets the textured FVF as vertex shader */
GLOBAL(int, xgl_beginMode);                      /* 4527D8: glBegin's mode */
GLOBAL(int, xgl_beginCount);                     /* 45279C: cleared by glBegin */
GLOBAL(DWORD, xgl_pixelShader);                  /* 49EE0C: the pixel shader Draw_TexturedQuad restores */
GLOBAL(unsigned char, DynamicGamma_active);      /* 5539F8: cl_dynamicgamma's render target is bound */
GLOBAL(int, xgl_cullEnabled);                    /* 4527E0 */
GLOBAL(int, xgl_cullFace);                       /* 4527D0: glCullFace's face */
GLOBAL(float, xgl_savedMaxZ);                    /* 4527DC: the viewport MaxZ before GL_POLYGON_OFFSET_FILL */

void XGL_ApplyTextureStages(void);

/* ---- batch 2: the simple state entry points */
#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_DEPTH_BUFFER_BIT 0x0100
#define GL_STENCIL_BUFFER_BIT 0x0400
#define GL_FOG_DENSITY 0x0B62
#define GL_FOG_START 0x0B63
#define GL_FOG_END 0x0B64
#define GL_FOG_MODE 0x0B65
#define GL_EXP 0x0800
#define GL_EXP2 0x0801
#define GL_VENDOR 0x1F00
#define GL_RENDERER 0x1F01
#define GL_VERSION 0x1F02
#define GL_EXTENSIONS 0x1F03
#define GL_MODELVIEW 0x1700
#define GL_TEXTURE_ENV_MODE 0x2200
#define GL_KEEP 0x1E00
#define GL_INCR 0x1E02
#define GL_DECR 0x1E03
#define GL_INVERT 0x150A
#define TEXTURE0_SGIS 0x835E
#define D3DRS_STENCILZFAIL 0x44
#define D3DRS_STENCILPASS 0x45
#define D3DRS_STENCILFUNC 0x46
#define D3DRS_STENCILREF 0x47
#define D3DRS_STENCILMASK 0x49
#define D3DRS_ZFUNC 0x39
#define D3DRS_ZWRITEENABLE 0x40
#define D3DRS_FOGTABLEMODE 0x5D
#define D3DRS_FOGSTART 0x5E
#define D3DRS_FOGEND 0x5F
#define D3DRS_FOGDENSITY 0x60
#define D3DRS_FOGCOLOR 0x8A
#define D3DRS_STENCILFAIL 0x91
#define D3DSTENCILOP_INCR 0x8507
#define D3DSTENCILOP_DECR 0x8508
#define D3DCLEAR_TARGET 0xF0
#define D3DCLEAR_ZBUFFER 1
#define D3DCLEAR_STENCIL 2
#define NV097_SET_TEXCOORD1_2F 0x818D0          /* SET_VERTEX_DATA2F_M(10) */
void D3DDevice_Clear(int count, const void *rects, DWORD flags, DWORD color, float z, DWORD stencil);   /* 309810 (stdcall) */
void D3DDevice_SetTransform(int state, const float *matrix);            /* 3060E0 (eax = state, edx = matrix) */
int D3DResource_Release(void *resource);                                /* 307FD0 (stdcall): the new reference count */
void TexMem_Untrack(void *texture, const char *file, int line);         /* 0B18B0 (eax = texture): texture memory accounting */
void XGLAPI glTexCoord2f(float s, float t);
void XGLAPI glVertex2f(float x, float y);
/* the matrix stacks of glPushMatrix / glPopMatrix (a growable array of 4x4 matrices) */
typedef struct { float (*data)[16]; int count; int capacity; } xgl_matrixStack_t;
GLOBAL(xgl_matrixStack_t, xgl_modelviewStack);   /* 382070 */
GLOBAL(xgl_matrixStack_t, xgl_projectionStack);  /* 38207C */
GLOBAL(const float, xgl_identityMatrix[16]);     /* 553120 */
GLOBAL(const char *, xgl_vendorString);          /* 3A3FE4: glGetString(GL_VENDOR) */
GLOBAL(int, xgl_rotatePiInit);                   /* 5D14A0: bit 0: xgl_rotatePi computed */
GLOBAL(double, xgl_rotatePi);                    /* 5D1498 */
GLOBAL(const void *, xgl_vertexPointer);         /* 452854 */
GLOBAL(int, xgl_vertexStride);                   /* 452860 */
GLOBAL(const void *, xgl_texCoordPointer);       /* 45285C */
GLOBAL(int, xgl_texCoordStride);                 /* 452864 */
GLOBAL(const void *, xgl_colorPointer);          /* 452858 */
GLOBAL(DWORD, xgl_fogColor);                     /* 551EAC: glFogfv's colour as a D3DCOLOR */
void Con_Printf(const char *fmt, ...);
void *malloc(unsigned n); void free(void *p); void *memcpy(void *d, const void *s, unsigned n);
void MatrixStack_Push(xgl_matrixStack_t *stack, const float *m);
int XGL_StencilOp(int op);
void XGL_GetTexCoordScale(int *width, int *height);
#ifdef XREAL_X87
static inline xreal XGL_fsin(xreal x) { xreal r; __asm__("fsin" : "=t"(r) : "0"(x)); return r; }
static inline xreal XGL_fcos(xreal x) { xreal r; __asm__("fcos" : "=t"(r) : "0"(x)); return r; }
static inline xreal XGL_atan(xreal y) { xreal r; __asm__("fld1\n\tfpatan" : "=t"(r) : "0"(y)); return r; }
#else
double sin(double); double cos(double); double atan(double);
#define XGL_fsin sin
#define XGL_fcos cos
#define XGL_atan atan
#endif

/* ---- batch 3: textures from the map's / the game's .xpr bundles */
typedef struct {
    int texnum;
    short servercount, paletteslot;     /* +4, +6 */
    int width, height;                  /* +8 */
    int mipmap;                         /* +10 */
    char identifier[64];                /* +14 */
} w46_gltexture_t;                      /* 0x54: gltexture_t of gl_draw.c (also private in w10 / w16: candidate for a shared header) */
GLOBAL(w46_gltexture_t, gltextures[1500]);     /* 723280 */
GLOBAL(int, numgltextures);                     /* 723268 */
GLOBAL(int, xpr_numtextures);                   /* 377788: the next GL texture name of GL_LoadPicture */
GLOBAL(int, gl_servercount);                    /* 551D98 */
GLOBAL(int, gl_texture_filter_min);             /* 3729B0 */
GLOBAL(int, gl_texture_filter);                 /* 3729B4 */
GLOBAL(int, loadscreen_off);                    /* 5520B4 */
GLOBAL(int, loadscreen_count);                  /* 37A5B8 */
GLOBAL(int, loadscreen_max);                    /* 5520A8 */
GLOBAL(int, g_ExportPrecacheList[]);            /* 553E78: the game's texture bundle */
GLOBAL(unsigned char, xgl_prodigyHeadFix);      /* 551E74: de_prodigy's militia uses militiahead3 for militiahead2 */
GLOBAL(int, xgl_handTexture);                   /* 3A3FE0: the shared "...hand" view-model texture: -1 not loaded, -2 loading */
typedef struct { DWORD Format, Type, Usage, Size, MultiSampleType, Width, Height; } w46_D3DSURFACE_DESC;
#define D3DFMT_DXT3 0x0E
/* an .xpr bundle as the engine keeps it */
typedef struct { char *base; int unknown04; char *gpuBase; int unknown0C, unknown10; void *names; int count; } w46_xprBundle_t;
void *ExportPrecacheList_Find(void *self, const char *name);           /* 0C4C20 (edi = self; pops its argument) */
void *XPRBundle_Find(w46_xprBundle_t *bundle, const char *name);       /* 0C7510 (esi = bundle; pops its argument) */
void D3DTexture_GetLevelDesc(void *texture, int level, w46_D3DSURFACE_DESC *desc);   /* 30CFA0 (edi, ebx, esi) */
void LoadScreen_Progress(const char *name, int count, int frac);       /* 0C2FE0 */
void XGLAPI glTexParameterf(int target, int pname, float param);
int GL_LoadXboxTexture(const char *name, int mipmap, int type, int slot, int texnum);
int strcmp(const char *a, const char *b);
unsigned strlen(const char *s);

#endif
