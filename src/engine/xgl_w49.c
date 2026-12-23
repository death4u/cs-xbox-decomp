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
