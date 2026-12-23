/* xfont_c2.c - the fonts of the console, by number: loading, drawing with the state of Direct3D kept */
#include "font_map_c2.h"
#include "mstring_w12.h"
GLOBAL(byte, g_bFontsLoaded);
GLOBAL(CXBFont *, g_pUIFont);
GLOBAL(CXBFont, g_HudFont);                          /* 553868 */
msvc_string *UI_GetLanguageName(msvc_string *result);
CXBFont *UIFont_ConstructNamed(CXBFont *self, const char *name, const char *size);
msvc_string *MStr_ConcatCS(msvc_string *out, const char *a, const msvc_string *b);
msvc_string *MStr_ConcatSC(msvc_string *out, const msvc_string *a, const char *b);
void D3DResource_AddRef(void *resource);
void LoadFonts(void);
#define DEVICE_FIELD(offset) (*(DWORD *)((byte *)D3D__pDevice + (offset)))
#define DEVICE_VERTEXSHADER 0x798
#define DEVICE_PIXELSHADER_HANDLE 0x784
#define DEVICE_TEXTURE0 0xF88
static inline void MStr_Free(msvc_string *s) { if (s->res >= 16 && s->bx.ptr) free(s->bx.ptr); }
static inline CXBFont *fontByNumber(int number)
{
    if (!g_bFontsLoaded) LoadFonts();
    return *FontMap_Index(&g_FontMap, &number);
}

/* 0BC900: LoadFonts - the HUD has a font of its own, except in Korean */
void LoadFonts(void)
{
    msvc_string language, path, begin, whole;
    CXBFont *font = malloc(sizeof(CXBFont));
    int number, korean;
    if (font) {
        UI_GetLanguageName(&language);
        font = UIFont_ConstructNamed(font, MSTR(&language), "normal");
        g_pUIFont = font;
        MStr_Free(&language);
    } else
        g_pUIFont = NULL;
    MSTR_INIT(&path);
    UI_GetLanguageName(&language);
    MStr_ConcatCS(&begin, "d:\\media\\fonts\\", &language);
    MStr_ConcatSC(&whole, &begin, "_IdHudFont.xpr");
    MStr_AssignSub(&path, &whole, 0, MSTR_NPOS);
    MStr_Free(&whole);
    MStr_Free(&begin);
    MStr_Free(&language);
    UI_GetLanguageName(&language);
    korean = MStr_Compare(&language, 0, language.size, "Korean", 6) == 0;
    MStr_Free(&language);
    if (!korean) {
        CXBFont_Create(&g_HudFont, MSTR(&path), 0);
        number = 1;
        *FontMap_Index(&g_FontMap, &number) = &g_HudFont;
        number = 2;
        *FontMap_Index(&g_FontMap, &number) = &g_HudFont;
    } else {
        number = 1;
        *FontMap_Index(&g_FontMap, &number) = g_pUIFont;
        number = 2;
        *FontMap_Index(&g_FontMap, &number) = g_pUIFont;
    }
    g_bFontsLoaded = TRUE;
    MStr_Free(&path);
}

/* 0BCB40: XFont_TextWidth */
float XFont_TextWidth(int font, const wchar16 *text)
{
    float width, height;
    Font_GetTextExtent(fontByNumber(font), text, &width, &height, TRUE);
    return width;
}

/* 0BCB80: XFont_TextHeight */
float XFont_TextHeight(int font, const wchar16 *text)
{
    float width, height;
    Font_GetTextExtent(fontByNumber(font), text, &width, &height, TRUE);
    return height;
}

/* 0BCBC0: XFont_DrawText - returns where the text ends; width: what it may use */
float XFont_DrawText(const wchar16 *text, int flags, float x, float y, int r, int g, int b, int a, int width, int fontNumber)
{
    D3DResource *texture = (D3DResource *)DEVICE_FIELD(DEVICE_TEXTURE0);
    int vertexShader, pixelShader;
    float textWidth, textHeight, end;
    unsigned color;
    CXBFont *font;
    if (texture) {                                                   /* D3DDevice_GetTexture */
        if (!(texture->Common & 0xFFFF) && (texture->Common & 0x70000) == 0x50000 && ((void **)texture)[5]) D3DResource_AddRef(((void **)texture)[5]);
        texture->Common++;
    }
    texture = (D3DResource *)DEVICE_FIELD(DEVICE_TEXTURE0);
    if (texture) D3DResource_Release(texture);
    vertexShader = DEVICE_FIELD(DEVICE_VERTEXSHADER);
    pixelShader = DEVICE_FIELD(DEVICE_PIXELSHADER_HANDLE);
    font = fontByNumber(fontNumber);
    Font_GetTextExtent(font, text, &textWidth, &textHeight, TRUE);
    end = (xreal)textWidth + x;
    color = (byte)a << 24 | (byte)r << 16 | (byte)g << 8 | (byte)b;
    Font_DrawText(font, x, y, color, text, flags, flags & XBFONT_CENTER_X ? width : width - (xreal)x);
    if (texture) D3DDevice_SetTexture(0, texture);
    if (vertexShader != -1) D3DDevice_SetVertexShader(vertexShader);
    if (pixelShader != -1) D3DDevice_SetPixelShader((void *)pixelShader);
    return end;
}

/* 0BCD00: XFont_SetScale */
void XFont_SetScale(int font, float scale)
{
    CXBFont *f = fontByNumber(font);
    f->m_fXScaleFactor = scale;
    f->m_fYScaleFactor = scale;
}
