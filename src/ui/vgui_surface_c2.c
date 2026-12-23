/* vgui_surface_c2.c - vgui::SurfaceBase, what a tree of panels is drawn on (decompiled from default.xbe) */
#include "vgui_c2.h"
GLOBAL(void *, SurfaceBase_vtbl[]);              /* 343B14 */
GLOBAL(void *, EmulatedCursor_vtbl[]);           /* 34390C: an ImagePanel */
int sscanf(const char *, const char *, ...);

/* 108990: SurfaceBase_Construct */
SurfaceBase *SurfaceBase_Construct(SurfaceBase *self, Panel *embeddedPanel)
{
    ImagePanel *cursor;
    self->vtbl = SurfaceBase_vtbl;
    Dar_init(&self->_modeInfoDar);
    self->_embeddedPanel = embeddedPanel;
    self->_needsSwap = TRUE;
    cursor = malloc(sizeof(ImagePanel));
    if (cursor) {
        Panel_Construct(cursor, 0, 0, 64, 64);
        cursor->vtbl = ImagePanel_vtbl;
        cursor->_image = NULL;
        Panel_repaint((Panel *)cursor);
        cursor->vtbl = EmulatedCursor_vtbl;
    }
    self->_emulatedCursor = cursor;
    V_Panel_setVisible(cursor, FALSE);
    self->_currentCursor = NULL;
    V_Panel_setSurfaceBaseTraverse(self->_embeddedPanel, self);
    V_App_surfaceBaseCreated(App_instance, self);
    V_Panel_setParent(self->_emulatedCursor, self->_embeddedPanel);
    return self;
}

/* 108A70: SurfaceBase_Destruct */
void SurfaceBase_Destruct(SurfaceBase *self)
{
    self->vtbl = SurfaceBase_vtbl;
    V_App_surfaceBaseDeleted(App_instance, self);
}

/* 108A90: SurfaceBase_requestSwap */
void SurfaceBase_requestSwap(SurfaceBase *self) { self->_needsSwap = TRUE; }

/* 108AA0: SurfaceBase_getModeInfo */
byte SurfaceBase_getModeInfo(SurfaceBase *self, int mode, int *wide, int *tall, int *bpp)
{
    if (mode < 0 || mode >= self->_modeInfoDar._count) return FALSE;
    sscanf(Dar_get(&self->_modeInfoDar, mode), "%dx%dx%d", wide, tall, bpp);
    return TRUE;
}

/* 108AF0: SurfaceBase_addModeInfo */
void SurfaceBase_addModeInfo(SurfaceBase *self, int wide, int tall, int bpp)
{
    char buf[256];
    sprintf(buf, "%dx%dx%d", wide, tall, bpp);
    Dar_addElement(&self->_modeInfoDar, vgui_strdup(buf));
}

/* 108BA0: SurfaceBase_setEmulatedCursorVisible */
void SurfaceBase_setEmulatedCursorVisible(SurfaceBase *self, int state) { V_Panel_setVisible(self->_emulatedCursor, state); }

/* 108BB0: SurfaceBase_setEmulatedCursorPos */
void SurfaceBase_setEmulatedCursorPos(SurfaceBase *self, int x, int y)
{
    /* always the last child, on top of everything */
    V_Panel_removeChild(V_SurfaceBase_getPanel(self), self->_emulatedCursor);
    V_Panel_addChild(V_SurfaceBase_getPanel(self), self->_emulatedCursor);
    V_Panel_screenToLocal(V_SurfaceBase_getPanel(self), &x, &y);
    if (self->_currentCursor && !V_Panel_isVisible(self->_emulatedCursor)) {
        int hotspotX, hotspotY;
        V_Cursor_getHotspot(self->_currentCursor, &hotspotX, &hotspotY);
        x -= hotspotX;
        y -= hotspotY;
    }
    V_Panel_setPos(self->_emulatedCursor, x, y);
}
