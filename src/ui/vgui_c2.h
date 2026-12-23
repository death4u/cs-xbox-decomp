#ifndef VGUI_C2_H
#define VGUI_C2_H
/* vgui_c2.h - VGUI, Valve's GUI library, as linked into the Xbox game.  Class layouts and the virtual calls (V_Class_method) come from
 * classes_c2.h; names are those of hlsdk/utils/vgui/include.  A method Class_method is the C++ method vgui::Class::method; of overloaded
 * ones the variants are called _RGBA, _Scheme, _Color, _Font, _At (with a position), _Len (with a buffer length). */
#include "cbase_c2.h"
enum { MOUSE_LEFT, MOUSE_RIGHT, MOUSE_MIDDLE, MOUSE_LAST };
enum { KEY_TAB = 66, KEY_LSHIFT = 78, KEY_RSHIFT = 79 };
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
Panel *Panel_Construct(void *self, int x, int y, int wide, int tall);
void Panel_init(Panel *self, int x, int y, int wide, int tall);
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
#endif
