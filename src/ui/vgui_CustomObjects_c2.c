/* vgui_CustomObjects_c2.c: the buttons with colours, pictures and keys of the menus (hlsdk cl_dll/vgui_CustomObjects.cpp) */
#include "../cl_dll/hud_elements_c2.h"
#include "vgui_CustomObjects_c2.h"
GLOBAL(char, g_szTGAName[]);                     /* 5BDAD0 */
GLOBAL(BitmapTGA, g_EmptyTGA);                   /* 3A3F14 */
GLOBAL(void *, CommandButtonHighlight_vtbl[]);   /* 35FA7C */
GLOBAL(void *, FileInputStream_vtbl[]);          /* 343BAC */
GLOBAL(const int, sTFValidClassInts[]);          /* 380C60 */
GLOBAL(int, g_iTrainingTeam);
#define PC_RANDOM 10
/* the handler of the mouse over a button (vgui_TeamFortressViewport.h: CHandler_CommandButtonHighlight : CHandler_ButtonHighlight) */
typedef struct { void **vtbl; Button *m_pButton; CommandButton *m_pCommandButton; } CommandButtonHighlight;
void Label_setText(Label *self, const char *format, ...); void Label_paint(Label *self); void Label_recomputeMinimumSize(Label *self);
void CCommandMenu_ClearButtonsOfArmedState(CCommandMenu *self); CommandButton *CCommandMenu_FindButtonWithSubmenu(CCommandMenu *self, CCommandMenu *pSubMenu);
void CounterStrikeViewport_HideVGUIMenu(CounterStrikeViewport *self); void CounterStrikeViewport_HideCommandMenu(CounterStrikeViewport *self);
BitmapTGA *BitmapTGA_Construct(BitmapTGA *self);
void *fopen(const char *, const char *); char *strncpy(char *, const char *, unsigned);
BitmapTGA *vgui_LoadTGA(const char *pFilename);

/* ---- pictures ---- */
/* 1DAAF0: GetTGANameForRes - "%d_name": the file for this screen width */
char *GetTGANameForRes(const char *pszName)
{
    char sz[256];

    sprintf(sz, pszName, g_iScreenWidth);
    sprintf(g_szTGAName, "gfx/vgui/%s.tga", sz);
    return g_szTGAName;
}

/* 1DAB40: LoadTGAForRes - loads a .tga file and returns a pointer to the VGUI tga object */
BitmapTGA *LoadTGAForRes(const char *pImageName)
{
    char sz[256];

    sprintf(sz, "%%d_%s", pImageName);
    return vgui_LoadTGA(GetTGANameForRes(sz));
}

/* 1F68A0: vgui_LoadTGA - the Xbox has no TGA files: always the same empty picture */
BitmapTGA *vgui_LoadTGA(const char *pFilename) { return &g_EmptyTGA; }

/* setContentFitted(true), then the picture */
static inline void CImageLabel_init(CImageLabel *self, const char *pImageName)
{
    self->vtbl = CImageLabel_vtbl;
    self->_contentFitted = TRUE;
    Label_recomputeMinimumSize((Label *)self);
    V_Panel_repaint(self);
    self->m_pTGA = LoadTGAForRes(pImageName);
    self->_image = (Image *)self->m_pTGA;
    V_Label_recomputeMinimumSize(self);
    V_Panel_repaint(self);
}

/* 1DB0A0: CImageLabel_Construct */
CImageLabel *CImageLabel_Construct(void *mem, const char *pImageName, int x, int y)
{
    CImageLabel *self = mem;

    Panel_Construct(self, x, y, 10, 10);
    self->vtbl = Label_vtbl;
    Label_init((Label *)self, 1, "", TRUE);
    CImageLabel_init(self, pImageName);
    return self;
}

/* 1DB110: CImageLabel_Construct_Size */
CImageLabel *CImageLabel_Construct_Size(void *mem, const char *pImageName, int x, int y, int wide, int tall)
{
    CImageLabel *self = mem;

    Panel_Construct(self, x, y, wide, tall);
    self->vtbl = Label_vtbl;
    Label_init((Label *)self, 1, "", FALSE);
    CImageLabel_init(self, pImageName);
    return self;
}

/* 1DB190: CImageLabel_getImageWide - image size */
int CImageLabel_getImageWide(CImageLabel *self)
{
    int wide, tall;

    if (!self->m_pTGA)
        return 1;
    V_Image_getSize(self->m_pTGA, &wide, &tall);
    return wide;
}

/* 1DB1C0: CImageLabel_getImageTall */
int CImageLabel_getImageTall(CImageLabel *self)
{
    int wide, tall;

    if (!self->m_pTGA)
        return 1;
    V_Image_getSize(self->m_pTGA, &wide, &tall);
    return tall;
}

/* 1DB1F0: CImageLabel_LoadImage */
void CImageLabel_LoadImage(CImageLabel *self, const char *pImageName)
{
    if (self->m_pTGA)
        free(self->m_pTGA);
    self->m_pTGA = LoadTGAForRes(pImageName);    /* load the image */
    if (!self->m_pTGA) {                         /* we didn't find a matching image file for this resolution, so load the file from the mod directory (cannot happen here) */
        char sz[256];
        FileInputStream *fis;
        BitmapTGA *tga;

        sprintf(sz, "%s/%s", gEngfuncs.pfnGetGameDirectory(), pImageName);
        fis = malloc(sizeof(FileInputStream));
        if (fis) {
            fis->vtbl = FileInputStream_vtbl;
            fis->_fp = fopen(sz, "rb");
        }
        tga = malloc(sizeof(BitmapTGA));
        self->m_pTGA = tga ? BitmapTGA_Construct(tga) : NULL;
        V_InputStream_closeQuietly(fis);
    }
    if (self->m_pTGA) {
        int w, t, wide;

        V_Image_getSize(self->m_pTGA, &w, &t);
        t = (int)(408 / (xreal)(unsigned)g_iScreenHeight * t + 17.5f);
        wide = (int)(544 / (xreal)(unsigned)g_iScreenWidth * w + 24.5f);
        V_Panel_setSize(self, wide, t);
        V_Label_setImage(self, self->m_pTGA);
    }
}

/* ---- CommandButton ---- */
/* 1DACE0: CommandButton_init */
void CommandButton_init(CommandButton *self)
{
    self->m_pSubMenu = NULL;
    self->m_pSubLabel = NULL;
    self->m_pParentMenu = NULL;
    V_Panel_setFgColor_Scheme(self, sc_primary1);        /* set text color to orange */
    V_Label_setContentAlignment(self, a_west);   /* left align */
    if (!self->m_bNoHighlight) {                 /* add the Highlight signal */
        CommandButtonHighlight *signal = malloc(sizeof(CommandButtonHighlight));

        if (signal) {
            signal->m_pButton = (Button *)self;
            signal->vtbl = CommandButtonHighlight_vtbl;
            signal->m_pCommandButton = self;
        }
        V_Panel_addInputSignal(self, signal);
    }
    self->m_cBoundKey = 0;                       /* not bound to any button yet */
}

static inline void CommandButton_CopyText(CommandButton *self, const char *text)
{
    strncpy(self->m_sMainText, text, sizeof(self->m_sMainText));
    self->m_sMainText[sizeof(self->m_sMainText) - 1] = 0;
    CommandButton_RecalculateText(self);
}

/* 1DAB90: CommandButton_Construct_NoFlat */
CommandButton *CommandButton_Construct_NoFlat(void *mem, const char *text, int x, int y, int wide, int tall, int bNoHighlight)
{
    CommandButton *self = (CommandButton *)Button_Construct(mem, "", x, y, wide, tall);

    self->vtbl = CommandButton_vtbl;
    self->m_iPlayerClass = 0;
    self->m_bNoHighlight = bNoHighlight;
    self->m_bFlat = FALSE;
    CommandButton_init(self);
    CommandButton_CopyText(self, text);
    return self;
}

/* 1DAC00: CommandButton_Construct_Class */
CommandButton *CommandButton_Construct_Class(void *mem, int iPlayerClass, const char *text, int x, int y, int wide, int tall, int bFlat)
{
    CommandButton *self = (CommandButton *)Button_Construct(mem, "", x, y, wide, tall);

    self->vtbl = CommandButton_vtbl;
    self->m_iPlayerClass = iPlayerClass;
    self->m_bNoHighlight = FALSE;
    self->m_bFlat = bFlat;
    CommandButton_init(self);
    CommandButton_CopyText(self, text);
    return self;
}

/* 1DAC70: CommandButton_Construct */
CommandButton *CommandButton_Construct(void *mem, const char *text, int x, int y, int wide, int tall, int bNoHighlight, int bFlat)
{
    CommandButton *self = (CommandButton *)Button_Construct(mem, "", x, y, wide, tall);

    self->vtbl = CommandButton_vtbl;
    self->m_iPlayerClass = 0;
    self->m_bFlat = bFlat;
    self->m_bNoHighlight = bNoHighlight;
    CommandButton_init(self);
    CommandButton_CopyText(self, text);
    return self;
}

/* 1DAD60: CommandButton_RecalculateText - prepends the button text with the current bound key; if no bound key, then a clear space ' ' instead */
void CommandButton_RecalculateText(CommandButton *self)
{
    char szBuf[128];

    if (self->m_cBoundKey != 0) {
        if (self->m_cBoundKey == NO_KEY)
            strcpy_(szBuf, self->m_sMainText);
        else
            sprintf(szBuf, "  %c  %s", self->m_cBoundKey, self->m_sMainText);
    } else
        sprintf(szBuf, "     %s", self->m_sMainText);        /* just draw a space if no key bound */
    szBuf[31] = 0;
    Label_setText((Label *)self, szBuf);
}

/* 1DAE00: CommandButton_setText */
void CommandButton_setText(CommandButton *self, const char *text) { CommandButton_CopyText(self, text); }

/* 1DAE30: CommandButton_paint */
void CommandButton_paint(CommandButton *self)
{
    if (self->m_pSubLabel) {                     /* make the sub label paint the same as the button: PushDown() or PushUp() */
        *(int *)&self->m_pSubLabel->_text = V_Button_isSelected(self) & 0xFF ? TRUE : FALSE;
        V_Panel_repaint(self->m_pSubLabel);
    }
    /* draw armed button text in white */
    if (V_Button_isArmed(self) && !self->m_bFlat)
        V_Panel_setFgColor_Scheme(self, sc_secondary2);
    else
        V_Panel_setFgColor_Scheme(self, sc_primary1);
    Label_paint((Label *)self);
}

/* the frame and the background use the colours of the scheme, or grey while the button is disabled */
static inline void SetSchemeOrGrey(CommandButton *self, int enabled, int schemeColor)
{
    if (enabled)
        V_Panel_drawSetColor_Scheme(self, schemeColor);
    else
        V_Panel_drawSetColor_RGBA(self, 128, 128, 128, 128);
}

/* 1DAEB0: CommandButton_paintBackground */
void CommandButton_paintBackground(CommandButton *self)
{
    int enabled = V_Panel_isEnabled(self) & 0xFF;

    if (self->m_bFlat) {
        if (V_Button_isArmed(self)) {
            SetSchemeOrGrey(self, enabled, sc_secondary1);
            V_Panel_drawOutlinedRect(self, 0, 0, self->_size[0], self->_size[1]);
        }
        return;
    }
    if (V_Button_isArmed(self)) {
        SetSchemeOrGrey(self, enabled, sc_primary2);
        V_Panel_drawFilledRect(self, 0, 0, self->_size[0], self->_size[1]);
    }
    SetSchemeOrGrey(self, enabled, sc_secondary1);
    V_Panel_drawOutlinedRect(self, 0, 0, self->_size[0], self->_size[1]);
}

/* 1DAFC0: CommandButton_cursorEntered - highlights the current button, and all its parent menus */
void CommandButton_cursorEntered(CommandButton *self)
{
    CCommandMenu *pParentMenu = self->m_pParentMenu;

    if (pParentMenu) {                           /* unarm all the other buttons in this menu */
        CCommandMenu *pCParent;

        CCommandMenu_ClearButtonsOfArmedState(pParentMenu);
        pCParent = pParentMenu->m_pParentMenu;   /* make all our higher buttons armed */
        if (pCParent)
            CommandButton_cursorEntered(CCommandMenu_FindButtonWithSubmenu(pCParent, pParentMenu));
    }
    V_Button_setArmed(self, TRUE);               /* arm ourselves */
}

/* 1DB000: ClassButton_IsNotValid - returns true if the player is not allowed to be this class */
int ClassButton_IsNotValid(ClassButton *self)
{
    if (self->m_iClass == -1)                    /* the main ChangeClass button: remove it if the player's only able to be civilians */
        return gViewPort->m_iValidClasses[g_iTrainingTeam] == -1;
    /* is it an illegal class? */
    if ((gViewPort->m_iValidClasses[0] & sTFValidClassInts[self->m_iClass]) || (gViewPort->m_iValidClasses[g_iTrainingTeam] & sTFValidClassInts[self->m_iClass]))
        return TRUE;
    /* only check current class if they've got autokill on */
    if (CVAR_GET_FLOAT_CL("hud_classautokill") != 0) {
        if ((gViewPort->m_iRandomPC && self->m_iClass == PC_RANDOM) || (!gViewPort->m_iRandomPC && self->m_iClass == g_iPlayerClass))        /* is it the player's current class? */
            return TRUE;
    }
    return FALSE;
}

/* 1DB380: CCommandMenu_paintBackground */
void CCommandMenu_paintBackground(CCommandMenu *self)
{
    if (self->m_iSpectCmdMenu)                   /* transparent black background */
        V_Panel_drawSetColor_RGBA(self, 0, 0, 0, 64);
    else
        V_Panel_drawSetColor_Scheme(self, sc_primary3);
    V_Panel_drawFilledRect(self, 0, 0, self->_size[0], self->_size[1]);
}

/* 1DB3D0: CMenuHandler_StringCommandClassSelect_actionPerformed */
void CMenuHandler_StringCommandClassSelect_actionPerformed(CMenuHandler_StringCommandClassSelect *self, Panel *panel)
{
    gEngfuncs.pfnClientCmd(self->m_pszCommand);
    if (self->m_iCloseVGUIMenu)
        CounterStrikeViewport_HideVGUIMenu(gViewPort);
    else
        CounterStrikeViewport_HideCommandMenu(gViewPort);
    if (CVAR_GET_FLOAT_CL("hud_classautokill") != 0 && g_iPlayerClass != 0)
        gEngfuncs.pfnClientCmd("kill");
}
