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

void XGLAPI glTexImage2D(int target, int level, int internalformat, int width, int height, int border, int format, int type,
                         const void *pixels);

#endif
