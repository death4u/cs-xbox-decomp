/* vgui_EngineSurfaceWrap_c2.c - class EngineSurfaceWrap: vgui::SurfaceBase on top of the EngineSurface (GoldSrc vgui_EngineSurfaceWrap.cpp) */
#include "vgui_surface_c2.h"
GLOBAL(void *, EngineSurfaceWrap_vtbl[]);            /* 33A3E0 */
GLOBAL(void *, FileInputStream_vtbl[]);              /* 343BAC */
GLOBAL(int, staticContextCount);                     /* 552024: surfaces made so far; fonts of an older one are uploaded again */
GLOBAL(Dar, staticFontInfoDar);                      /* 553844: FontInfo */
GLOBAL(FontInfo *, staticFontInfo);                  /* 5255C0: of staticFont */
GLOBAL(Font *, staticFont);                          /* 5255C4 */
GLOBAL(byte, staticRGBA[FONT_PAGE_SIZE * FONT_PAGE_SIZE * 4]);     /* 4E5170 */
GLOBAL(int, staticCurrentCursor);                    /* 552020 */
GLOBAL(int, staticDefaultCursor[20]);                /* 525170: the system's cursors, by vgui cursor (none on the Xbox) */
GLOBAL(int, staticKeyCodeTable[256]);                /* 5251C0: vgui key codes by character */
GLOBAL(void *, SurfaceBase_vtbl[]);                  /* 343B14 */
void *fopen(const char *name, const char *mode);

/* 0B4750: EngineSurfaceWrap_Construct */
EngineSurfaceWrap *EngineSurfaceWrap_Construct(EngineSurfaceWrap *self, Panel *embeddedPanel, EngineSurface *engineSurface)
{
    FileInputStream *stream;
    BitmapTGA *image;
    SurfaceBase_Construct((SurfaceBase *)self, embeddedPanel);
    self->vtbl = EngineSurfaceWrap_vtbl;
    self->_engineSurface = engineSurface;
    staticFont = NULL;
    staticFontInfo = NULL;
    if (staticFontInfoDar._capacity >= 0) staticFontInfoDar._count = 0;
    self->_cursorLocked = FALSE;
    staticContextCount++;
    stream = malloc(sizeof(FileInputStream));
    if (stream) {
        stream->vtbl = FileInputStream_vtbl;
        stream->_fp = fopen("valve/gfx/vgui/mouse.tga", "rb");
    }
    image = malloc(sizeof(BitmapTGA));
    if (image) {                               /* it stays empty: the picture is not read (sic) */
        image->vtbl = Image_vtbl;
        Image_ConstructBase((Image *)image);
        image->_rgba = NULL;
        image->_id = 0;
        image->_uploaded = FALSE;
        image->vtbl = BitmapTGA_vtbl;
    }
    self->_emulatedMouse = image;
    V_FileInputStream_closeQuietly(stream);
    free(stream);
    staticCurrentCursor = staticDefaultCursor[dc_arrow];
    staticDefaultCursor[dc_none] = 0;
    for (int i = 0; i < 10; i++) staticKeyCodeTable['0' + i] = KEY_0 + i;
    for (int i = 0; i < 26; i++) staticKeyCodeTable['A' + i] = KEY_A + i;
    return self;
}

/* 0B4A10: EngineSurfaceWrap_Destruct */
void EngineSurfaceWrap_Destruct(EngineSurfaceWrap *self)
{
    self->vtbl = EngineSurfaceWrap_vtbl;
    if (self->_emulatedMouse) free(self->_emulatedMouse);
    self->vtbl = SurfaceBase_vtbl;                          /* SurfaceBase_Destruct */
    V_App_surfaceBaseDeleted(App_instance, self);
}

/* 0B4A40: EngineSurfaceWrap_setCursor */
void EngineSurfaceWrap_setCursor(EngineSurfaceWrap *self, Cursor *cursor)
{
    int dc;
    self->_currentCursor = cursor;
    if (!cursor) {
        staticCurrentCursor = 0;
        V_ImagePanel_setImage(self->_emulatedCursor, NULL);
        return;
    }
    V_ImagePanel_setImage(self->_emulatedCursor, self->_emulatedMouse);
    dc = V_Cursor_getDefaultCursor(cursor);
    if (dc < dc_none || dc >= dc_last) return;
    if (dc == dc_none) V_ImagePanel_setImage(self->_emulatedCursor, NULL);
    staticCurrentCursor = staticDefaultCursor[V_Cursor_getDefaultCursor(cursor)];
}

static inline void uploadFontPage(EngineSurfaceWrap *self, int page)
{
    if (!staticFontInfo->bindIndex[page]) staticFontInfo->bindIndex[page] = V_SurfaceBase_createNewTextureID(self);
    V_SurfaceBase_drawSetTextureRGBA(self, staticFontInfo->bindIndex[page], (const char *)staticRGBA, FONT_PAGE_SIZE, FONT_PAGE_SIZE);
}

/* 0B4AC0: EngineSurfaceWrap_drawSetTextFont - the first use of a font puts all its characters on textures */
void EngineSurfaceWrap_drawSetTextFont(EngineSurfaceWrap *self, Font *font)
{
    byte upload = FALSE;
    int page = 0, x = 0, y = 0;
    staticFont = font;
    if (!font) return;
    staticFontInfo = NULL;
    for (int i = 0; i < staticFontInfoDar._count; i++) {
        FontInfo *info = Dar_get(&staticFontInfoDar, i);
        if (info->id != V_Font_getId(staticFont)) continue;
        staticFontInfo = Dar_get(&staticFontInfoDar, i);
        if (staticFontInfo->contextCount != staticContextCount) {
            upload = TRUE;
            break;
        }
    }
    if (!staticFontInfo) {
        FontInfo *info = malloc(sizeof(FontInfo));
        if (info) {
            info->id = 0;
            info->pageCount = 0;
            memset(info->bindIndex, 0, sizeof(info->bindIndex));
            memset(info->pageForChar, 0, sizeof(info->pageForChar));
            info->contextCount = -1;
        }
        staticFontInfo = info;
        staticFontInfo->id = V_Font_getId(staticFont);
        Dar_addElement(&staticFontInfoDar, staticFontInfo);
        upload = TRUE;
    }
    if (!upload) return;
    staticFontInfo->contextCount = staticContextCount;
    memset(staticRGBA, 0, sizeof(staticRGBA));
    for (int ch = 0; ch < 256; ch++) {
        int a, wide, c, tall;
        TexCoords *tex;
        V_Font_getCharABCwide(staticFont, ch, &a, &wide, &c);
        tall = V_Font_getTall(staticFont);
        if (x + wide + 1 > FONT_PAGE_SIZE) {
            x = 0;
            y += tall + 1;
        }
        if (y + tall + 1 > FONT_PAGE_SIZE) {
            uploadFontPage(self, page);
            if (page >= FONT_PAGES - 1) break;
            page++;
            memset(staticRGBA, 0, sizeof(staticRGBA));
            x = 0;
            y = 0;
        }
        V_Font_getCharRGBA(staticFont, ch, x, y, FONT_PAGE_SIZE, FONT_PAGE_SIZE, staticRGBA);
        tex = &staticFontInfo->texCoord[ch];
        tex->s0 = x * (1.0f / FONT_PAGE_SIZE);
        staticFontInfo->pageForChar[ch] = page;
        tex->t0 = y * (1.0f / FONT_PAGE_SIZE);
        tex->s1 = (x + wide) * (1.0f / FONT_PAGE_SIZE);
        tex->t1 = (y + tall) * (1.0f / FONT_PAGE_SIZE);
        x += wide + 1;
    }
    uploadFontPage(self, page);
    staticFontInfo->pageCount = page + 1;
}

/* 0B4E20: EngineSurfaceWrap_drawPrintText */
void EngineSurfaceWrap_drawPrintText(EngineSurfaceWrap *self, const char *text, int textLen)
{
    int x, y, tall;
    if (!text || !staticFont || !staticFontInfo) return;
    V_EngineSurfaceWrap_drawGetTextPos(self, &x, &y);
    tall = V_Font_getTall(staticFont);
    for (int i = 0; i < textLen; i++) {
        int ch = (byte)text[i], a, wide, c;
        const TexCoords *tex;
        V_Font_getCharABCwide(staticFont, ch, &a, &wide, &c);
        x += a;
        V_SurfaceBase_drawSetTexture(self, staticFontInfo->bindIndex[staticFontInfo->pageForChar[ch]]);
        tex = &staticFontInfo->texCoord[ch];
        V_EngineSurfaceWrap_drawPrintChar(self, x, y, wide, tall, tex->s0, tex->t0, tex->s1, tex->t1);
        x += wide + c;
    }
    V_SurfaceBase_drawSetTextPos(self, x, y);
}

/* 0B4F60: EngineSurfaceWrap_lockCursor */
void EngineSurfaceWrap_lockCursor(EngineSurfaceWrap *self) { self->_cursorLocked = TRUE; }

/* 0B4F70: EngineSurfaceWrap_unlockCursor */
void EngineSurfaceWrap_unlockCursor(EngineSurfaceWrap *self)
{
    self->_cursorLocked = FALSE;
    V_SurfaceBase_setCursor(self, self->_currentCursor);
}

/* 0B4F80: EngineSurfaceWrap_isWithin */
byte EngineSurfaceWrap_isWithin(EngineSurfaceWrap *self, int x, int y) { return TRUE; }

/* 0B4F90: EngineSurfaceWrap_pushMakeCurrent */
void EngineSurfaceWrap_pushMakeCurrent(EngineSurfaceWrap *self, Panel *panel, int useInsets)
{
    int insets[4] = { 0 }, absExtents[4], clipRect[4];
    if ((byte)useInsets) V_Panel_getInset(panel, &insets[0], &insets[1], &insets[2], &insets[3]);
    V_Panel_getAbsExtents(panel, &absExtents[0], &absExtents[1], &absExtents[2], &absExtents[3]);
    V_Panel_getClipRect(panel, &clipRect[0], &clipRect[1], &clipRect[2], &clipRect[3]);
    V_EngineSurface_pushMakeCurrent(self->_engineSurface, insets, absExtents, clipRect, TRUE);
}

/* 0B5030: EngineSurfaceWrap_popMakeCurrent */
void EngineSurfaceWrap_popMakeCurrent(EngineSurfaceWrap *self, Panel *panel) { V_EngineSurface_popMakeCurrent(self->_engineSurface); }

/* 0B5040: EngineSurfaceWrap_drawFilledRect */
void EngineSurfaceWrap_drawFilledRect(EngineSurfaceWrap *self, int x0, int y0, int x1, int y1) { V_EngineSurface_drawFilledRect(self->_engineSurface, x0, y0, x1, y1); }
/* 0B5050: EngineSurfaceWrap_drawOutlinedRect */
void EngineSurfaceWrap_drawOutlinedRect(EngineSurfaceWrap *self, int x0, int y0, int x1, int y1) { V_EngineSurface_drawOutlinedRect(self->_engineSurface, x0, y0, x1, y1); }
/* 0B5060: EngineSurfaceWrap_drawPolyLine */
void EngineSurfaceWrap_drawPolyLine(EngineSurfaceWrap *self, const int (*points)[2], int count) { V_EngineSurface_drawPolyLine(self->_engineSurface, (void *)points, count); }
/* 0B5070: EngineSurfaceWrap_drawLine */
void EngineSurfaceWrap_drawLine(EngineSurfaceWrap *self, int x0, int y0, int x1, int y1) { V_EngineSurface_drawLine(self->_engineSurface, x0, y0, x1, y1); }
/* 0B5080: EngineSurfaceWrap_drawSetTextureRGBA */
void EngineSurfaceWrap_drawSetTextureRGBA(EngineSurfaceWrap *self, int id, const char *rgba, int wide, int tall) { V_EngineSurface_drawSetTextureRGBA(self->_engineSurface, id, (void *)rgba, wide, tall, FALSE); }
/* 0B50B0: EngineSurfaceWrap_drawSetTexture */
void EngineSurfaceWrap_drawSetTexture(EngineSurfaceWrap *self, int id) { V_EngineSurface_drawSetTexture(self->_engineSurface, id); }
/* 0B50C0: EngineSurfaceWrap_drawTexturedRect */
void EngineSurfaceWrap_drawTexturedRect(EngineSurfaceWrap *self, int x0, int y0, int x1, int y1) { V_EngineSurface_drawTexturedRect(self->_engineSurface, x0, y0, x1, y1); }
/* 0B50D0: EngineSurfaceWrap_createNewTextureID */
int EngineSurfaceWrap_createNewTextureID(EngineSurfaceWrap *self) { return V_EngineSurface_createNewTextureID(self->_engineSurface); }
/* 0B50E0: EngineSurfaceWrap_drawSetColor */
void EngineSurfaceWrap_drawSetColor(EngineSurfaceWrap *self, int r, int g, int b, int a) { V_EngineSurface_drawSetColor(self->_engineSurface, r, g, b, a); }
/* 0B50F0: EngineSurfaceWrap_drawSetTextColor */
void EngineSurfaceWrap_drawSetTextColor(EngineSurfaceWrap *self, int r, int g, int b, int a) { V_EngineSurface_drawSetTextColor(self->_engineSurface, r, g, b, a); }
/* 0B5100: EngineSurfaceWrap_drawSetTextPos */
void EngineSurfaceWrap_drawSetTextPos(EngineSurfaceWrap *self, int x, int y) { V_EngineSurface_drawSetTextPos(self->_engineSurface, x, y); }
/* 0B5110: EngineSurfaceWrap_drawGetTextPos */
void EngineSurfaceWrap_drawGetTextPos(EngineSurfaceWrap *self, int *x, int *y) { V_EngineSurface_drawGetTextPos(self->_engineSurface, x, y); }
/* 0B5120: EngineSurfaceWrap_drawPrintChar */
void EngineSurfaceWrap_drawPrintChar(EngineSurfaceWrap *self, int x, int y, int wide, int tall, float s0, float t0, float s1, float t1)
{
    V_EngineSurface_drawPrintChar(self->_engineSurface, x, y, wide, tall, s0, t0, s1, t1);
}
