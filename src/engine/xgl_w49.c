/* xgl_w49.c - the Xbox GL layer, part 3 (agent w49): texture upload (glTexImage2D), the context creation and the qgl
 * setup.  Every header names the GL call and the D3D calls it makes. */
#include "xgl_w49.h"

#define XGL_SOURCE_FILE "\\Counter-Strike XBox\\GOLDSRC-XBOX\\engine\\opengl32.cpp"

/* the inlined D3DDevice_CreateTexture: header and texture memory from XMemAlloc; NULL when either fails */
static w49_D3DTexture *XGL_CreateTexture(DWORD size, DWORD format, DWORD textureSize)
{
    w49_D3DTexture *tex = XMemAlloc(sizeof(w49_D3DTexture), XALLOC_D3D_HEADER);
    if (tex) {
        void *mem = XMemAlloc(size, XALLOC_D3D_TEXTURE);
        if (!mem) {
            XMemFree(tex, XALLOC_D3D_HEADER_FREE);
            tex = NULL;
        } else {
            tex->Data = (DWORD)mem & 0x0FFFFFFF;
            tex->Common = W49_D3DCOMMON_TEXTURE;
            tex->Format = format;
            tex->Size = textureSize;
            tex->Lock = 0;
        }
    }
    return tex;
}

/* one mipmap level (1 or more) from GL's pixels: paletted textures swizzled (bytes per pixel = pitch / width), the
 * others compressed to DXT1 from 32-bit RGBA (source pitch = the destination's pitch) */
static void XGL_UploadLevel(int internalformat, const void *pixels, void *data, DWORD pitch, const w46_D3DSURFACE_DESC *desc)
{
    if (internalformat == GL_COLOR_INDEX8_EXT)
        XGSwizzleRect(pixels, 0, NULL, data, desc->Width, desc->Height, NULL, pitch / desc->Width);
    else
        XGCompressRect(data, D3DFMT_DXT1, pitch, desc->Width, desc->Height, pixels, D3DFMT_LIN_A8B8G8R8, pitch, 0.01f, 2);
}

/* 0728A0: glTexImage2D - (re)creates the bound texture object's D3D texture.  internalformat 9 (the engine's lightmap
 * pages) makes a linear D3DFMT_LIN_A8B8G8R8 texture and copies the pixels as they are (components 3); GL_COLOR_INDEX8_EXT
 * a swizzled D3DFMT_P8 (XGSwizzleRect); anything else DXT1 (XGCompressRect from RGBA bytes, alpha ref 0.01).  Level 0
 * makes a one-level texture (the old one released: TexMem_Untrack + D3DResource_Release); with xgl_mipmapsEnabled level
 * 1 recreates it with a full mip chain (D3D_EncodeTextureFormat levels 0), copying level 0 over (a quarter of pitch *
 * height bytes: DXT1 rows of blocks), and levels >= 1 are uploaded into it.  The size is optionally limited to 256 /
 * made square (both off), but the pixels are not resampled.  With cl_exportprecaches the level-0 pixels are written
 * to disk by gl_lasttexturename (".bmp_" and "lightmaps..." as lightmaps, ".spr", "models...").  D3D: the inlined
 * CreateTexture (XMemAlloc header + memory), D3DTexture_GetLevelDesc, BlockUntilNotBusy, the level's address
 * (30D040); texture memory accounting (TexMem_Track / TrackAll).  xgl_textureStagesValid = 0, except when the
 * allocation fails.  The GL arguments target, border, format and type are not looked at. */
void XGLAPI glTexImage2D(int target, int level, int internalformat, int width, int height, int border, int format, int type,
                         const void *pixels)
{
    xgl_texture_t *t = &xgl_textures[xgl_boundTexture[xgl_activeTexture]];
    unsigned char linear = 0;
    int w, h;
    DWORD size, texFormat, texSize, pitch, unused[3];
    void *data, *oldData;
    DWORD oldPitch;
    w46_D3DSURFACE_DESC desc;
    w49_D3DTexture *old;

    if (internalformat == 9) {
        linear = 1;
        internalformat = 3;
    }
    if (xgl_limitTextureSize) {
        if (width <= 256 && height <= 256) {
            w = width;
            h = height;
        } else if (width > height) {
            w = 256;
            h = (height << 8) / width;
        } else {
            h = 256;
            w = (width << 8) / height;
        }
    } else {
        w = width;
        h = height;
    }
    if (xgl_squareTextures) {
        if ((unsigned)h > (unsigned)w)
            w = h;
        else
            h = w;
    }

    if (level == 0) {
        int d3dFormat;
        if (cv_cl_exportprecaches.value != 0.0f) {
            if (strstr(gl_lasttexturename, ".bmp_"))
                ExportPrecache_WriteLightmap(pixels, w, h);
            if (strstr(gl_lasttexturename, ".spr"))
                ExportPrecache_WriteSprite(pixels, w, h);
            if (!strncmp(gl_lasttexturename, "models", 6))
                ExportPrecache_WriteModel(pixels, w, h);
            if (!strncmp(gl_lasttexturename, "lightmaps", 9))
                ExportPrecache_WriteLightmap(pixels, w, h);
        }
        d3dFormat = internalformat != GL_COLOR_INDEX8_EXT ? D3DFMT_DXT1 : D3DFMT_P8;
        if (linear)
            d3dFormat = D3DFMT_LIN_A8B8G8R8;
        if (t->d3dTexture) {
            TexMem_Untrack(t->d3dTexture, XGL_SOURCE_FILE, 3338);
            D3DResource_Release(t->d3dTexture);
        }
        size = D3D_EncodeTextureFormat(w, h, 1, 1, d3dFormat, 0, 0, 0, &texFormat, &texSize);
        t->d3dTexture = XGL_CreateTexture(size, texFormat, texSize);
        if (!t->d3dTexture)
            return;
        D3DTexture_GetLevelDesc(t->d3dTexture, 0, &desc);
        D3DResource_BlockUntilNotBusy(t->d3dTexture);
        D3DTexture_GetLevelData(t->d3dTexture, 0, 0, &data, &pitch, &unused[0], &unused[1], &unused[2]);
        if (linear)
            memcpy(data, pixels, pitch * desc.Height);
        else if (internalformat == GL_COLOR_INDEX8_EXT)
            XGSwizzleRect(pixels, 0, NULL, data, desc.Width, desc.Height, NULL, 1);
        else
            XGCompressRect(data, D3DFMT_DXT1, pitch, desc.Width, desc.Height, pixels, D3DFMT_LIN_A8B8G8R8, desc.Width * 4, 0.01f, 2);
        TexMem_Track(t->d3dTexture, 0, XGL_SOURCE_FILE, 3367);
        t->components = internalformat;
        t->width = w;
        t->height = h;
        t->unknown0C[0] = width;
        t->unknown0C[1] = height;
    } else if (level == 1) {
        int d3dFormat;
        if (!xgl_mipmapsEnabled)
            goto done;
        old = t->d3dTexture;
        d3dFormat = (internalformat != GL_COLOR_INDEX8_EXT) + D3DFMT_P8;
        D3DTexture_GetLevelDesc(old, 0, &desc);
        t->d3dTexture = NULL;
        size = D3D_EncodeTextureFormat(desc.Width, desc.Height, 1, 0, d3dFormat, 0, 0, 0, &texFormat, &texSize);
        t->d3dTexture = XGL_CreateTexture(size, texFormat, texSize);
        if (!t->d3dTexture) {
            t->d3dTexture = old;
            return;
        }
        D3DResource_BlockUntilNotBusy(old);
        D3DTexture_GetLevelData(old, 0, 0, &oldData, &oldPitch, &unused[0], &unused[1], &unused[2]);
        D3DResource_BlockUntilNotBusy(t->d3dTexture);
        D3DTexture_GetLevelData(t->d3dTexture, 0, 0, &data, &pitch, &unused[0], &unused[1], &unused[2]);
        memcpy(data, oldData, (oldPitch * desc.Height) >> 2);
        TexMem_Untrack(old, XGL_SOURCE_FILE, 3416);
        D3DResource_Release(old);
        D3DTexture_GetLevelDesc(t->d3dTexture, 1, &desc);
        D3DResource_BlockUntilNotBusy(t->d3dTexture);
        D3DTexture_GetLevelData(t->d3dTexture, 0, 1, &data, &pitch, &unused[0], &unused[1], &unused[2]);
        XGL_UploadLevel(internalformat, pixels, data, pitch, &desc);
        TexMem_TrackAll(t->d3dTexture, XGL_SOURCE_FILE, 3439);
    } else {
        if (!xgl_mipmapsEnabled)
            goto done;
        if (!t->d3dTexture)
            return;
        D3DTexture_GetLevelDesc(t->d3dTexture, level, &desc);
        D3DResource_BlockUntilNotBusy(t->d3dTexture);
        D3DTexture_GetLevelData(t->d3dTexture, 0, level, &data, &pitch, &unused[0], &unused[1], &unused[2]);
        XGL_UploadLevel(internalformat, pixels, data, pitch, &desc);
        TexMem_TrackAll(t->d3dTexture, XGL_SOURCE_FILE, 3465);
    }
done:
    xgl_textureStagesValid = 0;
}

/* 0720E0: XGL_CreateContext (eax = dc) - the layer's state to its defaults: 640 x 480, GL_MODULATE on both stages,
 * culling and GL_TEXTURE_2D (stage 0) off but stage 1's flag on, glCullFace(GL_BACK), two texture stages, mipmaps on;
 * every texture object empty (filters min POINT / mag LINEAR / mip LINEAR, WRAP).  D3D: dirty flags 0xFF0200, the
 * device's view and world transforms reset to identity in place and SetTransform(PROJECTION, identity); the render
 * state and texture stage state caches loaded from D3D's current state (render states 1..255, stage 0 (and 1) states
 * 1..23), the texture cache cleared; then render states 0x67 = 0, DITHERENABLE = 1, stage 0 (1) TEXCOORDINDEX = 0 (1)
 * and render state 0x66 = 0 through the cache.  The device's viewport is saved into a malloc'd copy.  Returns 1. */
int XGL_CreateContext(int dc)
{
    int i;
    char *dev;

    xgl_dc = dc;
    xgl_context3A[0] = 0x3A;
    xgl_context3A[1] = 0x3A;
    xgl_context3A_2 = 0x3A;
    xgl_texEnvMode[0] = GL_MODULATE;
    xgl_texEnvMode[1] = GL_MODULATE;
    xgl_width = 640;
    xgl_height = 480;
    xgl_vertexFVF = 0;
    xgl_context1 = 1;
    xgl_device = g_pd3dDevice;
    xgl_context32 = 0x32;
    xgl_limitTextureSize = 0;
    xgl_squareTextures = 0;
    xgl_multitexture = 1;
    xgl_flag4527FC = 0;
    xgl_mipmapsEnabled = 1;
    xgl_cullFace = GL_BACK;
    xgl_cullEnabled = 0;
    xgl_textureStagesValid = 0;
    xgl_texture2DEnabled = 0;
    xgl_texture2DEnabled1 = 1;
    gl_alphatexture_uploaded = 0;
    xgl_context0[0] = 0;
    xgl_context0[1] = 0;
    xgl_context0[2] = 0;
    xgl_activeTexture = 0;
    for (i = 0; i < XGL_MAX_TEXTURES; i++) {
        xgl_texture_t *t = &xgl_textures[i];
        t->d3dTexture = NULL;
        t->minFilter = D3DTEXF_POINT;
        t->magFilter = D3DTEXF_LINEAR;
        t->mipFilter = D3DTEXF_LINEAR;
        t->addressU = D3DTADDRESS_WRAP;
        t->addressV = D3DTADDRESS_WRAP;
    }
    dev = D3D__pDevice;
    D3D__DirtyFlags |= 0xFF0200;
    memcpy(XGL_DEVICE_VIEW(dev), xgl_identityMatrix, 64);
    memcpy(XGL_DEVICE_WORLD(dev), xgl_identityMatrix, 64);
    D3DDevice_SetTransform(D3DTS_PROJECTION, xgl_identityMatrix);
    memcpy(&xgl_renderStateCache[1], &D3D__RenderState[1], 0xFF * 4);
    memcpy(&xgl_textureStateCache[0][1], &D3D__TextureState[0][1], 0x17 * 4);
    if (xgl_multitexture)
        memcpy(&xgl_textureStateCache[1][1], &D3D__TextureState[1][1], 0x17 * 4);
    xgl_textureCache[0] = NULL;
    xgl_textureCache[1] = NULL;
    XGL_SetRenderState(D3DRS_0x67, 0);
    XGL_SetRenderState(D3DRS_DITHERENABLE, 1);
    XGL_SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
    if (xgl_multitexture == 1)
        XGL_SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
    XGL_SetRenderState(D3DRS_0x66, 0);
    xgl_savedViewport = malloc(0x18);
    memcpy(xgl_savedViewport, XGL_DEVICE_VIEWPORT(D3D__pDevice), 0x18);
    return 1;
}

/* 06EBD0: XGL_Unsupported7 (shared no-op of 7-dword GL calls: glBitmap, glCopyTexImage1D, glReadPixels, glTexSubImage1D) */
void XGLAPI XGL_Unsupported7(int a, int b, int c, int d, int e, int f, int g)
{
}

/* 06EC10: XGL_ReturnFalse (shared GL_FALSE of glIsEnabled, glIsList, glIsTexture) */
unsigned char XGLAPI XGL_ReturnFalse(int a)
{
    return 0;
}

/* 06EC20: XGL_Unsupported14 (shared no-op of 14-dword GL calls: glMap2d) */
void XGLAPI XGL_Unsupported14(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k, int l, int m, int n)
{
}

/* 06EC30: XGL_Unsupported10 (shared no-op of 10-dword GL calls: glMap2f, glMapGrid2d) */
void XGLAPI XGL_Unsupported10(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j)
{
}

/* The remaining unsupported GL calls share no-ops the linker folded with other code (ret N at 1141E0, 10C990, 1143A0,
 * 1AF330, 10C940; xor eax, eax / ret at 1A7550): these are the same no-ops for the qgl table, not those functions. */
void XGLAPI XGL_Nop0(void) {}
void XGLAPI XGL_Nop1(int a) {}
void XGLAPI XGL_Nop2(int a, int b) {}
void XGLAPI XGL_Nop3(int a, int b, int c) {}
void XGLAPI XGL_Nop6(int a, int b, int c, int d, int e, int f) {}
int XGL_Nop0Ret0(void) { return 0; }

#define XGL_SET(name, impl) (dll_##name = (void *)(impl), q##name = (q##name##_t)(void *)(impl))

/* 073290: XGL_InitQGL - once (xgl_qglInitDone): the identity matrix (553120); the layer's pixel shader (xgl_pixelShader,
 * used by Draw_TexturedQuad) made inline like D3DDevice_CreatePixelShader (XMemAlloc of the object with a copy of the
 * definition): one combiner stage, RGB = texture * diffuse (A = texture0, B = diffuse), alpha = texture alpha *
 * diffuse alpha, final combiner = the stage's result; then every qglX and dllX pointer set to its Xbox implementation
 * (docs/qgl_w22.tsv; the unsupported ones share no-ops, glGetLevelParameter*v NULL), the SGIS multitexture extension
 * pointers to glSelectTextureSGIS / glMTexCoord2fSGIS, three other extension pointers NULL; and cl_dynamicgamma's
 * render target and shader (DynamicGamma_Init).  Returns 1. */
int XGL_InitQGL(void)
{
    w49_D3DPIXELSHADERDEF def;
    w49_D3DPixelShader *shader;
    float *identity = (float *)xgl_identityMatrix;

    if (xgl_qglInitDone)
        return 1;
    memset(&def, 0, sizeof(def));
    xgl_qglInitDone = 1;
    identity[0] = 1.0f; identity[1] = 0; identity[2] = 0; identity[3] = 0;
    identity[4] = 0; identity[5] = 1.0f; identity[6] = 0; identity[7] = 0;
    identity[8] = 0; identity[9] = 0; identity[10] = 1.0f; identity[11] = 0;
    identity[12] = 0; identity[13] = 0; identity[14] = 0; identity[15] = 1.0f;
    def.PSCombinerCount = 1;
    def.PSTextureModes = 1;
    def.PSRGBInputs[0] = 0x08040000;
    def.PSAlphaInputs[0] = 0x18140000;
    def.PSRGBOutputs[0] = 0xC0;
    def.PSAlphaOutputs[0] = 0xC0;
    def.PSFinalCombinerInputsABCD = 0x010C0002;
    def.PSFinalCombinerInputsEFG = 0x1C00;
    def.PSFinalCombinerConstant0 = 0xDADADA;
    def.PSFinalCombinerConstant1 = 0x101010;
    def.PSFinalCombinerConstants = 0x10;
    shader = XMemAlloc(sizeof(w49_D3DPixelShader), XALLOC_D3D_HEADER_FREE);
    if (shader) {
        shader->refCount = 1;
        shader->flags = 1;
        shader->def = &shader->defCopy;
        shader->defCopy = def;
        xgl_pixelShader = (DWORD)shader;
    }
#include "qgl_setup_w49.inc"
    DynamicGamma_Init(&DynamicGamma_active);
    return 1;
}
