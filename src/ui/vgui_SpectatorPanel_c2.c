/* vgui_SpectatorPanel_c2.c: the bars above and below the picture of a spectator (hlsdk cl_dll/vgui_SpectatorPanel.cpp) */
#include "../cl_dll/hud_elements_c2.h"
#include "vgui_CustomObjects_c2.h"
#define SPECTATOR_PANEL_CMD_NONE 0
#define SPECTATOR_PANEL_CMD_OPTIONS 1
#define SPECTATOR_PANEL_CMD_PREVPLAYER 2
#define SPECTATOR_PANEL_CMD_NEXTPLAYER 3
#define SPECTATOR_PANEL_CMD_HIDEMENU 4
#define SPECTATOR_PANEL_CMD_TOGGLE_INSET 5
#define SPECTATOR_PANEL_CMD_CAMERA 6
#define SPECTATOR_PANEL_CMD_PLAYERS 7
#define PANEL_HEIGHT 64
GLOBAL(void *, CTransparentPanel_vtbl[]);        /* 363D48 */
GLOBAL(void *, CSpectatorHandler_Command_vtbl[]);        /* 363D40 */
GLOBAL(void *, SpectatorPanel_vtbl[]);           /* 363F48 */
void Label_paint(Label *self);
void CHudSpectator_FindNextPlayer(CHudSpectator *self, bool_t bReverse); void CHudSpectator_SetModes(CHudSpectator *self, int iNewMainMode, int iNewInsetMode);
void CounterStrikeViewport_ShowCommandMenu(CounterStrikeViewport *self, int menuIndex); void CounterStrikeViewport_HideCommandMenu(CounterStrikeViewport *self);
void CounterStrikeViewport_ShowDuckMessage(const char *text);
void SpectatorPanel_ShowMenu(SpectatorPanel *self, bool_t isVisible);
int CSchemeManager_getSchemeHandle(CSchemeManager *self, const char *schemeName);

/* ---- the buttons ---- */
/* 1D92F0: ColorButton_paintBackground - a frame, no background */
void ColorButton_paintBackground(ColorButton *self)
{
    Color *border = V_Button_isArmed(self) ? self->ArmedBorderColor : self->UnArmedBorderColor;
    int r, g, b, a;

    if (!border)
        return;
    V_Color_getColor_RGBA(border, &r, &g, &b, &a);
    V_Panel_drawSetColor_RGBA(self, r, g, b, a);
    V_Panel_drawOutlinedRect(self, 0, 0, self->_size[0], self->_size[1]);
}

/* 1D9380: ColorButton_paint */
void ColorButton_paint(ColorButton *self)
{
    int armed = V_Button_isArmed(self) & 0xFF;
    Color *color = armed ? self->ArmedColor : self->UnArmedColor;

    if (color) {
        int r, g, b, a;

        V_Color_getColor_RGBA(color, &r, &g, &b, &a);
        V_Panel_setFgColor_RGBA(self, r, g, b, a);
    } else
        V_Panel_setFgColor_Scheme(self, armed ? sc_secondary2 : sc_primary1);
    Label_paint((Label *)self);
}

static inline xreal XScale(void) { return 544 / (xreal)(unsigned)g_iScreenWidth; }
static inline xreal YScale(void) { return 408 / (xreal)(unsigned)g_iScreenHeight; }

/* 1D9460: DropDownButton_Construct - with an arrow at the right that shows that it opens a menu */
ImageButton *DropDownButton_Construct(void *mem, const char *text, int x, int y, int wide, int tall, int bNoHighlight, int bFlat)
{
    ImageButton *self = mem;
    void *image;

    CommandButton_Construct(self, text, x, y, wide, tall, bNoHighlight, bFlat);
    ColorButton_init((ColorButton *)self);
    self->vtbl = ImageButton_vtbl;
    image = malloc(sizeof(CImageLabel));
    if (image) {
        float xs;
        xreal ys = YScale();
        int ix, iy;

        xs = XScale();
        iy = (int)(30 * ys + 17.5f) - 2;         /* YRES(YRES(30) - 2) */
        iy = (int)(iy * ys + 17.5f);
        ix = (int)((xreal)xs * 160 + 24.5f) - 2;
        ix = (int)((xreal)ix * xs + 24.5f);
        self->m_pTGA = CImageLabel_Construct(image, "arrowup", ix, iy);
    } else
        self->m_pTGA = NULL;
    V_Panel_setParent(self->m_pTGA, self);
    V_Panel_setPos(self->m_pTGA, self->_size[0] - V_CImageLabel_getImageWide(self->m_pTGA) - 6, -2);
    V_Panel_setVisible(self->m_pTGA, TRUE);
    return self;
}

/* 1D95E0: ImageButton_setVisible */
void ImageButton_setVisible(ImageButton *self, int state)
{
    V_Panel_setVisible(self->m_pTGA, state);
    self->_visible = state;
}

/* 1D9600: ImageButton_Construct */
ImageButton *ImageButton_Construct(void *mem, const char *pImageName, int x, int y, int wide, int tall, int bNoHighlight, int bFlat)
{
    ImageButton *self = mem;

    CommandButton_Construct(self, " ", x, y, wide, tall, bNoHighlight, bFlat);
    ColorButton_init((ColorButton *)self);
    self->vtbl = ImageButton_vtbl;
    self->m_pTGA = newImageLabel_Size(pImageName, 1, 1, wide - 2, tall - 2);
    V_Panel_setParent(self->m_pTGA, self);
    V_Panel_setVisible(self->m_pTGA, TRUE);
    return self;
}

/* 1D96D0: CTransparentPanel_paintBackground */
void CTransparentPanel_paintBackground(CTransparentPanel *self)
{
    if (self->m_iTransparency) {
        V_Panel_drawSetColor_RGBA(self, 0, 0, 0, self->m_iTransparency);
        V_Panel_drawFilledRect(self, 0, 0, self->_size[0], self->_size[1]);
    }
}

/* ---- the panel ---- */
/* 1D9740: SpectatorPanel_ActionSignal */
void SpectatorPanel_ActionSignal(SpectatorPanel *self, int cmd)
{
    switch (cmd) {
    case SPECTATOR_PANEL_CMD_NONE:
        break;
    case SPECTATOR_PANEL_CMD_PREVPLAYER:
        CHudSpectator_FindNextPlayer(&gHUD.m_Spectator, FALSE);
        break;
    case SPECTATOR_PANEL_CMD_NEXTPLAYER:
        CHudSpectator_FindNextPlayer(&gHUD.m_Spectator, TRUE);
        break;
    case SPECTATOR_PANEL_CMD_PLAYERS:
        CounterStrikeViewport_ShowCommandMenu(gViewPort, gViewPort->m_PlayerMenu);
        break;
    case SPECTATOR_PANEL_CMD_HIDEMENU:
        SpectatorPanel_ShowMenu(self, FALSE);
        break;
    case SPECTATOR_PANEL_CMD_TOGGLE_INSET:
        CHudSpectator_SetModes(&gHUD.m_Spectator, -1, 0);
        break;
    default:
        gEngfuncs.Con_DPrintf("Unknown SpectatorPanel ActionSingal %i.\n", cmd);
        break;
    }
}

/* 1D9710: CSpectatorHandler_Command_actionPerformed */
void CSpectatorHandler_Command_actionPerformed(CSpectatorHandler_Command *self, Panel *panel) { SpectatorPanel_ActionSignal(self->m_pFather, self->m_iCommand); }

/* 1D9720: SpectatorPanel_ScalarDeletingDtor */
void *SpectatorPanel_ScalarDeletingDtor(SpectatorPanel *self, int flags)
{
    self->vtbl = SpectatorPanel_vtbl;
    if (flags & 1)
        free(self);
    return self;
}

static inline CSpectatorHandler_Command *newCommandHandler(SpectatorPanel *panel, int cmd)
{
    CSpectatorHandler_Command *handler = malloc(sizeof(CSpectatorHandler_Command));

    if (handler) {
        handler->vtbl = CSpectatorHandler_Command_vtbl;
        handler->m_pFather = panel;
        handler->m_iCommand = cmd;
    }
    return handler;
}

/* the signal and the colours that all the buttons have */
static void SetupButton(ColorButton *button, SpectatorPanel *panel, int cmd)
{
    button->m_cBoundKey = NO_KEY;
    CommandButton_RecalculateText((CommandButton *)button);
    V_Button_addActionSignal(button, newCommandHandler(panel, cmd));
    button->UnArmedBorderColor = newColor(59, 58, 34, 48);
    button->ArmedBorderColor = newColor(194, 202, 54, 0);
    button->UnArmedColor = newColor(143, 143, 54, 0);
    button->ArmedColor = newColor(194, 202, 54, 0);
}

static CTransparentPanel *newTransparentPanel(int transparency, int x, int y, int wide, int tall)
{
    CTransparentPanel *panel = malloc(sizeof(CTransparentPanel));

    if (!panel)
        return NULL;
    Panel_Construct(panel, x, y, wide, tall);
    panel->vtbl = CTransparentPanel_vtbl;
    panel->m_iTransparency = transparency;
    return panel;
}

static Label *newLabelAt(const char *text, int x, int y, int wide, int tall)
{
    Label *label = malloc(sizeof(Label));

    if (!label)
        return NULL;
    Panel_Construct(label, x, y, wide, tall);
    label->vtbl = Label_vtbl;
    Label_init(label, strlen_(text) + 1, text, FALSE);
    return label;
}

/* a text in the colour and the font of the team information */
static void SetupTeamInfoLabel(Label *label, CSchemeManager *schemes, int hScheme)
{
    V_Label_setFont_Font(label, hScheme < schemes->m_iNumSchemes ? schemes->m_pSchemeList[hScheme].font : schemes->m_pSchemeList[0].font);
    V_Panel_setPaintBackgroundEnabled(label, FALSE);
    V_Panel_setFgColor_RGBA(label, 143, 143, 54, 0);
    V_Label_setContentAlignment(label, a_west);
}

static ColorButton *newDropDownButton(const char *text, int localise, int x, int y, int wide, int tall)
{
    void *mem = malloc(sizeof(ImageButton));

    if (!mem)
        return NULL;
    if (localise)
        text = BufferedLocaliseText(text);
    return (ColorButton *)DropDownButton_Construct(mem, text, x, y, wide, tall, FALSE, FALSE);
}

static ColorButton *newImageButton(const char *name, int x, int y, int wide, int tall)
{
    void *mem = malloc(sizeof(ImageButton));

    return mem ? (ColorButton *)ImageButton_Construct(mem, name, x, y, wide, tall, FALSE, FALSE) : NULL;
}

/* 1D97E0: SpectatorPanel_Initialize */
void SpectatorPanel_Initialize(SpectatorPanel *self)
{
    int x, y, wide, tall, i, hSmallScheme;
    CSchemeManager *schemes;
    void *mem;

    V_Panel_getBounds(self, &x, &y, &wide, &tall);
    schemes = &gViewPort->m_SchemeManager;
    hSmallScheme = CSchemeManager_getSchemeHandle(schemes, "Team Info Text");
    self->m_TopBorder = newTransparentPanel(64, 0, 0, 576, PANEL_HEIGHT);
    self->m_BottomBorder = newTransparentPanel(64, 0, 368, 576, PANEL_HEIGHT);
    V_Panel_setPaintBackgroundEnabled(self, FALSE);

    /* the top bar: name of the server, time, scores */
    self->m_ExtraInfo = newLabelAt("Extra Info", 0, 0, wide, PANEL_HEIGHT);
    SetupTeamInfoLabel(self->m_ExtraInfo, schemes, hSmallScheme);
    self->m_TimerImage = newImageLabel_Size("timer", 0, 0, 14, 14);
    self->m_TopBanner = newImageLabel_Size("banner", 0, 0, 256, 64);
    self->m_CurrentTime = newLabelAt("00:00", 0, 0, wide, PANEL_HEIGHT);
    SetupTeamInfoLabel(self->m_CurrentTime, schemes, hSmallScheme);
    mem = malloc(sizeof(Panel));
    self->m_Separator = mem ? Panel_Construct(mem, 0, 0, 64, 96) : NULL;
    V_Panel_setFgColor_RGBA(self->m_Separator, 59, 58, 34, 48);
    V_Panel_setBgColor_RGBA(self->m_Separator, 59, 58, 34, 48);
    for (i = 0; i < 2; i++) {
        self->m_TeamScores[i] = newLabelAt("   ", 0, 0, wide, PANEL_HEIGHT);
        SetupTeamInfoLabel(self->m_TeamScores[i], schemes, hSmallScheme);
        V_Panel_setVisible(self->m_TeamScores[i], FALSE);
    }

    /* the bottom bar: the buttons */
    self->m_OptionButton = newDropDownButton("#SPECT_OPTIONS", TRUE, 15, 6, 96, 20);
    V_Label_setContentAlignment(self->m_OptionButton, a_center);
    SetupButton(self->m_OptionButton, self, SPECTATOR_PANEL_CMD_OPTIONS);
    self->m_CamButton = newDropDownButton("#CAM_OPTIONS", TRUE, 329, 6, 200, 20);
    V_Label_setContentAlignment(self->m_CamButton, a_center);
    SetupButton(self->m_CamButton, self, SPECTATOR_PANEL_CMD_CAMERA);
    self->m_PrevPlayerButton = newImageButton("arrowleft", 126, 6, 24, 20);
    V_Label_setContentAlignment(self->m_PrevPlayerButton, a_center);
    SetupButton(self->m_PrevPlayerButton, self, SPECTATOR_PANEL_CMD_PREVPLAYER);
    self->m_NextPlayerButton = newImageButton("arrowright", 290, 6, 24, 20);
    V_Label_setContentAlignment(self->m_NextPlayerButton, a_center);
    SetupButton(self->m_NextPlayerButton, self, SPECTATOR_PANEL_CMD_NEXTPLAYER);
    self->m_BottomMainButton = newDropDownButton("Spectator Bottom", FALSE, 157, 6, 126, 20);
    V_Panel_setPaintBackgroundEnabled(self->m_BottomMainButton, FALSE);
    V_Panel_setFgColor_Scheme(self->m_BottomMainButton, sc_primary1);
    V_Label_setContentAlignment(self->m_BottomMainButton, a_center);
    mem = malloc(sizeof(LineBorder));
    V_Panel_setBorder(self->m_BottomMainButton, mem ? LineBorder_Construct(mem, COLOR_RGBA(59, 58, 34, 48)) : NULL);
    SetupButton(self->m_BottomMainButton, self, SPECTATOR_PANEL_CMD_PLAYERS);
    self->m_BottomMainLabel = newLabelAt("Spectator Bottom", 157, 6, 126, 20);
    V_Panel_setPaintBackgroundEnabled(self->m_BottomMainLabel, FALSE);
    V_Panel_setFgColor_Scheme(self->m_BottomMainLabel, sc_primary1);
    V_Label_setContentAlignment(self->m_BottomMainLabel, a_center);
    V_Panel_setBorder(self->m_BottomMainLabel, NULL);
    V_Panel_setVisible(self->m_BottomMainLabel, FALSE);

    mem = malloc(sizeof(ColorButton));           /* the button that covers the small picture in the corner */
    if (mem) {
        self->m_InsetViewButton = (ColorButton *)CommandButton_Construct(mem, "", 2, 2, 240, 180, FALSE, FALSE);
        self->m_InsetViewButton->vtbl = ColorButton_vtbl;
        ColorButton_init(self->m_InsetViewButton);
    } else
        self->m_InsetViewButton = NULL;
    SetupButton(self->m_InsetViewButton, self, SPECTATOR_PANEL_CMD_TOGGLE_INSET);

    self->m_menuVisible = FALSE;
    self->m_insetVisible = FALSE;
    V_Panel_setVisible(self->m_CamButton, FALSE);
    V_Panel_setVisible(self->m_OptionButton, FALSE);
    V_Panel_setVisible(self->m_NextPlayerButton, FALSE);
    V_Panel_setVisible(self->m_PrevPlayerButton, FALSE);
    V_Panel_setVisible((Panel *)self->m_TopBanner, FALSE);
    V_Panel_setVisible(self->m_ExtraInfo, FALSE);
    V_Panel_setVisible(self->m_Separator, FALSE);
    V_Panel_setVisible(self->m_TimerImage, FALSE);
}

/* 1DA6F0: SpectatorPanel_ShowMenu */
void SpectatorPanel_ShowMenu(SpectatorPanel *self, bool_t isVisible)
{
    V_Panel_setVisible(self->m_OptionButton, isVisible);
    V_Button_setArmed(self->m_OptionButton, FALSE);
    V_Panel_setVisible(self->m_CamButton, isVisible);
    V_Button_setArmed(self->m_CamButton, FALSE);
    V_Panel_setVisible(self->m_NextPlayerButton, isVisible);
    V_Button_setArmed(self->m_NextPlayerButton, FALSE);
    V_Panel_setVisible(self->m_PrevPlayerButton, isVisible);
    V_Button_setArmed(self->m_PrevPlayerButton, FALSE);
    if (!isVisible) {
        int iLabelSizeX, iLabelSizeY;

        V_Panel_setVisible(self->m_BottomMainLabel, TRUE);
        V_Panel_setVisible(self->m_BottomMainButton, FALSE);
        V_Panel_getSize(self->m_BottomMainLabel, &iLabelSizeX, &iLabelSizeY);
        V_Panel_setPos(self->m_BottomMainLabel, 272 - iLabelSizeX / 2, 6);
        CounterStrikeViewport_HideCommandMenu(gViewPort);
        if (self->m_menuVisible && V_Panel_isVisible(self) & 0xFF)
            CounterStrikeViewport_ShowDuckMessage(BufferedLocaliseText("#Spec_Duck"));
    } else {
        V_Panel_setPos(self->m_BottomMainButton, 157, 6);
        V_Panel_setVisible(self->m_BottomMainLabel, FALSE);
        V_Panel_setVisible(self->m_BottomMainButton, TRUE);
    }
    self->m_menuVisible = isVisible;
}

/* 1DA840: GetSpectatorLabel */
const char *GetSpectatorLabel(int iMode)
{
    switch (iMode) {
    case 1: return "#OBS_CHASE_LOCKED";
    case 2: return "#OBS_CHASE_FREE";
    case 3: return "#OBS_ROAMING";
    case 4: return "#OBS_IN_EYE";
    case 5: return "#OBS_MAP_FREE";
    case 6: return "#OBS_MAP_CHASE";
    }
    return "#OBS_NONE";
}

/* 1DA920: SpectatorPanel_UpdateTopBar - time, server and scores at the right end of the bar at the top */
void SpectatorPanel_UpdateTopBar(SpectatorPanel *self)
{
    int offset = gHUD.m_Spectator.m_OverviewData.insetWindowWidth + gHUD.m_Spectator.m_OverviewData.insetWindowX + 2;
    int visible = gHUD.m_Spectator.m_drawstatus->value != 0;
    int infoWide, infoTall, timeWide, timeTall, x, i;

    V_Panel_setVisible(self->m_ExtraInfo, visible);
    V_Panel_setVisible(self->m_TimerImage, visible);
    V_Panel_setVisible(self->m_CurrentTime, visible);
    V_Panel_setVisible(self->m_Separator, visible);
    for (i = 0; i < 2; i++)
        V_Panel_setVisible(self->m_TeamScores[i], visible);
    if (!visible)
        return;
    V_Label_getTextSize(self->m_ExtraInfo, &infoWide, &infoTall);
    V_Label_getTextSize(self->m_CurrentTime, &timeWide, &timeTall);
    timeWide += 31;                              /* with the picture of the clock; to the next multiple of 15, so that it does not jump about */
    timeWide += 15 - timeWide % 15;
    if (timeWide > infoWide)
        infoWide = timeWide;
    x = 529 - offset - infoWide;
    V_Panel_setBounds(self->m_ExtraInfo, x, 15, infoWide, infoTall);
    V_Panel_setBounds(self->m_TimerImage, x, infoTall + 15, 31, 16);
    V_Panel_setBounds(self->m_CurrentTime, x + 31, infoTall + 15, timeWide, timeTall);
    V_Panel_setPos(self->m_Separator, 507 - infoWide - offset, 5);
    V_Panel_setSize(self->m_Separator, 1, 54);
    for (i = 0; i < 2; i++) {
        int wide, tall;

        V_Label_getTextSize(self->m_TeamScores[i], &wide, &tall);
        V_Panel_setBounds(self->m_TeamScores[i], 499 - wide - infoWide - offset, tall * i + 15, wide, tall);
    }
}

/* 1DA890: SpectatorPanel_EnableInsetView */
void SpectatorPanel_EnableInsetView(SpectatorPanel *self)
{
    if (gEngfuncs.IsSpectateOnly()) {
        V_Panel_setVisible((Panel *)self->m_TopBanner, FALSE);
        V_Panel_setPos((Panel *)self->m_TopBanner, 0, 0);
    } else
        V_Panel_setVisible((Panel *)self->m_TopBanner, FALSE);
    V_Panel_setBounds(self->m_TopBorder, 0, 0, 576, PANEL_HEIGHT);
    V_Panel_setVisible(self->m_InsetViewButton, FALSE);
    SpectatorPanel_UpdateTopBar(self);
    V_CommandButton_setText(self->m_CamButton, BufferedLocaliseText(GetSpectatorLabel(g_iUser1)));
}
