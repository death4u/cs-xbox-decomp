#ifndef VGUI_C2_H
#define VGUI_C2_H
/* vgui_c2.h - VGUI, Valve's GUI library, as linked into the Xbox game.  Class layouts and the virtual calls (V_Class_method) come from
 * classes_c2.h; names are those of hlsdk/utils/vgui/include.  A method Class_method is the C++ method vgui::Class::method; of overloaded
 * ones the variants are called _RGBA, _Scheme, _Color, _Font, _At (with a position), _Len (with a buffer length). */
#include "cbase_c2.h"
enum { MOUSE_LEFT, MOUSE_RIGHT, MOUSE_MIDDLE, MOUSE_LAST };
enum {
    KEY_0, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9, KEY_A, KEY_B,
    KEY_C, KEY_D, KEY_E, KEY_F, KEY_G, KEY_H, KEY_I, KEY_J, KEY_K, KEY_L, KEY_M, KEY_N,
    KEY_O, KEY_P, KEY_Q, KEY_R, KEY_S, KEY_T, KEY_U, KEY_V, KEY_W, KEY_X, KEY_Y, KEY_Z,
    KEY_PAD_0, KEY_PAD_1, KEY_PAD_2, KEY_PAD_3, KEY_PAD_4, KEY_PAD_5, KEY_PAD_6, KEY_PAD_7, KEY_PAD_8, KEY_PAD_9, KEY_PAD_DIVIDE, KEY_PAD_MULTIPLY,
    KEY_PAD_MINUS, KEY_PAD_PLUS, KEY_PAD_ENTER, KEY_PAD_DECIMAL, KEY_LBRACKET, KEY_RBRACKET, KEY_SEMICOLON, KEY_APOSTROPHE, KEY_BACKQUOTE, KEY_COMMA, KEY_PERIOD, KEY_SLASH,
    KEY_BACKSLASH, KEY_MINUS, KEY_EQUAL, KEY_ENTER, KEY_SPACE, KEY_BACKSPACE, KEY_TAB, KEY_CAPSLOCK, KEY_NUMLOCK, KEY_ESCAPE, KEY_SCROLLLOCK, KEY_INSERT,
    KEY_DELETE, KEY_HOME, KEY_END, KEY_PAGEUP, KEY_PAGEDOWN, KEY_BREAK, KEY_LSHIFT, KEY_RSHIFT, KEY_LALT, KEY_RALT, KEY_LCONTROL, KEY_RCONTROL,
    KEY_LWIN, KEY_RWIN, KEY_APP, KEY_UP, KEY_LEFT, KEY_DOWN, KEY_RIGHT, KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5,
    KEY_F6, KEY_F7, KEY_F8, KEY_F9, KEY_F10, KEY_F11, KEY_F12, KEY_LAST
};
_Static_assert(KEY_TAB == 66 && KEY_LAST == 103, "key codes");
enum { sc_user, sc_black, sc_white, sc_primary1, sc_primary2, sc_primary3, sc_secondary1, sc_secondary2, sc_secondary3, sc_last };
enum { sf_user, sf_primary1, sf_primary2, sf_primary3, sf_secondary1, sf_last };
enum { scu_user, scu_none, scu_arrow, scu_last = 14 };
enum { a_northwest, a_north, a_northeast, a_west, a_center, a_east, a_southwest, a_south, a_southeast };
enum { dc_user, dc_none, dc_arrow, dc_last = 14 };
_Static_assert(sizeof(Panel) == 0xBC && sizeof(Color) == 12 && sizeof(ImagePanel) == 0xC0 && sizeof(Label) == 0xD0 && sizeof(TextEntry) == 0xF4 && sizeof(TextImage) == 0x48, "vgui classes");
GLOBAL(App *, App_instance);                 /* 552740 */
GLOBAL(void *, Panel_vtbl[]);                /* 3441E4 */
GLOBAL(void *, ImagePanel_vtbl[]);           /* 34443C */
GLOBAL(void *, Label_vtbl[]);                /* 344C4C */
GLOBAL(void *, Color_vtbl[]);                /* 344C2C */
GLOBAL(void *, Image_vtbl[]);                /* 344644 */
GLOBAL(void *, BitmapTGA_vtbl[]);            /* 343BD4 */
GLOBAL(void *, TextImage_vtbl[]);            /* 3451CC */
GLOBAL(void *, Font_vtbl[]);                 /* 344720 */
GLOBAL(void *, TreeFolder_vtbl[]);           /* 3447E4 */
GLOBAL(void *, FlowLayout_vtbl[]);           /* 345250 */
GLOBAL(char, Panel_typeInfo[]);              /* 3A43A0: for dynamic_cast */
GLOBAL(char, TreeFolder_typeInfo[]);         /* 3A4640 */
GLOBAL(Dar, g_FontPlatDar);                  /* 5620A8: the fonts made so far */
/* Color by value, as the arguments of a call */
#define COLOR_SCHEME(sc) (int)Color_vtbl, 0, sc
#define COLOR_RGBA(r, g, b, a) (int)Color_vtbl, (byte)(r) | (byte)(g) << 8 | (byte)(b) << 16 | (unsigned)(byte)(a) << 24, sc_user
typedef struct { void **vtbl; int _hgap; } FlowLayout;
Panel *Panel_Construct(void *self, int x, int y, int wide, int tall);
void Panel_init(Panel *self, int x, int y, int wide, int tall);
void Panel_repaint(Panel *self);
void Panel_addInputSignal(Panel *self, InputSignal *s);
void Panel_addFocusChangeSignal(Panel *self, FocusChangeSignal *s);
Panel *Panel_createPropertyPanel(Panel *self);
void Font_init(Font *self, const char *name, void *pFileData, int fileDataLen, int tall, int wide, float rotation, int weight, int italic, int underline, int strikeout, int symbol);
Scheme *Scheme_Construct(Scheme *self);
Cursor *Cursor_Construct(Cursor *self, int dc);
void Bitmap_setRGBA(Bitmap *self, int x, int y, int r, int g, int b, int a);
TextImage *TextImage_Construct(TextImage *self, const char *text);
void TextEntry_setText(TextEntry *self, const char *text, int textLen);
TextEntry *TextEntry_Construct(TextEntry *self, const char *text, int x, int y, int wide, int tall);
void TreeFolder_init(TreeFolder *self, const char *name);
void Label_init(Label *self, int textBufferLen, const char *text, int textFitted);
void Color_getColor_RGBA(Color *self, int *r, int *g, int *b, int *a);
void *RTDynamicCast(void *object, int vfDelta, void *srcType, void *targetType, int isReference);
void Dar_ensureCapacity(void *self, int wantedCapacity);
void Dar_insertElementAt(void *self, void *elem, int index);
void Dar_removeElement(void *self, void *elem);
void Dar_putElement(void *self, void *elem);
void DarChar_ensureCapacity(DarChar *self, int wantedCapacity);
/* Dar<T>, inlined parts */
static inline void Dar_init(Dar *self) { self->_count = 0; self->_capacity = 0; self->_data = NULL; Dar_ensureCapacity(self, 4); }
static inline void *Dar_get(const Dar *self, int index) { return index < 0 || index >= self->_count ? NULL : self->_data[index]; }
static inline int Dar_hasElement(const Dar *self, const void *elem) { int i; for (i = 0; i < self->_count; i++) if (self->_data[i] == elem) return TRUE; return FALSE; }
static inline void Dar_addElement(Dar *self, void *elem)
{
    Dar_ensureCapacity(self, self->_count + 1);
    self->_data[self->_count] = elem;
    self->_count++;
}
static inline void Dar_putElement_(Dar *self, void *elem) { if (!Dar_hasElement(self, elem)) Dar_addElement(self, elem); }
static inline void Color_setCopy(Color *self, int rgba, int schemeColor)
{
    self->_color[0] = rgba; self->_color[1] = rgba >> 8; self->_color[2] = rgba >> 16; self->_color[3] = rgba >> 24;
    self->_schemeColor = schemeColor;
}
static inline void Color_Construct(Color *self, int schemeColor) { self->vtbl = Color_vtbl; Color_setCopy(self, 0, schemeColor); }
static inline void Color_get(const Color *self, Color *result) { int i; for (i = 0; i < 4; i++) result->_color[i] = self->_color[i]; result->_schemeColor = self->_schemeColor; }
static inline void Image_ConstructBase(Image *self)
{
    self->_panel = NULL;
    self->_pos[0] = self->_pos[1] = self->_size[0] = self->_size[1] = 0;
    self->_color.vtbl = Color_vtbl;
    Color_setCopy(&self->_color, 0x00FFFFFF, sc_user);
}
static inline Label *newLabel(const char *text, int textBufferLen)
{
    Label *label = malloc(sizeof(Label));
    if (!label) return NULL;
    Panel_Construct(label, 0, 0, 10, 10);
    label->vtbl = Label_vtbl;
    Label_init(label, textBufferLen, text, TRUE);
    return label;
}
static inline TreeFolder *newTreeFolder(const char *name)
{
    TreeFolder *folder = malloc(sizeof(TreeFolder));
    if (!folder) return NULL;
    Panel_Construct(folder, 0, 0, 500, 500);
    folder->vtbl = TreeFolder_vtbl;
    TreeFolder_init(folder, name);
    return folder;
}
static inline TreeFolder *asTreeFolder(void *panel) { return RTDynamicCast(panel, 0, Panel_typeInfo, TreeFolder_typeInfo, FALSE); }
/* a copy of a text; NULL for an empty one */
static inline char *vgui_strdup(const char *text)
{
    unsigned length;
    char *copy;
    if (!text) return NULL;
    length = strlen_(text);
    if (!length) return NULL;
    copy = malloc(length + 1);
    if (copy) memcpy(copy, text, length + 1);
    return copy;
}
static inline int Font_getCharWide(Font *font, char ch)
{
    int a, b, c;
    V_Font_getCharABCwide(font, ch, &a, &b, &c);
    return a + b + c;
}
#endif
