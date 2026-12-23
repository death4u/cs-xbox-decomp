/* vgui_label_c2.c - vgui::Label, TreeFolder, FlowLayout and the property panels of the build mode (decompiled from default.xbe) */
#include "vgui_c2.h"
int vsprintf(char *, const char *, __builtin_va_list);
/* Label::setText(const char *format, ...) is virtual too, slot 128, but with the C calling convention */
enum { LABEL_SETTEXT = 128 };
typedef void (*LabelSetText)(void *self, const char *format, ...);
#define V_Label_setText(self, ...) ((LabelSetText)((Label *)(self))->vtbl[LABEL_SETTEXT])(self, __VA_ARGS__)

/* 10DA80: Label_init */
void Label_init(Label *self, int textBufferLen, const char *text, int textFitted)
{
    TextImage *textImage;
    self->_contentFitted = textFitted;
    self->_textAlignment = a_center;
    self->_contentAlignment = a_center;
    textImage = malloc(sizeof(TextImage));
    self->_textImage = textImage ? TextImage_Construct(textImage, text) : NULL;
    V_Image_setColor(self->_textImage, COLOR_SCHEME(sc_black));
    self->_image = NULL;
    V_Label_setText_Len(self, textBufferLen, text);
}

/* most setters end like this */
static inline void Label_changed(Label *self)
{
    V_Label_recomputeMinimumSize(self);
    V_Panel_repaint(self);
}

/* 10DBF0: Label_setImage */
void Label_setImage(Label *self, Image *image)
{
    self->_image = image;
    Label_changed(self);
}

/* 10DC10: Label_setText_Len */
void Label_setText_Len(Label *self, int textBufferLen, const char *text)
{
    V_TextImage_setText_Len(self->_textImage, textBufferLen, text);
    Label_changed(self);
}

/* 10DC40: Label_setText */
void Label_setText(Label *self, const char *format, ...)
{
    char buf[4096];
    __builtin_va_list argList;
    __builtin_va_start(argList, format);
    vsprintf(buf, format, argList);
    __builtin_va_end(argList);
    V_Label_setText_Len(self, strlen_(buf) + 1, buf);
}

/* 10DBC0: Label_setFont_Scheme */
void Label_setFont_Scheme(Label *self, int schemeFont)
{
    V_TextImage_setFont_Scheme(self->_textImage, schemeFont);
    Label_changed(self);
}

/* 10E2B0: Label_setFont_Font */
void Label_setFont_Font(Label *self, Font *font)
{
    V_TextImage_setFont_Font(self->_textImage, font);
    Label_changed(self);
}

/* 10DB40: Label_getTextSize */
void Label_getTextSize(Label *self, int *wide, int *tall) { V_Image_getSize(self->_textImage, wide, tall); }

/* 10DB50: Label_getContentSize */
void Label_getContentSize(Label *self, int *wide, int *tall)
{
    int tx0, ty0, tx1, ty1, ix0, iy0, ix1, iy1, minX, minY, maxX, maxY;
    V_Label_computeAlignment(self, &tx0, &ty0, &tx1, &ty1, &ix0, &iy0, &ix1, &iy1, &minX, &minY, &maxX, &maxY);
    *wide = maxX - minX;
    *tall = maxY - minY;
}

/* 10E100: Label_setTextAlignment */
void Label_setTextAlignment(Label *self, int alignment)
{
    self->_textAlignment = alignment;
    Label_changed(self);
}

/* 10E120: Label_setContentAlignment */
void Label_setContentAlignment(Label *self, int alignment)
{
    self->_contentAlignment = alignment;
    Label_changed(self);
}

/* 10E2E0: Label_setFgColor_RGBA */
void Label_setFgColor_RGBA(Label *self, int r, int g, int b, int a)
{
    V_Color_setColor_RGBA(&self->_fgColor, r, g, b, a);
    V_Image_setColor(self->_textImage, COLOR_RGBA(r, g, b, a));
    V_Panel_repaint(self);
}

/* 10E370: Label_setFgColor_Scheme */
void Label_setFgColor_Scheme(Label *self, int sc)
{
    V_Color_setColor_Scheme(&self->_fgColor, sc);
    V_Image_setColor(self->_textImage, COLOR_SCHEME(sc));
    V_Panel_repaint(self);
}

/* 10E3C0: Label_setContentFitted */
void Label_setContentFitted(Label *self, int state)
{
    self->_contentFitted = state;
    Label_changed(self);
}

/* 10E260: Label_recomputeMinimumSize */
void Label_recomputeMinimumSize(Label *self)
{
    int wide, tall;
    V_Label_getContentSize(self, &wide, &tall);
    V_Panel_setMinimumSize(self, wide, tall);
    if (self->_contentFitted) V_Panel_setSize(self, wide, tall);
}

/* 10DCC0: Label_computeAlignment - places the text (tx0..ty1) next to the image (ix0..iy1), and both with a border of 4 (minX..maxY) in
 * the panel */
void Label_computeAlignment(Label *self, int *tx0, int *ty0, int *tx1, int *ty1, int *ix0, int *iy0, int *ix1, int *iy1, int *minX, int *minY, int *maxX, int *maxY)
{
    int wide, tall, tWide, tTall, iWide = 0, iTall = 0, dx = 0, dy = 0;
    V_Panel_getPaintSize(self, &wide, &tall);
    V_Label_getTextSize(self, &tWide, &tTall);
    if (self->_image) V_Image_getSize(self->_image, &iWide, &iTall);
    *ix0 = 0;
    *iy0 = 0;
    *ix1 = iWide;
    *iy1 = iTall;
    *tx0 = 0;
    *ty0 = 0;
    *tx1 = tWide;
    *ty1 = tTall;
    switch (self->_textAlignment) {
    case a_northwest: case a_west: case a_southwest: *tx0 = *ix0 - tWide; break;
    case a_north: case a_center: case a_south: *tx0 = (*ix1 - *ix0) / 2 - (*tx1 - *tx0) / 2; break;
    case a_northeast: case a_east: case a_southeast: *tx0 = *ix1; break;
    }
    switch (self->_textAlignment) {
    case a_northwest: case a_north: case a_northeast: *ty0 = *iy0 - tTall; break;
    case a_west: case a_center: case a_east: *ty0 = (*iy1 - *iy0) / 2 - (*ty1 - *ty0) / 2; break;
    case a_southwest: case a_south: case a_southeast: *ty0 = *iy1; break;
    }
    *tx1 = *tx0 + tWide;
    *ty1 = *ty0 + tTall;
    /* the rectangle around both */
    *minX = *ix0 < *tx0 ? *ix0 : *tx0;
    *minY = *iy0 < *ty0 ? *iy0 : *ty0;
    *maxX = *ix1 > *tx1 ? *ix1 : *tx1;
    *maxY = *iy1 > *ty1 ? *iy1 : *ty1;
    *tx0 -= *minX;
    *ty0 -= *minY;
    *tx1 -= *minX;
    *ty1 -= *minY;
    *ix0 -= *minX;
    *iy0 -= *minY;
    *ix1 -= *minX;
    *iy1 -= *minY;
    *maxX -= *minX;
    *maxY -= *minY;
    *minX = 0;
    *minY = 0;
    switch (self->_contentAlignment) {
    case a_northwest: case a_west: case a_southwest: dx = 0; break;
    case a_north: case a_center: case a_south: dx = wide / 2 - (*maxX - *minX) / 2; break;
    case a_northeast: case a_east: case a_southeast: dx = wide - (*maxX - *minX); break;
    }
    switch (self->_contentAlignment) {
    case a_northwest: case a_north: case a_northeast: dy = 0; break;
    case a_west: case a_center: case a_east: dy = tall / 2 - (*maxY - *minY) / 2; break;
    case a_southwest: case a_south: case a_southeast: dy = tall - (*maxY - *minY); break;
    }
    *tx0 += dx;
    *ty0 += dy;
    *tx1 += dx;
    *ty1 += dy;
    *ix0 += dx;
    *iy0 += dy;
    *ix1 += dx;
    *iy1 += dy;
    *minX += dx;
    *minY += dy;
    *maxX += dx;
    *maxY += dy;
    *minX -= 4;
    *minY -= 4;
    *maxX += 4;
    *maxY += 4;
}

/* 10E020: Label_paint */
void Label_paint(Label *self)
{
    int tx0, ty0, tx1, ty1, ix0, iy0, ix1, iy1, minX, minY, maxX, maxY;
    V_Label_computeAlignment(self, &tx0, &ty0, &tx1, &ty1, &ix0, &iy0, &ix1, &iy1, &minX, &minY, &maxX, &maxY);
    if (self->_image) {
        V_Image_setPos(self->_image, ix0, iy0);
        V_Image_doPaint(self->_image, self);
    }
    if (self->_textImage) {
        V_Image_setPos(self->_textImage, tx0, ty0);
        V_Image_doPaint(self->_textImage, self);
    }
    if (V_Panel_hasFocus(self)) {
        V_Panel_drawSetColor_Scheme(self, sc_primary2);
        V_Panel_drawOutlinedRect(self, minX, minY, maxX, maxY);
    }
}

/* the panel of the property "setText": the words and a field to type in */
typedef struct { Panel panel; void **actionSignal_vtbl; Label *_label; TextEntry *_textEntry; } LabelTextPanel;
GLOBAL(void *, LabelTextPanel_vtbl[]);               /* 344A2C */
GLOBAL(void *, LabelTextPanel_actionSignal_vtbl[]);  /* 344A24 */

/* 10D8D0: LabelTextPanel_Construct */
LabelTextPanel *LabelTextPanel_Construct(LabelTextPanel *self, Label *label)
{
    FlowLayout *layout;
    TextEntry *textEntry;
    Panel_Construct(self, 0, 0, 200, 20);
    self->panel.vtbl = LabelTextPanel_vtbl;
    self->actionSignal_vtbl = LabelTextPanel_actionSignal_vtbl;
    self->_label = label;
    layout = malloc(sizeof(FlowLayout));
    if (layout) {
        layout->vtbl = FlowLayout_vtbl;
        layout->_hgap = 2;
    }
    self->panel._layout = (Layout *)layout;
    V_Panel_invalidateLayout(self, FALSE);
    V_Panel_setParent(newLabel("setText", 8), self);
    textEntry = malloc(sizeof(TextEntry));
    if (textEntry) textEntry = TextEntry_Construct(textEntry, "", 0, 0, 80, 20);
    self->_textEntry = textEntry;
    V_Panel_setParent(textEntry, self);
    V_TextEntry_addActionSignal(self->_textEntry, &self->actionSignal_vtbl);
    return self;
}

/* 10DA20: LabelTextPanel_actionPerformed (self is the ActionSignal part of the panel) */
void LabelTextPanel_actionPerformed(void *signal, Panel *panel)
{
    LabelTextPanel *self = (LabelTextPanel *)((char *)signal - __builtin_offsetof(LabelTextPanel, actionSignal_vtbl));
    char buf[256];
    V_TextEntry_getText(self->_textEntry, 0, buf, sizeof(buf));
    V_Label_setText(self->_label, buf);
    V_Panel_repaint(self->_label);
}

/* 10BA50: Panel_createPropertyPanel */
Panel *Panel_createPropertyPanel(Panel *self)
{
    TreeFolder *properties = newTreeFolder("Properties"), *folder = newTreeFolder("Panel");
    V_Panel_addChild(folder, newLabel("setPos", 7));
    V_Panel_addChild(folder, newLabel("setSize", 8));
    V_Panel_addChild(folder, newLabel("setBorder", 10));
    V_Panel_addChild(folder, newLabel("setLayout", 10));
    V_Panel_addChild(properties, folder);
    return (Panel *)properties;
}

/* 10E140: Label_createPropertyPanel */
Panel *Label_createPropertyPanel(Label *self)
{
    Panel *properties = Panel_createPropertyPanel((Panel *)self);
    TreeFolder *folder = newTreeFolder("Label");
    LabelTextPanel *textPanel;
    V_Panel_addChild(properties, folder);
    textPanel = malloc(sizeof(LabelTextPanel));
    V_Panel_addChild(folder, textPanel ? LabelTextPanel_Construct(textPanel, self) : NULL);
    V_Panel_addChild(folder, newLabel("setContentAlignment", 20));
    return properties;
}

/* 10FF30: FlowLayout_performLayout - one beside the other */
void FlowLayout_performLayout(FlowLayout *self, Panel *panel)
{
    int i, x = 0;
    for (i = 0; i < V_Panel_getChildCount(panel); i++) {
        Panel *child = V_Panel_getChild(panel, i);
        int cx, cy, wide, tall;
        V_Panel_getBounds(child, &cx, &cy, &wide, &tall);
        V_Panel_setPos(child, x, cy);
        x += wide + self->_hgap;
    }
}

typedef struct { void **vtbl; int _indent, _vgap; } TreeFolderLayout;
typedef struct { void **vtbl; TreeFolder *_treeFolder; } TreeFolderMouseSignal;
GLOBAL(void *, TreeFolderLayout_vtbl[]);         /* 3447DC */
GLOBAL(void *, TreeFolderMouseSignal_vtbl[]);    /* 3447AC */

/* 10D510: TreeFolder_init */
void TreeFolder_init(TreeFolder *self, const char *name)
{
    Label *label;
    TreeFolderMouseSignal *signal;
    TreeFolderLayout *layout;
    self->_opened = FALSE;
    label = newLabel(name, strlen_(name) + 1);
    signal = malloc(sizeof(TreeFolderMouseSignal));
    if (signal) {
        signal->vtbl = TreeFolderMouseSignal_vtbl;
        signal->_treeFolder = self;
    }
    V_Panel_addInputSignal(label, signal);
    V_Panel_setParent(label, self);
    layout = malloc(sizeof(TreeFolderLayout));
    if (layout) {
        layout->vtbl = TreeFolderLayout_vtbl;
        layout->_indent = 30;
        layout->_vgap = 3;
    }
    V_Panel_setLayout(self, layout);
}

/* 10D390: TreeFolderLayout_performLayout - the name, below it the contents, indented; a closed folder is as large as its name */
void TreeFolderLayout_performLayout(TreeFolderLayout *self, Panel *panel)
{
    int i, y = 0, maxX = 0, wide, tall;
    TreeFolder *folder;
    for (i = 0; i < V_Panel_getChildCount(panel); i++) {
        Panel *child = V_Panel_getChild(panel, i);
        int x;
        folder = asTreeFolder(child);
        if (folder) V_Panel_invalidateLayout(folder, TRUE);
        V_Panel_getSize(child, &wide, &tall);
        x = i == 0 ? 0 : self->_indent;
        V_Panel_setPos(child, x, y);
        if (x + wide > maxX) maxX = x + wide;
        y += tall + self->_vgap;
    }
    folder = asTreeFolder(panel);
    if (!folder) return;
    if (V_TreeFolder_isOpened(folder)) V_Panel_setSize(panel, maxX + 2, y);
    else {
        Panel *name = V_Panel_getChild(panel, 0);
        if (name) {
            V_Panel_getSize(name, &wide, &tall);
            V_Panel_setSize(folder, wide, tall);
        }
    }
}

/* 10D4E0: TreeFolderMouseSignal_mousePressed */
void TreeFolderMouseSignal_mousePressed(TreeFolderMouseSignal *self, int code, Panel *panel) { V_TreeFolder_setOpened(self->_treeFolder, !V_TreeFolder_isOpened(self->_treeFolder)); }

/* 10D600: TreeFolder_setOpened */
void TreeFolder_setOpened(TreeFolder *self, int state)
{
    Panel *panel;
    TreeFolder *folder, *root = NULL;
    if ((byte)state == self->_opened) return;
    self->_opened = state;
    for (panel = (Panel *)self; panel; panel = V_Panel_getParent(panel)) {
        folder = asTreeFolder(panel);
        if (folder) {
            V_Panel_invalidateLayout(folder, TRUE);
            root = folder;
        }
    }
    if (root) V_Panel_repaintParent(root);
}

/* 10D670: TreeFolder_isOpened */
byte TreeFolder_isOpened(TreeFolder *self) { return self->_opened; }

/* 10D860: TreeFolder_setOpenedTraverse */
void TreeFolder_setOpenedTraverse(TreeFolder *self, int state)
{
    int i;
    V_TreeFolder_setOpened(self, TRUE);
    for (i = 0; i < V_Panel_getChildCount(self); i++) {
        TreeFolder *folder = asTreeFolder(V_Panel_getChild(self, i));
        if (folder) V_TreeFolder_setOpenedTraverse(folder, state);
    }
}

/* 10D680: TreeFolder_paintBackground - the lines of the tree and the boxes with + and - */
void TreeFolder_paintBackground(TreeFolder *self)
{
    int i, x, y, wide, tall, lastY = 10;
    V_Panel_drawSetColor_Scheme(self, sc_black);
    for (i = 1; i < V_Panel_getChildCount(self); i++) {
        Panel *child = V_Panel_getChild(self, i);
        V_Panel_getBounds(child, &x, &y, &wide, &tall);
        y += asTreeFolder(child) ? 10 : tall / 2;
        V_Panel_drawFilledRect(self, 15, y, 30, y + 1);
        lastY = y;
    }
    V_Panel_drawFilledRect(self, 15, 10, 16, lastY);
    for (i = 1; i < V_Panel_getChildCount(self); i++) {
        Panel *child = V_Panel_getChild(self, i);
        TreeFolder *folder;
        V_Panel_getBounds(child, &x, &y, &wide, &tall);
        folder = asTreeFolder(child);
        if (!folder) continue;
        y += 10;
        V_Panel_drawSetColor_Scheme(self, sc_white);
        V_Panel_drawFilledRect(self, 10, y - 5, 21, y + 6);
        V_Panel_drawSetColor_Scheme(self, sc_black);
        V_Panel_drawOutlinedRect(self, 10, y - 5, 21, y + 6);
        V_Panel_drawFilledRect(self, 12, y, 19, y + 1);
        if (!V_TreeFolder_isOpened(folder)) V_Panel_drawFilledRect(self, 15, y - 3, 16, y + 4);
    }
}
