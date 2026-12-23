#ifndef LIVE_SKIN_C2_H
#define LIVE_SKIN_C2_H
/* live_skin_c2.h - the drawing plug-in for UIX, the ready-made screens of Xbox Live (sign-in, friends): draws their texts, lists and
 * pictures with the font of the menus.  UIX calls it through LiveFontPlugin_vtbl (33E868). */
#include "../cl_dll/world_mesh_c2.h"
#ifndef UI_WCHAR16
#define UI_WCHAR16
typedef unsigned short wchar16;
#endif
unsigned wcslen(const wchar16 *text);
wchar16 *wcscpy(wchar16 *to, const wchar16 *from);
enum { LIVE_E_NOTIMPL = 0x80004001, LIVE_E_FAIL_ = 0x80004005, LIVE_E_INVALIDARG = 0x80070057, LIVE_S_FALSE = 1 };

/* where and how something is drawn: from the skin file of UIX */
typedef struct {
    short x, y; unsigned short width, height;
    int picture;                          /* 08: -1: none */
    unsigned color;                       /* 0C: of the surface without a picture */
    unsigned textColor, focusColor;       /* 10 */
    int m_x18;
    unsigned short fontSize;              /* 1C */
    int rows;                             /* 20: of a list */
} LiveStyle;
/* a picture inside a text, as UIX asks for it; and as it is kept */
enum { LIVEICON_INLINE = 1, LIVEICON_RIGHT = 2 };
typedef struct { int picture, position, place; } LiveIconRequest;
typedef struct { D3DResource *texture; float width, height; int position, place; } LiveIcon;
/* CXBFont of the Xbox samples */
typedef struct { float height, topPadding, bottomPadding, lineHeight, scaleX, scaleY; } LiveGameFont;
enum { LIVEFONT_TRUNCATED = 8 };
int Font_GetTextExtent(LiveGameFont *font, const wchar16 *text, float *width, float *height, int firstLineOnly);
void Font_DrawText(LiveGameFont *font, float x, float y, unsigned color, const wchar16 *text, int flags, float maxWidth);

/* the things on a screen: a text, a list of texts, a picture */
typedef struct LiveVisual_s LiveVisual;
typedef struct LiveSkin_s LiveSkin;
typedef struct {
    int (THISCALL *Init)(LiveVisual *);
    void (THISCALL *Free)(LiveVisual *);
    int (THISCALL *Key)(LiveVisual *, int key);
    int (THISCALL *GetValue)(LiveVisual *, unsigned item, int property, unsigned *value);
    int (THISCALL *SetValue)(LiveVisual *, unsigned item, int property, unsigned value);
    int (THISCALL *RemoveItems)(LiveVisual *, int resetSelection);
    int (THISCALL *InsertItem)(LiveVisual *, unsigned index, unsigned *inserted);
    int (THISCALL *Render)(LiveVisual *, float x, float y, int selected);
    int (THISCALL *SetText)(LiveVisual *, unsigned item, const wchar16 *text, unsigned iconCount, const LiveIconRequest *icons);
} LiveVisualVtbl;
enum { LIVEVISUAL_TEXT = 1, LIVEVISUAL_LIST, LIVEVISUAL_PICTURE };
enum { LIVEPROPERTY_SELECTED, LIVEPROPERTY_FOCUS, LIVEPROPERTY_WRAP };
#define LIVEVISUAL_FIELDS const LiveVisualVtbl *vtbl; int kind, m_x8; LiveSkin *skin; const LiveStyle *style; short id, variant; int group;      /* to 1C */
struct LiveVisual_s { LIVEVISUAL_FIELDS };
typedef struct {
    LIVEVISUAL_FIELDS
    unsigned focus;                       /* 1C */
    int wrap;                             /* 20 */
    LiveIcon *icons;                      /* 24 */
    unsigned iconCount;                   /* 28 */
    wchar16 *text;                        /* 2C */
} LiveText;
enum { LIVELIST_MAX = 100, LIVELIST_DEFAULT_ROWS = 5 };
typedef struct {
    LIVEVISUAL_FIELDS
    unsigned selected, first, rows;       /* 1C: first: the row at the top */
    LiveText *items[LIVELIST_MAX];        /* 28 */
    unsigned count;                       /* 1B8 */
} LiveList;
typedef struct { LIVEVISUAL_FIELDS D3DResource *texture; } LivePicture;
_Static_assert(sizeof(LiveText) == 0x30 && sizeof(LiveList) == 0x1BC && sizeof(LivePicture) == 0x20, "LiveVisual");
GLOBAL(const LiveVisualVtbl, LiveText_vtbl);         /* 33E820 */
GLOBAL(const LiveVisualVtbl, LiveVisual_vtbl);       /* 33E844: the base class */
GLOBAL(const LiveVisualVtbl, LivePicture_vtbl);      /* 33E8A0 */
GLOBAL(const LiveVisualVtbl, LiveList_vtbl);         /* 33E8C4 */
GLOBAL(const void *const, LiveFontPlugin_vtbl[]);    /* 33E868 */

/* the plug-in itself; LiveFontPlugin of live_engine_c2.c */
enum { LIVESKIN_VISUALS = 100 };
typedef struct { D3DResource *texture; unsigned width, height; } LiveSkinPicture;
struct LiveSkin_s {
    const void *vtbl;
    int references;
    LiveVisual *visuals[LIVESKIN_VISUALS];           /* 008 */
    LiveGameFont *font;                   /* 198 */
    void *uix;                            /* 19C: where the skin file is read */
    LiveSkinPicture up, down, selection;  /* 1A0 */
};
_Static_assert(sizeof(LiveSkin) == 0x1C4, "LiveSkin");
enum { LIVEPICTURE_UP = 20, LIVEPICTURE_DOWN, LIVEPICTURE_SELECTION };

/* external: UIX, Direct3D, the C library */
int UIXSkin_GetStyle(void *uix, short id, short variant, const LiveStyle **style);
int UIXSkin_GetPicture(void *uix, short id, int picture, D3DResource **texture);
int UIXSkin_GetIcon(void *uix, int picture, D3DResource **texture);
int UIX_FindLineBreak(void *uix, const wchar16 *text, int *length);
typedef struct { int format, type, usage, size, multiSample; unsigned width, height; } D3DSurfaceDesc;
void D3DTexture_GetLevelDesc(D3DResource *texture, int level, D3DSurfaceDesc *desc);
void OutputDebugStringA(const char *text);
int lstrlenW(const wchar16 *text);
double ceil(double x); double floor(double x);

void LiveSkin_DrawPicture(D3DResource *texture, float x, float y, float width, float height);
void LiveText_WrapLines(LiveText *self);
int LiveList_RemoveAll(LiveList *self);
#endif
