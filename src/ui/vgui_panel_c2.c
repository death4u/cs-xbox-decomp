/* vgui_panel_c2.c - vgui::Panel, the base of all widgets (decompiled from default.xbe) */
#include "vgui_c2.h"

/* 10A440: Panel_init */
void Panel_init(Panel *self, int x, int y, int wide, int tall)
{
    self->_pos[0] = x;
    self->_pos[1] = y;
    self->_size[0] = wide;
    self->_size[1] = tall;
    self->_loc[0] = self->_loc[1] = 0;
    self->_minimumSize[0] = self->_minimumSize[1] = 0;
    self->_parent = NULL;
    self->_surfaceBase = NULL;
    self->_cursor = NULL;
    self->_schemeCursor = scu_arrow;
    self->_visible = TRUE;
    self->_layout = NULL;
    self->_needsLayout = TRUE;
    self->_focusNavGroup = NULL;
    self->_border = NULL;
    self->_needsRepaint = FALSE;
    self->_enabled = TRUE;
    self->_buildGroup = NULL;
    self->_layoutInfo = NULL;
    self->_paintBorderEnabled = TRUE;
    self->_paintBackgroundEnabled = TRUE;
    self->_paintEnabled = TRUE;
    V_Panel_setFgColor_Scheme(self, sc_black);
    V_Panel_setBgColor_Scheme(self, sc_secondary3);
    V_Panel_setAutoFocusNavEnabled(self, TRUE);
}

/* 10A4E0: Panel_Construct */
Panel *Panel_Construct(void *memory, int x, int y, int wide, int tall)
{
    Panel *self = memory;
    self->vtbl = Panel_vtbl;
    Dar_init(&self->_childDar);
    Dar_init(&self->_inputSignalDar);
    Dar_init(&self->_repaintSignalDar);
    Dar_init(&self->_focusChangeSignalDar);
    Color_Construct(&self->_fgColor, sc_user);
    Color_Construct(&self->_bgColor, sc_user);
    Panel_init(self, x, y, wide, tall);
    return self;
}

/* 10BF40: Panel_setPos (also Image_setPos) */
void Panel_setPos(Panel *self, int x, int y) { self->_pos[0] = x; self->_pos[1] = y; }

/* 10BF60: Panel_getPos (also Image_getPos, Cursor_getHotspot) */
void Panel_getPos(Panel *self, int *x, int *y) { *x = self->_pos[0]; *y = self->_pos[1]; }

/* 10A5C0: Panel_setSize */
void Panel_setSize(Panel *self, int wide, int tall)
{
    self->_size[0] = wide < self->_minimumSize[0] ? self->_minimumSize[0] : wide;
    self->_size[1] = tall < self->_minimumSize[1] ? self->_minimumSize[1] : tall;
}

/* 10BF80: Panel_getSize (also Image_getSize) */
void Panel_getSize(Panel *self, int *wide, int *tall) { *wide = self->_size[0]; *tall = self->_size[1]; }

/* 10A5F0: Panel_setBounds */
void Panel_setBounds(Panel *self, int x, int y, int wide, int tall)
{
    V_Panel_setPos(self, x, y);
    V_Panel_setSize(self, wide, tall);
}

/* 10A620: Panel_getBounds */
void Panel_getBounds(Panel *self, int *x, int *y, int *wide, int *tall)
{
    *x = self->_pos[0];
    *y = self->_pos[1];
    *wide = self->_size[0];
    *tall = self->_size[1];
}

/* 10B9C0: Panel_getTall */
int Panel_getTall(Panel *self) { return self->_size[1]; }

/* 10A650: Panel_getParent */
Panel *Panel_getParent(Panel *self) { return self->_parent; }

/* 10A660: Panel_setVisible */
void Panel_setVisible(Panel *self, int state) { self->_visible = state; }

/* 10A670: Panel_isVisible */
byte Panel_isVisible(Panel *self) { return self->_visible; }

/* 10A680: Panel_isVisibleUp */
byte Panel_isVisibleUp(Panel *self)
{
    for (; self; self = V_Panel_getParent(self)) if (!self->_visible) return FALSE;
    return TRUE;
}

/* 10A6A0: Panel_repaint */
void Panel_repaint(Panel *self)
{
    int i;
    self->_needsRepaint = TRUE;
    if (self->_surfaceBase) {
        self->_surfaceBase->_needsSwap = TRUE;
        V_SurfaceBase_invalidate(self->_surfaceBase, self);
    }
    for (i = 0; i < self->_repaintSignalDar._count; i++) V_RepaintSignal_panelRepainted(Dar_get(&self->_repaintSignalDar, i), self);
}

/* 10A6F0: Panel_repaintAll */
void Panel_repaintAll(Panel *self) { V_Panel_repaint(V_SurfaceBase_getPanel(self->_surfaceBase)); }

/* 10AC80: Panel_getAbsExtents */
void Panel_getAbsExtents(Panel *self, int *x0, int *y0, int *x1, int *y1)
{
    *x0 = self->_loc[0];
    *y0 = self->_loc[1];
    *x1 = *x0 + self->_size[0];
    *y1 = *y0 + self->_size[1];
}

/* 10B670: Panel_getClipRect */
void Panel_getClipRect(Panel *self, int *x0, int *y0, int *x1, int *y1)
{
    *x0 = self->_clipRect[0];
    *y0 = self->_clipRect[1];
    *x1 = self->_clipRect[2];
    *y1 = self->_clipRect[3];
}

/* 10ACC0: Panel_setParent */
void Panel_setParent(Panel *self, Panel *newParent)
{
    if (self->_parent) V_Panel_removeChild(self->_parent, self);
    if (newParent) {
        self->_parent = newParent;
        Dar_putElement(&newParent->_childDar, self);
        V_Panel_setSurfaceBaseTraverse(self, self->_parent->_surfaceBase);
    }
}

/* 10AD00: Panel_addChild */
void Panel_addChild(Panel *self, Panel *child)
{
    if (child->_parent) V_Panel_removeChild(child->_parent, child);
    child->_parent = self;
    Dar_putElement_(&self->_childDar, child);
    V_Panel_setSurfaceBaseTraverse(child, self->_surfaceBase);
}

/* 10AD60: Panel_insertChildAt */
void Panel_insertChildAt(Panel *self, Panel *child, int index)
{
    if (Dar_hasElement(&self->_childDar, child)) return;
    if (child->_parent) V_Panel_removeChild(child->_parent, child);
    child->_parent = self;
    Dar_insertElementAt(&self->_childDar, child, index);
    V_Panel_setSurfaceBaseTraverse(child, self->_surfaceBase);
}

/* 10ADC0: Panel_removeChild */
void Panel_removeChild(Panel *self, Panel *child)
{
    child->_parent = NULL;
    child->_surfaceBase = NULL;
    Dar_removeElement(&self->_childDar, child);
}

/* 10AE20: Panel_wasMousePressed */
byte Panel_wasMousePressed(Panel *self, int code) { return V_App_wasMousePressed(V_Panel_getApp(self), code, self); }

/* 10AE40: Panel_wasMouseDoublePressed */
byte Panel_wasMouseDoublePressed(Panel *self, int code) { return V_App_wasMouseDoublePressed(V_Panel_getApp(self), code, self); }

/* 10AE60: Panel_isMouseDown */
byte Panel_isMouseDown(Panel *self, int code) { return V_App_isMouseDown(V_Panel_getApp(self), code, self); }

/* 10AE80: Panel_wasMouseReleased */
byte Panel_wasMouseReleased(Panel *self, int code) { return V_App_wasMouseReleased(V_Panel_getApp(self), code, self); }

/* 10AEA0: Panel_wasKeyPressed */
byte Panel_wasKeyPressed(Panel *self, int code) { return V_App_wasKeyPressed(V_Panel_getApp(self), code, self); }

/* 10AEC0: Panel_isKeyDown */
byte Panel_isKeyDown(Panel *self, int code) { return V_App_isKeyDown(V_Panel_getApp(self), code, self); }

/* 10AEE0: Panel_wasKeyTyped */
byte Panel_wasKeyTyped(Panel *self, int code) { return V_App_wasKeyTyped(V_Panel_getApp(self), code, self); }

/* 10AF00: Panel_wasKeyReleased */
byte Panel_wasKeyReleased(Panel *self, int code) { return V_App_wasKeyReleased(V_Panel_getApp(self), code, self); }

/* 10AF20: Panel_addInputSignal */
void Panel_addInputSignal(Panel *self, InputSignal *s) { Dar_putElement_(&self->_inputSignalDar, s); }

/* 10AF60: Panel_removeInputSignal */
void Panel_removeInputSignal(Panel *self, InputSignal *s) { Dar_removeElement(&self->_inputSignalDar, s); }

/* 10AF80: Panel_addRepaintSignal */
void Panel_addRepaintSignal(Panel *self, RepaintSignal *s) { Dar_putElement_(&self->_repaintSignalDar, s); }

/* 10AFC0: Panel_removeRepaintSignal */
void Panel_removeRepaintSignal(Panel *self, RepaintSignal *s) { Dar_removeElement(&self->_repaintSignalDar, s); }

/* 10B480: Panel_isWithin */
byte Panel_isWithin(Panel *self, int x, int y)
{
    V_Panel_screenToLocal(self, &x, &y);
    return x >= 0 && y >= 0 && x < self->_size[0] && y < self->_size[1];
}

/* 10B4C0: Panel_isWithinTraverse - the topmost panel at a point of the screen */
Panel *Panel_isWithinTraverse(Panel *self, int x, int y)
{
    int i;
    if (!self->_visible || !V_Panel_isWithin(self, x, y)) return NULL;
    for (i = self->_childDar._count - 1; i >= 0; i--) {
        Panel *panel = V_Panel_isWithinTraverse(Dar_get(&self->_childDar, i), x, y);
        if (panel) return panel;
    }
    return self;
}

/* 10B530: Panel_localToScreen */
void Panel_localToScreen(Panel *self, int *x, int *y) { *x += self->_loc[0]; *y += self->_loc[1]; }

/* 10B550: Panel_screenToLocal */
void Panel_screenToLocal(Panel *self, int *x, int *y) { *x -= self->_loc[0]; *y -= self->_loc[1]; }

/* 10B570: Panel_setCursor */
void Panel_setCursor(Panel *self, Cursor *cursor) { self->_cursor = cursor; self->_schemeCursor = scu_user; }

/* 10B590: Panel_setCursor_Scheme */
void Panel_setCursor_Scheme(Panel *self, int scu) { self->_schemeCursor = scu; self->_cursor = NULL; }

/* 10B5B0: Panel_getCursor */
Cursor *Panel_getCursor(Panel *self)
{
    if (V_App_getCursorOveride(V_Panel_getApp(self))) return V_App_getCursorOveride(V_Panel_getApp(self));
    if (self->_schemeCursor != scu_user) return V_Scheme_getCursor(V_App_getScheme(V_Panel_getApp(self)), self->_schemeCursor);
    return self->_cursor;
}

/* 10B610: Panel_setMinimumSize */
void Panel_setMinimumSize(Panel *self, int wide, int tall) { self->_minimumSize[0] = wide; self->_minimumSize[1] = tall; }

/* 10B860: Panel_getMinimumSize */
void Panel_getMinimumSize(Panel *self, int *wide, int *tall) { *wide = self->_minimumSize[0]; *tall = self->_minimumSize[1]; }

/* 10B630: Panel_requestFocus */
void Panel_requestFocus(Panel *self) { V_App_requestFocus(V_Panel_getApp(self), self); }

/* 10B650: Panel_hasFocus */
byte Panel_hasFocus(Panel *self) { return V_App_getFocus(V_Panel_getApp(self)) == self; }

/* 10B6A0: Panel_getChildCount */
int Panel_getChildCount(Panel *self) { return self->_childDar._count; }

/* 10B6B0: Panel_getChild */
Panel *Panel_getChild(Panel *self, int index) { return Dar_get(&self->_childDar, index); }

/* 10B6D0: Panel_setLayout */
void Panel_setLayout(Panel *self, Layout *layout)
{
    self->_layout = layout;
    V_Panel_invalidateLayout(self, FALSE);
}

/* 10B6F0: Panel_invalidateLayout */
void Panel_invalidateLayout(Panel *self, int layoutNow)
{
    self->_needsLayout = TRUE;
    if ((byte)layoutNow) V_Panel_internalPerformLayout(self);
}

/* 10B710: Panel_internalPerformLayout */
void Panel_internalPerformLayout(Panel *self)
{
    self->_needsLayout = FALSE;
    if (self->_layout) V_Layout_performLayout(self->_layout, self);
    else V_Panel_performLayout(self);
    V_Panel_repaint(self);
}

/* 10B740: Panel_setFocusNavGroup */
void Panel_setFocusNavGroup(Panel *self, FocusNavGroup *focusNavGroup)
{
    self->_focusNavGroup = focusNavGroup;
    if (focusNavGroup) V_FocusNavGroup_addPanel(focusNavGroup, self);
}

/* 10B760: Panel_requestFocusPrev */
void Panel_requestFocusPrev(Panel *self) { if (self->_focusNavGroup) V_FocusNavGroup_requestFocusPrev(self->_focusNavGroup); }

/* 10B770: Panel_requestFocusNext */
void Panel_requestFocusNext(Panel *self) { if (self->_focusNavGroup) V_FocusNavGroup_requestFocusNext(self->_focusNavGroup); }

/* 10B780: Panel_addFocusChangeSignal */
void Panel_addFocusChangeSignal(Panel *self, FocusChangeSignal *s) { Dar_putElement_(&self->_focusChangeSignalDar, s); }

/* 10B830: Panel_isAutoFocusNavEnabled */
byte Panel_isAutoFocusNavEnabled(Panel *self) { return self->_autoFocusNavEnabled; }

/* 10B840: Panel_setAutoFocusNavEnabled */
void Panel_setAutoFocusNavEnabled(Panel *self, int state) { self->_autoFocusNavEnabled = state; }

/* 10B850: Panel_setBorder */
void Panel_setBorder(Panel *self, Border *border) { self->_border = border; }

/* 10B880: Panel_setPaintBorderEnabled */
void Panel_setPaintBorderEnabled(Panel *self, int state) { self->_paintBorderEnabled = state; }

/* 10B890: Panel_setPaintBackgroundEnabled */
void Panel_setPaintBackgroundEnabled(Panel *self, int state) { self->_paintBackgroundEnabled = state; }

/* 10B8A0: Panel_setPaintEnabled */
void Panel_setPaintEnabled(Panel *self, int state) { self->_paintEnabled = state; }

/* 10B8B0: Panel_getInset */
void Panel_getInset(Panel *self, int *left, int *top, int *right, int *bottom)
{
    if (self->_border) V_Border_getInset(self->_border, left, top, right, bottom);
    else *left = *top = *right = *bottom = 0;
}

/* 10B8F0: Panel_getPaintSize */
void Panel_getPaintSize(Panel *self, int *wide, int *tall)
{
    int left, top, right, bottom;
    if (!self->_border) {
        *wide = self->_size[0];
        *tall = self->_size[1];
        return;
    }
    V_Border_getInset(self->_border, &left, &top, &right, &bottom);
    *wide = self->_size[0] - left - right;
    *tall = self->_size[1] - top - bottom;
}

/* 10B970: Panel_setPreferredSize */
void Panel_setPreferredSize(Panel *self, int wide, int tall) { self->_preferredSize[0] = wide; self->_preferredSize[1] = tall; }

/* 10B990: Panel_getPreferredSize */
void Panel_getPreferredSize(Panel *self, int *wide, int *tall) { *wide = self->_preferredSize[0]; *tall = self->_preferredSize[1]; }

/* 10B9B0: Panel_getSurfaceBase */
SurfaceBase *Panel_getSurfaceBase(Panel *self) { return self->_surfaceBase; }

/* 10B9D0: Panel_isEnabled */
byte Panel_isEnabled(Panel *self) { return self->_enabled; }

/* 10B9E0: Panel_setEnabled */
void Panel_setEnabled(Panel *self, int state) { self->_enabled = state; }

/* 10B9F0: Panel_setBuildGroup */
void Panel_setBuildGroup(Panel *self, BuildGroup *buildGroup, const char *panelPersistanceName)
{
    self->_buildGroup = buildGroup;
    V_BuildGroup_panelAdded(buildGroup, self, panelPersistanceName);
}

/* 10BA10: Panel_isBuildGroupEnabled */
byte Panel_isBuildGroupEnabled(Panel *self) { return self->_buildGroup ? V_BuildGroup_isEnabled(self->_buildGroup) : FALSE; }

/* 10BA30: Panel_removeAllChildren */
void Panel_removeAllChildren(Panel *self) { self->_childDar._count = 0; }

/* 10BA40: Panel_repaintParent */
void Panel_repaintParent(Panel *self) { if (self->_parent) V_Panel_repaint(self->_parent); }

/* 10BC60: Panel_getPersistanceText */
void Panel_getPersistanceText(Panel *self, char *buf, int bufLen)
{
    int x, y, wide, tall;
    V_Panel_getBounds(self, &x, &y, &wide, &tall);
    sprintf(buf, "->setBounds(%d,%d,%d,%d);\n", x, y, wide, tall);
}

/* 10C990: Panel_applyPersistanceText (an empty method with one argument; shared by many classes) */
void Panel_applyPersistanceText(Panel *self, const char *buf) { }

/* 10BCB0: Panel_setFgColor_Scheme */
void Panel_setFgColor_Scheme(Panel *self, int sc) { V_Color_setColor_Scheme(&self->_fgColor, sc); }

/* 10BCC0: Panel_setBgColor_Scheme */
void Panel_setBgColor_Scheme(Panel *self, int sc) { V_Color_setColor_Scheme(&self->_bgColor, sc); }

/* 10BCD0: Panel_setFgColor_RGBA */
void Panel_setFgColor_RGBA(Panel *self, int r, int g, int b, int a) { V_Color_setColor_RGBA(&self->_fgColor, r, g, b, a); }

/* 10BCE0: Panel_setBgColor_RGBA */
void Panel_setBgColor_RGBA(Panel *self, int r, int g, int b, int a) { V_Color_setColor_RGBA(&self->_bgColor, r, g, b, a); }

/* 10BCF0: Panel_getFgColor_RGBA */
void Panel_getFgColor_RGBA(Panel *self, int *r, int *g, int *b, int *a) { V_Color_getColor_RGBA(&self->_fgColor, r, g, b, a); }

/* 10BD00: Panel_getBgColor_RGBA */
void Panel_getBgColor_RGBA(Panel *self, int *r, int *g, int *b, int *a) { V_Color_getColor_RGBA(&self->_bgColor, r, g, b, a); }

/* 10BD80: Panel_setBgColor_Color (a Color by value) */
void Panel_setBgColor_Color(Panel *self, int vtbl, int rgba, int schemeColor) { Color_setCopy(&self->_bgColor, rgba, schemeColor); }

/* 10BDC0: Panel_setFgColor_Color */
void Panel_setFgColor_Color(Panel *self, int vtbl, int rgba, int schemeColor) { Color_setCopy(&self->_fgColor, rgba, schemeColor); }

/* 10BE00: Panel_getBgColor_Color */
void Panel_getBgColor_Color(Panel *self, Color *color) { Color_get(&self->_bgColor, color); }

/* 10BE40: Panel_getFgColor_Color */
void Panel_getFgColor_Color(Panel *self, Color *color) { Color_get(&self->_fgColor, color); }

/* 10BD10: Panel_setAsMouseCapture */
void Panel_setAsMouseCapture(Panel *self, int state) { V_App_setMouseCapture(V_Panel_getApp(self), (byte)state ? self : NULL); }

/* 10BD50: Panel_setAsMouseArena */
void Panel_setAsMouseArena(Panel *self, int state) { V_App_setMouseArena(V_Panel_getApp(self), self); }

/* 10BD70: Panel_getApp (also App_getInstance, SurfaceBase_getApp) */
App *Panel_getApp(Panel *self) { return App_instance; }

/* 10BE80: Panel_getVirtualSize */
void Panel_getVirtualSize(Panel *self, int *wide, int *tall) { V_Panel_getSize(self, wide, tall); }

/* 10BE90: Panel_setLayoutInfo */
void Panel_setLayoutInfo(Panel *self, LayoutInfo *layoutInfo) { self->_layoutInfo = layoutInfo; }

/* 10BEA0: Panel_getLayoutInfo */
LayoutInfo *Panel_getLayoutInfo(Panel *self) { return self->_layoutInfo; }

/* 10BEB0: Panel_isCursorNone */
byte Panel_isCursorNone(Panel *self)
{
    Cursor *cursor = V_Panel_getCursor(self);
    return !cursor || V_Cursor_getDefaultCursor(cursor) == dc_none;
}

/* 10A700: Panel_solveTraverse - places the panel and its children, laying them out again where needed */
void Panel_solveTraverse(Panel *self)
{
    int i;
    if (!self->_visible) return;
    V_Panel_solve(self);
    if (self->_needsLayout) V_Panel_internalPerformLayout(self);
    V_Panel_solve(self);
    for (i = 0; i < self->_childDar._count; i++) V_Panel_solveTraverse(Dar_get(&self->_childDar, i));
}

/* 10A810: Panel_paintTraverse */
void Panel_paintTraverse(Panel *self) { V_Panel_paintTraverse_Repaint(self, self->_needsRepaint); }

/* 10A830: Panel_paintTraverse_Repaint */
void Panel_paintTraverse_Repaint(Panel *self, int repaint)
{
    int i;
    if (!self->_visible) return;
    if (self->_needsRepaint) repaint = TRUE;
    self->_needsRepaint = FALSE;
    if (self->_clipRect[2] <= self->_clipRect[0] || self->_clipRect[3] <= self->_clipRect[1]) repaint = FALSE;     /* nothing to see */
    else if ((byte)repaint && (self->_paintBorderEnabled || self->_paintBackgroundEnabled || self->_paintEnabled)) {
        V_SurfaceBase_pushMakeCurrent(self->_surfaceBase, self, TRUE);
        if (self->_border && self->_paintBorderEnabled) V_Image_doPaint(self->_border, self);
        if (self->_paintBackgroundEnabled) V_Panel_paintBackground(self);
        if (self->_paintEnabled) V_Panel_paint(self);
        V_SurfaceBase_popMakeCurrent(self->_surfaceBase, self);
    }
    for (i = 0; i < self->_childDar._count; i++) V_Panel_paintTraverse_Repaint(Dar_get(&self->_childDar, i), repaint);
    if ((byte)repaint && V_Panel_isBuildGroupEnabled(self) && V_Panel_hasFocus(self)) {
        V_SurfaceBase_pushMakeCurrent(self->_surfaceBase, self, FALSE);
        V_Panel_paintBuildOverlay(self);
        V_SurfaceBase_popMakeCurrent(self->_surfaceBase, self);
    }
    if (self->_surfaceBase->_needsSwap && V_SurfaceBase_getPanel(self->_surfaceBase) == self) {
        self->_surfaceBase->_needsSwap = FALSE;
        V_SurfaceBase_swapBuffers(self->_surfaceBase);
    }
}

/* 10ADE0: Panel_setSurfaceBaseTraverse */
void Panel_setSurfaceBaseTraverse(Panel *self, SurfaceBase *surfaceBase)
{
    int i;
    self->_surfaceBase = surfaceBase;
    for (i = 0; i < self->_childDar._count; i++) V_Panel_setSurfaceBaseTraverse(Dar_get(&self->_childDar, i), surfaceBase);
}

/* 10AAE0: Panel_drawSetColor_RGBA */
void Panel_drawSetColor_RGBA(Panel *self, int r, int g, int b, int a) { V_SurfaceBase_drawSetColor(self->_surfaceBase, r, g, b, a); }

/* 10AAA0: Panel_drawSetColor_Scheme */
void Panel_drawSetColor_Scheme(Panel *self, int sc)
{
    Scheme *scheme = V_App_getScheme(V_Panel_getApp(self));
    V_Panel_drawSetColor_RGBA(self, scheme->_color[sc][0], scheme->_color[sc][1], scheme->_color[sc][2], scheme->_color[sc][3]);
}

/* 10AAF0: Panel_drawFilledRect */
void Panel_drawFilledRect(Panel *self, int x0, int y0, int x1, int y1) { V_SurfaceBase_drawFilledRect(self->_surfaceBase, x0, y0, x1, y1); }

/* 10AB00: Panel_drawOutlinedRect */
void Panel_drawOutlinedRect(Panel *self, int x0, int y0, int x1, int y1) { V_SurfaceBase_drawOutlinedRect(self->_surfaceBase, x0, y0, x1, y1); }

/* 10AB40: Panel_drawSetTextFont_Font */
void Panel_drawSetTextFont_Font(Panel *self, Font *font) { V_SurfaceBase_drawSetTextFont(self->_surfaceBase, font); }

/* 10AB10: Panel_drawSetTextFont_Scheme */
void Panel_drawSetTextFont_Scheme(Panel *self, int sf)
{
    Scheme *scheme = V_App_getScheme(V_Panel_getApp(self));
    V_Panel_drawSetTextFont_Font(self, scheme->_font[sf]);
}

/* 10AB90: Panel_drawSetTextColor_RGBA */
void Panel_drawSetTextColor_RGBA(Panel *self, int r, int g, int b, int a) { V_SurfaceBase_drawSetTextColor(self->_surfaceBase, r, g, b, a); }

/* 10AB50: Panel_drawSetTextColor_Scheme */
void Panel_drawSetTextColor_Scheme(Panel *self, int sc)
{
    Scheme *scheme = V_App_getScheme(V_Panel_getApp(self));
    V_Panel_drawSetTextColor_RGBA(self, scheme->_color[sc][0], scheme->_color[sc][1], scheme->_color[sc][2], scheme->_color[sc][3]);
}

/* 10ABA0: Panel_drawSetTextPos */
void Panel_drawSetTextPos(Panel *self, int x, int y) { V_SurfaceBase_drawSetTextPos(self->_surfaceBase, x, y); }

/* 10ABB0: Panel_drawPrintText */
void Panel_drawPrintText(Panel *self, const char *str, int strlen) { V_SurfaceBase_drawPrintText(self->_surfaceBase, (void *)str, strlen); }

/* 10ABC0: Panel_drawPrintText_At */
void Panel_drawPrintText_At(Panel *self, int x, int y, const char *str, int strlen)
{
    V_SurfaceBase_drawSetTextPos(self->_surfaceBase, x, y);
    V_SurfaceBase_drawPrintText(self->_surfaceBase, (void *)str, strlen);
}

/* 10ABF0: Panel_drawPrintChar */
void Panel_drawPrintChar(Panel *self, int c)
{
    char ch = c;
    V_SurfaceBase_drawPrintText(self->_surfaceBase, &ch, 1);
}

/* 10AC10: Panel_drawPrintChar_At */
void Panel_drawPrintChar_At(Panel *self, int x, int y, int c)
{
    char ch = c;
    V_SurfaceBase_drawSetTextPos(self->_surfaceBase, x, y);
    V_SurfaceBase_drawPrintText(self->_surfaceBase, &ch, 1);
}

/* 10AC40: Panel_drawSetTextureRGBA */
void Panel_drawSetTextureRGBA(Panel *self, int id, const char *rgba, int wide, int tall) { if (self->_surfaceBase) V_SurfaceBase_drawSetTextureRGBA(self->_surfaceBase, id, rgba, wide, tall); }

/* 10AC60: Panel_drawSetTexture */
void Panel_drawSetTexture(Panel *self, int id) { V_SurfaceBase_drawSetTexture(self->_surfaceBase, id); }

/* 10AC70: Panel_drawTexturedRect */
void Panel_drawTexturedRect(Panel *self, int x0, int y0, int x1, int y1) { V_SurfaceBase_drawTexturedRect(self->_surfaceBase, x0, y0, x1, y1); }

/* 10A760: Panel_solve - the place on the screen and the part that is not cut off by the parents */
void Panel_solve(Panel *self)
{
    int x0, y0, x1, y1;
    self->_loc[0] = self->_pos[0];
    self->_loc[1] = self->_pos[1];
    if (self->_parent) {
        int left, top, right, bottom;
        V_Panel_getInset(self->_parent, &left, &top, &right, &bottom);
        self->_loc[0] += self->_parent->_loc[0] + left;
        self->_loc[1] += self->_parent->_loc[1] + top;
    }
    x0 = self->_loc[0];
    y0 = self->_loc[1];
    x1 = x0 + self->_size[0];
    y1 = y0 + self->_size[1];
    self->_clipRect[0] = x0;
    self->_clipRect[1] = y0;
    self->_clipRect[2] = x1;
    self->_clipRect[3] = y1;
    if (self->_parent) {
        const int *clip = self->_parent->_clipRect;
        if (x0 < clip[0]) self->_clipRect[0] = clip[0];
        if (y0 < clip[1]) self->_clipRect[1] = clip[1];
        if (x1 > clip[2]) self->_clipRect[2] = clip[2];
        if (y1 > clip[3]) self->_clipRect[3] = clip[3];
    }
}

/* 10A990: Panel_paintBackground */
void Panel_paintBackground(Panel *self)
{
    int wide, tall, r, g, b, a;
    V_Panel_getPaintSize(self, &wide, &tall);
    V_Panel_getBgColor_RGBA(self, &r, &g, &b, &a);
    V_Panel_drawSetColor_RGBA(self, r, g, b, a);
    V_Panel_drawFilledRect(self, 0, 0, wide, tall);
}

/* 10AA10: Panel_paintBuildOverlay - a black frame of two pixels */
void Panel_paintBuildOverlay(Panel *self)
{
    int wide, tall;
    V_Panel_getSize(self, &wide, &tall);
    V_Panel_drawSetColor_Scheme(self, sc_black);
    V_Panel_drawFilledRect(self, 0, 0, wide, 2);
    V_Panel_drawFilledRect(self, 0, tall - 2, wide, tall);
    V_Panel_drawFilledRect(self, 0, 2, 2, tall - 2);
    V_Panel_drawFilledRect(self, wide - 2, 2, wide, tall - 2);
}

/* 10AFE0: Panel_internalCursorMoved */
void Panel_internalCursorMoved(Panel *self, int x, int y)
{
    int i;
    if (V_Panel_isCursorNone(self)) return;
    if (V_Panel_isBuildGroupEnabled(self)) {
        V_BuildGroup_cursorMoved(self->_buildGroup, x, y, self);
        return;
    }
    V_Panel_screenToLocal(self, &x, &y);
    for (i = 0; i < self->_inputSignalDar._count; i++) V_InputSignal_cursorMoved(Dar_get(&self->_inputSignalDar, i), x, y, self);
}

/* 10B070: Panel_internalCursorEntered */
void Panel_internalCursorEntered(Panel *self)
{
    int i;
    if (V_Panel_isCursorNone(self) || V_Panel_isBuildGroupEnabled(self)) return;
    for (i = 0; i < self->_inputSignalDar._count; i++) V_InputSignal_cursorEntered(Dar_get(&self->_inputSignalDar, i), self);
}

/* 10B0C0: Panel_internalCursorExited */
void Panel_internalCursorExited(Panel *self)
{
    int i;
    if (V_Panel_isCursorNone(self) || V_Panel_isBuildGroupEnabled(self)) return;
    for (i = 0; i < self->_inputSignalDar._count; i++) V_InputSignal_cursorExited(Dar_get(&self->_inputSignalDar, i), self);
}

/* 10B110: Panel_internalMousePressed */
void Panel_internalMousePressed(Panel *self, int code)
{
    int i;
    if (V_Panel_isCursorNone(self)) return;
    if (V_Panel_isBuildGroupEnabled(self)) {
        V_BuildGroup_mousePressed(self->_buildGroup, code, self);
        return;
    }
    for (i = 0; i < self->_inputSignalDar._count; i++) V_InputSignal_mousePressed(Dar_get(&self->_inputSignalDar, i), code, self);
}

/* 10B180: Panel_internalMouseDoublePressed */
void Panel_internalMouseDoublePressed(Panel *self, int code)
{
    int i;
    if (V_Panel_isCursorNone(self)) return;
    if (V_Panel_isBuildGroupEnabled(self)) {
        V_BuildGroup_mouseDoublePressed(self->_buildGroup, code, self);
        return;
    }
    for (i = 0; i < self->_inputSignalDar._count; i++) V_InputSignal_mouseDoublePressed(Dar_get(&self->_inputSignalDar, i), code, self);
}

/* 10B1F0: Panel_internalMouseReleased */
void Panel_internalMouseReleased(Panel *self, int code)
{
    int i;
    if (V_Panel_isCursorNone(self)) return;
    if (V_Panel_isBuildGroupEnabled(self)) {
        V_BuildGroup_mouseReleased(self->_buildGroup, code, self);
        return;
    }
    for (i = 0; i < self->_inputSignalDar._count; i++) V_InputSignal_mouseReleased(Dar_get(&self->_inputSignalDar, i), code, self);
}

/* 10B260: Panel_internalMouseWheeled */
void Panel_internalMouseWheeled(Panel *self, int delta)
{
    int i;
    if (V_Panel_isBuildGroupEnabled(self)) return;
    for (i = 0; i < self->_inputSignalDar._count; i++) V_InputSignal_mouseWheeled(Dar_get(&self->_inputSignalDar, i), delta, self);
}

/* 10B2B0: Panel_internalKeyPressed */
void Panel_internalKeyPressed(Panel *self, int code)
{
    int i;
    if (V_Panel_isBuildGroupEnabled(self)) return;
    for (i = 0; i < self->_inputSignalDar._count; i++) V_InputSignal_keyPressed(Dar_get(&self->_inputSignalDar, i), code, self);
}

/* 10B300: Panel_internalKeyTyped */
void Panel_internalKeyTyped(Panel *self, int code)
{
    int i;
    if (V_Panel_isBuildGroupEnabled(self)) {
        V_BuildGroup_keyTyped(self->_buildGroup, code, self);
        return;
    }
    if (code == KEY_TAB && V_Panel_isAutoFocusNavEnabled(self)) {
        if (V_Panel_isKeyDown(self, KEY_LSHIFT) || V_Panel_isKeyDown(self, KEY_RSHIFT)) V_Panel_requestFocusPrev(self);
        else V_Panel_requestFocusNext(self);
    }
    for (i = 0; i < self->_inputSignalDar._count; i++) V_InputSignal_keyTyped(Dar_get(&self->_inputSignalDar, i), code, self);
}

/* 10B3A0: Panel_internalKeyReleased */
void Panel_internalKeyReleased(Panel *self, int code)
{
    int i;
    if (V_Panel_isBuildGroupEnabled(self)) return;
    for (i = 0; i < self->_inputSignalDar._count; i++) V_InputSignal_keyReleased(Dar_get(&self->_inputSignalDar, i), code, self);
}

/* 10B3F0: Panel_internalKeyFocusTicked */
void Panel_internalKeyFocusTicked(Panel *self)
{
    int i;
    if (V_Panel_isBuildGroupEnabled(self)) return;
    for (i = 0; i < self->_inputSignalDar._count; i++) V_InputSignal_keyFocusTicked(Dar_get(&self->_inputSignalDar, i), self);
}

/* 10B7D0: Panel_internalFocusChanged */
void Panel_internalFocusChanged(Panel *self, int lost)
{
    int i;
    if (!(byte)lost && self->_focusNavGroup) V_FocusNavGroup_setCurrentPanel(self->_focusNavGroup, self);
    for (i = 0; i < self->_focusChangeSignalDar._count; i++) V_FocusChangeSignal_focusChanged(Dar_get(&self->_focusChangeSignalDar, i), lost, self);
}

/* 10B440: Panel_internalSetCursor */
void Panel_internalSetCursor(Panel *self)
{
    if (V_Panel_isBuildGroupEnabled(self)) V_BuildGroup_getCursor(self->_buildGroup, self);
    if (self->_surfaceBase) V_SurfaceBase_setCursor(self->_surfaceBase, V_Panel_getCursor(self));
}
