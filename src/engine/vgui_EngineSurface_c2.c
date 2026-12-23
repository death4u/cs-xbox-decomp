/* vgui_EngineSurface_c2.c - class EngineSurface: the 2D drawing of VGUI in OpenGL (GoldSrc vgui_EngineSurface.cpp).  In the Xbox build the
 * tables of textures and vertices have one element left; nothing of the game draws through it any more. */
#include "vgui_surface_c2.h"
#include "d3d8_xbox_c2.h"
#define MAX_SURFACE_TEXTURES 1
#define MAX_TEXT_VERTICES 1
#define TGA_BUFFER_SIZE (256 * 256 * 4)
GLOBAL(void *, EngineSurface_vtbl[]);                        /* 33A368 */
GLOBAL(void *, vtbl_IBaseInterface[]);                      /* 339828 */
GLOBAL(EngineSurface *, staticEngineSurface);                /* 55200C */
GLOBAL(int, staticTextVertexCount);                          /* 552010 */
GLOBAL(int, staticTextureCount);                             /* 552014 */
GLOBAL(SurfaceTexture *, staticTextureCurrent);              /* 552018 */
GLOBAL(byte, g_bScissor);                                    /* 55201C */
GLOBAL(int, staticNextTextureID);                            /* 37A104 */
GLOBAL(SurfaceVertex, staticTextVertices[4]);                /* 4E50F0 (sic: the original reserved room for one, the others lie on the texture) */
GLOBAL(SurfaceTexture, staticTexture[MAX_SURFACE_TEXTURES]); /* 4E5100 */
GLOBAL(SurfaceRect, g_ScissorRect);                          /* 4E511C */
GLOBAL(float, staticProjectionMatrix[16]);                   /* 4E5130 */
GLOBAL(int, currenttexture);                                 /* 372A24 */
/* the common interface of file systems (IFileSystem) */
#define FS_CALL(slot, ret, ...) ((ret (THISCALL *)(void *, ##__VA_ARGS__))(*(void ***)g_pFullFileSystem)[slot])
GLOBAL(void *, g_pFullFileSystem);                           /* 438C28 */
int IntersectRect_xb(SurfaceRect *dest, const SurfaceRect *a, const SurfaceRect *b);
int LoadTGA(const char *filename, byte *buffer, int bufferSize, int *width, int *height);

/* 0B3540: EngineSurface_Destruct */
void EngineSurface_Destruct(EngineSurface *self)
{
    self->m_x4 = 0;
    staticNextTextureID = 2700;
    staticEngineSurface = NULL;
    self->vtbl = vtbl_IBaseInterface;
}

/* 0B3560: EngineSurface_DeletingDestruct */
EngineSurface *EngineSurface_DeletingDestruct(EngineSurface *self, int flags)
{
    EngineSurface_Destruct(self);
    if ((flags & 1) && self) free(self);
    return self;
}

/* 0B4740: EngineSurface_Construct */
EngineSurface *EngineSurface_Construct(EngineSurface *self)
{
    self->vtbl = EngineSurface_vtbl;
    self->m_x4 = 0;
    return self;
}

/* 0B3590: EngineSurface_drawSetColor - a: 0 opaque, 255 invisible */
void EngineSurface_drawSetColor(EngineSurface *self, int r, int g, int b, int a)
{
    self->_drawColor[0] = r;
    self->_drawColor[1] = g;
    self->_drawColor[2] = b;
    self->_drawColor[3] = a;
}

/* 0B35B0: EngineSurface_drawSetTextColor */
void EngineSurface_drawSetTextColor(EngineSurface *self, int r, int g, int b, int a)
{
    V_EngineSurface_drawFlushText(self);
    self->_drawTextColor[0] = r;
    self->_drawTextColor[1] = g;
    self->_drawTextColor[2] = b;
    self->_drawTextColor[3] = a;
}

/* 0B35E0: EngineSurface_drawSetTextPos */
void EngineSurface_drawSetTextPos(EngineSurface *self, int x, int y)
{
    self->_drawTextPos[0] = x;
    self->_drawTextPos[1] = y;
}

/* 0B3600: EngineSurface_drawGetTextPos */
void EngineSurface_drawGetTextPos(EngineSurface *self, int *x, int *y)
{
    *x = self->_drawTextPos[0];
    *y = self->_drawTextPos[1];
}

/* 0B3620: EngineSurface_createNewTextureID */
int EngineSurface_createNewTextureID(EngineSurface *self) { return staticNextTextureID++; }

/* 0B3630: staticGetTextureById */
SurfaceTexture *staticGetTextureById(int id)
{
    for (int i = 0; i < staticTextureCount; i++)
        if (staticTexture[i]._id == id) return &staticTexture[i];
    return NULL;
}

/* 0B3660: ScissorRect_TexturedRect - the visible part of a rectangle and of its texture; false if nothing is visible */
byte ScissorRect_TexturedRect(int x0, int y0, int x1, int y1, float s0, float t0, float s1, float t1, SurfaceRect *outRect, TexCoords *outTexCoords)
{
    SurfaceRect rect = { x0, y0, x1, y1 };
    if (g_bScissor) {
        if (!IntersectRect_xb(outRect, &g_ScissorRect, &rect)) return FALSE;
        if (outTexCoords) {
            xreal range = (xreal)s1 - s0, size = rect.right - rect.left;
            outTexCoords->s0 = (outRect->left - rect.left) / size * range + s0;
            outTexCoords->s1 = (outRect->right - rect.left) / size * range + s0;
            range = (xreal)t1 - t0, size = rect.bottom - rect.top;
            outTexCoords->t0 = (outRect->top - rect.top) / size * range + t0;
            outTexCoords->t1 = (outRect->bottom - rect.top) / size * range + t0;
        }
        return TRUE;
    }
    *outRect = rect;
    if (outTexCoords) *outTexCoords = (TexCoords){ s0, t0, s1, t1 };
    return TRUE;
}

/* 0B3780: ScissorRect */
byte ScissorRect(int x0, int y0, int x1, int y1, SurfaceRect *outRect)
{
    SurfaceRect rect = { x0, y0, x1, y1 };
    if (g_bScissor) return IntersectRect_xb(outRect, &g_ScissorRect, &rect) != 0;
    *outRect = rect;
    return TRUE;
}

static inline void setColor(const int *color) { qglColor4ub((byte)color[0], (byte)color[1], (byte)color[2], (byte)(255 - color[3])); }

/* 0B37E0: EngineSurface_drawFilledRect */
void EngineSurface_drawFilledRect(EngineSurface *self, int x0, int y0, int x1, int y1)
{
    SurfaceRect rect;
    if (self->_drawColor[3] == 255) return;
    if (!ScissorRect(x0, y0, x1, y1, &rect)) return;
    qglDisable(GL_TEXTURE_2D);
    setColor(self->_drawColor);
    qglBegin(GL_QUADS);
    qglVertex2f(rect.left, rect.top);
    qglVertex2f(rect.right, rect.top);
    qglVertex2f(rect.right, rect.bottom);
    qglVertex2f(rect.left, rect.bottom);
    qglEnd();
}

static inline void beginLines(EngineSurface *self)
{
    qglDisable(GL_TEXTURE_2D);
    qglEnable(GL_BLEND);
    qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    qglBlendFunc(GL_SRC_ALPHA, GL_ONE);
    setColor(self->_drawTextColor);
    qglBegin(GL_LINES);
}

static inline void endLines(void)
{
    qglEnd();
    qglColor3f(1, 1, 1);
    qglEnable(GL_TEXTURE_2D);
    qglDisable(GL_BLEND);
}

/* 0B38C0: EngineSurface_drawPolyLine - points: x, y of each */
void EngineSurface_drawPolyLine(EngineSurface *self, const int (*points)[2], int count)
{
    beginLines(self);
    for (int n = count - 1; n != 0; n--, points++) {
        qglVertex2f(points[0][0], points[0][1]);
        qglVertex2f(points[1][0], points[1][1]);
    }
    endLines();
}

/* 0B39B0: EngineSurface_drawLine */
void EngineSurface_drawLine(EngineSurface *self, int x0, int y0, int x1, int y1)
{
    beginLines(self);
    qglVertex2f(x0, y0);
    qglVertex2f(x1, y1);
    endLines();
}

/* 0B3A80: EngineSurface_drawOutlinedRect */
void EngineSurface_drawOutlinedRect(EngineSurface *self, int x0, int y0, int x1, int y1)
{
    if (self->_drawColor[3] == 255) return;
    qglDisable(GL_TEXTURE_2D);
    setColor(self->_drawColor);
    V_EngineSurface_drawFilledRect(self, x0, y0, x1, y0 + 1);
    V_EngineSurface_drawFilledRect(self, x0, y1 - 1, x1, y1);
    V_EngineSurface_drawFilledRect(self, x0, y0 + 1, x0 + 1, y1 - 1);
    V_EngineSurface_drawFilledRect(self, x1 - 1, y0 + 1, x1, y1 - 1);
}

static inline void addTextVertex(float s, float t, int x, int y) { staticTextVertices[staticTextVertexCount++] = (SurfaceVertex){ { s, t }, { x, y } }; }

/* 0B3B20: EngineSurface_drawPrintChar */
void EngineSurface_drawPrintChar(EngineSurface *self, int x, int y, int wide, int tall, float s0, float t0, float s1, float t1)
{
    SurfaceRect rect;
    TexCoords tex;
    if (self->_drawTextColor[3] == 255) return;
    if (!ScissorRect_TexturedRect(x, y, x + wide, y + tall, s0, t0, s1, t1, &rect, &tex)) return;
    if (staticTextVertexCount >= MAX_TEXT_VERTICES) V_EngineSurface_drawFlushText(self);
    addTextVertex(tex.s0, tex.t0, rect.left, rect.top);
    addTextVertex(tex.s1, tex.t0, rect.right, rect.top);
    addTextVertex(tex.s1, tex.t1, rect.right, rect.bottom);
    addTextVertex(tex.s0, tex.t1, rect.left, rect.bottom);
}

static inline int powerOfTwo(int size)
{
    int i, power = 1;
    for (i = 0; i < 32; i++) {
        power = 1 << i;
        if (power >= size) break;
    }
    return power;
}

/* 0B3C50: EngineSurface_drawSetTextureRGBA - the picture in the upper left corner of a texture of 2^n x 2^m pixels */
void EngineSurface_drawSetTextureRGBA(EngineSurface *self, int id, const int *rgba, int wide, int tall, int hardwareFilter)
{
    SurfaceTexture *texture = staticGetTextureById(id);
    const int *source;
    int *copy = NULL;
    int texWide, texTall;
    float filter;
    if (!texture && staticTextureCount < MAX_SURFACE_TEXTURES) texture = &staticTexture[staticTextureCount++];
    if (!texture) return;
    texture->_id = id;
    texture->_wide = wide;
    texture->_tall = tall;
    texWide = powerOfTwo(wide);
    texTall = powerOfTwo(tall);
    if (texWide != wide || texTall != tall) {
        copy = malloc(texWide * texTall * 4);
        if (!copy) return;
        memset(copy, 0, texWide * texTall * 4);
        source = rgba;
        for (int y = 0; y < tall; y++, source += wide)
            for (int x = 0; x < wide; x++) copy[y * texWide + x] = source[x];
        rgba = copy;
    }
    texture->_texCoords.s0 = 0;
    texture->_texCoords.t0 = 0;
    texture->_texCoords.s1 = (xreal)wide / texWide;
    texture->_texCoords.t1 = (xreal)tall / texTall;
    currenttexture = id;
    qglBindTexture(GL_TEXTURE_2D, id);
    filter = hardwareFilter ? GL_LINEAR : GL_NEAREST;
    qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    qglTexImage2D(GL_TEXTURE_2D, 0, 4, texWide, texTall, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    if (copy) free(copy);
}

/* 0B3EA0: EngineSurface_drawSetTexture */
void EngineSurface_drawSetTexture(EngineSurface *self, int id)
{
    if (id != currenttexture) {
        V_EngineSurface_drawFlushText(self);
        currenttexture = id;
    }
    staticTextureCurrent = staticGetTextureById(id);
    qglBindTexture(GL_TEXTURE_2D, id);
}

/* 0B3F00: EngineSurface_drawFlushText - draws the characters collected so far */
void EngineSurface_drawFlushText(EngineSurface *self)
{
    if (staticTextVertexCount < 1) return;
    qglEnableClientState(GL_VERTEX_ARRAY);
    qglEnableClientState(GL_TEXTURE_COORD_ARRAY);
    qglEnable(GL_TEXTURE_2D);
    setColor(self->_drawTextColor);
    qglTexCoordPointer(2, GL_FLOAT, sizeof(SurfaceVertex), staticTextVertices[0].texCoord);
    qglVertexPointer(2, GL_FLOAT, sizeof(SurfaceVertex), staticTextVertices[0].position);
    qglDrawArrays(GL_QUADS, 0, staticTextVertexCount);
    staticTextVertexCount = 0;
}

/* 0B3FA0: EngineSurface_drawTexturedRect */
void EngineSurface_drawTexturedRect(EngineSurface *self, int x0, int y0, int x1, int y1)
{
    SurfaceTexture *texture = staticTextureCurrent;
    SurfaceRect rect;
    TexCoords tex;
    if (!texture || self->_drawColor[3] == 255) return;
    if (!ScissorRect_TexturedRect(x0, y0, x1, y1, texture->_texCoords.s0, texture->_texCoords.t0, texture->_texCoords.s1, texture->_texCoords.t1, &rect, &tex)) return;
    qglEnable(GL_TEXTURE_2D);
    qglBindTexture(GL_TEXTURE_2D, texture->_id);
    currenttexture = texture->_id;
    setColor(self->_drawColor);
    qglBegin(GL_QUADS);
    qglTexCoord2f(tex.s0, tex.t0);
    qglVertex2f(rect.left, rect.top);
    qglTexCoord2f(tex.s1, tex.t0);
    qglVertex2f(rect.right, rect.top);
    qglTexCoord2f(tex.s1, tex.t1);
    qglVertex2f(rect.right, rect.bottom);
    qglTexCoord2f(tex.s0, tex.t1);
    qglVertex2f(rect.left, rect.bottom);
    qglEnd();
}

/* 0B40F0: EngineSurface_pushMakeCurrent - draw relative to a panel and only inside its clip rectangle */
void EngineSurface_pushMakeCurrent(EngineSurface *self, const int *insets, const int *absExtents, const int *clipRect, int translateToScreenSpace)
{
    int x, y;
    qglMatrixMode(GL_PROJECTION);
    qglGetFloatv(GL_PROJECTION_MATRIX, staticProjectionMatrix);
    qglLoadIdentity();
    qglOrtho(0, 640, 480, 0, -1, 1);
    qglMatrixMode(GL_MODELVIEW);
    qglPushMatrix();
    qglLoadIdentity();
    qglTranslatef(insets[0], insets[1], 0);
    qglTranslatef(absExtents[0], absExtents[1], 0);
    x = insets[0] + absExtents[0];
    y = insets[1] + absExtents[1];
    g_bScissor = TRUE;
    g_ScissorRect.left = clipRect[0] - x;
    g_ScissorRect.top = clipRect[1] - y;
    g_ScissorRect.right = clipRect[2] - x;
    g_ScissorRect.bottom = clipRect[3] - y;
    qglEnable(GL_BLEND);
    qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

/* 0B4220: EngineSurface_popMakeCurrent */
void EngineSurface_popMakeCurrent(EngineSurface *self)
{
    V_EngineSurface_drawFlushText(self);
    qglMatrixMode(GL_PROJECTION);
    qglLoadMatrixf(staticProjectionMatrix);
    qglMatrixMode(GL_MODELVIEW);
    qglPopMatrix();
    g_bScissor = FALSE;
    qglEnable(GL_TEXTURE_2D);
}

/* 0B4260: EngineSurface_drawSetTextureFile - filename.tga or filename.bmp */
void EngineSurface_drawSetTextureFile(EngineSurface *self, int id, const char *filename, int hardwareFilter, int forceReload)
{
    SurfaceTexture *texture = staticGetTextureById(id);
    if (!texture || (byte)forceReload) {
        byte buffer[TGA_BUFFER_SIZE];
        char name[512];
        int wide, tall;
        _snprintf(name, sizeof(name), "%s.tga", filename);
        if (LoadTGA(name, buffer, sizeof(buffer), &wide, &tall)) {
            V_EngineSurface_drawSetTextureRGBA(self, id, buffer, wide, tall, hardwareFilter);
            texture = staticGetTextureById(id);
        } else {
            void *file;
            _snprintf(name, sizeof(name), "%s.bmp", filename);
            file = FS_CALL(11, void *, const char *, const char *, const char *)(g_pFullFileSystem, name, "rb", NULL);
            if (file) {
                VGui_LoadBMP(file, buffer, &wide, &tall);
                V_EngineSurface_drawSetTextureRGBA(self, id, buffer, wide, tall, hardwareFilter);
                texture = staticGetTextureById(id);
            }
        }
        /* here fs_perf_warnings looks for sizes that are no powers of two; the message itself is not in the release build */
    }
    if (texture) {
        staticTextureCurrent = texture;
        currenttexture = id;
        qglBindTexture(GL_TEXTURE_2D, id);
    }
}

/* 0B4470: EngineSurface_drawUpdateRegionTextureRGBA */
void EngineSurface_drawUpdateRegionTextureRGBA(EngineSurface *self, int id, int x, int y, const byte *rgba, int wide, int tall)
{
    qglTexSubImage2D(GL_TEXTURE_2D, 0, x, y, wide, tall, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
}

/* 0B44B0: EngineSurface_drawGetTextureSize */
void EngineSurface_drawGetTextureSize(EngineSurface *self, int id, int *wide, int *tall)
{
    SurfaceTexture *texture = staticGetTextureById(id);
    *wide = texture ? texture->_wide : 0;
    *tall = texture ? texture->_tall : 0;
}

/* 0B4510: EngineSurface_isTextureIDValid */
int EngineSurface_isTextureIDValid(EngineSurface *self, int id) { return staticGetTextureById(id) != NULL; }
