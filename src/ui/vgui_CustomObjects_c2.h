#ifndef VGUI_CUSTOMOBJECTS_C2_H
#define VGUI_CUSTOMOBJECTS_C2_H
/* vgui_CustomObjects_c2.h: Valve's own VGUI controls (hlsdk cl_dll/vgui_CustomObjects.cpp, vgui_int.h) */
#include "vgui_c2.h"
#include "vgui_button_c2.h"
GLOBAL(void *, CommandButton_vtbl[]);            /* 364730 */
GLOBAL(void *, ColorButton_vtbl[]);              /* 364148 */
GLOBAL(void *, ImageButton_vtbl[]);              /* 3643B0: the same for ImageButton and DropDownButton */
GLOBAL(void *, CImageLabel_vtbl[]);              /* 364998 */
#define NO_KEY (-1)                              /* m_cBoundKey: show the text as it is */
CommandButton *CommandButton_Construct(void *mem, const char *text, int x, int y, int wide, int tall, int bNoHighlight, int bFlat);
void CommandButton_RecalculateText(CommandButton *self);
BitmapTGA *LoadTGAForRes(const char *pImageName);
CImageLabel *CImageLabel_Construct(void *mem, const char *pImageName, int x, int y);
CImageLabel *CImageLabel_Construct_Size(void *mem, const char *pImageName, int x, int y, int wide, int tall);
static inline CImageLabel *newImageLabel(const char *name, int x, int y) { void *mem = malloc(sizeof(CImageLabel)); return mem ? CImageLabel_Construct(mem, name, x, y) : NULL; }
static inline CImageLabel *newImageLabel_Size(const char *name, int x, int y, int wide, int tall) { void *mem = malloc(sizeof(CImageLabel)); return mem ? CImageLabel_Construct_Size(mem, name, x, y, wide, tall) : NULL; }
static inline void ColorButton_init(ColorButton *self)
{
    self->ArmedColor = self->UnArmedColor = self->ArmedBorderColor = self->UnArmedBorderColor = NULL;
}
static inline Color *newColor(int r, int g, int b, int a)
{
    Color *color = malloc(sizeof(Color));

    if (color) {
        color->vtbl = Color_vtbl;
        Color_setCopy(color, (int)(r | g << 8 | b << 16 | (unsigned)a << 24), sc_user);
    }
    return color;
}
#endif
