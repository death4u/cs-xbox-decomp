/* gl_vid_w39.c - the GL start-up of the Xbox engine (GoldSrc gl_vidnt.c), agent w39 */
#define W39_DEFINES_GL_BeginRendering
#define W39_DEFINES_VID_WriteBuffer
#include "r_w39.h"
#undef GL_Init
#undef GL_SetMode

/* 056A10: GL_BeginRendering (esi = x, edx = y, ecx = width, stack = height): the whole window, as vid.width/height
 * and the console size too */
void GL_BeginRendering(int *x, int *y, int *width, int *height)
{
    *y = 0;
    *x = 0;
    *width = window_rect.right - window_rect.left;
    *height = window_rect.bottom - window_rect.top;
    vid_conwidth = vid_width = *width;
    vid_conheight = vid_height = *height;
    qglViewport(*x, *y, *width, *height);
    GLimp_LogNewFrame();
}

/* 0568E0: GL_Init: the GL strings, extensions, the default state (front faces culled, alpha test NOTEQUAL 0,
 * flat shading, NEAREST filters, REPEAT wrap, REPLACE), then the hardware config */
void GL_Init(void)
{
    gl_vendor = (const char *)qglGetString(0x1F00);     /* GL_VENDOR */
    gl_renderer = (const char *)qglGetString(0x1F01);
    gl_version = (const char *)qglGetString(0x1F02);
    gl_extensions = (const char *)qglGetString(0x1F03);
    CheckMultiTextureExtensions();
    CheckATINPatchExtensions();
    qglClearColor(1.0f, 0, 0, 0);
    qglCullFace(0x404);                     /* GL_FRONT */
    qglEnable(GL_TEXTURE_2D);
    qglEnable(GL_ALPHA_TEST);
    qglAlphaFunc(0x205, 0);                 /* GL_NOTEQUAL */
    qglPolygonMode(0x408, 0x1B02);          /* GL_FRONT_AND_BACK, GL_FILL */
    qglShadeModel(GL_FLAT);
    qglTexParameterf(GL_TEXTURE_2D, 0x2801, 9728.0f);   /* GL_TEXTURE_MIN_FILTER, GL_NEAREST */
    qglTexParameterf(GL_TEXTURE_2D, 0x2800, 9728.0f);   /* GL_TEXTURE_MAG_FILTER, GL_NEAREST */
    qglTexParameterf(GL_TEXTURE_2D, 0x2802, 10497.0f);  /* GL_TEXTURE_WRAP_S, GL_REPEAT */
    qglTexParameterf(GL_TEXTURE_2D, 0x2803, 10497.0f);  /* GL_TEXTURE_WRAP_T, GL_REPEAT */
    qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, 7681.0f);   /* GL_REPLACE */
    GL_Config();
}

/* 056A70: GL_SetMode (eax = mainwindow, ebx = pmaindc, edi = pbaseRC, esi = pszDriver, stack = pszCmdLine): the Xbox
 * always takes the Direct3D path (mainwindow != 0): D3D_InitDevice, then the GL layer's context */
int GL_SetMode(int mainwindow, int *pmaindc, int *pbaseRC, const char *pszDriver, const char *pszCmdLine)
{
    gfMiniDriver = 0;
    if (mainwindow) {
        g_bVideoMode = 1;
        vid_d3d_value = 1.0f;
    }
    *pmaindc = 0;
    *pbaseRC = 0;
    if (mainwindow) {
        D3D_InitDevice();
    } else {
        if (pszDriver)
            gfMiniDriver = strstr(pszDriver, "opengl32") == 0;
        if (!QGL_Init(pszDriver, pszCmdLine)) {
            if (!pszDriver)
                Sys_Error("Error initializing gl driver, check that the GL driver file opengl32.dll exists");
            else
                Sys_Error("Error initializing gl driver, check that the file '%s' exists", pszDriver);
            return 0;
        }
    }
    *pbaseRC = XGL_CreateContext(*pmaindc);
    if (!*pbaseRC) {
        qwglMakeCurrent(0, 0);
        if (*pbaseRC)
            qwglDeleteContext(*pbaseRC);
        return 0;
    }
    return 1;
}

/* 056B30: VID_WriteBuffer (edx = filename): the frame buffer as a 24-bit .bmp (glReadPixels, RGB -> BGR) */
void VID_WriteBuffer(const char *filename)
{
#pragma pack(push, 1)
    struct { unsigned short bfType; unsigned bfSize; unsigned short bfReserved1, bfReserved2; unsigned bfOffBits; } fh;
    struct { unsigned biSize; int biWidth, biHeight; unsigned short biPlanes, biBitCount;
             unsigned biCompression, biSizeImage; int biXPelsPerMeter, biYPelsPerMeter; unsigned biClrUsed, biClrImportant; } bi;
#pragma pack(pop)
    int size = vid_height * vid_width, n, i;
    void *f;
    byte *buf, *p, t;

    f = W39_FS->vtbl->Open(W39_FS, filename, "wb", 0);
    if (!f)
        Sys_Error("Couldn't create file for snapshot.\n");
    fh.bfType = 0x4D42;                     /* "BM" */
    fh.bfSize = size * 3 + 0x36;
    fh.bfReserved1 = 0;
    fh.bfReserved2 = 0;
    fh.bfOffBits = 0x36;
    if (W39_FS->vtbl->Write(W39_FS, &fh, 14, f) != 14)
        Sys_Error("Couldn't write file header to snapshot.\n");
    bi.biSize = 0x28;
    bi.biWidth = vid_width;
    bi.biHeight = vid_height;
    bi.biPlanes = 1;
    bi.biBitCount = 24;
    bi.biCompression = 0;
    bi.biSizeImage = 0;
    bi.biXPelsPerMeter = 0;
    bi.biYPelsPerMeter = 0;
    bi.biClrUsed = 0;
    bi.biClrImportant = 0;
    if (W39_FS->vtbl->Write(W39_FS, &bi, 0x28, f) != 0x28)
        Sys_Error("Couldn't write bitmap header to snapshot.\n");
    buf = malloc(vid_height * vid_width * 3);
    if (!buf)
        Sys_Error("Couldn't allocate bitmap header to snapshot.\n");
    qglReadPixels(0, 0, vid_width, vid_height, 0x1907, 0x1401, buf);     /* GL_RGB, GL_UNSIGNED_BYTE */
    n = vid_height * vid_width;
    for (i = n, p = buf; i > 0; i--, p += 3) {
        t = p[0];
        p[0] = p[2];
        p[2] = t;
    }
    if (W39_FS->vtbl->Write(W39_FS, buf, n * 3, f) != n * 3)
        Sys_Error("Couldn't write bitmap data snapshot.\n");
    free(buf);
    W39_FS->vtbl->Close(W39_FS, f);
}
