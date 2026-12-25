#ifndef XBFONT_C2_H
#define XBFONT_C2_H
/* xbfont_c2.h - CXBFont of the Xbox SDK samples (xbfont.cpp): text from a texture with the characters.  Changed by the game: a text may
 * contain /code/ for a character by number, and characters that blink or shake.  The menus' headers know it as UIFont, LiveGameFont and XBFont. */
#include "../cl_dll/world_mesh_c2.h"
#include "d3d_begin_c2.h"
#ifndef UI_WCHAR16
#define UI_WCHAR16
typedef unsigned short wchar16;
#endif
typedef struct __attribute__((packed, aligned(2))) { float tu1, tv1, tu2, tv2; short wOffset, wWidth, wAdvance, pad; } GLYPH_ATTR;   /* Vita: glyph tables sit 2-aligned in the font file */
/* the packed resource of the font file (src/engine/resource_c2.h: CXBPackedResource) */
typedef struct { byte *headers; int headersSize; byte *texels; unsigned texelsSize; byte callerMemory; void *tags; int numTags; } FontResource;
typedef struct {
    float m_fFontHeight, m_fFontTopPadding, m_fFontBottomPadding, m_fFontYAdvance;
    float m_fXScaleFactor, m_fYScaleFactor;                             /* 10 */
    float m_fSlantFactor;
    float m_fCursorX, m_fCursorY;                                       /* 1C */
    unsigned short m_cMaxGlyph;                                         /* 24 */
    unsigned short *m_TranslatorTable;                                  /* 28: character -> glyph, 0: none */
    int m_bOwnTranslatorTable;                                          /* 2C: made by Create_2 (version 4) */
    int m_dwNumGlyphs;
    GLYPH_ATTR *m_Glyphs;                                               /* 34 */
    int m_bSaveState;                                                   /* 38 */
    int m_dwSavedState[13];                                             /* 3C */
    FontResource m_xprResource;                                         /* 70 */
    D3DResource *m_pFontTexture;                                        /* 8C */
    int m_dwNestedBeginCount;                                           /* 90 */
    int m_x94;
    stopwatch_t m_BlinkTimer;                                           /* 98 */
    int m_xB4;
} CXBFont;
_Static_assert(sizeof(GLYPH_ATTR) == 0x18 && sizeof(CXBFont) == 0xB8 && __builtin_offsetof(CXBFont, m_BlinkTimer) == 0x98 && __builtin_offsetof(CXBFont, m_pFontTexture) == 0x8C, "CXBFont");
enum { XBFONT_RIGHT = 1, XBFONT_CENTER_X = 2, XBFONT_CENTER_Y = 4, XBFONT_TRUNCATED = 8, XBFONT_BLINK = 0x10 };
CXBFont *CXBFont_Construct(CXBFont *self);
void XBFont_Destroy(CXBFont *self);
int CXBFont_Create(CXBFont *self, const char *path, int offset);
int CXBFont_CreateFromTexture(CXBFont *self, D3DResource *texture, const void *fontData);
int CXBFont_CreateFontShaders(void);
int CXBFont_Release(CXBFont *self);
int CXBFont_Begin(CXBFont *self);
int CXBFont_End(CXBFont *self);
int Font_GetTextExtent(CXBFont *font, const wchar16 *text, float *width, float *height, int firstLineOnly);
void Font_DrawText(CXBFont *font, float x, float y, unsigned color, const wchar16 *text, int flags, float maxWidth);
#endif
