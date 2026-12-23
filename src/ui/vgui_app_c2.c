/* vgui_app_c2.c - vgui::App: input and the frame loop of the widgets (decompiled from default.xbe) */
#include "vgui_c2.h"
#include "../cl_dll/gamepad_c2.h"
GLOBAL(const char *, App_keyNames[KEY_LAST]);        /* 527490: the character, the one with shift, then the name */
unsigned long GetTickCount(void);

static inline SurfaceBase *App_surface(App *self, int i) { return Dar_get(&self->_surfaceBaseDar, i); }

/* 109530: App_init */
void App_init(App *self)
{
    static const char *const keyNames[KEY_LAST] = {
        "0)KEY_0", "1!KEY_1", "2@KEY_2", "3#KEY_3", "4$KEY_4", "5%KEY_5", "6^KEY_6", "7&KEY_7", "8*KEY_8", "9(KEY_9",
        "aAKEY_A", "bBKEY_B", "cCKEY_C", "dDKEY_D", "eEKEY_E", "fFKEY_F", "gGKEY_G", "hHKEY_H", "iIKEY_I", "jJKEY_J", "kKKEY_K", "lLKEY_L", "mMKEY_M",
        "nNKEY_N", "oOKEY_O", "pPKEY_P", "qQKEY_Q", "rRKEY_R", "sSKEY_S", "tTKEY_T", "uUKEY_U", "vVKEY_V", "wWKEY_W", "xXKEY_X", "yYKEY_Y", "zZKEY_Z",
        "0\0KEY_PAD_0", "1\0KEY_PAD_1", "2\0KEY_PAD_2", "3\0KEY_PAD_3", "4\0KEY_PAD_4", "5\0KEY_PAD_5", "6\0KEY_PAD_6", "7\0KEY_PAD_7", "8\0KEY_PAD_8", "9\0KEY_PAD_9",
        "//KEY_PAD_DIVIDE", "**KEY_PAD_MULTIPLY", "--KEY_PAD_MINUS", "++KEY_PAD_PLUS", "\0\0KEY_PAD_ENTER", ".\0KEY_PAD_DECIMAL",
        "[{KEY_LBRACKET", "]}KEY_RBRACKET", ";:KEY_SEMICOLON", "'\"KEY_APOSTROPHE", "`~KEY_BACKQUOTE", ",<KEY_COMMA", ".>KEY_PERIOD", "/?KEY_SLASH", "\\|KEY_BACKSLASH", "-_KEY_MINUS", "=+KEY_EQUAL",
        "\0\0KEY_ENTER", "  KEY_SPACE", "\0\0KEY_BACKSPACE", "\0\0KEY_TAB", "\0\0KEY_CAPSLOCK", "\0\0KEY_NUMLOCK", "\0\0KEY_ESCAPE", "\0\0KEY_SCROLLLOCK", "\0\0KEY_INSERT", "\0\0KEY_DELETE",
        "\0\0KEY_HOME", "\0\0KEY_END", "\0\0KEY_PAGEUP", "\0\0KEY_PAGEDOWN", "\0\0KEY_BREAK", "\0\0KEY_LSHIFT", "\0\0KEY_RSHIFT", "\0\0KEY_LALT", "\0\0KEY_RALT", "\0\0KEY_LCONTROL", "\0\0KEY_RCONTROL",
        "\0\0KEY_LWIN", "\0\0KEY_RWIN", "\0\0KEY_APP", "\0\0KEY_UP", "\0\0KEY_LEFT", "\0\0KEY_DOWN", "\0\0KEY_RIGHT",
        "\0\0KEY_F1", "\0\0KEY_F2", "\0\0KEY_F3", "\0\0KEY_F4", "\0\0KEY_F5", "\0\0KEY_F6", "\0\0KEY_F7", "\0\0KEY_F8", "\0\0KEY_F9", "\0\0KEY_F10", "\0\0KEY_F11", "\0\0KEY_F12"
    };
    Scheme *scheme;
    int i;
    App_instance = self;
    self->_externalMain = FALSE;
    self->_running = FALSE;
    self->_keyFocus = NULL;
    self->_oldMouseFocus = NULL;
    self->_mouseFocus = NULL;
    self->_mouseCapture = NULL;
    self->_wantedKeyFocus = NULL;
    scheme = malloc(sizeof(Scheme));
    self->_scheme = scheme ? Scheme_Construct(scheme) : NULL;
    self->_buildMode = FALSE;
    self->_wantedBuildMode = FALSE;
    self->_mouseArenaPanel = NULL;
    self->_cursorOveride = NULL;
    self->_nextTickMillis = V_App_getTimeMillis(self);
    self->_minimumTickMillisInterval = 50;
    for (i = 0; i < MOUSE_LAST; i++) self->_mousePressed[i] = self->_mouseDoublePressed[i] = self->_mouseDown[i] = self->_mouseReleased[i] = FALSE;
    for (i = 0; i < KEY_LAST; i++) self->_keyPressed[i] = self->_keyTyped[i] = self->_keyDown[i] = self->_keyReleased[i] = FALSE;
    for (i = 0; i < KEY_LAST; i++) App_keyNames[i] = keyNames[i];
}

/* 109A70: App_start */
void App_start(App *self)
{
    int i;
    V_App_main(self, 0, NULL);
    if (self->_externalMain) return;
    V_App_run(self);
    for (i = 0; i < self->_surfaceBaseDar._count; i++) V_SurfaceBase_setWindowedMode(App_surface(self, i));
}

/* 109A30: App_run */
void App_run(App *self)
{
    self->_running = TRUE;
    do V_App_internalTick(self); while (self->_running);
    V_App_setMouseArena_Rect(self, 0, 0, 0, 0, FALSE);
}

/* 109AD0: App_stop */
void App_stop(App *self) { self->_running = FALSE; }

/* 109A20: App_externalTick */
void App_externalTick(App *self) { V_App_internalTick(self); }

/* 109500: App_getTimeMillis */
int App_getTimeMillis(App *self) { return GetTickCount(); }

/* 109510: App_getClipboardText (not on the Xbox) */
int App_getClipboardText(App *self, int offset, char *buf, int bufLen) { return 0; }

/* 109520: App_setRegistryString (also setRegistryInteger, getRegistryInteger; not on the Xbox) */
byte App_setRegistryString(App *self, const char *key, const char *value) { return FALSE; }

/* 109AE0: App_surfaceBaseCreated */
void App_surfaceBaseCreated(App *self, SurfaceBase *surfaceBase) { Dar_putElement_(&self->_surfaceBaseDar, surfaceBase); }

/* 109B20: App_surfaceBaseDeleted */
void App_surfaceBaseDeleted(App *self, SurfaceBase *surfaceBase)
{
    Dar_removeElement(&self->_surfaceBaseDar, surfaceBase);
    self->_mouseFocus = NULL;
    self->_mouseCapture = NULL;
    self->_keyFocus = NULL;
}

/* 109B40: App_updateMouseFocus */
void App_updateMouseFocus(App *self, int x, int y, SurfaceBase *surfaceBase)
{
    Panel *focus;
    if (self->_mouseCapture) {
        V_App_setMouseFocus(self, self->_mouseCapture);
        return;
    }
    if (!V_SurfaceBase_isWithin(surfaceBase, x, y)) return;
    focus = V_Panel_isWithinTraverse(V_SurfaceBase_getPanel(surfaceBase), x, y);
    if (focus) V_App_setMouseFocus(self, focus);
}

/* 10A400: App_setMouseFocus */
void App_setMouseFocus(App *self, Panel *newMouseFocus)
{
    if (self->_mouseFocus == newMouseFocus) return;
    self->_oldMouseFocus = self->_mouseFocus;
    self->_mouseFocus = newMouseFocus;
    if (self->_oldMouseFocus) V_Panel_internalCursorExited(self->_oldMouseFocus);
    if (self->_mouseFocus) V_Panel_internalCursorEntered(self->_mouseFocus);
}

/* 109BA0: App_internalCursorMoved */
void App_internalCursorMoved(App *self, int x, int y, SurfaceBase *surfaceBase)
{
    V_Panel_localToScreen(V_SurfaceBase_getPanel(surfaceBase), &x, &y);
    if (self->_buildMode) return;
    V_App_updateMouseFocus(self, x, y, surfaceBase);
    if (self->_mouseFocus) V_Panel_internalCursorMoved(self->_mouseFocus, x, y);
}

/* 109C10: App_internalMousePressed */
void App_internalMousePressed(App *self, int code, SurfaceBase *surfaceBase)
{
    self->_mousePressed[code] = TRUE;
    self->_mouseDown[code] = TRUE;
    if (!self->_buildMode && self->_mouseFocus) V_Panel_internalMousePressed(self->_mouseFocus, code);
}

/* 109C40: App_internalMouseDoublePressed */
void App_internalMouseDoublePressed(App *self, int code, SurfaceBase *surfaceBase)
{
    self->_mouseDoublePressed[code] = TRUE;
    if (!self->_buildMode && self->_mouseFocus) V_Panel_internalMouseDoublePressed(self->_mouseFocus, code);
}

/* 109C70: App_internalMouseReleased */
void App_internalMouseReleased(App *self, int code, SurfaceBase *surfaceBase)
{
    self->_mouseReleased[code] = TRUE;
    self->_mouseDown[code] = FALSE;
    if (!self->_buildMode && self->_mouseFocus) V_Panel_internalMouseReleased(self->_mouseFocus, code);
}

/* 109CA0: App_internalMouseWheeled */
void App_internalMouseWheeled(App *self, int delta, SurfaceBase *surfaceBase)
{
    if (!self->_buildMode && self->_keyFocus) V_Panel_internalMouseWheeled(self->_keyFocus, delta);
}

/* 109CD0: App_internalKeyPressed */
void App_internalKeyPressed(App *self, int code, SurfaceBase *surfaceBase)
{
    if (code < 0 || code >= KEY_LAST) return;
    self->_keyPressed[code] = TRUE;
    self->_keyDown[code] = TRUE;
    if (!self->_buildMode && self->_keyFocus) V_Panel_internalKeyPressed(self->_keyFocus, code);
}

/* 109D10: App_internalKeyTyped */
void App_internalKeyTyped(App *self, int code, SurfaceBase *surfaceBase)
{
    if (code < 0 || code >= KEY_LAST) return;
    self->_keyTyped[code] = TRUE;
    if (!self->_buildMode && self->_keyFocus) V_Panel_internalKeyTyped(self->_keyFocus, code);
}

/* 109D50: App_internalKeyReleased */
void App_internalKeyReleased(App *self, int code, SurfaceBase *surfaceBase)
{
    if (code < 0 || code >= KEY_LAST) return;
    self->_keyReleased[code] = TRUE;
    self->_keyDown[code] = FALSE;
    if (!self->_buildMode && self->_keyFocus) V_Panel_internalKeyReleased(self->_keyFocus, code);
}

/* 109D90: App_wasMousePressed */
byte App_wasMousePressed(App *self, int code, Panel *panel) { return self->_mousePressed[code]; }

/* 109DA0: App_wasMouseDoublePressed */
byte App_wasMouseDoublePressed(App *self, int code, Panel *panel) { return self->_mouseDoublePressed[code]; }

/* 109DB0: App_isMouseDown */
byte App_isMouseDown(App *self, int code, Panel *panel) { return self->_mouseDown[code]; }

/* 109DC0: App_wasMouseReleased */
byte App_wasMouseReleased(App *self, int code, Panel *panel) { return self->_mouseReleased[code]; }

/* 109DD0: App_wasKeyPressed */
byte App_wasKeyPressed(App *self, int code, Panel *panel) { return panel && panel != self->_keyFocus ? FALSE : self->_keyPressed[code]; }

/* 109DF0: App_isKeyDown */
byte App_isKeyDown(App *self, int code, Panel *panel) { return panel && panel != self->_keyFocus ? FALSE : self->_keyDown[code]; }

/* 109E10: App_wasKeyTyped */
byte App_wasKeyTyped(App *self, int code, Panel *panel) { return panel && panel != self->_keyFocus ? FALSE : self->_keyTyped[code]; }

/* 109E30: App_wasKeyReleased */
byte App_wasKeyReleased(App *self, int code, Panel *panel) { return panel && panel != self->_keyFocus ? FALSE : self->_keyReleased[code]; }

/* 109E50: App_addTickSignal */
void App_addTickSignal(App *self, TickSignal *s) { Dar_putElement_(&self->_tickSignalDar, s); }

/* 109EA0: App_internalTick - one frame */
void App_internalTick(App *self)
{
    int x, y, i, isWithinAny = FALSE;
    if (V_App_getTimeMillis(self) < self->_nextTickMillis) return;
    V_App_platTick(self);
    V_App_getCursorPos(self, &x, &y);
    for (i = 0; i < self->_surfaceBaseDar._count; i++) {
        V_App_updateMouseFocus(self, x, y, App_surface(self, i));
        if (V_SurfaceBase_isWithin(App_surface(self, i), x, y)) isWithinAny = TRUE;
        V_SurfaceBase_setEmulatedCursorPos(App_surface(self, i), x, y);
    }
    if (!isWithinAny) V_App_setMouseFocus(self, NULL);
    if (self->_mouseFocus) V_Panel_internalSetCursor(self->_mouseFocus);
    for (i = 0; i < self->_tickSignalDar._count; i++) V_TickSignal_ticked(Dar_get(&self->_tickSignalDar, i));
    if (self->_keyFocus) V_Panel_internalKeyFocusTicked(self->_keyFocus);
    for (i = 0; i < MOUSE_LAST; i++) self->_mousePressed[i] = self->_mouseDoublePressed[i] = self->_mouseReleased[i] = FALSE;
    for (i = 0; i < KEY_LAST; i++) self->_keyPressed[i] = self->_keyTyped[i] = self->_keyReleased[i] = FALSE;
    /* the key focus changes only here */
    for (i = 0; i < self->_surfaceBaseDar._count; i++) if (V_SurfaceBase_hasFocus(App_surface(self, i))) break;
    if (i == self->_surfaceBaseDar._count) self->_wantedKeyFocus = NULL;
    if (self->_keyFocus != self->_wantedKeyFocus) {
        if (self->_keyFocus) {
            V_Panel_internalFocusChanged(self->_keyFocus, TRUE);
            V_Panel_repaint(self->_keyFocus);
        }
        if (self->_wantedKeyFocus) {
            V_Panel_internalFocusChanged(self->_wantedKeyFocus, FALSE);
            V_Panel_repaint(self->_wantedKeyFocus);
        }
    }
    self->_keyFocus = self->_wantedKeyFocus;
    self->_buildMode = self->_wantedBuildMode;
    for (i = 0; i < self->_surfaceBaseDar._count; i++) {
        V_Panel_solveTraverse(V_SurfaceBase_getPanel(App_surface(self, i)));
        V_SurfaceBase_applyChanges(App_surface(self, i));
    }
    if (self->_mouseArenaPanel) {
        SurfaceBase *surfaceBase = V_Panel_getSurfaceBase(self->_mouseArenaPanel);
        if (surfaceBase) {
            int px, py, x0, y0, x1, y1;
            V_Panel_getPos(V_SurfaceBase_getPanel(surfaceBase), &px, &py);
            V_Panel_getAbsExtents(self->_mouseArenaPanel, &x0, &y0, &x1, &y1);
            V_App_internalSetMouseArena(self, x0 + px, y0 + py, x1 + px, y1 + py, TRUE);
        }
    }
    self->_nextTickMillis = V_App_getTimeMillis(self) + self->_minimumTickMillisInterval;
}

/* 1094A0: App_getCursorPos - the thumb stick of the active controller points at the 640x480 screen */
void App_getCursorPos(App *self, int *x, int *y)
{
    *x = 320 - (int)(g_Gamepads[g_iActiveGamepad].fX1 * -320.0f);
    *y = 240 - (int)(g_Gamepads[g_iActiveGamepad].fY1 * -240.0f);
}

/* 10A170: App_setMouseCapture */
void App_setMouseCapture(App *self, Panel *panel)
{
    if (panel) V_SurfaceBase_enableMouseCapture(panel->_surfaceBase, TRUE);
    else if (self->_mouseCapture) V_SurfaceBase_enableMouseCapture(self->_mouseCapture->_surfaceBase, FALSE);
    self->_mouseCapture = panel;
}

/* 10A390: App_setMouseArena */
void App_setMouseArena(App *self, Panel *panel) { self->_mouseArenaPanel = panel; }

/* 10A3A0: App_setMouseArena_Rect */
void App_setMouseArena_Rect(App *self, int x0, int y0, int x1, int y1, int enabled)
{
    V_App_setMouseArena(self, NULL);
    V_App_internalSetMouseArena(self, x0, y0, x1, y1, enabled);
}

/* 10A1B0: App_requestFocus */
void App_requestFocus(App *self, Panel *panel) { self->_wantedKeyFocus = panel; }

/* 10A1C0: App_getFocus */
Panel *App_getFocus(App *self) { return self->_keyFocus; }

/* 10A1D0: App_repaintAll */
void App_repaintAll(App *self)
{
    int i;
    for (i = 0; i < self->_surfaceBaseDar._count; i++) {
        V_Panel_repaintAll(V_SurfaceBase_getPanel(App_surface(self, i)));
        V_SurfaceBase_invalidate(App_surface(self, i), V_SurfaceBase_getPanel(App_surface(self, i)));
    }
}

/* 10A240: App_setScheme */
void App_setScheme(App *self, Scheme *scheme)
{
    if (!scheme) return;
    self->_scheme = scheme;
    V_App_repaintAll(self);
}

/* 10A260: App_getScheme */
Scheme *App_getScheme(App *self) { return self->_scheme; }

/* 10A270: App_enableBuildMode */
void App_enableBuildMode(App *self) { self->_wantedBuildMode = TRUE; }

/* 10A280: App_getKeyCodeChar */
char App_getKeyCodeChar(App *self, int code, int shifted) { return App_keyNames[code][(byte)shifted ? 1 : 0]; }

/* 10A2B0: App_getKeyCodeText */
void App_getKeyCodeText(App *self, int code, char *buf, int buflen)
{
    int i;
    if (!buf) return;
    for (i = 0; i < buflen; i++) {
        buf[i] = App_keyNames[code][i + 2];
        if (!buf[i]) break;
    }
}

/* 10A2F0: App_reset */
void App_reset(App *self)
{
    Scheme *scheme;
    self->_keyFocus = NULL;
    self->_mouseFocus = NULL;
    self->_mouseCapture = NULL;
    self->_wantedKeyFocus = NULL;
    self->_buildMode = FALSE;
    self->_wantedBuildMode = FALSE;
    self->_mouseArenaPanel = NULL;
    self->_tickSignalDar._count = 0;
    if (g_FontPlatDar._capacity >= 0) g_FontPlatDar._count = 0;
    scheme = malloc(sizeof(Scheme));
    V_App_setScheme(self, scheme ? Scheme_Construct(scheme) : NULL);
}

/* 10A3D0: App_setCursorOveride */
void App_setCursorOveride(App *self, Cursor *cursor) { self->_cursorOveride = cursor; }

/* 10A3E0: App_getCursorOveride */
Cursor *App_getCursorOveride(App *self) { return self->_cursorOveride; }

/* 10A3F0: App_setMinimumTickMillisInterval */
void App_setMinimumTickMillisInterval(App *self, int interval) { self->_minimumTickMillisInterval = interval; }
