/* hud_redraw_c2.c - drawing the HUD: every frame, numbers and texts (hlsdk cl_dll/hud_redraw.cpp, hud_update.cpp) */
#include "hud_c2.h"
#define MAX_LOGO_FRAMES 56
#define HUD_WIDTH 544
GLOBAL(int, grgLogoFrame[MAX_LOGO_FRAMES]);  /* 380AB0 */
GLOBAL(int, g_flShotTime);                   /* 5BDAAC */
GLOBAL(int, g_bHasSuit);                     /* 552C94 */
GLOBAL(int, g_bLockScoreboard);
GLOBAL(cvar_t *, sensitivity);
GLOBAL(char, g_Environment[]);
GLOBAL(char, g_szMoneyNumber[]);             /* 5C4BD4 */
GLOBAL(byte, g_bFontsLoaded);                /* 552049 */
GLOBAL(char, g_FontMap[]);                   /* 553920 */
typedef unsigned short wchar16;
float HUD_GetFOV(void); void ScorePanel_Open(void *self); void DrawSniperScope(void);
void CounterStrikeViewport_HideCommandMenu(CounterStrikeViewport *self); void CounterStrikeViewport_HideScoreBoard(CounterStrikeViewport *self); void CounterStrikeViewport_ShowScoreBoard(CounterStrikeViewport *self); void CounterStrikeViewport_UpdateSpectatorPanel(CounterStrikeViewport *self);
int LoadSprite(const char *pszName);
void Materials_LoadMap(void); void CEnvironment_CheckGrass(void *self);
const wchar16 *UI_Localize(const char *text); void LoadFonts(void); void **FontMap_Index(void *map, const int *key); int Font_GetTextExtent(void *font, const wchar16 *text, float *width, float *height, int firstLineOnly);
float XFont_DrawText(const wchar16 *text, int flags, float x, float y, int r, int g, int b, int a, int width, int bShadow);
int CHud_DrawHudStringReverse(const char *szIt, int xpos, int ypos, int iMinX, int r, int g, int b);

/* 1AE260: GetSpriteList - finds and returns the matching sprite name 'psz' and resolution 'iRes' in the given sprite list 'pList' */
client_sprite_t *GetSpriteList(client_sprite_t *pList, const char *psz, int iCount, int iRes)
{
    client_sprite_t *p = pList;
    int i = iCount;
    if (!pList)
        return NULL;
    while (i--) {
        if (!strcmp_(psz, p->szName) && p->iRes == iRes)
            return p;
        p++;
    }
    return NULL;
}

/* what the buy menu asks for; the slots count from 1.  1AE2D0: HUD_HasAmmoInSlot - the weapon at a position of a slot has at least so much ammunition */
byte HUD_HasAmmoInSlot(int iSlot, int iSlotPos, int iCount)
{
    WEAPON *p = WeaponsResource_GetFirstPos(gWR, --iSlot);
    while (p) {
        if (p->iSlotPos == iSlotPos && CountAmmo(p->iAmmoType) >= iCount)
            return TRUE;
        p = WeaponsResource_GetNextActivePos(iSlot, p->iSlotPos);
    }
    return FALSE;
}

/* 1AE360: HUD_HasGun - a primary weapon or pistol */
byte HUD_HasGun(int iId)
{
    int slot, pos;
    for (slot = 0; slot < 2; slot++)
        for (pos = 0; pos <= MAX_WEAPON_POSITIONS; pos++)
            if (g_rgWeaponSlots[slot][pos] && g_rgWeaponSlots[slot][pos]->iId == iId)
                return TRUE;
    return FALSE;
}

static inline WEAPON *HUD_FirstWeapon(int iSlot)
{
    int pos;
    for (pos = 0; pos <= MAX_WEAPON_POSITIONS; pos++)
        if (g_rgWeaponSlots[iSlot - 1][pos])
            return g_rgWeaponSlots[iSlot - 1][pos];
    return NULL;
}

/* 1AE3A0: HUD_GetWeaponInSlot */
int HUD_GetWeaponInSlot(int iSlot)
{
    WEAPON *p = HUD_FirstWeapon(iSlot);
    return p ? p->iId : 0;
}

/* 1AE3D0: HUD_NeedsAmmo */
int HUD_NeedsAmmo(int iSlot)
{
    WEAPON *p = HUD_FirstWeapon(iSlot);
    if (!p || p->iAmmoType == -1)
        return FALSE;
    return CountAmmo(p->iAmmoType) < p->iMax1;
}

/* the field of view of the camera in the game's own default, at least 90 */
static inline int CHud_DefaultFOV(const CHud *self) { return (int)(self->m_pCvarDefaultFOV->value > 90 ? self->m_pCvarDefaultFOV->value : 90.0f); }

/* 1AE430: CHud_Think */
void CHud_Think(CHud *self)
{
    int newfov;
    HUDLIST *pList;
    for (pList = self->m_pHudList; pList; pList = pList->pNext)
        if (pList->p->m_iFlags & HUD_ACTIVE)
            V_CHudBase_Think(pList->p);

    newfov = (int)HUD_GetFOV();
    self->m_iFOV = newfov ? newfov : (int)self->m_pCvarDefaultFOV->value;
    if (self->m_iFOV == self->m_pCvarDefaultFOV->value)      /* the clients fov is actually set in the client data update section of the hud */
        self->m_flMouseSensitivity = 0;      /* reset to saved sensitivity */
    else                                     /* set a new sensitivity that is proportional to the change from the FOV default */
        self->m_flMouseSensitivity = (xreal)CVAR_GET_FLOAT_CL("zoom_sensitivity_ratio") * ((xreal)newfov / self->m_pCvarDefaultFOV->value * sensitivity->value);
    if (self->m_iFOV == 0)                   /* think about default fov */
        self->m_iFOV = CHud_DefaultFOV(self);

    if (gEngfuncs.IsSpectateOnly()) {
        if (g_iUser1 == OBS_IN_EYE && g_iUser2)
            self->m_iFOV = g_iUser2 <= gEngfuncs.GetMaxClients() ? self->m_iObserverFOV[g_iUser2] : CHud_DefaultFOV(self);
        else
            self->m_iFOV = (int)self->m_pCvarDefaultFOV->value;
    }

    /* Xbox: a new level: its material and environment data */
    if (self->m_flNextLevelCheck != 0 && self->m_flNextLevelCheck <= self->m_flTime && strlen_(gEngfuncs.pfnGetLevelName())) {
        if (strcmp_(gEngfuncs.pfnGetLevelName(), self->m_szLevelName)) {
            strcpy_(self->m_szLevelName, gEngfuncs.pfnGetLevelName());
            Materials_LoadMap();
            CEnvironment_CheckGrass(g_Environment);
        } else
            self->m_flNextLevelCheck = (xreal)self->m_flTime + 0.1;
        if (!strcmp_(gEngfuncs.pfnGetLevelName(), self->m_szLevelName))
            self->m_flNextLevelCheck = 0;
    }
    TimedList_RemoveOld(&g_Shells, self->m_flTime);
    TimedList_RemoveOld(&g_SmokePuffs, self->m_flTime);
}

/* against cheats: some variables must have harmless values, or the player is thrown out (the commands of the PC version) */
static inline void CHud_CheckCvars(void)
{
    char kill[] = "kill\n", disconnect[] = "disconnect\n";
    xreal pitch;
    if (CVAR_GET_FLOAT_CL("cl_pitchup") != 89) {
        gEngfuncs.pfnClientCmd("cl_pitchup 89\n");
        gEngfuncs.pfnClientCmd(kill);
        gEngfuncs.pfnClientCmd(disconnect);
    }
    if (CVAR_GET_FLOAT_CL("cl_pitchdown") != 89) {
        gEngfuncs.pfnClientCmd("cl_pitchdown 89\n");
        gEngfuncs.pfnClientCmd(kill);
        gEngfuncs.pfnClientCmd(disconnect);
    }
    if (CVAR_GET_FLOAT_CL("sensitivity") < 1)
        gEngfuncs.pfnClientCmd("sensitivity 1\n");
    if (CVAR_GET_FLOAT_CL("lightgamma") != 2.5) {
        gEngfuncs.pfnClientCmd("lightgamma 2.5\n");
        gEngfuncs.pfnClientCmd(kill);
    }
    if (CVAR_GET_FLOAT_CL("direct") < 0.8) {
        gEngfuncs.pfnClientCmd("direct 0.9\n");
        gEngfuncs.pfnClientCmd(kill);
    }
    pitch = CVAR_GET_FLOAT_CL("m_pitch");
    if (pitch < 0.022 && pitch >= 0)
        gEngfuncs.pfnClientCmd("m_pitch 0.022\n");
    else if (pitch > -0.022 && pitch < 0)
        gEngfuncs.pfnClientCmd("m_pitch -0.022\n");
}

/* 1AE680: CHud_Redraw - step through the local data, placing the appropriate graphics & text as appropriate; returns 1 if they've changed, 0 otherwise */
int CHud_Redraw(CHud *self, float flTime, int intermission)
{
    HUDLIST *pList;
    self->m_fOldTime = self->m_flTime;       /* save time of previous redraw */
    self->m_flTime = flTime;
    self->m_flTimeDelta = (xreal)flTime - self->m_fOldTime;
    if (self->m_flTimeDelta < 0)             /* clock was reset, reset delta */
        self->m_flTimeDelta = 0;
    g_bHasSuit = (gHUD.m_iWeaponBits & 1 << 31) != 0;

    if (gViewPort) {                         /* bring up the scoreboard during intermission */
        if (g_bLockScoreboard && gViewPort->m_pScoreBoard && gEngfuncs.GetMaxClients() > 1)
            ScorePanel_Open(gViewPort->m_pScoreBoard);
        if (self->m_iIntermission && !intermission) {        /* have just finished intermission */
            self->m_iIntermission = intermission;
            CounterStrikeViewport_HideCommandMenu(gViewPort);
            CounterStrikeViewport_HideScoreBoard(gViewPort);
            CounterStrikeViewport_UpdateSpectatorPanel(gViewPort);
        } else if (!self->m_iIntermission && intermission) {
            self->m_iIntermission = intermission;
            CounterStrikeViewport_HideCommandMenu(gViewPort);
            CounterStrikeViewport_ShowScoreBoard(gViewPort);
            CounterStrikeViewport_UpdateSpectatorPanel(gViewPort);
            if (CVAR_GET_FLOAT_CL("hud_takesshots") != 0)    /* take a screenshot if the client's got the cvar set */
                g_flShotTime = (int)((xreal)flTime + 1.0);   /* take a screenshot in a second */
        }
    }
    if (g_flShotTime && g_flShotTime < flTime) {
        gEngfuncs.pfnClientCmd("snapshot\n");
        g_flShotTime = 0;
    }
    self->m_iIntermission = intermission;
    DrawSniperScope();

    if (self->m_pCvarDraw->value)            /* if no redrawing is necessary: the elements */
        for (pList = self->m_pHudList; pList; pList = pList->pNext)
            if (!intermission) {
                if (pList->p->m_iFlags & HUD_ACTIVE && !(self->m_iHideHUDDisplay & HIDEHUD_ALL))
                    V_CHudBase_Draw(pList->p, flTime);
            } else if (pList->p->m_iFlags & HUD_INTERMISSION)        /* it's an intermission, so only draw hud elements that are set to draw during intermissions */
                V_CHudBase_Draw(pList->p, flTime);

    if (self->m_iLogo) {                     /* are we in demo mode? do we need to draw the logo in the top corner? */
        int x, y, i;
        if (self->m_hsprLogo == 0)
            self->m_hsprLogo = LoadSprite("sprites/%d_logo.spr");
        gEngfuncs.pfnSPR_Set(self->m_hsprLogo, 250, 250, 250);
        x = 544 - gEngfuncs.pfnSPR_Width(self->m_hsprLogo, 0);
        y = gEngfuncs.pfnSPR_Height(self->m_hsprLogo, 0) / 2;
        i = grgLogoFrame[(int)(flTime * 20) % MAX_LOGO_FRAMES] - 1;      /* draw the logo at 20 fps */
        gEngfuncs.pfnSPR_DrawAdditive(i, x + SAFE_X, y + SAFE_Y, NULL);
    }

    if (self->m_flNextCvarCheck < flTime || self->m_flNextCvarCheck == -1) {
        CHud_CheckCvars();
        g_Shells.m_nMax = (int)CVAR_GET_FLOAT_CL("max_shells");
        g_SmokePuffs.m_nMax = (int)CVAR_GET_FLOAT_CL("max_smokepuffs");
        self->m_flNextCvarCheck = (xreal)flTime + 0.5;
    }
    return 1;
}

/* 1AEAF0: ScaleColors */
void ScaleColors(int *r, int *g, int *b, int a)
{
    xreal x = (xreal)a * 0.00392156886f;     /* 1 / 255 */
    *r = (int)(*r * x);
    *g = (int)(*g * x);
    *b = (int)(*b * x);
}

/* 1AEB20: CHud_DrawHudString - a translated text in the font of the menus; returns its right end */
int CHud_DrawHudString(const char *szText, int xpos, int ypos, int r, int g, int b)
{
    const wchar16 *text = UI_Localize(szText);
    int key = 1;
    float w, h, x;
    if (!g_bFontsLoaded) LoadFonts();
    Font_GetTextExtent(*FontMap_Index(g_FontMap, &key), text, &w, &h, TRUE);
    x = xpos;
    XFont_DrawText(text, 8, x, (xreal)ypos + h, r, g, b, 255, HUD_WIDTH, TRUE);
    key = 1;
    if (!g_bFontsLoaded) LoadFonts();
    Font_GetTextExtent(*FontMap_Index(g_FontMap, &key), text, &w, &h, TRUE);
    return (int)((xreal)x + w);
}

/* 1AEC00: CHud_DrawHudNumberString - right aligned to xpos, not left of iMinX */
int CHud_DrawHudNumberString(CHud *self, int xpos, int ypos, int iMinX, int iNumber, int r, int g, int b)
{
    char szString[32];
    sprintf(szString, "%d", iNumber);
    return CHud_DrawHudStringReverse(szString, xpos, ypos, iMinX, r, g, b);
}

/* 1AEC60: CHud_DrawHudStringReverse - draws a string from right to left (right-aligned) */
int CHud_DrawHudStringReverse(const char *szString, int xpos, int ypos, int iMinX, int r, int g, int b)
{
    const char *szIt;
    for (szIt = szString; *szIt != 0 && *szIt != '\n'; szIt++) ;     /* find the end of the string */
    for (szIt--; szIt != szString - 1; szIt--) {     /* iterate throug the string in reverse */
        int next = xpos - gHUD.m_scrinfo.charWidths[*szIt];  /* variable-width fonts look cool */
        if (next < iMinX)
            return xpos;
        xpos = next;
        gEngfuncs.pfnDrawCharacter(xpos, ypos, *szIt, r, g, b);
    }
    return xpos;
}

/* a digit, in the colour that was set */
static inline void CHud_DrawDigit(CHud *self, int digit, int x, int y) { gEngfuncs.pfnSPR_DrawAdditive(0, x + SAFE_X, y + SAFE_Y, CHud_GetSpriteRect(self, self->m_HUD_number_0 + digit)); }
static inline void CHud_SetDigit(CHud *self, int digit, int r, int g, int b)
{
    int index = self->m_HUD_number_0 + digit;
    gEngfuncs.pfnSPR_Set(index < 0 ? 0 : self->m_rghSprites[index], r, g, b);
}

/* 1AECD0: CHud_DrawHudNumber2 - a number in five places, for the money */
int CHud_DrawHudNumber2(CHud *self, int x, int y, int iNumber, int r, int g, int b)
{
    int iWidth = CHud_GetSpriteRect(self, self->m_HUD_number_0)->right - CHud_GetSpriteRect(self, self->m_HUD_number_0)->left;
    const char *s = g_szMoneyNumber;
    sprintf(g_szMoneyNumber, "%5i", iNumber);
    if (iNumber < 0) s++;
    for (; *s; s++) {
        int digit = *s - '0';
        if (digit >= 0 && digit <= 9) {
            CHud_SetDigit(self, digit, r, g, b);
            CHud_DrawDigit(self, digit, x, y);
        }
        x += iWidth;
    }
    return x;
}

/* 1AEDB0: CHud_DrawHudNumber */
int CHud_DrawHudNumber(CHud *self, int x, int y, int iFlags, int iNumber, int r, int g, int b)
{
    int iWidth = CHud_GetSpriteRect(self, self->m_HUD_number_0)->right - CHud_GetSpriteRect(self, self->m_HUD_number_0)->left;
    int k;
    if (iNumber > 0) {
        if (iNumber >= 100) {                /* SPR_Draw 100's */
            k = iNumber / 100;
            CHud_SetDigit(self, k, r, g, b);
            CHud_DrawDigit(self, k, x, y);
            x += iWidth;
        } else if (iFlags & DHN_3DIGITS) {
            if (iFlags & DHN_LEADINGZERO) CHud_DrawDigit(self, 0, x, y);
            x += iWidth;
        }
        if (iNumber >= 10) {                 /* SPR_Draw 10's */
            k = iNumber % 100 / 10;
            CHud_SetDigit(self, k, r, g, b);
            CHud_DrawDigit(self, k, x, y);
            x += iWidth;
        } else if (iFlags & (DHN_3DIGITS | DHN_2DIGITS)) {
            if (iFlags & DHN_LEADINGZERO) CHud_DrawDigit(self, 0, x, y);
            x += iWidth;
        }
        k = iNumber % 10;                    /* SPR_Draw ones */
        CHud_SetDigit(self, k, r, g, b);
        CHud_DrawDigit(self, k, x, y);
        x += iWidth;
    } else if (iFlags & DHN_DRAWZERO) {
        CHud_SetDigit(self, 0, r, g, b);
        if (iFlags & DHN_3DIGITS) {          /* SPR_Draw 100's */
            if (iFlags & DHN_LEADINGZERO) CHud_DrawDigit(self, 0, x, y);
            x += iWidth;
        }
        if (iFlags & (DHN_3DIGITS | DHN_2DIGITS)) {
            if (iFlags & DHN_LEADINGZERO) CHud_DrawDigit(self, 0, x, y);
            x += iWidth;
        }
        CHud_DrawDigit(self, 0, x, y);       /* SPR_Draw ones */
        x += iWidth;
    }
    return x;
}
