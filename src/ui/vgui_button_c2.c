/* vgui_button_c2.c: vgui::Button with its default controller, vgui::LineBorder, the insets of vgui::Border, vgui::BorderLayout */
#include "vgui_c2.h"
#include "vgui_button_c2.h"
GLOBAL(void *, InputSignal_vtbl[]);              /* 3449F4: abstract */
GLOBAL(void *, DefaultButtonController_vtbl[]);  /* 3659F4 */
GLOBAL(void *, DefaultButtonController_input_vtbl[]);    /* 3659C4 */
GLOBAL(void *, LineBorder_vtbl[]);               /* 365C9C */
GLOBAL(void *, BorderLayoutInfo_vtbl[]);         /* 365C94 */
GLOBAL(char, LayoutInfo_typeInfo[]);             /* 3A533C */
GLOBAL(char, BorderLayoutInfo_typeInfo[]);       /* 3A5318 */
Panel *Label_createPropertyPanel(Label *self);
/* the controller of a button; it is an InputSignal as well */
typedef struct { void **vtbl; void **input_vtbl; Button *_button; } DefaultButtonController;
typedef struct { void **vtbl; Button *_button; } DefaultButtonController_Input;      /* the second base class, + 4 */

/* 1FDC10: DefaultButtonController_addSignals */
void DefaultButtonController_addSignals(DefaultButtonController *self, Button *button) { V_Panel_addInputSignal(button, self ? &self->input_vtbl : NULL); }

/* 1FDC30: DefaultButtonController_removeSignals */
void DefaultButtonController_removeSignals(DefaultButtonController *self, Button *button) { V_Panel_removeInputSignal(button, self ? &self->input_vtbl : NULL); }

/* 1FDC50: DefaultButtonController_mousePressed */
void DefaultButtonController_mousePressed(DefaultButtonController_Input *self, int code, Panel *panel)
{
    if (!V_Panel_isEnabled(self->_button) || !V_Button_isMouseClickEnabled(self->_button, code))
        return;
    V_Button_setSelected(self->_button, TRUE);
    V_Panel_repaint(self->_button);
}

/* 1FDC90: DefaultButtonController_mouseReleased */
void DefaultButtonController_mouseReleased(DefaultButtonController_Input *self, int code, Panel *panel)
{
    if (!V_Panel_isEnabled(self->_button) || !V_Button_isMouseClickEnabled(self->_button, code))
        return;
    V_Button_setSelected(self->_button, FALSE);
    V_Button_fireActionSignal(self->_button);
    V_Panel_repaint(self->_button);
}

/* 1FDCE0: Button_init */
void Button_init(Button *self)
{
    DefaultButtonController *controller;

    self->_armed = FALSE;
    self->_selected = FALSE;
    self->_buttonBorderEnabled = TRUE;
    self->_mouseClickMask = 0;
    self->_buttonController = NULL;
    self->_buttonGroup = NULL;
    V_Button_setMouseClickEnabled(self, MOUSE_LEFT, TRUE);
    controller = malloc(sizeof(DefaultButtonController));
    if (controller) {
        controller->vtbl = DefaultButtonController_vtbl;
        controller->input_vtbl = DefaultButtonController_input_vtbl;
        controller->_button = self;
    }
    V_Button_setButtonController(self, controller);
}

/* 1FDD60: Button_Construct */
Button *Button_Construct(void *mem, const char *text, int x, int y, int wide, int tall)
{
    Button *self = mem;

    Panel_Construct(self, x, y, wide, tall);
    self->vtbl = Label_vtbl;
    Label_init((Label *)self, strlen_(text) + 1, text, FALSE);
    self->vtbl = Button_vtbl;
    Dar_init(&self->_actionSignalDar);
    Button_init(self);
    return self;
}

/* 1FDDD0: Button_setButtonBorderEnabled */
void Button_setButtonBorderEnabled(Button *self, int state)
{
    self->_buttonBorderEnabled = state;
    V_Panel_repaint(self);
}

/* 1FDDF0: Button_setSelected */
void Button_setSelected(Button *self, int state)
{
    if (self->_buttonGroup)
        V_ButtonGroup_setSelected(self->_buttonGroup, self);
    else
        V_Button_setSelectedDirect(self, state);
}

/* 1FDE10: Button_setSelectedDirect */
void Button_setSelectedDirect(Button *self, int state)
{
    self->_selected = state;
    V_Panel_repaint(self);
}

/* 1FDE30: Button_setArmed */
void Button_setArmed(Button *self, int state)
{
    self->_armed = state;
    V_Panel_repaint(self);
}

/* 1FDE50: Button_isArmed */
byte Button_isArmed(Button *self) { return self->_armed; }

/* 1FDE60: Button_doClick */
void Button_doClick(Button *self)
{
    V_Button_setSelected(self, TRUE);
    V_Button_fireActionSignal(self);
    V_Button_setSelected(self, FALSE);
}

/* 1FDE90: Button_isSelected */
byte Button_isSelected(Button *self) { return self->_selected; }

/* 1FDEA0: Button_paintBackground */
void Button_paintBackground(Button *self)
{
    int wide, tall;

    V_Panel_getPaintSize(self, &wide, &tall);
    if (V_Button_isSelected(self)) {
        V_Panel_drawSetColor_Scheme(self, sc_secondary2);
        V_Panel_drawFilledRect(self, 0, 0, wide, tall);
    } else {
        V_Panel_drawSetColor_Scheme(self, sc_secondary3);
        V_Panel_drawFilledRect(self, 0, 0, wide, tall);
        if (self->_buttonBorderEnabled) {
            V_Panel_drawSetColor_Scheme(self, sc_secondary1);        /* the outer line */
            V_Panel_drawFilledRect(self, 0, 0, self->_size[0] - 1, 1);
            V_Panel_drawFilledRect(self, 2, self->_size[1] - 2, self->_size[0] - 1, self->_size[1] - 1);
            V_Panel_drawFilledRect(self, 0, 1, 1, self->_size[1] - 1);
            V_Panel_drawFilledRect(self, self->_size[0] - 2, 2, self->_size[0] - 1, self->_size[1] - 2);
            V_Panel_drawSetColor_Scheme(self, sc_white);             /* and the light one */
            V_Panel_drawFilledRect(self, 1, 1, self->_size[0] - 2, 2);
            V_Panel_drawFilledRect(self, 1, self->_size[1] - 1, self->_size[0], self->_size[1]);
            V_Panel_drawFilledRect(self, 1, 2, 2, self->_size[1] - 2);
            V_Panel_drawFilledRect(self, self->_size[0] - 1, 1, self->_size[0], self->_size[1] - 1);
        }
    }
    if (V_Button_isArmed(self)) {
        V_Panel_drawSetColor_Scheme(self, sc_white);
        V_Panel_drawFilledRect(self, 0, 0, wide, 2);
        V_Panel_drawFilledRect(self, 0, 2, 2, tall);
        V_Panel_drawSetColor_Scheme(self, sc_secondary2);
        V_Panel_drawFilledRect(self, 2, tall - 2, wide, tall);
        V_Panel_drawFilledRect(self, wide - 2, 2, wide, tall - 1);
        V_Panel_drawSetColor_Scheme(self, sc_secondary1);
        V_Panel_drawFilledRect(self, 1, tall - 1, wide, tall);
        V_Panel_drawFilledRect(self, wide - 1, 1, wide, tall - 1);
    }
}

/* 1FE0D0: Button_setButtonGroup */
void Button_setButtonGroup(Button *self, ButtonGroup *buttonGroup)
{
    self->_buttonGroup = buttonGroup;
    if (buttonGroup)
        V_ButtonGroup_addButton(buttonGroup, self);
}

/* 1FE0F0: Button_setMouseClickEnabled */
void Button_setMouseClickEnabled(Button *self, int code, int state)
{
    if (state)
        self->_mouseClickMask |= 1 << (code + 1);
    else
        self->_mouseClickMask &= ~(1 << (code + 1));
}

/* 1FE130: Button_isMouseClickEnabled */
byte Button_isMouseClickEnabled(Button *self, int code) { return (self->_mouseClickMask & 1 << (code + 1)) != 0; }

/* 1FE150: Button_addActionSignal */
void Button_addActionSignal(Button *self, ActionSignal *s)
{
    if (s)
        Dar_putElement(&self->_actionSignalDar, s);
}

/* 1FE170: Button_fireActionSignal */
void Button_fireActionSignal(Button *self)
{
    int i;

    for (i = 0; i < self->_actionSignalDar._count; i++)
        V_ActionSignal_actionPerformed((ActionSignal *)Dar_get(&self->_actionSignalDar, i), self);
}

/* 1FE1B0: Button_setButtonController */
void Button_setButtonController(Button *self, ButtonController *buttonController)
{
    if (self->_buttonController)
        V_ButtonController_removeSignals(self->_buttonController, self);
    self->_buttonController = buttonController;
    V_ButtonController_addSignals(buttonController, self);
}

/* 1FE1E0: Button_createPropertyPanel */
Panel *Button_createPropertyPanel(Button *self)
{
    Panel *properties = Label_createPropertyPanel((Label *)self);
    TreeFolder *folder = newTreeFolder("Button");

    V_Panel_addChild(properties, folder);
    V_Panel_addChild(folder, newLabel("setSelected", 12));
    V_Panel_addChild(folder, newLabel("setArmed", 9));
    return properties;
}

/* ---- BorderLayout ---- */
enum { bl_center, bl_north, bl_south, bl_east, bl_west };
typedef struct { void **vtbl; int _alignment; } BorderLayoutInfo;
typedef struct { void **vtbl; int _inset; } BorderLayout;

/* 1FE320: BorderLayout_createLayoutInfo */
BorderLayoutInfo *BorderLayout_createLayoutInfo(BorderLayout *self, int alignment)
{
    BorderLayoutInfo *info = malloc(sizeof(BorderLayoutInfo));

    if (info) {
        info->vtbl = BorderLayoutInfo_vtbl;
        info->_alignment = alignment;
    }
    return info;
}

static inline BorderLayoutInfo *asBorderLayoutInfo(void *info) { return RTDynamicCast(info, 0, LayoutInfo_typeInfo, BorderLayoutInfo_typeInfo, FALSE); }

/* 1FE350: BorderLayout_performLayout */
void BorderLayout_performLayout(BorderLayout *self, Panel *panel)
{
    int wide, tall, i, left, top, right, bottom;
    int north = 0, south = 0, east = 0, west = 0;

    V_Panel_getSize(panel, &wide, &tall);
    for (i = 0; i < V_Panel_getChildCount(panel); i++) {
        BorderLayoutInfo *info = asBorderLayoutInfo(V_Panel_getLayoutInfo((Panel *)V_Panel_getChild(panel, i)));
        Panel *child;

        if (!info)
            continue;
        child = V_Panel_getChild(panel, i);
        switch (info->_alignment) {
        case bl_north:
            if (V_Panel_getTall(child) > north)
                north = V_Panel_getTall(child);
            break;
        case bl_south:
            if (V_Panel_getTall(child) > south)
                south = V_Panel_getTall(child);
            break;
        case bl_west:
            if (V_Panel_getWide(child) > west)
                west = V_Panel_getWide(child);
            break;
        case bl_east:
            if (V_Panel_getTall(child) > east)       /* sic: compares the height */
                east = V_Panel_getWide(child);
            break;
        }
    }
    left = self->_inset + west;
    top = self->_inset + north;
    right = wide - self->_inset - east;
    bottom = tall - self->_inset - south;
    for (i = 0; i < V_Panel_getChildCount(panel); i++) {
        BorderLayoutInfo *info = asBorderLayoutInfo(V_Panel_getLayoutInfo((Panel *)V_Panel_getChild(panel, i)));
        int alignment;
        Panel *child;

        if (!info)
            continue;
        alignment = info->_alignment;
        child = V_Panel_getChild(panel, i);
        switch (alignment) {
        case bl_center:
            V_Panel_setBounds(child, left, top, right - left, bottom - top);
            break;
        case bl_north:
            V_Panel_setBounds(child, 0, 0, wide, top);
            break;
        case bl_south:
            V_Panel_setBounds(child, 0, bottom, wide, tall - bottom);
            break;
        case bl_east:
            V_Panel_setBounds(child, right, top, wide - right, bottom - top);
            break;
        case bl_west:
            V_Panel_setBounds(child, 0, top, left, bottom - top);
            break;
        }
    }
}

/* ---- borders ---- */
/* 1FE5D0: LineBorder_Construct */
LineBorder *LineBorder_Construct(void *mem, int colorVtbl, int colorRGBA, int colorScheme)
{
    LineBorder *self = mem;

    Image_ConstructBase((Image *)self);
    self->_inset[0] = self->_inset[1] = self->_inset[2] = self->_inset[3] = 0;
    self->_borderPanel = NULL;
    self->vtbl = LineBorder_vtbl;
    Color_Construct(&self->_lineColor, sc_user);
    V_Border_setInset(self, 1, 1, 1, 1);
    Color_setCopy(&self->_lineColor, colorRGBA, colorScheme);
    return self;
}

/* 1FE670: LineBorder_init */
void LineBorder_init(LineBorder *self, int thickness, int colorVtbl, int colorRGBA, int colorScheme)
{
    V_Border_setInset(self, thickness, thickness, thickness, thickness);
    Color_setCopy(&self->_lineColor, colorRGBA, colorScheme);
}

/* 1FE6B0: LineBorder_paint */
void LineBorder_paint(LineBorder *self, Panel *panel)
{
    int wide, tall, r, g, b, a;

    V_Panel_getSize(panel, &wide, &tall);
    V_Color_getColor_RGBA(&self->_lineColor, &r, &g, &b, &a);
    V_Image_drawSetColor_RGBA(self, r, g, b, a);
    V_Image_drawFilledRect(self, 0, 0, wide, self->_inset[1]);
    V_Image_drawFilledRect(self, 0, tall - self->_inset[3], wide, tall);
    V_Image_drawFilledRect(self, 0, self->_inset[1], self->_inset[0], tall - self->_inset[3]);
    V_Image_drawFilledRect(self, wide - self->_inset[2], self->_inset[1], wide, tall - self->_inset[3]);
}

/* 1FE770: Border_setInset */
void Border_setInset(Border *self, int left, int top, int right, int bottom)
{
    self->_inset[0] = left;
    self->_inset[1] = top;
    self->_inset[2] = right;
    self->_inset[3] = bottom;
}

/* 1FE790: Border_getInset */
void Border_getInset(Border *self, int *left, int *top, int *right, int *bottom)
{
    *left = self->_inset[0];
    *top = self->_inset[1];
    *right = self->_inset[2];
    *bottom = self->_inset[3];
}

/* 1FE7C0: Border_drawFilledRect - the coordinates are those of the whole panel, not of the part inside the border */
void Border_drawFilledRect(Border *self, int x0, int y0, int x1, int y1)
{
    int dx = self->_pos[0] - self->_inset[0], dy = self->_pos[1] - self->_inset[1];

    V_Panel_drawFilledRect(self->_panel, x0 + dx, y0 + dy, x1 + dx, y1 + dy);
}
