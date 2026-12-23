#ifndef VGUI_BUTTON_C2_H
#define VGUI_BUTTON_C2_H
/* vgui_button_c2.h: vgui::Button, vgui::LineBorder (vgui_button_c2.c) */
GLOBAL(void *, Button_vtbl[]);                   /* 365A04 */
Button *Button_Construct(void *mem, const char *text, int x, int y, int wide, int tall);
LineBorder *LineBorder_Construct(void *mem, int colorVtbl, int colorRGBA, int colorScheme);
#endif
