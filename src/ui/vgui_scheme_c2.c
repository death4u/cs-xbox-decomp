/* vgui_scheme_c2.c - vgui::Font, Cursor, Scheme and the fonts behind them (decompiled from default.xbe) */
#include "vgui_c2.h"
GLOBAL(void *, BaseFontPlat_vtbl[]);         /* 34473C */
GLOBAL(void *, FontPlat_vtbl[]);             /* 344704 */
GLOBAL(void *, FontPlat_Bitmap_vtbl[]);      /* 344758 */
GLOBAL(void *, Scheme_vtbl[]);               /* 344774 */
GLOBAL(void *, Cursor_vtbl[]);               /* 344F20 */
GLOBAL(void *, DefaultCursorBitmap_vtbl[]);  /* 344EB4 */
GLOBAL(void *, FileImageStream_Memory_vtbl[]);   /* 344EA8 */
GLOBAL(int, g_nextFontId);                   /* 37BAC0 */
int LoadVFontDataFrom32BitTGA(FileImageStream *fp, VFontData *pData);
FontPlat_Bitmap *FontPlat_Bitmap_Create(const char *name, FileImageStream *pStream);
FontPlat *FontPlat_Construct(FontPlat *self, const char *name, int tall, int wide, float rotation, int weight, int italic, int underline, int strikeout, int symbol);

/* 10C720: BaseFontPlat_DeletingDestructor */
BaseFontPlat *BaseFontPlat_DeletingDestructor(BaseFontPlat *self, int flags)
{
    self->vtbl = BaseFontPlat_vtbl;
    if (flags & 1) free(self);
    return self;
}

/* 10C740: FontPlat_Construct - the Windows version asked GDI for the metrics: here they stay as they are in memory */
FontPlat *FontPlat_Construct(FontPlat *self, const char *name, int tall, int wide, float rotation, int weight, int italic, int underline, int strikeout, int symbol)
{
    int i;
    self->vtbl = FontPlat_vtbl;
    self->m_x1058 = 0;
    self->m_x1054 = 0;
    self->_buf = NULL;
    self->_name = vgui_strdup(name);
    self->_tall = tall;
    self->_wide = wide;
    self->_rotation = rotation;
    self->_weight = weight;
    self->_italic = italic;
    self->_underline = underline;
    self->_strikeout = strikeout;
    self->_symbol = symbol;
    self->_bufSize[0] = self->tmMaxCharWidth;
    self->_bufSize[1] = self->tmHeight + self->tmAscent + self->tmDescent;
    for (i = 0; i < 256; i++) self->_charABC[i][0] = self->_charABC[i][1] = self->_charABC[i][2] = 0;
    for (i = 0; i < 256; i++) self->_charABC[i][1] = self->tmAveCharWidth;
    return self;
}

/* 10C880: FontPlat_Destruct */
void FontPlat_Destruct(FontPlat *self)
{
    if (self->_buf) free(self->_buf);
    self->vtbl = BaseFontPlat_vtbl;
}

/* 10C850: FontPlat_DeletingDestructor */
FontPlat *FontPlat_DeletingDestructor(FontPlat *self, int flags)
{
    FontPlat_Destruct(self);
    if ((flags & 1) && self) free(self);
    return self;
}

/* 10C8A0: FontPlat_equals */
byte FontPlat_equals(FontPlat *self, const char *name, int tall, int wide, float rotation, int weight, int italic, int underline, int strikeout, int symbol)
{
    return name && self->_name && stricmp(name, self->_name) == 0 && self->_tall == tall && self->_wide == wide && self->_rotation == rotation
        && self->_weight == weight && self->_italic == (byte)italic && self->_underline == (byte)underline && self->_strikeout == (byte)strikeout && self->_symbol == (byte)symbol;
}

/* 10C940: FontPlat_getCharRGBA (nothing without GDI) */
void FontPlat_getCharRGBA(FontPlat *self, int ch, int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, byte *rgba) { }

/* 10C950: FontPlat_getCharABCwide */
void FontPlat_getCharABCwide(FontPlat *self, int ch, int *a, int *b, int *c)
{
    *a = self->_charABC[ch][0];
    *b = self->_charABC[ch][1];
    *c = self->_charABC[ch][2];
    if (*a < 0) *a = 0;
}

/* 10C9D0: FontPlat_Bitmap_Destruct */
void FontPlat_Bitmap_Destruct(FontPlat_Bitmap *self)
{
    self->vtbl = FontPlat_Bitmap_vtbl;
    if (self->m_pName) free(self->m_pName);
    if (self->m_FontData.m_pBits) free(self->m_FontData.m_pBits);
    self->vtbl = BaseFontPlat_vtbl;
}

/* 10C9A0: FontPlat_Bitmap_DeletingDestructor */
FontPlat_Bitmap *FontPlat_Bitmap_DeletingDestructor(FontPlat_Bitmap *self, int flags)
{
    FontPlat_Bitmap_Destruct(self);
    if ((flags & 1) && self) free(self);
    return self;
}

/* 10CA10: FontPlat_Bitmap_Create - a font from a 32 bit TGA with all 256 characters side by side */
FontPlat_Bitmap *FontPlat_Bitmap_Create(const char *name, FileImageStream *pStream)
{
    FontPlat_Bitmap *font = malloc(sizeof(FontPlat_Bitmap));
    if (!font) return NULL;
    font->vtbl = FontPlat_Bitmap_vtbl;
    font->m_FontData.m_PixelsTall = font->m_FontData.m_PixelsWide = 0;
    font->m_FontData.m_pBits = NULL;
    font->m_pName = NULL;
    if (!(byte)LoadVFontDataFrom32BitTGA(pStream, &font->m_FontData)) {
        V_BaseFontPlat_DeletingDestructor(font, 1);
        return NULL;
    }
    font->m_pName = malloc(strlen_(name) + 1);
    if (!font->m_pName) {
        V_BaseFontPlat_DeletingDestructor(font, 1);
        return NULL;
    }
    strcpy_(font->m_pName, name);
    return font;
}

/* 10CAB0: FontPlat_Bitmap_equals */
byte FontPlat_Bitmap_equals(FontPlat_Bitmap *self, const char *name, int tall, int wide, float rotation, int weight, int italic, int underline, int strikeout, int symbol) { return FALSE; }

/* 10CAC0: FontPlat_Bitmap_getCharRGBA */
void FontPlat_Bitmap_getCharRGBA(FontPlat_Bitmap *self, int ch, int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, byte *rgba)
{
    int x, y, i;
    const byte *bits;
    if (ch >= 256) ch = 256;       /* sic */
    else if (ch < 0) ch = 0;
    for (y = 0; y < self->m_FontData.m_PixelsTall; y++) {
        bits = &self->m_FontData.m_pBits[(y * 256 + ch) * self->m_FontData.m_PixelsWide];
        for (x = 0; x < self->m_FontData.m_PixelsWide; x++) {
            byte *pixel = &rgba[((rgbaY + y) * rgbaWide + rgbaX + x) * 4];
            if (rgbaX + x >= rgbaWide || rgbaY + y >= rgbaTall) continue;
            for (i = 0; i < 4; i++) pixel[i] = bits[x] ? 255 : 0;
        }
    }
}

/* 10CBB0: FontPlat_Bitmap_getCharABCwide */
void FontPlat_Bitmap_getCharABCwide(FontPlat_Bitmap *self, int ch, int *a, int *b, int *c)
{
    if (ch >= 256) ch = 255;
    else if (ch < 0) ch = 0;
    *c = 0;
    *a = 0;
    *b = self->m_FontData.m_CharWidths[ch] + 1;
}

/* 10CBF0: FontPlat_Bitmap_getTall */
int FontPlat_Bitmap_getTall(FontPlat_Bitmap *self) { return self->m_FontData.m_PixelsTall; }

/* 10E4F0: FileImage_Term */
void FileImage_Term(FileImage *self)
{
    if (self->m_pData) free(self->m_pData);
    self->m_Height = 0;
    self->m_Width = 0;
    self->m_pData = NULL;
}

/* 10E6C0: FileImageStream_Memory_Read */
void FileImageStream_Memory_Read(FileImageStream_Memory *self, byte *pData, int len)
{
    int i;
    for (i = 0; i < len; i++) {
        if (self->m_CurPos < self->m_DataLen) pData[i] = self->m_pData[self->m_CurPos++];
        else {
            pData[i] = 0;
            self->m_bError = TRUE;
        }
    }
}

/* 10E700: FileImageStream_Memory_ErrorStatus */
byte FileImageStream_Memory_ErrorStatus(FileImageStream_Memory *self)
{
    byte error = self->m_bError;
    self->m_bError = FALSE;
    return error;
}

#pragma pack(push, 1)
typedef struct { byte idLength, colorMapType, imageType, colorMapSpec[5]; unsigned short xOrigin, yOrigin, width, height; byte bpp, descriptor; } TGAHeader;
#pragma pack(pop)
_Static_assert(sizeof(TGAHeader) == 18, "TGA header");
enum { TGA_TRUECOLOR = 2, TGA_TRUECOLOR_RLE = 10 };

/* 10E710: Load32BitTGA (only run length encoded ones) */
int Load32BitTGA(FileImageStream *fp, FileImage *pImage)
{
    TGAHeader header;
    int i, x, y, count;
    unsigned color, *dest;
    byte dummy, packet;
    FileImage_Term(pImage);
    V_FileImageStream_Read(fp, &header, sizeof(header));
    if (header.bpp != 32 || header.imageType != TGA_TRUECOLOR_RLE) return FALSE;
    for (i = 0; i < header.idLength; i++) V_FileImageStream_Read(fp, &dummy, 1);
    pImage->m_Width = header.width;
    pImage->m_Height = header.height;
    pImage->m_pData = malloc(pImage->m_Width * pImage->m_Height * 4);
    if (!pImage->m_pData) return FALSE;
    for (y = pImage->m_Height - 1; y >= 0; y--) {
        dest = (unsigned *)pImage->m_pData + y * pImage->m_Width;
        for (x = 0; x < pImage->m_Width; ) {
            V_FileImageStream_Read(fp, &packet, 1);
            count = (packet & 0x7F) + 1;
            x += count;
            if (x > pImage->m_Width) return FALSE;
            if (packet & 0x80) {
                V_FileImageStream_Read(fp, &color, 4);
                while (count-- > 0) *dest++ = color;
            } else {
                while (count-- > 0) {
                    V_FileImageStream_Read(fp, &color, 4);
                    *dest++ = color;
                }
            }
        }
    }
    return TRUE;
}

/* 10E520: LoadVFontDataFrom32BitTGA */
int LoadVFontDataFrom32BitTGA(FileImageStream *fp, VFontData *pData)
{
    FileImage image;
    int ch, x, y;
    image.m_Width = image.m_Height = 0;
    image.m_pData = NULL;
    if (!(byte)Load32BitTGA(fp, &image)) {
        if (image.m_pData) free(image.m_pData);
        return FALSE;
    }
    pData->m_pBits = malloc(image.m_Width * image.m_Height);
    if (!pData->m_pBits) {
        if (image.m_pData) free(image.m_pData);
        return FALSE;
    }
    pData->m_PixelsWide = image.m_Width / 256;
    pData->m_PixelsTall = image.m_Height;
    for (ch = 0; ch < 256; ch++) {
        const int *src = (const int *)image.m_pData + ch * pData->m_PixelsWide;
        byte *dest = pData->m_pBits + ch * pData->m_PixelsWide;
        int rightMost = 0;
        for (y = 0; y < pData->m_PixelsTall; y++) {
            for (x = 0; x < pData->m_PixelsWide; x++) {
                dest[x] = src[x] != 0;
                if (src[x] && x > rightMost) rightMost = x;
            }
            src += pData->m_PixelsWide * 256;
            dest += pData->m_PixelsWide * 256;
        }
        pData->m_CharWidths[ch] = ch == ' ' ? pData->m_PixelsWide / 4 : rightMost;
    }
    if (image.m_pData) free(image.m_pData);
    return TRUE;
}

/* 10CC00: Font_init - a new font, or one that was made before */
void Font_init(Font *self, const char *name, void *pFileData, int fileDataLen, int tall, int wide, float rotation, int weight, int italic, int underline, int strikeout, int symbol)
{
    int i;
    self->_name = vgui_strdup(name);
    self->_id = -1;
    if (pFileData) {
        FileImageStream_Memory stream;
        FontPlat_Bitmap *font;
        stream.vtbl = FileImageStream_Memory_vtbl;
        stream.m_pData = pFileData;
        stream.m_DataLen = fileDataLen;
        stream.m_CurPos = 0;
        stream.m_bError = FALSE;
        font = FontPlat_Bitmap_Create(name, (FileImageStream *)&stream);
        if (!font) return;
        self->_plat = (BaseFontPlat *)font;
    } else {
        FontPlat *font;
        self->_plat = NULL;
        for (i = 0; i < g_FontPlatDar._count; i++) {
            if (V_BaseFontPlat_equals(Dar_get(&g_FontPlatDar, i), name, tall, wide, rotation, weight, italic, underline, strikeout, symbol)) {
                self->_plat = Dar_get(&g_FontPlatDar, i);
                break;
            }
        }
        if (self->_plat) return;
        font = malloc(sizeof(FontPlat));
        self->_plat = (BaseFontPlat *)(font ? FontPlat_Construct(font, name, tall, wide, rotation, weight, italic, underline, strikeout, symbol) : NULL);
    }
    Dar_addElement(&g_FontPlatDar, self->_plat);
    self->_id = g_nextFontId++;
}

/* 10CE00: Font_getCharRGBA */
void Font_getCharRGBA(Font *self, int ch, int rgbaX, int rgbaY, int rgbaWide, int rgbaTall, byte *rgba) { V_BaseFontPlat_getCharRGBA(self->_plat, ch, rgbaX, rgbaY, rgbaWide, rgbaTall, rgba); }

/* 10CE10: Font_getCharABCwide */
void Font_getCharABCwide(Font *self, int ch, int *a, int *b, int *c) { V_BaseFontPlat_getCharABCwide(self->_plat, ch, a, b, c); }

/* 10CE20: Font_getTall */
int Font_getTall(Font *self) { return V_BaseFontPlat_getTall(self->_plat); }

/* 10CE30: Font_getTextSize */
void Font_getTextSize(Font *self, const char *text, int *wide, int *tall)
{
    int x = 0;
    *wide = 0;
    *tall = 0;
    if (!text) return;
    *tall = V_Font_getTall(self);
    for (; *text; text++) {
        if (*text == '\n') {
            *tall += V_Font_getTall(self);
            x = 0;
        } else {
            x += Font_getCharWide(self, *text);
            if (x > *wide) *wide = x;
        }
    }
}

/* 10E870: DefaultCursorBitmap_Construct - a green and blue cross of 16x16 for the emulated cursor */
DefaultCursorBitmap *DefaultCursorBitmap_Construct(DefaultCursorBitmap *self, int dc)
{
    int x, y;
    Image_ConstructBase((Image *)self);
    self->_rgba = NULL;
    self->_id = 0;
    self->_uploaded = FALSE;
    self->vtbl = DefaultCursorBitmap_vtbl;
    if (dc == dc_none) return self;
    self->_hotspot[0] = self->_hotspot[1] = 8;
    self->_size[0] = self->_size[1] = 16;
    self->_rgba = malloc(16 * 16 * 4);
    for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) Bitmap_setRGBA((Bitmap *)self, x, y, 0, 0, 0, 0);
    for (x = 0; x < 16; x++) Bitmap_setRGBA((Bitmap *)self, x, 8, 0, 255, 0, 255);
    for (y = 0; y < 16; y++) Bitmap_setRGBA((Bitmap *)self, 8, y, 0, 0, 255, 255);
    return self;
}

/* 10E960: DefaultCursorBitmap_getHotspot */
void DefaultCursorBitmap_getHotspot(DefaultCursorBitmap *self, int *x, int *y) { *x = self->_hotspot[0]; *y = self->_hotspot[1]; }

/* 10E980: Cursor_Construct */
Cursor *Cursor_Construct(Cursor *self, int dc)
{
    DefaultCursorBitmap *bitmap;
    int x, y;
    self->vtbl = Cursor_vtbl;
    self->_dc = dc;
    bitmap = malloc(sizeof(DefaultCursorBitmap));
    if (bitmap) bitmap = DefaultCursorBitmap_Construct(bitmap, dc);
    V_DefaultCursorBitmap_getHotspot(bitmap, &x, &y);
    self->_bitmap = (Bitmap *)bitmap;
    self->_hotspot[0] = x;
    self->_hotspot[1] = y;
    return self;
}

/* 10EA10: Cursor_privateInit */
void Cursor_privateInit(Cursor *self, Bitmap *bitmap, int hotspotX, int hotspotY)
{
    self->_bitmap = bitmap;
    self->_hotspot[0] = hotspotX;
    self->_hotspot[1] = hotspotY;
}

static inline void setSchemeColor(Scheme *self, int sc, int r, int g, int b) { self->_color[sc][0] = r; self->_color[sc][1] = g; self->_color[sc][2] = b; self->_color[sc][3] = 0; }
static inline void setSchemeFont(Scheme *self, int sf, const char *name, int tall, int weight, int symbol)
{
    Font *font = malloc(sizeof(Font));
    if (!font) return;
    font->vtbl = Font_vtbl;
    Font_init(font, name, NULL, 0, tall, 0, 0, weight, FALSE, FALSE, FALSE, symbol);
    self->_font[sf] = font;
}

/* 10CEC0: Scheme_Construct */
Scheme *Scheme_Construct(Scheme *self)
{
    int i;
    self->vtbl = Scheme_vtbl;
    setSchemeColor(self, sc_user, 0, 0, 0);
    setSchemeColor(self, sc_black, 0, 0, 0);
    setSchemeColor(self, sc_white, 255, 255, 255);
    setSchemeColor(self, sc_primary1, 102, 102, 153);
    setSchemeColor(self, sc_primary2, 153, 153, 204);
    setSchemeColor(self, sc_primary3, 204, 204, 255);
    setSchemeColor(self, sc_secondary1, 102, 102, 102);
    setSchemeColor(self, sc_secondary2, 153, 153, 153);
    setSchemeColor(self, sc_secondary3, 204, 204, 204);
    setSchemeFont(self, sf_primary1, "Arial", 20, 400, FALSE);
    setSchemeFont(self, sf_primary2, "FixedSys", 18, 400, FALSE);
    setSchemeFont(self, sf_primary3, "Arial", 12, 400, FALSE);
    setSchemeFont(self, sf_secondary1, "Marlett", 16, 0, TRUE);
    for (i = scu_none; i < scu_last; i++) {
        Cursor *cursor = malloc(sizeof(Cursor));
        if (cursor) self->_cursor[i] = Cursor_Construct(cursor, i);
    }
    return self;
}

/* 10D2D0: Scheme_setColor */
void Scheme_setColor(Scheme *self, int sc, int r, int g, int b, int a) { self->_color[sc][0] = r; self->_color[sc][1] = g; self->_color[sc][2] = b; self->_color[sc][3] = a; }

/* 10D300: Scheme_getColor */
void Scheme_getColor(Scheme *self, int sc, int *r, int *g, int *b, int *a) { *r = self->_color[sc][0]; *g = self->_color[sc][1]; *b = self->_color[sc][2]; *a = self->_color[sc][3]; }

/* 10D330: Scheme_setFont */
void Scheme_setFont(Scheme *self, int sf, Font *font) { if (font) self->_font[sf] = font; }

/* 10D350: Scheme_getFont */
Font *Scheme_getFont(Scheme *self, int sf) { return self->_font[sf]; }

/* 10D360: Scheme_setCursor */
void Scheme_setCursor(Scheme *self, int sc, Cursor *cursor) { if (cursor) self->_cursor[sc] = cursor; }

/* 10D380: Scheme_getCursor */
Cursor *Scheme_getCursor(Scheme *self, int sc) { return self->_cursor[sc]; }
