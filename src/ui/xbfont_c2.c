/* xbfont_c2.c - CXBFont of the Xbox SDK samples (xbfont.cpp), with the changes of the game: see xbfont_c2.h */
#include "xbfont_c2.h"
#include "inline_d3d.h"
#define CONTROL_CHAR '/'
#define MAX_CODED_TEXT 256
#define FONT_E_FAIL ((int)0x80004005)
#define FONT_E_INVALIDARG ((int)0x80070057)
typedef struct { int allocator; wchar16 **begin, **end, **capacity; } CharVector;      /* std::vector<wchar_t *> */
void PtrVector_InsertN(void *self, void *pos, int count, const void *value);
int CXBPackedResource_Create(FontResource *self, unsigned bufferSize, const char *name, byte *buffer, int tagCount, void *tags);
void CXBPackedResource_Destroy(FontResource *self);
void CStopwatch_Start(stopwatch_t *self);
xreal CStopwatch_GetSeconds(stopwatch_t *self);
int D3DDevice_CreateVertexShader(const DWORD *declaration, const DWORD *function, int *handle, DWORD usage);
void D3DDevice_SetRenderState_EdgeAntiAlias(int value);
int QueryPerformanceFrequency(long long *frequency);
int QueryPerformanceCounter(long long *count);
float RandomFloat(float low, float high);
wchar16 *wcschr_(const wchar16 *text, int c);
int _wtol(const wchar16 *text);
unsigned wcslen(const wchar16 *text);
int wcscmp(const wchar16 *a, const wchar16 *b);
wchar16 *wcscpy(wchar16 *to, const wchar16 *from);
double floor(double);
GLOBAL(int, g_dwFontVertexShader);                   /* 552040 */
GLOBAL(D3DPixelShader *, g_pFontPixelShader);        /* 552044 */
GLOBAL(const DWORD, g_FontVertexShaderInstructions[]);           /* 3A3FF0 */
GLOBAL(byte, g_bUIShakeText);                        /* 552048 */
GLOBAL(wchar16, g_ProfileState[]);                   /* 552F78 */
GLOBAL(int, g_bProgressiveOrWide);                   /* 551E70: characters are drawn at three quarters of their size */
GLOBAL(unsigned, g_dwCodedCharColor);                /* 37A1E8: of the characters given by number */
GLOBAL(wchar16, s_szDecodedText[MAX_CODED_TEXT]);    /* 5257E0 */
GLOBAL(unsigned, g_x37A034); GLOBAL(unsigned, g_x37A030);        /* scale of x and y in the frame buffer */
/* the states that Begin sets: index, register of the graphics chip (0: a function of its own), value */
enum { D3DRS_FILLMODE = 139, D3DRS_CULLMODE = 147, D3DRS_ZENABLE = 143, D3DRS_STENCILENABLE = 144, D3DRS_EDGEANTIALIAS = 151, D3DCMP_GEQUAL = 0x206 };
enum { SAVED_ALPHABLEND, SAVED_SRCBLEND, SAVED_DESTBLEND, SAVED_ALPHATEST, SAVED_ALPHAREF, SAVED_ALPHAFUNC, SAVED_FILLMODE, SAVED_CULLMODE, SAVED_ZENABLE,
    SAVED_STENCILENABLE, SAVED_EDGEANTIALIAS, SAVED_MINFILTER, SAVED_MAGFILTER };
static const struct { int state, method, value; } s_FontStates[] = {
    { D3DRS_ALPHABLENDENABLE, 0x40304, TRUE }, { D3DRS_SRCBLEND, 0x40344, D3DBLEND_SRCALPHA }, { D3DRS_DESTBLEND, 0x40348, D3DBLEND_INVSRCALPHA },
    { D3DRS_ALPHATESTENABLE, 0x40300, TRUE }, { D3DRS_ALPHAREF, 0x40340, 8 }, { D3DRS_ALPHAFUNC, 0x4033C, D3DCMP_GEQUAL } };
#define NUM_SIMPLE_STATES 6
static inline float fontScale(void) { return g_bProgressiveOrWide ? 0.75f : 1.0f; }
static inline const GLYPH_ATTR *glyphOf(const CXBFont *self, wchar16 letter)
{
    int glyph = letter <= self->m_cMaxGlyph ? (short)self->m_TranslatorTable[letter] : 0;
    return &self->m_Glyphs[glyph];
}

/* replaces each /number/ by the character; the text itself if there is none.  codes: where they are, or NULL */
static inline const wchar16 *decodeText(const wchar16 *text, CharVector *codes)
{
    wchar16 *slash;
    if (!wcschr_(text, CONTROL_CHAR) || (int)wcslen(text) >= MAX_CODED_TEXT) return text;
    wcscpy(s_szDecodedText, text);
    for (slash = wcschr_(s_szDecodedText, CONTROL_CHAR); slash; ) {
        wchar16 *number = slash + 1, *end = wcschr_(number, CONTROL_CHAR);
        if (!end) break;
        *end = 0;
        *slash = _wtol(number);
        if (codes) {
            if (codes->begin && codes->end - codes->begin < codes->capacity - codes->begin) *codes->end++ = slash;
            else PtrVector_InsertN(codes, codes->end, 1, &slash);
        }
        wcscpy(number, end + 1);
        slash = wcschr_(number, CONTROL_CHAR);
    }
    return s_szDecodedText;
}

/* 0B9180: CXBFont_Construct */
CXBFont *CXBFont_Construct(CXBFont *self)
{
    long long ticks;
    self->m_xprResource.headers = NULL;
    self->m_xprResource.headersSize = 0;
    self->m_xprResource.texels = NULL;
    self->m_xprResource.texelsSize = 0;
    self->m_xprResource.tags = NULL;
    self->m_xprResource.numTags = 0;
    self->m_xprResource.callerMemory = FALSE;
    QueryPerformanceFrequency(&ticks);
    self->m_BlinkTimer.secondsPerTick = 1.0f / (xreal)ticks;
    self->m_pFontTexture = NULL;
    self->m_fFontHeight = 36;
    self->m_fFontTopPadding = 0;
    self->m_fFontBottomPadding = 0;
    self->m_fFontYAdvance = 36;
    self->m_dwNumGlyphs = 0;
    self->m_Glyphs = NULL;
    self->m_fCursorX = 0;
    self->m_fCursorY = 0;
    self->m_fXScaleFactor = 1;
    self->m_fYScaleFactor = 1;
    self->m_fSlantFactor = 0;
    self->m_cMaxGlyph = 0;
    self->m_TranslatorTable = NULL;
    self->m_bOwnTranslatorTable = FALSE;
    self->m_dwNestedBeginCount = 0;
    self->m_bSaveState = TRUE;
    self->m_BlinkTimer.elapsed = 0;
    QueryPerformanceCounter(&ticks);
    self->m_BlinkTimer.start = ticks;
    self->m_BlinkTimer.running = TRUE;
    g_bUIShakeText = wcscmp(g_ProfileState, u"!!UNDONE!!") == 0;
    return self;
}

/* 0B92B0: XBFont_Destroy - the destructor */
void XBFont_Destroy(CXBFont *self)
{
    CXBFont_Release(self);
    CXBPackedResource_Destroy(&self->m_xprResource);
}

/* 0B9300: CXBFont_CreateFontShaders - the shaders all fonts share */
int CXBFont_CreateFontShaders(void)
{
    if (!g_dwFontVertexShader) {
        /* stream 0, v0: FLOAT4 (position and texture coordinates), v3: D3DCOLOR, end */
        const DWORD declaration[] = { 0x20000000, 0x40420000, 0x40400003, 0xFFFFFFFF };
        if (D3DDevice_CreateVertexShader(declaration, g_FontVertexShaderInstructions, &g_dwFontVertexShader, 0x400) < 0) return FONT_E_FAIL;
    }
    if (!g_pFontPixelShader) {
        /* r0 = diffuse; alpha: texture times diffuse */
        D3DPIXELSHADERDEF def;
        D3DPixelShader *shader;
        memset(&def, 0, sizeof(def));
        def.PSCombinerCount = 1;
        def.PSTextureModes = PS_PROJECT2D;
        def.PSRGBInputs[0] = 0x08040000;
        def.PSAlphaInputs[0] = 0x18140000;
        def.PSRGBOutputs[0] = 0xC0;
        def.PSAlphaOutputs[0] = 0xC0;
        def.PSFinalCombinerInputsABCD = 0x010C0002;
        def.PSFinalCombinerInputsEFG = 0x1C00;
        def.PSFinalCombinerConstant0 = 0xDADADA;
        def.PSFinalCombinerConstant1 = 0x101010;
        def.PSFinalCombinerConstants = 0x10;
        shader = XMemAlloc(sizeof(D3DPixelShader) + sizeof(def), XALLOC_D3D);
        if (shader) {
            shader->refCount = 1;
            shader->_x4 = 1;
            shader->def = (D3DPIXELSHADERDEF *)(shader + 1);
            *(D3DPIXELSHADERDEF *)(shader + 1) = def;
            g_pFontPixelShader = shader;
        }
    }
    return 0;
}

/* 0B9420: CXBFont_Create - offset: of the font inside the resource */
int CXBFont_Create(CXBFont *self, const char *path, int offset)
{
    D3DResource *texture;
    if (CXBPackedResource_Create(&self->m_xprResource, 0, path, NULL, 0, NULL) < 0) return FONT_E_FAIL;
    texture = (D3DResource *)(self->m_xprResource.headers + offset);
    if (texture && (texture->Common & 0xFFFF) == 1) {                /* IDirect3DResource8::Register */
        DWORD data = texture->Data + (DWORD)self->m_xprResource.texels;
        if ((texture->Common & 0x70000) != 0x20000) data = PHYSICAL_ADDRESS(data);
        texture->Data = data;
        texture->Common++;
    }
    return CXBFont_CreateFromTexture(self, (D3DResource *)(self->m_xprResource.headers + offset), self->m_xprResource.headers + offset + 0x14);
}

/* 0B9490: CXBFont_CreateFromTexture - fontData: what the font maker wrote behind the texture's header, version 4 or 5 */
int CXBFont_CreateFromTexture(CXBFont *self, D3DResource *texture, const void *fontData)
{
    int version = ((const int *)fontData)[2], flags;
    self->m_pFontTexture = texture;
    fontData = (const int *)fontData + 3;
    if (version == 4) {
        const unsigned *data = fontData;
        const unsigned short *range = (const unsigned short *)(data + 4);
        float width, height;
        unsigned short first;
        self->m_fFontHeight = data[0];
        self->m_fFontYAdvance = self->m_fFontHeight;
        width = data[1];
        height = data[2];
        first = range[0];
        self->m_cMaxGlyph = range[1];
        self->m_Glyphs = (GLYPH_ATTR *)(range + 4);
        self->m_TranslatorTable = malloc(self->m_cMaxGlyph * 2 + 2);
        self->m_bOwnTranslatorTable = TRUE;
        for (unsigned short i = 0; i <= self->m_cMaxGlyph; i++) {
            GLYPH_ATTR *glyph;
            xreal scaleX, scaleY;
            if (i < first) {
                self->m_TranslatorTable[i] = 0;
                continue;
            }
            self->m_TranslatorTable[i] = i - first;
            glyph = &self->m_Glyphs[(short)self->m_TranslatorTable[i]];
            glyph->wWidth++;                                            /* one pixel more, one less of the texture */
            scaleX = ((xreal)width - 1.0f) / width;
            scaleY = ((xreal)height - 1.0f) / height;
            glyph->tu1 *= scaleX;
            glyph->tv1 *= scaleY;
            glyph->tu2 *= scaleX;
            glyph->tv2 *= scaleY;
        }
        self->m_fFontHeight += 1.0f;
    } else if (version == 5) {
        const float *metrics = fontData;
        const unsigned short *data = (const unsigned short *)(metrics + 4);
        self->m_fFontHeight = metrics[0];
        self->m_fFontTopPadding = metrics[1];
        self->m_fFontBottomPadding = metrics[2];
        self->m_fFontYAdvance = metrics[3];
        self->m_cMaxGlyph = *data++;
        self->m_TranslatorTable = (unsigned short *)data;
        self->m_bOwnTranslatorTable = FALSE;
        data += self->m_cMaxGlyph + 1;
        self->m_dwNumGlyphs = *(const int *)data;
        self->m_Glyphs = (GLYPH_ATTR *)(data + 2);
    } else
        return FONT_E_FAIL;
    if (CXBFont_CreateFontShaders() < 0) return FONT_E_FAIL;
    flags = D3DDevice_GetFlags_X() & D3DFLAG_PUREDEVICE;                 /* D3DDevice_GetCreationParameters */
    self->m_bSaveState = !flags;                                        /* a pure device cannot tell its states */
    return 0;
}

/* 0B9650: CXBFont_Release */
int CXBFont_Release(CXBFont *self)
{
    CXBPackedResource_Destroy(&self->m_xprResource);
    self->m_pFontTexture = NULL;
    self->m_fFontHeight = 0;
    self->m_fFontTopPadding = 0;
    self->m_fFontBottomPadding = 0;
    self->m_fFontYAdvance = 0;
    self->m_dwNumGlyphs = 0;
    self->m_Glyphs = NULL;
    self->m_cMaxGlyph = 0;
    if (self->m_bOwnTranslatorTable && self->m_TranslatorTable) free(self->m_TranslatorTable);
    self->m_TranslatorTable = NULL;
    self->m_bOwnTranslatorTable = FALSE;
    self->m_dwNestedBeginCount = 0;
    return 0;
}

/* 0B96A0: Font_GetTextExtent */
int Font_GetTextExtent(CXBFont *self, const wchar16 *text, float *width, float *height, int firstLineOnly)
{
    float y, scale;
    xreal x = 0;
    if (!text || !width || !height) return FONT_E_INVALIDARG;
    text = decodeText(text, NULL);
    *width = 0;
    *height = 0;
    y = self->m_fFontHeight;
    while (*text) {
        wchar16 letter = *text++;
        const GLYPH_ATTR *glyph;
        if (letter == '\n') {                                           /* sic: goes on with the glyph of \n */
            if (firstLineOnly) return 0;                                /* sic: not scaled */
            x = 0;
            y += self->m_fFontYAdvance;
        }
        glyph = letter <= self->m_cMaxGlyph && self->m_TranslatorTable[letter] ? &self->m_Glyphs[(short)self->m_TranslatorTable[letter]] : self->m_Glyphs;
        x += glyph->wOffset;
        x += glyph->wAdvance;
        if (x > *width) *width = x;
        if (y > *height) *height = y;
    }
    scale = fontScale();
    *width = (xreal)self->m_fXScaleFactor * *width * scale;
    *height = (xreal)self->m_fYScaleFactor * *height * scale;
    return 0;
}

/* 0B9880: CXBFont_Begin - sets the states of the device, the calls may be nested */
int CXBFont_Begin(CXBFont *self)
{
    const int *saved = self->m_dwSavedState;
    if (self->m_dwNestedBeginCount == 0) {
        if (self->m_bSaveState) {
            for (int i = 0; i < NUM_SIMPLE_STATES; i++) self->m_dwSavedState[i] = D3D__RenderState[s_FontStates[i].state];
            self->m_dwSavedState[SAVED_FILLMODE] = D3D__RenderState[D3DRS_FILLMODE];
            self->m_dwSavedState[SAVED_CULLMODE] = D3D__RenderState[D3DRS_CULLMODE];
            self->m_dwSavedState[SAVED_ZENABLE] = D3D__RenderState[D3DRS_ZENABLE];
            self->m_dwSavedState[SAVED_STENCILENABLE] = D3D__RenderState[D3DRS_STENCILENABLE];
            self->m_dwSavedState[SAVED_EDGEANTIALIAS] = D3D__RenderState[D3DRS_EDGEANTIALIAS];
            self->m_dwSavedState[SAVED_MINFILTER] = D3D__TextureState[0][D3DTSS_MINFILTER];
            self->m_dwSavedState[SAVED_MAGFILTER] = D3D__TextureState[0][D3DTSS_MAGFILTER];
        }
        D3DDevice_SetTexture(0, self->m_pFontTexture);
        D3DDevice_SetVertexShader(g_dwFontVertexShader);
        D3DDevice_SetPixelShader(g_pFontPixelShader);
        for (int i = 0; i < NUM_SIMPLE_STATES; i++)
            if (saved[i] != s_FontStates[i].value) {
                D3DDevice_SetRenderState_Simple(s_FontStates[i].method, s_FontStates[i].value);
                D3D__RenderState[s_FontStates[i].state] = s_FontStates[i].value;
            }
        if (saved[SAVED_FILLMODE] != D3DFILL_SOLID) D3DDevice_SetRenderState_FillMode(D3DFILL_SOLID);
        if (saved[SAVED_CULLMODE] != D3DCULL_CCW) D3DDevice_SetRenderState_CullMode(D3DCULL_CCW);
        if (saved[SAVED_ZENABLE]) D3DDevice_SetRenderState_ZEnable(FALSE);
        if (saved[SAVED_STENCILENABLE]) D3DDevice_SetRenderState_StencilEnable(FALSE);
        if (saved[SAVED_EDGEANTIALIAS]) D3DDevice_SetRenderState_EdgeAntiAlias(FALSE);
        if (saved[SAVED_MINFILTER] != D3DTEXF_LINEAR) {
            D3D__DirtyFlags |= 1;
            D3D__TextureState[0][D3DTSS_MINFILTER] = D3DTEXF_LINEAR;
        }
        if (saved[SAVED_MAGFILTER] != D3DTEXF_LINEAR) {
            D3D__DirtyFlags |= 1;
            D3D__TextureState[0][D3DTSS_MAGFILTER] = D3DTEXF_LINEAR;
        }
        D3DDevice_Begin(D3DPT_QUADLIST);
    }
    self->m_dwNestedBeginCount++;
    return 0;
}

/* 0B9B20: Font_DrawText */
void Font_DrawText(CXBFont *self, float x, float y, unsigned color, const wchar16 *text, int flags, float maxWidth)
{
    CharVector codes = { 0 };
    const GLYPH_ATTR *glyph;
    float width, height, ellipsisWidth, start;
    int newLine = TRUE, coded = FALSE;
    byte nextCode = 0;
    if (!(color & 0xFF000000)) return;
    text = decodeText(text, &codes);
    CXBFont_Begin(self);
    if (flags & XBFONT_BLINK) {                                         /* full after half a second, half of it after one */
        xreal seconds = CStopwatch_GetSeconds(&self->m_BlinkTimer);
        int alpha = (seconds < 0.5 ? seconds + 0.5f : 1.5f - seconds) * 256.0f;
        color = (color & 0xFFFFFF) | alpha << 24;
        if (seconds > 1.0f) CStopwatch_Start(&self->m_BlinkTimer);
    }
    D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, color);
    self->m_fCursorX = floor(x);
    self->m_fCursorY = floor(y);
    glyph = &self->m_Glyphs[(short)self->m_TranslatorTable['.']];
    ellipsisWidth = (glyph->wOffset + glyph->wAdvance) * (xreal)fontScale() * self->m_fXScaleFactor * 3.0f;
    if (flags & XBFONT_TRUNCATED) {
        if (maxWidth <= 0) flags &= ~XBFONT_TRUNCATED;
        else {
            Font_GetTextExtent(self, text, &width, &height, FALSE);
            if (width <= maxWidth) flags &= ~XBFONT_TRUNCATED;
        }
    }
    if (flags & XBFONT_CENTER_Y) {
        Font_GetTextExtent(self, text, &width, &height, FALSE);
        self->m_fCursorY = floor(self->m_fCursorY - (xreal)height * 0.5f);
    }
    while (*text) {
        wchar16 letter;
        if (codes.begin && codes.end - codes.begin > nextCode && codes.begin[nextCode] == text) {
            coded = TRUE;
            D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, g_dwCodedCharColor);
            nextCode++;
        }
        if (newLine && (flags & (XBFONT_RIGHT | XBFONT_CENTER_X))) {
            Font_GetTextExtent(self, text, &width, &height, TRUE);
            if (flags & XBFONT_RIGHT) self->m_fCursorX = floor((xreal)x - width);
            if (flags & XBFONT_CENTER_X) {
                double left = floor(x - (xreal)width * 0.5f);
                self->m_fCursorX = left;
                start = x - (xreal)maxWidth * 0.5f;
                if (left < start) self->m_fCursorX = start;
            }
        }
        newLine = FALSE;
        letter = *text++;
        if (letter == '\n') {
            self->m_fCursorX = x;
            newLine = TRUE;
            self->m_fCursorY = (xreal)self->m_fYScaleFactor * self->m_fFontYAdvance + self->m_fCursorY;
        } else if (letter != '\r') {
            float offset, advance, charWidth, charHeight, scaleX, left, leftTop, right, rightTop, bottom, top;
            xreal cursor, scale;
            glyph = glyphOf(self, letter);
            offset = glyph->wOffset * (xreal)fontScale() * self->m_fXScaleFactor;
            advance = glyph->wAdvance * (xreal)fontScale() * self->m_fXScaleFactor;
            charWidth = glyph->wWidth * (xreal)fontScale() * self->m_fXScaleFactor;
            charHeight = (xreal)fontScale() * self->m_fYScaleFactor * self->m_fFontHeight;
            if (g_bUIShakeText) charHeight = (xreal)RandomFloat(1.0f, 1.2f) * charHeight;
            if (flags & XBFONT_TRUNCATED) {
                xreal begin = flags & XBFONT_CENTER_X ? x - (xreal)maxWidth * 0.5f : x;
                if (begin + maxWidth < (xreal)self->m_fSlantFactor + self->m_fCursorX + charWidth + offset + ellipsisWidth) {
                    Font_DrawText(self, self->m_fCursorX, self->m_fCursorY, color, u"...", 0, 0);
                    while (*text && *text != '\n') text++;
                    continue;
                }
            }
            top = self->m_fCursorY;
            cursor = (xreal)offset + self->m_fCursorX;
            leftTop = cursor + self->m_fSlantFactor;
            right = charWidth + cursor;
            rightTop = (xreal)leftTop + charWidth;
            bottom = (xreal)top + charHeight;
            self->m_fCursorX = cursor + advance;
            scale = g_x37A034;
            scaleX = scale;
            left = scale * cursor;
            leftTop = (xreal)scaleX * leftTop;
            right = (xreal)scaleX * right;
            rightTop = (xreal)scaleX * rightTop;
            scale = g_x37A030;
            top = top * scale;
            bottom = scale * bottom;
            D3DDevice_SetVertex4f(left, bottom, glyph->tu1, glyph->tv2);
            D3DDevice_SetVertex4f(leftTop, top, glyph->tu1, glyph->tv1);
            D3DDevice_SetVertex4f(rightTop, top, glyph->tu2, glyph->tv1);
            D3DDevice_SetVertex4f(right, bottom, glyph->tu2, glyph->tv2);
            if (coded) {
                D3DDevice_SetVertexDataColor(D3DVSDE_DIFFUSE, color);
                coded = FALSE;
            }
        }
    }
    CXBFont_End(self);
    if (codes.begin) free(codes.begin);
}

/* 0BA330: CXBFont_End - S_FALSE inside a nested pair, E_FAIL without a Begin */
int CXBFont_End(CXBFont *self)
{
    const int *saved = self->m_dwSavedState;
    if (self->m_dwNestedBeginCount == 0) return FONT_E_FAIL;
    if (--self->m_dwNestedBeginCount != 0) return 1;
    D3DDevice_End();
    if (!self->m_bSaveState) return 0;
    D3DDevice_SetTexture(0, NULL);
    D3DDevice_SetPixelShader(NULL);
    for (int i = 0; i < NUM_SIMPLE_STATES; i++)
        if (saved[i] != s_FontStates[i].value && saved[i] != -1) {
            D3DDevice_SetRenderState_Simple(s_FontStates[i].method, saved[i]);
            D3D__RenderState[s_FontStates[i].state] = saved[i];
        }
    if (saved[SAVED_FILLMODE] != D3DFILL_SOLID && saved[SAVED_FILLMODE] != -1) D3DDevice_SetRenderState_FillMode(saved[SAVED_FILLMODE]);
    if (saved[SAVED_CULLMODE] != D3DCULL_CCW && saved[SAVED_CULLMODE] != -1) D3DDevice_SetRenderState_CullMode(saved[SAVED_CULLMODE]);
    if (saved[SAVED_ZENABLE] && saved[SAVED_ZENABLE] != -1) D3DDevice_SetRenderState_ZEnable(saved[SAVED_ZENABLE]);
    if (saved[SAVED_STENCILENABLE] && saved[SAVED_STENCILENABLE] != -1) D3DDevice_SetRenderState_StencilEnable(saved[SAVED_STENCILENABLE]);
    if (saved[SAVED_EDGEANTIALIAS] && saved[SAVED_EDGEANTIALIAS] != -1) D3DDevice_SetRenderState_EdgeAntiAlias(saved[SAVED_EDGEANTIALIAS]);
    if (saved[SAVED_MINFILTER] != D3DTEXF_LINEAR && saved[SAVED_MINFILTER] != -1) {
        D3D__DirtyFlags |= 1;
        D3D__TextureState[0][D3DTSS_MINFILTER] = saved[SAVED_MINFILTER];
    }
    if (saved[SAVED_MAGFILTER] != D3DTEXF_LINEAR && saved[SAVED_MAGFILTER] != -1) {
        D3D__DirtyFlags |= 1;
        D3D__TextureState[0][D3DTSS_MAGFILTER] = saved[SAVED_MAGFILTER];
    }
    return 0;
}
