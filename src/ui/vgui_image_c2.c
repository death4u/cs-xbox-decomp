/* vgui_image_c2.c - vgui::Color, Image, Bitmap, ImagePanel, TextImage (decompiled from default.xbe) */
#include "vgui_c2.h"

/* 10E3E0: Color_init */
void Color_init(Color *self) { Color_setCopy(self, 0, sc_user); }

/* 10E400: Color_setColor_RGBA */
void Color_setColor_RGBA(Color *self, int r, int g, int b, int a)
{
    self->_color[0] = r;
    self->_color[1] = g;
    self->_color[2] = b;
    self->_color[3] = a;
    self->_schemeColor = sc_user;
}

/* 10E430: Color_setColor_Scheme */
void Color_setColor_Scheme(Color *self, int sc) { self->_schemeColor = sc; }

/* 10E440: Color_getColor_RGBA */
void Color_getColor_RGBA(Color *self, int *r, int *g, int *b, int *a)
{
    if (self->_schemeColor != sc_user) {
        V_Scheme_getColor(V_App_getScheme(App_instance), self->_schemeColor, r, g, b, a);
        return;
    }
    *r = self->_color[0];
    *g = self->_color[1];
    *b = self->_color[2];
    *a = self->_color[3];
}

/* 10E4B0: Color_getColor_Scheme */
void Color_getColor_Scheme(Color *self, int *sc) { *sc = self->_schemeColor; }

/* 10E4C0: Color_index (operator[]) */
int Color_index(Color *self, int index)
{
    int rgba[4];
    V_Color_getColor_RGBA(self, &rgba[0], &rgba[1], &rgba[2], &rgba[3]);
    return rgba[index];
}

/* 10F970: Image_setSize */
void Image_setSize(Image *self, int wide, int tall) { self->_size[0] = wide; self->_size[1] = tall; }

/* 10C180: Image_setColor (a Color by value) */
void Image_setColor(Image *self, int vtbl, int rgba, int schemeColor) { Color_setCopy(&self->_color, rgba, schemeColor); }

/* 10C1B0: Image_getColor */
void Image_getColor(Image *self, Color *color) { Color_get(&self->_color, color); }

/* 10BFA0: Image_drawSetColor_Scheme */
void Image_drawSetColor_Scheme(Image *self, int sc) { V_Panel_drawSetColor_Scheme(self->_panel, sc); }

/* 10BFB0: Image_drawSetColor_RGBA */
void Image_drawSetColor_RGBA(Image *self, int r, int g, int b, int a) { V_Panel_drawSetColor_RGBA(self->_panel, r, g, b, a); }

/* 10BFC0: Image_drawFilledRect */
void Image_drawFilledRect(Image *self, int x0, int y0, int x1, int y1) { V_Panel_drawFilledRect(self->_panel, x0 + self->_pos[0], y0 + self->_pos[1], x1 + self->_pos[0], y1 + self->_pos[1]); }

/* 10C000: Image_drawOutlinedRect */
void Image_drawOutlinedRect(Image *self, int x0, int y0, int x1, int y1) { V_Panel_drawOutlinedRect(self->_panel, x0 + self->_pos[0], y0 + self->_pos[1], x1 + self->_pos[0], y1 + self->_pos[1]); }

/* 10C040: Image_drawSetTextFont_Scheme */
void Image_drawSetTextFont_Scheme(Image *self, int sf) { V_Panel_drawSetTextFont_Scheme(self->_panel, sf); }

/* 10C050: Image_drawSetTextFont_Font */
void Image_drawSetTextFont_Font(Image *self, Font *font) { V_Panel_drawSetTextFont_Font(self->_panel, font); }

/* 10C060: Image_drawSetTextColor_Scheme */
void Image_drawSetTextColor_Scheme(Image *self, int sc) { V_Panel_drawSetTextColor_Scheme(self->_panel, sc); }

/* 10C070: Image_drawSetTextColor_RGBA */
void Image_drawSetTextColor_RGBA(Image *self, int r, int g, int b, int a) { V_Panel_drawSetTextColor_RGBA(self->_panel, r, g, b, a); }

/* 10C080: Image_drawSetTextPos */
void Image_drawSetTextPos(Image *self, int x, int y) { V_Panel_drawSetTextPos(self->_panel, x + self->_pos[0], y + self->_pos[1]); }

/* 10C0B0: Image_drawPrintText */
void Image_drawPrintText(Image *self, const char *str, int strlen) { V_Panel_drawPrintText(self->_panel, (void *)str, strlen); }

/* 10C0C0: Image_drawPrintText_At */
void Image_drawPrintText_At(Image *self, int x, int y, const char *str, int strlen) { V_Panel_drawPrintText_At(self->_panel, x + self->_pos[0], y + self->_pos[1], (void *)str, strlen); }

/* 10C0F0: Image_drawPrintChar */
void Image_drawPrintChar(Image *self, int ch) { V_Panel_drawPrintChar(self->_panel, ch); }

/* 10C100: Image_drawPrintChar_At */
void Image_drawPrintChar_At(Image *self, int x, int y, int ch) { V_Panel_drawPrintChar_At(self->_panel, x + self->_pos[0], y + self->_pos[1], ch); }

/* 10C130: Image_drawSetTextureRGBA */
void Image_drawSetTextureRGBA(Image *self, int id, const char *rgba, int wide, int tall) { V_Panel_drawSetTextureRGBA(self->_panel, id, rgba, wide, tall); }

/* 10C140: Image_drawSetTexture */
void Image_drawSetTexture(Image *self, int id) { V_Panel_drawSetTexture(self->_panel, id); }

/* 10C150: Image_drawTexturedRect */
void Image_drawTexturedRect(Image *self, int x0, int y0, int x1, int y1) { V_Panel_drawTexturedRect(self->_panel, x0, y0, x1, y1); }

/* 10C160: Image_doPaint */
void Image_doPaint(Image *self, Panel *panel)
{
    self->_panel = panel;
    V_Image_paint(self, panel);
    self->_panel = NULL;
}

/* 108DC0: BitmapTGA_Construct (before the call of loadTGA) */
BitmapTGA *BitmapTGA_Construct(BitmapTGA *self)
{
    Image_ConstructBase((Image *)self);
    self->_rgba = NULL;
    self->_id = 0;
    self->_uploaded = FALSE;
    self->vtbl = BitmapTGA_vtbl;
    return self;
}

/* 10C1E0: Bitmap_setSize */
void Bitmap_setSize(Bitmap *self, int wide, int tall)
{
    self->_size[0] = wide;
    self->_size[1] = tall;
    if (self->_rgba) free(self->_rgba);
    self->_rgba = malloc(wide * tall * 4);
}

/* 10C220: Bitmap_setRGBA */
void Bitmap_setRGBA(Bitmap *self, int x, int y, int r, int g, int b, int a)
{
    int wide, tall;
    byte *pixel;
    if (!self->_rgba) return;
    V_Image_getSize(self, &wide, &tall);
    if (x < 0 || x >= wide || y < 0 || y >= tall) return;
    pixel = &self->_rgba[(y * wide + x) * 4];
    pixel[0] = r;
    pixel[1] = g;
    pixel[2] = b;
    pixel[3] = a;
}

/* 10C2C0: Bitmap_paint */
void Bitmap_paint(Bitmap *self, Panel *panel)
{
    Color color;
    int wide, tall, x, y, r, g, b, a;
    if (!self->_rgba) return;
    V_Image_getSize(self, &wide, &tall);
    if (!self->_id) {
        if (!V_Panel_getSurfaceBase(panel)) return;
        self->_id = V_SurfaceBase_createNewTextureID(V_Panel_getSurfaceBase(panel));
    }
    if (!self->_uploaded) {
        V_Image_drawSetTextureRGBA(self, self->_id, (const char *)self->_rgba, wide, tall);
        self->_uploaded = TRUE;
    }
    Color_Construct(&color, sc_user);
    V_Image_getColor(self, &color);
    Color_getColor_RGBA(&color, &r, &g, &b, &a);
    V_Image_drawSetTexture(self, self->_id);
    V_Image_drawSetColor_RGBA(self, r, g, b, a);
    V_Image_getPos(self, &x, &y);
    V_Image_drawTexturedRect(self, x, y, x + wide, y + tall);
}

/* 10BED0: ImagePanel_setImage */
void ImagePanel_setImage(ImagePanel *self, Image *image)
{
    self->_image = image;
    if (image) {
        int wide, tall;
        V_Image_getSize(image, &wide, &tall);
        V_Panel_setSize(self, wide, tall);
    }
    V_Panel_repaint(self);
}

/* 10BF10: ImagePanel_paintBackground */
void ImagePanel_paintBackground(ImagePanel *self)
{
    if (!self->_image) return;
    V_Panel_drawSetColor_Scheme(self, sc_white);
    V_Image_doPaint(self->_image, (Panel *)self);
}

/* the size of the text becomes the size of the image */
static inline void TextImage_fitSize(TextImage *self)
{
    int wide, tall;
    V_TextImage_getTextSize(self, &wide, &tall);
    V_Image_setSize(self, wide, tall);
}

/* 10F770: TextImage_init */
void TextImage_init(TextImage *self, int textBufferLen, const char *text)
{
    self->_text = NULL;
    self->_font = NULL;
    self->_textBufferLen = 0;
    self->_schemeFont = sf_primary1;
    V_TextImage_setText(self, text);
    TextImage_fitSize(self);
}

void TextImage_setText(TextImage *self, const char *text);

/* 10F7C0: TextImage_Construct */
TextImage *TextImage_Construct(TextImage *self, const char *text)
{
    Image_ConstructBase((Image *)self);
    self->_text = NULL;
    self->_font = NULL;
    self->_textBufferLen = 0;
    self->vtbl = TextImage_vtbl;
    self->_schemeFont = sf_primary1;
    TextImage_setText(self, text);
    TextImage_fitSize(self);
    return self;
}

/* 10F850: TextImage_setText_Len */
void TextImage_setText_Len(TextImage *self, int textBufferLen, const char *text)
{
    int wide, tall;
    if (textBufferLen > self->_textBufferLen) {
        if (self->_text) free(self->_text);
        self->_textBufferLen = textBufferLen;
        self->_text = malloc(textBufferLen);
        if (!self->_text) self->_textBufferLen = 0;
    }
    if (self->_text) {
        int length = strlen_(text) + 1;
        if (length > self->_textBufferLen) length = self->_textBufferLen;
        memcpy(self->_text, text, length - 1);
        self->_text[length - 1] = 0;
    }
    V_TextImage_getTextSize(self, &wide, &tall);
    self->_size[0] = wide;
    self->_size[1] = tall;
}

/* 10F8F0: TextImage_setText */
void TextImage_setText(TextImage *self, const char *text) { V_TextImage_setText_Len(self, strlen_(text) + 1, text); }

/* 10F920: TextImage_setFont_Scheme */
void TextImage_setFont_Scheme(TextImage *self, int schemeFont) { self->_schemeFont = schemeFont; }

/* 10F930: TextImage_setFont_Font */
void TextImage_setFont_Font(TextImage *self, Font *font) { self->_font = font; }

/* 10F940: TextImage_getFont */
Font *TextImage_getFont(TextImage *self) { return self->_font ? self->_font : V_Scheme_getFont(V_App_getScheme(App_instance), self->_schemeFont); }

/* 10FEF0: TextImage_getTextSize */
void TextImage_getTextSize(TextImage *self, int *wide, int *tall)
{
    Font *font;
    *wide = 0;
    *tall = 0;
    if (!self->_text) return;
    font = V_TextImage_getFont(self);
    if (font) V_Font_getTextSize(font, self->_text, wide, tall);
}

static inline int isWordEnd(char ch) { return ch == 0 || ch == '\n' || ch == '\r' || ch == ' '; }

/* 10FC70: TextImage_getTextSizeWrapped */
void TextImage_getTextSizeWrapped(TextImage *self, int *wideResult, int *tallResult)
{
    int wide, tall, x = 0, y, lineHeight, wordWide, i = 0, j, length;
    Font *font;
    char ch;
    *wideResult = 0;
    *tallResult = 0;
    if (!self->_text) return;
    V_Image_getSize(self, &wide, &tall);
    font = V_TextImage_getFont(self);
    y = lineHeight = V_Font_getTall(font);
    ch = self->_text[0];
    wordWide = Font_getCharWide(font, ch);
    while (ch) {
        if (ch == '\r') {
        } else if (ch == '\n') {
            x = 0;
            y += lineHeight;
        } else if (ch == ' ') {
            char next = self->_text[i + 1];
            int spaceWide = Font_getCharWide(font, ' ');
            if (next && next != '\n' && next != '\r') {
                x += spaceWide;
                if (x > wide) {
                    x = 0;
                    y += lineHeight;
                }
            }
        } else {                             /* a word: on the next line if it does not fit */
            for (length = 1; !isWordEnd(self->_text[i + length]); length++) wordWide += Font_getCharWide(font, self->_text[i + length]);
            if (x + wordWide > wide) {
                x = 0;
                y += lineHeight;
            }
            for (j = 0; j < length; j++) {
                x += Font_getCharWide(font, self->_text[i + j]);
                if (x > *wideResult) *wideResult = x;
                if (y > *tallResult) *tallResult = y;
            }
            i += length - 1;
        }
        ch = self->_text[++i];
        wordWide = Font_getCharWide(font, ch);
    }
}

/* 10F990: TextImage_paint */
void TextImage_paint(TextImage *self, Panel *panel)
{
    int wide, tall, x = 0, y = 0, lineHeight, wordWide, i = 0, j, length, r, g, b, a;
    Color color;
    Font *font;
    char ch;
    V_Image_getSize(self, &wide, &tall);
    if (!self->_text) return;
    Color_Construct(&color, sc_user);
    V_Image_getColor(self, &color);
    Color_getColor_RGBA(&color, &r, &g, &b, &a);
    V_Image_drawSetTextColor_RGBA(self, r, g, b, a);
    font = V_TextImage_getFont(self);
    V_Image_drawSetTextFont_Font(self, font);
    lineHeight = V_Font_getTall(font);
    ch = self->_text[0];
    wordWide = Font_getCharWide(font, ch);
    while (ch) {
        if (ch == '\r') {
        } else if (ch == '\n') {
            x = 0;
            y += lineHeight;
        } else if (ch == ' ') {
            char next = self->_text[i + 1];
            int spaceWide = Font_getCharWide(font, ' ');
            if (next && next != '\n' && next != '\r') {
                x += spaceWide;
                if (x > wide) {
                    x = 0;
                    y += lineHeight;
                }
            }
        } else {
            for (length = 1; !isWordEnd(self->_text[i + length]); length++) wordWide += Font_getCharWide(font, self->_text[i + length]);
            if (x + wordWide > wide) {
                x = 0;
                y += lineHeight;
            }
            for (j = 0; j < length; j++) {
                char letter = self->_text[i + j];
                int letterWide = Font_getCharWide(font, letter);
                V_Image_drawPrintChar_At(self, x, y, letter);
                x += letterWide;
            }
            i += length - 1;
        }
        ch = self->_text[++i];
        wordWide = Font_getCharWide(font, ch);
    }
}
